#ifndef __BASE_MEMORY_H__
#define __BASE_MEMORY_H__
#include "MemoryFreeListParams.h"
#include "MemoryHeader.h"


//What the general memory and the data memory share.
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

	size					RemoveFromNode(CArrayVoidPtr* pav, size i, SFNode* psNode, size uiHeaderSize);

#ifdef _DEBUG
	static void				FillFreed(void* pvAllocation, size uiHeaderSize);
#endif // _DEBUG

private:
	void*					StartLargeList(SMemoryIterator* psIterator);

	size					RemoveWholeNode(CArrayVoidPtr* pav, size i, SFNode* psNode, size uiHeaderSize);
	size					RemoveElements(CArrayVoidPtr* pav, size i, SFNode* psNode, size uiHeaderSize);
};


#endif // __BASE_MEMORY_H__

