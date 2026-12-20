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
#include "BaseLib/TextFile.h"
#include "BaseLib/TextParser.h"
#include "ImageCelsReader.h"
#include "FontReader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate GetFontInteger(CTextParser* pcTextParser, char* szIdentifier, int64* piValue)
{
	ReturnOnErrorAndFalse(pcTextParser->GetHFExactIdentifierAndInteger(szIdentifier, piValue));
	pcTextParser->GetExactCharacter(';');
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate GetFontInt16(CTextParser* pcTextParser, char* szIdentifier, int16* piValue)
{
	int64	iValue;

	ReturnOnErrorAndFalse(GetFontInteger(pcTextParser, szIdentifier, &iValue));
	if (iValue != (int16)iValue)
	{
		return TRIERROR;
	}
	*piValue = (int16)iValue;
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
// See FontWriter for what a glyph's values are.  The description and the
// cels are taken by reference: a copy of each would be counted in and out
// of the objects for every glyph.
//
//////////////////////////////////////////////////////////////////////////
ETristate GetFontGlyph(CTextParser* pcTextParser, Ptr<CFontDescription>& pDescription, Ptr<CArrayImageCel>& pCels)
{
	int64			iCodePoint;
	int64			iLength;
	int64			iCelIndex;
	int16			iStep;
	uint32			uiCodePoint;
	size			uiLength;
	ETristate		tResult;

	ReturnOnErrorAndFalse(pcTextParser->GetExactIdentifier("Glyph"));

	//Once a glyph has started every value must be there.
	tResult = pcTextParser->GetExactCharacter('{');
	if (tResult == TRITRUE)
	{
		tResult = GetFontInteger(pcTextParser, "CodePoint", &iCodePoint);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetFontInteger(pcTextParser, "Length", &iLength);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetFontInteger(pcTextParser, "CelIndex", &iCelIndex);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetFontInt16(pcTextParser, "Step", &iStep);
	}
	if (tResult == TRITRUE)
	{
		tResult = pcTextParser->GetExactCharacter('}');
	}
	if (tResult != TRITRUE)
	{
		return TRIERROR;
	}

	if ((iLength < 1) || (iLength > 4))
	{
		return TRIERROR;
	}
	uiLength = (size)iLength;
	if ((iCodePoint < 0) || ((iCodePoint >> (uiLength * 8)) != 0))
	{
		return TRIERROR;
	}
	uiCodePoint = (uint32)iCodePoint;
	if ((iCelIndex < 0) || ((size)iCelIndex >= pCels->NumElements()))
	{
		return TRIERROR;
	}

	pDescription->PutGlyph(uiCodePoint, uiLength, pCels->Get((size)iCelIndex)->GetSubImage(), iStep);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate GetFontGlyphs(CTextParser* pcTextParser, Ptr<CFontDescription>& pDescription, Ptr<CArrayImageCel>& pCels)
{
	ETristate	tResult;

	ReturnOnErrorAndFalse(pcTextParser->GetExactIdentifier("Glyphs"));
	ReturnOnErrorAndFalse(pcTextParser->GetExactCharacter('{'));
	for (;;)
	{
		tResult = GetFontGlyph(pcTextParser, pDescription, pCels);
		if (tResult != TRITRUE)
		{
			break;
		}
	}
	if (tResult == TRIFALSE)
	{
		tResult = pcTextParser->GetExactCharacter('}');
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The font's image (opacity, red, green and blue, PT_uint8, as
// CTrueTypeFontFactory::Rasterise makes it) from pGrey, the glyphs' opacity:
// every pixel is the colour, those of no opacity too.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DataClump: a colour given as its three bytes, as FontReader is.
static Ptr<CImage> FontImageFromOpacity(ELifetime eLifetime, Ptr<CImage> pGrey, uint8 uiRed, uint8 uiGreen, uint8 uiBlue)
{
	Ptr<CImage>		pImage;
	const uint8*	puiGrey;
	uint8*			puiPixel;
	lsize			uiPixels;
	lsize			i;

	pImage = OLMalloc<CImage>(eLifetime, pGrey->GetWidth(), pGrey->GetHeight(), PT_uint8, IMAGE_OPACITY, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	puiGrey = (const uint8*)pGrey->GetConstData();
	puiPixel = (uint8*)pImage->GetData();
	uiPixels = (lsize)pGrey->GetWidth() * pGrey->GetHeight();
	for (i = 0; i < uiPixels; i++)
	{
		puiPixel[0] = puiGrey[i];
		puiPixel[1] = uiRed;
		puiPixel[2] = uiGreen;
		puiPixel[3] = uiBlue;
		puiPixel += 4;
	}
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> FontReader(ELifetime eLifetime, char* szPathName)
{
	return FontReader(eLifetime, szPathName, 255, 255, 255);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> FontReader(ELifetime eLifetime, char* szPathName, uint8 uiRed, uint8 uiGreen, uint8 uiBlue)
{
	CTextParser			cTextParser;
	CTextFile			cTextFile;
	CChars				szName;
	CChars				szCelsPathName;
	int16				iSpaceWidth;
	int16				iAscent;
	int16				iDescent;
	ETristate			tResult;
	Ptr<CArrayImageCel>	paCels;
	Ptr<CImage>			pImage;
	Ptr<CFontDescription>	pDescription;

	cTextFile.Init();
	if (!cTextFile.Read(szPathName))
	{
		cTextFile.Kill();
		return NULL;
	}
	cTextFile.PassifyNewlines();
	cTextParser.Init(cTextFile.Text(), cTextFile.Length());

	szName.Init();
	szCelsPathName.Init();
	tResult = cTextParser.GetExactIdentifier("Font");
	if (tResult == TRITRUE)
	{
		tResult = cTextParser.GetExactCharacter('{');
	}
	if (tResult == TRITRUE)
	{
		tResult = GetImageCelsIdentifierAndString(&cTextParser, "Name", &szName);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetFontInt16(&cTextParser, "SpaceWidth", &iSpaceWidth);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetFontInt16(&cTextParser, "Ascent", &iAscent);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetFontInt16(&cTextParser, "Descent", &iDescent);
	}
	if (tResult == TRITRUE)
	{
		tResult = GetImageCelsPath(&cTextParser, "Cels", &szCelsPathName);
	}
	if (tResult == TRITRUE)
	{
		paCels = CelsReader(eLifetime, szCelsPathName.Text());
		if (paCels.IsNull())
		{
			tResult = TRIERROR;
		}
	}
	szCelsPathName.Kill();
	if (tResult != TRITRUE)
	{
		szName.Kill();
		cTextParser.Kill();
		cTextFile.Kill();
		return NULL;
	}

	//CelsReader read every cel from one image.
	if (paCels->NumElements() > 0)
	{
		pImage = paCels->Get(0)->GetSourceImage();
	}
	if (pImage.IsNotNull() && pImage->HasChannel(IMAGE_DIFFUSE_GREY) && (pImage->GetPixelByteStride() == 1))
	{
		//The cels are read for their rectangles alone, so they keep the grey image.
		pImage = FontImageFromOpacity(eLifetime, pImage, uiRed, uiGreen, uiBlue);
	}
	if (pImage.IsNotNull())
	{
		pDescription = OLMalloc<CFontDescription>(eLifetime, szName.Text(), iSpaceWidth, iAscent, iDescent, pImage->GetWidth(), pImage->GetHeight());
	}
	else
	{
		pDescription = OLMalloc<CFontDescription>(eLifetime, szName.Text(), iSpaceWidth, iAscent, iDescent, 0, 0);
	}
	szName.Kill();

	tResult = GetFontGlyphs(&cTextParser, pDescription, paCels);
	if (tResult == TRITRUE)
	{
		tResult = cTextParser.GetExactCharacter('}');
	}
	cTextParser.Kill();
	cTextFile.Kill();

	if (tResult != TRITRUE)
	{
		pDescription->Kill();
		paCels->Kill();
		return NULL;
	}

	return OLMalloc<CFont>(eLifetime, pDescription, pImage);
}

