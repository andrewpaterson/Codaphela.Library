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
#include "ImageBlitterContext.h"
#include "ColourBlend.h"
#include "ImagePremultipliedBlend.h"
#include "StandardLib/Objects.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool BlendPremultipliedImage(Ptr<CImage> pSource, Ptr<CImage> pDest, int32 iDestX, int32 iDestY, CInt32Rect* pcClip)
{
	CColourFormatHelper		cSourceFormatHelper;
	CColourFormatHelper		cDestFormatHelper;
	CImageBlitterContext	cContext;
	bool					bDestOpacity;
	int32					iLeft;
	int32					iTop;
	int32					iRight;
	int32					iBottom;
	size					x;
	uint32					y;
	uint8*					puiSourceData;
	uint8*					puiDestData;
	uint8*					puiSourcePixel;
	uint8*					puiDestPixel;
	size					uiAlpha;
	size					uiInverseAlpha;
	uint8*					puiSourceColour;
	uint8*					puiDestColour;

	if ((pSource->GetColourBits() != CRGB_24bit) || (pDest->GetColourBits() != CRGB_24bit) ||
		(pSource->GetAlphaBits() != ARGB_8bit) || !pSource->HasChannel(IMAGE_OPACITY) ||
		(pSource->GetColourOrder() != pDest->GetColourOrder()))
	{
		return false;
	}

	//An image with an ignored channel (e.g. RGBX) has alpha bits but no opacity channel.
	bDestOpacity = pDest->HasChannel(IMAGE_OPACITY);
	if (bDestOpacity && (pDest->GetAlphaBits() != ARGB_8bit))
	{
		return false;
	}

	cSourceFormatHelper.Init(pSource->GetColourFormat(), pSource->GetColourOrder(), pSource->GetColourBits(), pSource->GetAlphaBits());
	cDestFormatHelper.Init(pDest->GetColourFormat(), pDest->GetColourOrder(), pDest->GetColourBits(), pDest->GetAlphaBits());
	cContext.Init(pSource, pDest, &cSourceFormatHelper, &cDestFormatHelper);

	//The source pixels that land inside the destination.
	iLeft = (iDestX < 0) ? -iDestX : 0;
	iTop = (iDestY < 0) ? -iDestY : 0;
	iRight = (int32)pSource->GetWidth();
	if (iDestX + iRight > (int32)pDest->GetWidth())
	{
		iRight = (int32)pDest->GetWidth() - iDestX;
	}
	iBottom = (int32)pSource->GetHeight();
	if (iDestY + iBottom > (int32)pDest->GetHeight())
	{
		iBottom = (int32)pDest->GetHeight() - iDestY;
	}
	if (pcClip)
	{
		if (pcClip->GetLeft() - iDestX > iLeft)
		{
			iLeft = pcClip->GetLeft() - iDestX;
		}
		if (pcClip->GetTop() - iDestY > iTop)
		{
			iTop = pcClip->GetTop() - iDestY;
		}
		if (pcClip->GetRight() - iDestX < iRight)
		{
			iRight = pcClip->GetRight() - iDestX;
		}
		if (pcClip->GetBottom() - iDestY < iBottom)
		{
			iBottom = pcClip->GetBottom() - iDestY;
		}
	}

	if ((iLeft >= iRight) || (iTop >= iBottom))
	{
		return true;
	}

	puiSourceData = (uint8*)pSource->GetData();
	puiDestData = (uint8*)pDest->GetData();
	for (y = (uint32)iTop; y < (uint32)iBottom; y++)
	{
		puiSourcePixel = &puiSourceData[y * cContext.miSourceRowStride + iLeft * cContext.miSourcePixelStride];
		puiDestPixel = &puiDestData[((int32)y + iDestY) * cContext.miDestRowStride + (iLeft + iDestX) * cContext.miDestPixelStride];
		for (x = (size)iLeft; x < (size)iRight; x++)
		{
			//An opaque pixel is copied and an empty one (no colour and no opacity) leaves the destination as it is, which
			//is what blending them gives.  A transparent pixel with colour still adds its colour.
			uiAlpha = puiSourcePixel[cContext.muiSourceAlphaOffset];
			puiSourceColour = &puiSourcePixel[cContext.muiSourceColourOffset];
			puiDestColour = &puiDestPixel[cContext.muiDestColourOffset];
			if (uiAlpha == 255)
			{
				puiDestColour[0] = puiSourceColour[0];
				puiDestColour[1] = puiSourceColour[1];
				puiDestColour[2] = puiSourceColour[2];
				if (bDestOpacity)
				{
					puiDestPixel[cContext.muiDestAlphaOffset] = 255;
				}
			}
			else if ((uiAlpha != 0) || (puiSourceColour[0] != 0) || (puiSourceColour[1] != 0) || (puiSourceColour[2] != 0))
			{
				uiInverseAlpha = 255 - uiAlpha;
				puiDestColour[0] = BlendPremultipliedByte(puiSourceColour[0], puiDestColour[0], uiInverseAlpha);
				puiDestColour[1] = BlendPremultipliedByte(puiSourceColour[1], puiDestColour[1], uiInverseAlpha);
				puiDestColour[2] = BlendPremultipliedByte(puiSourceColour[2], puiDestColour[2], uiInverseAlpha);
				if (bDestOpacity)
				{
					puiDestPixel[cContext.muiDestAlphaOffset] = BlendPremultipliedByte(uiAlpha, puiDestPixel[cContext.muiDestAlphaOffset], uiInverseAlpha);
				}
			}

			puiSourcePixel += cContext.miSourcePixelStride;
			puiDestPixel += cContext.miDestPixelStride;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> PremultiplyImageCel(Ptr<CImageCel> pCel)
{
	Ptr<CImage>				pSource;
	Ptr<CImage>				pImage;
	Ptr<CImageCel>			pPremultiplied;
	CColourFormatHelper		cFormatHelper;
	CImageBlitterContext	cContext;
	uint8*					puiData;
	uint8*					puiPixel;
	uint8*					puiColour;
	size					uiAlpha;
	uint32					x;
	uint32					y;
	size					i;

	pSource = pCel->GetSourceImage();
	if (pSource.IsNull() || (pSource->GetColourBits() != CRGB_24bit) || (pSource->GetAlphaBits() != ARGB_8bit) || !pSource->HasChannel(IMAGE_OPACITY))
	{
		return NULL;
	}

	pImage = OLMallocNoI<CImage>(LT_Transient);
	pImage->Copy(pSource);
	cFormatHelper.Init(pImage->GetColourFormat(), pImage->GetColourOrder(), pImage->GetColourBits(), pImage->GetAlphaBits());
	cContext.Init(pImage, pImage, &cFormatHelper, &cFormatHelper);
	puiData = (uint8*)pImage->GetData();
	for (y = 0; y < pImage->GetHeight(); y++)
	{
		for (x = 0; x < pImage->GetWidth(); x++)
		{
			puiPixel = &puiData[y * cContext.miSourceRowStride + x * cContext.miSourcePixelStride];
			uiAlpha = puiPixel[cContext.muiSourceAlphaOffset];
			puiColour = &puiPixel[cContext.muiSourceColourOffset];
			for (i = 0; i < 3; i++)
			{
				puiColour[i] = (uint8)((puiColour[i] * uiAlpha + 127) / 255);
			}
		}
	}
	pImage->Changed();

	pPremultiplied = OTMalloc<CImageCel>(pImage);
	pPremultiplied->SetSubImage(pCel->GetSubImage());
	return pPremultiplied;
}
