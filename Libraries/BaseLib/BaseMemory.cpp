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

