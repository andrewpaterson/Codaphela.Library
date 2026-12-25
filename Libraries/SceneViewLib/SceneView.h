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
#ifndef __SCENE_VIEW_H__
#define __SCENE_VIEW_H__
#include "StandardLib/WeakPointer.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/ComponentEvent.h"
#include "SceneCanvasDraw.h"


#define SCENE_VIEW_ZOOM_FACTOR		1.1f	//For each roll of the wheel.
#define SCENE_VIEW_CLICK_PIXELS		4		//How far the pointer may move between pressing and letting go of the left button for a click.
#define SCENE_VIEW_DRAG_ZOOM		1.01f	//For each pixel dragged up, with SVB_Max's Control+Alt and the middle button.
#define SCENE_VIEW_WHEEL_RUN		500		//Milliseconds between rolls of the wheel that are one change to the view for undoing.
#define SCENE_VIEW_WALK_STEP		0.02f	//Of the scene's radius, what walking moves each step (SVB_Max).
#define SCENE_VIEW_WALK_MILLISECONDS	16		//Between steps while a key to walk with is held.
#define SCENE_VIEW_WALK_SLOWER		4.0f	//Z's step while walking: the step divided by it.
#define SCENE_VIEW_WALK_ROLL		0.02f	//Radians Q and E roll the view each step, by the look speed.
#define SCENE_VIEW_CONTEXT			"3D View"	//Where the view's keys are bound (SVB_Max), while it isn't walking.
#define SCENE_VIEW_WALKING_CONTEXT	"Walking"	//Inside SCENE_VIEW_CONTEXT: while it walks, so its keys come first.


//Which buttons move the view.
enum ESceneViewButtons
{
	SVB_LeftTurns,		//The left button's drag turns the view and the middle or right button's pans.
	SVB_Max,			//As 3D Studio Max's: the middle button's drag pans, with Alt turns the view, with Control+Alt zooms; the left button is left for what's being worked on.
};


//Which way a turn of the view is kept to, with Shift held (SVB_Max).
enum ESceneViewAxis
{
	SVA_Either,		//Not yet chosen: the first movement chooses.
	SVA_Across,		//Yaw only.
	SVA_UpDown,		//Pitch only.
};


//What the left button is doing (CSceneView::GetLeftEvent).
enum ESceneViewLeft
{
	SVL_Pressed,
	SVL_Moved,		//The pointer moved with it down.
	SVL_Released,
	SVL_Cancelled,	//The right button was pressed while it was down, or the view started to walk: it isn't told of again until it's next pressed.
	SVL_Hovered,	//The pointer moved with it up, for one who asks (CSceneView::SetHoverTold).  Where it was last pressed is as it was.
};


struct SSceneViewCommand;
struct SSceneViewLeft
{
	ESceneViewLeft	ePhase;
	SInt32Vec2		sPressed;  //Where in the view it went down,
	SInt32Vec2		sPointer;  //and where the pointer is.
	bool			bDragged;  //It has been further than SCENE_VIEW_CLICK_PIXELS from there: let go it isn't a click.
	bool			bShift;  //Held when it went down.
	bool			bControl;
	bool			bAlt;
};


