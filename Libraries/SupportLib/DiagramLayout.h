/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __DIAGRAM_LAYOUT_H__
#define __DIAGRAM_LAYOUT_H__
#include "BaseLib/ArrayInt.h"
#include "GraphLayout.h"
#include "Diagram.h"
#include "DiagramFonts.h"


#define DIAGRAM_SITE_WIDTH		(42 * DIAGRAM_UNITS_PER_EM)		//The website's column, a little narrower than it is.


//Where a diagram is to fit: a width, and a height limited or free.  The website's is its column, its height free;
//the IDE's places differ (an editor tab wide, the preview square, a tool window wide and short).
struct SDiagramBudget
{
	int32			iWidth;
	int32			iHeight;		//0: free.
	EGraphDirection	eDirection;		//The direction wanted.
	bool			bTurn;			//The direction may turn to fit (a flowchart's); else it stays (inheritance, bases above).

	void	InitSite(EGraphDirection eDirectionWanted, bool bMayTurn);
};


//A row of boxes in a wrapped layout: a layer, or a part of a layer too wide for the budget.
struct SDiagramRow
{
	int32		iTop;
	int32		iBottom;
	CArrayInt	aiBoxes;	//Left to right.
};


typedef CArrayTemplate<SDiagramRow>	CArrayDiagramRows;


//A class diagram's line on its way through the rows (CDiagramLayout::RouteClassLines): its own place on each box's
//edge, and where it crosses each channel between the rows, at a height of its own there.
struct SDiagramRoute
{
	size		uiLine;
	size		uiUpper;		//Its box above, and below.
	size		uiLower;
	size		uiUpperRow;
	size		uiLowerRow;
	CArrayInt	aiXs;			//Down each gap: the upper box's port, then one past each channel; the last the lower box's port.
	CArrayInt	aiYs;			//Each channel's height for it.

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SDiagramRoute>	CArrayDiagramRoutes;


//Design page: Docs/libraries/supportlib/diagrams.md
//Lays a diagram out to a space budget with CGraphLayout: its boxes measured for the detail they show, then laid out
//in the direction wanted, or turned if that doesn't fit and it may turn.  Top to bottom, a layer too wide wraps into
//rows, its lines routed down the gaps between the boxes of the rows they pass.  While it still doesn't fit, the least
//important box showing more than its name drops to its name, and it is laid out again; only then does it stay too
//big (the website shrinks it and enlarges it on a click).
class CDiagramLayout
{
protected:
	CDiagram*			mpcDiagram;
	CDiagramFonts*		mpcFonts;
	EGraphDirection		meDirection;
	size				muiWrapped;		//Rows made by wrapping.
	size				muiDropped;		//Boxes dropped to their names.
	SInt32Vec2			msSize;
	CArrayDiagramRows	masRows;

public:
	void			Init(void);
	void			Kill(void);

	bool			Layout(CDiagram* pcDiagram, CDiagramFonts* pcFonts, SDiagramBudget* psBudget);
	EGraphDirection	GetDirection(void) const;
	//noinspection UnusedLibraryFunction: TestDiagramLayout checks a layout by it, which the analysed solutions don't build.
	size			NumWrapped(void) const;
	//noinspection UnusedLibraryFunction: TestDiagramLayout checks a layout by it, which the analysed solutions don't build.
	size			NumDropped(void) const;
	SInt32Vec2		GetSize(void) const;

	static EGraphDirection	GetTurned(EGraphDirection eDirection);

protected:
	SInt32Vec2		LayOut(EGraphDirection eDirection, int32 iWidth);
	bool			Fits(SInt32Vec2 sSize, SDiagramBudget* psBudget);
	bool			DropDetail(void);
	void			KillRows(void);
	void			Wrap(int32 iWidth);
	void			Route(size uiLine);
	void			RouteClassLines(void);
	void			PlacePorts(CArrayDiagramRoutes* pasRoutes, size uiBox, bool bBottom);
	void			SpreadGaps(CArrayDiagramRoutes* pasRoutes, size uiRow);
	void			PlaceChannel(CArrayDiagramRoutes* pasRoutes, size uiRow);
	void			ShiftRows(CArrayDiagramRoutes* pasRoutes, size uiRow, int32 iDistance);
	void			PlaceLabel(SDiagramRoute* psRoute);
	bool			LabelOverlaps(size uiLine);
	SDiagramBox*	GetRowBox(SDiagramRow* psRow, size uiIndex);
	size			FindRow(size uiBox);
	int32			FindGap(SDiagramRow* psRow, int32 iX);
	void			Normalise(void);
};


#endif // __DIAGRAM_LAYOUT_H__
