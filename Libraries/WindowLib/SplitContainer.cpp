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
#include "ClearCanvasDraw.h"
#include "SplitContainer.h"


//////////////////////////////////////////////////////////////////////////
//
// The sash is the theme's dock sash: its size and its colour.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, bool bHorizontal)
{
	PreInit();

	CContainer::Init(pWindow);
	mbHorizontal = bHorizontal;
	mbFirstShown = true;
	mbSecondShown = true;
	miShare = SPLIT_CONTAINER_WHOLE / 2;
	miSashSize = pTheme->GetMetric(TM_SplitSashSize);
	miFirstSize = 0;
	miAlong = 0;
	mcShareChanged.Init();
	OTMallocHeld<CSash>(mpSash, pWindow, bHorizontal, pTheme->GetColour(TC_SplitSash));
	mpSash->GetMovedEvent()->Add(this, &CSplitContainer::SashDragged);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::Class(void)
{
	CContainer::Class();

	M_Pointer(mpFirst);
	M_Pointer(mpSecond);
	M_Pointer(mpSash);
	U_Bool(mbHorizontal);
	U_Bool(mbFirstShown);
	U_Bool(mbSecondShown);
	U_Int32(miShare);
	U_Int32(miSashSize);
	U_Int32(miFirstSize);
	U_Int32(miAlong);
	U_Unknown(CComponentEvent<CSplitContainer>, mcShareChanged);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::Free(void)
{
	mpSash->GetMovedEvent()->Remove(this);
	mcShareChanged.Kill();
	CContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The first (left or top) and second components, in place of any it had.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SetComponents(Ptr<CComponent> pFirst, Ptr<CComponent> pSecond)
{
	RemoveAllComponents();
	mpFirst = pFirst;
	mpSecond = pSecond;
	CContainer::AddComponent(mpFirst);
	CContainer::AddComponent(mpSash);
	CContainer::AddComponent(mpSecond);
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CSplitContainer::AddComponent(Ptr<CComponent> pComponent)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One hidden isn't drawn or laid out and the other has all the room.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SetShown(bool bFirst, bool bSecond)
{
	if ((mbFirstShown != bFirst) || (mbSecondShown != bSecond))
	{
		mbFirstShown = bFirst;
		mbSecondShown = bSecond;
		InvalidateLayout();
	}
}


void CSplitContainer::SetSecondShown(bool bShown) { SetShown(mbFirstShown, bShown); }


//////////////////////////////////////////////////////////////////////////
//
// The first's share of the room, out of SPLIT_CONTAINER_WHOLE.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SetShare(int32 iShare)
{
	if (iShare < 0)
	{
		iShare = 0;
	}
	if (iShare > SPLIT_CONTAINER_WHOLE)
	{
		iShare = SPLIT_CONTAINER_WHOLE;
	}
	if (miShare != iShare)
	{
		miShare = iShare;
		InvalidateLayout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How the sash looks, and how much of the room it takes.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SetSash(ARGB32 sColour, int32 iSize)
{
	mpSash->SetCanvasDraw(OTMalloc<CClearCanvasDraw>(sColour));
	mpSash->Invalidate();
	miSashSize = iSize;
	InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// The sash's moved event.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SashDragged(CSash* pcSash, int32 iDelta)
{
	SashMoved(iDelta);
}


//////////////////////////////////////////////////////////////////////////
//
// The sash was dragged iDelta along the split: the first is that much
// bigger, within what both sides must keep, and the share is what it now
// has of the room.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SashMoved(int32 iDelta)
{
	int32	iRoom;
	int32	iSize;
	int32	iMinimum;

	iRoom = miAlong - miSashSize;
	if (!IsSplit() || (iRoom <= 0))
	{
		return;
	}
	iMinimum = (iRoom >= 2 * SPLIT_CONTAINER_MINIMUM) ? SPLIT_CONTAINER_MINIMUM : iRoom / 2;
	iSize = miFirstSize + iDelta;
	if (iSize < iMinimum)
	{
		iSize = iMinimum;
	}
	if (iSize > iRoom - iMinimum)
	{
		iSize = iRoom - iMinimum;
	}
	if (iSize != miFirstSize)
	{
		miShare = (int32)(((int64)iSize * SPLIT_CONTAINER_WHOLE + iRoom / 2) / iRoom);
		miFirstSize = iSize;
		InvalidateLayout();
		mcShareChanged.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How much of iAlong the first has: its share of what the sash leaves,
// neither side less than the minimum while there is room.  All of it, or
// none, with only one side shown.
//
//////////////////////////////////////////////////////////////////////////
int32 CSplitContainer::WorkOutFirstSize(int32 iAlong)
{
	int32	iRoom;
	int32	iSize;
	int32	iMinimum;

	if (!IsSplit())
	{
		return mbFirstShown ? iAlong : 0;
	}
	iRoom = iAlong - miSashSize;
	if (iRoom <= 0)
	{
		return 0;
	}
	iMinimum = (iRoom >= 2 * SPLIT_CONTAINER_MINIMUM) ? SPLIT_CONTAINER_MINIMUM : iRoom / 2;
	iSize = (int32)(((int64)iRoom * miShare) / SPLIT_CONTAINER_WHOLE);
	if (iSize < iMinimum)
	{
		iSize = iMinimum;
	}
	if (iSize > iRoom - iMinimum)
	{
		iSize = iRoom - iMinimum;
	}
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
// Each side's minimum and the sash along the split; nothing across it.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::SetRequiredSize(void)
{
	SInt32Vec2	sSize;
	int32		iAlong;

	iAlong = IsSplit() ? 2 * SPLIT_CONTAINER_MINIMUM + miSashSize : SPLIT_CONTAINER_MINIMUM;
	sSize.Init(mbHorizontal ? iAlong : 0, mbHorizontal ? 0 : iAlong);
	AddInsets(&sSize);
	msRequiredSize = sSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2	sOrigin;
	SInt32Vec2	sArea;
	int32		iSash;
	int32		iSecond;

	sOrigin = sPosition;
	sArea = sAreaSize;
	InsetArea(&sOrigin, &sArea);
	SetContainerBounds(sOrigin, sArea);

	miAlong = mbHorizontal ? sArea.x : sArea.y;
	miFirstSize = WorkOutFirstSize(miAlong);
	iSash = IsSplit() ? miSashSize : 0;
	iSecond = miAlong - miFirstSize - iSash;
	if (iSecond < 0)
	{
		iSecond = 0;
	}

	//One that's hidden is nowhere for the pointer to find.
	LayoutSide(mpFirst, mbFirstShown, sOrigin, sArea, 0, miFirstSize);
	LayoutSide(mpSash, IsSplit(), sOrigin, sArea, miFirstSize, miSashSize);
	LayoutSide(mpSecond, mbSecondShown, sOrigin, sArea, miFirstSize + iSash, iSecond);
	SetActualBounds(sPosition, sAreaSize);
}


//////////////////////////////////////////////////////////////////////////
//
// pSide, which may be NULL, is laid out from iFrom along the split for
// iLength, or with no size if it's hidden.
//
//////////////////////////////////////////////////////////////////////////
void CSplitContainer::LayoutSide(Ptr<CComponent> pSide, bool bShown, SInt32Vec2 sOrigin, SInt32Vec2 sArea, int32 iFrom, int32 iLength)
{
	if (pSide.IsNull())
	{
		return;
	}
	if (!bShown)
	{
		sArea.Init(0, 0);
	}
	else if (mbHorizontal)
	{
		sOrigin.x += iFrom;
		sArea.x = iLength;
	}
	else
	{
		sOrigin.y += iFrom;
		sArea.y = iLength;
	}
	pSide->Layout(sOrigin, sArea);
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden one, and the sash with it, aren't drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CSplitContainer::IsChildDrawn(CComponent* pcChild)
{
	if (pcChild == &mpFirst)
	{
		return mbFirstShown;
	}
	return (pcChild == &mpSecond) ? mbSecondShown : IsSplit();
}


bool CSplitContainer::IsSplit(void) const { return mbFirstShown && mbSecondShown; }


Ptr<CComponent> CSplitContainer::GetFirst(void) const { return mpFirst; }
Ptr<CComponent> CSplitContainer::GetSecond(void) const { return mpSecond; }
Ptr<CSash> CSplitContainer::GetSash(void) const { return mpSash; }
bool CSplitContainer::IsHorizontal(void) const { return mbHorizontal; }
bool CSplitContainer::IsFirstShown(void) const { return mbFirstShown; }
bool CSplitContainer::IsSecondShown(void) const { return mbSecondShown; }
int32 CSplitContainer::GetShare(void) const { return miShare; }
int32 CSplitContainer::GetFirstSize(void) const { return miFirstSize; }
CComponentEvent<CSplitContainer>* CSplitContainer::GetShareEvent(void) { return &mcShareChanged; }

