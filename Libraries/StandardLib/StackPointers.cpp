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
#include "BaseLib/PrimitiveTypes.h"
#include "StackPointers.h"


class CPointer;
class CCollection;


CStackPointers	gcStackPointers;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointers::Init(void)
{
	mcFreeList.Init(sizeof(CStackPointer));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointers::Kill(void)
{
	//A stack pointer still here is alive (its destructor would have removed it): clearing it stops that destructor
	//reaching an object that is gone.  ObjectsKill reports them before this.
	ClearAllPointers();
	mcFreeList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::Add(CPointer* ppPointer)
{
	CStackPointer*	pcStackPointer;
	SFNode*			psNode;

	pcStackPointer = (CStackPointer*)mcFreeList.Add(&psNode);
	if (pcStackPointer)
	{
		pcStackPointer->Init(ppPointer);
		pcStackPointer->SetNode(psNode);
	}
	return pcStackPointer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::Add(CCollection* pcCollection)
{
	CStackPointer*	pcStackPointer;
	SFNode*			psNode;

	pcStackPointer = (CStackPointer*)mcFreeList.Add(&psNode);
	if (pcStackPointer)
	{
		pcStackPointer->Init(pcCollection);
		pcStackPointer->SetNode(psNode);
	}
	return pcStackPointer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CStackPointers::NumElements(void) const
{
	return mcFreeList.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFreeList* CStackPointers::GetFreeList(void) { return &mcFreeList; }


//////////////////////////////////////////////////////////////////////////
//
// The stack pointers on iThread's stack: 0 outside a Debug build, which doesn't remember where each is.
//
//////////////////////////////////////////////////////////////////////////
size CStackPointers::NumOnThread(int iThread)
{
	CStackPointer*		pcStackPointer;
	SFreeListIterator	sIter;
	size				uiNum;

	uiNum = 0;
	pcStackPointer = (CStackPointer*)mcFreeList.StartIteration(&sIter);
	while (pcStackPointer)
	{
		if (pcStackPointer->IsOnThread(iThread))
		{
			uiNum++;
		}
		pcStackPointer = (CStackPointer*)mcFreeList.Iterate(&sIter);
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
// The stack pointers on the stacks of threads that aren't iThread: 0 outside a Debug build.
//
//////////////////////////////////////////////////////////////////////////
size CStackPointers::NumOnOtherThreads(int iThread)
{
	CStackPointer*		pcStackPointer;
	SFreeListIterator	sIter;
	size				uiNum;

	uiNum = 0;
	pcStackPointer = (CStackPointer*)mcFreeList.StartIteration(&sIter);
	while (pcStackPointer)
	{
		if (pcStackPointer->IsOnAnotherThread(iThread))
		{
			uiNum++;
		}
		pcStackPointer = (CStackPointer*)mcFreeList.Iterate(&sIter);
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::Get(size uiIndex)
{
	return (CStackPointer*)mcFreeList.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointers::ClearAllPointers(void)
{
	CStackPointer*		pcStackPointer;
	SFreeListIterator	sIter;

	pcStackPointer = (CStackPointer*)mcFreeList.StartIteration(&sIter);
	while (pcStackPointer)
	{
		pcStackPointer->ClearPointer();
		pcStackPointer = (CStackPointer*)mcFreeList.Iterate(&sIter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStackPointers::RemoveAll(CStackPointer* pcFirst)
{
	pcFirst->RemoveAll(&mcFreeList);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::Remove(CStackPointer* pcFirst, CPointer* ppPointer, bool* pbRemoved)
{
	return pcFirst->Remove(ppPointer, &mcFreeList, pbRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::Remove(CStackPointer* pcFirst, CCollection* pcPointer, bool* pbRemoved)
{
	return pcFirst->Remove(pcPointer, &mcFreeList, pbRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::StartIteration(SFreeListIterator* psIter)
{
	return (CStackPointer*)mcFreeList.StartIteration(psIter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CStackPointer* CStackPointers::Iterate(SFreeListIterator* psIter)
{
	return (CStackPointer*)mcFreeList.Iterate(psIter);
}

