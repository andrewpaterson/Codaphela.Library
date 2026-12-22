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
#include "StandardLib/Adler32.h"
#include "WinRefWindow.h"
#include "WinRefCanvas.h"
#include "WinRefClipboard.h"
#include "WinRefWindowFactory.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::Init(CMallocator* pcMallocator, int32 iWidth, int32 iHeight, char* szImagePath)
{
	PreInit();

	CNativeWindowFactory::Init(pcMallocator);
	mcWindowBounds.Init(iWidth, iHeight);
	mszImagePath.Init(szImagePath);
	mszClipboardText.Init();
	mcScreen.Init();
	miMaxWait = -1;
	muiFrameInterval = 1;
	muiPixelsMisuses = 0;
	mcDrawnSources.Init();
	muiMissedChanges = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::Class(void)
{
	CNativeWindowFactory::Class();

	U_Data(CInt32Rect, mcWindowBounds);
	U_String(mszImagePath);
	U_String(mszClipboardText);
	U_Unknown(CWinRefScreen, mcScreen);
	U_Int64(miMaxWait);
	U_UInt32(muiFrameInterval);
	U_UInt32(muiPixelsMisuses);
	U_Unknown(CMapDrawnSources, mcDrawnSources);
	U_UInt32(muiMissedChanges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::Free(void)
{
	mcDrawnSources.Kill();
	mcScreen.Kill();
	mszClipboardText.Kill();
	mszImagePath.Kill();
	CNativeWindowFactory::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNativeWindow* CWinRefWindowFactory::CreateNativeWindow(CWindow* pcWindow)
{
	CWinRefWindow*	pcNativeWindow;

	pcNativeWindow = NativeMalloc<CWinRefWindow>();
	pcNativeWindow->Init(pcWindow, this, &mcWindowBounds, mszImagePath.Text());

	return pcNativeWindow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNativeCanvas* CWinRefWindowFactory::CreateNativeCanvas(CCanvas* pcCanvas)
{
	CWinRefCanvas*	pcNativeCanvas;
	bool			bResult;

	pcNativeCanvas = NativeMalloc<CWinRefCanvas>();
	pcNativeCanvas->Init(pcCanvas, this);
	bResult = pcNativeCanvas->CreateNativeCanvas();
	if (!bResult)
	{
		DestroyNativeCanvas(pcNativeCanvas);
		return NULL;
	}
	else
	{
		return pcNativeCanvas;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNativeClipboard* CWinRefWindowFactory::CreateNativeClipboard(CClipboard* pcClipboard)
{
	CWinRefClipboard*	pcNativeClipboard;

	pcNativeClipboard = NativeMalloc<CWinRefClipboard>();
	pcNativeClipboard->Init(pcClipboard, this);
	return pcNativeClipboard;
}


//////////////////////////////////////////////////////////////////////////
//
// The text every one of the factory's clipboards has, empty until one
// sets it.
//
//////////////////////////////////////////////////////////////////////////
CChars* CWinRefWindowFactory::GetClipboardText(void)
{
	return &mszClipboardText;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CWinRefWindowFactory::GetWidth(void) const
{
	return mcWindowBounds.GetWidth();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CWinRefWindowFactory::GetHeight(void) const
{
	return mcWindowBounds.GetHeight();
}


//////////////////////////////////////////////////////////////////////////
//
// The screen the reference windows are on, for floating windows to be
// kept on and for the screen's hash.  Without one it isn't known.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::SetScreenArea(CInt32Rect* pcArea)
{
	mcScreen.SetArea(pcArea);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefWindowFactory::GetScreenArea(CInt32Rect* pcDest)
{
	return mcScreen.GetArea(pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Set before a window is shown.  Waiting, a window sleeps until its next
// frame, tick, caret blink or the like is due, but never longer than
// iMaxWait milliseconds: no event can wake it.  Not waiting, it is ticked
// and painted as fast as it can be.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::SetWaitForEvents(bool bWait, int64 iMaxWait)
{
	miMaxWait = bWait ? iMaxWait : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each present is checked against what the window drew, see
// CWinRefScreen::SetCheck.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::SetCheckPresents(bool bCheck)
{
	mcScreen.SetCheck(bCheck);
}


//////////////////////////////////////////////////////////////////////////
//
// Each present is hashed to szFileName, see CWinRefScreen::SetHash.
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefWindowFactory::SetHashPresents(const char* szFileName, EWinRefHashArea eArea)
{
	return mcScreen.SetHash(szFileName, eArea);
}


//////////////////////////////////////////////////////////////////////////
//
// With an image path, every uiInterval'th frame is saved, from the
// first; 1 saves them all.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::SetFrameInterval(uint32 uiInterval)
{
	muiFrameInterval = (uiInterval > 0) ? uiInterval : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas was drawn on, or its pixels lent or read, while they were lent
// (CWinRefCanvas).  Tests check there were none.
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::CountPixelsMisuse(void)
{
	muiPixelsMisuses++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefWindowFactory::IsFrameSaved(uint64 uiFrame)
{
	return (uiFrame % muiFrameInterval) == 0;
}


int64 CWinRefWindowFactory::GetMaxWait(void) const { return miMaxWait; }
CWinRefScreen* CWinRefWindowFactory::GetScreen(void) { return &mcScreen; }
uint32 CWinRefWindowFactory::NumPixelsMisuses(void) const { return muiPixelsMisuses; }
void CWinRefWindowFactory::ClearPixelsMisuses(void) { muiPixelsMisuses = 0; }


//////////////////////////////////////////////////////////////////////////
//
// Called as pvSource (an image, or a cel of pImage) is drawn.  It counts a
// missed change if pcRect of pImage (all of it if NULL) was drawn before
// with the same change stamp but its pixels now hash differently: they
// were written without the image being told (CImage::Changed).
//
//////////////////////////////////////////////////////////////////////////
void CWinRefWindowFactory::CheckDrawnSource(void* pvSource, Ptr<CImage> pImage, CInt32Rect* pcRect)
{
	SWinRefDrawnSource*	psDrawn;
	bool				bAdded;
	CInt32Rect			cRect;
	CInt32Rect			cBounds;
	uint64				uiChangeStamp;
	uint64				uiHash;
	CAdler32			cAdler;
	const uint8*		puiData;
	size				uiPixelBytes;
	int32				y;

	if (pImage.IsNull() || (pImage->GetConstData() == NULL))
	{
		return;
	}

	cBounds.Init(0, 0, pImage->GetWidth(), pImage->GetHeight());
	cRect.Init(&cBounds);
	if (pcRect)
	{
		cRect.Init(pcRect);
		cRect.ClipTo(&cBounds);
	}
	uiChangeStamp = pImage->GetChangeStamp();
	puiData = (const uint8*)pImage->GetConstData();
	uiPixelBytes = pImage->GetPixelByteStride();
	cAdler.Init();
	if ((uiPixelBytes == 0) || (pImage->GetPixelBitStride() != uiPixelBytes * 8))
	{
		//Pixels smaller than a byte, or not whole bytes: hash it all.
		cAdler.Update(puiData, pImage->GetByteSize());
	}
	else if ((cRect.GetWidth() > 0) && (cRect.GetHeight() > 0))
	{
		for (y = cRect.GetTop(); y < cRect.GetBottom(); y++)
		{
			cAdler.Update(&puiData[((lsize)y * pImage->GetWidth() + cRect.GetLeft()) * uiPixelBytes], (lsize)cRect.GetWidth() * uiPixelBytes);
		}
	}
	uiHash = cAdler.Get();

	psDrawn = mcDrawnSources.FindOrAdd(pvSource, &bAdded);
	if (!bAdded && (psDrawn->pcImage == &pImage) && psDrawn->cRect.Equals(&cRect) && (psDrawn->uiChangeStamp == uiChangeStamp) && (psDrawn->uiHash != uiHash))
	{
		muiMissedChanges++;
	}
	psDrawn->pcImage = &pImage;
	psDrawn->cRect = cRect;
	psDrawn->uiChangeStamp = uiChangeStamp;
	psDrawn->uiHash = uiHash;
}


uint32 CWinRefWindowFactory::NumMissedChanges(void) const { return muiMissedChanges; }
void CWinRefWindowFactory::ClearMissedChanges(void) { muiMissedChanges = 0; }

