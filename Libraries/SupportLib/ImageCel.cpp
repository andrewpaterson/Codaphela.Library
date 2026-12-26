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

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/TypeConverter.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "ImageAccessorCreator.h"
#include "ImageColour.h"
#include "ColourARGB32.h"
#include "ImageCel.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Init(Ptr<CImage> pSourceImage, bool bCropTransparentBorders)
{
	Init(pSourceImage, 0, 0, pSourceImage->GetImageWidth(), pSourceImage->GetImageHeight());
	if (bCropTransparentBorders)
	{
		CropTransparentBorders();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Init(Ptr<CImage> pSourceImage, CInt32Rect* pcRect)
{
	Init(pSourceImage, pcRect->msTopLeft.x, pcRect->msTopLeft.y, pcRect->msBottomRight.x, pcRect->msBottomRight.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Init(Ptr<CImage> pSourceImage, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	Init(pSourceImage, iLeft, iTop, iRight, iBottom, 0, 0, 0, 0, SUB_IMAGE_ALIGNMENT_LEFT | SUB_IMAGE_ALIGNMENT_TOP);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Init(Ptr<CImage> pSourceImage, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, int32 iLeftOffset, int32 iTopOffset, int32 iRightOffset, int32 iBottomOffset, int32 iAlignment)
{
	PreInit();

	mcSubImage.Init(iLeft, iTop, iRight, iBottom, iLeftOffset, iTopOffset, iRightOffset, iBottomOffset, iAlignment);
	mpSourceImage = pSourceImage;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Class(void)
{
	U_Data(CSubImage, mcSubImage);
	M_Pointer(mpSourceImage);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its sub image and source image are fields (Class), saved and
// loaded for it.
//
//////////////////////////////////////////////////////////////////////////
bool CImageCel::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCel::Load(CObjectReader* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Copy(CImageCel* pcSource)
{
	mcSubImage = *pcSource->GetSubImage();
	mpSourceImage = pcSource->GetSourceImage();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::CropTransparentBorders(void)
{
	CPixelOpacityChannel	cOpacity;

	cOpacity.Init(&mpSourceImage);
	CropTransparentBorders(&cOpacity);
	cOpacity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::CropTransparentBorders(CPixelOpacityBase* pcPixelOpacity)
{
	int32					iTop;
	int32					iBottom;
	int32					iLeft;
	int32					iRight;
	CInt32Rect				mcSource;

	mcSubImage.GetImageSourceBounds(&mcSource);

	for (iTop = mcSource.msTopLeft.y; iTop < mcSource.msBottomRight.y; iTop++)
	{
		if (!IsRowTransparent(pcPixelOpacity, iTop, mcSource.msTopLeft.x, mcSource.msBottomRight.x))
		{
			break;
		}
	}

	if (iTop == mcSource.msBottomRight.y)
	{
		mcSubImage.AdjustToEmpty();
		return;
	}

	for (iBottom = mcSource.msBottomRight.y - 1; iBottom >= mcSource.msTopLeft.y; iBottom--)
	{
		if (!IsRowTransparent(pcPixelOpacity, iBottom, mcSource.msTopLeft.x, mcSource.msBottomRight.x))
		{
			break;
		}
	}

	for (iLeft = mcSource.msTopLeft.x; iLeft < mcSource.msBottomRight.x; iLeft++)
	{
		if (!IsColumnTransparent(pcPixelOpacity, iLeft, iTop, iBottom + 1))
		{
			break;
		}
	}

	for (iRight = mcSource.msBottomRight.x - 1; iRight >= mcSource.msTopLeft.x; iRight--)
	{
		if (!IsColumnTransparent(pcPixelOpacity, iRight, iTop, iBottom + 1))
		{
			break;
		}
	}

	mcSubImage.AdjustImageRect(iLeft, iTop, iRight + 1, iBottom + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::CopyParam(SImageCopy* psCopy, int32 iDestX, int32 iDestY, int32 iDestWith, int32 iDestHeight)
{
	SInt32Vec2	sPos;

	sPos = mcSubImage.GetImageDestPos(iDestX, iDestY);
	psCopy->Init(sPos.x, sPos.y, mcSubImage.mcImageRect.msTopLeft.x, mcSubImage.mcImageRect.msTopLeft.y, mcSubImage.mcImageRect.msBottomRight.x, mcSubImage.mcImageRect.msBottomRight.y, iDestWith, iDestHeight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::GetImageSourceBounds(CInt32Rect* pcReturn)
{
	mcSubImage.GetImageSourceBounds(pcReturn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CImageCel::GetSourceLeft(void) const
{
	return mcSubImage.GetSourceLeft();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CImageCel::GetSourceTop(void) const
{
	return mcSubImage.GetSourceTop();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Print(CChars* psz)
{
	CImageAccessor*		pcAccessorRGB;
	CImageAccessor*		pcAccessorOpacity;
	ARGB32				sRGB;
	uint				uiGrey;
	char				c;
	uint8				uiOpacity;
	SImageCopy			sCopy;
	uint				isx;
	uint				isy;

	CopyParam(&sCopy, 0, 0, mcSubImage.GetFullWidth(), mcSubImage.GetFullHeight());
	if (!sCopy.bValid)
	{
		return;
	}

	pcAccessorRGB = CImageAccessorCreator::Create(&mpSourceImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	pcAccessorOpacity = CImageAccessorCreator::Create(&mpSourceImage, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP);

	pcAccessorRGB->SyncDataCache();

	for (isy = sCopy.uiSourceY1; isy < sCopy.uiSourceY2; isy++)
	{
		for (isx = sCopy.uiSourceX1; isx < sCopy.uiSourceX2; isx++)
		{

			sRGB = 0;
			pcAccessorRGB->Get(isx, isy, &sRGB);
			pcAccessorOpacity->Get(isx, isy, &uiOpacity);
			uiGrey = (uint)Get8BitRedColour(sRGB) + (uint)Get8BitGreenColour(sRGB) + (uint)Get8BitBlueColour(sRGB);
			uiGrey /= 3;
			if (uiOpacity > 0)
			{
				if (uiGrey <= 51)
				{
					c = '·';
				}
				else if (uiGrey <= 102)
				{
					c = '•';
				}
				else if (uiGrey <= 154)
				{
					c = 'o';
				}
				else if (uiGrey <= 205)
				{
					c = 'O';
				}
				else
				{
					c = '@';
				}
			}
			else
			{
				c = ' ';
			}
			psz->Append(c);
		}
		psz->AppendNewLine();
	}

	pcAccessorRGB->Kill();
	pcAccessorOpacity->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCel::IsColumnTransparent(CPixelOpacityBase* pcOpacity, int32 x, int32 iY1, int32 iY2)
{
	uint32		y;

	for (y = (uint32)iY1; y < (uint32)iY2; y++)
	{
		if (!pcOpacity->IsTransparent(x, (int32)y))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCel::IsRowTransparent(CPixelOpacityBase* pcOpacity, int32 y, int32 iX1, int32 iX2)
{
	uint32		x;

	for (x = (uint32)iX1; x < (uint32)iX2; x++)
	{
		if (!pcOpacity->IsTransparent((int32)x, y))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::GetAllChannels(CArrayChannel* pasChannels)
{
	mpSourceImage->GetAllChannels(pasChannels);
}


//////////////////////////////////////////////////////////////////////////
//
// The source image's channels, and an opacity channel for a cel whose
// transparency is not in its image.
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::GetAllChannelsWithOpacity(CArrayChannel* pasChannels)
{
	SChannel	sOpacity;

	mpSourceImage->GetAllChannels(pasChannels);
	if (!mpSourceImage->HasChannel(IMAGE_OPACITY))
	{
		//Just use the first type.
		sOpacity.eType = pasChannels->Get(0)->eType;
		sOpacity.iChannel = IMAGE_OPACITY;
		pasChannels->InsertAt(&sOpacity, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCel::MustFixDrawOpacity(void)
{
	if (mpSourceImage->HasChannel(IMAGE_OPACITY))
	{
		//If we already have an opacity channel then it has been used correctly
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::FixDrawOpacity(CImageAccessor* pcDestOpacity, int32 iDestTop, int32 iDestLeft)
{
	CPixelOpacityChannel	cOpacity;

	cOpacity.Init(&mpSourceImage);
	FixDrawOpacity(&cOpacity, pcDestOpacity, iDestLeft, iDestTop);
	cOpacity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::FixDrawOpacity(CPixelOpacityBase* pcPixelOpacity, CImageAccessor* pcDestOpacity, int32 iDestTop, int32 iDestLeft)
{
	uint32						x;
	uint32						y;
	int32						iDestX;
	int32						iDestY;
	SImageColour				sOneAlpha;
	SImageColour				sZeroAlpha;
	CImageColourOpacity			cA;

	cA.Init(1.0f);
	pcDestOpacity->MakeColour(&sOneAlpha, &cA);
	sZeroAlpha.Zero();

	iDestY = iDestTop;
	for (y = (uint32)mcSubImage.mcImageRect.msTopLeft.y; y < (uint32)mcSubImage.mcImageRect.msBottomRight.y; y++)
	{
		iDestX = iDestLeft;
		for (x = (uint32)mcSubImage.mcImageRect.msTopLeft.x; x < (uint32)mcSubImage.mcImageRect.msBottomRight.x; x++)
		{
			if (pcPixelOpacity->IsTransparent((int32)x, (int32)y))
			{
				pcDestOpacity->Set(iDestX, iDestY, &sZeroAlpha);
			}
			else
			{
				pcDestOpacity->Set(iDestX, iDestY, &sOneAlpha);
			}
			iDestX++;
		}
		iDestY++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSubImage* CImageCel::GetSubImage(void)
{
	return &mcSubImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::SetSubImage(CSubImage* pcSubImage)
{
	mcSubImage.Copy(pcSubImage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCel::GetImageDestBounds(int32 x, int32 y, CInt32Rect* pcReturn)
{
	mcSubImage.GetImageDestBounds(x, y, pcReturn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CImageCel::GetSourceImage(void) const
{
	return mpSourceImage;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of pcCel in paCels, a map's cels each held once, adding it if
// it isn't there yet (*pbAdded says which).  pcIndices finds it by the
// cel's OIndex.  A map just loaded has an empty lookup, made here the first
// time.
//
//////////////////////////////////////////////////////////////////////////
size AddImageCel(CArrayImageCel* paCels, CMapImageCelIndex* pcIndices, CImageCel* pcCel, bool* pbAdded)
{
	OIndex	oiCel;
	size*	puiCel;
	size	uiCel;

	if (pcIndices->NumElements() != paCels->NumElements())
	{
		IndexImageCels(paCels, pcIndices);
	}
	oiCel = pcCel->GetIndex();
	puiCel = pcIndices->Get(&oiCel);
	if (puiCel)
	{
		*pbAdded = false;
		return *puiCel;
	}

	uiCel = paCels->NumElements();
	paCels->Add(Ptr<CImageCel>(pcCel));
	pcIndices->Put(&oiCel, &uiCel);
	*pbAdded = true;
	return uiCel;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes pcIndices again from paCels.  A map's Load can't: when it runs the
// cels aren't pointed to yet, as the objects loaded with it are joined up
// only after every one is read.  By each cel's OIndex, which a hollow has
// too, so no cel is loaded.  A NULL cel is logged and left out.
//
//////////////////////////////////////////////////////////////////////////
void IndexImageCels(CArrayImageCel* paCels, CMapImageCelIndex* pcIndices)
{
	size			ui;
	CBaseObject*	pcCel;
	OIndex			oiCel;

	pcIndices->ReInit();
	for (ui = 0; ui < paCels->NumElements(); ui++)
	{
		pcCel = paCels->UnsafeGetObject(ui);
		if (pcCel == NULL)
		{
			gcLogger.Error2(__METHOD__, " Cel [", SizeToString(ui), "] is NULL.", NULL);
		}
		else
		{
			oiCel = pcCel->GetIndex();
			pcIndices->Put(&oiCel, &ui);
		}
	}
}
