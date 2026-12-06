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
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/Window.h"
#include "SceneView.h"


//The keys to walk with, each a bit of muiWalkKeys while it's held.  The up and down arrows with Shift are chords.
#define SVWK_Forward	0x0001
#define SVWK_Back		0x0002
#define SVWK_Left		0x0004
#define SVWK_Right		0x0008
#define SVWK_Up			0x0010
#define SVWK_Down		0x0020
#define SVWK_ArrowUp	0x0100
#define SVWK_ArrowDown	0x0200
#define SVWK_ArrowLeft	0x0400
#define SVWK_ArrowRight	0x0800
#define SVWK_ShiftUp	0x1000
#define SVWK_ShiftDown	0x2000


struct SSceneViewWalkKey
{
	const char*	szName;
	uint32		uiBit;
	bool		bChord;  //With Shift, which comes as a chord.
};


static SSceneViewWalkKey	gasSceneViewWalkKeys[] =
{
	{ "W",						SVWK_Forward,		false },
	{ "S",						SVWK_Back,			false },
	{ "A",						SVWK_Left,			false },
	{ "D",						SVWK_Right,			false },
	{ "E",						SVWK_Up,			false },
	{ "C",						SVWK_Down,			false },
	{ "Cursor Up",				SVWK_ArrowUp,		false },
	{ "Cursor Down",			SVWK_ArrowDown,		false },
	{ "Cursor Left",			SVWK_ArrowLeft,		false },
	{ "Cursor Right",			SVWK_ArrowRight,	false },
	{ "Shift+Cursor Up",		SVWK_ShiftUp,		true },
	{ "Shift+Cursor Down",		SVWK_ShiftDown,		true },
};


