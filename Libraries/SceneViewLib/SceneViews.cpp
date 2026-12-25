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
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/Window.h"
#include "SceneViews.h"


#define SCENE_VIEWS_CAPTION_LEFT	6	//Pixels from a view's left to its caption.
#define SCENE_VIEWS_CAPTION_TOP		4	//And from its top.


static const ETurntableKind	gaeSceneViewsKinds[SCENE_VIEWS_NUM] = { TTK_Top, TTK_Front, TTK_Left, TTK_Perspective };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneViewCaption::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CSceneView* pcView)
{
	PreInit();

	CLabel::Init(pWindow, pTheme->GetFont(), "");
	mpcView = pcView;
	msClicks.Init();
	mcPressed.Init();
	mcDoubleClicked.Init();
	SetAlignment(CSH_Left, CSV_Top);
	SetCanGetFocus(true);  //A press is given to what it gives the keys to.
	AddInputAction(IAF_KeyDown, "Button 1", this, &CSceneViewCaption::PressAction);  //The buttons themselves, as the view takes them.
	AddInputAction(CIC_StartDragSelect, this, &CSceneViewCaption::PressAction);  //With Shift, Control or Alt held.
	AddInputAction(CIC_StartDragBox, this, &CSceneViewCaption::PressAction);
	AddInputAction(IAF_KeyDown, "Button 2", this, &CSceneViewCaption::RightPressAction);
	AddInputAction(IAF_KeyDown, "Button 3", this, &CSceneViewCaption::MiddlePressAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneViewCaption::Class(void)
{
	CLabel::Class();
	U_Pointer(mpcView);
	U_Data(SClickCount, msClicks);
	U_Unknown(CComponentEvent<CSceneViewCaption>, mcPressed);
	U_Unknown(CComponentEvent<CSceneViewCaption>, mcDoubleClicked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneViewCaption::Free(void)
{
	mcDoubleClicked.Kill();
	mcPressed.Kill();
	CLabel::Free();
}


CComponentEvent<CSceneViewCaption>* CSceneViewCaption::GetPressedEvent(void) { return &mcPressed; }
CComponentEvent<CSceneViewCaption>* CSceneViewCaption::GetDoubleClickEvent(void) { return &mcDoubleClicked; }


//////////////////////////////////////////////////////////////////////////
//
// A double click is told of as the button goes down again: letting it go
// is told to the view, which has the keys by then.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViewCaption::PressAction(SComponentInputEvent* psEvent)
{
	mcPressed.Call(this);
	if (msClicks.Pressed(psEvent->x, psEvent->y, GetInputTime()) == 2)
	{
		msClicks.Forget();
		mcDoubleClicked.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The menu is at the pointer.  While the view walks the button is one of
// its keys.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViewCaption::RightPressAction(SComponentInputEvent* psEvent)
{
	SInt32Vec2	sPointer;

	msClicks.Forget();
	mcPressed.Call(this);
	if (mpcView->IsWalking())
	{
		psEvent->bPass = true;
		return;
	}
	sPointer = GetPosition();
	sPointer.x += psEvent->x;
	sPointer.y += psEvent->y;
	OpenContextMenu(sPointer);
}


//////////////////////////////////////////////////////////////////////////
//
// The view's, which has the keys first.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViewCaption::MiddlePressAction(SComponentInputEvent* psEvent)
{
	msClicks.Forget();
	mcPressed.Call(this);
	psEvent->bPass = true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcStatus is the label the active view says what it's drawing on, which
// whoever holds the views holds: NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CLabel* pcStatus)
{
	Ptr<CViewedScene>	pViewed;
	Ptr<CComponent>		pLeft;
	Ptr<CComponent>		pRight;
	size				i;

	PreInit();

	CSplitContainer::Init(pWindow, pTheme, false);
	mpTheme = pTheme;
	mpcStatus = pcStatus;
	muiFrame = pTheme->GetColour(TC_DockIsland);
	muiActiveFrame = pTheme->GetColour(TC_Accent);
	muiActive = SCENE_VIEWS_PERSPECTIVE;
	mbOne = false;
	mwCommands = (CEmbeddedObject*)NULL;
	mcActivated.Init();
	memset(maiWaiting, 0, sizeof(maiWaiting));
	for (i = 0; i < SCENE_VIEWS_NUM; i += SCENE_VIEWS_ACROSS)
	{
		pLeft = MakePane(pTheme, i, pViewed);
		pViewed = mapViews[0]->GetDraw()->GetViewed();
		pRight = MakePane(pTheme, i + 1, pViewed);
		mapRows[i / SCENE_VIEWS_ACROSS] = OTMalloc<CSplitContainer>(pWindow, pTheme, true);
		mapRows[i / SCENE_VIEWS_ACROSS]->SetAlignment(CSH_Stretch, CSV_Stretch);
		mapRows[i / SCENE_VIEWS_ACROSS]->SetComponents(pLeft, pRight);
		SetGap(mapRows[i / SCENE_VIEWS_ACROSS]);
		mapRows[i / SCENE_VIEWS_ACROSS]->GetShareEvent()->Add(this, &CSceneViews::RowShared);
	}
	SetComponents(mapRows[0], mapRows[1]);
	SetGap(this);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	ShowActive();

	PostInit();
}


void CSceneViews::SetGap(Ptr<CSplitContainer> pSplit) { pSplit->SetSash(mpTheme->GetColour(TC_DockSash), mpTheme->GetMetric(TM_DockSashSize)); }


//////////////////////////////////////////////////////////////////////////
//
// A view with its caption in its corner, and the frame's colour behind it
// and round its corners.  The frame's own corners are rounded about the
// same middles, so it's as wide round them as along the sides.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CSceneViews::MakePane(Ptr<CWindowTheme> pTheme, size uiView, Ptr<CViewedScene> pViewed)
{
	Ptr<CFillContainer>	pOver;
	Ptr<CFillContainer>	pFramed;
	Ptr<CFillContainer>	pIsland;
	Ptr<CCanvas>		pPane;
	int32				iRadius;

	mapFrames[uiView] = OTMalloc<CClearCanvasDraw>(muiFrame);
	mapViews[uiView] = OTMalloc<CSceneView>(GetWindow(), pTheme, (CLabel*)NULL, SVB_Max, pViewed);
	mapCaptions[uiView] = OTMalloc<CSceneViewCaption>(GetWindow(), pTheme, &mapViews[uiView]);
	mapCaptions[uiView]->GetPressedEvent()->Add(this, &CSceneViews::CaptionPressed);
	mapCaptions[uiView]->GetDoubleClickEvent()->Add(this, &CSceneViews::CaptionDoubleClicked);
	mapViews[uiView]->GetPressEvent()->Add(this, &CSceneViews::ViewPressed);
	mapViews[uiView]->GetDraw()->SetKind(gaeSceneViewsKinds[uiView]);
	mapViews[uiView]->GetDraw()->SetViews(this);
	mapViews[uiView]->GetDraw()->GetKindEvent()->Add(this, &CSceneViews::LookChanged);
	mapViews[uiView]->GetDraw()->GetShadingEvent()->Add(this, &CSceneViews::LookChanged);
	LookChanged(&mapViews[uiView]->GetDraw());

	pOver = OTMalloc<CFillContainer>(GetWindow());
	pOver->SetInsets(SCENE_VIEWS_CAPTION_TOP, 0, 0, SCENE_VIEWS_CAPTION_LEFT);
	pOver->AddComponent(mapCaptions[uiView]);
	mapViews[uiView]->SetContainer(pOver);

	iRadius = pTheme->GetMetric(TM_DockIslandRadius);
	mapCorners[uiView] = OTMalloc<CRoundedCorners>(GetWindow(), muiFrame, iRadius - SCENE_VIEWS_FRAME);
	pFramed = OTMalloc<CFillContainer>(GetWindow());
	pFramed->SetInsets(SCENE_VIEWS_FRAME, SCENE_VIEWS_FRAME, SCENE_VIEWS_FRAME, SCENE_VIEWS_FRAME);
	pFramed->SetAlignment(CSH_Stretch, CSV_Stretch);
	pFramed->AddComponent(mapViews[uiView]);
	pFramed->AddComponent(mapCorners[uiView]);

	pIsland = OTMalloc<CFillContainer>(GetWindow());
	pIsland->AddComponent(pFramed);
	pIsland->AddComponent(OTMalloc<CRoundedCorners>(GetWindow(), pTheme->GetColour(TC_DockBackground), iRadius));
	pPane = OTMalloc<CCanvas>(GetWindow(), mapFrames[uiView]);
	pPane->SetContainer(pIsland);
	pPane->SetAlignment(CSH_Stretch, CSV_Stretch);
	return pPane;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CSceneViews::Class(void)
{
	size	i;

	CSplitContainer::Class();
	for (i = 0; i < SCENE_VIEWS_NUM / SCENE_VIEWS_ACROSS; i++)
	{
		M_Pointer(mapRows[i]);
	}
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		M_Pointer(mapFrames[i]);
		M_Pointer(mapCorners[i]);
		M_Pointer(mapCaptions[i]);
		M_Pointer(mapViews[i]);
	}
	U_Int64Array(maiWaiting, SCENE_VIEWS_NUM);
	U_Size(muiActive);
	U_Bool(mbOne);
	M_Pointer(mpTheme);
	U_Pointer(mpcStatus);
	U_UInt32(muiFrame);
	U_UInt32(muiActiveFrame);
	W_Pointer(mwCommands);
	U_Unknown(CComponentEvent<CSceneViews>, mcActivated);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::Free(void)
{
	Ptr<CCommandSet>	pCommands;
	size				i;

	GetWindow()->CancelPosted(this);
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mapViews[i]->GetPressEvent()->Remove(this);
		mapViews[i]->GetDraw()->GetKindEvent()->Remove(this);
		mapViews[i]->GetDraw()->SetViews(NULL);
		mapCaptions[i]->GetPressedEvent()->Remove(this);
		mapCaptions[i]->GetDoubleClickEvent()->Remove(this);
	}
	for (i = 0; i < SCENE_VIEWS_NUM / SCENE_VIEWS_ACROSS; i++)
	{
		mapRows[i]->GetShareEvent()->Remove(this);
	}
	if (mwCommands.IsNotNull())
	{
		pCommands = mwCommands.Get();
		pCommands->Remove("View.Maximise", GetWindow()->GetComponentInput());
		pCommands->Remove("View.ZoomExtentsAll", GetWindow()->GetComponentInput());
	}
	mcActivated.Kill();
	CSplitContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// uiView is one of SCENE_VIEWS_NUM, the top row's first.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSceneView> CSceneViews::GetView(size uiView) const { return mapViews[uiView]; }
Ptr<CSceneViewCaption> CSceneViews::GetCaption(size uiView) const { return mapCaptions[uiView]; }
Ptr<CViewedScene> CSceneViews::GetViewed(void) { return mapViews[0]->GetDraw()->GetViewed(); }
Ptr<CSceneView> CSceneViews::GetActive(void) const { return mapViews[muiActive]; }
size CSceneViews::GetActiveIndex(void) const { return muiActive; }
CComponentEvent<CSceneViews>* CSceneViews::GetActivatedEvent(void) { return &mcActivated; }
bool CSceneViews::IsOne(void) { return mbOne; }
bool CSceneViews::IsWaiting(size uiView) const { return maiWaiting[uiView] != 0; }


//////////////////////////////////////////////////////////////////////////
//
// The keys go to it, if the view that was active had them.  It waits no
// longer to be drawn.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::SetActive(size uiView)
{
	bool	bKeys;

	if (uiView == muiActive)
	{
		return;
	}
	bKeys = (GetWindow()->GetFocus()->GetFocussedComponent() == mapViews[muiActive]);
	mapViews[muiActive]->Leave();
	muiActive = uiView;
	if (IsWaiting(muiActive))
	{
		maiWaiting[muiActive] = 0;
		mapViews[muiActive]->Invalidate();
	}
	ShowActive();
	if (bKeys)
	{
		mapViews[muiActive]->FocusView();
	}
	mcActivated.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The frames, the status and the commands are the active view's, and with
// one view shown it's that one.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::ShowActive(void)
{
	size	i;
	size	uiRow;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mapFrames[i]->SetColour((i == muiActive) ? muiActiveFrame : muiFrame);
		mapCorners[i]->SetColour((i == muiActive) ? muiActiveFrame : muiFrame);
		mapViews[i]->GetDraw()->SetStatusLabel((i == muiActive) ? mpcStatus : NULL);
	}
	mapViews[0]->SetCommandsView(&mapViews[muiActive]);
	uiRow = muiActive / SCENE_VIEWS_ACROSS;
	SetShown(!mbOne || (uiRow == 0), !mbOne || (uiRow == 1));
	for (i = 0; i < SCENE_VIEWS_NUM / SCENE_VIEWS_ACROSS; i++)
	{
		mapRows[i]->SetShown(!mbOne || (muiActive % SCENE_VIEWS_ACROSS == 0), !mbOne || (muiActive % SCENE_VIEWS_ACROSS == 1));
	}
	Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the active view fills the room, the others hidden.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::SetOne(bool bOne)
{
	if (mbOne != bOne)
	{
		mbOne = bOne;
		ShowActive();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The view's commands (CSceneView::AddCommands), which act on whichever
// view is active, and the two of all of them, and the captions' menus are
// made of them.  False if they couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneViews::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>	pCommand;
	size			i;

	if (!mapViews[0]->AddCommands(pCommands))
	{
		return false;
	}
	pCommand = pCommands->Add("View.Maximise", "Maximise View", NULL, Ptr<CImageCel>(), this, &CSceneViews::MaximiseCommand);
	pCommand->SetContext(SCENE_VIEW_CONTEXT);
	pCommand->AddDefaultKeys("Alt+W");
	pCommand->SetCheckedCheck(this, &CSceneViews::IsOne);
	pCommand = pCommands->Add("View.ZoomExtentsAll", "Zoom Extents All", NULL, Ptr<CImageCel>(), this, &CSceneViews::ZoomExtentsAll);
	pCommand->SetContext(SCENE_VIEW_CONTEXT);
	pCommand->AddDefaultKeys("Alt+Z");  //Max's Control+Shift+Z is Redo here.
	mwCommands = pCommands;
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		FillMenu(mapCaptions[i]->CreateContextMenu(mpTheme), pCommands);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a caption's menu starts with.  Its view is active by the time it's
// open, so the commands act on it.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode, RepeatedPattern: a menu is a list of its commands, and other menus are lists too.
void CSceneViews::FillMenu(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands)
{
	AddKinds(pMenu, pCommands);
	pMenu->AddSeparator();
	AddShadings(pMenu, pCommands);
	pMenu->AddSeparator();
	pMenu->AddItem(pCommands->Find("View.Grid"));
	pMenu->AddItem(pCommands->Find("View.Maximise"));
	pMenu->AddSeparator();
	pMenu->AddItem(pCommands->Find("View.ZoomExtents"));
	pMenu->AddItem(pCommands->Find("View.ZoomExtentsAll"));
	pMenu->AddItem(pCommands->Find("View.Home"));
	pMenu->AddItem(pCommands->Find("View.Undo"));
	pMenu->AddItem(pCommands->Find("View.Redo"));
}


//////////////////////////////////////////////////////////////////////////
//
// The commands that make the active view another kind, for a menu.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::AddKinds(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands)
{
	size		i;
	const char*	aszKinds[] = { "View.Perspective", "View.Orthographic", "View.Top", "View.Bottom", "View.Front", "View.Back", "View.Left", "View.Right" };

	for (i = 0; i < sizeof(aszKinds) / sizeof(aszKinds[0]); i++)
	{
		if (i == 2)
		{
			pMenu->AddSeparator();
		}
		pMenu->AddItem(pCommands->Find(aszKinds[i]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The commands that change how the active view is drawn, for a menu.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::AddShadings(Ptr<CMenuContainer> pMenu, Ptr<CCommandSet> pCommands)
{
	pMenu->AddItem(pCommands->Find("View.Wireframe"));
	pMenu->AddItem(pCommands->Find("View.Unlit"));
	pMenu->AddItem(pCommands->Find("View.EdgedFaces"));
}


void CSceneViews::MaximiseCommand(void) { SetOne(!mbOne); }


//////////////////////////////////////////////////////////////////////////
//
// Each view's is a change of its own to undo.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::ZoomExtentsAll(void)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mapViews[i]->GetDraw()->KeepView();
		mapViews[i]->GetDraw()->ZoomExtents();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcDraw is to be drawn again: true if it's to wait for GiveTurns to have
// it drawn, false for it to be drawn now, as the active one is.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneViews::AskTurn(CSceneCanvasDraw* pcDraw)
{
	size	uiView;

	uiView = FindView(pcDraw);
	if ((uiView == muiActive) || !IsViewShown(uiView))
	{
		maiWaiting[uiView] = 0;
		return false;
	}
	if (maiWaiting[uiView] == 0)
	{
		maiWaiting[uiView] = GetDebugTickCount();
		GetWindow()->PostAfter(0, this, &CSceneViews::GiveTurns);
	}
	return true;
}


void CSceneViews::GiveTurns(void) { GiveTurnsAt(GetDebugTickCount()); }


//////////////////////////////////////////////////////////////////////////
//
// Those that wait are drawn, the longest waiting first: as many as take
// SCENE_VIEWS_TURN by their last frames.  One that takes longer is drawn
// alone, once the active one is still or it has waited long enough, longer
// the longer it takes.  The window reads the mouse between one look and the next.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::GiveTurnsAt(int64 iNow)
{
	float64	fSpent;
	float64	fTakes;
	size	uiView;
	bool	bStill;

	bStill = (iNow - mapViews[muiActive]->GetDraw()->GetLastDrawn() >= SCENE_VIEWS_QUIET);
	fSpent = 0;
	for (uiView = FindLongestWaiting(); uiView != SCENE_VIEWS_NUM; uiView = FindLongestWaiting())
	{
		fTakes = mapViews[uiView]->GetDraw()->GetDrawMilliseconds();
		if ((fSpent + fTakes > SCENE_VIEWS_TURN) && ((fSpent > 0) || (!bStill && (iNow - maiWaiting[uiView] < fmax(SCENE_VIEWS_LONGEST, fTakes * SCENE_VIEWS_SHARE)))))
		{
			GetWindow()->PostAfter(SCENE_VIEWS_LOOK, this, &CSceneViews::GiveTurns);
			return;
		}
		fSpent += fTakes;
		maiWaiting[uiView] = 0;
		mapViews[uiView]->Invalidate();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// SCENE_VIEWS_NUM if none is.
//
//////////////////////////////////////////////////////////////////////////
size CSceneViews::FindLongestWaiting(void) const
{
	size	uiLongest;
	size	i;

	uiLongest = SCENE_VIEWS_NUM;
	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		if (IsWaiting(i) && ((uiLongest == SCENE_VIEWS_NUM) || (maiWaiting[i] < maiWaiting[uiLongest])))
		{
			uiLongest = i;
		}
	}
	return uiLongest;
}


//////////////////////////////////////////////////////////////////////////
//
// pcDraw is one of the views'.
//
//////////////////////////////////////////////////////////////////////////
size CSceneViews::FindView(CSceneCanvasDraw* pcDraw)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM - 1; i++)
	{
		if (&mapViews[i]->GetDraw() == pcDraw)
		{
			break;
		}
	}
	return i;
}


bool CSceneViews::IsViewShown(size uiView) const { return !mbOne || (uiView == muiActive); }


//////////////////////////////////////////////////////////////////////////
//
// A press that makes the view active is one of the left button for whoever
// is told of that, but a right click is no more than that.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::ViewPressed(CSceneView* pcView)
{
	size	uiView;

	uiView = FindView(&pcView->GetDraw());
	if (uiView != muiActive)
	{
		SetActive(uiView);
		pcView->Leave();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The view has the keys, as if it had been pressed.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::CaptionPressed(CSceneViewCaption* pcCaption)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		if (&mapCaptions[i] == pcCaption)
		{
			SetActive(i);
			mapViews[i]->FocusView();
		}
	}
}


//Its view is active: it was pressed first.
void CSceneViews::CaptionDoubleClicked(CSceneViewCaption* pcCaption) { MaximiseCommand(); }


//////////////////////////////////////////////////////////////////////////
//
// The lines of every view have changed: a set given to all of them has.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::LinesChanged(void)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM; i++)
	{
		mapViews[i]->GetDraw()->LinesChanged();
	}
}


void CSceneViews::LookChanged(CSceneCanvasDraw* pcDraw)
{
	CChars	szCaption;

	szCaption.Init(GetTurntableKindName(pcDraw->GetView().eKind));
	pcDraw->AppendShading(&szCaption);
	mapCaptions[FindView(pcDraw)]->SetText(szCaption.Text());
	szCaption.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One row's sash was dragged: the other's goes with it.
//
//////////////////////////////////////////////////////////////////////////
void CSceneViews::RowShared(CSplitContainer* pcRow)
{
	size	i;

	for (i = 0; i < SCENE_VIEWS_NUM / SCENE_VIEWS_ACROSS; i++)
	{
		mapRows[i]->SetShare(pcRow->GetShare());
	}
}

