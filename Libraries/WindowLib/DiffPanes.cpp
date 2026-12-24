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
#include <math.h>
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "Window.h"
#include "DiffPanes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiffDividerRows::Init(lsize uiLeftStart, lsize uiLeftEnd, lsize uiRightStart, lsize uiRightEnd, ARGB32 sFill, ARGB32 sOutline, bool bDotted)
{
	this->uiLeftStart = uiLeftStart;
	this->uiLeftEnd = uiLeftEnd;
	this->uiRightStart = uiRightStart;
	this->uiRightEnd = uiRightEnd;
	this->sFill = sFill;
	this->sOutline = sOutline;
	this->bDotted = bDotted;
}


//////////////////////////////////////////////////////////////////////////
//
// uiNumPanes panes, their titles in pTitleFont and their texts in pFamily,
// with a divider between each two, sDivider behind its shapes.  Pane n is
// in column 2n and divider n in column 2n + 1.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pTitleFont, Ptr<CFontFamily> pFamily, size uiNumPanes, ARGB32 sDivider)
{
	size					i;
	Ptr<CLabel>				pTitle;
	Ptr<CCodeEditor>		pEditor;
	Ptr<CScrollPane>		pPane;
	Ptr<CCanvas>			pDivider;
	Ptr<CDiffDividerDraw>	pDraw;
	SDiffPaneScroll*		psScroll;

	PreInit();

	CGridContainer::Init(pWindow);
	maTitles.Init();
	maEditors.Init();
	maPanes.Init();
	maDividers.Init();
	maDividerDraws.Init();
	masScrolls.Init();
	mcScrolled.Init();

	for (i = 0; i < uiNumPanes; i++)
	{
		pTitle = OTMallocHeldIn<CLabel>(&maTitles, pWindow, pTitleFont, "");
		pTitle->SetAlignment(CSH_Left, CSV_Center);

		pEditor = OTMallocHeldIn<CCodeEditor>(&maEditors, pWindow, pTheme, pFamily, "");
		pEditor->SetAlignment(CSH_Left, CSV_Top);
		pEditor->GetTextArea()->SetEditable(false);

		pPane = OTMallocHeldIn<CScrollPane>(&maPanes, pWindow, pTheme);
		pPane->SetContent(pEditor);
		pPane->SetAlignment(CSH_Stretch, CSV_Stretch);
		pPane->GetScrollEvent()->Add(this, &CDiffPanes::PaneScrolled);

		psScroll = masScrolls.Add();
		memset(psScroll, 0, sizeof(SDiffPaneScroll));

		AddComponent(pTitle, (int32)i * 2, 0, 1, 1, 1, 0);
	}

	//The panes and dividers are children after the titles, in their order across the view.
	for (i = 0; i < uiNumPanes; i++)
	{
		if (i > 0)
		{
			pDraw = OTMallocHeldIn<CDiffDividerDraw>(&maDividerDraws, sDivider);
			pDivider = OTMallocHeldIn<CCanvas>(&maDividers, pWindow, pDraw);
			pDivider->SetDesiredSize(DIFF_PANES_DIVIDER_WIDTH, 1);
			pDivider->SetAlignment(CSH_Stretch, CSV_Stretch);
			AddComponent(pDivider, (int32)i * 2 - 1, 1, 1, 1, 0, 1);
		}
		AddComponent(maPanes.Get(i), (int32)i * 2, 1, 1, 1, 1, 1);
	}

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::Class(void)
{
	CGridContainer::Class();
	M_Embedded(maTitles);
	M_Embedded(maEditors);
	M_Embedded(maPanes);
	M_Embedded(maDividers);
	M_Embedded(maDividerDraws);
	U_Unknown(CArrayDiffPaneScroll, masScrolls);
	U_Unknown(CDiffPanesScrollEvent, mcScrolled);
}


//////////////////////////////////////////////////////////////////////////
//
// The panes' scroll events don't hold this, so it takes its function off
// them.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::Free(void)
{
	size	i;

	for (i = 0; i < maPanes.NumElements(); i++)
	{
		if (maPanes.Get(i).IsNotNull())
		{
			maPanes.Get(i)->GetScrollEvent()->Remove(this);
		}
	}
	mcScrolled.Kill();
	masScrolls.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A pane's text can be typed into, or not again.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::SetEditable(size uiPane, bool bEditable)
{
	maEditors.Get(uiPane)->GetTextArea()->SetEditable(bEditable);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the panes have heights yet: a pane can't be scrolled to a row
// before they do.
//
//////////////////////////////////////////////////////////////////////////
bool CDiffPanes::IsLaidOut(void)
{
	return (maPanes.NumElements() > 0) && (maPanes.Get(0)->GetActualSize().y > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A band in sLines behind the pane's rows from uiStartRow up to uiEndRow
// and their numbers, or, for a run of no rows, a thin line in sBoundary
// where they would be.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::AddBand(size uiPane, lsize uiStartRow, lsize uiEndRow, ARGB32 sLines, ARGB32 sBoundary)
{
	Ptr<CCodeEditor>	pEditor;

	pEditor = maEditors.Get(uiPane);
	if (uiEndRow > uiStartRow)
	{
		pEditor->GetTextArea()->AddLineBackground((size)uiStartRow, (size)uiEndRow, sLines);
		pEditor->AddChangeBand((size)uiStartRow, (size)uiEndRow, sLines);
	}
	else
	{
		pEditor->GetTextArea()->AddLineBoundary((size)uiStartRow, DIFF_PANES_BOUNDARY, sBoundary);
		pEditor->AddChangeBand((size)uiStartRow, (size)uiStartRow, sBoundary);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A dotted line in sColour above the pane's rows from uiStartRow up to
// uiEndRow and one below them, across the text and their numbers, with no
// band between: one line where the rows would be for a run of none.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::AddOutline(size uiPane, lsize uiStartRow, lsize uiEndRow, ARGB32 sColour)
{
	Ptr<CCodeEditor>	pEditor;

	pEditor = maEditors.Get(uiPane);
	pEditor->GetTextArea()->AddLineBoundary((size)uiStartRow, DIFF_PANES_BOUNDARY, sColour, true);
	if (uiEndRow > uiStartRow)
	{
		pEditor->GetTextArea()->AddLineBoundary((size)uiEndRow, DIFF_PANES_BOUNDARY, sColour, true);
	}
	pEditor->AddChangeOutline((size)uiStartRow, (size)uiEndRow, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// The pane's bands go, and every other background of its text (the
// stronger shades put over what changed inside a band).
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::ClearBands(size uiPane)
{
	maEditors.Get(uiPane)->GetTextArea()->ClearBackgrounds();
	maEditors.Get(uiPane)->ClearChangeBars();
}


//////////////////////////////////////////////////////////////////////////
//
// The divider's shapes: one for each of pasRows whose rows can be seen in
// the pane before it or the pane after it, as they are scrolled now.
// Whether the shapes changed (the divider is then painted again).
//
//////////////////////////////////////////////////////////////////////////
bool CDiffPanes::SetDividerRows(size uiDivider, CArrayDiffDividerRows* pasRows)
{
	CArrayDiffDividerShape	asShapes;
	SDiffDividerShape*		psShape;
	SDiffDividerRows*		psRows;
	Ptr<CCanvas>			pDivider;
	size					i;
	float64					fTop;
	float64					fHeight;
	float64					fLeftTop;
	float64					fLeftBottom;
	float64					fRightTop;
	float64					fRightBottom;
	bool					bChanged;

	pDivider = maDividers.Get(uiDivider);
	fTop = pDivider->GetPosition().y;
	fHeight = pDivider->GetActualSize().y;
	asShapes.Init();
	for (i = 0; i < pasRows->NumElements(); i++)
	{
		psRows = pasRows->Get(i);
		fLeftTop = GetRowTop(uiDivider, psRows->uiLeftStart) - fTop;
		fLeftBottom = GetRowTop(uiDivider, psRows->uiLeftEnd) - fTop;
		fRightTop = GetRowTop(uiDivider + 1, psRows->uiRightStart) - fTop;
		fRightBottom = GetRowTop(uiDivider + 1, psRows->uiRightEnd) - fTop;
		if (((fLeftBottom < -DIFF_DIVIDER_OUTLINE) && (fRightBottom < -DIFF_DIVIDER_OUTLINE)) || ((fLeftTop > fHeight + DIFF_DIVIDER_OUTLINE) && (fRightTop > fHeight + DIFF_DIVIDER_OUTLINE)))
		{
			continue;
		}

		//The bytes between the fields are zeroed, so two shapes alike compare equal (CDiffDividerDraw::SetShapes).
		psShape = asShapes.Add();
		memset(psShape, 0, sizeof(SDiffDividerShape));
		psShape->fLeftTop = fLeftTop;
		psShape->fLeftBottom = fLeftBottom;
		psShape->fRightTop = fRightTop;
		psShape->fRightBottom = fRightBottom;
		psShape->sFill = psRows->sFill;
		psShape->sOutline = psRows->sOutline;
		psShape->bDotted = psRows->bDotted;
	}
	bChanged = maDividerDraws.Get(uiDivider)->SetShapes(&asShapes);
	if (bChanged)
	{
		pDivider->Invalidate();
	}
	asShapes.Kill();
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// The divider's marks: those of pasMarks that can be seen on it, at
// their places in pixels from its top left.  If they changed the divider
// is painted again.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::SetDividerMarks(size uiDivider, CArrayDiffDividerMark* pasMarks)
{
	CArrayDiffDividerMark	asSeen;
	SDiffDividerMark*		psMark;
	float64					fHeight;
	size					i;

	fHeight = maDividers.Get(uiDivider)->GetActualSize().y;
	asSeen.Init();
	for (i = 0; i < pasMarks->NumElements(); i++)
	{
		psMark = pasMarks->Get(i);
		if ((psMark->fY + DIFF_DIVIDER_MARK_SIZE >= 0) && (psMark->fY - DIFF_DIVIDER_MARK_SIZE <= fHeight))
		{
			*asSeen.Add() = *psMark;
		}
	}
	if (maDividerDraws.Get(uiDivider)->SetMarks(&asSeen))
	{
		maDividers.Get(uiDivider)->Invalidate();
	}
	asSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How far down the divider the top of a pane's row is, as the pane is
// scrolled now: where a mark for that row goes.
//
//////////////////////////////////////////////////////////////////////////
float64 CDiffPanes::GetDividerRowTop(size uiDivider, size uiPane, lsize uiRow)
{
	return GetRowTop(uiPane, uiRow) - maDividers.Get(uiDivider)->GetPosition().y;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane is scrolled (as far as it can be), and its scroll is known to
// be the panes' own.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::ScrollTo(size uiPane, int32 x, int32 y)
{
	Ptr<CScrollPane>	pPane;
	SInt32Vec2			sBefore;
	SInt32Vec2			sAfter;
	SDiffPaneScroll*	psScroll;

	pPane = maPanes.Get(uiPane);
	sBefore = pPane->GetScrollPosition();
	pPane->SetScrollPosition(x, y);
	sAfter = pPane->GetScrollPosition();
	if ((sAfter.x != sBefore.x) || (sAfter.y != sBefore.y))
	{
		psScroll = masScrolls.Get(uiPane);
		psScroll->bExpecting = true;
		psScroll->sExpected = sAfter;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pane is scrolled to put its row uiRow a quarter of the way down it,
// where a change gone to is shown.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::ScrollToRow(size uiPane, int32 x, lsize uiRow)
{
	ScrollTo(uiPane, x, (int32)uiRow * GetRowHeight(uiPane) - maPanes.Get(uiPane)->GetActualSize().y / 4);
}


//////////////////////////////////////////////////////////////////////////
//
// The pane is scrolled to put the fractional row fRow at its middle.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::ScrollToMiddle(size uiPane, int32 x, float64 fRow)
{
	ScrollTo(uiPane, x, (int32)floor(fRow * GetRowHeight(uiPane) - maPanes.Get(uiPane)->GetActualSize().y / 2.0 + 0.5));
}


//////////////////////////////////////////////////////////////////////////
//
// No pane's next scroll is taken for the panes' own.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::ForgetScrolls(void)
{
	size	i;

	for (i = 0; i < masScrolls.NumElements(); i++)
	{
		memset(masScrolls.Get(i), 0, sizeof(SDiffPaneScroll));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pane's scroll event.  The panes' own event is called with its index
// unless this is the scroll the panes gave it.
//
//////////////////////////////////////////////////////////////////////////
void CDiffPanes::PaneScrolled(CScrollPane* pcPane)
{
	size				uiPane;
	SDiffPaneScroll*	psScroll;
	SInt32Vec2			sPosition;

	for (uiPane = 0; uiPane < maPanes.NumElements(); uiPane++)
	{
		if (pcPane == &maPanes.Get(uiPane))
		{
			break;
		}
	}
	if (uiPane == maPanes.NumElements())
	{
		return;
	}

	psScroll = masScrolls.Get(uiPane);
	if (psScroll->bExpecting)
	{
		psScroll->bExpecting = false;
		sPosition = pcPane->GetScrollPosition();
		if ((sPosition.x == psScroll->sExpected.x) && (sPosition.y == psScroll->sExpected.y))
		{
			return;
		}
	}
	mcScrolled.Call(this, uiPane);
}


//////////////////////////////////////////////////////////////////////////
//
// The window's y of the top of the pane's row uiRow (or the bottom of the
// last row for the number of rows), as it is scrolled now.
//
//////////////////////////////////////////////////////////////////////////
float64 CDiffPanes::GetRowTop(size uiPane, lsize uiRow)
{
	return maEditors.Get(uiPane)->GetTextArea()->GetPosition().y + (float64)uiRow * GetRowHeight(uiPane);
}


//////////////////////////////////////////////////////////////////////////
//
// Rows are all the font's height: the code isn't wrapped.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiffPanes::GetRowHeight(size uiPane)
{
	return maEditors.Get(uiPane)->GetTextArea()->GetFont()->GetLineHeight();
}


//////////////////////////////////////////////////////////////////////////
//
// The fractional row at the vertical middle of the pane's view.
//
//////////////////////////////////////////////////////////////////////////
float64 CDiffPanes::GetMiddleRow(size uiPane)
{
	Ptr<CScrollPane>	pPane;

	pPane = maPanes.Get(uiPane);
	return (pPane->GetScrollPosition().y + pPane->GetActualSize().y / 2.0) / GetRowHeight(uiPane);
}


//////////////////////////////////////////////////////////////////////////
//
// The fractional row a quarter of the way down the pane's view, where
// ScrollToRow puts a row.
//
//////////////////////////////////////////////////////////////////////////
float64 CDiffPanes::GetFocusRow(size uiPane)
{
	Ptr<CScrollPane>	pPane;

	pPane = maPanes.Get(uiPane);
	return (pPane->GetScrollPosition().y + pPane->GetActualSize().y / 4) / (float64)GetRowHeight(uiPane);
}


size CDiffPanes::NumPanes(void) { return maPanes.NumElements(); }
size CDiffPanes::NumDividers(void) { return maDividers.NumElements(); }
Ptr<CCodeEditor> CDiffPanes::GetEditor(size uiPane) { return maEditors.Get(uiPane); }
Ptr<CScrollPane> CDiffPanes::GetPane(size uiPane) { return maPanes.Get(uiPane); }
Ptr<CLabel> CDiffPanes::GetTitle(size uiPane) { return maTitles.Get(uiPane); }
Ptr<CCanvas> CDiffPanes::GetDivider(size uiDivider) { return maDividers.Get(uiDivider); }
Ptr<CDiffDividerDraw> CDiffPanes::GetDividerDraw(size uiDivider) { return maDividerDraws.Get(uiDivider); }
CDiffPanesScrollEvent* CDiffPanes::GetScrollEvent(void) { return &mcScrolled; }


//////////////////////////////////////////////////////////////////////////
//
// The space between two groups of a toolbar's buttons, or at its edge.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFillContainer> CreateDiffToolbarGap(Ptr<CWindow> pWindow)
{
	Ptr<CFillContainer>	pGap;

	pGap = OTMalloc<CFillContainer>(pWindow);
	pGap->SetDesiredSize(8, 1);
	return pGap;
}


//////////////////////////////////////////////////////////////////////////
//
// The count at the right of a toolbar, as a diff view's and a merge
// view's have it: from column iColumn of the toolbar's grid a space, the
// count, and a gap at the edge.  In a narrow view the space and then the
// count give way (they are the weighted columns) before what is left of
// them is squeezed; the count is in a container of its own, which is
// returned, so it is cut off, not drawn over what is before it.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFillContainer> AddDiffToolbarCount(Ptr<CGridContainer> pToolbar, Ptr<CWindow> pWindow, Ptr<CLabel> pCount, int32 iColumn)
{
	Ptr<CFillContainer>	pSpace;
	Ptr<CFillContainer>	pCountBox;

	pSpace = OTMalloc<CFillContainer>(pWindow);
	pSpace->SetDesiredSize(1, 1);
	pToolbar->AddComponent(pSpace, iColumn, 0, 1, 1, 1, 1);
	pCountBox = OTMalloc<CFillContainer>(pWindow);
	pCountBox->SetAlignment(CSH_Stretch, CSV_Stretch);
	pCountBox->AddComponent(pCount);
	pCountBox->SetDesiredSize(pCount->GetDesiredSize().x, 1);
	pToolbar->AddComponent(pCountBox, iColumn + 1, 0, 1, 1, 1, 1);
	pToolbar->AddComponent(CreateDiffToolbarGap(pWindow), iColumn + 2, 0, 1, 1, 0, 1);
	return pCountBox;
}


//////////////////////////////////////////////////////////////////////////
//
// The count says szCount, if it doesn't already, and its container is as
// wide as it then wants to be: a container in a grid has no size of its
// own.
//
//////////////////////////////////////////////////////////////////////////
void SetDiffToolbarCount(Ptr<CLabel> pCount, Ptr<CFillContainer> pCountBox, const char* szCount)
{
	if (StringCompare(szCount, pCount->GetText()) != 0)
	{
		pCount->SetText(szCount);
		pCountBox->SetDesiredSize(pCount->GetDesiredSize().x, 1);
	}
}

