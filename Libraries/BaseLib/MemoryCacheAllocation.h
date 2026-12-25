#ifndef __MEMORY_CACHE_ALLOCATION_H__
#define __MEMORY_CACHE_ALLOCATION_H__
#include "ArrayVoidPtr.h"
#include "MemoryCacheDescriptor.h"

//One cache allocation in progress: where it goes and which elements it evicts.
class CMemoryCacheAllocation
{
friend class CMemoryCache;
protected:
	lsize						muiSize;
	CArrayVoidPtr				mapEvictedCacheDescriptors;
	SMemoryCacheDescriptor*		mpsDescriptor;
	lsize						muiCachedSize;

public:
	void						Init(lsize uiSize);
	void						Kill(void);

	bool						HasOverlaps(void) const;
	SMemoryCacheDescriptor*		Get(size iIndex);
	size						NumElements(void) const;


	void						Dump(size iDescriptorSize);
};


#endif // __MEMORY_CACHE_ALLOCATION_H__

