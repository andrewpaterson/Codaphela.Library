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
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentEvent.h"
#include "SceneCanvasDraw.h"


#define SCENE_VIEW_ZOOM_FACTOR		1.1f	//For each roll of the wheel.
#define SCENE_VIEW_CLICK_PIXELS		4		//How far the pointer may move between pressing and letting go of the left button for a click.
#define SCENE_VIEW_DRAG_ZOOM		1.01f	//For each pixel dragged up, with SVB_Max's Control+Alt and the middle button.
#define SCENE_VIEW_WHEEL_RUN		500		//Milliseconds between rolls of the wheel that are one change to the view for undoing.
#define SCENE_VIEW_WALK_STEP		0.02f	//Of the scene's radius, what walking moves each step (SVB_Max).
#define SCENE_VIEW_WALK_MILLISECONDS	16		//Between steps while a key to walk with is held.
#define SCENE_VIEW_WALK_FASTER		4.0f	//Q's step, times the step, and Z's divided by it.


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


//A canvas showing a scene (its draw is a CSceneCanvasDraw) with the view's mouse and keys: a drag turns or pans the view
//(by meButtons), the wheel zooms, R switches between Vulkan and the rasteriser and Home puts the view back.  The left
//button pressed and let go without moving further than SCENE_VIEW_CLICK_PIXELS is a click, which its click event tells of
//(GetClick is where); with SVB_LeftTurns anything further is a drag.  What else a page wants of its keys it adds
//(AddInputAction).
//With SVB_Max, as 3D Studio Max's: the wheel zooms about the point under the pointer, Shift held while turning keeps the
//turn to the way it first moved, Z fits the scene to the view the way it looks (Zoom Extents), and each drag, run of the
//wheel, Z and Home is kept to be undone by Shift+Z and redone by Shift+Y (CSceneCanvasDraw::KeepView).
//The up arrow starts walking, as Max's Walkthrough: W or the up arrow walks forward, S or the down arrow back, A or the
//left arrow left, D or the right arrow right, E or Shift+up up and C or Shift+down down, a step every
//SCENE_VIEW_WALK_MILLISECONDS while a key is held.  The left button's drag looks about from where the eye is (as fast
//as SetLookSpeed says), with Space held only across; Shift+Space looks level.  Q and Z toggle walking faster and slower, ] and [ double and
//halve the step and Alt+[ puts it back.  A right click or Esc ends it; the walk is one change for undoing, and the
//left button doesn't click while walking.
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
	uint32						muiWalkKeys;  //Bits of the keys to walk with that are held (see gasSceneViewWalkKeys).
	bool						mbWalkPosted;  //WalkStep is posted to the window.
	bool						mbFaster;  //Q: each step SCENE_VIEW_WALK_FASTER times as far.
	bool						mbSlower;  //Z while walking: each step SCENE_VIEW_WALK_FASTER times shorter.
	float32						mfStepScale;  //] and [ double and halve it, Alt+[ puts it back to 1.
	bool						mbLookAcross;  //Space is held while walking: looking about only turns across.
	float32						mfLookSpeed;  //Looking about while walking turns by this times what orbiting does for a drag.
	CComponentEvent<CSceneView>	mcClicked;

public:
	void							Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus, ESceneViewButtons eButtons);
	void							Class(void) override;
	void							Free(void) override;

	Ptr<CSceneCanvasDraw>			GetDraw(void) const;
	CComponentEvent<CSceneView>*	GetClickEvent(void);
	SInt32Vec2						GetClick(void) const;
	void							FocusView(void);

	void							MovementAction(SComponentInputEvent* psEvent);
	void							WheelAction(SComponentInputEvent* psEvent);
	void							PressAction(SComponentInputEvent* psEvent);
	void							ReleaseAction(SComponentInputEvent* psEvent);
	void							RendererAction(SComponentInputEvent* psEvent);
	void							HomeAction(SComponentInputEvent* psEvent);
	void							MiddleReleaseAction(SComponentInputEvent* psEvent);
	void							WalkKeyDownAction(SComponentInputEvent* psEvent);
	void							WalkKeyUpAction(SComponentInputEvent* psEvent);
	void							WalkChordAction(SComponentInputEvent* psEvent);
	void							EndWalkAction(SComponentInputEvent* psEvent);
	bool							IsWalking(void) const;
	float32							GetWalkStep(void);
	void							SetLookSpeed(float32 fSpeed);
	float32							GetLookSpeed(void) const;
	void							WalkStep(void);
	void							ZAction(SComponentInputEvent* psEvent);
	void							YAction(SComponentInputEvent* psEvent);
	void							DragHeld(int32 iRight, int32 iDown, bool bLeft, bool bMiddle, bool bRight, bool bShift, bool bControl, bool bAlt);
	void							WheelAt(int32 x, int32 y, bool bForward, int64 iNow);

protected:
	void							Drag(int32 iRight, int32 iDown);
	void							KeepDrag(void);
	void							StartWalk(void);
	void							EndWalk(void);
};


#endif // __SCENE_VIEW_H__

