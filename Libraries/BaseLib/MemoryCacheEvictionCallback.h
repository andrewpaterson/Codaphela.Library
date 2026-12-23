#ifndef __MEMORY_CACHE_EVICTION_CALLBACK_H__
#define __MEMORY_CACHE_EVICTION_CALLBACK_H__


class SMemoryCacheDescriptor;
//What a memory cache calls with each element it is about to evict.
class CMemoryCacheEvictionCallback
{
public:
	virtual bool CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor) =0;
};


#endif // __MEMORY_CACHE_EVICTION_CALLBACK_H__

