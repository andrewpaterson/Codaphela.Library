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
#include "BaseLib/LogString.h"
#include "BaseLib/SystemAllocator.h"
#include "Objects.h"
#include "ObjectWriter.h"
#include "ObjectReader.h"
#include "IndexObject.h"
#include "ObjectsLock.h"


//Where a member of an index is: a copy of its key.
struct SIndexMemberKey
{
	size	uiKeySize;
	uint8	auiKey[1];
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SIndexMemberKey* NewIndexMemberKey(uint8* puiKey, size uiKeySize)
{
	SIndexMemberKey*	psKey;

	psKey = (SIndexMemberKey*)gcSystemAllocator.Malloc(sizeof(SIndexMemberKey) + uiKeySize);
	if (psKey == NULL)
	{
		gcLogger.Error2(__METHOD__, " Could not allocate a member's key.", NULL);
		return NULL;
	}
	psKey->uiKeySize = uiKeySize;
	memcpy(psKey->auiKey, puiKey, uiKeySize);
	return psKey;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsIndexMemberKey(SIndexMemberKey* psKey, uint8* puiKey, size uiKeySize)
{
	return (psKey->uiKeySize == uiKeySize) && (memcmp(psKey->auiKey, puiKey, uiKeySize) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexObject::~CIndexObject()
{
	//Only called for an object on the stack.
	DestructOnStack(__METHOD__, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::Init(EIndexKeyReverse eKeyReverse)
{
	PreInit();
	CCollection::Init();
	mcIndex.Init(false, true, eKeyReverse);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::Class(void)
{
	CCollection::Class();

	U_Unknown(CIndexUnknown, mcIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::Put(const char* szKey, const CPointer& pObject)
{
	size	uiLength;

	uiLength = StrLen(szKey);
	return Put((uint8*)szKey, uiLength, pObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::Put(uint8* puiKey, size iKeySize, const CPointer& pObject)
{
	OBJECTS_WRITE();

	CBaseObject*		pcPointedTo;
	CEmbeddedObject*	pvObject;

	pvObject = pObject.Object();
	pcPointedTo = (CBaseObject*)mcIndex.Get(puiKey, iKeySize);
	if (!mcIndex.Put(puiKey, iKeySize, pvObject))
	{
		return false;
	}

	RemoveMemberKey(pcPointedTo, puiKey, iKeySize);
	AddMemberKey(pvObject, puiKey, iKeySize);
	return ReplaceObjectFrom(pvObject, pcPointedTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::Remove(const char* szKey)
{
	size	uiLength;

	uiLength = StrLen(szKey);
	return Remove((uint8*)szKey, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::Remove(uint8* puiKey, size iKeySize)
{
	OBJECTS_WRITE();

	CBaseObject*	pcPointedTo;

	pcPointedTo = (CBaseObject*)mcIndex.Get(puiKey, iKeySize);
	if (!mcIndex.Remove(puiKey, iKeySize))
	{
		return false;
	}

	RemoveMemberKey(pcPointedTo, puiKey, iKeySize);
	return RemoveObjectTryFree(pcPointedTo, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexObject::NumElements(void)
{
	return mcIndex.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexObject::NonNullElements(void)
{
	return mcIndex.NonNullElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::IsEmpty(void)
{
	return mcIndex.IsEmpty();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::Get(const char* szKey)
{
	size	uiLength;

	uiLength = StrLen(szKey);
	return Get((uint8*)szKey, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::Get(uint8* puiKey, size iKeySize)
{
	CBaseObject*	pcObject;
	CPointer		pObject;

	pcObject = (CBaseObject*)mcIndex.Get(puiKey, iKeySize);
	if (pcObject)
	{
		pObject.AssignObject(pcObject);
	}
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists)
{
	CBaseObject*	pcObject;
	CPointer		pObject;
	bool			bResult;

	bResult = mcIndex.StartIteration(psIterator, puiKey, piKeySize, iMaxKeySize, (CUnknown**)&pcObject);
	SafeAssign(pbExists, bResult);
	if (bResult)
	{
		pObject.AssignObject(pcObject);
	}
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists)
{
	CBaseObject*	pcObject;
	CPointer		pObject;
	bool			bResult;

	bResult = mcIndex.Iterate(psIterator, puiKey, piKeySize, iMaxKeySize, (CUnknown**)&pcObject);
	SafeAssign(pbExists, bResult);
	if (bResult)
	{
		pObject.AssignObject(pcObject);
	}
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::StartIterationPointer(SIndexTreeMemoryIterator* psIterator)
{
	CBaseObject*	pcObject;
	bool			bExists;

	bExists = mcIndex.StartIteration(psIterator, NULL, NULL, 0, (CUnknown**)&pcObject);
	return SkipNulls(psIterator, bExists, pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::IteratePointer(SIndexTreeMemoryIterator* psIterator)
{
	CBaseObject*	pcObject;
	bool			bExists;

	bExists = mcIndex.Iterate(psIterator, NULL, NULL, 0, (CUnknown**)&pcObject);
	return SkipNulls(psIterator, bExists, pcObject);
}

//////////////////////////////////////////////////////////////////////////
//
// From an iteration step that found pcObject (if bExists): steps on past
// keys whose values are NULL, and points to the first object found, or to
// NULL at the end.
//
//////////////////////////////////////////////////////////////////////////
CPointer CIndexObject::SkipNulls(SIndexTreeMemoryIterator* psIterator, bool bExists, CBaseObject* pcObject)
{
	CPointer	pObject;

	while (bExists && (pcObject == NULL))
	{
		bExists = mcIndex.Iterate(psIterator, NULL, NULL, 0, (CUnknown**)&pcObject);
	}

	if (bExists)
	{
		pObject.AssignObject(pcObject);
	}
	return pObject;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexUnknown* CIndexObject::GetIndexForTesting(void)
{
	return &mcIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObject* CIndexObject::GetEmbeddedObject(size iIndex)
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
size CIndexObject::BaseNumPointerTos(void)
{
	return NonNullElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::BaseGetPointerTos(CArrayEmbeddedObjectPtr* papcTos)
{
	CBaseObject*				pcPointedTo;
	SIndexTreeMemoryIterator	sIter;
	bool						bExists;
	size						uiFirst;

	uiFirst = papcTos->NumElements();
	bExists = mcIndex.StartIteration(&sIter, NULL, NULL, 0, (CUnknown**)&pcPointedTo);
	while (bExists)
	{
		if (pcPointedTo)
		{
			papcTos->Add(pcPointedTo);
		}
		bExists = mcIndex.Iterate(&sIter, NULL, NULL, 0, (CUnknown**)&pcPointedTo);
	}
	KeepWorkersOwnTos(papcTos, uiFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// Called by KillInternal and RemoveAll (bFree), and when killed with the
// objects around it.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::ClearPointerTos(bool bFree)
{
	OBJECTS_INSIDE();

	CBaseObject*					pcPointedTo;
	SIndexTreeMemoryUnsafeIterator	sIter;
	bool							bExists;
	bool							bResult;

	if (mcIndex.NumElements() == 0)
	{
		return true;
	}

	bResult = true;
	bExists = mcIndex.StartIteration(&sIter, (CUnknown**)&pcPointedTo);
	while (bExists)
	{
		if (bFree)
		{
			bResult &= RemoveObjectTryFree(pcPointedTo, false);
		}
		else
		{
			bResult &= UnlinkFromUnlessFreed(pcPointedTo);
		}
		bExists = mcIndex.Iterate(&sIter, (CUnknown**)&pcPointedTo);
	}

	mcIndex.ReInit();
	KillMemberLocations();
	return bResult;  // This can return an error but ClearPointerTos callers don't handle it.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::Save(CObjectWriter* pcFile)
{
	CBaseObject*				pcPointedTo;
	SIndexTreeMemoryIterator	sIter;
	bool						bExists;
	uint8						auiKey[MAX_KEY_SIZE];
	size						uiKeySize;

	ReturnOnFalse(mcIndex.WriteIndexUnknownHeader(pcFile));

	bExists = mcIndex.StartIteration(&sIter, auiKey, &uiKeySize, MAX_KEY_SIZE, (CUnknown**)&pcPointedTo);
	while (bExists)
	{
		ReturnOnFalse(pcFile->WriteSize(uiKeySize));
		ReturnOnFalse(pcFile->WriteData(auiKey, uiKeySize));
		ReturnOnFalse(pcFile->WriteDependent(pcPointedTo));
		bExists = mcIndex.Iterate(&sIter, auiKey, &uiKeySize, MAX_KEY_SIZE, (CUnknown**)&pcPointedTo);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::Load(CObjectReader* pcFile)
{
	size				iCount;
	size				i;
	CEmbeddedObject**	ppcPointedTo;
	uint8				auiKey[MAX_KEY_SIZE];
	size				uiKeySize;
	bool				bMissing;

	KillMemberLocations();
	iCount = mcIndex.ReadIndexUnknownHeader(pcFile);
	if (iCount == ARRAY_ELEMENT_NOT_FOUND)
	{
		return false;
	}

	for (i = 0; i < iCount; i++)
	{
		//The index refuses keys longer than MAX_KEY_SIZE, so Save never writes one.
		ReturnOnFalse(pcFile->ReadSize(&uiKeySize));
		if (uiKeySize > MAX_KEY_SIZE)
		{
			gcLogger.Error2(__METHOD__, " Key size [", SizeToString(uiKeySize), "] is longer than [", SizeToString(MAX_KEY_SIZE), "].", NULL);
			return false;
		}
		ReturnOnFalse(pcFile->ReadData(auiKey, uiKeySize));
		ppcPointedTo = (CEmbeddedObject**)mcIndex.PutNode(auiKey, uiKeySize);
		if (ppcPointedTo == NULL)
		{
			return false;
		}
		ReturnOnFalse(pcFile->ReadDependent(ppcPointedTo, this, &bMissing));
		if (bMissing)
		{
			//The object is gone, and its key with it.
			mcIndex.Remove(auiKey, uiKeySize);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::TouchAll(void)
{
	OBJECTS_WRITE();

	CBaseObject*				pcObject;
	SIndexTreeMemoryIterator	sIter;
	bool						bExists;
	CPointer					pObject;

	bExists = mcIndex.StartIteration(&sIter, NULL, NULL, 0, (CUnknown**)&pcObject);
	while (bExists)
	{
		if (pcObject)
		{
			//Assigned, not AssignObject: the stack from given to the previous object must go with it.
			pObject = pcObject;
		}
		bExists = mcIndex.Iterate(&sIter, NULL, NULL, 0, (CUnknown**)&pcObject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::KillAll(void)
{
	OBJECTS_WRITE();

	//Killing an object can take other entries out of this index (the same object under another key, or objects freed
	//with it), freeing objects not yet reached.  So the keys are copied first and each key's object is looked up again
	//when its turn comes.

	CBaseObject*				pcObject;
	SIndexTreeMemoryIterator	sIter;
	bool						bExists;
	CArrayTemplate<uint8>		auiKeys;
	CArrayTemplate<size>		auiKeyEnds;
	size						uiKeyStart;
	size						uiKeyEnd;
	size						uiNumKeys;
	size						i;

	auiKeys.Init();
	auiKeyEnds.Init();
	bExists = mcIndex.StartIteration(&sIter, NULL, NULL, 0, (CUnknown**)&pcObject);
	while (bExists)
	{
		if (pcObject)
		{
			auiKeys.InsertBlockAfterEnd(sIter.acKey.GetData(), sIter.iKeyLength);
			uiKeyEnd = auiKeys.NumElements();
			auiKeyEnds.Add(&uiKeyEnd);
		}
		bExists = mcIndex.Iterate(&sIter, NULL, NULL, 0, (CUnknown**)&pcObject);
	}

	uiKeyStart = 0;
	uiNumKeys = auiKeyEnds.NumElements();
	for (i = 0; i < uiNumKeys; i++)
	{
		uiKeyEnd = *auiKeyEnds.Get(i);
		pcObject = (CBaseObject*)mcIndex.Get(&auiKeys.GetData()[uiKeyStart], uiKeyEnd - uiKeyStart);
		if (pcObject)
		{
			pcObject->Kill();
		}
		uiKeyStart = uiKeyEnd;
	}

	auiKeyEnds.Kill();
	auiKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::PreFields(void)
{
	CCollection::PreFields();
	mcIndex._Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::FreePointers(void)
{
	CBaseObject::FreePointers();
	KillMemberLocations();
	mcIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcTo is being killed: every key it is under goes.
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::RemovePointerTo(CEmbeddedObject* pcTo)
{
	if (GetMemberLocations() == NULL)
	{
		mcIndex.Remove(pcTo);
	}
	else
	{
		RemoveLocatedMember(pcTo);
	}
}

//////////////////////////////////////////////////////////////////////////
//
// pcOld (a hollow object) is replaced by pcNew under every key it is under.
//
//////////////////////////////////////////////////////////////////////////
size CIndexObject::RemapPointerTos(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew)
{
	OBJECTS_INSIDE();

	bool							bExists;
	CBaseObject*					pcPointedTo;
	SIndexTreeMemoryUnsafeIterator	sIter;
	CIndexTreeNodeMemory*			pcNode;
	size							iCount;

	if (GetMemberLocations() != NULL)
	{
		return RemapLocatedMember(pcOld, pcNew);
	}

	iCount = 0;
	bExists = mcIndex.StartIteration(&sIter, (CUnknown**)&pcPointedTo);
	while (bExists)
	{
		if (pcPointedTo == pcOld)
		{
			pcNode = sIter.pcNode;
#if defined(_DEBUG) && !defined(__LIBC65__)
			//Written whole only on a pointer's alignment (IndexTreeCopyData; on the 65s at any): a reader on another thread
			//may be reading it.
			if (((ptr)pcNode->GetDataPtr() & (sizeof(void*) - 1)) != 0)
			{
				gcLogger.Error2(__METHOD__, " An index object's value at [", PointerToString(pcNode->GetDataPtr()), "] isn't on a pointer's alignment and won't be written whole.", NULL);
			}
#endif // _DEBUG && !__LIBC65__
			pcNode->SetData(&pcNew, sizeof(CUnknown*));
			iCount++;
		}
		bExists = mcIndex.Iterate(&sIter, (CUnknown**)&pcPointedTo);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// uiLocation is the member's key.
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::RemoveMemberAt(ptr uiLocation)
{
	SIndexMemberKey*	psKey;

	psKey = (SIndexMemberKey*)uiLocation;
	mcIndex.Remove(psKey->auiKey, psKey->uiKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::ReplaceMemberAt(ptr uiLocation, CEmbeddedObject* pcMember)
{
	SIndexMemberKey*	psKey;

	psKey = (SIndexMemberKey*)uiLocation;
	mcIndex.Put(psKey->auiKey, psKey->uiKeySize, (CUnknown*)pcMember);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::CanLocateMembers(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every member, with a copy of the key it is under.
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::AddMemberLocations(CPointerLocations* pcLocations)
{
	SIndexTreeMemoryIterator	sIter;
	CEmbeddedObject*			pcMember;
	uint8						auiKey[MAX_KEY_SIZE];
	size						uiKeySize;
	bool						bExists;
	SIndexMemberKey*			psKey;

	bExists = mcIndex.StartIteration(&sIter, auiKey, &uiKeySize, MAX_KEY_SIZE, (CUnknown**)&pcMember);
	while (bExists)
	{
		if (pcMember != NULL)
		{
			psKey = NewIndexMemberKey(auiKey, uiKeySize);
			if (psKey != NULL)
			{
				pcLocations->Add(pcMember, (ptr)psKey);
			}
		}
		bExists = mcIndex.Iterate(&sIter, auiKey, &uiKeySize, MAX_KEY_SIZE, (CUnknown**)&pcMember);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::FreeMemberLocation(ptr uiLocation)
{
	gcSystemAllocator.Free((SIndexMemberKey*)uiLocation);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexObject::IsMemberAt(CEmbeddedObject* pcMember, ptr uiLocation)
{
	SIndexMemberKey*	psKey;

	psKey = (SIndexMemberKey*)uiLocation;
	return mcIndex.Get(psKey->auiKey, psKey->uiKeySize) == (CUnknown*)pcMember;
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps that pcMember is under the key (if there is one, and the member
// keys are kept: they aren't until the index is big).
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::AddMemberKey(CEmbeddedObject* pcMember, uint8* puiKey, size uiKeySize)
{
	SIndexMemberKey*	psKey;

	if ((mpcMemberLocations != NULL) && (pcMember != NULL))
	{
		psKey = NewIndexMemberKey(puiKey, uiKeySize);
		if (psKey != NULL)
		{
			mpcMemberLocations->Add(pcMember, (ptr)psKey);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets that pcMember is under the key.
//
//////////////////////////////////////////////////////////////////////////
void CIndexObject::RemoveMemberKey(CEmbeddedObject* pcMember, uint8* puiKey, size uiKeySize)
{
	SPointerLocationsIterator	sIter;
	ptr							uiLocation;
	bool						bExists;
	SIndexMemberKey*			psKey;

	if ((mpcMemberLocations == NULL) || (pcMember == NULL))
	{
		return;
	}

	bExists = mpcMemberLocations->StartIteration(&sIter, pcMember, &uiLocation);
	while (bExists)
	{
		psKey = (SIndexMemberKey*)uiLocation;
		if (IsIndexMemberKey(psKey, puiKey, uiKeySize))
		{
			mpcMemberLocations->Remove(pcMember, uiLocation);
			gcSystemAllocator.Free(psKey);
			return;
		}
		bExists = mpcMemberLocations->Iterate(&sIter, &uiLocation);
	}
}

