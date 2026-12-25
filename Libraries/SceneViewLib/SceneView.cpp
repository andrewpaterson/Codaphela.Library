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
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "VulkanLib/VulkanDeviceSource.h"
#include "SceneView.h"


//What walking does while it's held, each a bit of muiWalkKeys: a held command's (Walk.Forward).
#define SVWK_Forward	0x0001
#define SVWK_Back		0x0002
#define SVWK_Left		0x0004
#define SVWK_Right		0x0008
#define SVWK_Rise		0x0010
#define SVWK_Fall		0x0020
#define SVWK_RollLeft	0x0040
#define SVWK_RollRight	0x0080
#define SVWK_Count		8


//What a command of the view does.
enum ESceneViewCommand
{
	SVC_SwitchRenderer,
	SVC_Home,
	SVC_ZoomExtents,
	SVC_UndoView,
	SVC_RedoView,
	SVC_Grid,
	SVC_SetKind,  //The kind of the view is its uiValue, an ETurntableKind.
	SVC_Wireframe,
	SVC_Unlit,
	SVC_EdgedFaces,
	SVC_StartWalk,
	SVC_Walk,  //Held: its uiValue, a bit, while its keys are down.
	SVC_Slower,
	SVC_LongerStep,
	SVC_ShorterStep,
	SVC_ResetStep,
	SVC_Level,
	SVC_EndWalk,
};


//A command of the view (SVB_Max): its name, caption, default keys (one or two, and a mouse's button) and the context
//they're in.
struct SSceneViewCommand
{
	const char*			szName;
	const char*			szCaption;
	const char*			szKeys;
	const char*			szMoreKeys;  //NULL for none.
	const char*			szButton;  //NULL for none.
	const char*			szContext;
	ESceneViewCommand	eCommand;
	uint32				uiValue;  //SVC_Walk's bit, or SVC_SetKind's kind.
};


static SSceneViewCommand	gasSceneViewCommands[] =
{
	{ "View.SwitchRenderer",	"Switch Renderer",	"",				NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SwitchRenderer,	0 },
	{ "View.Home",				"Reset View",		"Home",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_Home,			0 },
	{ "View.ZoomExtents",		"Zoom Extents",		"Z",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_ZoomExtents,	0 },
	{ "View.Undo",				"Undo View Change",	"Shift+Z",		NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_UndoView,		0 },
	{ "View.Redo",				"Redo View Change",	"Shift+Y",		NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_RedoView,		0 },
	{ "View.Grid",				"Show Home Grid",	"G",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_Grid,			0 },
	{ "View.Perspective",		"Perspective",		"P",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Perspective },
	{ "View.Orthographic",		"Orthographic",		"U",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Flat },
	{ "View.Top",				"Top",				"T",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Top },
	{ "View.Bottom",			"Bottom",			"B",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Bottom },
	{ "View.Front",				"Front",			"F",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Front },
	{ "View.Back",				"Back",				"",				NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Back },
	{ "View.Left",				"Left",				"L",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Left },
	{ "View.Right",				"Right",			"",				NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_SetKind,		TTK_Right },
	{ "View.Wireframe",			"Wireframe",		"F3",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_Wireframe,		0 },
	{ "View.Unlit",				"Unlit",			"",				NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_Unlit,			0 },
	{ "View.EdgedFaces",		"Edged Faces",		"F4",			NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_EdgedFaces,		0 },
	{ "Walk.Start",				"Walk Through",		"Cursor Up",	NULL,					NULL,		SCENE_VIEW_CONTEXT,			SVC_StartWalk,		0 },
	{ "Walk.Forward",			"Walk Forward",		"W",			"Cursor Up",			NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_Forward },
	{ "Walk.Back",				"Walk Back",		"S",			"Cursor Down",			NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_Back },
	{ "Walk.Left",				"Walk Left",		"A",			"Cursor Left",			NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_Left },
	{ "Walk.Right",				"Walk Right",		"D",			"Cursor Right",			NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_Right },
	{ "Walk.Rise",				"Rise",				"Space",		"Shift+Cursor Up",		NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_Rise },
	{ "Walk.Fall",				"Fall",				"C",			"Shift+Cursor Down",	"Button 2",	SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_Fall },
	{ "Walk.RollLeft",			"Roll Left",		"Q",			NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_RollLeft },
	{ "Walk.RollRight",			"Roll Right",		"E",			NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Walk,			SVWK_RollRight },
	{ "Walk.Slower",			"Walk Slower",		"Z",			NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Slower,			0 },
	{ "Walk.LongerStep",		"Longer Step",		"]",			NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_LongerStep,		0 },
	{ "Walk.ShorterStep",		"Shorter Step",		"[",			NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_ShorterStep,	0 },
	{ "Walk.ResetStep",			"Reset Step",		"Alt+[",		NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_ResetStep,		0 },
	{ "Walk.Level",				"Look Level",		"Shift+Space",	NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_Level,			0 },
	{ "Walk.End",				"End Walk",			"Escape",		NULL,					NULL,		SCENE_VIEW_WALKING_CONTEXT,	SVC_EndWalk,		0 },
};


