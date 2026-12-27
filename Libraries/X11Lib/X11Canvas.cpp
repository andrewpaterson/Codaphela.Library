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
#include <stdlib.h>
#include "StandardLib/Objects.h"
#include "SupportLib/ImageCopier.h"
#include "WindowLib/Canvas.h"
#include "X11WindowFactory.h"
#include "X11Canvas.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11Canvas::Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory)
{
	CNativeCanvas::Init(pcCanvas, pcWindowFactory);
	mpuiPixelData = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11Canvas::Kill(void)
{
	//The image owns the pixels; whoever else holds it keeps them.
	SetImage(NULL);
	mpuiPixelData = NULL;
	CNativeCanvas::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CWinGDICanvas', for another window system: only one of the two is ever built.
bool CX11Canvas::CreateNativeCanvas(void)
{
	//This is split from .Init() so that it can fail on its own.

	SInt32Vec2	sSize;
	Ptr<CImage>	pImage;

	sSize = mpcCanvas->GetNativeSize();
	if ((sSize.x <= 0) || (sSize.y <= 0))
	{
		SetSize(-1, -1);
		return false;
	}

	//B, G, R, X as the window's XImage reads them.  A transparent canvas uses X for its opacity and, like the reference
	//canvas, holds its colours multiplied by it.  The pixels start all zero; black, and transparent if the canvas is.
	if (mpcCanvas->IsTransparent())
	{
		pImage = OTMalloc<CImage>(sSize.x, sSize.y, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_OPACITY, CHANNEL_STOP);
	}
	else
	{
		pImage = OTMalloc<CImage>(sSize.x, sSize.y, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_IGNORED, CHANNEL_STOP);
	}
	if (pImage.IsNull() || (pImage->GetData() == NULL))
	{
		SetSize(-1, -1);
		return false;
	}
	pImage->Black();
	mpuiPixelData = (uint8*)pImage->GetData();
	SetImage(pImage);
	SetSize(sSize.x, sSize.y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// For the window's present (CX11Window) only: nothing else reads a
// canvas's pixels but through ReadPixels.
//
//////////////////////////////////////////////////////////////////////////
uint8* CX11Canvas::GetPixelData(void) const
{
	return mpuiPixelData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11Canvas::CopyCanvas(CNativeCanvas* pcSourceCanvas)
{
	CX11Canvas*	pcX11Source;
	SInt32Vec2	sSize;
	int			y;

	if (!pcSourceCanvas)
	{
		return;
	}

	pcX11Source = (CX11Canvas*)pcSourceCanvas;
	if ((pcX11Source->mpuiPixelData == NULL) || (mpuiPixelData == NULL))
	{
		return;
	}

	sSize.x = (msSize.x < pcX11Source->msSize.x) ? msSize.x : pcX11Source->msSize.x;
	sSize.y = (msSize.y < pcX11Source->msSize.y) ? msSize.y : pcX11Source->msSize.y;

	for (y = 0; y < sSize.y; y++)
	{
		memcpy(&((uint32*)mpuiPixelData)[y * msSize.x], &((uint32*)pcX11Source->mpuiPixelData)[y * pcX11Source->msSize.x], sSize.x * sizeof(uint32));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11Canvas::DrawBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour)
{
	DrawPixelBox(pcRectangle, bFilled, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11Canvas::DrawPixel(int iX, int iY, ARGB32 sColour)
{
	CInt32Rect	cPixel;

	cPixel.Init(iX, iY, iX, iY);
	DrawPixelBox(&cPixel, true, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11Canvas::DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip)
{
	DrawPixelCanvas(iX, iY, pcSource, pcClip);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CWinGDICanvas', for another window system: only one of the two is ever built.
void CX11Canvas::DrawImage(int iX, int iY, Ptr<CImage> pSource)
{
	if (pSource.IsNull() || GetImage().IsNull())
	{
		return;
	}

	CImageCopier::Copy(pSource, GetImage(), iX, iY);
}

