#ifndef __WIN_GDI_WINDOW_H__
#define __WIN_GDI_WINDOW_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2012 Andrew Paterson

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
#include <windows.h>
#include "InputLib/Input.h"
#include "WindowLib/NativeWindow.h"
#include "WinGDICanvas.h"


class CWinGDIWindow : public CNativeWindow
{
CONSTRUCTABLE(CWinGDIWindow);
protected:
	CChars			mszWindowClass;
	HINSTANCE		mhInstance;
	HINSTANCE		mhPrevInstance;
	int				miCmdShow;
	HWND			mhWnd;
	HDC				mhLastDC;
	bool			mbTrackingLeave;  //TrackMouseEvent has been asked for WM_MOUSELEAVE.
	HANDLE			mhWaitTimer;  //WaitForEvents' high resolution timer, NULL until the first timed wait or where Windows has none.
	bool			mbWaitTimerTried;
	bool			mbMoveLoop;  //Windows' move loop is dragging or sizing the frame, between WM_ENTERSIZEMOVE and WM_EXITSIZEMOVE.
	uint32			muiWindowedStyle;  //The window's style before it went fullscreen,
	WINDOWPLACEMENT	msWindowedPlacement;  //and where it was.

public:
	void	Init(CWindow* pcWindow, CNativeWindowFactory* pcWindowFactory, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass);
	void	Kill(void);

	using	CNativeWindow::Present;
	void	Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight) override;

	bool	CreateNativeWindow(void) override;
	bool	ExecuteNativeWindow(void) override;
	bool	CanWaitForEvents(void) override;
	void	WaitForEvents(int64 iMilliseconds) override;
	bool	WaitForEventsOnTimer(int64 iMilliseconds);

	void	GetRectangle(CInt32Rect* pcDest) override;
	void	SignalPresent(void) override;
	void	PresentPending(void) override;
	void	SignalPresentArea(CInt32Rect* pcArea) override;
	void	SetEnabled(bool bEnabled) override;
	void	DestroyNativeWindow(void) override;
	void	SetScreenRectangle(CInt32Rect* pcRectangle) override;
	bool	GetScreenRectangle(CInt32Rect* pcDest) override;
	bool	GetPointerScreenPosition(SInt32Vec2* psDest) override;
	bool	GetScreenArea(CInt32Rect* pcDest) override;
	void	SetCursor(ENativeCursor eCursor) override;
	bool	IsCreated(void) const override;
	void	Raise(void) override;
	void	RequestActivate(void) override;
	void	TitleChanged(void) override;
	void	CancelMove(void) override;
	bool	SetFullscreen(bool bFullscreen) override;
	void	MoveLoopStarted(void);
	void	MoveLoopTimer(void);
	void	MoveLoopEnded(void);
	bool	ShowCursor(void);
	void	Destroyed(void);

	void	RawInput(HRAWINPUT hRawInput);
	void	MouseMoved(int x, int y);
	void	MouseLeft(void);
	void	MouseButton(HWND hWnd, WPARAM wParam, bool bPressed);
	void	Activated(void);
	void	Deactivated(void);
	void	Resized(void);
	void	GetMinimumTrackSize(POINT* psDest);
	HWND	GetHWnd(void) const;
protected:
	bool	EnterFullscreen(void);
	void	LeaveFullscreen(void);
};


#endif // __WIN_GDI_WINDOW_H__

