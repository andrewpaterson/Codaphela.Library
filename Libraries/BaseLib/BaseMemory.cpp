#include <string.h>
#include "Logger.h"
#include "PointerRemapper.h"
#include "BaseMemory.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CBaseMemory::NumElements(void)
{
	CFreeList*		pcBlock;
	size			iCount;

	iCount = 0;
	pcBlock = mcFreeLists.GetHead();
	while (pcBlock)
	{
		iCount += pcBlock->NumElements();
		pcBlock = mcFreeLists.GetNext(pcBlock);
	}

	iCount += mcLargeList.NumElements();
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
lsize CBaseMemory::ByteSize(void)
{
	lsize			iSize;
	CFreeList*		pcFreeList;

	iSize = 0;
	pcFreeList = mcFreeLists.GetHead();
	while (pcFreeList)
	{
		iSize += pcFreeList->ByteSize();
		iSize += sizeof(CFreeList);
		pcFreeList = mcFreeLists.GetNext(pcFreeList);
	}

	iSize += mcLargeList.ByteSize();
	iSize += sizeof(CLinkedListBlockAligned);

	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CBaseMemory::GetTotalAllocations(void)
{
	SMemoryIterator		sIter;
	void*				pvAllocation;
	uint64				ulliTotal;

	ulliTotal = 0;
	pvAllocation = StartAllocations(&sIter);
	while (pvAllocation)
	{
		ulliTotal++;
		pvAllocation = IterateAllocations(&sIter);
	}

	return ulliTotal;
}


//////////////////////////////////////////////////////////////////////////
//
// The header of the first block, or NULL if there are none.
//
//////////////////////////////////////////////////////////////////////////
void* CBaseMemory::StartAllocations(SMemoryIterator* psIterator)
{
	void*	pvAllocation;

	psIterator->bInFreeLists = true;
	psIterator->pvLarge = NULL;
	psIterator->pcFreeList = mcFreeLists.GetHead();
	while (psIterator->pcFreeList != NULL)
	{
		pvAllocation = psIterator->pcFreeList->StartIteration(&psIterator->sFreeListIterator);
		if (pvAllocation != NULL)
		{
			return pvAllocation;
		}
		psIterator->pcFreeList = mcFreeLists.GetNext(psIterator->pcFreeList);
	}

	return StartLargeList(psIterator);
}


//////////////////////////////////////////////////////////////////////////
//
// The header of the next block, or NULL after the last.
//
//////////////////////////////////////////////////////////////////////////
void* CBaseMemory::IterateAllocations(SMemoryIterator* psIterator)
{
	void*	pvAllocation;

	if (!psIterator->bInFreeLists)
	{
		psIterator->pvLarge = mcLargeList.GetNext(psIterator->pvLarge);
		return psIterator->pvLarge;
	}

	pvAllocation = psIterator->pcFreeList->Iterate(&psIterator->sFreeListIterator);
	while (pvAllocation == NULL)
	{
		psIterator->pcFreeList = mcFreeLists.GetNext(psIterator->pcFreeList);
		if (psIterator->pcFreeList == NULL)
		{
			return StartLargeList(psIterator);
		}
		pvAllocation = psIterator->pcFreeList->StartIteration(&psIterator->sFreeListIterator);
	}
	return pvAllocation;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void* CBaseMemory::StartLargeList(SMemoryIterator* psIterator)
{
	psIterator->bInFreeLists = false;
	psIterator->pvLarge = mcLargeList.GetHead();
	return psIterator->pvLarge;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CBaseMemory::NumFreeLists(void) { return mcFreeLists.NumElements(); }
CFreeList* CBaseMemory::TestGetFreeListsHead(void) { return mcFreeLists.GetHead(); }
void* CBaseMemory::TestGetLargeListsHead(void) { return mcLargeList.GetHead(); }


#ifdef _DEBUG
//////////////////////////////////////////////////////////////////////////
//
// Fills a block being freed, and its header but for the size that starts it.
//
//////////////////////////////////////////////////////////////////////////
void CBaseMemory::FillFreed(void* pvAllocation, size uiHeaderSize)
{
	memset(RemapSinglePointer(pvAllocation, sizeof(lsize)), MEMORY_FREED_FILL, uiHeaderSize - sizeof(lsize) + *(lsize*)pvAllocation);
}
#endif // _DEBUG


//////////////////////////////////////////////////////////////////////////
//
// Frees the blocks from pav's index i on that are in psNode, which the block at i is in: all of the node at once
// if pav, in the order of their addresses, has them all.  How many were freed.
//
//////////////////////////////////////////////////////////////////////////
size CBaseMemory::RemoveFromNode(CArrayVoidPtr* pav, size i, SFNode* psNode, size uiHeaderSize)
{
	size	uiRemoved;

	uiRemoved = RemoveWholeNode(pav, i, psNode, uiHeaderSize);
	if (uiRemoved == 0)
	{
		uiRemoved = RemoveElements(pav, i, psNode, uiHeaderSize);
	}
	if (uiRemoved == 0)
	{
		gcLogger.Error2(__METHOD__, " Could not deallocate memory.", NULL);
	}
	return uiRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees psNode at once if pav's index i is its first used element and pav has the rest of them after it.  How many
// that freed, 0 if it didn't.
//
//////////////////////////////////////////////////////////////////////////
size CBaseMemory::RemoveWholeNode(CArrayVoidPtr* pav, size i, SFNode* psNode, size uiHeaderSize)
{
#ifdef _DEBUG
	size		j;
#endif // _DEBUG
	CFreeList*	pcList;
	size		uiNodeElements;

	pcList = psNode->pcList;
	if (RemapSinglePointer(pav->GetPtr(i), -(ptrdiff_t)uiHeaderSize) != pcList->GetFirstNodeElement(psNode))
	{
		return 0;
	}

	uiNodeElements = psNode->bFull ? psNode->uiChunkSize : pcList->NumNodeElements(psNode);
	if ((uiNodeElements == 0) || (i + uiNodeElements - 1 >= pav->NumElements()))
	{
		return 0;
	}
	if (RemapSinglePointer(pav->GetPtr(i + uiNodeElements - 1), -(ptrdiff_t)uiHeaderSize) != pcList->GetLastNodeElement(psNode))
	{
		return 0;
	}

#ifdef _DEBUG
	for (j = 0; j < uiNodeElements; j++)
	{
		FillFreed(RemapSinglePointer(pav->GetPtr(i + j), -(ptrdiff_t)uiHeaderSize), uiHeaderSize);
	}
#endif // _DEBUG
	pcList->RemoveNode(psNode);
	return uiNodeElements;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees the blocks of pav from index i on one by one, to the last that is in psNode.  How many that freed.
//
//////////////////////////////////////////////////////////////////////////
size CBaseMemory::RemoveElements(CArrayVoidPtr* pav, size i, SFNode* psNode, size uiHeaderSize)
{
	CFreeList*	pcList;
	void*		pvAllocation;
	void*		pvLast;
	size		uiCount;
	size		uiNumElements;

	pcList = psNode->pcList;
	uiNumElements = pav->NumElements();
	pvLast = pcList->GetLastNodeElement(psNode);
	for (uiCount = 0; i + uiCount < uiNumElements; uiCount++)
	{
		pvAllocation = RemapSinglePointer(pav->GetPtr(i + uiCount), -(ptrdiff_t)uiHeaderSize);
		if (pvAllocation > pvLast)
		{
			break;
		}
#ifdef _DEBUG
		FillFreed(pvAllocation, uiHeaderSize);
#endif // _DEBUG
		pcList->Remove(psNode, pvAllocation);
	}
	return uiCount;
}

