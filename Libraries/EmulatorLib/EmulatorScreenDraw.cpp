/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorLib

Codaphela EmulatorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageCel.h"
#include "WindowLib/Canvas.h"
#include "EmulatorScreen.h"
#include "EmulatorScreenDraw.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorScreenDraw::Init(ARGB32 sBackground)
{
	PreInit();

	CCanvasDraw::Init();
	OLMallocHeld<CImageCanvasDraw>(Lifetime(), mpImageDraw, Ptr<CImageCel>(), false);
	mpImageDraw->SetCelAlignment(CSH_Center, CSV_Center);
	msBackground = sBackground;
	mpcScreen = NULL;
	muiFrames = 0;
	mbSignal = false;
	muiScale = 0;
	mbScaledStale = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorScreenDraw::Class(void)
{
	CCanvasDraw::Class();
	M_Pointer(mpImageDraw);
	M_Pointer(mpImage);
	M_Pointer(mpScaled);
	U_UInt32(muiScale);
	U_Bool(mbScaledStale);
	U_UInt32(msBackground);
	U_Pointer(mpcScreen);
	U_UInt64(muiFrames);
	U_Bool(mbSignal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorScreenDraw::Free(void)
{
	CCanvasDraw::Free();
}


bool CEmulatorScreenDraw::Save(CObjectWriter* pcFile) { return false; }
bool CEmulatorScreenDraw::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// The background, then the frame over it if there is a picture.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorScreenDraw::Draw(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;

	if (!pCanvas->IsValid())
	{
		return true;
	}

	//DrawBox includes the right and bottom edges of its rectangle.
	sSize = pCanvas->GetActualSize();
	sSize.x--;
	sSize.y--;
	cRect.Init(sSize);
	pCanvas->DrawBox(&cRect, true, msBackground);
	if (mbSignal && mpImage.IsNotNull())
	{
		Scale(pCanvas->GetActualSize());
		return mpImageDraw->Draw(pCanvas);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many times as big as the frame fits sSize, at least once: Scale's
// and PicturePoint's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CEmulatorScreenDraw::FitScale(SInt32Vec2 sSize)
{
	uint32	uiWidth;
	uint32	uiHeight;
	uint32	uiScale;

	if ((sSize.x <= 0) || (sSize.y <= 0))
	{
		return 1;
	}
	uiWidth = (uint32)mpImage->GetWidth();
	uiHeight = (uint32)mpImage->GetHeight();
	uiScale = (uint32)sSize.x / uiWidth;
	if ((uint32)sSize.y / uiHeight < uiScale)
	{
		uiScale = (uint32)sSize.y / uiHeight;
	}
	return (uiScale < 1) ? 1 : uiScale;
}


//////////////////////////////////////////////////////////////////////////
//
// The cel is the frame as many times as big as fits sSize (at least once),
// each pixel a square of them.  Made again when the frame or the scale
// changes.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorScreenDraw::Scale(SInt32Vec2 sSize)
{
	uint32			uiWidth;
	uint32			uiHeight;
	uint32			uiScale;
	uint32			uiScaledWidth;
	uint32*			puiSource;
	uint32*			puiRow;
	uint32*			puiDest;
	uint32			x;
	uint32			y;
	uint32			i;

	uiWidth = (uint32)mpImage->GetWidth();
	uiHeight = (uint32)mpImage->GetHeight();
	uiScale = FitScale(sSize);

	if (uiScale != muiScale)
	{
		muiScale = uiScale;
		if (uiScale == 1)
		{
			mpScaled = NULL;
			mpImageDraw->SetCel(OLMalloc<CImageCel>(Lifetime(), mpImage));
		}
		else
		{
			OLMallocHeld<CImage>(Lifetime(), mpScaled, (int)(uiWidth * uiScale), (int)(uiHeight * uiScale), PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_IGNORED, CHANNEL_STOP);
			mpImageDraw->SetCel(OLMalloc<CImageCel>(Lifetime(), mpScaled));
		}
		mbScaledStale = true;
	}
	if (!mbScaledStale || mpScaled.IsNull())
	{
		mbScaledStale = false;
		return;
	}

	uiScaledWidth = uiWidth * uiScale;
	puiSource = (uint32*)mpImage->GetData();
	puiDest = (uint32*)mpScaled->GetData();
	for (y = 0; y < uiHeight; y++)
	{
		puiRow = puiDest;
		for (x = 0; x < uiWidth; x++)
		{
			for (i = 0; i < uiScale; i++)
			{
				*puiDest++ = puiSource[x];
			}
		}
		for (i = 1; i < uiScale; i++)
		{
			memcpy(puiDest, puiRow, uiScaledWidth * sizeof(uint32));
			puiDest += uiScaledWidth;
		}
		puiSource += uiWidth;
	}
	mbScaledStale = false;
}


//////////////////////////////////////////////////////////////////////////
//
// What is around the picture, for an emulator with no theme when this was
// made.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorScreenDraw::SetBackground(ARGB32 sBackground)
{
	msBackground = sBackground;
}


//////////////////////////////////////////////////////////////////////////
//
// The screen whose frames are shown, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CEmulatorScreenDraw::SetScreen(CEmulatorScreen* pcScreen)
{
	mpcScreen = pcScreen;
	muiFrames = 0;
	mbSignal = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The screen's new frame into the image (made again at the frame's size
// if that has changed).  True if what is shown has changed.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorScreenDraw::Update(void)
{
	uint32	uiWidth;
	uint32	uiHeight;
	uint32	uiImageWidth;
	uint32	uiImageHeight;
	uint64	uiFrames;
	bool	bSignal;

	if (!mpcScreen)
	{
		bSignal = mbSignal;
		mbSignal = false;
		return bSignal;
	}
	uiFrames = mpcScreen->NumFrames();
	if ((uiFrames == muiFrames) && (mbSignal == mpcScreen->IsSignal()))
	{
		return false;
	}

	uiImageWidth = mpImage.IsNotNull() ? (uint32)mpImage->GetWidth() : 0;
	uiImageHeight = mpImage.IsNotNull() ? (uint32)mpImage->GetHeight() : 0;
	bSignal = mpcScreen->GetFrame(mpImage.IsNotNull() ? (uint32*)mpImage->GetData() : NULL, uiImageWidth, uiImageHeight, &uiWidth, &uiHeight);
	if (bSignal && ((uiWidth != uiImageWidth) || (uiHeight != uiImageHeight)))
	{
		OLMallocHeld<CImage>(Lifetime(), mpImage, (int)uiWidth, (int)uiHeight, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, IMAGE_IGNORED, CHANNEL_STOP);
		mpScaled = NULL;
		muiScale = 0;
		bSignal = mpcScreen->GetFrame((uint32*)mpImage->GetData(), uiWidth, uiHeight, &uiWidth, &uiHeight);
	}
	muiFrames = uiFrames;
	mbSignal = bSignal;
	mbScaledStale = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the picture's top left is in a canvas of sCanvasSize, as Draw puts
// it, and how many of the canvas's pixels one of its is.  Only while there
// is a picture.
//
//////////////////////////////////////////////////////////////////////////
int CEmulatorScreenDraw::PicturePlace(SInt32Vec2 sCanvasSize, int* piLeft, int* piTop)
{
	int	iScale;

	iScale = (int)FitScale(sCanvasSize);
	*piLeft = (sCanvasSize.x - (int)mpImage->GetWidth() * iScale) / 2;
	*piTop = (sCanvasSize.y - (int)mpImage->GetHeight() * iScale) / 2;
	return iScale;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether (x, y) of a canvas of sCanvasSize is on the picture, not the
// background around it.  False while there is no picture.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorScreenDraw::InPicture(SInt32Vec2 sCanvasSize, int x, int y)
{
	int	iScale;
	int	iLeft;
	int	iTop;

	if (!mbSignal || mpImage.IsNull() || !mpcScreen)
	{
		return false;
	}
	iScale = PicturePlace(sCanvasSize, &iLeft, &iTop);
	return (x >= iLeft) && (x < iLeft + (int)mpImage->GetWidth() * iScale) && (y >= iTop) && (y < iTop + (int)mpImage->GetHeight() * iScale);
}


//////////////////////////////////////////////////////////////////////////
//
// The pixel of the computer's picture that is at (x, y) of a canvas of
// sCanvasSize, as Draw puts the picture in it; the nearest pixel of the
// picture if (x, y) is outside it.  A pixel is the program's: where the
// screen shows each one more than once, they are one.
// False while there is no picture.
//
//////////////////////////////////////////////////////////////////////////
bool CEmulatorScreenDraw::PicturePoint(SInt32Vec2 sCanvasSize, int x, int y, int* piX, int* piY)
{
	int	iWidth;
	int	iHeight;
	int	iScale;
	int	iLeft;
	int	iTop;
	int	iRepeat;

	if (!mbSignal || mpImage.IsNull() || !mpcScreen)
	{
		return false;
	}
	iWidth = mpImage->GetWidth();
	iHeight = mpImage->GetHeight();
	iScale = PicturePlace(sCanvasSize, &iLeft, &iTop);
	x -= iLeft;
	y -= iTop;
	x = (x < 0) ? 0 : x / iScale;
	y = (y < 0) ? 0 : y / iScale;
	x = (x >= iWidth) ? iWidth - 1 : x;
	y = (y >= iHeight) ? iHeight - 1 : y;
	iRepeat = (int)mpcScreen->GetPixelRepeat();
	*piX = x / iRepeat;
	*piY = y / iRepeat;
	return true;
}
