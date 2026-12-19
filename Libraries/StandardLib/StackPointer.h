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
#ifndef __STACK_POINTER_H__
#define __STACK_POINTER_H__
#include "BaseLib/FreeList.h"
#include "ObjectsLock.h"


enum EStackPointerType
{
	SPT_Unknown,
	SPT_Pointer,
	SPT_Collection
};


class CPointer;
class CCollection;
class CEmbeddedObject;
struct SStackPointer
{
	EStackPointerType	eType;
#ifdef OBJECTS_THREAD_CHECKS
	int					iThread;	//The thread whose stack it is on (where a 64 bit build has padding anyway).
#endif // OBJECTS_THREAD_CHECKS
	union
	{
		CPointer*		pcPointer;  //Pointer on the stack
		CCollection*	pcCollection;
		void*			pvPointer;  //Either of the above.  Used to compare them.
	} u;
};


class CStackPointer
{
protected:
	CStackPointer*	mpcNext;  //The object pointer to by the stack pointer points to 'this' stack pointer and additional stack pointers are linked through next.
	SStackPointer	msPointer;
	SFNode*			mpsNode;  //The chunk of the free list this is in, so that freeing it needn't look for it (DRGViewerFixes F2).

public:
	void				Init(void);
	void				Init(CPointer* ppPointer);
	void				Init(CCollection* pcCollection);
	void				Kill(void);

	void				SetNext(CStackPointer* pcNext);
	void				SetNode(SFNode* psNode);
	SFNode*				GetNode(void) const;
	void				LinkBefore(CStackPointer* pcFirst);
	size				NumPointers(void) const;
	CStackPointer*		FindLast(void);
	CStackPointer*		GetNext(void) const;

	CStackPointer*		Remove(CPointer* ppPointer, CFreeList* pcFreeList, bool* pbRemoved);
	CStackPointer*		Remove(CCollection* pcCollection, CFreeList* pcFreeList, bool* pbRemoved);
	void				RemoveAll(CFreeList* pcFreeList);
	void				ClearPointer(void);
	CStackPointer*		ClearPointerGetNext(CEmbeddedObject* pcPointedTo);

	EStackPointerType	GetType(void) const;
	bool				IsOnThread(int iThread) const;
	bool				IsOnAnotherThread(int iThread) const;
	SStackPointer*		Get(void);

protected:
	CStackPointer*		Remove(EStackPointerType eType, void* pvPointer, CFreeList* pcFreeList, bool* pbRemoved);
	void				Free(CFreeList* pcFreeList);
};


#endif // __STACK_POINTER_H__

