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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ClearCanvasDraw.h"
#include "CornerPane.h"
#include "DockManager.h"
#include "Window.h"


#define CORNER_PANE_ARM		16		//Pixels of each side, from where they meet, that resize it both ways.


//////////////////////////////////////////////////////////////////////////
//
// No more than sMost, either way.
//
//////////////////////////////////////////////////////////////////////////
static void LimitSize(SInt32Vec2* psSize, SInt32Vec2 sMost)
{
	if (psSize->x > sMost.x)
	{
		psSize->x = sMost.x;
	}
	if (psSize->y > sMost.y)
	{
		psSize->y = sMost.y;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's in no corner, and as small as it can be, until it's told otherwise.  bClose
// gives it a close cross.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szTitle, Ptr<CComponent> pContent, bool bClose)
{
	PreInit();

	CContainer::Init(pWindow);
	mpTheme = pTheme;
	mpContent = pContent;
	maEdges.Init();
	meCorner = CRN_None;
	msSize.Init(CORNER_PANE_MINIMUM, CORNER_PANE_MINIMUM);
	msMinimum.Init(CORNER_PANE_MINIMUM, CORNER_PANE_MINIMUM);
	msRoom.Init(INT32_MAX, INT32_MAX);
	msStartSize.Init(0, 0);
	msStartPointer.Init(0, 0);
	mbShown = true;
	mbSharesHeight = false;
	mcResizing.Init();
	mcResized.Init();
	mcClosed.Init();

	mpFrame = AddPlainBlock(pTheme->GetColour(TC_DockFrameBorder));
	mpBackground = AddPlainBlock(pTheme->GetColour(TC_DockIsland));
	OTMallocHeld<CDockTitleBar>(mpTitleBar, pWindow, pTheme, szTitle, false, false, bClose);
	mpTitleBar->GetButtonEvent(DTB_Close)->Add(this, &CCornerPane::ClosePressed);
	AddComponent(mpTitleBar);
	AddComponent(mpContent);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::Class(void)
{
	CContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpFrame);
	M_Pointer(mpBackground);
	M_Pointer(mpTitleBar);
	M_Pointer(mpContent);
	M_Embedded(maEdges);
	U_Enum(meCorner);
	U_2Int32(msSize);
	U_2Int32(msMinimum);
	U_2Int32(msRoom);
	U_2Int32(msStartSize);
	U_2Int32(msStartPointer);
	U_Bool(mbShown);
	U_Bool(mbSharesHeight);
	U_Unknown(CCornerPaneEvent, mcResizing);
	U_Unknown(CCornerPaneEvent, mcResized);
	U_Unknown(CCornerPaneEvent, mcClosed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::Free(void)
{
	if (mpTitleBar.IsNotNull())
	{
		mpTitleBar->RemoveListener(this);
	}
	mcClosed.Kill();
	mcResized.Kill();
	mcResizing.Kill();
	CContainer::Free();
}


void				CCornerPane::SetTitle(const char* szTitle) { mpTitleBar->SetTitle(szTitle); }
SInt32Vec2			CCornerPane::GetSize(void) const { return msSize; }
bool				CCornerPane::IsShown(void) const { return mbShown; }
void				CCornerPane::SetSharesHeight(bool bShares) { mbSharesHeight = bShares; }
bool				CCornerPane::SharesHeight(void) const { return mbSharesHeight; }
EPaneCorner			CCornerPane::GetCorner(void) const { return meCorner; }
bool				CCornerPane::IsOnRight(void) const { return (meCorner == CRN_TopRight) || (meCorner == CRN_BottomRight); }
bool				CCornerPane::IsAtBottom(void) const { return (meCorner == CRN_BottomLeft) || (meCorner == CRN_BottomRight); }
Ptr<CDockTitleBar>	CCornerPane::GetTitleBar(void) const { return mpTitleBar; }
Ptr<CComponent>		CCornerPane::GetContent(void) const { return mpContent; }
CCornerPaneEvent*	CCornerPane::GetResizingEvent(void) { return &mcResizing; }
CCornerPaneEvent*	CCornerPane::GetResizedEvent(void) { return &mcResized; }
CCornerPaneEvent*	CCornerPane::GetClosedEvent(void) { return &mcClosed; }


//////////////////////////////////////////////////////////////////////////
//
// Never less than its minimum.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetSize(int32 iWidth, int32 iHeight)
{
	SInt32Vec2	sSize;

	sSize.Init(iWidth, iHeight);
	sSize.Maximise(msMinimum);
	if ((sSize.x != msSize.x) || (sSize.y != msSize.y))
	{
		msSize = sSize;
		LayoutChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The size that leaves its content so much.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetContentSize(int32 iWidth, int32 iHeight)
{
	SInt32Vec2	sFrame;

	sFrame = GetFrameSize();
	SetSize(iWidth + sFrame.x, iHeight + sFrame.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetMinimumSize(int32 iWidth, int32 iHeight)
{
	msMinimum.Init(iWidth, iHeight);
	SetSize(msSize.x, msSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How large its edges can make it, which its container says.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetRoom(SInt32Vec2 sRoom)
{
	msRoom = sRoom;
	msRoom.Maximise(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What of its size isn't its content's.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCornerPane::GetFrameSize(void)
{
	int32	iBorder;

	iBorder = mpTheme->GetMetric(TM_DockFrameBorder);
	return SInt32Vec2(iBorder * 2, iBorder * 2 + mpTheme->GetMetric(TM_DockTitleBarHeight));
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of one that's hidden is drawn or found under the pointer.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetShown(bool bShown)
{
	if (mbShown != bShown)
	{
		mbShown = bShown;
		InvalidateLayout();
	}
}


bool CCornerPane::IsDrawn(void) const { return mbShown; }


//////////////////////////////////////////////////////////////////////////
//
// Its container puts it there: this only turns its edges to the sides away from
// the corner.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetCorner(EPaneCorner eCorner)
{
	uint8	uiSide;
	uint8	uiEnd;
	size	ui;

	if (meCorner == eCorner)
	{
		return;
	}
	meCorner = eCorner;
	for (ui = 0; ui < maEdges.NumElements(); ui++)
	{
		RemoveComponent(maEdges.Get(ui));
	}
	maEdges.RemoveAll();
	uiSide = IsOnRight() ? DOCK_EDGE_LEFT : DOCK_EDGE_RIGHT;
	uiEnd = IsAtBottom() ? DOCK_EDGE_TOP : DOCK_EDGE_BOTTOM;
	AddEdge(uiSide);
	AddEdge(uiEnd);
	AddEdge(uiSide | uiEnd);
	AddEdge(uiSide | uiEnd);
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::AddEdge(uint8 uiEdges)
{
	Ptr<CDockEdge>	pEdge;

	pEdge = OTMalloc<CDockEdge>(mpWindow, Ptr<CDockManager>(), this, uiEdges, mpTheme->GetColour(TC_DockFrameBorder));
	maEdges.Add(pEdge);
	AddComponent(pEdge);
}


//////////////////////////////////////////////////////////////////////////
//
// The first that moves those sides (DOCK_EDGE_*), or NULL.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockEdge> CCornerPane::GetEdge(uint8 uiEdges)
{
	size	ui;

	for (ui = 0; ui < maEdges.NumElements(); ui++)
	{
		if (maEdges.Get(ui)->GetEdges() == uiEdges)
		{
			return maEdges.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::SetRequiredSize(void) { msRequiredSize = msMinimum; }


//////////////////////////////////////////////////////////////////////////
//
// The frame's all round it, and inside that the title bar is over the content.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2	sInside;
	SInt32Vec2	sOrigin;
	SInt32Vec2	sTitle;
	int32		iBorder;

	LayoutBackground(mpFrame, sPosition, sAreaSize);
	iBorder = mpTheme->GetMetric(TM_DockFrameBorder);
	sOrigin.Init(sPosition.x + iBorder, sPosition.y + iBorder);
	sInside.Init(sAreaSize.x - iBorder * 2, sAreaSize.y - iBorder * 2);
	sInside.Maximise(0, 0);
	mpBackground->Layout(sOrigin, sInside);
	sTitle.Init(sInside.x, mpTheme->GetMetric(TM_DockTitleBarHeight));
	LimitSize(&sTitle, sInside);
	mpTitleBar->Layout(sOrigin, sTitle);
	mpContent->Layout(SInt32Vec2(sOrigin.x, sOrigin.y + sTitle.y), SInt32Vec2(sInside.x, sInside.y - sTitle.y));
	LayoutEdges(sPosition, sAreaSize, iBorder);
}


//////////////////////////////////////////////////////////////////////////
//
// Along the two sides away from the corner.  Where they meet there's an arm along
// each, so that there's more to catch hold of than the border is wide.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::LayoutEdges(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize, int32 iBorder)
{
	SInt32Vec2	sArm;
	int32		iSideX;
	int32		iEndY;

	if (maEdges.NumElements() != CORNER_PANE_NUM_EDGES)
	{
		return;
	}
	iSideX = IsOnRight() ? sPosition.x : sPosition.x + sAreaSize.x - iBorder;
	iEndY = IsAtBottom() ? sPosition.y : sPosition.y + sAreaSize.y - iBorder;
	sArm.Init(CORNER_PANE_ARM, CORNER_PANE_ARM);
	LimitSize(&sArm, sAreaSize);
	maEdges.Get(0)->Layout(SInt32Vec2(iSideX, sPosition.y), SInt32Vec2(iBorder, sAreaSize.y));
	maEdges.Get(1)->Layout(SInt32Vec2(sPosition.x, iEndY), SInt32Vec2(sAreaSize.x, iBorder));
	maEdges.Get(2)->Layout(SInt32Vec2(iSideX, IsAtBottom() ? sPosition.y : sPosition.y + sAreaSize.y - sArm.y), SInt32Vec2(iBorder, sArm.y));
	maEdges.Get(3)->Layout(SInt32Vec2(IsOnRight() ? sPosition.x : sPosition.x + sAreaSize.x - sArm.x, iEndY), SInt32Vec2(sArm.x, iBorder));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::ClosePressed(CDockTitleBar* pcTitleBar)
{
	SetShown(false);
	mcClosed.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// From the size it's shown at, which is less than its own where there isn't room.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::EdgeDragStarted(CDockEdge* pcEdge, SInt32Vec2 sScreen)
{
	msStartSize = GetActualSize();
	msStartPointer = sScreen;
}


//////////////////////////////////////////////////////////////////////////
//
// It grows away from its corner, to no more than there's room for.
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::EdgeDragged(CDockEdge* pcEdge, SInt32Vec2 sScreen)
{
	SInt32Vec2	sSize;
	int32		iRight;
	int32		iDown;

	sSize = msStartSize;
	iRight = sScreen.x - msStartPointer.x;
	iDown = sScreen.y - msStartPointer.y;
	if (pcEdge->GetEdges() & (DOCK_EDGE_LEFT | DOCK_EDGE_RIGHT))
	{
		sSize.x += IsOnRight() ? -iRight : iRight;
	}
	if (pcEdge->GetEdges() & (DOCK_EDGE_TOP | DOCK_EDGE_BOTTOM))
	{
		sSize.y += IsAtBottom() ? -iDown : iDown;
	}
	LimitSize(&sSize, msRoom);
	SetSize(sSize.x, sSize.y);
	mcResizing.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPane::EdgeReleased(CDockEdge* pcEdge) { mcResized.Call(this); }

