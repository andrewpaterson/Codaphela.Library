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
#ifndef __DIFF_PANES_H__
#define __DIFF_PANES_H__
#include "BaseLib/ArrayTemplate.h"
#include "StandardLib/Array.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/FontFamily.h"
#include "ComponentEvent.h"
#include "GridContainer.h"
#include "Label.h"
#include "Canvas.h"
#include "ScrollPane.h"
#include "FillContainer.h"
#include "CodeEditor.h"
#include "WindowTheme.h"
#include "DiffDividerDraw.h"


#define DIFF_PANES_DIVIDER_WIDTH	40	//Pixels between two panes.
#define DIFF_PANES_BOUNDARY			2	//Pixels of the line where a pane's rows would be, for a run of none.


//Where the panes last scrolled a pane to, so that pane's scroll there isn't taken for the user's.
struct SDiffPaneScroll
{
	SInt32Vec2	sExpected;
	bool		bExpecting;
};


typedef CArrayTemplate<SDiffPaneScroll>	CArrayDiffPaneScroll;


//A run of rows in the pane before a divider and the run in the pane after it that it is joined to, with the colours
//of the shape that joins them.  A run of no rows has its end equal to its start.
struct SDiffDividerRows
{
	lsize	uiLeftStart;
	lsize	uiLeftEnd;
	lsize	uiRightStart;
	lsize	uiRightEnd;
	ARGB32	sFill;
	ARGB32	sOutline;
	bool	bDotted;  //The shape isn't filled, and its outline is dotted.

	void	Init(lsize uiLeftStart, lsize uiLeftEnd, lsize uiRightStart, lsize uiRightEnd, ARGB32 sFill, ARGB32 sOutline, bool bDotted = false);
};


typedef CArrayTemplate<SDiffDividerRows>	CArrayDiffDividerRows;


class CDiffPanes;
typedef CComponentValueEvent<CDiffPanes, size>	CDiffPanesScrollEvent;


//Texts side by side, as a diff view and a merge view show them: any number of panes, each a code editor (line numbers
//in its gutter) in its own scroll pane under its title, with a divider between each two.  The titles are its first row
//and the panes and dividers its second.  A pane is read only unless it is made editable (SetEditable).
//
//What owns the panes gives each its text (GetEditor's text area) and says what is shown on them:
//- a run of a pane's rows has a band behind it, its numbers too, or a thin line where the rows would be if the run has
//  none (AddBand), or instead of the band a dotted line above its rows and one below them (AddOutline), as IntelliJ
//  IDEA's merge tool outlines a change that has been resolved; ClearBands takes them all off a pane, with any other
//  background its text has;
//- a divider is given the runs of rows it joins in the panes either side of it (SetDividerRows), and draws a shape for
//  each that can be seen, filled or as a dotted outline, as the panes are scrolled now.  That is done again after every layout by what owns the
//  panes, as only it knows the runs;
//- a divider can be given marks too (SetDividerMarks), chevrons and crosses at places on it, GetDividerRowTop saying
//  how far down it a pane's row is.  What owns the panes takes the presses on the divider's canvas (GetDivider) and
//  asks its draw which mark one is on.
//
//Scrolling: ScrollTo, ScrollToRow and ScrollToMiddle scroll a pane and remember where to, so the pane's own scroll
//event, when it reports that position, is known to be the panes' doing.  Any other scroll of a pane is the user's, and
//is the scroll event's (GetScrollEvent), which gives the pane's index: what owns the panes then scrolls the others to
//match.  ForgetScrolls drops what is remembered, as when new texts are shown.
//Design page: Docs/libraries/windowlib/diff-view.md
class CDiffPanes : public CGridContainer
{
CONSTRUCTABLE(CDiffPanes);
DESTRUCTABLE(CDiffPanes);
protected:
	CArray<CLabel>				maTitles;
	CArray<CCodeEditor>			maEditors;
	CArray<CScrollPane>			maPanes;
	CArray<CCanvas>				maDividers;		//One fewer than the panes: divider n is between panes n and n + 1.
	CArray<CDiffDividerDraw>	maDividerDraws;
	CArrayDiffPaneScroll		masScrolls;		//By pane.
	CDiffPanesScrollEvent		mcScrolled;

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pTitleFont, Ptr<CFontFamily> pFamily, size uiNumPanes, ARGB32 sDivider);
	void					Class(void) override;
	void					Free(void) override;

	size					NumPanes(void);
	size					NumDividers(void);
	Ptr<CCodeEditor>		GetEditor(size uiPane);
	Ptr<CScrollPane>		GetPane(size uiPane);
	Ptr<CLabel>				GetTitle(size uiPane);
	Ptr<CCanvas>			GetDivider(size uiDivider);
	Ptr<CDiffDividerDraw>	GetDividerDraw(size uiDivider);
	void					SetEditable(size uiPane, bool bEditable);
	bool					IsLaidOut(void);

	void					AddBand(size uiPane, lsize uiStartRow, lsize uiEndRow, ARGB32 sLines, ARGB32 sBoundary);
	void					AddOutline(size uiPane, lsize uiStartRow, lsize uiEndRow, ARGB32 sColour);
	void					ClearBands(size uiPane);
	bool					SetDividerRows(size uiDivider, CArrayDiffDividerRows* pasRows);
	void					SetDividerMarks(size uiDivider, CArrayDiffDividerMark* pasMarks);
	float64					GetDividerRowTop(size uiDivider, size uiPane, lsize uiRow);

	void					ScrollTo(size uiPane, int32 x, int32 y);
	void					ScrollToRow(size uiPane, int32 x, lsize uiRow);
	void					ScrollToMiddle(size uiPane, int32 x, float64 fRow);
	void					ForgetScrolls(void);
	CDiffPanesScrollEvent*	GetScrollEvent(void);
	int32					GetRowHeight(size uiPane);
	float64					GetRowTop(size uiPane, lsize uiRow);
	float64					GetMiddleRow(size uiPane);
	float64					GetFocusRow(size uiPane);

	void					PaneScrolled(CScrollPane* pcPane);
};


//The gaps and the count of a diff view's or a merge view's toolbar.
Ptr<CFillContainer>	CreateDiffToolbarGap(Ptr<CWindow> pWindow);
Ptr<CFillContainer>	AddDiffToolbarCount(Ptr<CGridContainer> pToolbar, Ptr<CWindow> pWindow, Ptr<CLabel> pCount, int32 iColumn);
void				SetDiffToolbarCount(Ptr<CLabel> pCount, Ptr<CFillContainer> pCountBox, const char* szCount);


#endif // __DIFF_PANES_H__
