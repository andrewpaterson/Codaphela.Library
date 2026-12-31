#ifndef __X11_WINDOW_H__
#define __X11_WINDOW_H__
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
#include "WindowLib/NativeWindow.h"
#include "X11WindowFactory.h"
#include "X11Canvas.h"


struct _XGC;
struct _XImage;
struct SX11SharedSegment;
union _XEvent;
class CX11Window : public CNativeWindow
{
CONSTRUCTABLE(CX11Window);
protected:
	X11ID			mulWindow;
	_XGC*			mpsGC;
	int				miWidth;
	int				miHeight;
	bool			mbPresentPending;  //Painted since the last present, or exposed.
	bool			mbPresentArea;  //Only mcPresentArea of the pending present changed.
	CInt32Rect		mcPresentArea;
	bool			mbPointerKnown;  //miPointerX and miPointerY hold where the pointer last moved to.
	int				miPointerX;
	int				miPointerY;
	X11ID			maulCursors[NC_NumCursors];  //Made when first shown, 0 until then.
	_XImage*		mpsSharedImage;  //The window's pixels in memory the X server shares (MIT-SHM), NULL if not made yet.
	SX11SharedSegment*	mpsSharedSegment;  //mpsSharedImage's memory.  The image points at it, so it lives as long as the image.
	CX11Canvas*		mpcSharedCanvas;  //Draws straight onto mpsSharedImage's pixels, NULL if none does.
	bool			mbSharedFailed;  //The X server couldn't share memory with the window, so its pixels are sent instead.
	bool			mbSharedPresenting;  //The X server hasn't said it has read mpsSharedImage's last present yet.
	bool			mbSharedTimedOut;  //Waiting for a present to be read once timed out (it is only logged once).

public:
	void	Init(CWindow* pcWindow, CNativeWindowFactory* pcWindowFactory);
	void	Kill(void);

	using	CNativeWindow::Present;
	void	Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight) override;

	bool	CreateNativeWindow(void) override;
	bool	ExecuteNativeWindow(void) override;
	bool	CanWaitForEvents(void) override;
	void	WaitForEvents(int64 iMilliseconds) override;

	void	GetRectangle(CInt32Rect* pcDest) override;
	void	SignalPresent(void) override;
	void	PresentPending(void) override;
	void	SignalPresentArea(CInt32Rect* pcArea) override;
	void	DestroyNativeWindow(void) override;
	void	SetScreenRectangle(CInt32Rect* pcRectangle) override;
	void	ResizeDialog(int32 iWidth, int32 iHeight) override;
	bool	GetScreenRectangle(CInt32Rect* pcDest) override;
	bool	GetPointerScreenPosition(SInt32Vec2* psDest) override;
	bool	GetScreenArea(CInt32Rect* pcDest) override;
	void	SetCursor(ENativeCursor eCursor) override;
	bool	IsCreated(void) const override;
	void	Raise(void) override;
	void	RequestActivate(void) override;
	void	TitleChanged(void) override;
	bool	SetFullscreen(bool bFullscreen) override;

	void	HandleEvent(_XEvent* puEvent);
	void	PresentIfPending(void);
	bool	IsPresentPending(void) const;
	X11ID	GetXWindow(void) const;
	void	PrepareToDraw(void) override;
	uint8*	ShareCanvas(CX11Canvas* pcCanvas, SInt32Vec2 sSize);
	void	UnshareCanvas(CX11Canvas* pcCanvas);

protected:
	void	PresentPixels(CNativeCanvas* pcNativeCanvas, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom);
	void	PutPixels(uint8* puiPixelData, SInt32Vec2 sSize, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom);
	bool	PrepareSharedImage(int32 iWidth, int32 iHeight);
	void	FreeSharedImage(void);
	void	WaitForSharedPresent(void);
	void	GetCreatedSize(int* piWidth, int* piHeight);
	void	SetDialogHints(int iWidth, int iHeight);
	void	SetToolHints(void);
	void	SetMainHints(void);
	void	FreeCursors(void);
	void	MouseMoved(int x, int y);
	void	MouseButton(unsigned int uiButton, unsigned int uiState, int x, int y, bool bPressed);
	void	MouseLeft(unsigned int uiState);
	void	SetInputEventTime(CX11Input* pcInput, _XEvent* puEvent);
	void	Activated(void);
	void	Deactivated(void);
};


#endif // __X11_WINDOW_H__

