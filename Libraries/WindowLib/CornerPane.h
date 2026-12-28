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
#ifndef __CORNER_PANE_H__
#define __CORNER_PANE_H__
#include "Canvas.h"
#include "ComponentEvent.h"
#include "Container.h"
#include "DockEdge.h"
#include "DockTitleBar.h"
#include "WindowTheme.h"


#define CORNER_PANE_MINIMUM		100		//Pixels: the least width and height it's dragged to, unless SetMinimumSize says another.
#define CORNER_PANE_NUM_EDGES	4


enum EPaneCorner
{
	CRN_TopLeft,
	CRN_TopRight,
	CRN_BottomLeft,
	CRN_BottomRight,
	CRN_NumCorners,
	CRN_None = CRN_NumCorners,
};


class CCornerPane;
typedef CComponentEvent<CCornerPane>	CCornerPaneEvent;


//A pane in one corner of a corner container (CCornerContainer), or in the row beside one that is, which places it: a
//title bar, which is dragged to put it elsewhere, with the content under it in a frame.  The frame's two sides away
//from the corner, and where they meet, are dragged to resize it.  It looks like docking's floating windows do, in the
//theme's TC_Dock colours.
//
//Its size is its own, frame and title bar and all, and is what it's laid out at while there's room.  It can be hidden
//(SetShown), and keeps its corner and size meanwhile.  One that shares its height (SetSharesHeight) is as high as the
//others along the top or the bottom that do, whichever it's at: resizing one resizes them all, and one that's put at the
//other edge gets the height that's there.  Its close cross, if it has one, hides it and then calls the
//close event.
//Design page: Docs/libraries/windowlib/docking.md
class CCornerPane : public CContainer, public CDockEdgeOwner
{
CONSTRUCTABLE(CCornerPane);
DESTRUCTABLE(CCornerPane);
protected:
	Ptr<CWindowTheme>	mpTheme;
	Ptr<CCanvas>		mpFrame;		//Its border, behind everything.
	Ptr<CCanvas>		mpBackground;	//Behind the content.
	Ptr<CDockTitleBar>	mpTitleBar;
	Ptr<CComponent>		mpContent;
	CArray<CDockEdge>	maEdges;		//The side, the end, and the two arms of where they meet.
	EPaneCorner			meCorner;
	SInt32Vec2			msSize;
	SInt32Vec2			msMinimum;
	SInt32Vec2			msRoom;			//The most an edge resizes it to.
	SInt32Vec2			msStartSize;	//When an edge was pressed,
	SInt32Vec2			msStartPointer;	//and where on the screen.
	bool				mbShown;
	bool				mbSharesHeight;
	CCornerPaneEvent	mcResizing;		//An edge was dragged,
	CCornerPaneEvent	mcResized;		//and let go.
	CCornerPaneEvent	mcClosed;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, const char* szTitle, Ptr<CComponent> pContent, bool bClose);
	void				Class(void) override;
	void				Free(void) override;

	void				SetTitle(const char* szTitle);
	void				SetSize(int32 iWidth, int32 iHeight);
	void				SetContentSize(int32 iWidth, int32 iHeight);
	void				SetMinimumSize(int32 iWidth, int32 iHeight);
	SInt32Vec2			GetSize(void) const;
	void				SetRoom(SInt32Vec2 sRoom);
	void				SetShown(bool bShown);
	bool				IsShown(void) const;
	void				SetSharesHeight(bool bShares);
	bool				SharesHeight(void) const;
	void				SetCorner(EPaneCorner eCorner);
	EPaneCorner			GetCorner(void) const;
	bool				IsOnRight(void) const;
	bool				IsAtBottom(void) const;
	Ptr<CDockTitleBar>	GetTitleBar(void) const;
	Ptr<CComponent>		GetContent(void) const;
	Ptr<CDockEdge>		GetEdge(uint8 uiEdges);
	CCornerPaneEvent*	GetResizingEvent(void);
	CCornerPaneEvent*	GetResizedEvent(void);
	CCornerPaneEvent*	GetClosedEvent(void);

	bool				IsDrawn(void) const override;
	void				SetRequiredSize(void) override;
	void				Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;

	void				ClosePressed(CDockTitleBar* pcTitleBar);
	void				EdgeDragStarted(CDockEdge* pcEdge, SInt32Vec2 sScreen) override;
	void				EdgeDragged(CDockEdge* pcEdge, SInt32Vec2 sScreen) override;
	void				EdgeReleased(CDockEdge* pcEdge) override;

protected:
	SInt32Vec2			GetFrameSize(void);
	void				AddEdge(uint8 uiEdges);
	void				LayoutEdges(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize, int32 iBorder);
};


#endif // __CORNER_PANE_H__

