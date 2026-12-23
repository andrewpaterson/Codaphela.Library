#ifndef __CIRCULAR_MEMORY_LIST_H__
#define __CIRCULAR_MEMORY_LIST_H__
#include "ArrayVoidPtr.h"
#include "MemoryCacheDescriptor.h"


//The header at the start of a circular memory list's block: its size and ends.
struct SCircularMemoryList
{
	lsize						muiCacheSize;

	SMemoryCacheDescriptor*		mpsTail;
	SMemoryCacheDescriptor*		mpsHead;
};


//A ring of variable-sized elements in one block of memory, oldest to newest.
class CCircularMemoryList
{
friend class CMemoryCache;
protected:
	SCircularMemoryList*		mpsDetail;
	SMemoryCacheDescriptor*		mpvCache;

	lsize						miDescriptorSize;

public:
	void						Init(void* pvCache, lsize uiByteSize, lsize iDescriptorSize = sizeof(SMemoryCacheDescriptor), bool bZeroMemory = false);
	void						InitExisting(void* pvCache, lsize uiByteSize, lsize iDescriptorSize = sizeof(SMemoryCacheDescriptor));
	void						Kill(void);

	//These methods need to be renamed to something sane.
	void						Remap(void* pvNewCache, lsize uiByteSize);
	void						Remap(SCircularMemoryList* pvNewCache, lsize uiByteSize);

	void						Clear(bool bZeroMemory = false);

	lsize						GetSize(void* pvData);
	lsize						NumElements(void);
	lsize						NumElements(lsize iSize);
	bool						IsEmpty(void) const;

	void*						StartIteration(void);
	void*						Iterate(void* pvCurrent);

	void*						GetFirst(void);
	void*						GetLast(void);
	void*						GetNext(void* pvCurrent);
	void*						GetPrev(void* pvCurrent);

	lsize						GetDescriptorSize(void) const;

	void						Deallocate(void* pvData);

	lsize						GetCacheSize(void) const;
	lsize						GetAllocatedSize(void);

	bool						ValidateCache(void);
	bool						ValidateEnds(void);
	void						Dump(void);

protected:
	SMemoryCacheDescriptor*		OneAllocation(void);
	SMemoryCacheDescriptor*		InsertNext(SMemoryCacheDescriptor* psCacheBasedDescriptor);
	bool						Overlaps(SMemoryCacheDescriptor* pvCacheBasedNew, lsize uiNewSize, SMemoryCacheDescriptor* psExisting);

	lsize						RemainingAfterTail(void);
	lsize						RemainingAfter(SMemoryCacheDescriptor* psCacheBasedDescriptor);

	void						RemapDifferentMemory(void* pvNewCache, lsize uiCacheSize);
	void						RemapSameMemory(lsize uiCacheSize);

	SMemoryCacheDescriptor*		StartDescriptorIteration(void);
	SMemoryCacheDescriptor*		IterateDescriptor(SMemoryCacheDescriptor* psCacheBasedDescriptor);

	SMemoryCacheDescriptor*		GetFirstDescriptor(void);
	SMemoryCacheDescriptor*		GetNextDescriptor(SMemoryCacheDescriptor* psCacheBasedDescriptor);
	SMemoryCacheDescriptor*		GetPrevDescriptor(SMemoryCacheDescriptor* psCacheBasedDescriptor);
	SMemoryCacheDescriptor*		GetLastDescriptor(void);

	void*						GetData(SMemoryCacheDescriptor* psCacheBasedDescriptor);
	SMemoryCacheDescriptor*		GetDescriptorNoRemap(void* pvData);
	SMemoryCacheDescriptor*		GetCache(void) const;
	bool						CanCache(lsize uiDataSize);

	void						Deallocate(SMemoryCacheDescriptor* psCacheBasedDescriptor);

	SMemoryCacheDescriptor*		MapFromZeroBasedToCacheBased(SMemoryCacheDescriptor* psZeroBasedDescriptor);
	SMemoryCacheDescriptor*		MapFromCacheBasedToZeroBased(SMemoryCacheDescriptor* psCacheBasedDescriptor);
	SMemoryCacheDescriptor*		MapFromZeroBasedToCacheBased(void* pvCache, SMemoryCacheDescriptor* psZeroBasedDescriptor);
	SMemoryCacheDescriptor*		MapFromCacheBasedToZeroBased(void* pvCache, SMemoryCacheDescriptor* psCacheBasedDescriptor);

	void						SetEndsForPostAllocate(SMemoryCacheDescriptor* psCacheBasedDescriptor, SMemoryCacheDescriptor* psFirstOverlap, SMemoryCacheDescriptor* psLastOverlap);

	bool						IsFirst(SMemoryCacheDescriptor* psCacheBasedDescriptor);
	bool						IsLast(SMemoryCacheDescriptor* psCacheBasedDescriptor);

protected:
	size						FindOverlapping(SMemoryCacheDescriptor* psCachedBasedNew, lsize uiNewSize, CArrayVoidPtr* pasOverlappingCacheDescriptors);
};


#endif // __CIRCULAR_MEMORY_LIST_H__