#define SCENE_VIEW_NUM_COMMANDS	(sizeof(gasSceneViewCommands) / sizeof(SSceneViewCommand))


//////////////////////////////////////////////////////////////////////////
//
// The view's command named szName, NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
static SSceneViewCommand* SceneViewCommand(const char* szName)
{
	size	i;

	for (i = 0; i < SCENE_VIEW_NUM_COMMANDS; i++)
	{
		if (StringCompare(gasSceneViewCommands[i].szName, szName) == 0)
		{
			return &gasSceneViewCommands[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A phrase of help for each named command that has keys, in its order:
// its keys ("W or Up") and then, if szSaid isn't NULL, what they do
// ("walks"), szBetween before each but the first.  Those with no keys are
// left out.  False, and nothing appended, if none has any.
//
//////////////////////////////////////////////////////////////////////////
static bool SceneViewPhrases(CChars* pszDest, CCommandSet* pcCommands, const char** aszNames, const char** aszSaid, const char* szBetween)
{
	size			i;
	Ptr<CCommand>	pCommand;
	bool			bAny;
	CChars			szKeys;

	bAny = false;
	for (i = 0; aszNames[i] != NULL; i++)
	{
		pCommand = pcCommands->Find(aszNames[i]);
		if (pCommand.IsNull())
		{
			continue;
		}
		szKeys.Init();
		if (pCommand->AppendAllKeysText(&szKeys, " or "))
		{
			if (bAny)
			{
				pszDest->Append(szBetween);
			}
			pszDest->Append(szKeys);
			if ((aszSaid != NULL) && (aszSaid[i] != NULL))
			{
				pszDest->Append(' ');
				pszDest->Append(aszSaid[i]);
			}
			bAny = true;
		}
		szKeys.Kill();
	}
	return bAny;
}


static const char*	gaszSceneViewHelpNames[] = { "View.ZoomExtents", "View.Undo", "View.Redo", "View.Home", "View.Grid", "Walk.Start", "View.SwitchRenderer", NULL };
static const char*	gaszSceneViewHelpSaid[] = { "fits", "undoes", "redoes", "resets", "shows the grid", "walks", "switches the renderer", NULL };
static const char*	gaszSceneViewWalkNames[] = { "Walk.Forward", "Walk.Back", "Walk.Left", "Walk.Right", NULL };
static const char*	gaszSceneViewRiseNames[] = { "Walk.Rise", "Walk.Fall", NULL };
static const char*	gaszSceneViewRiseSaid[] = { "rises", "falls", NULL };
static const char*	gaszSceneViewRollNames[] = { "Walk.RollLeft", "Walk.RollRight", NULL };
static const char*	gaszSceneViewRollSaid[] = { "rolls left", "rolls right", NULL };
static const char*	gaszSceneViewEndNames[] = { "Walk.End", NULL };
static const char*	gaszSceneViewEndSaid[] = { "ends", NULL };
static const char*	gaszSceneViewStepNames[] = { "Walk.Slower", "Walk.LongerStep", "Walk.ShorterStep", "Walk.ResetStep", "Walk.Level", NULL };
static const char*	gaszSceneViewStepSaid[] = { "walks slower", "lengthens the step", "shortens the step", "resets the step", "looks level", NULL };


//////////////////////////////////////////////////////////////////////////
//
// pcStatus is the label the draw says what it's drawing on, which whoever
// holds the view holds: NULL for none.  If its window's factory has a
// Vulkan device (CVulkanDeviceSource) the scene is drawn on that.  pViewed
// is what another view looks at, to look at it too, or NULL.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus, ESceneViewButtons eButtons, Ptr<CViewedScene> pViewed)
{
	CVulkanDeviceSource*	pcDeviceSource;

	PreInit();

	mpDraw = OLMalloc<CSceneCanvasDraw>(Lifetime(), pTheme, pcStatus, pViewed);
	pcDeviceSource = dynamic_cast<CVulkanDeviceSource*>(pWindow->GetFactory());
	if (pcDeviceSource && pViewed.IsNull())
	{
		mpDraw->SetVulkanDevice(pcDeviceSource->GetVulkanDevice());
	}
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
	memset(mafWalkValues, 0, sizeof(mafWalkValues));
	mbWalkPosted = false;
	mbSlower = false;
	mfStepScale = 1.0f;
	mfLookSpeed = 1.0f;
	mwCommands = (CEmbeddedObject*)NULL;
	mbCommandsAdded = false;
	mcClicked.Init();
	memset(&msLeft, 0, sizeof(msLeft));
	mbLeft = false;
	mbHoverTold = false;
	mbRight = false;
	mcLeft.Init();
	mcRight.Init();
	mcPress.Init();
	mpcCommandsView = this;

	SetAlignment(CSH_Stretch, CSV_Stretch);
	SetCanGetFocus(true);
	AddInputAction(IAF_Movement, NULL, this, &CSceneView::MovementAction);
	AddInputAction(IAF_Wheel, NULL, this, &CSceneView::WheelAction);
	AddInputAction(IAF_KeyDown, "Button 1", this, &CSceneView::PressAction);
	AddInputAction(IAF_KeyUp, "Button 1", this, &CSceneView::ReleaseAction);
	if (meButtons == SVB_Max)
	{
		AddInputAction(IAF_KeyDown, "Button 3", this, &CSceneView::MiddlePressAction);
		AddInputAction(IAF_KeyUp, "Button 3", this, &CSceneView::MiddleReleaseAction);
		AddInputAction(CIC_StartDragSelect, this, &CSceneView::PressAction);  //The left button with Shift, Control or Alt held is a chord.
		AddInputAction(CIC_StartDragBox, this, &CSceneView::PressAction);
		AddInputAction(CIC_StopDragSelect, this, &CSceneView::ReleaseAction);
		AddInputAction(IAF_KeyDown, "Button 2", this, &CSceneView::RightPressAction);
		AddInputAction(IAF_KeyUp, "Button 2", this, &CSceneView::RightReleaseAction);
		AddInputAction(CIC_ContextMenu, this, &CSceneView::MenuAction)->SetGoesFirst(true);  //Before the menu's own.
	}
	else
	{
		AddInputAction(IAF_KeyDown, "R", this, &CSceneView::RendererAction);
		AddInputAction(IAF_KeyDown, "Home", this, &CSceneView::HomeAction);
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
	U_Float32Array(mafWalkValues, 8);
	U_Bool(mbWalkPosted);
	U_Bool(mbSlower);
	U_Float32(mfStepScale);
	U_Float32(mfLookSpeed);
	W_Pointer(mwCommands);
	U_Bool(mbCommandsAdded);
	U_Unknown(CComponentEvent<CSceneView>, mcClicked);
	U_Data(SSceneViewLeft, msLeft);
	U_Bool(mbLeft);
	U_Bool(mbHoverTold);
	U_Bool(mbRight);
	U_Unknown(CComponentEvent<CSceneView>, mcLeft);
	U_Unknown(CComponentEvent<CSceneView>, mcRight);
	U_Unknown(CComponentEvent<CSceneView>, mcPress);
	U_Pointer(mpcCommandsView);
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
	RemoveCommands();
	mcPress.Kill();
	mcRight.Kill();
	mcLeft.Kill();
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


CComponentEvent<CSceneView>* CSceneView::GetLeftEvent(void) { return &mcLeft; }
SSceneViewLeft* CSceneView::GetLeft(void) { return &msLeft; }
void CSceneView::SetHoverTold(bool bTold) { mbHoverTold = bTold; }
CComponentEvent<CSceneView>* CSceneView::GetRightEvent(void) { return &mcRight; }
CComponentEvent<CSceneView>* CSceneView::GetPressEvent(void) { return &mcPress; }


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
	CComponentInput*	pcInput;
	int32				iRight;
	int32				iDown;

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

	if (mbLeft)
	{
		msLeft.sPointer = msLastPointer;
		if ((abs(psEvent->x - msLeft.sPressed.x) > SCENE_VIEW_CLICK_PIXELS) || (abs(psEvent->y - msLeft.sPressed.y) > SCENE_VIEW_CLICK_PIXELS))
		{
			msLeft.bDragged = true;
		}
		pcInput = GetWindow()->GetComponentInput();
		TellLeft(((pcInput != NULL) && !pcInput->IsSourceDown("Button 1")) ? SVL_Released : SVL_Moved);
	}
	else if (mbHoverTold && !mbWalking && ((iRight != 0) || (iDown != 0)))
	{
		msLeft.sPointer = msLastPointer;
		TellLeft(SVL_Hovered);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The left event's functions are called with the button doing ePhase.
// It isn't told of any more once it's let go or cancelled.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::TellLeft(ESceneViewLeft ePhase)
{
	msLeft.ePhase = ePhase;
	mbLeft = (ePhase == SVL_Pressed) || (ePhase == SVL_Moved);
	mcLeft.Call(this);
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
		mpDraw->Look(iRight * mfLookSpeed, iDown * mfLookSpeed);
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
	mcPress.Call(this);
	msPressed.Init(psEvent->x, psEvent->y);
	msLastPointer.Init(psEvent->x, psEvent->y);
	mbClick = !mbWalking && (mcClicked.NumCalls() > 0);
	psEvent->bPass = true;

	if (!mbWalking && (meButtons == SVB_Max) && (mcLeft.NumCalls() > 0))
	{
		msLeft.sPressed = msPressed;
		msLeft.sPointer = msPressed;
		msLeft.bDragged = false;
		msLeft.bShift = psEvent->bShift;
		msLeft.bControl = psEvent->bControl;
		msLeft.bAlt = psEvent->bAlt;
		TellLeft(SVL_Pressed);
	}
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
	if (mbLeft)
	{
		msLeft.sPointer.Init(psEvent->x, psEvent->y);
		TellLeft(SVL_Released);
	}
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The right button cancels what the left one is doing, and letting it go
// is told of when it didn't.  It goes on, for a context menu.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::RightPressAction(SComponentInputEvent* psEvent)
{
	mbRight = !mbLeft && !mbWalking;
	mcPress.Call(this);  //Which may Leave the view.
	if (mbLeft)
	{
		TellLeft(SVL_Cancelled);
	}
	psEvent->bPass = true;
}


void CSceneView::RightReleaseAction(SComponentInputEvent* psEvent)
{
	if (mbRight)
	{
		mbRight = false;
		msLastPointer.Init(psEvent->x, psEvent->y);
		mcRight.Call(this);
	}
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The right button going down doesn't open the view's context menu, as it
// may end a tool or cancel a drag.  Without a menu it's its parents'.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::MenuAction(SComponentInputEvent* psEvent)
{
	psEvent->bPass = GetContextMenu().IsNull();
}


//////////////////////////////////////////////////////////////////////////
//
// The view's context menu, with its top left at the pointer: for the right
// event.  False if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneView::OpenMenu(void)
{
	SInt32Vec2	sPosition;

	sPosition = GetPosition();
	sPosition.x += msLastPointer.x;
	sPosition.y += msLastPointer.y;
	return OpenContextMenu(sPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// R, with SVB_LeftTurns (with SVB_Max it's View.SwitchRenderer, which has
// no key until a keymap gives it one).
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::RendererAction(SComponentInputEvent* psEvent)
{
	mpDraw->SwitchRenderer();
}


//////////////////////////////////////////////////////////////////////////
//
// Home, with SVB_LeftTurns (with SVB_Max it's View.Home's).
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::HomeAction(SComponentInputEvent* psEvent)
{
	mpDraw->ResetView();
}


void CSceneView::MiddlePressAction(SComponentInputEvent* psEvent)
{
	mcPress.Call(this);
	psEvent->bPass = true;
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
// The view's commands (SVB_Max) are added to pCommands, with their
// default keys, to run this view; they're taken out again as the view
// goes.  Bind the set's keys after (CCommandSet::BindKeys), in a
// component input with the view's contexts (AddContexts).  False, and
// none are added, with SVB_LeftTurns or if pCommands has a command of the
// same name (another view's).
//
//////////////////////////////////////////////////////////////////////////
bool CSceneView::AddCommands(Ptr<CCommandSet> pCommands)
{
	size				i;
	SSceneViewCommand*	psCommand;
	Ptr<CCommand>		pCommand;

	if ((meButtons != SVB_Max) || mwCommands.IsNotNull())
	{
		return false;
	}
	for (i = 0; i < SCENE_VIEW_NUM_COMMANDS; i++)
	{
		if (pCommands->Find(gasSceneViewCommands[i].szName).IsNotNull())
		{
			return gcLogger.Error2(__METHOD__, " The set has a command [", gasSceneViewCommands[i].szName, "] already: one view's commands to a set.", NULL);
		}
	}

	for (i = 0; i < SCENE_VIEW_NUM_COMMANDS; i++)
	{
		psCommand = &gasSceneViewCommands[i];
		if (psCommand->eCommand == SVC_Walk)
		{
			pCommand = pCommands->AddHeld(psCommand->szName, psCommand->szCaption, NULL, Ptr<CImageCel>(), this, &CSceneView::HoldCommand);
		}
		else
		{
			pCommand = pCommands->Add(psCommand->szName, psCommand->szCaption, NULL, Ptr<CImageCel>(), this, &CSceneView::RunCommand);
		}
		pCommand->SetContext(psCommand->szContext);
		pCommand->AddDefaultKeys(psCommand->szKeys);
		if (psCommand->szMoreKeys != NULL)
		{
			pCommand->AddDefaultKeys(psCommand->szMoreKeys);
		}
		if (psCommand->szButton != NULL)
		{
			pCommand->AddDefaultKeys(psCommand->szButton);
		}
		if (StringCompare(psCommand->szContext, SCENE_VIEW_WALKING_CONTEXT) == 0)
		{
			pCommand->SetEnabledCheck(this, &CSceneView::CanWalkCommand);
		}
		else if (psCommand->eCommand == SVC_StartWalk)
		{
			pCommand->SetEnabledCheck(this, &CSceneView::CanStartWalkCommand);
		}
		else if (psCommand->eCommand == SVC_Grid)
		{
			pCommand->SetCheckedCheck(this, &CSceneView::IsGridCommand);
		}
		else if (psCommand->eCommand == SVC_Wireframe)
		{
			pCommand->SetCheckedCheck(this, &CSceneView::IsWireframeCommand);
		}
		else if (psCommand->eCommand == SVC_Unlit)
		{
			pCommand->SetCheckedCheck(this, &CSceneView::IsUnlitCommand);
		}
		else if (psCommand->eCommand == SVC_EdgedFaces)
		{
			pCommand->SetCheckedCheck(this, &CSceneView::AreEdgesCommand);
			pCommand->SetEnabledCheck(this, &CSceneView::CanShowEdgesCommand);
		}
		else if (psCommand->eCommand == SVC_SetKind)
		{
			pCommand->SetEnabledCheck(this, &CSceneView::CanSetKindCommand);
		}
	}
	mwCommands = pCommands;
	mbCommandsAdded = true;
	mpcCommandsView->mwCommands = pCommands;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes the view's commands out of the set AddCommands put them in.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::RemoveCommands(void)
{
	size				i;
	Ptr<CCommandSet>	pCommands;
	CComponentInput*	pcInput;

	if (!mbCommandsAdded || mwCommands.IsNull())
	{
		return;
	}
	pCommands = mwCommands.Get();
	pcInput = GetWindow().IsNotNull() ? GetWindow()->GetComponentInput() : NULL;
	for (i = 0; i < SCENE_VIEW_NUM_COMMANDS; i++)
	{
		pCommands->Remove(gasSceneViewCommands[i].szName, pcInput);
	}
	mwCommands = (CEmbeddedObject*)NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The view's key contexts: SCENE_VIEW_CONTEXT, and SCENE_VIEW_WALKING_
// CONTEXT inside it.  Typing contexts, so W and Z can be bound in them.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneView::AddContexts(CComponentInput* pcInput)
{
	return pcInput->AddContext(SCENE_VIEW_CONTEXT, NULL, true) && pcInput->AddContext(SCENE_VIEW_WALKING_CONTEXT, SCENE_VIEW_CONTEXT, true);
}


//////////////////////////////////////////////////////////////////////////
//
// For a program that doesn't keep a keymap of its own: the view's
// commands go in the window's set (made if it has none), and with the
// window's component input their keys are bound.  Call it once the
// window has its component input.  False if they couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneView::UseWindowCommands(void)
{
	Ptr<CWindow>		pWindow;
	Ptr<CCommandSet>	pCommands;
	CComponentInput*	pcInput;

	pWindow = GetWindow();
	pCommands = pWindow->GetCommands();
	if (pCommands.IsNull())
	{
		pCommands = OLMalloc<CCommandSet>(Lifetime());
		pWindow->SetCommands(pCommands);
	}
	if (!AddCommands(pCommands))
	{
		return false;
	}
	pcInput = pWindow->GetComponentInput();
	if (pcInput == NULL)
	{
		return true;
	}
	return AddContexts(pcInput) && pCommands->BindKeys(pcInput);
}


//////////////////////////////////////////////////////////////////////////
//
// With SVB_Max the view's keys are its commands', read in its context.
//
//////////////////////////////////////////////////////////////////////////
const char* CSceneView::GetKeyContext(void)
{
	if (meButtons != SVB_Max)
	{
		return CCanvas::GetKeyContext();
	}
	return mbWalking ? SCENE_VIEW_WALKING_CONTEXT : SCENE_VIEW_CONTEXT;
}


//////////////////////////////////////////////////////////////////////////
//
// The commands this view added (AddCommands) run pcView, NULL for this one
// itself.  Whoever gives it one takes it off before that one goes.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::SetCommandsView(CSceneView* pcView)
{
	mpcCommandsView = pcView ? pcView : this;
	if (mbCommandsAdded)
	{
		mpcCommandsView->mwCommands = mwCommands;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A command of the view that isn't held (see gasSceneViewCommands).
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::RunCommand(CCommand* pcCommand)
{
	SSceneViewCommand*	psCommand;

	psCommand = SceneViewCommand(pcCommand->GetName());
	if (psCommand != NULL)
	{
		mpcCommandsView->Run(psCommand);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Run(SSceneViewCommand* psCommand)
{
	miLastWheel = 0;
	switch (psCommand->eCommand)
	{
	case SVC_SwitchRenderer:
		mpDraw->SwitchRenderer();
		break;
	case SVC_Home:
		mpDraw->KeepView();
		mpDraw->ResetView();
		break;
	case SVC_ZoomExtents:
		mpDraw->KeepView();
		mpDraw->ZoomExtents();
		break;
	case SVC_UndoView:
		mpDraw->UndoView();
		break;
	case SVC_RedoView:
		mpDraw->RedoView();
		break;
	case SVC_Grid:
		mpDraw->SetGridShown(!mpDraw->IsGridShown());
		break;
	case SVC_SetKind:
		mpDraw->KeepView();
		mpDraw->SetKind((ETurntableKind)psCommand->uiValue);
		break;
	case SVC_Wireframe:
		mpDraw->SwitchWireframe();
		break;
	case SVC_Unlit:
		mpDraw->SetShading((mpDraw->GetShading() == RSH_Unlit) ? RSH_Shaded : RSH_Unlit);
		break;
	case SVC_EdgedFaces:
		mpDraw->SetEdgesShown(!mpDraw->AreEdgesShown());
		break;
	case SVC_StartWalk:
		StartWalk();
		break;
	case SVC_Slower:
		mbSlower = !mbSlower;
		break;
	case SVC_LongerStep:
		mfStepScale *= 2.0f;
		break;
	case SVC_ShorterStep:
		mfStepScale *= 0.5f;
		break;
	case SVC_ResetStep:
		mfStepScale = 1.0f;
		break;
	case SVC_Level:
		mpDraw->Level();
		break;
	case SVC_EndWalk:
		EndWalk();
		break;
	case SVC_Walk:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A held command of the view: walking one way while its keys are down.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::HoldCommand(CCommand* pcCommand, bool bDown)
{
	SSceneViewCommand*	psCommand;

	psCommand = SceneViewCommand(pcCommand->GetName());
	if (psCommand != NULL)
	{
		mpcCommandsView->HoldWalk(psCommand->uiValue, bDown, pcCommand->GetValue());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of mafWalkValues is uiBit's (one of SVWK_*).
//
//////////////////////////////////////////////////////////////////////////
size CSceneView::WalkIndex(uint32 uiBit)
{
	size	i;

	for (i = 0; i < SVWK_Count; i++)
	{
		if (uiBit == (1u << i))
		{
			return i;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How far uiBit's way is to be walked this step: the part of a whole step
// its keys are pushed, 0 if they aren't held.
//
//////////////////////////////////////////////////////////////////////////
float32 CSceneView::WalkValue(uint32 uiBit)
{
	return (muiWalkKeys & uiBit) ? mafWalkValues[WalkIndex(uiBit)] : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the walking commands and Walk.Start can run: while walking, and
// while not.  And whether what View.Grid turns on and off is on.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneView::CanWalkCommand(void) { return mpcCommandsView->mbWalking; }
bool CSceneView::CanStartWalkCommand(void) { return CanSetKindCommand() && !mpcCommandsView->mpDraw->GetView().IsFlat(); }
bool CSceneView::CanSetKindCommand(void) { return !mpcCommandsView->mbWalking; }
bool CSceneView::IsGridCommand(void) { return mpcCommandsView->mpDraw->IsGridShown(); }
bool CSceneView::IsWireframeCommand(void) { return mpcCommandsView->mpDraw->GetShading() == RSH_Wireframe; }
bool CSceneView::IsUnlitCommand(void) { return mpcCommandsView->mpDraw->GetShading() == RSH_Unlit; }
bool CSceneView::AreEdgesCommand(void) { return mpcCommandsView->mpDraw->AreEdgesShown(); }
bool CSceneView::CanShowEdgesCommand(void) { return !IsWireframeCommand(); }  //A wireframe is all edges.


//////////////////////////////////////////////////////////////////////////
//
// While walking, uiBit's way is walked from now while bDown, starting
// the steps if none is posted, each step fValue of a whole one (a stick
// pushed part way walks slower; a key is 1).  Let go, it stops.  Told
// again while down, the steps from then are as long as fValue says.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::HoldWalk(uint32 uiBit, bool bDown, float32 fValue)
{
	if (!bDown)
	{
		muiWalkKeys &= ~uiBit;
		return;
	}
	if (!mbWalking)
	{
		return;
	}
	mafWalkValues[WalkIndex(uiBit)] = (fValue > 1.0f) ? 1.0f : fValue;
	muiWalkKeys |= uiBit;
	if (!mbWalkPosted)
	{
		WalkStep();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The walk is one change for undoing.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::StartWalk(void)
{
	if (mbLeft)
	{
		TellLeft(SVL_Cancelled);
	}
	mpDraw->KeepView();
	miLastWheel = 0;
	mbWalking = true;
	muiWalkKeys = 0;
	mbSlower = false;
	mbClick = false;
	KeysChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::EndWalk(void)
{
	mbWalking = false;
	muiWalkKeys = 0;
	mpDraw->SetWalking(false, NULL);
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
// Another view is worked in from now: walking ends, and so does what the
// buttons were doing.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::Leave(void)
{
	if (mbWalking)
	{
		EndWalk();
	}
	if (mbLeft)
	{
		TellLeft(SVL_Cancelled);
	}
	mbClick = false;
	mbMiddle = false;
	mbRight = false;
	miLastWheel = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The view's line of help (SVB_Max), saying the keys its commands have
// now: "Middle drag pans, ...; wheel zooms.  Z fits, Shift+Z undoes,
// ...".  A command with no keys is left out.  Without commands (not
// added, or SVB_LeftTurns) only the mouse is said.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::AppendHelp(CChars* pszDest)
{
	Ptr<CCommandSet>	pCommands;

	if (meButtons != SVB_Max)
	{
		pszDest->Append("Left drag turns, middle or right drag pans; wheel zooms.");
		return;
	}
	pszDest->Append("Middle drag pans, Alt turns, Control+Alt zooms; wheel zooms.");
	if (mwCommands.IsNull())
	{
		return;
	}
	pCommands = mwCommands.Get();
	pszDest->Append("  ");
	if (SceneViewPhrases(pszDest, &pCommands, gaszSceneViewHelpNames, gaszSceneViewHelpSaid, ", "))
	{
		pszDest->Append('.');
	}
	else
	{
		pszDest->RemoveFromEnd(2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the status says of walking, saying the keys its commands have now:
// "W or Up, S or Down, A or Left, D or Right walk; Escape ends; Space or
// Shift+Up rises, ...; drag to look; ...", the most wanted first, as the
// end of the line may not show.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::AppendWalkingHelp(CChars* pszDest)
{
	Ptr<CCommandSet>	pCommands;
	CChars				szSteps;

	if (mwCommands.IsNull())
	{
		pszDest->Append("drag to look");
		return;
	}
	pCommands = mwCommands.Get();
	if (SceneViewPhrases(pszDest, &pCommands, gaszSceneViewWalkNames, NULL, ", "))
	{
		pszDest->Append(" walk; ");
	}
	if (SceneViewPhrases(pszDest, &pCommands, gaszSceneViewEndNames, gaszSceneViewEndSaid, ", "))
	{
		pszDest->Append("; ");
	}
	if (SceneViewPhrases(pszDest, &pCommands, gaszSceneViewRiseNames, gaszSceneViewRiseSaid, ", "))
	{
		pszDest->Append("; ");
	}
	if (SceneViewPhrases(pszDest, &pCommands, gaszSceneViewRollNames, gaszSceneViewRollSaid, ", "))
	{
		pszDest->Append("; ");
	}
	pszDest->Append("drag to look");
	szSteps.Init();
	if (SceneViewPhrases(&szSteps, &pCommands, gaszSceneViewStepNames, gaszSceneViewStepSaid, ", "))
	{
		pszDest->Append("; ");
		pszDest->Append(szSteps);
	}
	szSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The commands' keys were changed (a keymap's): while walking, the status
// says the new ones.  Whoever shows AppendHelp's line makes it again.
//
//////////////////////////////////////////////////////////////////////////
void CSceneView::KeysChanged(void)
{
	CChars	szHelp;

	if (!mbWalking)
	{
		return;
	}
	szHelp.Init();
	AppendWalkingHelp(&szHelp);
	mpDraw->SetWalking(true, szHelp.Text());
	szHelp.Kill();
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
	if (mbSlower)
	{
		fStep /= SCENE_VIEW_WALK_SLOWER;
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
	float32	fRoll;

	mbWalkPosted = false;
	if (!mbWalking || (muiWalkKeys == 0))
	{
		return;
	}

	fStep = GetWalkStep();
	fForward = (WalkValue(SVWK_Forward) - WalkValue(SVWK_Back)) * fStep;
	fRight = (WalkValue(SVWK_Right) - WalkValue(SVWK_Left)) * fStep;
	fUp = (WalkValue(SVWK_Rise) - WalkValue(SVWK_Fall)) * fStep;
	fRoll = (WalkValue(SVWK_RollLeft) - WalkValue(SVWK_RollRight)) * SCENE_VIEW_WALK_ROLL * mfLookSpeed;
	mpDraw->Walk(fForward, fRight, fUp);
	if (fRoll != 0)
	{
		mpDraw->Roll(fRoll);
	}

	GetWindow()->PostAfter(SCENE_VIEW_WALK_MILLISECONDS, this, &CSceneView::WalkStep);
	mbWalkPosted = true;
}
