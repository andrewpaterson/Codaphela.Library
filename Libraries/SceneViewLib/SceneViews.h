#ifndef __SCENE_VIEWS_H__
#define __SCENE_VIEWS_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

** ------------------------------------------------------------------------ **/
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/DoubleClick.h"
#include "WindowLib/Label.h"
#include "WindowLib/RoundedCorners.h"
#include "WindowLib/SplitContainer.h"
#include "WindowLib/WindowTheme.h"
#include "SceneView.h"


#define SCENE_VIEWS_ACROSS			2
#define SCENE_VIEWS_NUM				4	//The top row's first: Max's Top, Front, Left and Perspective.
#define SCENE_VIEWS_PERSPECTIVE		3	//Which is active at the start.
#define SCENE_VIEWS_FRAME			2	//Pixels of the frame round a view, the active one's in the theme's accent.

#define SCENE_VIEWS_TURN			30	//Milliseconds of views that aren't active drawn after a frame of the active one,
#define SCENE_VIEWS_QUIET			100	//or one of any length once the active one hasn't been drawn for this long,
#define SCENE_VIEWS_LONGEST			500	//or once it has waited this long,
#define SCENE_VIEWS_SHARE			10	//and this many times what it takes, so that while the active one is being drawn each other takes up to a tenth more.
#define SCENE_VIEWS_LOOK			10	//Between looks at whether one that waits may be drawn.


//In a view's top left corner, drawn over its scene: its name and how it's drawn ("Front, Wireframe").  A press on it makes the view
//the active one, and is no press in the view.  The right button opens its context menu, and a double click has the view fill the
//room, or puts the others back.  It's part of the view: the pointer moving over it, the wheel and the middle button are the view's,
//and the right button too while the view walks.
class CSceneViewCaption : public CLabel
{
CONSTRUCTABLE(CSceneViewCaption);
DESTRUCTABLE(CSceneViewCaption);
protected:
	CSceneView*							mpcView;  //Which it's in, not held.
	SClickCount							msClicks;
	CComponentEvent<CSceneViewCaption>	mcPressed;
	CComponentEvent<CSceneViewCaption>	mcDoubleClicked;

public:
	void								Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CSceneView* pcView);
	void								Class(void) override;
	void								Free(void) override;

	CComponentEvent<CSceneViewCaption>*	GetPressedEvent(void);
	CComponentEvent<CSceneViewCaption>*	GetDoubleClickEvent(void);

	void								PressAction(SComponentInputEvent* psEvent);
	void								RightPressAction(SComponentInputEvent* psEvent);
	void								MiddlePressAction(SComponentInputEvent* psEvent);
};


//Four views of one scene as 3D Studio Max's viewports are: Top, Front, Left and Perspective, two by two, each with its caption
//in its corner.  They're islands as docking's panes are (CDockGroup), with rounded corners and gaps between them that are dragged.  The two rows are split at the same place.  They're SVB_Max views (CSceneView) of the
//one CViewedScene, and what is the holder's to be told it asks each of them for.
//
//One is active, with a frame round it: the view's commands act on it (AddCommands), it says what it draws in the status label, and it
//has the keys.  A press of any button in a view or on its caption makes it active, before the view does anything else with the
//press; the activated event says so.  A right click that did isn't told of as one.  One left while walking stops.  A caption's menu
//is the view's commands (FillMenu).
//
//View.Maximise (Alt+W) has the active one fill the room, and puts the others back (SetOne), as a double click on a caption
//does with its view; View.ZoomExtentsAll (Alt+Z) is Zoom Extents in every view.
//
//When all of them are to be drawn again the active one is, and the others take turns (AskTurn), so that a scene that takes long to
//draw doesn't hold up the mouse: at once if they're quick, else one at a time once the active one is still.
//Design page: Docs/libraries/supportlib/scenes.md
class CSceneViews : public CSplitContainer
{
CONSTRUCTABLE(CSceneViews);
DESTRUCTABLE(CSceneViews);
protected:
	Ptr<CSplitContainer>			mapRows[SCENE_VIEWS_NUM / SCENE_VIEWS_ACROSS];
	Ptr<CClearCanvasDraw>			mapFrames[SCENE_VIEWS_NUM];  //What's behind a view, seen round it,
	Ptr<CRoundedCorners>			mapCorners[SCENE_VIEWS_NUM];  //and round its corners, in the same colour.
	Ptr<CSceneViewCaption>			mapCaptions[SCENE_VIEWS_NUM];
	Ptr<CSceneView>					mapViews[SCENE_VIEWS_NUM];
	int64							maiWaiting[SCENE_VIEWS_NUM];  //Since when a view has waited to be drawn, 0 if it isn't.
	size							muiActive;
	bool							mbOne;
	Ptr<CWindowTheme>				mpTheme;
	CLabel*							mpcStatus;  //The holder's, not held.
	ARGB32							muiFrame;
	ARGB32							muiActiveFrame;
	Weak<CCommandSet>				mwCommands;
	CComponentEvent<CSceneViews>	mcActivated;

public:
	void							Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus);
	void							Class(void) override;
	void							Free(void) override;

	Ptr<CSceneView>					GetView(size uiView) const;
	Ptr<CSceneViewCaption>			GetCaption(size uiView) const;
	Ptr<CViewedScene>				GetViewed(void);
	Ptr<CSceneView>					GetActive(void) const;
	size							GetActiveIndex(void) const;
	void							SetActive(size uiView);
	CComponentEvent<CSceneViews>*	GetActivatedEvent(void);
	void							SetOne(bool bOne);
	bool							IsOne(void);

	bool							AddCommands(Ptr<CCommandSet> pCommands);
	void							MaximiseCommand(void);
	void							ZoomExtentsAll(void);
	static void						AddKinds(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands);
	static void						AddShadings(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands);
	void							LinesChanged(void);

	bool							AskTurn(CSceneCanvasDraw* pcDraw);
	void							GiveTurns(void);
	void							GiveTurnsAt(int64 iNow);
	bool							IsWaiting(size uiView) const;

	void							ViewPressed(CSceneView* pcView);
	void							CaptionPressed(CSceneViewCaption* pcCaption);
	void							CaptionDoubleClicked(CSceneViewCaption* pcCaption);
	void							LookChanged(CSceneCanvasDraw* pcDraw);
	void							RowShared(CSplitContainer* pcRow);

protected:
	void							SetGap(Ptr<CSplitContainer> pSplit);
	Ptr<CComponent>					MakePane(Ptr<CWindowTheme> pTheme, size uiView, Ptr<CViewedScene> pViewed);
	void							FillMenu(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands);
	size							FindView(CSceneCanvasDraw* pcDraw);
	bool							IsViewShown(size uiView) const;
	size							FindLongestWaiting(void) const;
	void							ShowActive(void);
};


#endif // __SCENE_VIEWS_H__

