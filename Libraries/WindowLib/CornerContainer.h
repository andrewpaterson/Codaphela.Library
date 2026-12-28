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
#ifndef __CORNER_CONTAINER_H__
#define __CORNER_CONTAINER_H__
#include "BaseLib/ArrayTemplate.h"
#include "Canvas.h"
#include "CanvasDraw.h"
#include "ComponentEvent.h"
#include "Container.h"
#include "CornerPane.h"
#include "DockEdge.h"
#include "WindowTheme.h"


//Where a pane that's dragged would go: see-through, with a line round it, as docking's preview is.
class CCornerPreviewDraw : public CCanvasDraw
{
CONSTRUCTABLE(CCornerPreviewDraw);
DESTRUCTABLE(CCornerPreviewDraw);
protected:
	ARGB32	msColour;
	ARGB32	msBorder;

public:
	void	Init(ARGB32 sColour, ARGB32 sBorder);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
};


//What letting go of a pane that's dragged does with it.
enum ECornerDrop
{
	CRD_Stay,
	CRD_Corner,		//Into a corner, or at the end of the row that's there.
	CRD_Before,		//Into another's row, on the side of it that's nearer the corner,
	CRD_After,		//or on the side that's further from it.
	CRD_Swap,		//It changes places with another.
};


//Where one pane is, or would be.
struct SCornerPlace
{
	CCornerPane*	pcPane;
	EPaneCorner		eCorner;
	SInt32Vec2		sPosition;
	SInt32Vec2		sSize;		//None if it's hidden.
};


typedef CArrayTemplate<SCornerPlace>	CCornerPlaces;


//One component that fills all of it, a game's view say, with panes over its corners (CCornerPane).  The main component is
//laid out under them and never makes room for them, which is how it isn't docking (CDockManager): there, panes share
//the room out between them.
//
//Each corner has a row of panes, from the corner along the top or the bottom, with a margin (the theme's
//TM_DockIslandMargin) from the edges and between them.  Each has its own size, but where the two rows along an edge
//haven't room for all of theirs the widest are narrowed.  Those that share their height (CCornerPane::SetSharesHeight)
//are as high as one another along the top, and along the bottom, but not from one to the other.  One that's hidden keeps its place in its row and takes no room.
//Those at the top are over those at the bottom, or under them, if it isn't tall enough for both.
//
//A pane's title bar is dragged to put it somewhere else.  It follows the pointer, and a preview shows where it would go:
//over another pane's left or right third, beside it on that side; over its middle, they change places; anywhere else, to the
//corner of the quarter the pointer's in, or the end of the row that's there.  Escape puts it back.
//
//The moved event is called when a pane's dropped somewhere else; a pane has its own for being resized and closed.
//Design page: Docs/libraries/windowlib/docking.md
class CCornerContainer : public CContainer, public CDockDragOwner
{
CONSTRUCTABLE(CCornerContainer);
DESTRUCTABLE(CCornerContainer);
protected:
	Ptr<CWindowTheme>					mpTheme;
	Ptr<CComponent>						mpMain;
	CArray<CCornerPane>					maPanes;		//Each row's are in order from its corner, whatever's between them.
	Ptr<CCanvas>						mpPreview;
	Ptr<CDockDragTracker>				mpTracker;		//NULL unless a pane's being dragged,
	Ptr<CCornerPane>					mpDragged;		//and so is this.
	ECornerDrop							meDrop;			//What letting go of it would do,
	EPaneCorner							meTarget;		//in which corner's row,
	Ptr<CCornerPane>					mpOther;		//and beside or in place of which, if it's any.
	SInt32Vec2							msGrab;			//The pointer relative to its top left.
	SInt32Vec2							msPointer;
	bool								mbCancelled;
	CComponentEvent<CCornerContainer>	mcMoved;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CComponent> pMain);
	void				Class(void) override;
	void				Free(void) override;

	bool				AddPane(Ptr<CCornerPane> pPane, EPaneCorner eCorner);
	void				MovePane(Ptr<CCornerPane> pPane, EPaneCorner eCorner);
	void				MovePaneBeside(Ptr<CCornerPane> pPane, Ptr<CCornerPane> pOther, bool bOnRight);
	void				SwapPanes(Ptr<CCornerPane> pPane, Ptr<CCornerPane> pOther);
	Ptr<CCornerPane>	GetPane(EPaneCorner eCorner, size uiPlace = 0);
	Ptr<CComponent>		GetMain(void) const;
	bool				IsDragging(void) const;
	EPaneCorner			GetTarget(void) const;
	Ptr<CCanvas>		GetPreview(void) const;
	CComponentEvent<CCornerContainer>*	GetMovedEvent(void);

	void				SetRequiredSize(void) override;
	void				Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;
	bool				IsChildDrawn(CComponent* pcChild) override;

	void				TitleDragged(CDockTitleBar* pcTitleBar);
	void				PaneResizing(CCornerPane* pcPane);
	void				Moved(void) override;
	void				Dropped(void) override;
	void				Cancelled(void) override;

protected:
	void				GetPlaces(CCornerPlaces* pasPlaces);
	void				FindPlaces(CCornerPlaces* pasPlaces);
	int32				GetSharedHeight(bool bBottom);
	void				ShareHeight(bool bBottom, int32 iHeight);
	int32				GetRowsRoom(CCornerPlaces* pasPlaces, bool bBottom);
	void				SetRooms(CCornerPlaces* pasPlaces);
	void				GetDropPlace(SCornerPlace* psPlace);
	void				Arrange(Ptr<CCornerPane> pPane, ECornerDrop eDrop, EPaneCorner eCorner, Ptr<CCornerPane> pOther);
	void				PutOnTop(Ptr<CComponent> pComponent);
	void				FindTarget(void);
	void				EndDrag(void);
};


#endif // __CORNER_CONTAINER_H__

