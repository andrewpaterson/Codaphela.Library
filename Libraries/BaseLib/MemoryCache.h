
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
#ifndef __MEMORY_CACHE_H__
#define __MEMORY_CACHE_H__
#include "CircularMemoryList.h"
#include "MemoryCacheAllocation.h"
#include "MemoryCacheEvictionCallback.h"


//A fixed-size cache of elements that evicts its oldest to make room for new ones.
class CMemoryCache
{
protected:
	CMemoryCacheEvictionCallback*	mpcEvictionCallback;
	CCircularMemoryList				mcMemoryList;
	void*							mpvCache;

public:
	void	Init(lsize uiCacheSize, CMemoryCacheEvictionCallback* pcEvictionCallback, int iDescriptorSize = sizeof(SMemoryCacheDescriptor), bool bZeroMemory = false);
	void	Kill(void);
	void	Resize(lsize uiNewCacheSize);

	void*	Allocate(lsize uiDataSize);

	lsize	GetSize(void* pvData);

	void*	StartIteration(void);
	void*	Iterate(void* pvCurrent);

	void*	GetFirst(void);
	void*	GetLast(void);
	void*	GetNext(void* pvCurrent);
	void*	GetPrev(void* pvCurrent);

	void	Clear(bool bZeroMemory = false);
	void	Deallocate(void* pvCache);
	lsize	NumElements(void);
	lsize	NumElements(lsize iSize);
	lsize	GetDescriptorSize(void) const;
	lsize	GetCacheSize(void) const;
	void*	GetCache(void) const;
	lsize	GetAllocatedSize(void);
	bool	CanCache(lsize uiDataSize);
	bool	ValidateCache(void);
	void	Dump(void);

protected:
	bool	PreAllocate(CMemoryCacheAllocation* pcPreAllocationResult);
	void*	PostAllocate(CMemoryCacheAllocation* pcPreAllocated);
};


#endif // __MEMORY_CACHE_H__

