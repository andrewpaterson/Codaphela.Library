/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Inflater.h"
#include "ImageCopier.h"
#include "ImageReaderHelper.h"
#include "ImageReaderCommon.h"
#include "PNGCommon.h"
#include "PNGReader.h"


//Compressed data can claim a huge image in a tiny file, so the size is limited (8192 x 8192).
#define PNG_MAX_PIXELS			0x4000000

#define PNG_ADAM7_PASSES		7


struct SPNGInfo
{
	int32	iWidth;
	int32	iHeight;
	int		iBitDepth;
	int		iColourType;
	int		iInterlace;
	int		iBitsPerPixel;
	lsize	uiRowBytes;
	size	iNumPalette;
	uint8	aauiPalette[256][4];	//Red, green, blue, alpha.
	bool	bPaletteAlpha;
};


//Where each Adam7 pass starts and how far apart its pixels are.
static const int gaiAdam7StartX[PNG_ADAM7_PASSES] = { 0, 4, 0, 2, 0, 1, 0 };
static const int gaiAdam7StartY[PNG_ADAM7_PASSES] = { 0, 0, 4, 0, 2, 0, 1 };
static const int gaiAdam7StepX[PNG_ADAM7_PASSES] = { 8, 8, 4, 4, 2, 2, 1 };
static const int gaiAdam7StepY[PNG_ADAM7_PASSES] = { 8, 8, 8, 4, 4, 2, 2 };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize PNGRowBytes(int iWidth, int iBitsPerPixel)
{
	return ((lsize)iWidth * iBitsPerPixel + 7) / 8;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads and checks the image header.
//
//////////////////////////////////////////////////////////////////////////
bool PNGReadHeader(CFileBasic* pcFile, SPNGInfo* psInfo)
{
	uint32	uiWidth;
	uint32	uiHeight;
	uint8	uiBitDepth;
	uint8	uiColourType;
	uint8	uiCompression;
	uint8	uiFilter;
	uint8	uiInterlace;
	int		iSamples;

	if (!pcFile->ReadBigEndianInt32(&uiWidth) || !pcFile->ReadBigEndianInt32(&uiHeight) || !pcFile->ReadInt8(&uiBitDepth) || !pcFile->ReadInt8(&uiColourType) ||
		!pcFile->ReadInt8(&uiCompression) || !pcFile->ReadInt8(&uiFilter) || !pcFile->ReadInt8(&uiInterlace))
	{
		return false;
	}

	if ((uiWidth == 0) || (uiHeight == 0) || (uiWidth > 0x7FFFFFFF) || (uiHeight > 0x7FFFFFFF) || ((uint64)uiWidth * uiHeight > PNG_MAX_PIXELS))
	{
		return false;
	}
	if ((uiCompression != 0) || (uiFilter != 0) || (uiInterlace > PNG_INTERLACE_ADAM7))
	{
		return false;
	}

	switch (uiColourType)
	{
	case PNG_COLOUR_GREY:
		iSamples = 1;
		if ((uiBitDepth != 1) && (uiBitDepth != 2) && (uiBitDepth != 4) && (uiBitDepth != 8) && (uiBitDepth != 16))
		{
			return false;
		}
		break;
	case PNG_COLOUR_PALETTE:
		iSamples = 1;
		if ((uiBitDepth != 1) && (uiBitDepth != 2) && (uiBitDepth != 4) && (uiBitDepth != 8))
		{
			return false;
		}
		break;
	case PNG_COLOUR_RGB:
		iSamples = 3;
		break;
	case PNG_COLOUR_GREY_ALPHA:
		iSamples = 2;
		break;
	case PNG_COLOUR_RGB_ALPHA:
		iSamples = 4;
		break;
	default:
		return false;
	}
	if ((iSamples > 1) && (uiBitDepth != 8) && (uiBitDepth != 16))
	{
		return false;
	}

	psInfo->iWidth = (int32)uiWidth;
	psInfo->iHeight = (int32)uiHeight;
	psInfo->iBitDepth = uiBitDepth;
	psInfo->iColourType = uiColourType;
	psInfo->iInterlace = uiInterlace;
	psInfo->iBitsPerPixel = iSamples * uiBitDepth;
	psInfo->uiRowBytes = PNGRowBytes(psInfo->iWidth, psInfo->iBitsPerPixel);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the chunks up to IEND.  The image data is gathered into
// pacCompressed.  Every chunk's CRC is checked.  Unknown ancillary chunks
// are skipped, unknown critical chunks fail.  The transparency of grey
// and RGB images isn't used.
//
//////////////////////////////////////////////////////////////////////////
bool PNGReadChunks(CFileBasic* pcFile, uint8* puiFile, lsize uiFileSize, SPNGInfo* psInfo, CArrayLargeUint8* pacCompressed)
{
	uint8	auiSignature[PNG_SIGNATURE_SIZE];
	uint32	uiLength;
	uint8	auiType[4];
	uint32	uiCRC;
	lsize	uiDataPosition;
	bool	bHeader;
	bool	bData;
	size	i;

	if (!pcFile->ReadData(auiSignature, PNG_SIGNATURE_SIZE) || (memcmp(auiSignature, gauiPNGSignature, PNG_SIGNATURE_SIZE) != 0))
	{
		return false;
	}

	psInfo->iNumPalette = 0;
	psInfo->bPaletteAlpha = false;
	bHeader = false;
	bData = false;
	for (;;)
	{
		if (!pcFile->ReadBigEndianInt32(&uiLength) || !pcFile->ReadData(auiType, 4))
		{
			return false;
		}
		uiDataPosition = (lsize)pcFile->GetFilePos();
		if ((uiLength > 0x7FFFFFFF) || (uiLength > uiFileSize - uiDataPosition) || (uiFileSize - uiDataPosition - uiLength < 4))
		{
			return false;
		}
		if (!pcFile->Seek(uiDataPosition + uiLength) || !pcFile->ReadBigEndianInt32(&uiCRC) || (uiCRC != PNGChunkCRC(auiType, &puiFile[uiDataPosition], uiLength)))
		{
			return false;
		}
		if (!pcFile->Seek(uiDataPosition))
		{
			return false;
		}

		if (memcmp(auiType, "IHDR", 4) == 0)
		{
			if (bHeader || (uiLength != PNG_IHDR_SIZE) || !PNGReadHeader(pcFile, psInfo))
			{
				return false;
			}
			bHeader = true;
		}
		else if (!bHeader)
		{
			//IHDR must be first.
			return false;
		}
		else if (memcmp(auiType, "PLTE", 4) == 0)
		{
			if (bData || (psInfo->iNumPalette != 0) || (uiLength == 0) || (uiLength % 3 != 0) || (uiLength > 256 * 3))
			{
				return false;
			}
			psInfo->iNumPalette = uiLength / 3;
			for (i = 0; i < psInfo->iNumPalette; i++)
			{
				if (!pcFile->ReadData(psInfo->aauiPalette[i], 3))
				{
					return false;
				}
				psInfo->aauiPalette[i][3] = 255;
			}
		}
		else if (memcmp(auiType, "tRNS", 4) == 0)
		{
			if (psInfo->iColourType == PNG_COLOUR_PALETTE)
			{
				//One alpha per palette entry, missing ones are opaque.
				if (bData || (psInfo->iNumPalette == 0) || (uiLength > (uint32)psInfo->iNumPalette))
				{
					return false;
				}
				for (i = 0; i < (size)uiLength; i++)
				{
					if (!pcFile->ReadInt8(&psInfo->aauiPalette[i][3]))
					{
						return false;
					}
				}
				psInfo->bPaletteAlpha = uiLength > 0;
			}
		}
		else if (memcmp(auiType, "IDAT", 4) == 0)
		{
			if (uiLength > 0)
			{
				pacCompressed->Add(&puiFile[uiDataPosition], uiLength);
			}
			bData = true;
		}
		else if (memcmp(auiType, "IEND", 4) == 0)
		{
			return bData && ((psInfo->iColourType != PNG_COLOUR_PALETTE) || (psInfo->iNumPalette != 0));
		}
		else if ((auiType[0] & 0x20) == 0)
		{
			//A lower case first letter marks an ancillary chunk, which can be skipped.
			return false;
		}

		if (!pcFile->Seek(uiDataPosition + uiLength + 4))
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Undoes the filter on one row of iRowBytes bytes.  puiPrior is the
// unfiltered row above, or NULL for the first row.
//
//////////////////////////////////////////////////////////////////////////
bool PNGUnfilterRow(int iFilter, uint8* puiRow, uint8* puiPrior, lsize uiRowBytes, lsize uiPixelBytes)
{
	lsize	i;
	uint8	uiLeft;
	uint8	uiUp;
	uint8	uiUpLeft;

	if (iFilter == PNG_FILTER_NONE)
	{
		return true;
	}
	if (iFilter >= PNG_NUM_FILTERS)
	{
		return false;
	}

	//Each filter has its own loop, the first pixel (with nothing to its left) separately.
	if (uiPixelBytes > uiRowBytes)
	{
		uiPixelBytes = uiRowBytes;
	}
	if (puiPrior == NULL)
	{
		//The row above the first is zeros, which makes Paeth the same as Sub.
		if ((iFilter == PNG_FILTER_SUB) || (iFilter == PNG_FILTER_PAETH))
		{
			for (i = uiPixelBytes; i < uiRowBytes; i++)
			{
				puiRow[i] = (uint8)(puiRow[i] + puiRow[i - uiPixelBytes]);
			}
		}
		else if (iFilter == PNG_FILTER_AVERAGE)
		{
			for (i = uiPixelBytes; i < uiRowBytes; i++)
			{
				puiRow[i] = (uint8)(puiRow[i] + (puiRow[i - uiPixelBytes] >> 1));
			}
		}
		return true;
	}

	switch (iFilter)
	{
	case PNG_FILTER_SUB:
		for (i = uiPixelBytes; i < uiRowBytes; i++)
		{
			puiRow[i] = (uint8)(puiRow[i] + puiRow[i - uiPixelBytes]);
		}
		break;
	case PNG_FILTER_UP:
		for (i = 0; i < uiRowBytes; i++)
		{
			puiRow[i] = (uint8)(puiRow[i] + puiPrior[i]);
		}
		break;
	case PNG_FILTER_AVERAGE:
		for (i = 0; i < uiPixelBytes; i++)
		{
			puiRow[i] = (uint8)(puiRow[i] + (puiPrior[i] >> 1));
		}
		for (; i < uiRowBytes; i++)
		{
			puiRow[i] = (uint8)(puiRow[i] + (((int)puiRow[i - uiPixelBytes] + (int)puiPrior[i]) >> 1));
		}
		break;
	default:
		//With nothing to the left the Paeth predictor is the byte above.
		for (i = 0; i < uiPixelBytes; i++)
		{
			puiRow[i] = (uint8)(puiRow[i] + puiPrior[i]);
		}
		for (; i < uiRowBytes; i++)
		{
			uiLeft = puiRow[i - uiPixelBytes];
			uiUp = puiPrior[i];
			uiUpLeft = puiPrior[i - uiPixelBytes];
			puiRow[i] = (uint8)(puiRow[i] + PNGPaethPredictor(uiLeft, uiUp, uiUpLeft));
		}
		break;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Unfilters iHeight rows that each start with a filter type byte, in
// place.  Returns a pointer just past the last row.
//
//////////////////////////////////////////////////////////////////////////
uint8* PNGUnfilterRows(uint8* puiData, int iHeight, lsize uiRowBytes, lsize uiPixelBytes)
{
	uint	y;
	uint8*	puiRow;
	uint8*	puiPrior;

	puiPrior = NULL;
	for (y = 0; y < (uint)iHeight; y++)
	{
		puiRow = &puiData[1];
		if (!PNGUnfilterRow(puiData[0], puiRow, puiPrior, uiRowBytes, uiPixelBytes))
		{
			return NULL;
		}
		puiPrior = puiRow;
		puiData += uiRowBytes + 1;
	}
	return puiData;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies the pixel at x in puiSource to x in puiDest.  Pixels of less
// than 8 bits are packed most significant first.
//
//////////////////////////////////////////////////////////////////////////
void PNGCopyPixel(uint8* puiSource, int iSourceX, uint8* puiDest, int iDestX, int iBitsPerPixel)
{
	lsize	uiSourceBit;
	lsize	uiDestBit;
	uint8	uiMask;
	uint8	uiValue;

	if (iBitsPerPixel >= 8)
	{
		memcpy(&puiDest[(lsize)iDestX * (iBitsPerPixel / 8)], &puiSource[(lsize)iSourceX * (iBitsPerPixel / 8)], iBitsPerPixel / 8);
	}
	else
	{
		uiMask = (uint8)((1 << iBitsPerPixel) - 1);
		uiSourceBit = (lsize)iSourceX * iBitsPerPixel;
		uiDestBit = (lsize)iDestX * iBitsPerPixel;
		uiValue = (uint8)((puiSource[uiSourceBit / 8] >> (8 - iBitsPerPixel - (uiSourceBit % 8))) & uiMask);
		puiDest[uiDestBit / 8] |= (uint8)(uiValue << (8 - iBitsPerPixel - (uiDestBit % 8)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The size of the decompressed data: each row of each pass has a filter
// byte.
//
//////////////////////////////////////////////////////////////////////////
lsize PNGFilteredSize(SPNGInfo* psInfo)
{
	lsize	uiSize;
	size	iPass;
	int		iPassWidth;
	int		iPassHeight;

	if (psInfo->iInterlace == PNG_INTERLACE_NONE)
	{
		return ((lsize)psInfo->uiRowBytes + 1) * psInfo->iHeight;
	}

	uiSize = 0;
	for (iPass = 0; iPass < PNG_ADAM7_PASSES; iPass++)
	{
		iPassWidth = (psInfo->iWidth - gaiAdam7StartX[iPass] + gaiAdam7StepX[iPass] - 1) / gaiAdam7StepX[iPass];
		iPassHeight = (psInfo->iHeight - gaiAdam7StartY[iPass] + gaiAdam7StepY[iPass] - 1) / gaiAdam7StepY[iPass];
		if ((iPassWidth > 0) && (iPassHeight > 0))
		{
			uiSize += ((lsize)PNGRowBytes(iPassWidth, psInfo->iBitsPerPixel) + 1) * iPassHeight;
		}
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Unfilters (and de-interlaces) the decompressed data into puiPixels, one
// packed row of uiRowBytes per image row, as the PNG stores them.
//
//////////////////////////////////////////////////////////////////////////
bool PNGDecodeRows(uint8* puiFiltered, SPNGInfo* psInfo, uint8* puiPixels)
{
	lsize	uiPixelBytes;
	size	iPass;
	int		iPassWidth;
	int		iPassHeight;
	lsize	uiPassRowBytes;
	uint32	x;
	uint32	y;
	uint8*	puiPassRow;
	int		iDestY;

	uiPixelBytes = (psInfo->iBitsPerPixel + 7) / 8;
	if (psInfo->iInterlace == PNG_INTERLACE_NONE)
	{
		if (PNGUnfilterRows(puiFiltered, psInfo->iHeight, psInfo->uiRowBytes, uiPixelBytes) == NULL)
		{
			return false;
		}
		for (y = 0; y < (uint32)psInfo->iHeight; y++)
		{
			memcpy(&puiPixels[y * psInfo->uiRowBytes], &puiFiltered[y * (psInfo->uiRowBytes + 1) + 1], psInfo->uiRowBytes);
		}
		return true;
	}

	memset(puiPixels, 0, psInfo->uiRowBytes * psInfo->iHeight);
	for (iPass = 0; iPass < PNG_ADAM7_PASSES; iPass++)
	{
		iPassWidth = (psInfo->iWidth - gaiAdam7StartX[iPass] + gaiAdam7StepX[iPass] - 1) / gaiAdam7StepX[iPass];
		iPassHeight = (psInfo->iHeight - gaiAdam7StartY[iPass] + gaiAdam7StepY[iPass] - 1) / gaiAdam7StepY[iPass];
		if ((iPassWidth <= 0) || (iPassHeight <= 0))
		{
			continue;
		}

		uiPassRowBytes = PNGRowBytes(iPassWidth, psInfo->iBitsPerPixel);
		if (PNGUnfilterRows(puiFiltered, iPassHeight, uiPassRowBytes, uiPixelBytes) == NULL)
		{
			return false;
		}
		for (y = 0; y < (uint32)iPassHeight; y++)
		{
			puiPassRow = &puiFiltered[y * (uiPassRowBytes + 1) + 1];
			iDestY = gaiAdam7StartY[iPass] + y * gaiAdam7StepY[iPass];
			for (x = 0; x < (uint32)iPassWidth; x++)
			{
				PNGCopyPixel(puiPassRow, x, &puiPixels[iDestY * psInfo->uiRowBytes], gaiAdam7StartX[iPass] + x * gaiAdam7StepX[iPass], psInfo->iBitsPerPixel);
			}
		}
		puiFiltered += (uiPassRowBytes + 1) * iPassHeight;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Expands palette indices to red, green, blue and alpha.  An index past
// the end of the palette is opaque black.
//
//////////////////////////////////////////////////////////////////////////
void PNGExpandPalette(SPNGInfo* psInfo, uint8* puiPixels, uint8* puiRGBA)
{
	uint32	x;
	uint32	y;
	uint8	uiIndex;
	uint8*	puiRow;
	uint8*	puiDest;
	lsize	uiBit;
	uint8	uiMask;

	uiMask = (uint8)((1 << psInfo->iBitDepth) - 1);
	for (y = 0; y < (uint32)psInfo->iHeight; y++)
	{
		puiRow = &puiPixels[y * psInfo->uiRowBytes];
		for (x = 0; x < (uint32)psInfo->iWidth; x++)
		{
			uiBit = (lsize)x * psInfo->iBitDepth;
			uiIndex = (uint8)((puiRow[uiBit / 8] >> (8 - psInfo->iBitDepth - (uiBit % 8))) & uiMask);
			puiDest = &puiRGBA[((lsize)y * psInfo->iWidth + x) * 4];
			if (uiIndex < psInfo->iNumPalette)
			{
				memcpy(puiDest, psInfo->aauiPalette[uiIndex], 4);
			}
			else
			{
				puiDest[0] = 0;
				puiDest[1] = 0;
				puiDest[2] = 0;
				puiDest[3] = 255;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Palettes that are all grey are read as grey.  Alpha from tRNS is read
// as opacity, the first channel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> PNGCreatePaletteImage(ELifetime eLifetime, SPNGInfo* psInfo, uint8* puiPixels, bool bAddDebug, const char* szObjectName)
{
	uint8*			puiRGBA;
	bool			bGrey;
	bool			bAlpha;
	size			i;
	Ptr<CImage>		pImage;

	bGrey = true;
	bAlpha = false;
	for (i = 0; i < psInfo->iNumPalette; i++)
	{
		if ((psInfo->aauiPalette[i][0] != psInfo->aauiPalette[i][1]) || (psInfo->aauiPalette[i][0] != psInfo->aauiPalette[i][2]))
		{
			bGrey = false;
		}
		if (psInfo->aauiPalette[i][3] != 255)
		{
			bAlpha = true;
		}
	}

	//noinspection AllocationSizeArithmetic: the header's reader refuses more than PNG_MAX_PIXELS.
	puiRGBA = (uint8*)malloc((lsize)psInfo->iWidth * psInfo->iHeight * 4);
	if (puiRGBA == NULL)
	{
		return NULL;
	}
	PNGExpandPalette(psInfo, puiPixels, puiRGBA);

	pImage = ImageMalloc(eLifetime, szObjectName);
	pImage->BeginChange();
	if (bAlpha)
	{
		AddDebugChannel(pImage, PT_uint8, IMAGE_OPACITY, bAddDebug);
	}
	if (bGrey)
	{
		AddDebugChannel(pImage, PT_uint8, IMAGE_DIFFUSE_GREY, bAddDebug);
	}
	else
	{
		AddDebugChannel(pImage, PT_uint8, IMAGE_DIFFUSE_RED, bAddDebug);
		AddDebugChannel(pImage, PT_uint8, IMAGE_DIFFUSE_GREEN, bAddDebug);
		AddDebugChannel(pImage, PT_uint8, IMAGE_DIFFUSE_BLUE, bAddDebug);
	}
	pImage->SetSize(psInfo->iWidth, psInfo->iHeight);
	if (!pImage->EndChange() || !CopyRGBAIntoImage(puiRGBA, bGrey, pImage))
	{
		pImage = NULL;
	}
	free(puiRGBA);
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// Grey, grey with alpha, RGB and RGBA images keep their bit depth (1, 2
// and 4 bit grey are read as 8 bit).  Opacity is the first channel.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> PNGCreateImage(ELifetime eLifetime, SPNGInfo* psInfo, uint8* puiPixels, bool bAddDebug, const char* szObjectName)
{
	EPrimitiveType		eSourceType;
	bool				bReverse;
	CImage				cImageImport;
	CImageCopier		cCopier;
	uint32				y;
	bool				bResult;
	Ptr<CImage>			pImage;

	//Samples are stored most significant bit (and byte) first.
	bReverse = false;
	switch (psInfo->iBitDepth)
	{
	case 1:
		eSourceType = PT_bit;
		bReverse = true;
		break;
	case 2:
		eSourceType = PT_crumb;
		break;
	case 4:
		eSourceType = PT_nybble;
		break;
	case 8:
		eSourceType = PT_uint8;
		break;
	default:
		eSourceType = PT_uint16;
		bReverse = true;
		break;
	}

	pImage = ImageMalloc(eLifetime, szObjectName);
	pImage->BeginChange();
	cImageImport.Init();
	cImageImport.BeginChange();
	if (psInfo->iColourType == PNG_COLOUR_GREY)
	{
		cImageImport.AddChannel(IMAGE_DIFFUSE_GREY, eSourceType, bReverse);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_GREY, bAddDebug);
	}
	else if (psInfo->iColourType == PNG_COLOUR_RGB)
	{
		cImageImport.AddChannel(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, eSourceType, bReverse);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_RED, bAddDebug);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_GREEN, bAddDebug);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_BLUE, bAddDebug);
	}
	else if (psInfo->iColourType == PNG_COLOUR_RGB_ALPHA)
	{
		cImageImport.AddChannel(IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, eSourceType, bReverse);
		AddDebugChannel(pImage, eSourceType, IMAGE_OPACITY, bAddDebug);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_RED, bAddDebug);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_GREEN, bAddDebug);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_BLUE, bAddDebug);
	}
	else
	{
		cImageImport.AddChannel(IMAGE_DIFFUSE_GREY, IMAGE_OPACITY, eSourceType, bReverse);
		AddDebugChannel(pImage, eSourceType, IMAGE_OPACITY, bAddDebug);
		AddDebugChannel(pImage, eSourceType, IMAGE_DIFFUSE_GREY, bAddDebug);
	}

	pImage->ByteAlignChannels();
	pImage->SetSize(psInfo->iWidth, psInfo->iHeight);
	bResult = pImage->EndChange();

	//The import image is one row, moved down the decoded rows.
	cImageImport.SetData(puiPixels);
	cImageImport.SetSize(psInfo->iWidth, psInfo->iHeight);
	cImageImport.EndChange();

	bResult = bResult && cCopier.Init(&cImageImport, pImage);
	if (bResult)
	{
		for (y = 0; y < (uint32)psInfo->iHeight; y++)
		{
			cImageImport.SetData(&puiPixels[y * psInfo->uiRowBytes]);
			cCopier.Copy(0, y, 0, 0, psInfo->iWidth, 1);
		}
	}
	cCopier.Kill();
	cImageImport.Kill();

	if (!bResult)
	{
		return NULL;
	}
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// Decompresses and decodes the image data into puiPixels.
//
//////////////////////////////////////////////////////////////////////////
bool PNGDecodeImage(CArrayLargeUint8* pacCompressed, SPNGInfo* psInfo, uint8* puiPixels)
{
	CFileBasic		cFile;
	CInflater		cInflater;
	CArrayLargeUint8	acFiltered;
	lsize			uiFilteredSize;
	bool			bResult;

	uiFilteredSize = PNGFilteredSize(psInfo);
	acFiltered.Init();
	cFile.Init(MemoryFile(pacCompressed->GetData(), pacCompressed->NumElements()));
	bResult = cFile.Open(EFM_Read);
	if (bResult)
	{
		cInflater.Init(&cFile, true, uiFilteredSize);
		bResult = cInflater.Inflate(&acFiltered) && (acFiltered.NumElements() == uiFilteredSize);
		cInflater.Kill();
		cFile.Close();
	}
	cFile.Kill();

	bResult = bResult && PNGDecodeRows(acFiltered.GetData(), psInfo, puiPixels);
	acFiltered.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> LoadPNG(ELifetime eLifetime, const char* szFilename, bool bAddDebug, const char* szObjectName)
{
	CNaiveFile		cNaiveFile;
	uint8*			pvFile;
	lsize			uiFileSize;
	CFileBasic		cFile;
	SPNGInfo		sInfo;
	CArrayLargeUint8	acCompressed;
	uint8*			puiPixels;
	bool			bValid;
	bool			bDecoded;
	Ptr<CImage>		pImage;

	cNaiveFile.Init();
	if (!cNaiveFile.Read(szFilename))
	{
		cNaiveFile.Kill();
		gcLogger.Error2(__METHOD__, " Could not read [", szFilename, "].", NULL);
		return NULL;
	}
	pvFile = (uint8*)cNaiveFile.Get();
	uiFileSize = (lsize)cNaiveFile.Size();

	acCompressed.Init();
	cFile.Init(MemoryFile(pvFile, uiFileSize));
	bValid = cFile.Open(EFM_Read);
	if (bValid)
	{
		bValid = PNGReadChunks(&cFile, pvFile, uiFileSize, &sInfo, &acCompressed);
		cFile.Close();
	}
	cFile.Kill();
	cNaiveFile.Kill();

	if (!bValid)
	{
		acCompressed.Kill();
		gcLogger.Error2(__METHOD__, " [", szFilename, "] is not a supported PNG image.", NULL);
		return NULL;
	}

	//noinspection AllocationSizeArithmetic: the header's reader refuses more than PNG_MAX_PIXELS.
	puiPixels = (uint8*)malloc(sInfo.uiRowBytes * sInfo.iHeight);
	bDecoded = (puiPixels != NULL) && PNGDecodeImage(&acCompressed, &sInfo, puiPixels);
	acCompressed.Kill();
	if (!bDecoded)
	{
		free(puiPixels);
		gcLogger.Error2(__METHOD__, " [", szFilename, "] image data is truncated or corrupt.", NULL);
		return NULL;
	}

	if (sInfo.iColourType == PNG_COLOUR_PALETTE)
	{
		pImage = PNGCreatePaletteImage(eLifetime, &sInfo, puiPixels, bAddDebug, szObjectName);
	}
	else
	{
		pImage = PNGCreateImage(eLifetime, &sInfo, puiPixels, bAddDebug, szObjectName);
	}
	free(puiPixels);

	if (pImage.IsNull())
	{
		gcLogger.Error2(__METHOD__, " Could not create image for [", szFilename, "].", NULL);
	}
	return pImage;
}

