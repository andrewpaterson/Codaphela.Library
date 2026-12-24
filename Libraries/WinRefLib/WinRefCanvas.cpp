/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/Objects.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageCopier.h"
#include "SupportLib/ImagePremultipliedBlend.h"
#include "WindowLib/Canvas.h"
#include "WinRefWindowFactory.h"
#include "WinRefCanvas.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: mcDraw is made with mpcImage, NULL until then.
void CWinRefCanvas::Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory)
{
	CNativeCanvas::Init(pcCanvas, pcWindowFactory);
	mpcImage = NULL;
	msLastColour = 0xffffffff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::Kill(void)
{
	//The image is held by the canvas, like the X11 and GDI canvases' images.
	if (mpcImage)
	{
		mcDraw.Kill();
		mpcImage = NULL;
	}
	SetImage(NULL);
	CNativeCanvas::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefCanvas::CreateNativeCanvas(void)
{
	//This is split from .Init() so that it can fail on its own.

	SInt32Vec2		sSize;
	EColourFormat	eColourFormat;
	EColourOrder	eColourOrder;
	ERGBColourBits	eColourBits;
	ERGBAlphaBits	eAlphaBits;
	Ptr<CImage>		pImage;

	sSize = mpcCanvas->GetNativeSize();

	eColourFormat = mpcCanvas->GetColourFormat();
	eColourOrder = mpcCanvas->GetColourOrder();
	eColourBits = mpcCanvas->GetColourBits();
	eAlphaBits = mpcCanvas->GetAlphaBits();

	pImage = OTMalloc<CImage>(sSize.x, sSize.y, eColourFormat, eColourOrder, eColourBits, eAlphaBits);
	if (pImage.IsNull())
	{
		SetSize(-1, -1);
		return false;
	}

	pImage->Black();
	SetImage(pImage);
	mpcImage = &pImage;

	SetSize(sSize.x, sSize.y);
	mcDraw.Init(mpcImage);

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As much of the source as fits, from the top left, as the other native
// canvases copy.  Not while either's pixels are lent.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::CopyCanvas(CNativeCanvas* pcSourceCanvas)
{
	CWinRefCanvas*	pcRefSource;
	CInt32Rect		cSource;
	uint32			uiWidth;
	uint32			uiHeight;

	pcRefSource = (CWinRefCanvas*)pcSourceCanvas;
	if (IsLent() || ((pcRefSource != NULL) && pcRefSource->IsLent()))
	{
		return;
	}
	if ((pcRefSource == NULL) || (pcRefSource->mpcImage == NULL) || (mpcImage == NULL))
	{
		return;
	}
	if (!mpcImage->IsSameFormat(pcRefSource->mpcImage))
	{
		gcLogger.Error2(__METHOD__, " Cannot copy canvas, the source and destination image formats do not match.", NULL);
		return;
	}

	uiWidth = (mpcImage->GetWidth() < pcRefSource->mpcImage->GetWidth()) ? mpcImage->GetWidth() : pcRefSource->mpcImage->GetWidth();
	uiHeight = (mpcImage->GetHeight() < pcRefSource->mpcImage->GetHeight()) ? mpcImage->GetHeight() : pcRefSource->mpcImage->GetHeight();
	if ((uiWidth == 0) || (uiHeight == 0))
	{
		return;
	}
	cSource.Init(0, 0, (int32)uiWidth, (int32)uiHeight);
	CImageCopier::Copy(pcRefSource->mpcImage, mpcImage, 0, 0, &cSource);
}


//////////////////////////////////////////////////////////////////////////
//
// As CNativeCanvas::BeginPixels, with pcArea poisoned first.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CWinRefCanvas::BeginPixels(CInt32Rect* pcArea)
{
	Ptr<CImage>	pImage;

	if (IsLent())
	{
		return NULL;
	}
	pImage = CNativeCanvas::BeginPixels(pcArea);
	if (pImage.IsNotNull())
	{
		Poison(pcArea);
	}
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CWinRefCanvas::ReadPixels(CInt32Rect* pcArea)
{
	if (IsLent())
	{
		return NULL;
	}
	return CNativeCanvas::ReadPixels(pcArea);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the canvas's pixels are lent, counting it as a misuse if they
// are: whatever asked is not done.
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefCanvas::IsLent(void)
{
	if (!mbPixelsLent)
	{
		return false;
	}
	((CWinRefWindowFactory*)GetFactory())->CountPixelsMisuse();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Fills pcArea (cut to the canvas) with a check: in one pixel every byte
// is 0xFF, 0x00, 0xFF..., in the next 0x00, 0xFF, 0x00..., so no colour a
// drawer writes is likely to match it, and an unwritten pixel shows.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::Poison(CInt32Rect* pcArea)
{
	CInt32Rect	cArea;
	uint8*		puiData;
	uint8*		puiPixel;
	size		uiWidth;
	size		uiPixelBytes;
	size		uiByte;
	int32		x;
	int32		y;

	if ((mpcImage == NULL) || (mpcImage->GetWidth() == 0) || (mpcImage->GetHeight() == 0))
	{
		return;
	}
	cArea.Init(0, 0, (int32)mpcImage->GetWidth(), (int32)mpcImage->GetHeight());
	cArea.ClipTo(pcArea);
	puiData = (uint8*)mpcImage->GetData();
	uiWidth = mpcImage->GetWidth();
	uiPixelBytes = (size)(mpcImage->GetByteSize() / ((lsize)uiWidth * mpcImage->GetHeight()));
	for (y = cArea.GetTop(); y < cArea.GetBottom(); y++)
	{
		for (x = cArea.GetLeft(); x < cArea.GetRight(); x++)
		{
			puiPixel = &puiData[((lsize)y * uiWidth + (lsize)x) * uiPixelBytes];
			for (uiByte = 0; uiByte < uiPixelBytes; uiByte++)
			{
				puiPixel[uiByte] = (((x + y + (int32)uiByte) & 1) == 0) ? 0xFF : 0x00;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::Clear(void)
{
	if (!IsLent())
	{
		CNativeCanvas::Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::Clear(CInt32Rect* pcRect)
{
	if (!IsLent())
	{
		CNativeCanvas::Clear(pcRect);
	}
}



//////////////////////////////////////////////////////////////////////////
//
// The canvas's pixels, for the window's frames and presents.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CWinRefCanvas::GetNativeImage(void) const
{
	return GetImage();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::DrawBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour)
{
	if (IsLent())
	{
		return;
	}
	SetColour(sColour);
	mcDraw.DrawBox(pcRectangle, bFilled);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::DrawPixel(int iX, int iY, ARGB32 sColour)
{
	if (IsLent())
	{
		return;
	}
	SetColour(sColour);
	mcDraw.DrawPixel(iX, iY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip)
{
	CWinRefCanvas*	pcRefSource;
	CInt32Rect		cDest;
	CInt32Rect		cCanvas;
	CInt32Rect		cSource;

	pcRefSource = (CWinRefCanvas*)pcSource;
	if (IsLent() || ((pcRefSource != NULL) && pcRefSource->IsLent()))
	{
		return;
	}
	if ((pcRefSource == NULL) || (pcRefSource->mpcImage == NULL) || (mpcImage == NULL))
	{
		return;
	}

	if (pcRefSource->mpcCanvas->IsTransparent())
	{
		//What the transparent canvas didn't cover must show through so it is blended rather than copied.
		BlendPremultipliedImage(pcRefSource->mpcImage, mpcImage, iX, iY, pcClip);
		return;
	}

	//A canvas in another format can't be drawn onto this (as a cel blitter wouldn't).
	if (!mpcImage->IsSameFormat(pcRefSource->mpcImage))
	{
		gcLogger.Error2(__METHOD__, " Cannot draw canvas, the source and destination image formats do not match.", NULL);
		return;
	}

	//Only the part of the source inside the clip and this canvas is copied.
	cDest.Init(iX, iY, iX + pcRefSource->mpcImage->GetWidth(), iY + pcRefSource->mpcImage->GetHeight());
	if (pcClip)
	{
		cDest.ClipTo(pcClip);
	}
	cCanvas.Init(0, 0, mpcImage->GetWidth(), mpcImage->GetHeight());
	cDest.ClipTo(&cCanvas);
	if ((cDest.GetWidth() <= 0) || (cDest.GetHeight() <= 0))
	{
		return;
	}

	cSource.Init(cDest.GetLeft() - iX, cDest.GetTop() - iY, cDest.GetRight() - iX, cDest.GetBottom() - iY);
	CImageCopier::Copy(pcRefSource->mpcImage, mpcImage, cDest.GetLeft(), cDest.GetTop(), &cSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::SetColour(ARGB32 sColour)
{
	CImageColourRGB		cColour;
	CImageColourARGB	cAlphaColour;
	float				r;
	float				g;
	float				b;
	uint32				uiRed;
	uint32				uiGreen;
	uint32				uiBlue;
	uint32				uiAlpha;

	if (sColour != msLastColour)
	{
		if (mpcImage->HasChannel(IMAGE_OPACITY))
		{
			//A canvas with opacity (a transparent canvas) holds its colours multiplied by their opacity.
			Get32BitColour(&uiRed, &uiGreen, &uiBlue, &uiAlpha, sColour);
			uiRed = (uiRed * uiAlpha + 127) / 255;
			uiGreen = (uiGreen * uiAlpha + 127) / 255;
			uiBlue = (uiBlue * uiAlpha + 127) / 255;
			cAlphaColour.Init(uiAlpha / 255.0f, uiRed / 255.0f, uiGreen / 255.0f, uiBlue / 255.0f);
			mcDraw.SetColour(&cAlphaColour);
		}
		else
		{
			Get32BitColour(&r, &g, &b, sColour);
			cColour.Init(r, g, b);
			mcDraw.SetColour(&cColour);
		}
		msLastColour = sColour;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefCanvas::DrawCel(int iX, int iY, Ptr<CImageCel> pSource, CInt32Rect* pcClip)
{
	if (IsLent())
	{
		return true;
	}
	CheckDrawnCel(pSource);
	return CNativeCanvas::DrawCel(iX, iY, pSource, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefCanvas::DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pSource, CInt32Rect* pcClip)
{
	if (IsLent())
	{
		return true;
	}
	CheckDrawnCel(pSource);
	return CNativeCanvas::DrawCel(iX, iY, iWidth, iHeight, pSource, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the cel's pixels changed without its image's stamp changing
// (CWinRefWindowFactory::CheckDrawnSource).
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::CheckDrawnCel(Ptr<CImageCel> pCel)
{
	if (pCel.IsNull())
	{
		return;
	}
	((CWinRefWindowFactory*)GetFactory())->CheckDrawnSource(&pCel, pCel->GetSourceImage(), &pCel->GetSubImage()->mcImageRect);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefCanvas::DrawMaps(Ptr<CMaps> pMaps, CInt32Rect* pcClip)
{
	if (IsLent())
	{
		return true;
	}
	return CNativeCanvas::DrawMaps(pMaps, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefCanvas::DrawImage(int iX, int iY, Ptr<CImage> pSourceImage)
{
	if (IsLent())
	{
		return;
	}
	((CWinRefWindowFactory*)GetFactory())->CheckDrawnSource(&pSourceImage, pSourceImage, NULL);
	CImageCopier::Copy(pSourceImage, mpcImage, iX, iY);
}

