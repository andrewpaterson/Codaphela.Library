#ifndef __BASE_MEMORY_H__
#define __BASE_MEMORY_H__
#include "MemoryFreeListParams.h"
#include "MemoryHeader.h"


//What the general memory and the data memory share: a free list for each size of block, a list of the blocks too large
//for one, and the walk over every block.
class CBaseMemory
{
protected:
	CLinkListFreeList			mcFreeLists;
	CLinkedListBlockAligned		mcLargeList;

public:
	size					NumElements(void);
	lsize					ByteSize(void);
	size					NumFreeLists(void);
	uint64					GetTotalAllocations(void);

	CFreeList*				TestGetFreeListsHead(void);
	void*					TestGetLargeListsHead(void);

protected:
	void*					StartAllocations(SMemoryIterator* psIterator);
	void*					IterateAllocations(SMemoryIterator* psIterator);

private:
	void*					StartLargeList(SMemoryIterator* psIterator);
};


#endif // __BASE_MEMORY_H__

