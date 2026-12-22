/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2025 Andrew Paterson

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
#include "SupportLib/ImageCelBlitterCache.h"
#include "NativeWindowFactory.h"
#include "Canvas.h"
#include "NativeCanvas.h"
#include "StandardLib/Objects.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory)
{
	CNativeComponent::Init(pcWindowFactory);
	mpcCanvas = pcCanvas;
	msSize.Init(-1, -1);
	mbPixelsLent = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::Kill(void)
{
	mpcCanvas = NULL;
	CNativeComponent::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Lends the canvas's pixels: an image of its size and colour format whose
// top left is the canvas's, of which only pcArea (in the canvas, right and
// bottom exclusive) is the caller's to write, all of it, until EndPixels.
// NULL if the canvas has no pixels or they are already lent.  Here, the
// canvas's own image.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CNativeCanvas::BeginPixels(CInt32Rect* pcArea)
{
	Ptr<CImage>	pImage;

	if (mbPixelsLent)
	{
		gcLogger.Error2(__METHOD__, " The canvas's pixels are already lent (BeginPixels without EndPixels).", NULL);
		return NULL;
	}
	pImage = GetImage();
	if (pImage.IsNull())
	{
		return NULL;
	}
	mbPixelsLent = true;
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels BeginPixels lent are the canvas's again.
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::EndPixels(void)
{
	if (!mbPixelsLent)
	{
		gcLogger.Error2(__METHOD__, " The canvas's pixels weren't lent (EndPixels without BeginPixels).", NULL);
		return;
	}
	mbPixelsLent = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of the canvas's pixels in pcArea (all of them if NULL), cut to
// the canvas, in its colour format; NULL if none are left.  Not while its
// pixels are lent.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CNativeCanvas::ReadPixels(CInt32Rect* pcArea)
{
	Ptr<CImage>	pImage;
	Ptr<CImage>	pDest;
	CInt32Rect	cRead;
	uint8*		puiSource;
	uint8*		puiDest;
	size		uiPixelBytes;
	size		uiWidth;
	size		uiRowBytes;
	int32		y;

	if (mbPixelsLent)
	{
		gcLogger.Error2(__METHOD__, " Can't read the canvas's pixels while they are lent.", NULL);
		return NULL;
	}
	pImage = GetImage();
	if (pImage.IsNull() || (pImage->GetWidth() == 0) || (pImage->GetHeight() == 0))
	{
		return NULL;
	}
	cRead.Init(0, 0, (int32)pImage->GetWidth(), (int32)pImage->GetHeight());
	if (pcArea)
	{
		cRead.ClipTo(pcArea);
	}
	if ((cRead.GetWidth() <= 0) || (cRead.GetHeight() <= 0))
	{
		return NULL;
	}

	pDest = OTMalloc<CImage>((uint32)cRead.GetWidth(), (uint32)cRead.GetHeight(), pImage);
	uiWidth = pImage->GetWidth();
	uiPixelBytes = (size)(pImage->GetByteSize() / ((lsize)uiWidth * pImage->GetHeight()));
	uiRowBytes = (size)cRead.GetWidth() * uiPixelBytes;
	puiSource = (uint8*)pImage->GetData();
	puiDest = (uint8*)pDest->GetData();
	for (y = cRead.GetTop(); y < cRead.GetBottom(); y++)
	{
		memcpy(puiDest, &puiSource[((lsize)y * uiWidth + (lsize)cRead.GetLeft()) * uiPixelBytes], uiRowBytes);
		puiDest += uiRowBytes;
	}
	return pDest;
}


//////////////////////////////////////////////////////////////////////////
//
// The image of the native canvas's pixels (it doesn't own them), held by the
// canvas: a CPointer is a field of an object or on the stack, so the native
// canvas (which is neither) doesn't hold it.  NULL releases it; do that before
// the pixels are freed.
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::SetImage(Ptr<CImage> pImage)
{
	if (mpcCanvas)
	{
		mpcCanvas->mpNativeImage = pImage;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CNativeCanvas::GetImage(void) const
{
	if (mpcCanvas)
	{
		return mpcCanvas->mpNativeImage;
	}
	return Ptr<CImage>();
}


//////////////////////////////////////////////////////////////////////////
//
// Sets every channel to zero; black, and transparent if the canvas has an
// opacity channel.  Native canvases without an image must override this.
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::Clear(void)
{
	Ptr<CImage>	pImage;

	pImage = GetImage();
	if (pImage.IsNotNull())
	{
		pImage->Black();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcRect (right and bottom exclusive) is made empty: black, and wholly
// transparent where the canvas has opacity.
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::Clear(CInt32Rect* pcRect)
{
	Ptr<CImage>	pImage;
	CInt32Rect	cClear;
	uint8*		puiData;
	size		uiWidth;
	size		uiPixelBytes;
	int32		y;

	pImage = GetImage();
	if (pImage.IsNull() || (pImage->GetWidth() == 0) || (pImage->GetHeight() == 0))
	{
		return;
	}
	cClear.Init(0, 0, (int32)pImage->GetWidth(), (int32)pImage->GetHeight());
	cClear.ClipTo(pcRect);
	if ((cClear.GetWidth() <= 0) || (cClear.GetHeight() <= 0))
	{
		return;
	}

	puiData = (uint8*)pImage->GetData();
	uiWidth = pImage->GetWidth();
	uiPixelBytes = pImage->GetByteSize() / (uiWidth * pImage->GetHeight());
	for (y = cClear.GetTop(); y < cClear.GetBottom(); y++)
	{
		memset(&puiData[((lsize)y * uiWidth + (lsize)cClear.GetLeft()) * uiPixelBytes], 0, (size)cClear.GetWidth() * uiPixelBytes);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the cel with its top left at iX, iY, cut to pcClip (if not NULL)
// and the canvas, blended by its opacity if it has any, through a blitter
// onto the canvas's image.  The image keeps the blitters that draw onto it,
// so a new image (the canvas resized) starts with new blitters.  False if
// the cel can't be blitted.
//
//////////////////////////////////////////////////////////////////////////
bool CNativeCanvas::DrawCel(int iX, int iY, Ptr<CImageCel> pSource, CInt32Rect* pcClip)
{
	Ptr<CImage>			pImage;
	Ptr<CImageBlitter>	pBlitter;

	pImage = GetImage();
	if (pSource.IsNull() || pImage.IsNull())
	{
		return true;
	}
	pBlitter = pImage->GetBlitterCache()->CreateImageBlitter(pSource);
	if (pBlitter.IsNull())
	{
		return false;
	}
	return pBlitter->Blit(iX, iY, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
// As DrawCel, the cel stretched (or shrunk) to iWidth by iHeight.
//
//////////////////////////////////////////////////////////////////////////
bool CNativeCanvas::DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pSource, CInt32Rect* pcClip)
{
	Ptr<CImage>			pImage;
	Ptr<CImageBlitter>	pBlitter;

	pImage = GetImage();
	if (pSource.IsNull() || pImage.IsNull())
	{
		return true;
	}
	pBlitter = pImage->GetBlitterCache()->CreateSizingImageBlitter(pSource);
	if (pBlitter.IsNull())
	{
		return false;
	}
	return pBlitter->Blit(iX, iY, iWidth, iHeight, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
// Blits the maps' viewport onto the canvas's image, its top left at the
// canvas's, cut to pcClip if it isn't NULL.  The maps' blitters are kept by
// the image they blit onto (CMaps::SetCacheAndViewport), made as needed.
//
//////////////////////////////////////////////////////////////////////////
bool CNativeCanvas::DrawMaps(Ptr<CMaps> pMaps, CInt32Rect* pcClip)
{
	Ptr<CImage>	pImage;

	pImage = GetImage();
	if (pMaps.IsNull() || pImage.IsNull())
	{
		return true;
	}
	pMaps->SetCacheAndViewport(pImage->GetBlitterCache(), pImage);
	if (!pMaps->HasCelBlitters())
	{
		if (!pMaps->CreateCelBlitters())
		{
			return false;
		}
	}
	return pMaps->Blit(false, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CNativeCanvas::GetSize(void) const
{
	return msSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeCanvas::SetSize(int x, int y)
{
	msSize.Init(x, y);
}

