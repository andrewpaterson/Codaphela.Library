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
#include "DockManager.h"
#include "DockGroup.h"
#include "DockPane.h"
#include "DockSplit.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::Init(Ptr<CWindow> pWindow, Ptr<CDockManager> pManager, bool bHorizontal, ARGB32 sSashColour)
{
	PreInit();

	CDockNode::Init(pWindow, pManager);
	mbHorizontal = bHorizontal;
	maNodes.Init();
	maSashes.Init();
	maiSizes.Init();
	msSashColour = sSashColour;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::Class(void)
{
	CDockNode::Class();

	U_Bool(mbHorizontal);
	M_Embedded(maNodes);
	M_Embedded(maSashes);
	U_Unknown(CArrayInt, maiSizes);
	U_Data(ARGB32, msSashColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::Free(void)
{
	size	i;

	for (i = 0; i < maSashes.NumElements(); i++)
	{
		maSashes.Get(i)->GetMovedEvent()->Remove(this);
		maSashes.Get(i)->GetReleasedEvent()->Remove(this);
	}
	maiSizes.Kill();
	CDockNode::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EDockNodeKind CDockSplit::GetKind(void)
{
	return DNK_Split;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDockSplit::ContainsDocumentWell(void)
{
	size	i;

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		if (maNodes.Get(i)->ContainsDocumentWell())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every node's panes in order.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::GetPanes(CArray<CDockPane>* paPanes)
{
	size	i;

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		maNodes.Get(i)->GetPanes(paPanes);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockGroup> CDockSplit::FindGroupAt(int x, int y)
{
	size			i;
	Ptr<CDockNode>	pNode;

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		pNode = maNodes.Get(i);
		if (pNode->IsPointIn(x, y))
		{
			return pNode->FindGroupAt(x, y);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockGroup> CDockSplit::GetFirstGroup(void)
{
	size			i;
	Ptr<CDockGroup>	pGroup;

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		pGroup = maNodes.Get(i)->GetFirstGroup();
		if (pGroup.IsNotNull())
		{
			return pGroup;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The node goes before the node at uiIndex, or after the others.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::InsertNode(Ptr<CDockNode> pNode, size uiIndex)
{
	if (uiIndex > maNodes.NumElements())
	{
		uiIndex = maNodes.NumElements();
	}
	maNodes.Insert(uiIndex, pNode);
	PlaceChildren();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::AddNode(Ptr<CDockNode> pNode)
{
	InsertNode(pNode, maNodes.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Returns false if the node isn't in the split.
//
//////////////////////////////////////////////////////////////////////////
bool CDockSplit::RemoveNode(Ptr<CDockNode> pNode)
{
	size	uiIndex;

	uiIndex = IndexOf(pNode);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	maNodes.RemoveAt(uiIndex);
	PlaceChildren();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pNew takes pOld's place and its dock size.
//
//////////////////////////////////////////////////////////////////////////
bool CDockSplit::ReplaceNode(Ptr<CDockNode> pOld, Ptr<CDockNode> pNew)
{
	size	uiIndex;

	uiIndex = IndexOf(pOld);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}
	pNew->SetDockSize(pOld->GetDockSize());
	maNodes.RemoveAt(uiIndex);
	maNodes.Insert(uiIndex, pNew);
	PlaceChildren();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes and a sash between each pair become the split's children, in
// order.  Sashes are kept and reused.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::PlaceChildren(void)
{
	size			i;
	Ptr<CSash>		pSash;
	Ptr<CWindow>	pWindow;

	RemoveAllComponents();
	while (maSashes.NumElements() + 1 < maNodes.NumElements())
	{
		pSash = OTMalloc<CSash>(mpWindow, mbHorizontal, msSashColour);
		pSash->GetMovedEvent()->Add(this, &CDockSplit::SashMoved);
		pSash->GetReleasedEvent()->Add(this, &CDockSplit::SashReleased);
		maSashes.Add(pSash);
	}
	while ((maSashes.NumElements() > 0) && (maSashes.NumElements() + 1 > maNodes.NumElements()))
	{
		maSashes.RemoveAt(maSashes.NumElements() - 1);
	}
	for (i = 0; i < maNodes.NumElements(); i++)
	{
		if (i > 0)
		{
			AddComponent(maSashes.Get(i - 1));
		}
		AddComponent(maNodes.Get(i));
	}
	LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDockSplit::IndexOf(Ptr<CDockNode> pNode)
{
	size	i;

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		if (maNodes.Get(i) == pNode)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CDockSplit::GetAlong(SInt32Vec2 sSize)
{
	return mbHorizontal ? sSize.x : sSize.y;
}


//////////////////////////////////////////////////////////////////////////
//
// Each node needs at least the minimum along the split, and the most any
// node needs across it.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::SetRequiredSize(void)
{
	int32	iAlong;

	iAlong = (int32)maNodes.NumElements() * DOCK_MINIMUM_SIZE;
	if (maNodes.NumElements() > 1)
	{
		iAlong += (int32)(maNodes.NumElements() - 1) * mpManager->GetMetric(TM_DockSashSize);
	}
	if (mbHorizontal)
	{
		msRequiredSize.Init(iAlong, DOCK_MINIMUM_SIZE);
	}
	else
	{
		msRequiredSize.Init(DOCK_MINIMUM_SIZE, iAlong);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each node's size along the split from iAvailable, the space less the
// sashes.  The node with the document well takes what the others leave;
// without it every node is scaled by its dock size.  Nodes are kept to the
// minimum while there is room, the others giving way.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::WorkOutSizes(int32 iAvailable, CArrayInt* paiSizes)
{
	size	uiFill;

	paiSizes->Kill();
	paiSizes->Init();
	if (maNodes.NumElements() == 0)
	{
		return;
	}
	if (iAvailable < 0)
	{
		iAvailable = 0;
	}
	uiFill = StartSizes(iAvailable, paiSizes);
	if (uiFill != ARRAY_ELEMENT_NOT_FOUND)
	{
		FillSize(iAvailable, uiFill, paiSizes);
	}
	else
	{
		ScaleSizes(iAvailable, paiSizes);
	}
	KeepMinimums(paiSizes);
}


//////////////////////////////////////////////////////////////////////////
//
// Each node's dock size, or a share for a node without one
// (ShareOfUnsized).  Returns the index of the node with the document well,
// if any.
//
//////////////////////////////////////////////////////////////////////////
size CDockSplit::StartSizes(int32 iAvailable, CArrayInt* paiSizes)
{
	size	i;
	size	uiFill;
	int32	iSize;
	int32	iShare;

	iShare = ShareOfUnsized(iAvailable);
	uiFill = ARRAY_ELEMENT_NOT_FOUND;
	for (i = 0; i < maNodes.NumElements(); i++)
	{
		iSize = maNodes.Get(i)->GetDockSize();
		paiSizes->Add((iSize > 0) ? iSize : iShare);
		if ((uiFill == ARRAY_ELEMENT_NOT_FOUND) && maNodes.Get(i)->ContainsDocumentWell())
		{
			uiFill = i;
		}
	}
	return uiFill;
}


//////////////////////////////////////////////////////////////////////////
//
// What each node without a dock size (one split before it was ever laid
// out) has: what those with one leave, shared evenly, so that they are the
// size that was asked for.  If they leave too little, or the document well
// takes it, an even share of the whole.
//
//////////////////////////////////////////////////////////////////////////
int32 CDockSplit::ShareOfUnsized(int32 iAvailable)
{
	size	i;
	int32	iLeft;
	int32	iNumUnsized;

	iLeft = iAvailable;
	iNumUnsized = 0;
	for (i = 0; i < maNodes.NumElements(); i++)
	{
		iLeft -= maNodes.Get(i)->GetDockSize();
		iNumUnsized += (maNodes.Get(i)->GetDockSize() > 0) ? 0 : 1;
	}
	if ((iNumUnsized == 0) || ContainsDocumentWell() || (iLeft < iNumUnsized * DOCK_MINIMUM_SIZE))
	{
		return iAvailable / (int32)maNodes.NumElements();
	}
	return iLeft / iNumUnsized;
}


//////////////////////////////////////////////////////////////////////////
//
// The node at uiFill takes what the others leave.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::FillSize(int32 iAvailable, size uiFill, CArrayInt* paiSizes)
{
	size	i;
	int32	iOthers;

	iOthers = 0;
	for (i = 0; i < paiSizes->NumElements(); i++)
	{
		if (i != uiFill)
		{
			iOthers += paiSizes->GetValue(i);
		}
	}
	paiSizes->SetValue(uiFill, iAvailable - iOthers);
}


//////////////////////////////////////////////////////////////////////////
//
// Every node is scaled by its size to fill iAvailable; the last takes
// what rounding leaves.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::ScaleSizes(int32 iAvailable, CArrayInt* paiSizes)
{
	size	i;
	size	uiNumNodes;
	int32	iTotal;
	int32	iUsed;
	int64	iScaled;

	uiNumNodes = paiSizes->NumElements();
	iTotal = 0;
	for (i = 0; i < uiNumNodes; i++)
	{
		iTotal += paiSizes->GetValue(i);
	}
	if (iTotal <= 0)
	{
		return;
	}
	iUsed = 0;
	for (i = 0; i < uiNumNodes; i++)
	{
		if (i + 1 == uiNumNodes)
		{
			paiSizes->SetValue(i, iAvailable - iUsed);
		}
		else
		{
			iScaled = ((int64)paiSizes->GetValue(i) * iAvailable) / iTotal;
			paiSizes->SetValue(i, (int32)iScaled);
			iUsed += (int32)iScaled;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nodes under the minimum take from the largest others while they can.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::KeepMinimums(CArrayInt* paiSizes)
{
	size	i;
	size	uiLargest;
	int32	iNeeded;
	int32	iSpare;

	for (i = 0; i < paiSizes->NumElements(); i++)
	{
		iNeeded = DOCK_MINIMUM_SIZE - paiSizes->GetValue(i);
		while (iNeeded > 0)
		{
			uiLargest = FindLargestOther(paiSizes, i);
			if (uiLargest == ARRAY_ELEMENT_NOT_FOUND)
			{
				break;
			}
			iSpare = paiSizes->GetValue(uiLargest) - DOCK_MINIMUM_SIZE;
			if (iSpare > iNeeded)
			{
				iSpare = iNeeded;
			}
			paiSizes->SetValue(uiLargest, paiSizes->GetValue(uiLargest) - iSpare);
			paiSizes->SetValue(i, paiSizes->GetValue(i) + iSpare);
			iNeeded -= iSpare;
		}
		if (paiSizes->GetValue(i) < 0)
		{
			paiSizes->SetValue(i, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The largest node other than uiExcept that is over the minimum,
// ARRAY_ELEMENT_NOT_FOUND if none is.
//
//////////////////////////////////////////////////////////////////////////
size CDockSplit::FindLargestOther(CArrayInt* paiSizes, size uiExcept)
{
	size	i;
	size	uiLargest;
	int32	iLargest;

	uiLargest = ARRAY_ELEMENT_NOT_FOUND;
	iLargest = DOCK_MINIMUM_SIZE;
	for (i = 0; i < paiSizes->NumElements(); i++)
	{
		if ((i != uiExcept) && (paiSizes->GetValue(i) > iLargest))
		{
			iLargest = paiSizes->GetValue(i);
			uiLargest = i;
		}
	}
	return uiLargest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	size			i;
	int32			iAvailable;
	int32			iAlong;
	int32			iSize;

	SetActualBounds(sPosition, sAreaSize);
	SetContainerBounds(sPosition, sAreaSize);

	iAvailable = GetAlong(sAreaSize);
	if (maNodes.NumElements() > 1)
	{
		iAvailable -= (int32)(maNodes.NumElements() - 1) * mpManager->GetMetric(TM_DockSashSize);
	}
	WorkOutSizes(iAvailable, &maiSizes);

	iAlong = 0;
	for (i = 0; i < maNodes.NumElements(); i++)
	{
		if (i > 0)
		{
			LayoutAlong(maSashes.Get(i - 1), sPosition, sAreaSize, iAlong, mpManager->GetMetric(TM_DockSashSize));
			iAlong += mpManager->GetMetric(TM_DockSashSize);
		}
		iSize = maiSizes.GetValue(i);
		LayoutAlong(maNodes.Get(i), sPosition, sAreaSize, iAlong, iSize);
		iAlong += iSize;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Lays a node or sash out iAlong pixels into the split, iSize along
// and the split's full size across.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::LayoutAlong(Ptr<CComponent> pComponent, SInt32Vec2 sPosition, SInt32Vec2 sAreaSize, int32 iAlong, int32 iSize)
{
	if (mbHorizontal)
	{
		pComponent->Layout(SInt32Vec2(sPosition.x + iAlong, sPosition.y), SInt32Vec2(iSize, sAreaSize.y));
	}
	else
	{
		pComponent->Layout(SInt32Vec2(sPosition.x, sPosition.y + iAlong), SInt32Vec2(sAreaSize.x, iSize));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The keys go back to the active pane once a sash has been dragged.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::SashReleased(CSash* pcSash)
{
	if (mpManager.IsNotNull())
	{
		mpManager->RestoreFocus(mpWindow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The sash's nodes on each side take their sizes from the last layout,
// iDelta moving from one to the other but neither going under the
// minimum.  Every node's dock size becomes its laid out size so the
// others don't move.
//
//////////////////////////////////////////////////////////////////////////
void CDockSplit::SashMoved(CSash* pcSash, int32 iDelta)
{
	size	uiSash;
	size	i;
	int32	iBefore;
	int32	iAfter;

	for (uiSash = 0; uiSash < maSashes.NumElements(); uiSash++)
	{
		if (&maSashes.Get(uiSash) == pcSash)
		{
			break;
		}
	}
	if ((uiSash >= maSashes.NumElements()) || (maiSizes.NumElements() != maNodes.NumElements()))
	{
		return;
	}

	iBefore = maiSizes.GetValue(uiSash);
	iAfter = maiSizes.GetValue(uiSash + 1);
	if (iBefore + iDelta < DOCK_MINIMUM_SIZE)
	{
		iDelta = DOCK_MINIMUM_SIZE - iBefore;
	}
	if (iAfter - iDelta < DOCK_MINIMUM_SIZE)
	{
		iDelta = iAfter - DOCK_MINIMUM_SIZE;
	}
	if ((iBefore + iDelta < DOCK_MINIMUM_SIZE) || (iAfter - iDelta < DOCK_MINIMUM_SIZE))
	{
		return;
	}

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		maNodes.Get(i)->SetDockSize(maiSizes.GetValue(i));
	}
	maNodes.Get(uiSash)->SetDockSize(iBefore + iDelta);
	maNodes.Get(uiSash + 1)->SetDockSize(iAfter - iDelta);
	maiSizes.SetValue(uiSash, iBefore + iDelta);
	maiSizes.SetValue(uiSash + 1, iAfter - iDelta);
	LayoutChanged();
	mpManager->LayoutChanged();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size				CDockSplit::NumNodes(void) { return maNodes.NumElements(); }
Ptr<CDockNode>		CDockSplit::GetNode(size uiIndex) { return maNodes.Get(uiIndex); }
bool				CDockSplit::IsHorizontal(void) const { return mbHorizontal; }
Ptr<CSash>			CDockSplit::GetSash(size uiIndex) { return maSashes.Get(uiIndex); }
int32				CDockSplit::GetNodeSize(size uiIndex) { return (uiIndex < maiSizes.NumElements()) ? maiSizes.GetValue(uiIndex) : 0; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDockSplit::CountPanes(void)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < maNodes.NumElements(); i++)
	{
		uiCount += maNodes.Get(i)->CountPanes();
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The pane at uiIndex counting through the nodes in order.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CDockSplit::GetTreePane(size uiIndex)
{
	size			i;
	size			uiCount;
	Ptr<CDockNode>	pNode;

	for (i = 0; i < maNodes.NumElements(); i++)
	{
		pNode = maNodes.Get(i);
		uiCount = pNode->CountPanes();
		if (uiIndex < uiCount)
		{
			return pNode->GetTreePane(uiIndex);
		}
		uiIndex -= uiCount;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Something docked on eSide of a node in the split would be next to it
// in the split: left and right in a horizontal split, top and bottom in a
// vertical one.
//
//////////////////////////////////////////////////////////////////////////
bool CDockSplit::IsAlong(EDockSide eSide)
{
	return mbHorizontal == IsHorizontalDockSide(eSide);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDockSplit::IsSameDirection(Ptr<CDockSplit> pOther)
{
	return pOther.IsNotNull() && (pOther->IsHorizontal() == mbHorizontal);
}

