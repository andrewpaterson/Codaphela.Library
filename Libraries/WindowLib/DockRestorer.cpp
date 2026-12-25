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
#include "Window.h"
#include "DockArea.h"
#include "DockSplit.h"
#include "DocumentWell.h"
#include "DockFloatingWindow.h"
#include "AutoHide.h"
#include "DockManager.h"
#include "DockRestorer.h"


//////////////////////////////////////////////////////////////////////////
//
// pcManager holds the panes, groups and windows.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::Init(CDockManager* pcManager, CDockState* pcState)
{
	mpcManager = pcManager;
	mpcState = pcState;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::Kill(void)
{
	mpcManager = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A docked pane leaving its group remembers it: the group and its place
// in it, and a pane left in the group or, if it was the last, the group's
// place beside its neighbour.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::Record(Ptr<CDockPane> pPane)
{
	Ptr<CDockGroup>	pGroup;
	size			uiIndex;
	SDockRestore	sRestore;

	pGroup = pPane->GetGroup();
	if (pGroup.IsNull())
	{
		return;
	}
	uiIndex = pGroup->IndexOfPane(pPane);
	sRestore.Init();
	if (pGroup->NumPanes() > 1)
	{
		sRestore.iGroup = pGroup->GetID();
		sRestore.iIndex = (int32)uiIndex;
		sRestore.SetNeighbour(pGroup->GetPane((uiIndex > 0) ? uiIndex - 1 : 1)->GetID());
		sRestore.eSide = DS_Centre;
		sRestore.bInWell = mpcManager->IsInWell(pGroup);
		pPane->SetRestore(&sRestore);
	}
	else if (GetForGroup(pGroup, &sRestore))
	{
		sRestore.iIndex = (int32)uiIndex;
		pPane->SetRestore(&sRestore);
	}
	sRestore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the group would go back to as a whole: its ID and the pane in the
// node beside it in its split, with the side of that node it was on.  A
// group beside the document well remembers the well's side.  Returns
// false for a group that isn't docked in the main area.
//
//////////////////////////////////////////////////////////////////////////
bool CDockRestorer::GetForGroup(Ptr<CDockGroup> pGroup, SDockRestore* psDest)
{
	Ptr<CDockSplit>		pSplit;
	Ptr<CDockNode>		pSibling;
	size				uiIndex;
	bool				bAfter;

	psDest->iGroup = pGroup->GetID();
	psDest->iIndex = 0;
	psDest->SetNeighbour(NULL);
	psDest->eSide = DS_None;
	psDest->iSize = 0;
	psDest->iNeighbourSize = 0;
	psDest->bInWell = mpcManager->IsInWell(pGroup);

	pSplit = pGroup->GetParentSplit();
	if (pSplit.IsNull())
	{
		return pGroup->IsWithin(mpcState->GetArea());
	}
	uiIndex = pSplit->IndexOf(pGroup);
	if (uiIndex + 1 < pSplit->NumNodes())
	{
		pSibling = pSplit->GetNode(uiIndex + 1);
		bAfter = false;
	}
	else if (uiIndex > 0)
	{
		pSibling = pSplit->GetNode(uiIndex - 1);
		bAfter = true;
	}
	else
	{
		return true;
	}

	psDest->iSize = SizeAlong(pGroup, pSplit->IsHorizontal());
	if (pSplit->IsHorizontal())
	{
		psDest->eSide = bAfter ? DS_Right : DS_Left;
	}
	else
	{
		psDest->eSide = bAfter ? DS_Bottom : DS_Top;
	}
	SetNeighbour(psDest, pSibling);
	if (!pSibling->ContainsDocumentWell())
	{
		psDest->iNeighbourSize = SizeAlong(pSibling, pSplit->IsHorizontal());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The node's size as it's laid out, or before it ever has been the size it
// was given.
//
//////////////////////////////////////////////////////////////////////////
int32 CDockRestorer::SizeAlong(Ptr<CDockNode> pNode, bool bHorizontal)
{
	SInt32Vec2	sSize;
	int32		iSize;

	sSize = pNode->GetActualSize();
	iSize = bHorizontal ? sSize.x : sSize.y;
	return (iSize > 0) ? iSize : pNode->GetDockSize();
}


//////////////////////////////////////////////////////////////////////////
//
// The neighbour remembered for the node beside: the well, if the node
// holds it, as it is never hidden; otherwise a pane in it.  Restore
// climbs from there back up to the node beside.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::SetNeighbour(SDockRestore* psDest, Ptr<CDockNode> pSibling)
{
	Ptr<CDockGroup>		pSiblingGroup;

	if (pSibling->ContainsDocumentWell())
	{
		psDest->SetNeighbour(pSibling->IsDocumentWell() ? DOCK_WELL_NEIGHBOUR : DOCK_AROUND_WELL_NEIGHBOUR);
		return;
	}
	pSiblingGroup = pSibling->GetFirstGroup();
	if (pSiblingGroup.IsNotNull() && (pSiblingGroup->NumPanes() > 0))
	{
		psDest->SetNeighbour(pSiblingGroup->GetPane(0)->GetID());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every pane in the group remembers the group's place, as a whole, with
// its own tab's place in it: so the first docked back brings the group
// back and the others join it.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::GiveToGroup(Ptr<CDockGroup> pGroup)
{
	SDockRestore	sRestore;
	size			i;

	sRestore.Init();
	if (GetForGroup(pGroup, &sRestore))
	{
		for (i = 0; i < pGroup->NumPanes(); i++)
		{
			sRestore.iIndex = (int32)i;
			pGroup->GetPane(i)->SetRestore(&sRestore);
		}
	}
	sRestore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a pane about to be hidden is, for Reopen: docked, floating, with
// a pane of its floating window as its neighbour there, or auto hidden.
// Where it was docked is Record's, as it leaves a group.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::RecordState(Ptr<CDockPane> pPane)
{
	SDockRestore*				psRestore;
	Ptr<CDockFloatingWindow>	pFloating;
	CArray<CDockPane>			aPanes;
	CInt32Rect					cRect;
	size						i;

	psRestore = pPane->GetRestore();
	psRestore->SetFloatNeighbour(NULL);
	switch (pPane->GetState())
	{
	case DPS_Floating:
		psRestore->eState = DPS_Floating;
		pFloating = mpcManager->FindFloating(pPane);
		if (pFloating.IsNotNull() && pFloating->GetRoot().IsNotNull())
		{
			pFloating->GetRectangle(&cRect);
			pPane->SetFloatRectangle(&cRect);
			aPanes.Init();
			pFloating->GetRoot()->GetPanes(&aPanes);
			for (i = 0; i < aPanes.NumElements(); i++)
			{
				if (aPanes.Get(i) != pPane)
				{
					psRestore->SetFloatNeighbour(aPanes.Get(i)->GetID());
					break;
				}
			}
			aPanes.Kill();
		}
		break;
	case DPS_AutoHidden:
		psRestore->eState = DPS_AutoHidden;
		break;
	default:
		psRestore->eState = DPS_Docked;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Puts a hidden pane back as it was when it was hidden (RecordState):
// docked where it was (Restore); floating, in its neighbour's floating
// window if that is floating, else in a window of its own at its float
// rectangle; or on its auto hide side's strip.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::Reopen(Ptr<CDockPane> pPane)
{
	SDockRestore*	psRestore;
	Ptr<CDockPane>	pNeighbour;
	CInt32Rect		cRect;

	psRestore = pPane->GetRestore();
	if (psRestore->eState == DPS_Floating)
	{
		pNeighbour = mpcManager->GetPane(psRestore->szFloatNeighbour.Text());
		if (pNeighbour.IsNotNull() && (pNeighbour != pPane) && (pNeighbour->GetState() == DPS_Floating) && pNeighbour->GetGroup().IsNotNull())
		{
			pPane->GetContent()->MoveToWindow(pNeighbour->GetGroup()->GetWindow());
			mpcManager->PlaceInGroup(pNeighbour->GetGroup(), pPane, pNeighbour->GetGroup()->NumPanes());
		}
		else if (pPane->GetFloatRectangle(&cRect))
		{
			mpcManager->Float(pPane, &cRect);
		}
		else
		{
			mpcManager->Float(pPane);
		}
		return;
	}
	if ((psRestore->eState == DPS_AutoHidden) && (pPane->GetAutoHideSide() != DS_None) && !pPane->IsDocument())
	{
		mpcState->GetMover()->AutoHideHidden(pPane);
		return;
	}
	Restore(pPane);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts a pane that isn't shown back where it was last docked: its group
// if it is still docked, else beside or with its neighbour, else in the
// well if it was there, else its default place.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::Restore(Ptr<CDockPane> pPane)
{
	RestoreFrom(pPane, pPane, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts pPane where pFrom remembers being docked.  When pFrom's neighbour
// isn't docked either, auto hidden or hidden say, pPane goes where that
// neighbour would go back to, a few neighbours along at most: a pane
// hidden with the rest of its group comes back where the group was, and
// one that was beside a group hidden too as RestoreBesideHidden says.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::RestoreFrom(Ptr<CDockPane> pPane, Ptr<CDockPane> pFrom, int iDepth)
{
	Ptr<CDockGroup>	pGroup;
	Ptr<CDockPane>	pNeighbour;
	SDockRestore*	psFrom;

	psFrom = pFrom->GetRestore();
	pGroup = mpcManager->FindGroup(psFrom->iGroup);
	if (pGroup.IsNotNull() && pGroup->IsWithin(mpcState->GetArea()) && mpcManager->CanHold(pGroup, pPane))
	{
		mpcManager->PlaceInGroup(pGroup, pPane, (size)pPane->GetRestore()->iIndex);
		return;
	}

	//The group remembered is still there but not docked (floating, with the rest of its panes): it gives up its ID, so
	//the group made for this pane where it was docked takes it, and the panes docked back after this one join it.
	if (pGroup.IsNotNull() && !pGroup->IsWithin(mpcState->GetArea()))
	{
		pGroup->SetID(mpcState->TakeGroupID(0));
	}

	if (psFrom->IsBesideWell())
	{
		DockBeside(pPane, mpcState->GetWell(), psFrom);
		return;
	}
	pNeighbour = mpcManager->GetPane(psFrom->szNeighbour.Text());
	if (pNeighbour.IsNotNull() && (pNeighbour != pPane) && (pNeighbour->GetState() == DPS_Docked))
	{
		if (RestoreByNeighbour(pPane, pNeighbour, psFrom))
		{
			return;
		}
	}
	else if (pNeighbour.IsNotNull() && (pNeighbour != pPane) && (pNeighbour != pFrom) && pNeighbour->HasRestore() && (iDepth < DOCK_RESTORE_DEPTH))
	{
		if (OppositeDockSide(psFrom->eSide) != psFrom->eSide)
		{
			RestoreBesideHidden(pPane, pNeighbour, psFrom, iDepth);
		}
		else
		{
			RestoreFrom(pPane, pNeighbour, iDepth + 1);
		}
		return;
	}
	if (pPane->IsDocument())
	{
		mpcManager->AddToWell(pPane);
		return;
	}

	//Its neighbours are too many to follow back, or remember nothing: its default place, in a group with the ID of
	//the one it remembers, so that the others of that group shown after it join it there.
	DockDefault(pPane, pPane->GetRestore()->iGroup);
}


//////////////////////////////////////////////////////////////////////////
//
// pPane was beside the group pNeighbour was in, which psFrom remembers, and
// pNeighbour isn't docked now.  If others of that group are, pPane goes
// beside them.  If not it has the group's place, all of it, in a group of
// its own, and the neighbour goes back beside pPane once it's shown, so
// that the two are as they were whichever is shown first.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::RestoreBesideHidden(Ptr<CDockPane> pPane, Ptr<CDockPane> pNeighbour, SDockRestore* psFrom, int iDepth)
{
	Ptr<CDockGroup>	pGroup;
	EDockSide		eSide;
	int32			iGroup;
	int32			iNeighbourGroup;
	int32			iSize;

	iNeighbourGroup = pNeighbour->GetRestore()->iGroup;
	pGroup = mpcManager->FindGroup(iNeighbourGroup);
	if (pGroup.IsNotNull() && pGroup->IsWithin(mpcState->GetArea()) && !mpcManager->IsInWell(pGroup))
	{
		DockBeside(pPane, pGroup, psFrom);
		return;
	}

	eSide = OppositeDockSide(psFrom->eSide);
	iGroup = psFrom->iGroup;
	iSize = psFrom->iNeighbourSize;
	RestoreFrom(pPane, pNeighbour, iDepth + 1);
	pGroup = pPane->GetGroup();
	if (pGroup.IsNull() || (pGroup->NumPanes() != 1))
	{
		return;
	}
	if (pGroup->GetID() != iGroup)
	{
		pGroup->SetID(mpcState->TakeGroupID(mpcManager->FindGroup(iGroup).IsNull() ? iGroup : 0));
	}
	PutBesideWhenShown(iNeighbourGroup, pPane, eSide, iSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The panes not docked that were in the group iGroup go back on eSide of
// pBeside.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::PutBesideWhenShown(int32 iGroup, Ptr<CDockPane> pBeside, EDockSide eSide, int32 iSize)
{
	Ptr<CDockPane>	pPane;
	SDockRestore*	psRestore;
	size			i;

	for (i = 0; i < mpcState->GetPanes()->NumElements(); i++)
	{
		pPane = mpcState->GetPanes()->Get(i);
		psRestore = pPane->GetRestore();
		if ((pPane != pBeside) && (pPane->GetState() != DPS_Docked) && !pPane->IsDocument() && (psRestore->iGroup == iGroup))
		{
			psRestore->SetNeighbour(pBeside->GetID());
			psRestore->eSide = eSide;
			psRestore->iSize = iSize;
			psRestore->iNeighbourSize = 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pPane goes with or beside its docked neighbour, as psFrom says.
// Returns false if it can't: a document doesn't go into a tool group, and
// a tool doesn't go into the document well (beside a document there, it
// goes beside the whole well).
//
//////////////////////////////////////////////////////////////////////////
bool CDockRestorer::RestoreByNeighbour(Ptr<CDockPane> pPane, Ptr<CDockPane> pNeighbour, SDockRestore* psFrom)
{
	Ptr<CDockGroup>	pNeighbourGroup;

	pNeighbourGroup = pNeighbour->GetGroup();
	if ((psFrom->eSide != DS_Centre) && (psFrom->eSide != DS_None))
	{
		if (!pPane->IsDocument() && mpcManager->IsInWell(pNeighbourGroup))
		{
			DockBeside(pPane, mpcState->GetWell(), psFrom);
		}
		else
		{
			DockBeside(pPane, pNeighbourGroup, psFrom);
		}
		return true;
	}
	if (mpcManager->CanHold(pNeighbourGroup, pPane))
	{
		mpcManager->PlaceInGroup(pNeighbourGroup, pPane, (size)pPane->GetRestore()->iIndex);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// pPane in a new group, with the ID of the group psFrom remembers, docked
// on psFrom's side of the node in the split of that direction that pNear
// is in.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::DockBeside(Ptr<CDockPane> pPane, Ptr<CDockNode> pNear, SDockRestore* psFrom)
{
	Ptr<CDockNode>	pBeside;
	Ptr<CDockGroup>	pNew;

	pBeside = mpcState->GetTree()->ClimbToSplit(pNear, psFrom->eSide, psFrom->IsAroundWell());
	pNew = mpcManager->CreateGroup(mpcManager->IsInWell(pBeside), psFrom->iGroup);
	mpcManager->PlaceInGroup(pNew, pPane);
	mpcState->GetTree()->DockBeside(pBeside, pNew, psFrom->eSide, psFrom->iSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Shows a pane in its default place.  A group made for it has the ID
// iGroup if no group has it, 0 for the next ID.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::DockDefault(Ptr<CDockPane> pPane, int32 iGroup)
{
	Ptr<CDockPane>	pWith;

	switch (pPane->GetDefaultKind())
	{
	case DPL_WithPane:
		pWith = mpcManager->GetPane(pPane->GetDefaultPane());
		if (pWith.IsNotNull() && (pWith != pPane) && (pWith->GetState() == DPS_Docked) && mpcManager->CanHold(pWith->GetGroup(), pPane))
		{
			mpcManager->PlaceInGroup(pWith->GetGroup(), pPane);
			return;
		}
		if (DockInPlaceOf(pPane, iGroup, pWith))
		{
			return;
		}
		break;
	case DPL_BesidePane:
		pWith = mpcManager->GetPane(pPane->GetDefaultPane());
		if (pWith.IsNotNull() && (pWith != pPane) && (pWith->GetState() == DPS_Docked) && !mpcManager->IsInWell(pWith->GetGroup()))
		{
			DockInNewGroup(pPane, iGroup, pWith->GetGroup(), pPane->GetDefaultSide(), pPane->GetDefaultSize());
			return;
		}
		if (DockInPlaceOf(pPane, iGroup, pWith))
		{
			return;
		}
		break;
	case DPL_InWell:
		if (pPane->IsDocument())
		{
			mpcManager->AddToWell(pPane);
			return;
		}
		break;
	case DPL_Hidden:
		pPane->SetState(DPS_Hidden);
		return;
	default:
		break;
	}
	if (pPane->IsDocument())
	{
		mpcManager->AddToWell(pPane);
		return;
	}
	DockInNewGroup(pPane, iGroup, mpcState->GetWell(), (pPane->GetDefaultKind() == DPL_BesideWell) ? pPane->GetDefaultSide() : DS_Left, pPane->GetDefaultSize());
}


//////////////////////////////////////////////////////////////////////////
//
// The pane is docked in a group of its own on a side of pBeside.  iSize is 0
// for the default.
//
//////////////////////////////////////////////////////////////////////////
void CDockRestorer::DockInNewGroup(Ptr<CDockPane> pPane, int32 iGroup, Ptr<CDockNode> pBeside, EDockSide eSide, int32 iSize)
{
	Ptr<CDockGroup>	pGroup;

	pGroup = mpcManager->CreateGroup(false, iGroup);
	mpcManager->PlaceInGroup(pGroup, pPane);
	mpcState->GetTree()->DockBeside(pBeside, pGroup, eSide, (iSize > 0) ? iSize : DOCK_DEFAULT_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// The pane is docked where pOther would be, if that isn't shown and its
// default place is beside the well.  False if it isn't so.
//
//////////////////////////////////////////////////////////////////////////
bool CDockRestorer::DockInPlaceOf(Ptr<CDockPane> pPane, int32 iGroup, Ptr<CDockPane> pOther)
{
	if (pOther.IsNull() || (pOther == pPane) || (pOther->GetDefaultKind() != DPL_BesideWell) || ((pOther->GetState() != DPS_Hidden) && (pOther->GetState() != DPS_Removed)))
	{
		return false;
	}
	DockInNewGroup(pPane, iGroup, mpcState->GetWell(), pOther->GetDefaultSide(), pOther->GetDefaultSize());
	return true;
}

