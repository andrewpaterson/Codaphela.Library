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
#include "Objects.h"
#include "ObjectWriter.h"
#include "ObjectReader.h"
#include "ArrayCommonObject.h"
#include "ObjectsLock.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CArrayCommonObject::~CArrayCommonObject()
{
	//Only called for an object on the stack.
	DestructOnStack(__METHOD__, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::Init(bool bUnique, bool bIgnoreNull, bool bPreserveOrder, bool bSortPointers)
{
	PreInit();
	CCollection::Init();

	//A collection of objects that sorts them sorts them by index: an object loaded in place of its hollow keeps its place.
	mcArray.Init(CArrayCommonUnknown::Flags(false, false, bUnique, bIgnoreNull, bPreserveOrder, bSortPointers) | (bSortPointers ? ARRAY_COMMON_SORT_BY_INDEX : 0));
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::Class(void)
{
	CCollection::Class();
	U_Unknown(CArrayCommonUnknown, mcArray);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::PreFields(void)
{
	CCollection::PreFields();
	mcArray._Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::FreePointers(void)
{
	CBaseObject::FreePointers();
	KillMemberLocations();
	mcArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::UnsafeRemove(CBaseObject* pcObject)
{
	OBJECTS_INSIDE();

	//This is a test method.
	if (pcObject)
	{
		if (RemoveCopies(pcObject))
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
void CArrayCommonObject::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Save(CObjectWriter* pcFile)
{
	size				i;
	size				uiNumElements;
	CEmbeddedObject*	pcPointedTo;

	//Saved in order, and so read back in order: its members keep their indexes.
	EnsureSorted();
	ReturnOnFalse(mcArray.WriteArrayHeader(pcFile));

	uiNumElements = mcArray.UnsafeNumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcPointedTo = (CEmbeddedObject*)mcArray.UnsafeGet(i);
		ReturnOnFalse(pcFile->WriteDependent(pcPointedTo));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Load(CObjectReader* pcFile)
{
	size				i;
	size				uiKept;
	uint16				iFlags;
	size				uiNumElements;
	CEmbeddedObject**	pcPointedTo;
	bool				bMissing;

	KillMemberLocations();
	ReturnOnFalse(mcArray.ReadArrayHeader(pcFile, &iFlags, &uiNumElements));

	//An element whose object is gone is left out, as it is when an object in memory is destroyed.
	uiKept = 0;
	for (i = 0; i < uiNumElements; i++)
	{
		pcPointedTo = (CEmbeddedObject**)mcArray.UnsafeGetPointer(uiKept);
		if (!pcFile->ReadDependent(pcPointedTo, this, &bMissing))
		{
			//The elements read so far are let go with the array, as any array's are.
			mcArray.DropUnread(uiKept + 1);
			return false;
		}
		uiKept += bMissing ? 0 : 1;
	}
	if (uiKept != uiNumElements)
	{
		mcArray.DropUnread(uiKept);
	}

	mcArray.PostLoadPointers(iFlags);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::Sort(void)
{
	mcArray.Sort();
}


//////////////////////////////////////////////////////////////////////////
//
// Only a set sorted by pointer is put back in order: an array keeps the
// order its objects were added in.
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::EnsureSorted(void)
{
	if (mcArray.IsMustSort() && !mcArray.IsSorted())
	{
		Sort();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::IsSorted(void) const
{
	return mcArray.IsSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::CalculateIsSorted(void)
{
	return mcArray.CalculateIsSorted();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::IsMustSort(void) const
{
	return mcArray.IsMustSort();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Add(CPointer& pObject)
{
	CEmbeddedObject*	pcObject;

	pcObject = pObject.Object();
	return Add(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Add(CEmbeddedObject* pcObject)
{
	OBJECTS_WRITE();

	bool				bAdded;

	EnsureSorted();

	bAdded = mcArray.Add(pcObject);
	if (bAdded)
	{
		MemberAdded(pcObject, mcArray.UnsafeNumElements() - 1);
		AddObjectFrom(pcObject, true);
	}
	return bAdded;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds each of pcArray's objects.  True if every one was added: a unique
// array refuses those it has already.  There is nothing to add from NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::AddAll(CArrayCommonObject* pcArray)
{
	OBJECTS_WRITE();

	CArrayEmbeddedObjectPtr		apcObjects;
	CEmbeddedObject*			pcObject;
	size						i;
	size						uiNumElements;
	bool						bIgnoreNull;
	bool						bAllAdded;

	if (pcArray == NULL)
	{
		gcLogger.Error2(__METHOD__, " Cannot add all of a NULL array.", NULL);
		return false;
	}

	//Every slot is looked at: an array that ignores NULLs has them where objects were removed, and they aren't objects.
	//They are copied first as adding can move them (a sorted array, or pcArray being this).
	apcObjects.Init();
	bIgnoreNull = pcArray->mcArray.IsIgnoreNull();
	uiNumElements = pcArray->mcArray.UnsafeNumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcObject = (CEmbeddedObject*)pcArray->mcArray.UnsafeGet(i);
		if ((pcObject != NULL) || !bIgnoreNull)
		{
			apcObjects.Add(pcObject);
		}
	}

	bAllAdded = true;
	uiNumElements = apcObjects.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		bAllAdded &= Add(apcObjects.GetPtr(i));
	}
	apcObjects.Kill();
	return bAllAdded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Set(size iIndex, CPointer& pObject)
{
	OBJECTS_WRITE();

	CBaseObject*		pcPointedTo;
	CEmbeddedObject*	pvObject;

	if (iIndex >= mcArray.UnsafeNumElements())
	{
		return false;
	}

	EnsureSorted();

	pvObject = pObject.Object();
	pcPointedTo = (CBaseObject*)mcArray.UnsafeGet(iIndex);
	if (!mcArray.Set(iIndex, pvObject))
	{
		return false;
	}

	MemberRemoved(pcPointedTo, iIndex);
	MemberAdded(pvObject, iIndex);
	return ReplaceObjectFrom(pvObject, pcPointedTo);
}


//////////////////////////////////////////////////////////////////////////
//
// The element at iIndex, loaded if it is a hollow (the load points the
// element at the object).  Read whole: a load on another thread may be
// rewriting it.  NULL for a NULL element, or a hollow that can't be
// loaded, which is left as it is to try again.
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObject* CArrayCommonObject::Dereference(size iIndex)
{
	CEmbeddedObject*	pcObject;
	CEmbeddedObject*	pcLoaded;

	pcObject = (CEmbeddedObject*)mcArray.UnsafeGet(iIndex);
	if (pcObject == NULL)
	{
		return NULL;
	}

	pcLoaded = pcObject->Dehollow();
#ifdef _DEBUG
	if ((pcLoaded != NULL) && (pcLoaded != pcObject) && (mcArray.UnsafeGet(iIndex) != pcLoaded))
	{
		gcLogger.Error2(__METHOD__, " A collection's hollow element wasn't pointed at what the hollow was loaded as.", NULL);
	}
#endif // _DEBUG
	return pcLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::GrowTo(size iNumElements)
{
	mcArray.GrowTo(iNumElements);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Remove(CPointer& pObject)
{
	CEmbeddedObject*	pcObject;

	if (pObject.IsNotNull())
	{
		pcObject = pObject.Object();
		return Remove(pcObject);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Remove(CEmbeddedObject* pcObject)
{
	OBJECTS_WRITE();

	size	uiRemoved;

	if (pcObject)
	{
		EnsureSorted();

		//Removes every copy of the Object in the array.
		uiRemoved = RemoveCopies(pcObject);
		if (uiRemoved != 0)
		{
			return RemoveObjectCopiesTryFree(pcObject, uiRemoved, true);
		}
		return gcLogger.Error2(__METHOD__, " Could not remove Object {", ObjectToString(pcObject), "} from Array {", ObjectToString(this), "}.", NULL);
	}
	return gcLogger.Error2(__METHOD__, " Could not remove Object {NULL} from Array {", ObjectToString(this), "}.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Called by KillInternal and RemoveAll (bFree), and when killed with the
// objects around it.
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::ClearPointerTos(bool bFree)
{
	OBJECTS_INSIDE();

	CBaseObject*	pcPointedTo;
	size			i;
	size			uiNumElements;
	bool			bResult;

	bResult = true;
	KillMemberLocations();
	uiNumElements = mcArray.UnsafeNumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		//The object leaves the array before it is freed, as in Set.  Freeing a later object can walk back through the
		//array and mustn't find the ones already freed.
		pcPointedTo = UnsafeGetObject(i);
		mcArray.UnsafeSet(i, NULL);
		if (bFree)
		{
			bResult &= RemoveObjectTryFree(pcPointedTo, false);
		}
		else
		{
			bResult &= UnlinkFromUnlessFreed(pcPointedTo);
		}
	}
	mcArray.ReInit();
	return bResult;  // This can return an error but ClearPointerTos callers don't handle it.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayCommonObject::NumElements(void)
{
	return mcArray.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::IsEmpty(void)
{
	return mcArray.IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayCommonObject::NonNullElements(void)
{
	return mcArray.UnsafeNonNullElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayCommonObject::BaseNumPointerTos(void)
{
	CBaseObject*	pcPointedTo;
	size			i;
	size			iCount;
	size			uiNumElements;

	uiNumElements = mcArray.UnsafeNumElements();
	iCount = 0;
	for (i = 0; i < uiNumElements; i++)
	{
		pcPointedTo = (CBaseObject*)mcArray.UnsafeGet(i);
		if (pcPointedTo)
		{
			iCount++;
		}
	}

	//The count of what is there is right either way: a NonNullElements that differs is the array's mistake.
	uiNumElements = NonNullElements();
	if (iCount != uiNumElements)
	{
		gcLogger.Error2(__METHOD__, " NumPointerTos [", SizeToString(iCount), "] should equal NonNullElements [", SizeToString(uiNumElements), "].", NULL);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::RemovePointerTo(CEmbeddedObject* pcTo)
{
	RemoveCopies(pcTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::BaseGetPointerTos(CArrayEmbeddedObjectPtr* papcTos)
{
	CEmbeddedObject*	pcPointedTo;
	size				i;
	size				uiNumElements;
	size				uiFirst;

	uiFirst = papcTos->NumElements();
	uiNumElements = mcArray.UnsafeNumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcPointedTo = (CBaseObject*)mcArray.UnsafeGet(i);
		if (pcPointedTo)
		{
			papcTos->Add(pcPointedTo);
		}
	}
	KeepWorkersOwnTos(papcTos, uiFirst);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBaseObject* CArrayCommonObject::UnsafeGetObject(size iIndex)
{
	return (CBaseObject*)mcArray.UnsafeGet(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CArrayCommonObject::RemapPointerTos(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew)
{
	OBJECTS_INSIDE();

	size				iCount;
	size				i;
	size				uiNumElements;
	CPointerLocations*	pcLocations;

	if (pcOld == pcNew)
	{
		return 0;
	}

	iCount = 0;
	pcLocations = GetMemberLocations();
	if (pcLocations == NULL)
	{
		uiNumElements = mcArray.UnsafeNumElements();
		for (i = 0; i < uiNumElements; i++)
		{
			if (mcArray.UnsafeGet(i) == pcOld)
			{
				mcArray.UnsafeSet(i, pcNew);
				iCount++;
			}
		}
	}
	else
	{
		iCount = RemapLocatedMember(pcOld, pcNew);
	}

	if (iCount > 0)
	{
		mcArray.PointerReplaced(pcOld, pcNew);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObject* CArrayCommonObject::GetEmbeddedObject(size iIndex)
{
	if (iIndex == 0)
	{
		return this;
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CArrayCommonObject::StartIteration(SSetIterator* psIter, bool* pbExists)
{
	CBaseObject*	pcObject;
	CPointer		pObject;
	bool			bExists;

	EnsureSorted();

	bExists = mcArray.StartIteration(psIter, (CUnknown**)&pcObject);
	SafeAssign(pbExists, bExists);
	pObject.AssignObject(pcObject);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CArrayCommonObject::Iterate(SSetIterator* psIter, bool* pbExists)
{
	CBaseObject*	pcObject;
	CPointer		pObject;
	bool			bExists;

	bExists = mcArray.Iterate(psIter, (CUnknown**)&pcObject);
	SafeAssign(pbExists, bExists);
	pObject.AssignObject(pcObject);
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::TouchAll(void)
{
	OBJECTS_WRITE();

	CBaseObject*	pcObject;
	CPointer		pObject;
	size			i;
	size			uiNumElements;

	uiNumElements = mcArray.UnsafeNumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		//Assigned, not AssignObject: the stack from given to the previous object must go with it.
		pcObject = (CBaseObject*)mcArray.UnsafeGet(i);
		pObject = pcObject;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::KillAll(void)
{
	OBJECTS_WRITE();

	//Killing an Object removes it from this array (and can kill other Objects in it) so always look for the first Object left.

	CBaseObject*	pcObject;
	size			i;
	size			uiStart;
	size			uiNumElements;

	uiStart = 0;
	for (;;)
	{
		pcObject = NULL;
		uiNumElements = mcArray.UnsafeNumElements();
		for (i = uiStart; i < uiNumElements; i++)
		{
			pcObject = (CBaseObject*)mcArray.UnsafeGet(i);
			if (pcObject)
			{
				break;
			}
		}

		if (pcObject == NULL)
		{
			return;
		}

		pcObject->Kill();

		//If the Object was not removed from this array skip over it.
		if ((i < mcArray.UnsafeNumElements()) && (mcArray.UnsafeGet(i) == pcObject))
		{
			uiStart = i + 1;
		}
		else
		{
			uiStart = i;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::InsertAt(size iIndex, CPointer& pObject)
{
	CEmbeddedObject* pcObject;

	EnsureSorted();

	pcObject = pObject.Object();
	return InsertAt(iIndex, pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::InsertAt(size iIndex, CEmbeddedObject* pcObject)
{
	OBJECTS_WRITE();

	bool				bResult;

	EnsureSorted();

	bResult = mcArray.Insert(iIndex, pcObject);
	if (bResult)
	{
		MemberAdded(pcObject, iIndex);
		AddObjectFrom(pcObject, true);
	}
	return bResult;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::RemoveAt(size iIndex)
{
	OBJECTS_WRITE();

	CEmbeddedObject*	pcObject;

	if (iIndex < mcArray.UnsafeNumElements())
	{
		EnsureSorted();

		pcObject = UnsafeGetObject(iIndex);
		if (!mcArray.Remove(iIndex))
		{
			return false;
		}

		MemberRemoved(pcObject, iIndex);
		return RemoveObjectTryFree(pcObject, true);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::RemoveEnd(size iIndexInclusive)
{
	OBJECTS_WRITE();

	size						uiNumElements;
	size						i;
	CEmbeddedObject*			pcObject;
	bool						bResult;
	CArrayEmbeddedObjectPtr		apcRemoved;

	EnsureSorted();

	uiNumElements = mcArray.UnsafeNumElements();
	if (iIndexInclusive >= uiNumElements)
	{
		return false;
	}

	//The members are taken out of the array before any is let go of (as RemoveAt does), so none is freed while the
	//array still holds it.  Every one is let go of, even after one fails.
	apcRemoved.Init();
	for (i = iIndexInclusive; i < uiNumElements; i++)
	{
		pcObject = UnsafeGetObject(i);
		MemberRemoved(pcObject, i);
		apcRemoved.Add(pcObject);
	}
	mcArray.RemoveEnd(iIndexInclusive);

	bResult = true;
	uiNumElements = apcRemoved.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		bResult &= RemoveObjectTryFree(apcRemoved.GetPtr(i), false);
	}
	apcRemoved.Kill();

#ifdef _DEBUG
	ValidateObjectsConsistency(true);
#endif // _DEBUG
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::RemoveAll(CArrayCommonObject* pcArray)
{
	OBJECTS_WRITE();

	CBaseObject*	pcPointedTo;
	bool			bResult;
	SSetIterator	sIter;
	bool			bExists;
	CPointer		pObject;
	size			uiRemoved;

	bResult = true;
	if (pcArray == this)
	{
		return RemoveAll();
	}
	if (!pcArray->IsEmpty())
	{
		EnsureSorted();

		pObject = pcArray->StartIteration(&sIter, &bExists);
		while (bExists)
		{
			pcPointedTo = pObject.BaseObject();
			if (pcPointedTo)
			{
				uiRemoved = RemoveCopies(pcPointedTo);
				if (uiRemoved != 0)
				{
					bResult &= RemoveObjectCopiesTryFree(pcPointedTo, uiRemoved, false);
				}
			}
			pObject = pcArray->Iterate(&sIter, &bExists);
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::RemoveAll(void)
{
	return CCollection::RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::Contains(CPointer& pObject)
{
	CEmbeddedObject* pcObject;

	EnsureSorted();

	pcObject = pObject.Object();
	return mcArray.Contains(pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
// Takes every copy of pcObject out of the array (the caller looks after
// its froms).  Returns how many there were: 0 if it wasn't there.
// Where removing leaves a NULL behind the copies are found from the member
// locations; elsewhere removing shifts the elements after it along anyway.
//
//////////////////////////////////////////////////////////////////////////
size CArrayCommonObject::RemoveCopies(CEmbeddedObject* pcObject)
{
	OBJECTS_INSIDE();

	CPointerLocations*			pcLocations;
	SPointerLocationsIterator	sIter;
	ptr							uiIndex;
	size						uiRemoved;

	if (!mcArray.IsIgnoreNull())
	{
		pcLocations = CurrentMemberLocations();
		if (pcLocations != NULL)
		{
			while (pcLocations->StartIteration(&sIter, pcObject, &uiIndex))
			{
				pcLocations->Remove(pcObject, uiIndex);
			}
		}
		return mcArray.Remove(pcObject);
	}

	pcLocations = GetMemberLocations();
	if (pcLocations == NULL)
	{
		return mcArray.Remove(pcObject);
	}

	uiRemoved = RemoveLocatedMember(pcObject);
	mcArray.CleanNullsIfNecessary();
	return uiRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::CanLocateMembers(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where each member is: its index.
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::AddMemberLocations(CPointerLocations* pcLocations)
{
	size				i;
	size				uiNumElements;
	CEmbeddedObject*	pcMember;

	uiNumElements = mcArray.UnsafeNumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcMember = (CEmbeddedObject*)mcArray.UnsafeGet(i);
		if (pcMember != NULL)
		{
			pcLocations->Add(pcMember, i);
		}
	}
	mcArray.ClearSlotsMoved();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::IsMemberAt(CEmbeddedObject* pcMember, ptr uiLocation)
{
	if (uiLocation >= mcArray.UnsafeNumElements())
	{
		return false;
	}
	return mcArray.UnsafeGet((size)uiLocation) == pcMember;
}


//////////////////////////////////////////////////////////////////////////
//
// Only an array that ignores NULLs is removed from by location: a NULL is
// left in the slot, so nothing else moves.
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::RemoveMemberAt(ptr uiLocation)
{
	mcArray.Remove((size)uiLocation, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::ReplaceMemberAt(ptr uiLocation, CEmbeddedObject* pcMember)
{
	mcArray.UnsafeSet((size)uiLocation, pcMember);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CArrayCommonObject::HaveMembersMoved(void)
{
	return mcArray.HaveSlotsMoved();
}


//////////////////////////////////////////////////////////////////////////
//
// The member locations if they are kept and none have moved, without
// making them.
//
//////////////////////////////////////////////////////////////////////////
CPointerLocations* CArrayCommonObject::CurrentMemberLocations(void)
{
	if (HaveMembersMoved())
	{
		return NULL;
	}
	return mpcMemberLocations;
}


//////////////////////////////////////////////////////////////////////////
//
// pcMember was put at uiIndex without moving any other member.
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::MemberAdded(CEmbeddedObject* pcMember, size uiIndex)
{
	CPointerLocations*	pcLocations;

	pcLocations = CurrentMemberLocations();
	if ((pcLocations != NULL) && (pcMember != NULL))
	{
		pcLocations->Add(pcMember, uiIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcMember was taken from uiIndex without moving any other member.
//
//////////////////////////////////////////////////////////////////////////
void CArrayCommonObject::MemberRemoved(CEmbeddedObject* pcMember, size uiIndex)
{
	CPointerLocations*	pcLocations;

	pcLocations = CurrentMemberLocations();
	if ((pcLocations != NULL) && (pcMember != NULL))
	{
		pcLocations->Remove(pcMember, uiIndex);
	}
}

