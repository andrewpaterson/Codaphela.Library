/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __GENERAL_MEMORY_H__
#define __GENERAL_MEMORY_H__
#include "MemoryFreeListParams.h"
#include "MemoryHeader.h"
#include "BaseMemory.h"


//A memory of slabbed free lists by size and alignment; not a malloc replacement.
//Design page: Docs/libraries/baselib/memory.md
class CGeneralMemory : public CBaseMemory
{
private:
	CLinkListFreeList			mcFreeLists;
	CLinkedListBlockAligned		mcLargeList;
	CArrayFreeListAlignedDesc	mcOrder;

	CMemoryFreeListParams		mcFreeListParams;

	uint8						muiDefaultAlignment;

	//The free lists with the default alignment and no offset indexed by their free list params.  NULL where there is no list yet.
	CArrayFreeListPtrs			mcDefaultFreeLists;

	size						muiAllocCount;
	size						muiBreakAlloc;
	bool						mbBreakOnAlloc;

public:
	void					Init(void);
	void					Init(uint16 uiDefaultAlignment, bool bDefaultFreeListParams = true);
	void					Kill(void);
	void					Compact(void);
	void*					Add(lsize iSize);
	void*					Add(lsize iSize, uint16 uiAlignment, int16 iOffset = 0);
	bool					Remove(void* pv);
	size					RemoveMultiple(CArrayVoidPtr* pav);
	lsize					GetSize(void* pv);
	SFNode*					GetNode(void* pv);
	CFreeList*				GetFreeList(size iElementSize, uint16 uiAlignment, int16 iOffset);
	CFreeList*				GetFreeList(size iElementSize);
	void*					Grow(void* pvInitial, lsize iSize);
	void					SetDebugName(void* pv, char (*pszDebug)[4]);
	void					BreakOnAdd(size uiAllocCount);
	size					NumElements(void);
	lsize					ByteSize(void);
	CMemoryFreeListParams*	GetFreeListParams(void);
	size					GetDefaultAlignment(void) const;

	SMemory					StartIteration(SMemoryIterator* psIterator);
	SMemory					Iterate(SMemoryIterator* psIterator);

	uint64					GetTotalAllocatedMemory(void);
	uint64					GetTotalAllocations(void);

	CFreeList*				TestGetFreeListsHead(void);
	void*					TestGetLargeListsHead(void);
	size					NumFreeLists(void);

protected:
	size					RemoveNode(CArrayVoidPtr* pav, size i, SGeneralMemoryAllocation* psAlloc, SFNode* psNode, CFreeList* pcList);
	size					RemoveElements(CArrayVoidPtr* pav, size i, SFNode* psNode, CFreeList* pcList);

private:
	bool					CanAlign(uint16 uiAlignment, int16 iOffset);
	bool					FindFreeList(size iListSize, uint16 uiAlignment, int16 iOffset, SAlignedFreeListDesc* psDesc, size* piIndex);
	CFreeList*				GetOrAddFreeList(size iElementSize, uint16 uiAlignment, int16 iOffset);
	void*					AllocateInFreeList(CFreeList* pcFreeList, size uiElementSize);
	bool					DeallocateInFreeList(CFreeList* pcFreeList, SGeneralMemoryAllocation* psAlloc);
	void					FreeFreeList(CFreeList* pcFreeList);
	void*					AllocateInLargeList(lsize uiSize, uint16 uiAlignment, int16 iOffset);
	bool					DeallocateInLargeList(SGeneralMemoryAllocation* psAlloc);
	void					CopyAllocation(void* pvDest, void* pvSource, lsize uiDestSize, lsize uiSourceSize);
};


//This should be a method.
#define GENERAL_MEMORY_GET_ALLOCATION(p)	(SGeneralMemoryAllocation*)RemapSinglePointer(p, -(ptrdiff_t)sizeof(SGeneralMemoryAllocation))


#endif // __GENERAL_MEMORY_H__

