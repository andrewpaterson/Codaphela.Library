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
#ifndef __INDEX_OBJECT_H__
#define __INDEX_OBJECT_H__
#include "StandardLib/IndexUnknown.h"
#include "Collection.h"
#include "Pointer.h"


//Consider which methods using Iterate internally could rather use the Unsafe iterators.
//Do not sub-class this class (unless you clean up the destructor calls).
class CIndexObject : public CCollection
{
CONSTRUCTABLE(CIndexObject)
protected:
	//noinspection LockConsistency: changed under the object system's lock; what reads it without is its user's to keep from its changes (threads.md, the audit).
	CIndexUnknown	mcIndex;

public:
						~CIndexObject();
	void				Init(EIndexKeyReverse eKeyReverse = IKR_No);
	void				Class(void) override;
	void				Free(void) override;

	bool				Put(const char* szKey, const CPointer& pObject);
	bool				Put(uint8* puiKey, size iKeySize, const CPointer& pObject);

	size				NumElements(void) override;
	size				NonNullElements(void) override;
	bool				IsEmpty(void) override;


	size				BaseNumPointerTos(void)  override;
	void				BaseGetPointerTos(CArrayEmbeddedObjectPtr* papcTos) override;
	bool				ClearPointerTos(bool bFree) override;

	bool				Remove(const char* szKey);
	bool				Remove(uint8* puiKey, size iKeySize);

	CPointer			Get(const char* szKey);
	CPointer			Get(uint8* puiKey, size iKeySize);
	template<class M>
	Ptr<M>				Get(const char* szKey);
	template<class M>
	Ptr<M>				Get(uint8* puiKey, size iKeySize);

	CPointer			StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists = NULL);
	CPointer			Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists = NULL);
	template<class M>
	Ptr<M>				StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists = NULL);
	template<class M>
	Ptr<M>				Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists = NULL);

	CPointer			StartIterationPointer(SIndexTreeMemoryIterator* psIterator);
	CPointer			IteratePointer(SIndexTreeMemoryIterator* psIterator);

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	void				TouchAll(void) override;
	void				KillAll(void) override;

	CEmbeddedObject*	GetEmbeddedObject(size iIndex) override;
	CIndexUnknown*		GetIndexForTesting(void);

protected:
	void				PreFields(void) override;
	void				FreePointers(void) override;
	void				RemovePointerTo(CEmbeddedObject* pcTo) override;
	size				RemapPointerTos(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew) override;

	bool				CanLocateMembers(void) override;
	void				AddMemberLocations(CPointerLocations* pcLocations) override;
	void				FreeMemberLocation(ptr uiLocation) override;
	bool				IsMemberAt(CEmbeddedObject* pcMember, ptr uiLocation) override;
	void				RemoveMemberAt(ptr uiLocation) override;
	void				ReplaceMemberAt(ptr uiLocation, CEmbeddedObject* pcMember) override;
	void				AddMemberKey(CEmbeddedObject* pcMember, uint8* puiKey, size uiKeySize);
	CPointer			SkipNulls(SIndexTreeMemoryIterator* psIterator, bool bExists, CBaseObject* pcObject);
	void				RemoveMemberKey(CEmbeddedObject* pcMember, uint8* puiKey, size uiKeySize);

};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CIndexObject::Get(const char* szKey)
{
	return Get(szKey);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CIndexObject::Get(uint8* puiKey, size iKeySize)
{
	return Get(puiKey, iKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CIndexObject::StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists)
{
	return StartIteration(psIterator, puiKey, piKeySize, iMaxKeySize, pbExists);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CIndexObject::Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, bool* pbExists)
{
	return Iterate(psIterator, puiKey, piKeySize, iMaxKeySize, pbExists);
}


#endif // __INDEX_OBJECT_H__

