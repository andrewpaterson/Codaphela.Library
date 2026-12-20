#ifndef __INDEXED_CACHE_RESULT_H__
#define __INDEXED_CACHE_RESULT_H__
#include "Define.h"


//The cache memory CIndexedCache::Allocate gave a record, or none if it failed.
class CIndexedCacheResult
{
protected:
	void*	mpvCache;

public:
	void	Fail(void);
	void	Succeed(void* pvCache);
	bool	IsCached(void) const;
	void*	GetCache(void) const;
};


#endif // __INDEXED_CACHE_RESULT_H__