//////////////////////////////////////////////////////////////////////////
//
// The bit of the key or chord named, 0 if it isn't one to walk with.
//
//////////////////////////////////////////////////////////////////////////
static uint32 SceneViewWalkBit(const char* szName)
{
	size	i;

	if (szName == NULL)
	{
		return 0;
	}
	for (i = 0; i < sizeof(gasSceneViewWalkKeys) / sizeof(SSceneViewWalkKey); i++)
	{
		if (StringCompare(gasSceneViewWalkKeys[i].szName, szName) == 0)
		{
			return gasSceneViewWalkKeys[i].uiBit;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// pcStatus is the label the draw says what it's drawing on, which whoever
// holds the view holds: NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus, ESceneViewButtons eButtons)
{
	size	i;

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
	mbWalking = false;
	muiWalkKeys = 0;
	mbWalkPosted = false;
	mbFaster = false;
	mbSlower = false;
	mfStepScale = 1.0f;
	mbLookAcross = false;
	mfLookSpeed = 1.0f;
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
		for (i = 0; i < sizeof(gasSceneViewWalkKeys) / sizeof(SSceneViewWalkKey); i++)
		{
			if (gasSceneViewWalkKeys[i].bChord)
			{
				AddInputAction(IAF_Chord, gasSceneViewWalkKeys[i].szName, this, &CSceneView::WalkChordAction);
			}
			else
			{
				AddInputAction(IAF_KeyDown, gasSceneViewWalkKeys[i].szName, this, &CSceneView::WalkKeyDownAction);
				AddInputAction(IAF_KeyUp, gasSceneViewWalkKeys[i].szName, this, &CSceneView::WalkKeyUpAction);
			}
		}
		AddInputAction(IAF_KeyDown, "Q", this, &CSceneView::WalkKeyDownAction);
		AddInputAction(IAF_KeyDown, "[", this, &CSceneView::WalkKeyDownAction);
		AddInputAction(IAF_KeyDown, "]", this, &CSceneView::WalkKeyDownAction);
		AddInputAction(IAF_KeyDown, "Space", this, &CSceneView::WalkKeyDownAction);
		AddInputAction(IAF_KeyUp, "Space", this, &CSceneView::WalkKeyUpAction);
		AddInputAction(IAF_Chord, "Shift+Space", this, &CSceneView::WalkChordAction);
		AddInputAction(IAF_KeyDown, "Button 2", this, &CSceneView::EndWalkAction);
		AddInputAction(IAF_KeyDown, "Escape", this, &CSceneView::EndWalkAction);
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
	U_Bool(mbWalking);
	U_UInt32(muiWalkKeys);
	U_Bool(mbWalkPosted);
	U_Bool(mbFaster);
	U_Bool(mbSlower);
	U_Float32(mfStepScale);
	U_Bool(mbLookAcross);
	U_Float32(mfLookSpeed);
	U_Unknown(CComponentEvent<CSceneView>, mcClicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Free(void)
{
	if (mbWalkPosted)
	{
		GetWindow()->CancelPosted(this);
	}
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

	if (mbWalking && bLeft && !bMiddle)
	{
		mpDraw->Look(iRight * mfLookSpeed, mbLookAcross ? 0.0f : (iDown * mfLookSpeed));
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
	mbClick = !mbWalking && (mcClicked.NumCalls() > 0);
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
	else if (mbWalking)
	{
		mbSlower = !mbSlower;
		mbFaster = false;
	}
	else
	{
		mpDraw->KeepView();
		mpDraw->ZoomExtents();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The up arrow starts walking.  While walking, a key to walk with starts
// stepping, Q is faster, ] and [ change the step and Space held keeps
// looking about across.  Otherwise they're someone else's.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::WalkKeyDownAction(SComponentInputEvent* psEvent)
{
	uint32	uiBit;

	if (!mbWalking)
	{
		if ((psEvent->szName != NULL) && (StringCompare(psEvent->szName, "Cursor Up") == 0) && !psEvent->bControl && !psEvent->bAlt)
		{
			StartWalk();
		}
		else
		{
			psEvent->bPass = true;
		}
		return;
	}
	if (psEvent->bControl)
	{
		psEvent->bPass = true;
		return;
	}

	if (StringCompare(psEvent->szName, "Q") == 0)
	{
		mbFaster = !mbFaster;
		mbSlower = false;
	}
	else if (StringCompare(psEvent->szName, "]") == 0)
	{
		mfStepScale *= 2.0f;
	}
	else if (StringCompare(psEvent->szName, "[") == 0)
	{
		mfStepScale = psEvent->bAlt ? 1.0f : (mfStepScale * 0.5f);
	}
	else if (StringCompare(psEvent->szName, "Space") == 0)
	{
		mbLookAcross = true;
	}
	else
	{
		uiBit = SceneViewWalkBit(psEvent->szName);
		if ((uiBit != 0) && !psEvent->bAlt)
		{
			muiWalkKeys |= uiBit;
			if (!mbWalkPosted)
			{
				WalkStep();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A key to walk with let go; the up or down arrow let go ends its walking
// up or down with Shift too.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::WalkKeyUpAction(SComponentInputEvent* psEvent)
{
	psEvent->bPass = true;
	if (psEvent->szName == NULL)
	{
		return;
	}
	if (StringCompare(psEvent->szName, "Space") == 0)
	{
		mbLookAcross = false;
		return;
	}
	muiWalkKeys &= ~SceneViewWalkBit(psEvent->szName);
	if (StringCompare(psEvent->szName, "Cursor Up") == 0)
	{
		muiWalkKeys &= ~SVWK_ShiftUp;
	}
	else if (StringCompare(psEvent->szName, "Cursor Down") == 0)
	{
		muiWalkKeys &= ~SVWK_ShiftDown;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While walking: Shift+up and Shift+down walk up and down, Shift+Space
// looks level.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::WalkChordAction(SComponentInputEvent* psEvent)
{
	if (!mbWalking || (psEvent->szName == NULL))
	{
		psEvent->bPass = true;
		return;
	}
	if (StringCompare(psEvent->szName, "Shift+Space") == 0)
	{
		mpDraw->Level();
		return;
	}
	muiWalkKeys |= SceneViewWalkBit(psEvent->szName);
	if (!mbWalkPosted)
	{
		WalkStep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A right click or Esc ends walking.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::EndWalkAction(SComponentInputEvent* psEvent)
{
	if (!mbWalking)
	{
		psEvent->bPass = true;
		return;
	}
	EndWalk();
}


//////////////////////////////////////////////////////////////////////////
//
// The walk is one change for undoing.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::StartWalk(void)
{
	mpDraw->KeepView();
	miLastWheel = 0;
	mbWalking = true;
	muiWalkKeys = 0;
	mbFaster = false;
	mbSlower = false;
	mbLookAcross = false;
	mbClick = false;
	mpDraw->SetWalking(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::EndWalk(void)
{
	mbWalking = false;
	muiWalkKeys = 0;
	mbLookAcross = false;
	mpDraw->SetWalking(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneView::IsWalking(void) const
{
	return mbWalking;
}


//////////////////////////////////////////////////////////////////////////
//
// How far a step goes: SCENE_VIEW_WALK_STEP of the scene's radius, by the
// step's scale, faster or slower.
//
//////////////////////////////////////////////////////////////////////////
float32 CSceneView::GetWalkStep(void)
{
	float32	fStep;

	fStep = mpDraw->GetRadius() * SCENE_VIEW_WALK_STEP * mfStepScale;
	if (mbFaster)
	{
		fStep *= SCENE_VIEW_WALK_FASTER;
	}
	else if (mbSlower)
	{
		fStep /= SCENE_VIEW_WALK_FASTER;
	}
	return fStep;
}


//////////////////////////////////////////////////////////////////////////
//
// How fast looking about turns while walking: 1 is what orbiting turns
// for a drag (TURNTABLE_ORBIT_RADIANS a pixel), as Max's Rotation
// Sensitivity.  A speed not more than 0 is ignored.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::SetLookSpeed(float32 fSpeed)
{
	mfLookSpeed = (fSpeed > 0.0f) ? fSpeed : mfLookSpeed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CSceneView::GetLookSpeed(void) const
{
	return mfLookSpeed;
}


//////////////////////////////////////////////////////////////////////////
//
// A step the ways the held keys say, and the next posted while any is
// held.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::WalkStep(void)
{
	float32	fStep;
	float32	fForward;
	float32	fRight;
	float32	fUp;

	mbWalkPosted = false;
	if (!mbWalking || (muiWalkKeys == 0))
	{
		return;
	}

	fStep = GetWalkStep();
	fForward = 0;
	fRight = 0;
	fUp = 0;
	if (muiWalkKeys & (SVWK_Forward | SVWK_ArrowUp))
	{
		fForward += fStep;
	}
	if (muiWalkKeys & (SVWK_Back | SVWK_ArrowDown))
	{
		fForward -= fStep;
	}
	if (muiWalkKeys & (SVWK_Right | SVWK_ArrowRight))
	{
		fRight += fStep;
	}
	if (muiWalkKeys & (SVWK_Left | SVWK_ArrowLeft))
	{
		fRight -= fStep;
	}
	if (muiWalkKeys & (SVWK_Up | SVWK_ShiftUp))
	{
		fUp += fStep;
	}
	if (muiWalkKeys & (SVWK_Down | SVWK_ShiftDown))
	{
		fUp -= fStep;
	}
	mpDraw->Walk(fForward, fRight, fUp);

	GetWindow()->PostAfter(SCENE_VIEW_WALK_MILLISECONDS, this, &CSceneView::WalkStep);
	mbWalkPosted = true;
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

