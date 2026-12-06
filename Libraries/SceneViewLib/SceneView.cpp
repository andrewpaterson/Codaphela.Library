/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <stdlib.h>
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/Window.h"
#include "SceneView.h"


//////////////////////////////////////////////////////////////////////////
//
// pcStatus is the label the draw says what it's drawing on, which whoever
// holds the view holds: NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus, ESceneViewButtons eButtons)
{
	PreInit();

	mpDraw = OMalloc<CSceneCanvasDraw>(pTheme, pcStatus);
	CCanvas::Init(pWindow, mpDraw);
	meButtons = eButtons;
	msLastPointer.Init(0, 0);
	msPressed.Init(0, 0);
	mbClick = false;
	mbMiddle = false;
	mbDragKept = false;
	meAxis = SVA_Either;
	miLastWheel = 0;
	mcClicked.Init();

	SetAlignment(CSH_Stretch, CSV_Stretch);
	SetCanGetFocus(true);
	AddInputAction(IAF_Movement, NULL, this, &CSceneView::MovementAction);
	AddInputAction(IAF_Wheel, NULL, this, &CSceneView::WheelAction);
	AddInputAction(IAF_KeyDown, "Button 1", this, &CSceneView::PressAction);
	AddInputAction(IAF_KeyUp, "Button 1", this, &CSceneView::ReleaseAction);
	AddInputAction(IAF_KeyDown, "R", this, &CSceneView::RendererAction);
	AddInputAction(IAF_KeyDown, "Home", this, &CSceneView::HomeAction);
	if (meButtons == SVB_Max)
	{
		AddInputAction(IAF_KeyUp, "Button 3", this, &CSceneView::MiddleReleaseAction);
		AddInputAction(IAF_KeyDown, "Z", this, &CSceneView::ZAction);
		AddInputAction(IAF_KeyDown, "Y", this, &CSceneView::YAction);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Class(void)
{
	CCanvas::Class();

	M_Pointer(mpDraw);
	U_Enum(meButtons);
	U_2Int32(msLastPointer);
	U_2Int32(msPressed);
	U_Bool(mbClick);
	U_Bool(mbMiddle);
	U_Bool(mbDragKept);
	U_Enum(meAxis);
	U_Int64(miLastWheel);
	U_Unknown(CComponentEvent<CSceneView>, mcClicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Free(void)
{
	mcClicked.Kill();
	CCanvas::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSceneCanvasDraw> CSceneView::GetDraw(void) const
{
	return mpDraw;
}


//////////////////////////////////////////////////////////////////////////
//
// Called when the left button is let go where it was pressed:
// pView->GetClickEvent()->Add(this, &CMyPage::Clicked).
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CSceneView>* CSceneView::GetClickEvent(void)
{
	return &mcClicked;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the left button last went down, in the view.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CSceneView::GetClick(void) const
{
	return msPressed;
}


//////////////////////////////////////////////////////////////////////////
//
// Once the view is in its window, so its mouse, wheel and keys work
// without clicking it first.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::FocusView(void)
{
	GetWindow()->GetFocus()->SetFocus(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The left button turns the view only once it's moved further than a
// click may.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::MovementAction(SComponentInputEvent* psEvent)
{
	int32	iRight;
	int32	iDown;

	psEvent->bPass = true;

	if (mbClick && ((abs(psEvent->x - msPressed.x) > SCENE_VIEW_CLICK_PIXELS) || (abs(psEvent->y - msPressed.y) > SCENE_VIEW_CLICK_PIXELS)))
	{
		mbClick = false;
	}

	iRight = psEvent->x - msLastPointer.x;
	iDown = psEvent->y - msLastPointer.y;
	if ((iRight != 0) || (iDown != 0))
	{
		Drag(iRight, iDown);
	}
	msLastPointer.Init(psEvent->x, psEvent->y);
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer has moved with whatever buttons are down.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Drag(int32 iRight, int32 iDown)
{
	CComponentInput*	pcInput;

	pcInput = GetWindow()->GetComponentInput();
	if (pcInput == NULL)
	{
		return;
	}
	DragHeld(iRight, iDown, pcInput->IsSourceDown("Button 1"), pcInput->IsSourceDown("Button 3"), pcInput->IsSourceDown("Button 2"), pcInput->IsShift(), pcInput->IsControl(), pcInput->IsAlt());
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer has moved iRight, iDown with these buttons and keys held.
// With SVB_Max a drag of the middle button starts when the button is
// first seen down, so its pressing needn't be told of (with Alt held it
// may come as a chord).
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::DragHeld(int32 iRight, int32 iDown, bool bLeft, bool bMiddle, bool bRight, bool bShift, bool bControl, bool bAlt)
{
	if (meButtons == SVB_LeftTurns)
	{
		if (bLeft)
		{
			if (!mbClick)
			{
				mpDraw->Orbit(iRight, iDown);
			}
		}
		else if (bMiddle || bRight)
		{
			mpDraw->Pan(iRight, iDown);
		}
		return;
	}

	if (!bMiddle)
	{
		mbMiddle = false;
		return;
	}
	if (!mbMiddle)
	{
		mbMiddle = true;
		mbDragKept = false;
		meAxis = SVA_Either;
	}

	KeepDrag();
	if (bAlt && bControl)
	{
		mpDraw->Zoom(powf(SCENE_VIEW_DRAG_ZOOM, (float32)-iDown));
	}
	else if (bAlt)
	{
		if (bShift)
		{
			if (meAxis == SVA_Either)
			{
				meAxis = (abs(iRight) >= abs(iDown)) ? SVA_Across : SVA_UpDown;
			}
			if (meAxis == SVA_Across)
			{
				iDown = 0;
			}
			else
			{
				iRight = 0;
			}
		}
		mpDraw->Orbit(iRight, iDown);
	}
	else
	{
		mpDraw->Pan(iRight, iDown);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first change of a drag keeps the view for undoing, and ends a run
// of the wheel.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::KeepDrag(void)
{
	if (!mbDragKept)
	{
		mpDraw->KeepView();
		mbDragKept = true;
	}
	miLastWheel = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Rolling forward goes closer.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::WheelAction(SComponentInputEvent* psEvent)
{
	bool	bForward;

	bForward = (psEvent->iDown < 0) || (psEvent->iRight < 0);
	WheelAt(psEvent->x, psEvent->y, bForward, GetDebugTickCount());
}


//////////////////////////////////////////////////////////////////////////
//
// A roll of the wheel with the pointer at x, y at the time iNow.  With
// SVB_Max it zooms about the point under the pointer, and rolls less than
// SCENE_VIEW_WHEEL_RUN apart are one change for undoing.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::WheelAt(int32 x, int32 y, bool bForward, int64 iNow)
{
	float32	fFactor;

	fFactor = bForward ? SCENE_VIEW_ZOOM_FACTOR : (1.0f / SCENE_VIEW_ZOOM_FACTOR);
	if (meButtons == SVB_LeftTurns)
	{
		mpDraw->Zoom(fFactor);
		return;
	}

	if ((miLastWheel == 0) || (iNow - miLastWheel > SCENE_VIEW_WHEEL_RUN))
	{
		mpDraw->KeepView();
	}
	miLastWheel = iNow;
	mbDragKept = false;
	mpDraw->ZoomAbout(fFactor, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// The left button going down may be a click or the start of a drag: it
// can only be a click if something is told of clicks.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::PressAction(SComponentInputEvent* psEvent)
{
	msPressed.Init(psEvent->x, psEvent->y);
	msLastPointer.Init(psEvent->x, psEvent->y);
	mbClick = mcClicked.NumCalls() > 0;
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Let go without dragging, it's a click where it went down.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::ReleaseAction(SComponentInputEvent* psEvent)
{
	if (mbClick)
	{
		mbClick = false;
		mcClicked.Call(this);
	}
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::RendererAction(SComponentInputEvent* psEvent)
{
	mpDraw->SwitchRenderer();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::HomeAction(SComponentInputEvent* psEvent)
{
	if (meButtons == SVB_Max)
	{
		mpDraw->KeepView();
		miLastWheel = 0;
	}
	mpDraw->ResetView();
}


//////////////////////////////////////////////////////////////////////////
//
// The middle button let go ends its drag, if it's told of.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::MiddleReleaseAction(SComponentInputEvent* psEvent)
{
	mbMiddle = false;
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Z is 3D Studio Max's Zoom Extents, and Shift+Z its Undo Viewport
// Operation.  With Control or Alt it's someone else's.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::ZAction(SComponentInputEvent* psEvent)
{
	if (psEvent->bControl || psEvent->bAlt)
	{
		psEvent->bPass = true;
		return;
	}
	miLastWheel = 0;
	if (psEvent->bShift)
	{
		mpDraw->UndoView();
	}
	else
	{
		mpDraw->KeepView();
		mpDraw->ZoomExtents();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shift+Y is 3D Studio Max's Redo Viewport Operation.  Without Shift, or
// with Control or Alt, it's someone else's.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::YAction(SComponentInputEvent* psEvent)
{
	if (!psEvent->bShift || psEvent->bControl || psEvent->bAlt)
	{
		psEvent->bPass = true;
		return;
	}
	miLastWheel = 0;
	mpDraw->RedoView();
}

