#ifndef __MEMORY_CACHE_EVICTED_DATA_H__
#define __MEMORY_CACHE_EVICTED_DATA_H__
#include "MemoryCacheDescriptor.h"
#include "MemoryCacheEvictionCallback.h"
#include "ListVariable.h"


//An eviction callback that keeps a copy of every element its cache evicts.
class CMemoryCacheEvictedData : public CMemoryCacheEvictionCallback
{
protected:
	CListVariable	mcEvictedData;

public:
	void	Init(void);
	void	Kill(void);

	bool	CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor) override;

	int		NumElements(void) const;
	void*	Get(int iIndex, lsize* puiDataSize = NULL);
};


#endif // __MEMORY_CACHE_EVICTED_DATA_H__

