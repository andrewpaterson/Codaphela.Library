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
#include "Canvas.h"
#include "BarContainer.h"


//////////////////////////////////////////////////////////////////////////
//
// An empty bar: iThickness across (a grid has no size of its own), as
// long as it is laid out.  iEndGap pixels stay after the last component
// appended once there is a stretch.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::Init(Ptr<CWindow> pWindow, bool bVertical, int32 iThickness, int32 iEndGap)
{
	PreInit();

	CGridContainer::Init(pWindow);
	mbVertical = bVertical;
	mbStretched = false;
	miNextCell = 0;
	miEndGap = iEndGap;
	maItems.Init();
	mpStretch = NULL;
	mpOverflow = NULL;
	muiShown = 0;
	SetAlignment(CSH_Stretch, CSV_Stretch);
	SetDesiredSize(bVertical ? iThickness : -1, bVertical ? -1 : iThickness);
	OTMallocHeld<CFillContainer>(mpEnd, pWindow);
	mpEnd->SetDesiredSize(bVertical ? 1 : iEndGap, bVertical ? iEndGap : 1);
	PlaceEnd();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::Class(void)
{
	CGridContainer::Class();
	M_Pointer(mpEnd);
	U_Int32(miNextCell);
	U_Int32(miEndGap);
	U_Bool(mbVertical);
	U_Bool(mbStretched);
	M_Embedded(maItems);
	M_Pointer(mpStretch);
	M_Pointer(mpOverflow);
	U_Size(muiShown);
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent goes after the last, at its own size, centred across the
// bar unless it is aligned otherwise.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::Append(Ptr<CComponent> pComponent)
{
	if (muiShown < maItems.NumElements())
	{
		//Off the bar, after those that didn't fit, until it is laid out again.
		maItems.Add(pComponent);
		LayoutChanged();
		return;
	}
	maItems.Add(pComponent);
	muiShown++;
	AddAt(pComponent, miNextCell, 0);
	miNextCell++;
	PlaceEnd();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::AddGap(int32 iPixels)
{
	Ptr<CFillContainer>	pGap;

	pGap = OTMalloc<CFillContainer>(mpWindow);
	pGap->SetDesiredSize(mbVertical ? 1 : iPixels, mbVertical ? iPixels : 1);
	Append(pGap);
}


//////////////////////////////////////////////////////////////////////////
//
// The space left over goes here: what is appended after it goes to the
// bar's far end.  A bar has one stretch at most; another is ignored.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::AddStretch(void)
{
	if (!mbStretched)
	{
		AppendStretch(OTMalloc<CFillContainer>(mpWindow));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent is the stretch: it takes the space left over.  False if the
// bar has one already.
//
//////////////////////////////////////////////////////////////////////////
bool CBarContainer::AppendStretch(Ptr<CComponent> pComponent)
{
	if (mbStretched)
	{
		return false;
	}
	mbStretched = true;
	mpStretch = pComponent;
	if (muiShown < maItems.NumElements())
	{
		maItems.Add(pComponent);
		LayoutChanged();
		return true;
	}
	maItems.Add(pComponent);
	muiShown++;
	AddAt(pComponent, miNextCell, 1);
	miNextCell++;
	PlaceEnd();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A line iLength across the bar, centred in iSpace along it.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::AppendLine(int32 iSpace, int32 iLength, ARGB32 sColour)
{
	Ptr<CFillContainer>	pSpace;
	Ptr<CCanvas>		pLine;

	pLine = OTMalloc<CCanvas>(mpWindow, OTMalloc<CClearCanvasDraw>(sColour));
	pLine->SetDesiredSize(mbVertical ? iLength : 1, mbVertical ? 1 : iLength);
	pLine->SetAlignment(CSH_Center, CSV_Center);
	pSpace = OTMalloc<CFillContainer>(mpWindow);
	pSpace->SetDesiredSize(mbVertical ? iLength : iSpace, mbVertical ? iSpace : iLength);
	pSpace->AddComponent(pLine);
	Append(pSpace);
}


//////////////////////////////////////////////////////////////////////////
//
// The end goes after the last component: taking the space left over
// until there is a stretch, then only the end gap.  Moved there, not
// taken out and added again.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::PlaceEnd(void)
{
	int		iLengthWeight;

	iLengthWeight = mbStretched ? 0 : 1;
	if (mpEnd->GetParent().IsNull())
	{
		AddAt(mpEnd, miNextCell, iLengthWeight);
	}
	else if (mbVertical)
	{
		MoveComponent(mpEnd, 0, miNextCell, 1, 1, 1, iLengthWeight);
	}
	else
	{
		MoveComponent(mpEnd, miNextCell, 0, 1, 1, iLengthWeight, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent in the bar's iCell, filling it across the bar, with
// iLengthWeight of the space left over along it.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::AddAt(Ptr<CComponent> pComponent, int32 iCell, int iLengthWeight)
{
	if (mbVertical)
	{
		AddComponent(pComponent, 0, iCell, 1, 1, 1, iLengthWeight);
	}
	else
	{
		AddComponent(pComponent, iCell, 0, 1, 1, iLengthWeight, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pOverflow goes after the items that fit when they don't all fit; NULL
// puts every item back on the bar.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::SetOverflow(Ptr<CComponent> pOverflow)
{
	mpOverflow = pOverflow;
	PlaceItems(maItems.NumElements());
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// The first uiShown items in their cells, then the overflow component if
// not all of them are shown, then the end: the stretch's space left over
// is the end's when the stretch is off the bar.  Only the items that come
// or go are added or removed: one that stays keeps the focus if it has
// it (all of them taken off and put back, a toolbar's focussed button
// lost the focus as its tool window was first laid out).
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::PlaceItems(size uiShown)
{
	size	i;
	int32	iCell;
	bool	bStretchShown;

	RemoveComponent(mpEnd);
	if (mpOverflow.IsNotNull())
	{
		RemoveComponent(mpOverflow);
	}
	for (i = uiShown; i < muiShown; i++)
	{
		RemoveComponent(maItems.Get(i));
	}
	for (i = muiShown; i < uiShown; i++)
	{
		AddAt(maItems.Get(i), (int32)i, (maItems.Get(i) == mpStretch) ? 1 : 0);
	}
	bStretchShown = false;
	for (i = 0; i < uiShown; i++)
	{
		if (maItems.Get(i) == mpStretch)
		{
			bStretchShown = true;
		}
	}
	iCell = (int32)uiShown;
	if ((uiShown < maItems.NumElements()) && mpOverflow.IsNotNull())
	{
		AddAt(mpOverflow, iCell, 0);
		iCell++;
	}
	AddAt(mpEnd, iCell, bStretchShown ? 0 : 1);
	muiShown = uiShown;
	miNextCell = (int32)uiShown;
}


//////////////////////////////////////////////////////////////////////////
//
// pComponent's length along the bar, nothing for one that has none.
//
//////////////////////////////////////////////////////////////////////////
int32 CBarContainer::GetLength(Ptr<CComponent> pComponent)
{
	SInt32Vec2	sSize;
	int32		iLength;

	sSize = GetMeasuredSize(pComponent);
	iLength = mbVertical ? sSize.y : sSize.x;
	return (iLength < 0) ? 0 : iLength;
}


//////////////////////////////////////////////////////////////////////////
//
// How long the bar must be for every item and the end gap to fit.  The
// stretch needs nothing.  A bar with an overflow component asks for less
// (SetRequiredSize), so what shows it in an unweighted cell gives it this
// as its desired size.
//
//////////////////////////////////////////////////////////////////////////
int32 CBarContainer::GetFullLength(void)
{
	size	i;
	int32	iUsed;

	iUsed = miEndGap;
	for (i = 0; i < maItems.NumElements(); i++)
	{
		if (maItems.Get(i) != mpStretch)
		{
			iUsed += GetLength(maItems.Get(i));
		}
	}
	return iUsed;
}


//////////////////////////////////////////////////////////////////////////
//
// How many items, from the first, go on a bar iLength long: every one if
// they and the end gap fit, else those that fit with the overflow
// component and the end gap.  The stretch needs nothing.
//
//////////////////////////////////////////////////////////////////////////
size CBarContainer::CountFitting(int32 iLength)
{
	size	i;
	int32	iUsed;
	int32	iAvailable;
	size	uiShown;

	if (GetFullLength() <= iLength)
	{
		return maItems.NumElements();
	}

	iAvailable = iLength - miEndGap - GetLength(mpOverflow);
	iUsed = 0;
	uiShown = 0;
	for (i = 0; i < maItems.NumElements(); i++)
	{
		if (maItems.Get(i) != mpStretch)
		{
			iUsed += GetLength(maItems.Get(i));
		}
		if (iUsed > iAvailable)
		{
			break;
		}
		uiShown++;
	}
	return uiShown;
}


//////////////////////////////////////////////////////////////////////////
//
// With an overflow component a bar needs only it and the end gap along
// itself, so what it is in can make it shorter than its items.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::SetRequiredSize(void)
{
	CGridContainer::SetRequiredSize();
	if (mpOverflow.IsNotNull())
	{
		if (mbVertical)
		{
			msRequiredSize.y = GetLength(mpOverflow) + miEndGap;
		}
		else
		{
			msRequiredSize.x = GetLength(mpOverflow) + miEndGap;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With an overflow component, only the items that fit go on the bar.  Laid
// out with no length (a pane not shown yet) the items stay as they are.
//
//////////////////////////////////////////////////////////////////////////
void CBarContainer::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	int32	iLength;
	size	uiShown;

	iLength = mbVertical ? sAreaSize.y : sAreaSize.x;
	if (mpOverflow.IsNotNull() && (iLength > 0))
	{
		uiShown = CountFitting(iLength);
		if (uiShown != muiShown)
		{
			PlaceItems(uiShown);
		}
	}
	CGridContainer::Layout(sPosition, sAreaSize);
}


Ptr<CComponent> CBarContainer::GetOverflow(void) const { return mpOverflow; }
size CBarContainer::NumItems(void) { return maItems.NumElements(); }
Ptr<CComponent> CBarContainer::GetItem(size uiIndex) { return maItems.Get(uiIndex); }
size CBarContainer::NumShown(void) const { return muiShown; }
bool CBarContainer::IsOverflowing(void) { return muiShown < maItems.NumElements(); }
bool CBarContainer::IsVertical(void) const { return mbVertical; }
bool CBarContainer::IsStretched(void) const { return mbStretched; }

