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
#ifndef __ARRAY_COMMON_OBJECT_H__
#define __ARRAY_COMMON_OBJECT_H__
#include "Collection.h"
#include "ArrayCommonUnknown.h"


//Do not sub-class this class (unless you clean up the destructor calls).
class CArrayCommonObject : public CCollection
{
CONSTRUCTABLE(CArrayCommonObject)
protected:
	//noinspection LockConsistency: changed under the object system's lock; what reads or sorts it without is its user's to keep from its changes (threads.md, the audit).
	CArrayCommonUnknown		mcArray;

public:
							~CArrayCommonObject();
	void					Init(bool bUnique, bool bIgnoreNull, bool bPreserveOrder, bool bSortPointers);
	void					Class(void) override;

	bool					Add(CPointer& pObject);
	bool					Add(CEmbeddedObject* pcObject);
	bool					AddAll(CArrayCommonObject* pcArray);
	bool					Set(size iIndex, CPointer& pObject);
	CEmbeddedObject*		Dereference(size iIndex);

	bool					Remove(CPointer& pObject);
	bool					Remove(CEmbeddedObject* pcObject);
	bool					RemoveAll(CArrayCommonObject* pcArray);  //Shouldn't this be Ptr<CArrayCommonObject> ?
	bool					RemoveAll(void);
	bool					RemoveEnd(size iIndexInclusive);

	bool					Contains(CPointer& pObject);

	size					NumElements(void) override;
	size					NonNullElements(void) override;
	bool					IsEmpty(void) override;

	size					BaseNumPointerTos(void)  override;
	void					BaseGetPointerTos(CArrayEmbeddedObjectPtr* papcTos) override;
	bool					ClearPointerTos(bool bFree) override;

	void					GrowTo(size iNumElements);

	bool					Save(CObjectWriter* pcFile) override;
	bool					Load(CObjectReader* pcFile) override;
	void					Sort(void);

	CBaseObject*			UnsafeGetObject(size  iIndex);
	bool					UnsafeRemove(CBaseObject* pcObject);

	CEmbeddedObject*		GetEmbeddedObject(size iIndex) override;


	//*pbExists (if it isn't NULL) is false after the last element; for a set, which ignores NULLs, so is a NULL pointer.
	CPointer				StartIteration(SSetIterator* psIter, bool* pbExists = NULL);
	CPointer				Iterate(SSetIterator* psIter, bool* pbExists = NULL);

	void					TouchAll(void) override;
	void					KillAll(void) override;

	void					EnsureSorted(void);
	bool					IsSorted(void) const;
	bool					CalculateIsSorted(void);
	bool					IsMustSort(void) const;

protected:
	void					PreFields(void) override;
	void					FreePointers(void) override;
	void					Free(void) override;
	void					RemovePointerTo(CEmbeddedObject* pcTo) override;
	size					RemapPointerTos(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew) override;


	bool					InsertAt(size iIndex, CPointer& pObject);
	bool					InsertAt(size iIndex, CEmbeddedObject* pcObject);
	bool					RemoveAt(size iIndex);
	size					RemoveCopies(CEmbeddedObject* pcObject);

	bool					CanLocateMembers(void) override;
	void					AddMemberLocations(CPointerLocations* pcLocations) override;
	bool					IsMemberAt(CEmbeddedObject* pcMember, ptr uiLocation) override;
	void					RemoveMemberAt(ptr uiLocation) override;
	void					ReplaceMemberAt(ptr uiLocation, CEmbeddedObject* pcMember) override;
	bool					HaveMembersMoved(void) override;
	CPointerLocations*		CurrentMemberLocations(void);
	void					MemberAdded(CEmbeddedObject* pcMember, size uiIndex);
	void					MemberRemoved(CEmbeddedObject* pcMember, size uiIndex);
};


#endif // __ARRAY_COMMON_OBJECT_H__

