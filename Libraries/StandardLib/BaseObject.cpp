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
#include "BaseLib/Logger.h"
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/Float32Vec4.h"
#include "BaseLib/Float4x4.h"
#include "ObjectWriter.h"
#include "ObjectReader.h"
#include "Objects.h"
#include "DistCalculator.h"
#include "Classes.h"
#include "Primitive.h"
#include "KillOrderCalculator.h"
#include "BaseObject.h"
#include "ObjectsLock.h"
#include "EmbeddedObjectField.h"
#include "ObjectDescriptions.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject::CBaseObject()
{
	// The Constructor code is only called if an Object is allocated on the stack.
	mpcObjectsThisIn = NULL;
	mpcClass = NULL;
	miDistToRoot = UNATTACHED_DIST_TO_ROOT;
	muiWalkStamp = 0;
	moi = INVALID_O_INDEX;
	mon._Init();
	muiFlags = OBJECT_FLAGS_CALLED_CONSTRUCTOR;
	muiNumEmbedded = 1;
	muiPreInits = 0;
	muiPostInits = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject::~CBaseObject()
{
	//All the CBaseObject is pushed into its immediate sub-classes (anything : public CBaseObject).
	//  CCollection
	//  CHollowObject
	//  CObject
	//This is because FreePointers() is virtual and overridden in at least Object.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Allocate(CObjects* pcObjects)
{
	//Allocate is only called if an object is allocated in Objects.
	CEmbeddedObject::Allocate(pcObjects);
	mpcObjectsThisIn = pcObjects;
	muiWalkStamp = 0;
	SetFlag(OBJECT_FLAGS_CALLED_ALLOCATE, true);
	PreClass();
}


//////////////////////////////////////////////////////////////////////////
//
// Frees what Allocate made, for an object let go of before it was
// initialised or loaded (CObjects::CheckSchemaClasses): its froms, kept
// since Allocate.  Its fields were never set up, so Free and FreePointers,
// which free what Init and Load make, aren't called.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Deallocate(void)
{
	CEmbeddedObject::FreePointers();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PreClass(void)
{
	CClasses*		pcClasses;

	if (GetFlags() & OBJECT_FLAGS_FREED)
	{
		FailCantInitFreedObject(__METHOD__);
		return;
	}

	if (!HasClass())
	{
		//An object allocated in Objects gets here inside its allocation.  One on the stack gets here from its Init, and
		//its class is completed in classes that every thread's objects share.
		OBJECTS_WRITE();

		SetFlag(OBJECT_FLAGS_CALLED_CLASS, true);

		PreFields();

		pcClasses = GetClasses();
		CompleteClass(pcClasses);

		//An object of a transient class is transient: set before its fields are embedded, so the embedding check
		//(CObject::EmbedEmbeddedObjectFields) sees it.  An embedded object's flag is its container's.
		if (!IsEmbedded() && (mpcClass != NULL) && mpcClass->IsTransient())
		{
			SetFlag(OBJECT_FLAGS_TRANSIENT, true);
		}
		EmbedFields();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PreFields(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CBaseObject::CompleteClass(CClasses* pcClasses)
{
	CClass*		pcClass;
	const char*	szClassName;

	szClassName = ClassName();
	pcClass = pcClasses->Get(szClassName);
	if (!pcClass)
	{
		pcClass = pcClasses->Add(szClassName, ClassSize());
		if (!pcClass)
		{
			return NULL;
		}
	}
	SetClass(pcClass);
	if (!pcClass->IsComplete())
	{
		Class();
		pcClass->Complete();
	}
	return pcClass;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetClass(CClass* pcClass)
{
	if (!mpcClass)
	{
		mpcClass = pcClass;
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Class is already set.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PreInit(void)
{
	CBaseObject*	pcContainer;

	if (IsInitialised())
	{
		FailExpectedToNotBeInitialised(__METHOD__);
		return;
	}

	PreClass();

	pcContainer = GetEmbeddingContainer();
	pcContainer->ContainerPreInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PostInit(void)
{
	CBaseObject*	pcContainer;

	pcContainer = GetEmbeddingContainer();
	pcContainer->ContainerPostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::ContainerPreInit(void)
{
	if (IsEmbedded())
	{
		FailNotExpectedToBeEmbedded(__METHOD__);
		return;
	}

	muiPreInits++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::ContainerPostInit(void)
{
	OBJECTS_WRITE();

	CChars	sz;

	if (IsEmbedded())
	{
		FailNotExpectedToBeEmbedded(__METHOD__);
		return;
	}

	if (IsInitialised())
	{
		sz.Init();
		gcLogger.Error2(__METHOD__, " Init has already been called on object[", PrintIdentifier(&sz), "].", NULL);
		sz.Kill();
		return;
	}

	muiPostInits++;
	if (muiPreInits == muiPostInits)
	{
		//A new object has never been saved: it is dirty whether or not Init changed what was in its memory (a primitive
		//is only dirtied by an assignment that changes it).  A hollow stands for an object in the database: it is not.
		if (!IsHollow())
		{
			SetDirty(true);
		}
		Initialised();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Initialised(void)
{
	SetFlag(OBJECT_FLAGS_CALLED_KILL, false);
	SetFlag(OBJECT_FLAGS_CALLED_INIT, true);
	LogicalDirty();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Kill(void)
{
	OBJECTS_WRITE();

	//This method is for the user to forcibly kill an object.
	//It is not called internally except by ~Object().
	//It is the equivalent of setting the last pointer to the object to NULL.

	bool		bHeapFromChanged;
#ifdef _DEBUG
	CObjects*	pcObjectsThisIn;
#endif // _DEBUG

	if (IsKilled())
	{
		return;
	}

	//A stored object that is still held is replaced by a hollow, under any thread that holds it.
	if (HasHeapFroms() && IsStored() && IsAllocatedInObjects() && !GetObjectsThisIn()->ValidateNoOtherThreadHolds(__METHOD__, this))
	{
		return;
	}

#ifdef _DEBUG
	pcObjectsThisIn = GetObjectsThisIn();
#endif // _DEBUG

	SetFlag(OBJECT_FLAGS_CALLED_KILL, true);
	SetFlag(OBJECT_FLAGS_CALLED_INIT, false);

	bHeapFromChanged = HasHeapFroms();

	//Kill frees from memory.  A stored object is still in the database, so its holders keep it: their pointers go to a
	//hollow that loads it again.  It is saved first if it is dirty.  Destroy deletes it from the database.
	if (bHeapFromChanged && IsStored() && IsAllocatedInObjects())
	{
		GetObjectsThisIn()->ReplaceWithHollow(this);
	}
	else
	{
		KillInternal(bHeapFromChanged, true);
	}

#ifdef _DEBUG
	if (pcObjectsThisIn)
	{
		pcObjectsThisIn->ValidateObjectsConsistency();
	}
#endif // _DEBUG
}


//////////////////////////////////////////////////////////////////////////
//
// Saves the object and frees its memory.  It lives on in the database:
// every pointer to it, on the heap and on the stack, points at a hollow
// that loads it again.  What only it holds goes with it, saved too.  False,
// with nothing changed, for an object that has nowhere to live or that has
// to stay in memory.
//
// Its fields' lock is taken before the object system's, by Flush, so the
// save comes first; a change made after it is saved as the object is freed.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::Evict(void)
{
	if (!ValidateCanEvict())
	{
		return false;
	}
	if (!IsHollow() && !Flush())
	{
		return false;
	}
	return EvictSaved();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it can be put out of memory, logging why not.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::ValidateCanEvict(void)
{
	OBJECTS_WRITE();

	if (IsEmbedded())
	{
		FailNotExpectedToBeEmbedded("CBaseObject::Evict");
		return false;
	}
	if (!IsAllocatedInObjects() || IsKilled())
	{
		return gcLogger.Error2(__METHOD__, " Cannot evict object {", ObjectToString(this), "}: it isn't in the object system.", NULL);
	}
	if (IsRoot())
	{
		return gcLogger.Error2(__METHOD__, " Cannot evict the root.", NULL);
	}
	if (IsTransient())
	{
		return gcLogger.Error2(__METHOD__, " Cannot evict object {", ObjectToString(this), "}: it is transient, so it would be lost.", NULL);
	}
	if (!IsHollow() && !IsStored() && !NeedsSaving())
	{
		return gcLogger.Error2(__METHOD__, " Cannot evict object {", ObjectToString(this), "}: it was never stored and nothing stored holds it, so it would be lost.", NULL);
	}
	return GetObjectsThisIn()->ValidateNoOtherThreadHolds(__METHOD__, this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::EvictSaved(void)
{
	OBJECTS_WRITE();

#ifdef _DEBUG
	CObjects*	pcObjectsThisIn;
#endif // _DEBUG

	if (IsHollow())
	{
		return true;
	}
	if (!IsStored() || !GetObjectsThisIn()->ValidateNoOtherThreadHolds(__METHOD__, this))
	{
		return false;
	}

#ifdef _DEBUG
	pcObjectsThisIn = GetObjectsThisIn();
#endif // _DEBUG

	SetFlag(OBJECT_FLAGS_CALLED_KILL, true);
	SetFlag(OBJECT_FLAGS_CALLED_INIT, false);
	GetObjectsThisIn()->ReplaceWithHollow(this);

#ifdef _DEBUG
	pcObjectsThisIn->ValidateObjectsConsistency();
#endif // _DEBUG
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::KillInternal(bool bHeapFromChanged, bool bFailNotEmbedded)
{
	OBJECTS_INSIDE();

	if ((bFailNotEmbedded) && IsEmbedded())
	{
		FailNotExpectedToBeEmbedded(__METHOD__);
		return;
	}


	CObjects*				pcObjects;
	CDistCalculator*		pcDistCalculator;
	CArrayBaseObjectPtr*	papcKilled;
	CArrayHeapFromPointer	acHeapFromPointers;
	SHeapFromPointer*		psHeapFromPointer;
	CBaseObject*			pcFromContainer;
	size					i;
	size					uiNumEmbedded;
	size					uiNumPointers;
	size					uiNumKilled;
	uint32					uiKilled;

	if (IsAllocatedInObjects())
	{
		RemoveAllStackFroms();

		//Remember the pointers to this before they are cleared.
		acHeapFromPointers.Init();
		uiNumEmbedded = NumEmbedded();
		for (i = 0; i < uiNumEmbedded; i++)
		{
			GetEmbeddedObject(i)->GetHeapFromPointers(&acHeapFromPointers);
		}

		RemoveAllHeapFroms();

		pcObjects = GetObjectsOrDefault();
		pcDistCalculator = pcObjects->StartDistCalculator();
		papcKilled = pcDistCalculator->Calculate(this, bHeapFromChanged);

		//The objects killed with this are stamped, so whether a pointer's object is one of them is one comparison.
		uiKilled = GetObjectsOrDefault()->StartWalk() | WALK_STATE_TOUCHED;
		uiNumKilled = papcKilled->NumElements();
		for (i = 0; i < uiNumKilled; i++)
		{
			papcKilled->GetPtr(i)->SetWalkStamp(uiKilled);
		}

		//Put back the pointers from Objects that are killed with this.  They must still be valid when those Objects are freed, as they are in FromRemoved.
		//Only pointer fields are put back.  A collection killed with this has already lost its entry for it (an array that
		//ignores NULLs has a NULL there), so a Free() reading that collection doesn't see it.  No Free() reads a collection
		//yet; supporting one would need each kind of collection to record where this was and put it back.
		uiNumPointers = acHeapFromPointers.NumElements();
		for (i = 0; i < uiNumPointers; i++)
		{
			psHeapFromPointer = acHeapFromPointers.Get(i);
			pcFromContainer = psHeapFromPointer->pcFrom->GetEmbeddingContainer();
			if (pcFromContainer->GetWalkStamp() == uiKilled)
			{
				psHeapFromPointer->pcPointer->UnsafePointTo(psHeapFromPointer->pcTo);
				psHeapFromPointer->pcTo->AddHeapPointerForRemap(psHeapFromPointer->pcFrom);
			}
		}
		acHeapFromPointers.Kill();

		//This can be freed by RemoveInKillOrder.
		mpcObjectsThisIn->RemoveInKillOrder(papcKilled);
		pcObjects->StopDistCalculator();
	}
	else
	{
		//No Free() reaches this through a weak reference.
		GetObjectsOrDefault()->ClearWeakFroms(this);

		if (IsNesPointedTo())
		{
			//Objects that depend on this to be freed must be freed before this, as they are when this is allocated in Objects.
			ClearPointerTos(true);  //Handles embedded objects.
			FreeInternal();    //Handles embedded objects (in Object.FreeInternal()).
		}
		else
		{
			FreeInternal();    //Handles embedded objects (in Object.FreeInternal()).
			ClearPointerTos(true);  //Handles embedded objects.
		}

		RemoveAllStackFroms();  //Handles embedded objects (in Object.RemoveAllStackFroms()).
		RemoveAllHeapFroms();   //Handles embedded objects (in Object.RemoveAllHeapFroms()).

		DoneKill(false);    //Handles embedded objects (in Object.DoneKill()).

		//One that an unknowns allocated without Objects (UMalloc) gives its memory back as any unknown does: last, as
		//this is gone then.  (One on the stack is in no unknowns.)
		if (mpcUnknownsThisIn != NULL)
		{
			CUnknown::Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsKilled(void)
{
	return FixBool(GetFlags() & OBJECT_FLAGS_CALLED_KILL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Flush would save the object: it is dirty, and attached to the
// root or stored (a stored object's holders may only be in the database,
// so it is saved without a path to the root).  A transient object never
// is.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::NeedsSaving(void)
{
	return IsDirty() && !IsTransient() && (IsStored() || IsHeldByRecord() || (GetDistToRoot() != UNATTACHED_DIST_TO_ROOT));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the object exists only while the program runs: the object it
// is embedded in (or it, if it isn't embedded) has the transient flag,
// which every object of a transient class gets (PreClass).  It is never
// saved, and is written as NULL wherever it is pointed to.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsTransient(void)
{
	return FixBool(AtomicLoadShort(&GetEmbeddingContainer()->muiFlags) & OBJECT_FLAGS_TRANSIENT);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the object (or one embedded in it) has heap holders and every
// one of them is transient.  False with none.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: another test over the heap froms (CDistCalculator::HasFromReachedFromStack's); a loop taking the test as a function pointer would be slower on the flush path.
bool CBaseObject::IsHeldOnlyByTransient(void)
{
	SHeapFromIterator	sIter;
	CBaseObject*		pcFrom;
	bool				bHeld;

	bHeld = false;
	pcFrom = StartHeapFromIteration(&sIter);
	while (pcFrom)
	{
		if (!pcFrom->IsTransient())
		{
			return false;
		}
		bHeld = true;
		pcFrom = IterateHeapFrom(&sIter);
	}
	return bHeld;
}


//////////////////////////////////////////////////////////////////////////
//
// What the object was made as, for the objects its member functions make
// for it: they are made as it is (OLMalloc<X>(Lifetime(), ...)).
//
//////////////////////////////////////////////////////////////////////////
ELifetime CBaseObject::Lifetime(void)
{
	return IsTransient() ? LT_Transient : LT_Persistent;
}


//////////////////////////////////////////////////////////////////////////
//
// Saves the object if it NeedsSaving.  True if it is clean afterwards;
// false if it couldn't be saved, or is dirty with nowhere to be saved.
// A transient object is never saved, so flushing one is an error, as
// saving one is (CObjectWriter::Write).  The object system never asks:
// its flushes pass transient objects by (GatherDirty, NeedsSaving and
// CObjects::LogicalDirty).
// Its fields lock, if it has one, is taken before the object system's
// lock, the order its threads take them in: the caller's Ptr keeps it
// alive while neither is held.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::Flush(void)
{
	CObjectsFieldsLock*		pcFieldsLock;
	bool					bResult;

	pcFieldsLock = FieldsLock();
	if (pcFieldsLock)
	{
		pcFieldsLock->Lock();
	}
	bResult = FlushInside();
	if (pcFieldsLock)
	{
		pcFieldsLock->Unlock();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::FlushInside(void)
{
	OBJECTS_WRITE();

	bool	bResult;

	if (IsEmbedded())
	{
		FailNotExpectedToBeEmbedded(__METHOD__);
		return false;
	}

	if (IsTransient())
	{
		return gcLogger.Error2(__METHOD__, " Cannot flush object {", ObjectToString(this), "}: it is transient.", NULL);
	}
	if (!IsDirty())
	{
		return true;
	}
	if (!NeedsSaving())
	{
		return false;
	}
	if (!IsStored() && !IsHeldByRecord() && IsHeldOnlyByTransient())
	{
		//Its holders will never point at it in the database: made in a transient object with an OP allocator.
		return gcLogger.Error2(__METHOD__, " Cannot write object {", ObjectToString(this), "} of class [", ClassName(), "] for the first time: every object holding it is transient.  Allocate it with OT or OL (Lifetime()), or hold it from a saved object.", NULL);
	}

	//Cleared before it is saved: an assignment while it is saved marks it again, and none is lost (step 37).
	SetDirty(false);
	bResult = GetObjectsThisIn()->ForceSave(this);
	if (!bResult)
	{
		SetDirty(true);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::FreeInternal(void)
{
	//Frees user data.
#ifdef OBJECTS_THREAD_CHECKS
	ObjectsFreeBegins();
	Free();
	ObjectsFreeEnds();
#else
	Free();
#endif // OBJECTS_THREAD_CHECKS
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::DoneKill(bool bAllocatedInObjects)
{
	LOG_OBJECT_DESTRUCTION(this);
	if (mpcObjectsThisIn)
	{
		mpcObjectsThisIn->mDestructionCallback(this);
	}

	if (bAllocatedInObjects)
	{
		SetFlag(OBJECT_FLAGS_FREED, true);
	}

	//Note that FreeIdentifiers cannot be called here because the object is not yet RemovedFromMemory.
}


//////////////////////////////////////////////////////////////////////////
//
// How many objects have heap froms for this: this and the objects embedded
// in it (GetEmbeddedObject), a hollow object's hollow embedded objects too
// (something may point only to one of those).
//
//////////////////////////////////////////////////////////////////////////
size CBaseObject::NumHeapFromHolders(void) const
{
	return muiNumEmbedded;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the heap froms of this and the objects embedded in it, the first that
// is closest to the root (attached to it), skipping froms whose object has
// the walk stamp uiSkipWalkStamp (0 skips none: a walk's stamp never is).
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CBaseObject::GetClosestHeapFrom(uint32 uiSkipWalkStamp)
{
	SHeapFromIterator	sIter;
	CBaseObject*		pcNearest;
	CBaseObject*		pcFrom;
	int					iNearest;
	int					iDist;

	iNearest = MAX_DIST_TO_ROOT;
	pcNearest = NULL;
	pcFrom = StartHeapFromIteration(&sIter);
	while (pcFrom)
	{
		iDist = pcFrom->GetDistToRoot();
		if ((iDist >= 0) && (iDist < iNearest))
		{
			//Asked only of a from that would be nearest: most of a hub's froms aren't attached.
			if ((uiSkipWalkStamp == 0) || (pcFrom->GetEmbeddingContainer()->GetWalkStamp() != uiSkipWalkStamp))
			{
				iNearest = iDist;
				pcNearest = pcFrom;
			}
		}
		pcFrom = IterateHeapFrom(&sIter);
	}
	return pcNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CBaseObject::GetClosestFromToRoot(void)
{
	return GetClosestHeapFrom(0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a heap from of this or of the objects embedded in it is
// attached and closer to root than iDistToRoot.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::HasHeapFromCloserThan(int iDistToRoot)
{
	size	i;
	size	uiNumHolders;

	if (CEmbeddedObject::HasOwnHeapFromCloserThan(iDistToRoot))
	{
		return true;
	}
	uiNumHolders = NumHeapFromHolders();
	for (i = 1; i < uiNumHolders; i++)
	{
		if (GetEmbeddedObject(i)->HasOwnHeapFromCloserThan(iDistToRoot))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The first heap from of this or of the objects embedded in it (NULL if
// there are none).  IterateHeapFrom gives the next.
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CBaseObject::StartHeapFromIteration(SHeapFromIterator* psIter)
{
	psIter->pcHolder = this;
	psIter->uiHolder = 0;
	psIter->uiNumHolders = NumHeapFromHolders();
	psIter->uiFrom = 0;
	psIter->uiNumFroms = CEmbeddedObject::NumHeapFroms();
	return IterateHeapFrom(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
// The next heap from (NULL when there are no more).
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CBaseObject::IterateHeapFrom(SHeapFromIterator* psIter)
{
	while (psIter->uiFrom >= psIter->uiNumFroms)
	{
		psIter->uiHolder++;
		if (psIter->uiHolder >= psIter->uiNumHolders)
		{
			return NULL;
		}
		psIter->pcHolder = GetEmbeddedObject(psIter->uiHolder);
		psIter->uiFrom = 0;
		psIter->uiNumFroms = psIter->pcHolder->CEmbeddedObject::NumHeapFroms();
	}

	psIter->uiFrom++;
	return psIter->pcHolder->CEmbeddedObject::GetHeapFrom(psIter->uiFrom - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the heap froms of this and of the objects embedded in it.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::GetHeapFroms(CArrayBaseObjectPtrE32* papcFroms)
{
	SHeapFromIterator	sIter;
	CBaseObject*		pcFrom;

	pcFrom = StartHeapFromIteration(&sIter);
	while (pcFrom)
	{
		papcFroms->Add(pcFrom);
		pcFrom = IterateHeapFrom(&sIter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the objects holding the heap froms of this and of the objects
// embedded in it.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::AddHeapFromContainers(CArrayBaseObjectPtr* papcFroms)
{
	SHeapFromIterator	sIter;
	CBaseObject*		pcFrom;

	pcFrom = StartHeapFromIteration(&sIter);
	while (pcFrom)
	{
		papcFroms->Add(pcFrom->GetEmbeddingContainer());
		pcFrom = IterateHeapFrom(&sIter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The container flags (OBJECT_FLAGS_CONTAINER) are set on the embedding
// container, the life-cycle flags on this object.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetFlag(uint16 uiFlag, bool bFlagValue)
{
	OBJECTS_INSIDE();

	if (uiFlag & OBJECT_FLAGS_CONTAINER)
	{
		SetFlagWhole(&GetEmbeddingContainer()->muiFlags, uiFlag & OBJECT_FLAGS_CONTAINER, bFlagValue);
	}
	if (uiFlag & ~OBJECT_FLAGS_CONTAINER)
	{
		SetFlagWhole(&muiFlags, uiFlag & ~OBJECT_FLAGS_CONTAINER, bFlagValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each change is one read-modify-write: any thread may set the dirty bit (SetDirty) while a writer changes another
// bit of the same word, and a read, a change and a store would undo the one or the other.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetFlagWhole(uint16* puiFlags, uint16 uiFlag, bool bFlagValue)
{
	if (bFlagValue)
	{
		AtomicOrShort(puiFlags, uiFlag);
	}
	else
	{
		AtomicAndShort(puiFlags, (uint16)~uiFlag);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This object's life-cycle flags and its embedding container's flags.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBaseObject::GetFlags(void)
{
	if (mpcEmbedded == NULL)
	{
		return AtomicLoadShort(&muiFlags);
	}
	return (AtomicLoadShort(&muiFlags) & ~OBJECT_FLAGS_CONTAINER) | (AtomicLoadShort(&GetEmbeddingContainer()->muiFlags) & OBJECT_FLAGS_CONTAINER);
}


//////////////////////////////////////////////////////////////////////////
//
// Follows the closest attached from, then its, and so on, to the root.
// Only that path is tried: it checks the distances, not every path.  The
// objects on it are stamped so a cycle ends it.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::CanFindRoot(void)
{
	CBaseObject*	pcObject;
	CBaseObject*	pcClosestFrom;
	uint32			uiTested;

	if (IsEmbedded())
	{
		FailNotExpectedToBeEmbedded(__METHOD__);
		return false;
	}

	uiTested = GetObjectsOrDefault()->StartWalk() | WALK_STATE_TOUCHED;
	pcObject = this;
	while (!pcObject->IsRoot())
	{
		pcObject->SetWalkStamp(uiTested);
		pcClosestFrom = pcObject->GetClosestHeapFrom(uiTested);
		if (pcClosestFrom == NULL)
		{
			return false;
		}
		pcObject = pcClosestFrom->GetEmbeddingContainer();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SetDistToRoot(int iDistToRoot)
{
	CBaseObject*	pcContainer;

	pcContainer = (miDistToRoot == EMBEDDED_DIST_TO_ROOT) ? GetEmbeddingContainer() : this;
	if (pcContainer->miDistToRoot != iDistToRoot)
	{
		pcContainer->miDistToRoot = iDistToRoot;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::StopDestructor(void)
{
	AtomicStoreShort(&muiFlags, OBJECT_FLAGS_CALLED_CONSTRUCTOR);
}


//////////////////////////////////////////////////////////////////////////
//
// The destructor of each immediate sub-class of CBaseObject (CObject,
// CCollection's, CHollowObject) calls this: only there do the virtual
// calls (FreePointers, Kill) reach that class's own versions.  A
// destructor only runs for an object on the stack.
//
// An object only constructed to get its ClassName() (or stopped with
// StopDestructor) has nothing to free: returns false.  Otherwise frees
// it, killing it first if bKill (a class whose sub-classes don't declare
// DESTRUCTABLE), and returns true.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::DestructOnStack(const char* szMethod, bool bKill)
{
	OBJECTS_WRITE();

	if (AtomicLoadShort(&muiFlags) == OBJECT_FLAGS_CALLED_CONSTRUCTOR)
	{
		AtomicStoreShort(&muiFlags, 0);
		return false;
	}

	if (bKill)
	{
		Kill();
	}

	if ((mpcUnknownsThisIn == NULL) && !HasClass())
	{
		//PreInit was never called so the fields were never set up: there is nothing to free.
		FailHasClassFlag(szMethod);
		return true;
	}

	FreePointers();
	ValidateInitCalled();
	ValidateKillCalled();

	//Still killed: the objects embedded in this are destroyed after it, and are killed with it.
	AtomicStoreShort(&muiFlags, OBJECT_FLAGS_CALLED_KILL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CBaseObject::SerialisedSize(void)
{
	//This method should only be used for testing.  It should be a helper somewhere else.
	CObjectWriter	cWriter;
	lsize			iLength;
	CMemoryFile		cMemory;

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);
	cWriter.SetSchema(GetObjectsThisIn()->GetSchema());  //As its store's record: its class a number.
	cWriter.Write(this);
	cWriter.WriteHeapFroms(this);
	iLength = cMemory.GetBufferSize();
	cMemory.Close();
	cWriter.Kill();
	cMemory.Kill();
	return iLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsRoot(void) const
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsNamed(void) const
{
	return !mon.Empty();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsSubRoot(void) const
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsDirty(void)
{
	return FixBool(GetFlags() & OBJECT_FLAGS_DIRTY);
}


//////////////////////////////////////////////////////////////////////////
//
// Read from or written to the database (OBJECT_FLAGS_STORED).
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsStored(void)
{
	return FixBool(GetFlags() & OBJECT_FLAGS_STORED);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsHeldByRecord(void)
{
	return FixBool(GetFlags() & OBJECT_FLAGS_HELD_BY_RECORD);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::TestedForSanity(void)
{
	return FixBool(GetFlags() & OBJECT_FLAGS_TESTED_FOR_SANITY);
}


//////////////////////////////////////////////////////////////////////////
//
// Every assignment that changes a primitive field calls SetDirty(true), and it never waits for the object system's
// lock: already dirty, as it is after the first, it returns; otherwise the bit is
// set by an atomic OR, which a writer's changes to the flags (SetFlagWhole's, each an OR or an AND too) can't undo.
// So it isn't a way into the object system, and any thread may do it: a thread holding a lock its class's Save takes
// can't be kept waiting by a flush that waits for that lock.  SetDirty(false) is a save's, and a writer; a save
// clears the bit before it reads the fields, so an assignment that comes after that marks the object again.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetDirty(bool bDirty)
{
	CBaseObject*	pcContainer;

	if (bDirty)
	{
		pcContainer = GetEmbeddingContainer();
		if (!(AtomicLoadShort(&pcContainer->muiFlags) & OBJECT_FLAGS_DIRTY))
		{
			AtomicOrShort(&pcContainer->muiFlags, OBJECT_FLAGS_DIRTY);
		}
		return;
	}
	SetDirtyLocked(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetDirtyLocked(bool bDirty)
{
	OBJECTS_WRITE();

	SetFlag(OBJECT_FLAGS_DIRTY, bDirty);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetStored(bool bStored)
{
	OBJECTS_WRITE();

	SetFlag(OBJECT_FLAGS_STORED, bStored);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetHeldByRecord(bool bHeld)
{
	OBJECTS_WRITE();

	SetFlag(OBJECT_FLAGS_HELD_BY_RECORD, bHeld);
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes this object from the database as well as freeing it from memory
// (Kill only frees it from memory).  See CObjects::Destroy.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::Destroy(void)
{
	if (!IsAllocatedInObjects())
	{
		Kill();
		return true;
	}
	return GetObjectsThisIn()->Destroy(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CBaseObject::GetDistToRoot(void)
{
	int		iDistToRoot;

	//Only an embedded object's own distance is read first: the common case touches nothing else.
	iDistToRoot = miDistToRoot;
	if (iDistToRoot >= CLEARED_DIST_TO_ROOT)
	{
		return iDistToRoot;
	}
	if (iDistToRoot == EMBEDDED_DIST_TO_ROOT)
	{
		iDistToRoot = GetEmbeddingContainer()->miDistToRoot;
		if (iDistToRoot >= CLEARED_DIST_TO_ROOT)
		{
			return iDistToRoot;
		}
	}
	//Known held from the stack: not attached to the root.
	return UNATTACHED_DIST_TO_ROOT;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this unattached object is known to be held from the stack: it
// has a stack from, or a from that is known held and older (a smaller
// index).  Following older froms always ends at an object held from the
// stack, so it is held.  One not known held may be held too, but only a
// walk can tell.  Objects are built from older ones (a child added to its
// parent, a chain grown at its tail), so letting go of the stack pointer
// that held one while it was built leaves it known held by the older one:
// no walk back to what holds that.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsKnownHeldFromStack(void)
{
	return GetEmbeddingContainer()->miDistToRoot == HELD_FROM_STACK_DIST_TO_ROOT;
}


//////////////////////////////////////////////////////////////////////////
//
// Only for an unattached object that is (see IsKnownHeldFromStack).
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetKnownHeldFromStack(void)
{
	GetEmbeddingContainer()->miDistToRoot = HELD_FROM_STACK_DIST_TO_ROOT;
}


//////////////////////////////////////////////////////////////////////////
//
// A stack from was added: an unattached object is known held.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::StackFromAdded(void)
{
	CBaseObject*	pcContainer;

	pcContainer = GetEmbeddingContainer();
	if ((pcContainer->miDistToRoot == UNATTACHED_DIST_TO_ROOT) && !(AtomicLoadShort(&pcContainer->muiFlags) & OBJECT_FLAGS_FREED))
	{
		pcContainer->miDistToRoot = HELD_FROM_STACK_DIST_TO_ROOT;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A heap from from pcFrom was added: an unattached object is known held if
// pcFrom is, and is older.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::HeapFromAdded(CBaseObject* pcFrom)
{
	CBaseObject*	pcContainer;

	pcContainer = GetEmbeddingContainer();
	if ((pcContainer->miDistToRoot == UNATTACHED_DIST_TO_ROOT) && !(AtomicLoadShort(&pcContainer->muiFlags) & OBJECT_FLAGS_FREED))
	{
		if (pcFrom->IsKnownHeldFromStack() && pcFrom->IsOlderThan(pcContainer))
		{
			pcContainer->miDistToRoot = HELD_FROM_STACK_DIST_TO_ROOT;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this object (or the one it is embedded in) was allocated before
// pcObject's: it has a smaller index.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsOlderThan(CBaseObject* pcObject)
{
	return GetEmbeddingContainer()->GetIndex() < pcObject->GetEmbeddingContainer()->GetIndex();
}


//////////////////////////////////////////////////////////////////////////
//
// This is a field of pcContainer: its distance and flags are now
// pcContainer's.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::EmbedIn(CBaseObject* pcContainer)
{
	SetEmbedding(pcContainer);
	miDistToRoot = EMBEDDED_DIST_TO_ROOT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CBaseObject::GetWalkStamp(void) const
{
	return muiWalkStamp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetWalkStamp(uint32 uiWalkStamp)
{
	muiWalkStamp = uiWalkStamp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::InitIdentifiers(const char* szName, OIndex oi)
{
	moi = oi;
	mon.Init(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::FreeIdentifiers(void)
{
	moi = INVALID_O_INDEX;
	mon.Kill();
	mon.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsHollow(void) const
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObject* CBaseObject::TestGetPointerTo(size iToIndex)
{
	CEmbeddedObject**					ppTo;
	CEmbeddedObject*					pTo;
	CArrayEmbeddedObjectPtr				apcTos;

	apcTos.Init();
	GetPointerTos(&apcTos);
	ppTo = apcTos.SafeGet(iToIndex);
	if (ppTo)
	{
		pTo = *ppTo;
	}
	else
	{
		pTo = NULL;
	}
	apcTos.Kill();
	return pTo;
}


//////////////////////////////////////////////////////////////////////////
//
// Clears this object's pointers, one at a time, unlinking the froms they
// gave.  With bFree what each pointed to is freed if nothing else reaches
// it, before the next is cleared (the ones not cleared yet still hold
// theirs).  Without, nothing is freed: the objects are being killed
// together.  Objects with no pointers (hollow ones) have none to clear.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::ClearPointerTos(bool bFree)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of this object's own pointers (not those of the objects
// embedded in it) points to pcEmbedded.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::ContainsPointerTo(CEmbeddedObject* pcEmbedded)
{
	CArrayEmbeddedObjectPtr		apcTos;
	size						i;
	size						uiNumTos;
	bool						bContains;

	bContains = false;
	apcTos.Init();
	BaseGetPointerTos(&apcTos);
	uiNumTos = apcTos.NumElements();
	for (i = 0; i < uiNumTos; i++)
	{
		if (apcTos.GetPtr(i) == pcEmbedded)
		{
			bContains = true;
			break;
		}
	}
	apcTos.Kill();
	return bContains;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::Save(CObjectWriter* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The lock over this object's fields that its saves take, round the whole of a save (its fields, then its Save), if
// other threads write its fields while a flush may save it (ObjectsLock.h, CObjectsFieldsLock).  None by default.
//
//////////////////////////////////////////////////////////////////////////
CObjectsFieldsLock* CBaseObject::FieldsLock(void)
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The object's fields, then what its own Save writes.  A transient object
// is never saved: it's a logged error, with nothing written and its Save
// not called, so a transient class needs no Save of its own.  Nor is an
// object of a deprecated class.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SaveManaged(CObjectWriter* pcFile)
{
	filePos	iBlock;

	if (IsTransient())
	{
		return gcLogger.Error2(__METHOD__, " Cannot save object {", ObjectToString(this), "} of class [", ClassName(), "]: it is transient.", NULL);
	}
	if ((mpcClass != NULL) && mpcClass->IsDeprecated())
	{
		return gcLogger.Error2(__METHOD__, " Cannot save object {", ObjectToString(this), "} of class [", ClassName(), "]: the class is deprecated.", NULL);
	}
	ReturnOnFalse(SaveEmbeddedObjectsManaged(pcFile));
	ReturnOnFalse(SavePointers(pcFile));
	ReturnOnFalse(SavePrimitives(pcFile));
	ReturnOnFalse(SaveUnmanaged(pcFile));
	if (!pcFile->HasBlocks())
	{
		return Save(pcFile);
	}

	//In a file holding its schema, and in a store's record, what Save writes is a block, with its length and the class's
	//version.
	ReturnOnFalse(pcFile->BeginBlock(SaveVersion(), &iBlock));
	ReturnOnFalse(Save(pcFile));
	return pcFile->EndBlock(iBlock);
}


//////////////////////////////////////////////////////////////////////////
//
// The version of what Save writes, written with it in a file and kept in
// its class's description in a schema.  0 until the class changes what it
// writes, when it says the new version here: a file or store written with
// another version doesn't read (objects.md, "Files hold their schema"),
// so Load reads only this one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CBaseObject::SaveVersion(void) const
{
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SaveHeapFroms(CObjectWriter* pcFile)
{
	bool			bResult;
	size			i;
	size			uiNumElements;
	CBaseObject*	pcHeapFrom;

	//Distances to the root are not saved.  They describe the objects in memory and are worked out from the froms there.
	bResult = SaveEmbeddedObjectsHeapFroms(pcFile);
	ReturnOnFalse(bResult);

	uiNumElements = CEmbeddedObject::NumHeapFroms();
	bResult = pcFile->WriteSize(uiNumElements);

	ReturnOnFalse(bResult);

	for (i = 0; i < uiNumElements; i++)
	{
		pcHeapFrom = CEmbeddedObject::GetHeapFrom(i);
		bResult = pcFile->WriteHolder(pcHeapFrom);
		ReturnOnFalse(bResult);
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects embedded in this as fields of its class (not those
// embedded in them), for the loops over them.
//
//////////////////////////////////////////////////////////////////////////
size CBaseObject::NumEmbeddedFields(void) const
{
	return mpcClass->GetEmbeddedObjectFields()->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CBaseObject::GetEmbeddedField(size uiIndex)
{
	CEmbeddedObjectField*	pcField;

	pcField = (CEmbeddedObjectField*)mpcClass->GetEmbeddedObjectFields()->GetPtr(uiIndex);
	return pcField->GetEmbeddedObject(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SaveEmbeddedObjectsManaged(CObjectWriter* pcFile)
{
	size					i;
	size					uiNumFields;
	CEmbeddedObjectField*	pcField;
	bool					bAllowed;
	bool					bResult;

	uiNumFields = NumEmbeddedFields();
	for (i = 0; i < uiNumFields; i++)
	{
		pcField =(CEmbeddedObjectField*)mpcClass->GetEmbeddedObjectFields()->GetPtr(i);
		bAllowed = pcFile->AllowTransient(pcField->IsTransient());
		bResult = pcField->GetEmbeddedObject(this)->SaveManaged(pcFile);
		pcFile->AllowTransient(bAllowed);
		ReturnOnFalse(bResult);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SaveEmbeddedObjectsHeapFroms(CObjectWriter* pcFile)
{
	size	i;
	size	uiNumFields;

	uiNumFields = NumEmbeddedFields();
	for (i = 0; i < uiNumFields; i++)
	{
		ReturnOnFalse(GetEmbeddedField(i)->SaveHeapFroms(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SavePointers(CObjectWriter* pcFile)
{
	size				uiNumFields;
	CPointerField**		ppacPointerFields;
	CPointerField*		pcPointerField;
	CArrayVoidPtr*		papv;
	size				i;
	CPointer*			pcPointer;
	bool				bResult;

	papv = mpcClass->GetPointerFields();
	ppacPointerFields = (CPointerField**)papv->GetData();
	uiNumFields = papv->NumElements();
	for (i = 0; i < uiNumFields; i++)
	{
		pcPointerField = ppacPointerFields[i];
		pcPointer = pcPointerField->GetPointer(this);
		if (pcPointerField->IsTransient())
		{
			bResult = pcFile->WriteTransientPointer(pcPointer);
		}
		else if (pcPointer->IsNotNull() && pcPointer->Object()->GetEmbeddingContainer()->IsTransient())
		{
			return gcLogger.Error2(__METHOD__, " Cannot save object {", ObjectToString(this), "}: its field [", pcPointerField->GetName(), "] points at transient object {", ObjectToString(pcPointer->Object()), "} and isn't declared M_TransientPointer.", NULL);
		}
		else
		{
			bResult = pcFile->WritePointer(pcPointer);
		}
		if (!bResult)
		{
			return false;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SavePrimitives(CObjectWriter* pcFile)
{
	size				uiNumFields;
	CPrimitiveField**	ppacPrimitiveFields;
	CArrayVoidPtr*		papv;
	size				i;
	bool				bResult;
	CPrimitiveField*	pcPrimitiveField;
	SDataIO*			psIO;
	void*				pvPrimitive;

	papv = mpcClass->GetPrimitiveFields();
	ppacPrimitiveFields = (CPrimitiveField**)papv->GetData();
	uiNumFields = papv->NumElements();
	for (i = 0; i < uiNumFields; i++)
	{
		pcPrimitiveField = ppacPrimitiveFields[i];
		psIO = pcPrimitiveField->GetDataIO();
		pvPrimitive = pcPrimitiveField->GetValue(this);
		bResult = (((SDataTypeIO*)pvPrimitive)->*(psIO->fWriter))(pcFile);
		ReturnOnFalse(bResult);
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SaveUnmanaged(CObjectWriter* pcFile)
{
	CArrayVoidPtr*	papv;
	size			uiNumFields;
	size			i;

	papv = mpcClass->GetUnmanagedFields();
	uiNumFields = papv->NumElements();
	for (i = 0; i < uiNumFields; i++)
	{
		ReturnOnFalse(SaveUnmanagedField(pcFile, (CUnmanagedField*)papv->GetPtr(i)));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An unmanaged field is saved by what it is: a string as its text, plain
// data (U_Data, numbers, vectors, enums) as its bytes, an int, a size and
// a plain enum at the one size each has on disk.  A pointer and an
// unknown (U_Pointer, U_Unknown) can't be and aren't: a pointer loads as
// NULL, and an unknown is left for the class's Save and Load.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::SaveUnmanagedField(CObjectWriter* pcFile, CUnmanagedField* pcField)
{
	void*	pvData;
	size	uiLength;
	size	i;

	pvData = pcField->GetData(this);
	uiLength = pcField->GetLength();
	switch (pcField->GetType())
	{
	case PT_String:
		for (i = 0; i < uiLength; i++)
		{
			ReturnOnFalse(((CChars*)pvData)[i].WriteString(pcFile));
		}
		return true;

	case PT_StringImmutable:
		for (i = 0; i < uiLength; i++)
		{
			ReturnOnFalse(((CCharsImmutable*)pvData)[i].WriteString(pcFile));
		}
		return true;

	default:
		if (!UnmanagedTypeIsWritten(pcField->GetType()))
		{
			return true;
		}
		if (pcField->GetDisk() == UD_Unchecked)
		{
			return FailUncheckedField(pcField);
		}
		return WriteUnmanagedElements(pcFile, pvData, pcField->GetSizeOf(), pcField->GetDiskSizeOf(), pcField->GetDisk(), uiLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A struct nothing says is laid out the same on every build, or a float96,
// whose size and format differ between them.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::FailUncheckedField(CUnmanagedField* pcField)
{
	return gcLogger.Error2(__METHOD__, " The field [", pcField->GetName(), "] of an object of class [", ClassName(), "] isn't known to be the same on every build, so it can't be saved or loaded: see BaseLib/DataOnDisk.h.", NULL);
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::Load(CObjectReader* pcFile)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The object's fields, then what its own Load reads.  A transient object
// is never loaded: it's a logged error, with nothing read and its Load
// not called.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadManaged(CObjectReader* pcFile)
{
	uint32	uiOuterVersion;
	bool	bResult;

	if (IsTransient())
	{
		return gcLogger.Error2(__METHOD__, " Cannot load object {", ObjectToString(this), "} of class [", ClassName(), "]: it is transient.", NULL);
	}
	ReturnOnFalse(LoadEmbeddedObjectsManaged(pcFile));
	ReturnOnFalse(LoadPointers(pcFile));
	ReturnOnFalse(LoadPrimitives(pcFile));
	ReturnOnFalse(LoadUnmanaged(pcFile));
	if (!pcFile->HasBlocks())
	{
		//A file without a schema was written by the class as it is: Load reads the version it saves now.
		uiOuterVersion = pcFile->SetBlockVersion(SaveVersion());
		bResult = Load(pcFile);
		pcFile->SetBlockVersion(uiOuterVersion);
		return bResult;
	}
	return LoadSaveBlock(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// What Save wrote in a file holding its schema or a store's record: a
// block, read only if the class saves the version it was written as.
// The file's or store's classes were checked before reading
// (CObjects::CheckFileSchema, CObjects::CheckSchema), so another version
// is only a broken record.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadSaveBlock(CObjectReader* pcFile)
{
	filePos	iEnd;
	uint32	uiOuterVersion;
	uint32	uiVersion;
	bool	bResult;
	CChars	szVersions;

	ReturnOnFalse(pcFile->BeginBlock(&iEnd, &uiOuterVersion));
	uiVersion = pcFile->GetBlockVersion();
	if (uiVersion != SaveVersion())
	{
		szVersions.Init("] was written as version [");
		szVersions.Append(uiVersion);
		szVersions.Append("] but saves version [");
		szVersions.Append(SaveVersion());
		szVersions.Append("] now.");
		gcLogger.Error2(__METHOD__, " The block of class [", ClassName(), szVersions.Text(), NULL);
		szVersions.Kill();
		pcFile->EndBlock(iEnd, uiOuterVersion);
		return false;
	}
	bResult = Load(pcFile);
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " What class [", ClassName(), "] saved can't be loaded: it is damaged, or holds a value too big for this build.  The object isn't loaded.", NULL);
	}
	return pcFile->EndBlock(iEnd, uiOuterVersion) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadEmbeddedObjectsManaged(CObjectReader* pcFile)
{
	size	i;
	size	uiNumFields;

	uiNumFields = NumEmbeddedFields();
	for (i = 0; i < uiNumFields; i++)
	{
		ReturnOnFalse(GetEmbeddedField(i)->LoadManaged(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadPointers(CObjectReader* pcFile)
{
	size				uiNumFields;
	CPointerField*		pcPointerField;
	CArrayVoidPtr*		papv;
	size				i;
	CPointer*			pcPointer;
	bool				bResult;

	papv = mpcClass->GetPointerFields();
	uiNumFields = papv->NumElements();
	for (i = 0; i < uiNumFields; i++)
	{
		pcPointerField = (CPointerField*)papv->GetPtr(i);
		pcPointer = pcPointerField->GetPointer(this);
		bResult = pcFile->ReadPointer(pcPointer);
		if (!bResult)
		{
			return false;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadPrimitives(CObjectReader* pcFile)
{
	size				uiNumFields;
	CPrimitiveField**	ppacPrimitiveFields;
	CArrayVoidPtr*		papv;
	size				i;
	bool				bResult;
	CPrimitiveField*	pcPrimitiveField;
	SDataIO*			psIO;
	void*				pvPrimitive;

	papv = mpcClass->GetPrimitiveFields();
	ppacPrimitiveFields = (CPrimitiveField**)papv->GetData();
	uiNumFields = papv->NumElements();
	for (i = 0; i < uiNumFields; i++)
	{
		pcPrimitiveField = ppacPrimitiveFields[i];
		psIO = pcPrimitiveField->GetDataIO();
		pvPrimitive = pcPrimitiveField->GetValue(this);
		bResult = (((SDataTypeIO*)pvPrimitive)->*(psIO->fReader))(pcFile);

		if (!bResult)
		{
			return false;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadUnmanaged(CObjectReader* pcFile)
{
	CArrayVoidPtr*	papv;
	size			uiNumFields;
	size			i;

	papv = mpcClass->GetUnmanagedFields();
	uiNumFields = papv->NumElements();
	for (i = 0; i < uiNumFields; i++)
	{
		ReturnOnFalse(LoadUnmanagedField(pcFile, (CUnmanagedField*)papv->GetPtr(i)));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of SaveUnmanagedField.
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadUnmanagedField(CObjectReader* pcFile, CUnmanagedField* pcField)
{
	void*	pvData;
	size	uiLength;
	size	i;
	bool	bTooBig;

	pvData = pcField->GetData(this);
	uiLength = pcField->GetLength();
	switch (pcField->GetType())
	{
	case PT_String:
		for (i = 0; i < uiLength; i++)
		{
			ReturnOnFalse(((CChars*)pvData)[i].ReadString(pcFile));
		}
		return true;

	case PT_StringImmutable:
		for (i = 0; i < uiLength; i++)
		{
			ReturnOnFalse(((CCharsImmutable*)pvData)[i].ReadString(pcFile));
		}
		return true;

	case PT_Pointer:
		memset(pvData, 0, (size_t)uiLength * pcField->GetSizeOf());
		return true;

	case PT_Undefined:
	case PT_void:
		return true;

	default:
		if (pcField->GetDisk() == UD_Unchecked)
		{
			return FailUncheckedField(pcField);
		}
		if (!ReadUnmanagedElements(pcFile, pvData, pcField->GetSizeOf(), pcField->GetDiskSizeOf(), pcField->GetDisk(), uiLength, &bTooBig))
		{
			if (bTooBig)
			{
				return gcLogger.Error2(__METHOD__, " The field [", pcField->GetName(), "] of an object of class [", ClassName(), "] holds a value too big for this build: the object isn't loaded.", NULL);
			}
			return false;
		}
		return true;
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadHeapFroms(CObjectReader* pcFile)
{
	bool				bResult;
	size				i;
	size				uiNumElements;

	//The distance to the root is not loaded.  It is the one the replaced hollow had from its froms in memory (unattached if none).
	bResult = LoadEmbeddedObjectsHeapFroms(pcFile);
	ReturnOnFalse(bResult);

	bResult = pcFile->ReadSize(&uiNumElements);
	ReturnOnFalse(bResult);

	for (i = 0; i < uiNumElements; i++)
	{
		bResult = pcFile->ReadReverseDependent(NULL, this);
		ReturnOnFalse(bResult);
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::LoadEmbeddedObjectsHeapFroms(CObjectReader* pcFile)
{
	size	i;
	size	uiNumFields;

	uiNumFields = NumEmbeddedFields();
	for (i = 0; i < uiNumFields; i++)
	{
		ReturnOnFalse(GetEmbeddedField(i)->LoadHeapFroms(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CBaseObject::GetIndex(void) const
{
	return moi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsBaseObject(void) const
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The heap froms of this and of each object embedded in it (its
// GetEmbeddedObjects, this first): a CObject's embedded objects, a
// CHollowObject's hollow ones, nothing else for a collection.
//
//////////////////////////////////////////////////////////////////////////
size CBaseObject::NumHeapFroms(void)
{
	size	i;
	size	uiNumEmbedded;
	size	uiCount;

	uiCount = 0;
	uiNumEmbedded = NumEmbedded();
	for (i = 0; i < uiNumEmbedded; i++)
	{
		uiCount += GetEmbeddedObject(i)->CEmbeddedObject::NumHeapFroms();
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The stack froms of this and of each object embedded in it, as
// NumHeapFroms.
//
//////////////////////////////////////////////////////////////////////////
size CBaseObject::NumStackFroms(void)
{
	size	i;
	size	uiNumEmbedded;
	size	uiCount;

	uiCount = 0;
	uiNumEmbedded = NumEmbedded();
	for (i = 0; i < uiNumEmbedded; i++)
	{
		uiCount += GetEmbeddedObject(i)->CEmbeddedObject::NumStackFroms();
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The stack froms NumStackFroms counts.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::GetStackFroms(CArrayStackPointerE32* papcFroms)
{
	size	i;
	size	uiNumEmbedded;

	uiNumEmbedded = NumEmbedded();
	for (i = 0; i < uiNumEmbedded; i++)
	{
		GetEmbeddedObject(i)->CEmbeddedObject::GetStackFroms(papcFroms);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CBaseObject::NumEmbedded(void) const
{
	return muiNumEmbedded;
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer says which embedded object it points to in 16 bits.  More than
// that is an error, and only those that fit can be pointed to.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::SetNumEmbedded(size uiNumEmbedded)
{
	if (uiNumEmbedded > MAX_UINT16)
	{
		gcLogger.Error2(__METHOD__, " Object {", ObjectToString(this), "} has [", SizeToString(uiNumEmbedded), "] embedded objects; a pointer can say which of at most 65535.", NULL);
		uiNumEmbedded = MAX_UINT16;
	}
	muiNumEmbedded = (uint16)uiNumEmbedded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjects* CBaseObject::GetObjectsThisIn(void)
{
	CBaseObject*	pcBaseObject;
	CObjects*		pcObjects;

	pcBaseObject = GetEmbeddingContainer();
	pcObjects = pcBaseObject->mpcObjectsThisIn;
	return pcObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClasses* CBaseObject::GetClasses(void)
{
	CObjects*	pcObjects;

	pcObjects = GetObjects();
	if (pcObjects)
	{
		return pcObjects->GetClasses();
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::HasClass(void) const
{
	return FixBool(AtomicLoadShort((uint16*)&muiFlags) & OBJECT_FLAGS_CALLED_CLASS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsInitialised(void)
{
	return FixBool(GetFlags() & OBJECT_FLAGS_CALLED_INIT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClass* CBaseObject::GetClass(void) const
{
	return mpcClass;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::FailHasClassFlag(const char* szMethod)
{
	return gcLogger.Error2(szMethod, " Object {", ObjectToString(this), "} does not have Class initialised.  Call PreInit() first in Init().", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::FailHasClassField(const char* szMethod)
{
	return gcLogger.Error2(szMethod, " Object {", ObjectToString(this), "} does not have Class field set.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CBaseObject::GetName(void) const
{
	return mon.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsNamed(const char* szName)
{
	if (StrEmpty(szName))
	{
		return false;
	}
	else
	{
		return mon.Equals(szName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::HasNes(void) const
{
	return mpcClass->HasNes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::GetNesPointerToThis(CArrayEmbeddedObjectPtrE8* papNesObjectsPointingToThis)
{
	size				i;
	size				iNumEmbedded;
	CEmbeddedObject*	pcEmbedded;
	CEmbeddedObject*	pcNesObject;
	size				iStart;

	iNumEmbedded = NumEmbedded();
	for (i = 0; i < iNumEmbedded; i++)
	{
		pcEmbedded = GetEmbeddedObject(i);
		iStart = 0;
		for (;;)
		{
			pcNesObject = pcEmbedded->GetNesPointerFrom(&iStart);
			if (pcNesObject)
			{
				papNesObjectsPointingToThis->Add(pcNesObject);
				continue;
			}
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::IsNesPointedTo(void)
{
	//Returns true if another Object has a Nes pointer to this or to an Object embedded in this.

	size	i;
	size	iNumEmbedded;
	size	iStart;

	iNumEmbedded = NumEmbedded();
	for (i = 0; i < iNumEmbedded; i++)
	{
		iStart = 0;
		if (GetEmbeddedObject(i)->GetNesPointerFrom(&iStart))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBaseObject::HasNesPointerToThis(CEmbeddedObject* pcBaseObject)
{
	CArrayVoidPtr*	papPointerFields;
	CPointerField*	pcPointerField;
	size			iNumFields;
	size			i;
	CPointer*		pcPointer;

	papPointerFields = mpcClass->GetPointerFields();
	iNumFields = papPointerFields->NumElements();
	for (i = 0; i < iNumFields; i++)
	{
		pcPointerField = (CPointerField*)papPointerFields->GetPtr(i);
		if (pcPointerField->IsDoNotFreePointedTo())
		{
			pcPointer = pcPointerField->GetPointer(this);
			if (pcPointer->IsEqual(pcBaseObject))
			{
				return true;
			}
		}
	}

	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Nes(CPointerField* pcField)
{
	pcField->DoNotFreePointedTo(true);
	mpcClass->Nes();
}


//////////////////////////////////////////////////////////////////////////
//
// Called from a class's Class(): its objects are transient, made while
// the program runs and never saved (see IsTransient).  A subclass is
// transient too when its Class() calls its base's.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Transient(void)
{
	mpcClass->Transient();
}


//////////////////////////////////////////////////////////////////////////
//
// Called from a class's Class(): the class is to be deleted from the
// source once the stores holding it have been evolved.  Its objects
// load, and saving one is a logged error that fails the save, so no new
// one is stored.  A subclass is deprecated too when its Class() calls
// its base's: it can't outlive its base.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Deprecated(void)
{
	mpcClass->Deprecated();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::DeclaredBy(const char* szClassName)
{
	if (mpcClass == NULL)
	{
		FailHasClassField(__METHOD__);
		return;
	}
	mpcClass->DeclaredBy(szClassName);
}


//////////////////////////////////////////////////////////////////////////
//
// A field declared as a CPointer, which points to any object: it has no
// class it's declared to point to (M_Pointer on a Ptr<M> is the template
// one, in Pointer.h).
//
//////////////////////////////////////////////////////////////////////////
CPointerField* CBaseObject::DeclaredPointer(CPointer& pPointer, const char* szFieldName)
{
	return Pointer(pPointer.This(), szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::DeclaredTransientPointer(CPointer& pPointer, const char* szFieldName)
{
	TransientPointer(pPointer.This(), szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointerField* CBaseObject::Pointer(CPointer* ppPointer, const char* szFieldName)
{
	if (mpcClass == NULL)
	{
		FailHasClassField(__METHOD__);
		return NULL;
	}
	return mpcClass->Pointer(this, ppPointer, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CWeakPointerField* CBaseObject::WeakPointer(CWeakPointer* pcPointer, const char* szFieldName)
{
	if (mpcClass == NULL)
	{
		FailHasClassField(__METHOD__);
		return NULL;
	}
	return mpcClass->WeakPointer(this, pcPointer, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObjectField* CBaseObject::Embedded(CBaseObject* pcObject, const char* szFieldName)
{
	if (mpcClass == NULL)
	{
		FailHasClassField(__METHOD__);
		return NULL;
	}
	return mpcClass->Embedded(this, pcObject, szFieldName);
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer field that may point at a transient object (M_TransientPointer).
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::TransientPointer(CPointer* ppPointer, const char* szFieldName)
{
	CPointerField*	pcField;

	pcField = Pointer(ppPointer, szFieldName);
	if (pcField)
	{
		pcField->Transient();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An embedded collection whose members may be transient (M_TransientEmbedded).
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::TransientEmbedded(CBaseObject* pcObject, const char* szFieldName)
{
	CEmbeddedObjectField*	pcField;

	pcField = Embedded(pcObject, szFieldName);
	if (pcField)
	{
		pcField->Transient();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPrimitiveField* CBaseObject::Primitive(Int8* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(UInt8* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Int16* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(UInt16* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Int32* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(UInt32* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Int64* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(UInt64* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Bool* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Float32* pcPrimitive, const char* szFieldName)	{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Float64* pcPrimitive, const char* szFieldName)	{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Char8* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }
CPrimitiveField* CBaseObject::Primitive(Char16* pcPrimitive, const char* szFieldName)		{ if (mpcClass == NULL) { FailHasClassField(__METHOD__); return NULL; } else return mpcClass->Primitive(this, pcPrimitive, szFieldName); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::UnmanagedInt8(int8* pc, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt8(this, pc, szFieldName); };
void CBaseObject::UnmanagedInt8(int8* pac, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt8(this, pac, uiLength, szFieldName); };
void CBaseObject::UnmanagedInt16(int16* pi, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt16(this, pi, szFieldName); };
void CBaseObject::UnmanagedInt16(int16* pai, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt16(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedInt32(int32* pi, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt32(this, pi, szFieldName); };
void CBaseObject::UnmanagedInt32(int32* pai, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt32(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedInt64(int64* pi, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt64(this, pi, szFieldName); };
void CBaseObject::UnmanagedInt64(int64* pai, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedInt64(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedSInt(int* pi, const char* szFieldName)							{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedSInt(this, pi, szFieldName); };
void CBaseObject::UnmanagedSInt(int* pai, size uiLength, const char* szFieldName)			{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedSInt(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedUInt8(uint8* pc, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt8(this, pc, szFieldName); };
void CBaseObject::UnmanagedUInt8(uint8* pac, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt8(this, pac, uiLength, szFieldName); };
void CBaseObject::UnmanagedUInt16(uint16* pi, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt16(this, pi, szFieldName); };
void CBaseObject::UnmanagedUInt16(uint16* pai, size uiLength, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt16(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedUInt32(uint32* pi, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt32(this, pi, szFieldName); };
void CBaseObject::UnmanagedUInt32(uint32* pai, size uiLength, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt32(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedUInt64(uint64* pi, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt64(this, pi, szFieldName); };
void CBaseObject::UnmanagedUInt64(uint64* pai, size uiLength, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUInt64(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedSUInt(uint* pi, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedSUInt(this, pi, szFieldName); };
void CBaseObject::UnmanagedSUInt(uint* pai, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedSUInt(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedSize(size* pi, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedSize(this, pi, szFieldName); };
void CBaseObject::UnmanagedSize(size* pai, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedSize(this, pai, uiLength, szFieldName); };
void CBaseObject::UnmanagedLSize(lsize* pi, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedLSize(this, pi, szFieldName); };
void CBaseObject::UnmanagedFloat(float32* pf, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedFloat(this, pf, szFieldName); }
void CBaseObject::UnmanagedFloat(float32* paf, size uiLength, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedFloat(this, paf, uiLength, szFieldName); }
void CBaseObject::UnmanagedFloat(float64* pf, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedFloat(this, pf, szFieldName); }
void CBaseObject::UnmanagedFloat(float64* paf, size uiLength, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedFloat(this, paf, uiLength, szFieldName); }
void CBaseObject::UnmanagedFloat(float128* pf, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedFloat(this, pf, szFieldName); }
void CBaseObject::UnmanagedFloat(float128* paf, size uiLength, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedFloat(this, paf, uiLength, szFieldName); }
void CBaseObject::UnmanagedChar(char8* pc, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedChar(this, pc, szFieldName); }
void CBaseObject::UnmanagedChar(char8* pac, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedChar(this, pac, uiLength, szFieldName); }
void CBaseObject::UnmanagedChar(char16* pc, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedChar(this, pc, szFieldName); }
//noinspection DuplicatedCode: an overload for each type of character, as every type of field here has its own.
void CBaseObject::UnmanagedChar(char16* pac, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedChar(this, pac, uiLength, szFieldName); }
void CBaseObject::UnmanagedBool(bool* pb, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedBool(this, pb, szFieldName); }
void CBaseObject::UnmanagedBool(bool* pab, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedBool(this, pab, uiLength, szFieldName); }

void CBaseObject::UnmanagedEnum(void* pe, size uiSizeof, bool bSigned, const char* szFieldName)	{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedEnum(this, pe, uiSizeof, bSigned, szFieldName); }
void CBaseObject::UnmanagedEnumSize(size* pe, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedEnumSize(this, pe, szFieldName); }

void CBaseObject::UnmanagedString(CChars* pcChars, const char* szFieldName)				{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedString(this, pcChars, szFieldName); };
void CBaseObject::UnmanagedString(CCharsImmutable* pcChars, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedString(this, pcChars, szFieldName); };
void CBaseObject::UnmanagedNumber(CNumber* pcNumber, const char* szFieldName)				{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedNumber(this, pcNumber, szFieldName); };
void CBaseObject::UnmanagedDate(CDate* pcDate, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedDate(this, pcDate, szFieldName); };

void CBaseObject::UnmanagedData(void* pv, size uiSizeof, size uiFileSize, size uiNumSizes, const char* szFieldName)			{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedData(this, pv, uiSizeof, uiFileSize, uiNumSizes, szFieldName); };
void CBaseObject::UnmanagedUnknown(void* pv, size uiSizeof, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedUnknown(this, pv, uiSizeof, szFieldName); };
void CBaseObject::UnmanagedPointer(void** pv, const char* szFieldName)					{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->UnmanagedPointer(this, pv, szFieldName); };

void CBaseObject::Unmanaged2Float(SFloat32Vec2* pf, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged2Float(this, pf, szFieldName); }
void CBaseObject::Unmanaged2Float(SFloat32Vec2* pf, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged2Float(this, pf, uiLength, szFieldName); }
void CBaseObject::Unmanaged3Float(SFloat32Vec3* pf, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged3Float(this, pf, szFieldName); }
void CBaseObject::Unmanaged3Float(SFloat32Vec3* pf, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged3Float(this, pf, uiLength, szFieldName); }
void CBaseObject::Unmanaged4Float(SFloat32Vec4* pf, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged4Float(this, pf, szFieldName); }
void CBaseObject::Unmanaged4Float(SFloat32Vec4* pf, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged4Float(this, pf, uiLength, szFieldName); }
void CBaseObject::Unmanaged4x4Float(SFloat4x4* pf, const char* szFieldName)						{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged4x4Float(this, pf, szFieldName); }
void CBaseObject::Unmanaged4x4Float(SFloat4x4* pf, size uiLength, const char* szFieldName)		{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged4x4Float(this, pf, uiLength, szFieldName); }

void CBaseObject::Unmanaged2Int(SInt32Vec2* pf, const char* szFieldName)							{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged2Int(this, pf, szFieldName); }
void CBaseObject::Unmanaged2Int(SInt32Vec2* pf, size uiLength, const char* szFieldName)			{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged2Int(this, pf, uiLength, szFieldName); }
void CBaseObject::Unmanaged3Int(SInt32Vec3* pf, const char* szFieldName)							{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged3Int(this, pf, szFieldName); }
void CBaseObject::Unmanaged3Int(SInt32Vec3* pf, size uiLength, const char* szFieldName)			{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged3Int(this, pf, uiLength, szFieldName); }
void CBaseObject::Unmanaged4Int(SInt32Vec4* pf, const char* szFieldName)							{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged4Int(this, pf, szFieldName); }
void CBaseObject::Unmanaged4Int(SInt32Vec4* pf, size uiLength, const char* szFieldName)			{ if (mpcClass == NULL) FailHasClassField(__METHOD__); else mpcClass->Unmanaged4Int(this, pf, uiLength, szFieldName); }

