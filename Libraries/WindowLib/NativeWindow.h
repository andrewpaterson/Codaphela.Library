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
#ifndef __NATIVE_WINDOW_H__
#define __NATIVE_WINDOW_H__
#include "BaseLib/Chars.h"
#include "SupportLib/Int32Rect.h"
#include "NativeComponent.h"
#include "NativeCursor.h"


class CDamageArea;
class CNativeWindowFactory;
class CNativeCanvas;
class CWindow;
//Design page: Docs/libraries/windowlib/backends.md
class CNativeWindow : public CNativeComponent
{
CONSTRUCTABLE(CNativeWindow);
friend class CWindow;
protected:
	CWindow*		mpcWindow;
	CNativeWindow*	mpcOwner;  //The window a dialog is shown over, NULL for a main window.
	SInt32Vec2		msRequestedSize;  //The client size to create the window with, -1 for the native default.
	SInt32Vec2		msMinimumSize;  //The smallest client size a dialog can be resized to, -1 for a dialog that can't be.
	bool			mbPainting;
	bool			mbEnabled;  //A disabled window, the owner of a modal dialog, ignores the keyboard and pointer.
	bool			mbTool;  //Owned but not modal: a floating tool window with no frame, drawn by WindowLib, see SetTool.
	CInt32Rect		mcScreenRectangle;  //Where the client area is on the screen, when known, see SetScreenRectangle.
	bool			mbScreenRectangle;  //mcScreenRectangle has been set, or read from the platform.
	bool			mbFullscreen;  //A borderless window covering its monitor, see SetFullscreen.
	bool			mbHidden;  //None of it can be seen, see IsHidden.
	ENativeCursor	meCursor;

public:
			void			Init(CWindow* pcWindow, CNativeWindowFactory* pcWindowFactory);
			void			Kill(void);

			bool			Present(void);
			void			Stop(void);

			void			SetOwner(CNativeWindow* pcOwner);
			CNativeWindow*	GetOwner(void) const;
			void			SetRequestedSize(int32 iWidth, int32 iHeight);
			void			SetMinimumSize(int32 iWidth, int32 iHeight);
			bool			IsResizable(void) const;
	virtual	void			SetEnabled(bool bEnabled);
	virtual	bool			CanWaitForEvents(void);
	virtual	void			WaitForEvents(int64 iMilliseconds);
			bool			IsEnabled(void) const;
			void			SetTool(bool bTool);
			bool			IsTool(void) const;
	virtual	void			SetScreenRectangle(CInt32Rect* pcRectangle);
	virtual	void			ResizeDialog(int32 iWidth, int32 iHeight);
	virtual	bool			GetScreenRectangle(CInt32Rect* pcDest);
	virtual	bool			GetPointerScreenPosition(SInt32Vec2* psDest);
	virtual	bool			GetScreenArea(CInt32Rect* pcDest);
	virtual	void			SetCursor(ENativeCursor eCursor);
			ENativeCursor	GetCursor(void) const;
	virtual	bool			IsCreated(void) const;
	virtual	void			Raise(void);
	virtual	void			RequestActivate(void);
	virtual	void			TitleChanged(void);
	virtual	void			CancelMove(void);
	virtual	bool			SetFullscreen(bool bFullscreen);
			bool			IsFullscreen(void) const;
			void			SetHidden(bool bHidden);
			bool			IsHidden(void) const;
			bool			ApproveClose(void);

protected:
			bool	BeginPresent(void);
			void	EndPresent(void);

	virtual	void	Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight) =0;

	virtual bool	CreateNativeWindow(void) =0;
	virtual void	DestroyNativeWindow(void) =0;  //Takes the window off the screen, as when a dialog closes.  It can be created again.
	virtual bool	ExecuteNativeWindow(void) =0;
	virtual void	SignalPresent(void) =0;
	virtual void	SignalPresentArea(CInt32Rect* pcArea);
	virtual void	SignalPresentDamage(CDamageArea* pcDamage);
	virtual void	PrepareToDraw(void);  //The window's canvas is about to be drawn on.
	virtual void	PresentPending(void);
	virtual void	GetRectangle(CInt32Rect* pcDest) =0;
};


#endif // __NATIVE_WINDOW_H__

