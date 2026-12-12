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
#include "Window.h"
#include "ScrollPane.h"


//////////////////////////////////////////////////////////////////////////
//
// The scroll bars' thumbs are drawn with the theme's scroll bar images,
// which can be shared.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme)
{
	PreInit();

	CContainer::Init(pWindow);
	mpContent = NULL;
	meHorizontalPolicy = SPP_AsNeeded;
	meVerticalPolicy = SPP_AsNeeded;
	msScrollPosition.Init(0, 0);
	msContentSize.Init(0, 0);
	msLaidOutScroll.Init(0, 0);
	miMargin = 2;
	miWheelStep = 48;
	mbBesideBar = false;
	mcScrolled.Init();

	//The scroll bars are the last children so they are drawn over the content and hit before it.
	OMallocHeld<CScrollBar>(mpHorizontal, pWindow, Ptr<CScrollPane>(this), pTheme->GetScrollBarImages(), SBO_Horizontal);
	CContainer::AddComponent(mpHorizontal);
	OMallocHeld<CScrollBar>(mpVertical, pWindow, Ptr<CScrollPane>(this), pTheme->GetScrollBarImages(), SBO_Vertical);
	CContainer::AddComponent(mpVertical);
	AddInputAction(IAF_Wheel, NULL, this, &CScrollPane::WheelAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A wheel the pane can't scroll by goes on to its parent, which may be
// another scroll pane.  With Control held it goes on without scrolling:
// that zooms, in what has a zoom.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::WheelAction(SComponentInputEvent* psEvent)
{
	if (psEvent->bControl || !Wheel(psEvent->iRight, psEvent->iDown))
	{
		psEvent->bPass = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::Class(void)
{
	CContainer::Class();

	M_Pointer(mpContent);
	M_Pointer(mpHorizontal);
	M_Pointer(mpVertical);
	M_Pointer(mpNote);
	U_Enum(meHorizontalPolicy);
	U_Enum(meVerticalPolicy);
	U_2Int32(msScrollPosition);
	U_2Int32(msContentSize);
	U_2Int32(msLaidOutScroll);
	U_Int32(miMargin);
	U_Int32(miWheelStep);
	U_Bool(mbBesideBar);
	U_Unknown(CScrollEvent, mcScrolled);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::Free(void)
{
	mcScrolled.Kill();
	CContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CScrollPane::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CScrollPane::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the content, if there was any.  The scroll position goes back
// to the top left.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::SetContent(Ptr<CComponent> pContent)
{
	if (mpContent.IsNotNull())
	{
		RemoveComponent(mpContent);
	}

	mpContent = pContent;
	msScrollPosition.Init(0, 0);
	if (mpContent.IsNotNull())
	{
		//The content is the first child so it is drawn under the scroll bars.
		CContainer::AddComponent(mpContent);
		maChildren.Remove(mpContent);
		maChildren.Insert(0, mpContent);
	}

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// pNote is shown over the view's top right corner, at its desired size,
// in place of any note there was; NULL for none.  It is the last child,
// so it is drawn over the content.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::SetNote(Ptr<CComponent> pNote)
{
	if (mpNote.IsNotNull())
	{
		RemoveComponent(mpNote);
	}
	mpNote = pNote;
	if (mpNote.IsNotNull())
	{
		CContainer::AddComponent(mpNote);
	}
	LayoutChanged();
}


Ptr<CComponent> CScrollPane::GetNote(void) const { return mpNote; }


//////////////////////////////////////////////////////////////////////////
//
// A scroll pane holds one component, adding one sets the content.
//
//////////////////////////////////////////////////////////////////////////
bool CScrollPane::AddComponent(Ptr<CComponent> pComponent)
{
	SetContent(pComponent);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::SetPolicy(EScrollBarOrientation eOrientation, EScrollPanePolicy ePolicy)
{
	if (eOrientation == SBO_Horizontal)
	{
		meHorizontalPolicy = ePolicy;
	}
	else
	{
		meVerticalPolicy = ePolicy;
	}

	//What it is laid out from has changed.
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EScrollPanePolicy CScrollPane::GetPolicy(EScrollBarOrientation eOrientation)
{
	if (eOrientation == SBO_Horizontal)
	{
		return meHorizontalPolicy;
	}
	return meVerticalPolicy;
}


//////////////////////////////////////////////////////////////////////////
//
// How far the content is scrolled from its top left.  The content isn't
// moved until the scroll pane is next laid out.  Before the scroll pane
// has been laid out the content's size isn't known so the position is
// kept as asked for and limited to the maximum when it is used.  A word
// wrapped text area, say, only knows its height after a first layout.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::SetScrollPosition(int32 x, int32 y)
{
	SInt32Vec2	sPosition;

	msScrollPosition.Init(x, y);
	ClampScrollPosition();

	//What it is laid out from has changed.  A listener can scroll this pane while the window is being laid out, after
	//it was laid out in this pass, so another pass is asked for when the position moves.
	InvalidateLayout();
	sPosition = GetScrollPosition();
	if (mpWindow.IsNotNull() && ((sPosition.x != msLaidOutScroll.x) || (sPosition.y != msLaidOutScroll.y)))
	{
		mpWindow->LayoutAgain();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::SetScrollPosition(EScrollBarOrientation eOrientation, int32 iPosition)
{
	if (eOrientation == SBO_Horizontal)
	{
		SetScrollPosition(iPosition, msScrollPosition.y);
	}
	else
	{
		SetScrollPosition(msScrollPosition.x, iPosition);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The content's size less the view's, as last laid out.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CScrollPane::GetMaximumScrollPosition(void) const
{
	SInt32Vec2	sMaximum;

	sMaximum.x = msContentSize.x - mcActualBounds.GetWidth();
	sMaximum.y = msContentSize.y - mcActualBounds.GetHeight();
	if (sMaximum.x < 0)
	{
		sMaximum.x = 0;
	}
	if (sMaximum.y < 0)
	{
		sMaximum.y = 0;
	}
	return sMaximum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::ClampScrollPosition(void)
{
	SInt32Vec2	sMaximum;

	if (msScrollPosition.x < 0)
	{
		msScrollPosition.x = 0;
	}
	if (msScrollPosition.y < 0)
	{
		msScrollPosition.y = 0;
	}

	//Not laid out yet, the content's size isn't known.
	if ((msContentSize.x == 0) && (msContentSize.y == 0))
	{
		return;
	}

	sMaximum = GetMaximumScrollPosition();
	if (msScrollPosition.x > sMaximum.x)
	{
		msScrollPosition.x = sMaximum.x;
	}
	if (msScrollPosition.y > sMaximum.y)
	{
		msScrollPosition.y = sMaximum.y;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The position the content is scrolled to: the one asked for, no further
// than the maximum.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CScrollPane::GetScrollPosition(void) const
{
	SInt32Vec2	sPosition;
	SInt32Vec2	sMaximum;

	sPosition = msScrollPosition;
	sMaximum = GetMaximumScrollPosition();
	if (sPosition.x > sMaximum.x)
	{
		sPosition.x = sMaximum.x;
	}
	if (sPosition.y > sMaximum.y)
	{
		sPosition.y = sMaximum.y;
	}
	return sPosition;
}


//////////////////////////////////////////////////////////////////////////
//
// A scroll pane can be as small as its container makes it.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::SetRequiredSize(void)
{
	msRequiredSize.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The length the content is laid out to on one axis.
//
//////////////////////////////////////////////////////////////////////////
int32 CScrollPane::GetContentLength(int32 iDesired, int32 iView, EScrollPanePolicy ePolicy)
{
	if ((ePolicy == SPP_Never) || (iDesired < iView))
	{
		return iView;
	}
	return iDesired;
}


//////////////////////////////////////////////////////////////////////////
//
// The view is the whole area.  The content is laid out first, moved by the
// scroll position, then the scroll bars over it.  The scroll event is
// called if the content was laid out at a new scroll position.  Content
// beside the bar is laid out narrower by the vertical bar and its margins
// while that bar is shown, which its height alone decides.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2	sDesired;
	SInt32Vec2	sScrollPosition;
	SInt32Vec2	sPreviousScroll;
	SInt32Vec2	sContentPosition;
	SInt32Vec2	sTrackPosition;
	SInt32Vec2	sTrackSize;
	SInt32Vec2	sNotePosition;
	SInt32Vec2	sNoteSize;
	int32		iThickness;
	int32		iBesideWidth;
	bool		bHorizontal;
	bool		bVertical;

	SetContainerBounds(sPosition, sAreaSize);
	SetActualBounds(sPosition, sAreaSize);

	mpHorizontal->SetRequiredSize();
	iThickness = mpHorizontal->GetRequiredSize().y;

	if (mpContent.IsNotNull())
	{
		sDesired = mpContent->GetDesiredSize();
		msContentSize.y = GetContentLength(sDesired.y, sAreaSize.y, meVerticalPolicy);
		iBesideWidth = sAreaSize.x;
		if (mbBesideBar && (msContentSize.y > sAreaSize.y))
		{
			iBesideWidth -= iThickness + miMargin * 2;
			iBesideWidth = (iBesideWidth < 0) ? 0 : iBesideWidth;
		}
		msContentSize.x = GetContentLength(sDesired.x, iBesideWidth, meHorizontalPolicy);
	}
	else
	{
		msContentSize = sAreaSize;
	}
	sScrollPosition = GetScrollPosition();
	sPreviousScroll = msLaidOutScroll;
	msLaidOutScroll = sScrollPosition;

	if (mpContent.IsNotNull())
	{
		sContentPosition.x = sPosition.x - sScrollPosition.x;
		sContentPosition.y = sPosition.y - sScrollPosition.y;
		LayoutContent(sContentPosition);
	}

	mpHorizontal->SetRange(msContentSize.x, sAreaSize.x, sScrollPosition.x);
	mpVertical->SetRange(msContentSize.y, sAreaSize.y, sScrollPosition.y);
	bHorizontal = mpHorizontal->IsShown();
	bVertical = mpVertical->IsShown();

	//Each track is inset by the margin and leaves the corner to the other when both are shown.

	sTrackPosition.Init(sPosition.x + miMargin, sPosition.y + sAreaSize.y - iThickness - miMargin);
	sTrackSize.Init(sAreaSize.x - miMargin * 2 - (bVertical ? iThickness + miMargin : 0), iThickness);
	mpHorizontal->Layout(sTrackPosition, sTrackSize);

	sTrackPosition.Init(sPosition.x + sAreaSize.x - iThickness - miMargin, sPosition.y + miMargin);
	sTrackSize.Init(iThickness, sAreaSize.y - miMargin * 2 - (bHorizontal ? iThickness + miMargin : 0));
	mpVertical->Layout(sTrackPosition, sTrackSize);

	if (mpNote.IsNotNull())
	{
		//Inside the vertical scroll bar's track, shown or not, so it doesn't move as rows come and go.
		sNoteSize = mpNote->GetDesiredSize();
		sNoteSize.x = (sNoteSize.x < 0) ? 0 : sNoteSize.x;
		sNoteSize.y = (sNoteSize.y < 0) ? 0 : sNoteSize.y;
		sNoteSize.x = (sNoteSize.x > sAreaSize.x) ? sAreaSize.x : sNoteSize.x;
		sNoteSize.y = (sNoteSize.y > sAreaSize.y) ? sAreaSize.y : sNoteSize.y;
		sNotePosition.x = sPosition.x + sAreaSize.x - iThickness - miMargin * 2 - sNoteSize.x;
		sNotePosition.x = (sNotePosition.x < sPosition.x) ? sPosition.x : sNotePosition.x;
		sNotePosition.y = sPosition.y + miMargin;
		mpNote->Layout(sNotePosition, sNoteSize);
	}

	if ((sScrollPosition.x != sPreviousScroll.x) || (sScrollPosition.y != sPreviousScroll.y))
	{
		mcScrolled.Call(this, sScrollPosition);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The content gets the whole content size on an axis unless it is smaller
// there and not stretched, then it keeps its size and is placed by its
// alignment.  Content bigger than the view on an axis it is never scrolled
// on is shrunk to fit.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::LayoutContent(SInt32Vec2 sContentPosition)
{
	SInt32Vec2					sSize;
	SInt32Vec2					sPosition;
	EContainerStyleHorizontal	eHorizontal;
	EContainerStyleVertical		eVertical;

	sSize = mpContent->GetDesiredSize();
	eHorizontal = mpContent->GetHorizontalAlignment();
	eVertical = mpContent->GetVerticalAlignment();
	if ((sSize.x < 0) || (sSize.x > msContentSize.x) || (eHorizontal == CSH_Stretch))
	{
		sSize.x = msContentSize.x;
	}
	if ((sSize.y < 0) || (sSize.y > msContentSize.y) || (eVertical == CSV_Stretch))
	{
		sSize.y = msContentSize.y;
	}

	sPosition.x = sContentPosition.x + AlignComponentHorizontal(eHorizontal, sSize.x, msContentSize.x);
	sPosition.y = sContentPosition.y + AlignComponentVertical(eVertical, sSize.y, msContentSize.y);
	mpContent->Layout(sPosition, sSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The scroll pane uses the wheel on an axis it can scroll on, even when
// it is already scrolled to the end, so a scroll pane it is inside doesn't
// suddenly start scrolling instead.  Otherwise the wheel goes on to the
// scroll pane's parent.
//
//////////////////////////////////////////////////////////////////////////
bool CScrollPane::Wheel(int iRight, int iDown)
{
	SInt32Vec2	sPosition;
	SInt32Vec2	sMaximum;
	bool		bUsed;

	sPosition = GetScrollPosition();
	sMaximum = GetMaximumScrollPosition();
	bUsed = false;
	if ((iRight != 0) && (sMaximum.x > 0))
	{
		sPosition.x += iRight * miWheelStep;
		bUsed = true;
	}
	if ((iDown != 0) && (sMaximum.y > 0))
	{
		sPosition.y += iDown * miWheelStep;
		bUsed = true;
	}

	if (bUsed)
	{
		SetScrollPosition(sPosition.x, sPosition.y);
	}
	return bUsed;
}


//////////////////////////////////////////////////////////////////////////
//
// Scrolls as little as shows pcRect (in the window's space), or its top
// left if it is bigger than the view.  The rect is measured from the
// content, not the view, so asking again before the scroll pane is laid
// out again doesn't scroll further.  The position isn't limited to the
// content's last size, the content may have grown; it is when laid out.
// Scroll panes this is in are then asked to show what is left of it.
//
//////////////////////////////////////////////////////////////////////////
void CScrollPane::ScrollToShow(CInt32Rect* pcRect)
{
	SInt32Vec2	sScroll;
	CInt32Rect	cShown;
	int32		iLeft;
	int32		iTop;

	if (mpContent.IsNull())
	{
		CContainer::ScrollToShow(pcRect);
		return;
	}

	//Where the rect is in the content, measured from the content's top left as if it weren't scrolled.
	iLeft = pcRect->GetLeft() - mcActualBounds.GetLeft() + msLaidOutScroll.x;
	iTop = pcRect->GetTop() - mcActualBounds.GetTop() + msLaidOutScroll.y;
	sScroll = msScrollPosition;

	if (meHorizontalPolicy != SPP_Never)
	{
		if (iLeft + pcRect->GetWidth() > sScroll.x + mcActualBounds.GetWidth())
		{
			sScroll.x = iLeft + pcRect->GetWidth() - mcActualBounds.GetWidth();
		}
		if (iLeft < sScroll.x)
		{
			sScroll.x = iLeft;
		}
	}
	if (meVerticalPolicy != SPP_Never)
	{
		if (iTop + pcRect->GetHeight() > sScroll.y + mcActualBounds.GetHeight())
		{
			sScroll.y = iTop + pcRect->GetHeight() - mcActualBounds.GetHeight();
		}
		if (iTop < sScroll.y)
		{
			sScroll.y = iTop;
		}
	}
	if (sScroll.x < 0)
	{
		sScroll.x = 0;
	}
	if (sScroll.y < 0)
	{
		sScroll.y = 0;
	}

	//The content moves when the pane is next laid out: now, if it is being (another pass), or before the next paint
	//(CWindow::LayoutAgain asks for either).  Whatever asked may keep the layout, as a key that moves a text's caret
	//does, so the pane asks itself.
	if ((sScroll.x != msScrollPosition.x) || (sScroll.y != msScrollPosition.y))
	{
		msScrollPosition = sScroll;
		mpWindow->LayoutAgain();
	}

	//The rect where it will be once the content has moved, cut to the view.
	cShown.Init(pcRect);
	cShown.SetPos(mcActualBounds.GetLeft() + iLeft - sScroll.x, mcActualBounds.GetTop() + iTop - sScroll.y);
	cShown.ClipTo(&mcActualBounds);
	if (cShown.IsValid())
	{
		CContainer::ScrollToShow(&cShown);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The view is the whole scroll pane.
//
//////////////////////////////////////////////////////////////////////////
bool CScrollPane::GetScrollView(CInt32Rect* pcDest)
{
	pcDest->Init(&mcActualBounds);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The content is only drawn inside the scroll pane, even if clipping has
// been turned off.
//
//////////////////////////////////////////////////////////////////////////
bool CScrollPane::ClipsChildren(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScrollBar> CScrollPane::GetScrollBar(EScrollBarOrientation eOrientation)
{
	if (eOrientation == SBO_Horizontal)
	{
		return mpHorizontal;
	}
	return mpVertical;
}


//////////////////////////////////////////////////////////////////////////
//
// Add a function to scroll something with the scroll pane, as
// pPane->GetScrollEvent()->Add(this, &CDiffView::Scrolled).
//
//////////////////////////////////////////////////////////////////////////
CScrollEvent* CScrollPane::GetScrollEvent(void)
{
	return &mcScrolled;
}


Ptr<CComponent> CScrollPane::GetContent(void) const { return mpContent; }
void CScrollPane::SetWheelStep(int32 iWheelStep) { miWheelStep = iWheelStep; }
void CScrollPane::SetBesideBar(bool bBesideBar) { mbBesideBar = bBesideBar; InvalidateLayout(); }
bool CScrollPane::IsBesideBar(void) const { return mbBesideBar; }
int32 CScrollPane::GetWheelStep(void) const { return miWheelStep; }
SInt32Vec2 CScrollPane::GetContentSize(void) const { return msContentSize; }

