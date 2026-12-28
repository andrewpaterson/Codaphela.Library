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
#include "CornerContainer.h"
#include "Window.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPreviewDraw::Init(ARGB32 sColour, ARGB32 sBorder)
{
	PreInit();

	CCanvasDraw::Init();
	msColour = sColour;
	msBorder = sBorder;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerPreviewDraw::Class(void)
{
	CCanvasDraw::Class();

	U_UInt32(msColour);
	U_UInt32(msBorder);
}


//////////////////////////////////////////////////////////////////////////
//
// The line is two pixels wide.
//
//////////////////////////////////////////////////////////////////////////
bool CCornerPreviewDraw::Draw(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;

	sSize = pCanvas->GetActualSize();
	if (pCanvas->IsValid() && (sSize.x > 4) && (sSize.y > 4))
	{
		cRect.Init(0, 0, sSize.x - 1, sSize.y - 1);  //DrawBox includes its rectangle's right and bottom.
		pCanvas->DrawBox(&cRect, true, msColour);
		pCanvas->DrawBox(&cRect, false, msBorder);
		cRect.Init(1, 1, sSize.x - 2, sSize.y - 2);
		pCanvas->DrawBox(&cRect, false, msBorder);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CComponent> pMain)
{
	PreInit();

	CContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTheme = pTheme;
	mpMain = pMain;
	maPanes.Init();
	meDrop = CRD_Stay;
	meTarget = CRN_None;
	msGrab.Init(0, 0);
	msPointer.Init(0, 0);
	mbCancelled = false;
	mcMoved.Init();
	OTMallocHeld<CCanvas>(mpPreview, pWindow, OTMalloc<CCornerPreviewDraw>(pTheme->GetColour(TC_DockPreview), pTheme->GetColour(TC_DockPreviewBorder)));
	mpPreview->SetTransparent(true);
	AddComponent(mpMain);
	AddComponent(mpPreview);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Class(void)
{
	CContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpMain);
	M_Embedded(maPanes);
	M_Pointer(mpPreview);
	M_Pointer(mpTracker);
	M_Pointer(mpDragged);
	U_Enum(meDrop);
	U_Enum(meTarget);
	M_Pointer(mpOther);
	U_2Int32(msGrab);
	U_2Int32(msPointer);
	U_Bool(mbCancelled);
	U_Unknown(CComponentEvent<CCornerContainer>, mcMoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Free(void)
{
	size	ui;

	for (ui = 0; ui < maPanes.NumElements(); ui++)
	{
		maPanes.Get(ui)->GetTitleBar()->RemoveListener(this);
		maPanes.Get(ui)->GetResizingEvent()->Remove(this);
	}
	mcMoved.Kill();
	CContainer::Free();
}


Ptr<CComponent>		CCornerContainer::GetMain(void) const { return mpMain; }
bool				CCornerContainer::IsDragging(void) const { return mpDragged.IsNotNull(); }
EPaneCorner			CCornerContainer::GetTarget(void) const { return meTarget; }
Ptr<CCanvas>		CCornerContainer::GetPreview(void) const { return mpPreview; }
CComponentEvent<CCornerContainer>*	CCornerContainer::GetMovedEvent(void) { return &mcMoved; }


//////////////////////////////////////////////////////////////////////////
//
// Which of them is a pane's.
//
//////////////////////////////////////////////////////////////////////////
static size FindPane(CCornerPlaces* pasPlaces, CCornerPane* pcPane)
{
	size	ui;

	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		if (pasPlaces->Get(ui)->pcPane == pcPane)
		{
			return ui;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts pcPane where the drop says, though not yet at its position there.  At the
// end of a row is before any that are hidden there, so that one that's shown again
// doesn't push it along.
//
//////////////////////////////////////////////////////////////////////////
static void Rearrange(CCornerPlaces* pasPlaces, CCornerPane* pcPane, ECornerDrop eDrop, EPaneCorner eCorner, CCornerPane* pcOther)
{
	SCornerPlace	sPlace;
	size			uiPane;
	size			uiTo;
	size			ui;

	uiPane = FindPane(pasPlaces, pcPane);
	if (eDrop == CRD_Swap)
	{
		pasPlaces->Get(FindPane(pasPlaces, pcOther))->pcPane = pcPane;
		pasPlaces->Get(uiPane)->pcPane = pcOther;
		return;
	}
	if (eDrop == CRD_Stay)
	{
		return;
	}

	sPlace = *pasPlaces->Get(uiPane);
	sPlace.eCorner = eCorner;
	pasPlaces->RemoveAt(uiPane);
	uiTo = 0;
	if (eDrop == CRD_Corner)
	{
		for (ui = 0; ui < pasPlaces->NumElements(); ui++)
		{
			if ((pasPlaces->Get(ui)->eCorner == eCorner) && pasPlaces->Get(ui)->pcPane->IsShown())
			{
				uiTo = ui + 1;
			}
		}
	}
	else
	{
		uiTo = FindPane(pasPlaces, pcOther) + ((eDrop == CRD_After) ? 1 : 0);
	}
	pasPlaces->InsertAt(&sPlace, uiTo);
}


static int32 LimitTo(int32 iSize, int32 iMost) { return (iSize > iMost) ? iMost : iSize; }
static bool IsRightCorner(EPaneCorner eCorner) { return (eCorner == CRN_TopRight) || (eCorner == CRN_BottomRight); }
static bool IsBottomCorner(EPaneCorner eCorner) { return (eCorner == CRN_BottomLeft) || (eCorner == CRN_BottomRight); }


//////////////////////////////////////////////////////////////////////////
//
// At the end of that corner's row, after any that are hidden too.
//
//////////////////////////////////////////////////////////////////////////
bool CCornerContainer::AddPane(Ptr<CCornerPane> pPane, EPaneCorner eCorner)
{
	maPanes.Add(pPane);
	pPane->SetCorner(eCorner);
	pPane->GetTitleBar()->GetDragEvent()->Add(this, &CCornerContainer::TitleDragged);
	pPane->GetResizingEvent()->Add(this, &CCornerContainer::PaneResizing);
	return AddComponent(pPane);
}


void CCornerContainer::MovePane(Ptr<CCornerPane> pPane, EPaneCorner eCorner) { Arrange(pPane, CRD_Corner, eCorner, NULL); }
void CCornerContainer::SwapPanes(Ptr<CCornerPane> pPane, Ptr<CCornerPane> pOther) { Arrange(pPane, CRD_Swap, pOther->GetCorner(), pOther); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::MovePaneBeside(Ptr<CCornerPane> pPane, Ptr<CCornerPane> pOther, bool bOnRight)
{
	Arrange(pPane, (bOnRight != pOther->IsOnRight()) ? CRD_After : CRD_Before, pOther->GetCorner(), pOther);
}


//////////////////////////////////////////////////////////////////////////
//
// The one so many along from the corner, 0 being in it, whether they're hidden or
// not, or NULL.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCornerPane> CCornerContainer::GetPane(EPaneCorner eCorner, size uiPlace)
{
	size	ui;

	for (ui = 0; ui < maPanes.NumElements(); ui++)
	{
		if (maPanes.Get(ui)->GetCorner() == eCorner)
		{
			if (uiPlace == 0)
			{
				return maPanes.Get(ui);
			}
			uiPlace--;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives the panes the order and the corners that they would have, and the heights
// that they share there.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Arrange(Ptr<CCornerPane> pPane, ECornerDrop eDrop, EPaneCorner eCorner, Ptr<CCornerPane> pOther)
{
	CCornerPlaces		asPlaces;
	Ptr<CCornerPane>	pMoved;
	size				ui;
	size				uiFrom;
	int32				iTop;
	int32				iBottom;

	if (pPane == pOther)
	{
		return;
	}
	iTop = GetSharedHeight(false);
	iBottom = GetSharedHeight(true);
	asPlaces.Init();
	GetPlaces(&asPlaces);
	Rearrange(&asPlaces, &pPane, eDrop, eCorner, &pOther);
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		for (uiFrom = ui; maPanes.GetPlain(uiFrom) != asPlaces.Get(ui)->pcPane; uiFrom++)
		{
		}
		pMoved = maPanes.Get(uiFrom);
		if (uiFrom != ui)
		{
			maPanes.RemoveAt(uiFrom);
			maPanes.Insert(ui, pMoved);
		}
		pMoved->SetCorner(asPlaces.Get(ui)->eCorner);
	}
	asPlaces.Kill();
	ShareHeight(false, iTop);
	ShareHeight(true, iBottom);
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Of those along the top or the bottom that share theirs, shown or not, or 0 if
// there are none.
//
//////////////////////////////////////////////////////////////////////////
int32 CCornerContainer::GetSharedHeight(bool bBottom)
{
	size	ui;

	for (ui = 0; ui < maPanes.NumElements(); ui++)
	{
		if (maPanes.Get(ui)->SharesHeight() && (maPanes.Get(ui)->IsAtBottom() == bBottom))
		{
			return maPanes.Get(ui)->GetSize().y;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// They keep their own if it's 0.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::ShareHeight(bool bBottom, int32 iHeight)
{
	Ptr<CCornerPane>	pPane;
	size				ui;

	for (ui = 0; (iHeight != 0) && (ui < maPanes.NumElements()); ui++)
	{
		pPane = maPanes.Get(ui);
		if (pPane->SharesHeight() && (pPane->IsAtBottom() == bBottom))
		{
			pPane->SetSize(pPane->GetSize().x, iHeight);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::PaneResizing(CCornerPane* pcPane)
{
	if (pcPane->SharesHeight())
	{
		ShareHeight(pcPane->IsAtBottom(), pcPane->GetSize().y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The panes are over it and ask for nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::SetRequiredSize(void)
{
	SInt32Vec2	sSize;

	sSize = CContainer::GetMeasuredSize(mpMain);
	AddInsets(&sSize);
	msRequiredSize = sSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the panes are, or would be if none was being dragged.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::GetPlaces(CCornerPlaces* pasPlaces)
{
	SCornerPlace	sPlace;
	size			ui;

	for (ui = 0; ui < maPanes.NumElements(); ui++)
	{
		sPlace.pcPane = maPanes.GetPlain(ui);
		sPlace.eCorner = sPlace.pcPane->GetCorner();
		pasPlaces->Add(&sPlace);
	}
	FindPlaces(pasPlaces);
}


//////////////////////////////////////////////////////////////////////////
//
// What there is for the widths of those shown along the top or the bottom, once
// there's a margin on each side of each.
//
//////////////////////////////////////////////////////////////////////////
int32 CCornerContainer::GetRowsRoom(CCornerPlaces* pasPlaces, bool bBottom)
{
	CInt32Rect	cBounds;
	int32		iRoom;
	int32		iMargin;
	size		ui;

	GetContainerBounds(&cBounds);
	iMargin = mpTheme->GetMetric(TM_DockIslandMargin);
	iRoom = cBounds.GetWidth() - iMargin;
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		if (pasPlaces->Get(ui)->pcPane->IsShown() && (IsBottomCorner(pasPlaces->Get(ui)->eCorner) == bBottom))
		{
			iRoom -= iMargin;
		}
	}
	return (iRoom < 0) ? 0 : iRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// The most that any along the top or the bottom can be wide if they're to have no
// more than iRoom.  What the narrower ones leave of their shares goes to the
// others, so it only ever gets larger.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetWidest(CCornerPlaces* pasPlaces, bool bBottom, int32 iRoom)
{
	SCornerPlace*	psPlace;
	int32			iWidest;
	int32			iBefore;
	int32			iLeft;
	int32			iWider;
	size			ui;

	iWidest = 0;
	do
	{
		iBefore = iWidest;
		iLeft = iRoom;
		iWider = 0;
		for (ui = 0; ui < pasPlaces->NumElements(); ui++)
		{
			psPlace = pasPlaces->Get(ui);
			if (psPlace->pcPane->IsShown() && (IsBottomCorner(psPlace->eCorner) == bBottom))
			{
				if (psPlace->pcPane->GetSize().x <= iBefore)
				{
					iLeft -= psPlace->pcPane->GetSize().x;
				}
				else
				{
					iWider++;
				}
			}
		}
		if (iWider == 0)
		{
			return INT32_MAX;
		}
		iWidest = iLeft / iWider;
	}
	while (iWidest > iBefore);
	return iWidest;
}


//////////////////////////////////////////////////////////////////////////
//
// Along each edge the rows start from its two corners.  One that would be at the
// other edge than it is has the height that's shared there.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::FindPlaces(CCornerPlaces* pasPlaces)
{
	CInt32Rect		cBounds;
	SCornerPlace*	psPlace;
	int32			aiAlong[CRN_NumCorners];
	int32			aiWidest[2];
	int32			iMargin;
	int32			iTallest;
	int32			iShared;
	size			ui;

	GetContainerBounds(&cBounds);
	iMargin = mpTheme->GetMetric(TM_DockIslandMargin);
	iTallest = cBounds.GetHeight() - iMargin * 2;
	aiWidest[0] = GetWidest(pasPlaces, false, GetRowsRoom(pasPlaces, false));
	aiWidest[1] = GetWidest(pasPlaces, true, GetRowsRoom(pasPlaces, true));
	for (ui = 0; ui < CRN_NumCorners; ui++)
	{
		aiAlong[ui] = iMargin;
	}
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		psPlace->sSize.Init(0, 0);
		if (psPlace->pcPane->IsShown())
		{
			psPlace->sSize = psPlace->pcPane->GetSize();
			iShared = psPlace->pcPane->SharesHeight() ? GetSharedHeight(IsBottomCorner(psPlace->eCorner)) : 0;
			psPlace->sSize.y = (iShared != 0) ? iShared : psPlace->sSize.y;
			psPlace->sSize.x = LimitTo(psPlace->sSize.x, aiWidest[IsBottomCorner(psPlace->eCorner) ? 1 : 0]);
			psPlace->sSize.y = LimitTo(psPlace->sSize.y, (iTallest < 0) ? 0 : iTallest);
		}
		psPlace->sPosition.x = IsRightCorner(psPlace->eCorner) ? cBounds.GetRight() - aiAlong[psPlace->eCorner] - psPlace->sSize.x : cBounds.GetLeft() + aiAlong[psPlace->eCorner];
		psPlace->sPosition.y = IsBottomCorner(psPlace->eCorner) ? cBounds.GetBottom() - iMargin - psPlace->sSize.y : cBounds.GetTop() + iMargin;
		if (psPlace->pcPane->IsShown())
		{
			aiAlong[psPlace->eCorner] += psPlace->sSize.x + iMargin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edge can make a pane as wide as the others along there leave room for.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::SetRooms(CCornerPlaces* pasPlaces)
{
	CInt32Rect		cBounds;
	SCornerPlace*	psPlace;
	int32			aiRoom[2];
	int32			iTallest;
	size			ui;

	GetContainerBounds(&cBounds);
	iTallest = cBounds.GetHeight() - mpTheme->GetMetric(TM_DockIslandMargin) * 2;
	aiRoom[0] = GetRowsRoom(pasPlaces, false);
	aiRoom[1] = GetRowsRoom(pasPlaces, true);
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		aiRoom[IsBottomCorner(psPlace->eCorner) ? 1 : 0] -= psPlace->sSize.x;
	}
	for (ui = 0; ui < pasPlaces->NumElements(); ui++)
	{
		psPlace = pasPlaces->Get(ui);
		psPlace->pcPane->SetRoom(SInt32Vec2(psPlace->sSize.x + aiRoom[IsBottomCorner(psPlace->eCorner) ? 1 : 0], iTallest));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the pane that's dragged would be if it was let go now.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::GetDropPlace(SCornerPlace* psPlace)
{
	CCornerPlaces	asPlaces;

	asPlaces.Init();
	GetPlaces(&asPlaces);
	Rearrange(&asPlaces, &mpDragged, meDrop, meTarget, &mpOther);
	FindPlaces(&asPlaces);
	*psPlace = *asPlaces.Get(FindPane(&asPlaces, &mpDragged));
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where something iSize long that would start at iStart does, so that it's all
// between iFrom and iTo if it can be.
//
//////////////////////////////////////////////////////////////////////////
static int32 KeepBetween(int32 iStart, int32 iSize, int32 iFrom, int32 iTo)
{
	if (iStart > iTo - iSize)
	{
		iStart = iTo - iSize;
	}
	return (iStart < iFrom) ? iFrom : iStart;
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever pane is dragged is held where it was grabbed, but no part of it goes
// outside.  What isn't shown is nowhere for the pointer to find.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	CInt32Rect		cBounds;
	SInt32Vec2		sOrigin;
	SInt32Vec2		sArea;
	CCornerPlaces	asPlaces;
	SCornerPlace	sDrop;
	SCornerPlace*	psPlace;
	size			ui;

	sOrigin = sPosition;
	sArea = sAreaSize;
	InsetArea(&sOrigin, &sArea);
	SetContainerBounds(sOrigin, sArea);
	mpMain->Layout(sOrigin, sArea);
	GetContainerBounds(&cBounds);
	asPlaces.Init();
	GetPlaces(&asPlaces);
	SetRooms(&asPlaces);
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		psPlace = asPlaces.Get(ui);
		if (psPlace->pcPane == &mpDragged)
		{
			psPlace->sPosition.Init(KeepBetween(msPointer.x - msGrab.x, psPlace->sSize.x, cBounds.GetLeft(), cBounds.GetRight()),
				KeepBetween(msPointer.y - msGrab.y, psPlace->sSize.y, cBounds.GetTop(), cBounds.GetBottom()));
		}
		psPlace->pcPane->Layout(psPlace->sPosition, psPlace->sSize);
	}
	asPlaces.Kill();
	if (IsDragging())
	{
		GetDropPlace(&sDrop);
		mpPreview->Layout(sDrop.sPosition, sDrop.sSize);
	}
	else
	{
		mpPreview->Layout(sOrigin, SInt32Vec2(0, 0));
	}
	SetActualBounds(sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCornerContainer::IsChildDrawn(CComponent* pcChild) { return (pcChild != &mpPreview) || IsDragging(); }


//////////////////////////////////////////////////////////////////////////
//
// Drawn after the others, and so over them.  It isn't let go of, as taking it out
// would.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::PutOnTop(Ptr<CComponent> pComponent)
{
	maChildren.Remove(pComponent);
	maChildren.Add(pComponent);
	pComponent->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// A title bar was pulled: the tracker has the rest of the drag.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::TitleDragged(CDockTitleBar* pcTitleBar)
{
	Ptr<CFocus>		pFocus;
	SInt32Vec2		sPosition;
	size			ui;

	pFocus = mpWindow->GetFocus();
	if (IsDragging() || (pFocus->GetDrag() != FD_Select))
	{
		return;
	}
	for (ui = 0; ui < maPanes.NumElements(); ui++)
	{
		if (&maPanes.Get(ui)->GetTitleBar() == pcTitleBar)
		{
			mpDragged = maPanes.Get(ui);
		}
	}
	if (!IsDragging())
	{
		return;
	}
	mpTracker = OTMalloc<CDockDragTracker>(mpWindow, this);
	mbCancelled = false;
	sPosition = mpDragged->GetPosition();
	msPointer = pFocus->GetPointer();
	msGrab.Init(msPointer.x - sPosition.x, msPointer.y - sPosition.y);
	FindTarget();
	PutOnTop(mpPreview);
	PutOnTop(mpDragged);
	pFocus->SetFocus(mpTracker);
	pFocus->HandOverDrag(mpTracker);
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// Beside a pane on whichever side the pointer's in the third of, or in its place.
//
//////////////////////////////////////////////////////////////////////////
static ECornerDrop GetDropOn(SCornerPlace* psPlace, int32 x)
{
	int32	iAlong;
	bool	bRight;

	iAlong = x - psPlace->sPosition.x;
	bRight = iAlong >= psPlace->sSize.x - psPlace->sSize.x / 3;
	if (!bRight && (iAlong >= psPlace->sSize.x / 3))
	{
		return CRD_Swap;
	}
	return (bRight != IsRightCorner(psPlace->eCorner)) ? CRD_After : CRD_Before;
}


//////////////////////////////////////////////////////////////////////////
//
// What's under the pointer, or nearest it if it's outside, says where the pane would
// go: another pane, or the place that this one was taken from, each with the margin
// round it, and otherwise a quarter.  The others stay where they are until it's let go,
// so what's under the pointer doesn't change by itself.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::FindTarget(void)
{
	CInt32Rect		cBounds;
	CCornerPlaces	asPlaces;
	SCornerPlace*	psPlace;
	SInt32Vec2		sPoint;
	int32			iMargin;
	bool			bRight;
	bool			bBottom;
	size			ui;

	GetContainerBounds(&cBounds);
	sPoint.Init(KeepBetween(msPointer.x, 1, cBounds.GetLeft(), cBounds.GetRight()), KeepBetween(msPointer.y, 1, cBounds.GetTop(), cBounds.GetBottom()));
	bRight = sPoint.x >= cBounds.GetLeft() + cBounds.GetWidth() / 2;
	bBottom = sPoint.y >= cBounds.GetTop() + cBounds.GetHeight() / 2;
	meDrop = CRD_Corner;
	meTarget = bBottom ? (bRight ? CRN_BottomRight : CRN_BottomLeft) : (bRight ? CRN_TopRight : CRN_TopLeft);
	mpOther = NULL;

	iMargin = mpTheme->GetMetric(TM_DockIslandMargin);
	asPlaces.Init();
	GetPlaces(&asPlaces);
	for (ui = 0; ui < asPlaces.NumElements(); ui++)
	{
		psPlace = asPlaces.Get(ui);
		if (psPlace->pcPane->IsShown() &&
			(sPoint.x >= psPlace->sPosition.x - iMargin) && (sPoint.x < psPlace->sPosition.x + psPlace->sSize.x + iMargin) &&
			(sPoint.y >= psPlace->sPosition.y - iMargin) && (sPoint.y < psPlace->sPosition.y + psPlace->sSize.y + iMargin))
		{
			meTarget = psPlace->eCorner;
			if (psPlace->pcPane == &mpDragged)
			{
				meDrop = CRD_Stay;
			}
			else
			{
				mpOther = maPanes.Get(ui);
				meDrop = GetDropOn(psPlace, sPoint.x);
			}
			break;
		}
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Moved(void)
{
	if (IsDragging())
	{
		msPointer = mpWindow->GetFocus()->GetPointer();
		FindTarget();
		LayoutChanged();
	}
}


void CCornerContainer::Cancelled(void) { mbCancelled = true; }


//////////////////////////////////////////////////////////////////////////
//
// Where the preview is, or back if it was cancelled.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::Dropped(void)
{
	Ptr<CCornerPane>	pPane;
	Ptr<CCornerPane>	pOther;
	CCornerPlaces		asPlaces;
	SCornerPlace		sDrop;
	SInt32Vec2			sFrom;
	ECornerDrop			eDrop;

	if (!IsDragging())
	{
		return;
	}
	asPlaces.Init();
	GetPlaces(&asPlaces);
	sFrom = asPlaces.Get(FindPane(&asPlaces, &mpDragged))->sPosition;
	asPlaces.Kill();
	GetDropPlace(&sDrop);
	pPane = mpDragged;
	pOther = mpOther;
	eDrop = meDrop;
	EndDrag();
	if (!mbCancelled && ((sDrop.sPosition.x != sFrom.x) || (sDrop.sPosition.y != sFrom.y)))
	{
		Arrange(pPane, eDrop, sDrop.eCorner, pOther);
		mcMoved.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The title bar has the focus again, as the tracker's in no window and the keys
// would go nowhere.
//
//////////////////////////////////////////////////////////////////////////
void CCornerContainer::EndDrag(void)
{
	Ptr<CDockDragTracker>	pTracker;
	Ptr<CDockTitleBar>		pTitleBar;

	pTracker = mpTracker;
	pTitleBar = mpDragged->GetTitleBar();
	mpTracker = NULL;
	mpDragged = NULL;
	mpOther = NULL;
	meDrop = CRD_Stay;
	meTarget = CRN_None;
	if (mpWindow->GetFocus()->GetFocussedComponent() == pTracker)
	{
		mpWindow->GetFocus()->SetFocus(pTitleBar);
	}
	LayoutChanged();
}

