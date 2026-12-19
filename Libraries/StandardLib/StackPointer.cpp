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
#include "Pointer.h"
#include "Collection.h"
#include "BaseLib/NativeThread.h"
#include "StackPointer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::Init(void)
{
	mpsNode = NULL;
	msPointer.eType = SPT_Unknown;
	msPointer.u.pcPointer = NULL;
	mpcNext = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::Init(CPointer* ppPointer)
{
	mpsNode = NULL;
	msPointer.eType = SPT_Pointer;
	msPointer.u.pcPointer = ppPointer;
	mpcNext = NULL;
#ifdef OBJECTS_THREAD_CHECKS
	msPointer.iThread = CurrentThreadId();
#endif // OBJECTS_THREAD_CHECKS
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::Init(CCollection* pcCollection)
{
	mpsNode = NULL;
	msPointer.eType = SPT_Collection;
	msPointer.u.pcCollection = pcCollection;
	mpcNext = NULL;
#ifdef OBJECTS_THREAD_CHECKS
	msPointer.iThread = CurrentThreadId();
#endif // OBJECTS_THREAD_CHECKS
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::Kill(void)
{
	msPointer.eType = SPT_Unknown;
	msPointer.u.pcPointer = NULL;
	mpcNext = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::SetNext(CStackPointer* pcNext)
{
	mpcNext = pcNext;
}


//////////////////////////////////////////////////////////////////////////
//
// The free list's chunk this was allocated in (CFreeList::Add).
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::SetNode(SFNode* psNode)
{
	mpsNode = psNode;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if this wasn't added by CStackPointers.
//
//////////////////////////////////////////////////////////////////////////
SFNode* CStackPointer::GetNode(void) const
{
	return mpsNode;
}


//////////////////////////////////////////////////////////////////////////
//
// Links this list (this and the stack pointers after it) in front of the
// list starting at pcFirst, which may be NULL.  Constant time for a single
// stack pointer.
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::LinkBefore(CStackPointer* pcFirst)
{
	FindLast()->mpcNext = pcFirst;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CStackPointer::NumPointers(void) const
{
	CStackPointer*	pcNext;
	size			uiCount;

	uiCount = 1;
	pcNext = mpcNext;
	while (pcNext != NULL)
	{
		uiCount++;
		pcNext = pcNext->mpcNext;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointer::FindLast(void)
{
	CStackPointer* pcNext;

	pcNext = this;
	while (pcNext->mpcNext != NULL)
	{
		pcNext = pcNext->mpcNext;
	}

	return pcNext;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointer::GetNext(void) const
{
	return mpcNext;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointer::Remove(CPointer* ppPointer, CFreeList* pcFreeList, bool* pbRemoved)
{
	return Remove(SPT_Pointer, ppPointer, pcFreeList, pbRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointer::Remove(CCollection* pcCollection, CFreeList* pcFreeList, bool* pbRemoved)
{
	return Remove(SPT_Collection, pcCollection, pcFreeList, pbRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointer::Remove(EStackPointerType eType, void* pvPointer, CFreeList* pcFreeList, bool* pbRemoved)
{
	//Returns the new first stack pointer.  If pvPointer is not found the list is unchanged and this is returned.

	CStackPointer*	pcNext;
	CStackPointer*	pcPrev;
	CStackPointer*	pcThis;

	pcNext = this;
	pcPrev = NULL;
	while (pcNext != NULL)
	{
		pcThis = pcNext;
		if ((pcThis->msPointer.eType == eType) && (pcThis->msPointer.u.pvPointer == pvPointer))
		{
			if (pcPrev)
			{
				pcPrev->SetNext(pcThis->mpcNext);
				pcThis->Kill();
				pcThis->Free(pcFreeList);
				*pbRemoved = true;
				return this;
			}
			else
			{
				pcNext = mpcNext;
				pcThis->Kill();
				pcThis->Free(pcFreeList);
				*pbRemoved = true;
				return pcNext;
			}
		}
		pcPrev = pcNext;
		pcNext = pcNext->mpcNext;
	}

	if (eType == SPT_Pointer)
	{
		gcLogger.Error2(__METHOD__, " Could not remove Stack Pointer (Pointer).", NULL);
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Could not remove Stack Pointer (Collection).", NULL);
	}
	*pbRemoved = false;
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives this back to pcFreeList, its chunk known: without one (not added
// by CStackPointers) the free list looks for it.
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::Free(CFreeList* pcFreeList)
{
	if (mpsNode == NULL)
	{
		pcFreeList->Remove(this);
		return;
	}

#ifdef _DEBUG
	if (mpsNode->pcList != pcFreeList)
	{
		gcLogger.Error2(__METHOD__, " Stack Pointer is in another free list's chunk.", NULL);
		return;
	}
#endif // _DEBUG
	pcFreeList->Remove(mpsNode, this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::RemoveAll(CFreeList* pcFreeList)
{
	CStackPointer*	pcNext;
	CStackPointer*	pcThis;

	pcNext = this;
	while (pcNext != NULL)
	{
		pcThis = pcNext;
		pcNext = pcNext->mpcNext;
		pcThis->Kill();
		pcThis->Free(pcFreeList);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointer::ClearPointer(void)
{
	if (msPointer.eType == SPT_Pointer)
	{
		msPointer.u.pcPointer->UnsafeClearObject();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointer::ClearPointerGetNext(CEmbeddedObject* pcPointedTo)
{
	ClearPointer();
	if (msPointer.eType == SPT_Collection)
	{
		msPointer.u.pcCollection->RemovePointerTo(pcPointedTo);
	}
	return GetNext();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EStackPointerType CStackPointer::GetType(void) const
{
	return msPointer.eType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SStackPointer* CStackPointer::Get(void)
{
	return &msPointer;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is on iThread's stack.  Only a Debug build on a host knows: elsewhere it is always false.
//
//////////////////////////////////////////////////////////////////////////
bool CStackPointer::IsOnThread(int iThread) const
{
#ifdef OBJECTS_THREAD_CHECKS
	return (msPointer.eType != SPT_Unknown) && (msPointer.iThread == iThread);
#else
	(void)iThread;
	return false;
#endif // OBJECTS_THREAD_CHECKS
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is on the stack of a thread that isn't iThread.  False where it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CStackPointer::IsOnAnotherThread(int iThread) const
{
#ifdef OBJECTS_THREAD_CHECKS
	return (msPointer.eType != SPT_Unknown) && (msPointer.iThread != iThread);
#else
	(void)iThread;
	return false;
#endif // OBJECTS_THREAD_CHECKS
}

