/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseObject.h"
#include "Objects.h"
#include "DistCalculator.h"


//////////////////////////////////////////////////////////////////////////
//
// The last of papcObjects (not empty), taken off with the array's memory
// kept: Pop gives it back as the array shrinks, and a walk's stack grows
// and shrinks all the way.
//
//////////////////////////////////////////////////////////////////////////
static CBaseObject* PopKept(CArrayBaseObjectPtr* papcObjects)
{
	size			uiLast;
	CBaseObject*	pcObject;

	uiLast = papcObjects->NumElements() - 1;
	pcObject = papcObjects->GetPtr(uiLast);
	papcObjects->FakeSetUsedElements(uiLast);
	return pcObject;
}


//////////////////////////////////////////////////////////////////////////
//
// A stack from of pcFromRemoved went.  Clears the distances to the root
// that can't be found any more (an object loaded without the root may
// have none to clear), then finds what can't be reached at all.
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::CalculateDistToStack(CBaseObject* pcFromRemoved)
{
	CollectAndClearInvalidDistToRoot(pcFromRemoved);
	ResetClearedToUnattached();
	CalculateFromTouched();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::CalculateFromTouched(void)
{
	size	uiNumWithStackPointers;

	uiNumWithStackPointers = CollectDetachedFromRoot();

	if (uiNumWithStackPointers == 0)
	{
		//Kill them all!
		CopyRootDetachedToCompletelyDetached();
	}
	else if (uiNumWithStackPointers == NumDetachedFromRoot())
	{
		//Kill none of them.
	}
	else
	{
		InitialiseCompletelyDetached();
		FindReachedFromStack();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Collects the touched objects, and the objects that point to them (and to
// them...), that are detached from the root.  Returns how many of them are
// pointed to from the stack.
//
//////////////////////////////////////////////////////////////////////////
size CDistCalculator::CollectDetachedFromRoot(void)
{
	size					i;
	CBaseObject*			pcBaseObject;
	size					uiNumWithStackPointers;
	CArrayBaseObjectPtr*	papcFroms;

	uiNumWithStackPointers = 0;
	papcFroms = StartWalkArray();
	for (i = 0; i < NumTouched(); i++)
	{
		pcBaseObject = GetTouched(i);
		//Only objects allocated in Objects are freed by them: one on the stack is killed when it goes out of scope.
		if (pcBaseObject->IsAllocatedInObjects())
		{
			uiNumWithStackPointers += CollectDetachedFromRoot(pcBaseObject, papcFroms);
		}
	}

	return uiNumWithStackPointers;
}


//////////////////////////////////////////////////////////////////////////
//
// Collects pcObject and the objects that point to it (and to them...) that
// are detached from the root, depth first.  Returns how many of them are
// pointed to from the stack.  The walk keeps its own stack (papcFroms,
// empty on entry and exit): a recursive one overflowed the W65C816's stack
// on a chain a hundred objects long.
//
//////////////////////////////////////////////////////////////////////////
size CDistCalculator::CollectDetachedFromRoot(CBaseObject* pcObject, CArrayBaseObjectPtr* papcFroms)
{
	size	uiNumWithStackPointers;

	uiNumWithStackPointers = 0;
	papcFroms->Add(pcObject);
	while (papcFroms->NumElements() > 0)
	{
		pcObject = PopKept(papcFroms);
		if (CollectDetached(pcObject, papcFroms))
		{
			uiNumWithStackPointers++;
		}
	}
	return uiNumWithStackPointers;
}


//////////////////////////////////////////////////////////////////////////
//
// Collects pcObject if it is detached and not yet walked, and adds the
// objects that point to it to papcFroms (reversed, so the first is walked
// first).  Returns whether it was collected and is pointed to from the
// stack.
//
//////////////////////////////////////////////////////////////////////////
bool CDistCalculator::CollectDetached(CBaseObject* pcObject, CArrayBaseObjectPtr* papcFroms)
{
	size			uiFirst;
	size			uiLast;
	CBaseObject*	pcSwap;
	bool			bHasStackFroms;
	uint32			uiState;

	if (pcObject->IsEmbedded())
	{
		pcObject->FailNotExpectedToBeEmbedded(__METHOD__);
		return false;
	}

	if (pcObject->GetDistToRoot() != UNATTACHED_DIST_TO_ROOT)
	{
		return false;
	}

	//Walked already, or in the batch being freed (gone already: neither collected nor walked through).
	uiState = GetWalkState(pcObject);
	if ((uiState >= WALK_STATE_DETACHED_WALKED) || (pcObject->GetFlags() & OBJECT_FLAGS_FREED))
	{
		return false;
	}

	AddDetachedFromRoot(pcObject);
	if (uiState == 0)
	{
		AddTouched(pcObject);
	}

	bHasStackFroms = pcObject->HasStackFroms();
	if (bHasStackFroms)
	{
		MarkReachedFromStack(pcObject);
	}
	else
	{
		SetWalkState(pcObject, WALK_STATE_DETACHED_WALKED);
	}

	uiFirst = papcFroms->NumElements();
	pcObject->AddHeapFromContainers(papcFroms);
	uiLast = papcFroms->NumElements();
	while (uiLast > uiFirst + 1)
	{
		uiLast--;
		pcSwap = papcFroms->GetPtr(uiFirst);
		*papcFroms->Get(uiFirst) = papcFroms->GetPtr(uiLast);
		*papcFroms->Get(uiLast) = pcSwap;
		uiFirst++;
	}
	return bHasStackFroms;
}


//////////////////////////////////////////////////////////////////////////
//
// A stack from of pcFromRemoved (unattached, with no stack froms left)
// went.  If it was known held from the stack and no older from known held
// holds it now (see CBaseObject::IsKnownHeldFromStack), it, and the newer
// objects that were known held through it, are cleared; then those with an
// older from still known held are known held again, and so on for the
// newer ones they point to.  Returns whether pcFromRemoved is known held:
// then nothing needs walking.
//
//////////////////////////////////////////////////////////////////////////
bool CDistCalculator::RecalculateKnownHeldFromStack(CBaseObject* pcFromRemoved)
{
	CArrayBaseObjectPtr*	papcCandidates;
	CBaseObject*			pcObject;
	uint32					uiCleared;

	if (!pcFromRemoved->IsKnownHeldFromStack())
	{
		return false;
	}
	if (HasStackOrOlderKnownHeldFrom(pcFromRemoved))
	{
		return true;
	}

	//Clear what relied on it.
	uiCleared = mpcObjects->StartWalk() | WALK_STATE_TOUCHED;
	papcCandidates = StartWalkArray();
	mapcCleared.FakeSetUsedElements(0);
	papcCandidates->Add(pcFromRemoved);
	while (papcCandidates->NumElements() > 0)
	{
		ClearKnownHeldFromStack(PopKept(papcCandidates), uiCleared, papcCandidates, &mapcCleared);
	}

	//Those still held by an older from known held are again, and then the newer ones they point to.
	while (mapcCleared.NumElements() > 0)
	{
		pcObject = PopKept(&mapcCleared);
		if ((pcObject->GetWalkStamp() == uiCleared) && HasStackOrOlderKnownHeldFrom(pcObject))
		{
			pcObject->SetWalkStamp(0);
			pcObject->SetKnownHeldFromStack();
			AddNewerTos(pcObject, &mapcCleared);
		}
	}

	return pcFromRemoved->IsKnownHeldFromStack();
}


//////////////////////////////////////////////////////////////////////////
//
// Clears pcObject's known held if nothing holds it any more, and adds the
// newer objects it points to (that may have relied on it) as candidates.
// As for distances to the root, a from that is cleared later rechecks what
// it points to, so an older from known held and not (yet) cleared is
// enough.
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::ClearKnownHeldFromStack(CBaseObject* pcObject, uint32 uiCleared, CArrayBaseObjectPtr* papcCandidates, CArrayBaseObjectPtr* papcCleared)
{
	if (!pcObject->IsKnownHeldFromStack() || (pcObject->GetFlags() & OBJECT_FLAGS_FREED))
	{
		return;
	}
	if (HasStackOrOlderKnownHeldFrom(pcObject))
	{
		return;
	}

	pcObject->SetWalkStamp(uiCleared);
	pcObject->SetDistToRoot(UNATTACHED_DIST_TO_ROOT);
	papcCleared->Add(pcObject);
	AddNewerTos(pcObject, papcCandidates);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what pcObject (and the objects embedded in it) points to that is
// newer than it: only those can be held through it.
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::AddNewerTos(CBaseObject* pcObject, CArrayBaseObjectPtr* papcObjects)
{
	CArrayEmbeddedObjectPtr*	papcTos;
	CBaseObject*				pcTo;
	size						i;
	size						uiNumTos;

	papcTos = StartPointerTos();
	pcObject->GetPointerTos(papcTos);
	uiNumTos = papcTos->NumElements();
	for (i = 0; i < uiNumTos; i++)
	{
		pcTo = papcTos->GetPtr(i)->GetEmbeddingContainer();
		if (pcObject->IsOlderThan(pcTo))
		{
			papcObjects->Add(pcTo);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcObject is still known held: by a stack from, or by an older
// from known held.
//
//////////////////////////////////////////////////////////////////////////
bool CDistCalculator::HasStackOrOlderKnownHeldFrom(CBaseObject* pcObject)
{
	SHeapFromIterator	sIter;
	CBaseObject*		pcFrom;

	if (pcObject->HasStackFroms())
	{
		return true;
	}
	pcFrom = pcObject->StartHeapFromIteration(&sIter);
	while (pcFrom)
	{
		if (pcFrom->IsKnownHeldFromStack() && pcFrom->IsOlderThan(pcObject))
		{
			return true;
		}
		pcFrom = pcObject->IterateHeapFrom(&sIter);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something that points to pcObject (or to what points to it...)
// is pointed to from the stack or attached to the root.  Then a stack
// pointer to pcObject going frees nothing, and the full distance to the
// stack walk (everything below it, then everything above that) isn't
// needed.  Breadth first, so the holder nearest is found first: building a
// component under a parent held on the stack finds it straight away.  It is
// a walk of its own: the objects it tests are stamped, so nothing needs
// clearing afterwards.  When pcObject has no stack froms, a from known
// held from the stack is held (if that relies on pcObject, pcObject is
// reached from the stack); while it has them, that may rely on them, so
// only the walk can say.
//
//////////////////////////////////////////////////////////////////////////
bool CDistCalculator::IsHeldFromStackOrRoot(CBaseObject* pcObject)
{
	CArrayBaseObjectPtr*	papcFroms;
	CBaseObject*			pcFrom;
	size					uiFirst;
	bool					bHeld;
	uint32					uiTested;
	bool					bUseKnownHeld;

	uiTested = pcObject->GetObjectsOrDefault()->StartWalk() | WALK_STATE_TOUCHED;
	bUseKnownHeld = !pcObject->HasStackFroms();

	bHeld = false;
	papcFroms = StartWalkArray();
	pcObject->SetWalkStamp(uiTested);
	pcObject->AddHeapFromContainers(papcFroms);
	for (uiFirst = 0; uiFirst < papcFroms->NumElements(); uiFirst++)
	{
		pcFrom = papcFroms->GetPtr(uiFirst);
		if ((pcFrom->GetWalkStamp() == uiTested) || (pcFrom->GetFlags() & OBJECT_FLAGS_FREED))
		{
			continue;
		}
		if ((pcFrom->GetDistToRoot() >= ROOT_DIST_TO_ROOT) || pcFrom->HasStackFroms() || (bUseKnownHeld && pcFrom->IsKnownHeldFromStack()))
		{
			bHeld = true;
			break;
		}
		pcFrom->SetWalkStamp(uiTested);
		pcFrom->AddHeapFromContainers(papcFroms);
	}
	return bHeld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::InitialiseCompletelyDetached(void)
{
	size			i;
	size			uiNumDetached;
	CBaseObject*	pcBaseObject;

	uiNumDetached = NumDetachedFromRoot();
	for (i = 0; i < uiNumDetached; i++)
	{
		pcBaseObject = GetDetachedFromRoot(i);
		if (!IsReachedFromStack(pcBaseObject))
		{
			//Copy everything not reached from the stack into completely detached.
			//They'll be moved out as they are reached.
			AddCompletelyDetached(pcBaseObject);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something pointing to pcObject (or to an object embedded in it)
// is reached from the stack.
//
//////////////////////////////////////////////////////////////////////////
bool CDistCalculator::HasFromReachedFromStack(CBaseObject* pcObject)
{
	SHeapFromIterator	sIter;
	CBaseObject*		pcFrom;

	pcFrom = pcObject->StartHeapFromIteration(&sIter);
	while (pcFrom)
	{
		if (IsReachedFromStack(pcFrom->GetEmbeddingContainer()))
		{
			return true;
		}
		pcFrom = pcObject->IterateHeapFrom(&sIter);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks the completely detached objects pointed to from something reached
// from the stack, moving them to papcReached.
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::MarkPointedToFromReached(CArrayBaseObjectPtr* papcReached)
{
	size			i;
	CBaseObject*	pcBaseObject;

	for (i = NumCompletelyDetached(); i > 0; i--)
	{
		pcBaseObject = GetCompletelyDetached(i - 1);
		if (HasFromReachedFromStack(pcBaseObject))
		{
			MarkReachedFromStack(pcBaseObject);
			RemoveCompletelyDetached(i - 1);
			papcReached->Add(pcBaseObject);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finds the completely detached objects that can still be reached from
// the stack.  First those pointed to from something reached, then what
// they point to, breadth first.  (Going over the detached objects again
// and again until none changed took a pass per object along a chain.)
//
//////////////////////////////////////////////////////////////////////////
void CDistCalculator::FindReachedFromStack(void)
{
	CArrayBaseObjectPtr*		papcReached;
	CArrayEmbeddedObjectPtr*	papcTos;
	CBaseObject*				pcTo;
	size						uiFirst;
	size						i;
	size						uiNumTos;

	papcReached = StartWalkArray();
	MarkPointedToFromReached(papcReached);

	for (uiFirst = 0; uiFirst < papcReached->NumElements(); uiFirst++)
	{
		papcTos = StartPointerTos();
		papcReached->GetPtr(uiFirst)->GetPointerTos(papcTos);
		uiNumTos = papcTos->NumElements();
		for (i = 0; i < uiNumTos; i++)
		{
			pcTo = papcTos->GetPtr(i)->GetEmbeddingContainer();

			//Only objects this walk found detached from the root (the others are attached, or being freed).
			if (GetWalkState(pcTo) == WALK_STATE_DETACHED_WALKED)
			{
				MarkReachedFromStack(pcTo);
				papcReached->Add(pcTo);
			}
		}
	}

	for (i = NumCompletelyDetached(); i > 0; i--)
	{
		if (IsReachedFromStack(GetCompletelyDetached(i - 1)))
		{
			RemoveCompletelyDetached(i - 1);
		}
	}
}