//A canvas showing a scene (its draw is a CSceneCanvasDraw) with the view's mouse and keys: a drag turns or pans the view
//(by meButtons), the wheel zooms, Home puts the view back and, but for SVB_Max, R switches between Vulkan and the rasteriser
//(with SVB_Max it's a command with no key, as R is Max's for scaling).  The left
//button pressed and let go without moving further than SCENE_VIEW_CLICK_PIXELS is a click, which its click event tells of
//(GetClick is where); with SVB_LeftTurns anything further is a drag.  What else a page wants of its keys it adds
//(AddInputAction).
//With SVB_Max the left button is whoever's holds the view: the left event tells of its pressing, each movement with it down and its
//letting go, or its cancelling (GetLeft), with the keys held, and of the pointer's movements with it up if asked to
//(SetHoverTold: a height set by moving, after a drag); and the right event of the right button let go when it cancelled
//nothing.  Neither tells of anything while walking.  The press event tells of any button going down, before the view does anything
//with it.
//The view's context menu isn't opened by the right button going down, as another component's is, but by whoever is told of the
//right event, with OpenMenu, if the click wasn't for something else.
//
//With SVB_Max, as 3D Studio Max's: the wheel zooms about the point under the pointer, Shift held while turning keeps the
//turn to the way it first moved, Z fits the scene to the view the way it looks (Zoom Extents), and each drag, run of the
//wheel, Z and Home is kept to be undone by Shift+Z and redone by Shift+Y (CSceneCanvasDraw::KeepView).  G shows the home grid
//and hides it.  T, B, F and L make the view Top, Bottom, Front and Left, U a flat view the way it looks and P one in perspective
//(STurntable's kinds; Back and Right are commands with no key), each a change that is undone as the others are.  F3 makes it a
//wireframe and back, and F4 draws its meshes' edges over their faces and doesn't; unlit is a command with no key.
//The up arrow, in perspective, starts walking, as Max's Walkthrough: W or the up arrow walks forward, S or the down arrow back, A or the
//left arrow left, D or the right arrow right; Space, or Shift+up, rises and the right button, C or Shift+down falls;
//Q rolls left and E right; a step every SCENE_VIEW_WALK_MILLISECONDS while a key or the right button is held.  The left
//button's drag looks about from where the eye is (as fast as SetLookSpeed says); Shift+Space looks level and unrolled.
//Z toggles walking slower, ] and [ double and halve the step and Alt+[ puts it back.  Esc ends it; the walk is one
//change for undoing, and the left button doesn't click while walking.
//
//With SVB_Max those keys are the defaults of commands (View.* and Walk.*), so a keymap can change them: AddCommands puts
//them in a set, AddContexts gives a component input their contexts, and UseWindowCommands does both for the window.
//The view's key context is SCENE_VIEW_CONTEXT, or SCENE_VIEW_WALKING_CONTEXT while it walks (inside it, so Shift+Z still
//undoes); the walking keys are held commands, told when they go down and up.  The commands run this view, or the one
//SetCommandsView says: one SVB_Max view's to a set.  The right button is one of Walk.Fall's keys, in the walking context only, so everywhere else it's what
//it always is; the drags and the wheel aren't in the keymap.  With SVB_LeftTurns R and Home are input actions, and there
//are no commands.
//AppendHelp is a line of help saying the commands' keys as they are now, and the status says the walking keys while
//it walks; after a keymap changes them, KeysChanged says the new ones in the status (the line's holder makes it again).
class CSceneView : public CCanvas
{
CONSTRUCTABLE(CSceneView);
DESTRUCTABLE(CSceneView);
protected:
	Ptr<CSceneCanvasDraw>		mpDraw;
	ESceneViewButtons			meButtons;
	SInt32Vec2					msLastPointer;  //In the view, at the last movement over it.
	SInt32Vec2					msPressed;  //Where the left button went down.
	bool						mbClick;  //The left button is down and hasn't moved far enough to be a drag.
	bool						mbMiddle;  //The middle button was down at the last movement (SVB_Max).
	bool						mbDragKept;  //The view was kept before this drag of the middle button changed it.
	ESceneViewAxis				meAxis;  //Which way this drag's turn is kept to with Shift held.
	int64						miLastWheel;  //When the wheel last rolled in a run kept as one change, 0 if the run has ended.
	bool						mbWalking;  //Max's Walkthrough is on (SVB_Max).
	uint32						muiWalkKeys;  //Bits of the ways to walk that are held: its held commands' (SVWK_*).
	float32						mafWalkValues[8];  //How far each way's keys are pushed, by its bit's index: 1 for a key, less for a stick part way.
	bool						mbWalkPosted;  //WalkStep is posted to the window.
	bool						mbSlower;  //Z while walking: each step SCENE_VIEW_WALK_SLOWER times shorter.
	float32						mfStepScale;  //] and [ double and halve it, Alt+[ puts it back to 1.
	float32						mfLookSpeed;  //Looking about while walking turns by this times what orbiting does for a drag.
	Weak<CCommandSet>			mwCommands;  //The set with the view's commands, for their keys,
	bool						mbCommandsAdded;  //which this view put there (AddCommands), and takes them from as it goes.
	CComponentEvent<CSceneView>	mcClicked;
	SSceneViewLeft				msLeft;
	bool						mbLeft;  //The left button is down and the left event is being told of it.
	bool						mbHoverTold;  //The left event is told of the pointer moving with the button up.
	bool						mbRight;  //The right button is down and cancelled nothing.
	CComponentEvent<CSceneView>	mcLeft;
	CComponentEvent<CSceneView>	mcRight;
	CComponentEvent<CSceneView>	mcPress;
	CSceneView*					mpcCommandsView;  //What the commands it added run (SetCommandsView), itself unless told: not held.

public:
	void							Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus, ESceneViewButtons eButtons, Ptr<CViewedScene> pViewed = Ptr<CViewedScene>());
	void							Class(void) override;
	void							Free(void) override;

	Ptr<CSceneCanvasDraw>			GetDraw(void) const;
	CComponentEvent<CSceneView>*	GetClickEvent(void);
	SInt32Vec2						GetClick(void) const;
	CComponentEvent<CSceneView>*	GetLeftEvent(void);
	SSceneViewLeft*					GetLeft(void);
	void							SetHoverTold(bool bTold);
	CComponentEvent<CSceneView>*	GetRightEvent(void);
	bool							OpenMenu(void);
	CComponentEvent<CSceneView>*	GetPressEvent(void);
	void							FocusView(void);

	void							MovementAction(SComponentInputEvent* psEvent);
	void							WheelAction(SComponentInputEvent* psEvent);
	void							PressAction(SComponentInputEvent* psEvent);
	void							ReleaseAction(SComponentInputEvent* psEvent);
	void							RendererAction(SComponentInputEvent* psEvent);
	void							HomeAction(SComponentInputEvent* psEvent);
	void							MiddlePressAction(SComponentInputEvent* psEvent);
	void							MiddleReleaseAction(SComponentInputEvent* psEvent);
	void							RightPressAction(SComponentInputEvent* psEvent);
	void							RightReleaseAction(SComponentInputEvent* psEvent);
	void							MenuAction(SComponentInputEvent* psEvent);

	bool							AddCommands(Ptr<CCommandSet> pCommands);
	static bool						AddContexts(CComponentInput* pcInput);
	bool							UseWindowCommands(void);
	void							SetCommandsView(CSceneView* pcView);
	const char*						GetKeyContext(void) override;
	void							RunCommand(CCommand* pcCommand);
	void							HoldCommand(CCommand* pcCommand, bool bDown);
	bool							CanWalkCommand(void);
	bool							CanStartWalkCommand(void);
	bool							CanSetKindCommand(void);
	bool							IsGridCommand(void);
	bool							IsWireframeCommand(void);
	bool							IsUnlitCommand(void);
	bool							AreEdgesCommand(void);
	bool							CanShowEdgesCommand(void);

	bool							IsWalking(void) const;
	void							Leave(void);
	void							AppendHelp(CChars* pszDest);
	void							AppendWalkingHelp(CChars* pszDest);
	void							KeysChanged(void);
	float32							GetWalkStep(void);
	void							SetLookSpeed(float32 fSpeed);
	float32							GetLookSpeed(void) const;
	void							WalkStep(void);
	void							DragHeld(int32 iRight, int32 iDown, bool bLeft, bool bMiddle, bool bRight, bool bShift, bool bControl, bool bAlt);
	void							WheelAt(int32 x, int32 y, bool bForward, int64 iNow);

protected:
	void							Drag(int32 iRight, int32 iDown);
	void							KeepDrag(void);
	void							TellLeft(ESceneViewLeft ePhase);
	void							Run(SSceneViewCommand* psCommand);
	void							StartWalk(void);
	void							EndWalk(void);
	void							HoldWalk(uint32 uiBit, bool bDown, float32 fValue);
	static size						WalkIndex(uint32 uiBit);
	float32							WalkValue(uint32 uiBit);
	void							RemoveCommands(void);
};


#endif // __SCENE_VIEW_H__

