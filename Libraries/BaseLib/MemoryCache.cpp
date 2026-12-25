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
#include "Logger.h"
#include "PointerFunctions.h"
#include "PointerRemapper.h"
#include "Chars.h"
#include "MemoryCache.h"


//////////////////////////////////////////////////////////////////////////
//
// A cache whose memory can't be allocated says so and holds nothing:
// Allocate gives NULL, as for what is bigger than the cache.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCache::Init(lsize uiCacheSize, CMemoryCacheEvictionCallback* pcEvictionCallback, int iDescriptorSize, bool bZeroMemory)
{
	mpvCache = malloc(uiCacheSize + sizeof(SCircularMemoryList));
	if (mpvCache == NULL)
	{
		gcLogger.Error2(__METHOD__, " Could not allocate a cache of [", SizeToString((size)uiCacheSize), "] bytes.", NULL);
	}
	mcMemoryList.Init(mpvCache, mpvCache ? uiCacheSize + sizeof(SCircularMemoryList) : 0, iDescriptorSize, bZeroMemory);
	mpcEvictionCallback = pcEvictionCallback;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCache::Kill(void)
{
	SafeFree(mpvCache);
	mcMemoryList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCache::Resize(lsize uiNewCacheSize)
{
	SCircularMemoryList*	pvNewDetail;

	pvNewDetail = (SCircularMemoryList*)realloc(mpvCache, uiNewCacheSize + sizeof(SCircularMemoryList));
	if (pvNewDetail)
	{
		mpvCache = pvNewDetail;
		mcMemoryList.Remap(pvNewDetail, uiNewCacheSize + sizeof(SCircularMemoryList));
	}
	else
	{
		gcLogger.Error2(__METHOD__, " Could not reallocate the cache to [", LongToString((uint64)uiNewCacheSize), "] bytes.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryCache::PreAllocate(CMemoryCacheAllocation* pcPreAllocationResult)
{
	SMemoryCacheDescriptor*		psCacheBasedDescriptor;
	lsize						iCachedSize;
	lsize						iRemainingAfterLast;
	SMemoryCacheDescriptor*		psTail;
	lsize						iDescriptorSize;
	size						uiNumOverlapping;

	if (!mcMemoryList.CanCache(pcPreAllocationResult->muiSize))
	{
		return false;
	}
	iDescriptorSize = mcMemoryList.GetDescriptorSize();
	iCachedSize = iDescriptorSize + pcPreAllocationResult->muiSize;

	iRemainingAfterLast = mcMemoryList.RemainingAfterTail();
	if (!mcMemoryList.IsEmpty())
	{
		if (iCachedSize <= iRemainingAfterLast)
		{
			psTail = mcMemoryList.GetLastDescriptor();
			psCacheBasedDescriptor = (SMemoryCacheDescriptor*)RemapSinglePointer(psTail, iDescriptorSize + psTail->GetSize());
		}
		else
		{
			//Cycle back to the beginning of the cache.
			psCacheBasedDescriptor = mcMemoryList.GetCache();
		}
		uiNumOverlapping = mcMemoryList.FindOverlapping(psCacheBasedDescriptor, iCachedSize, &pcPreAllocationResult->mapEvictedCacheDescriptors);
		if (pcPreAllocationResult->mapEvictedCacheDescriptors.NumElements() != uiNumOverlapping)
		{
			//One not in the list would be written over without being evicted.
			return gcLogger.Error2(__METHOD__, " There is no memory for the list of the elements to evict.", NULL);
		}
	}
	else
	{
		psCacheBasedDescriptor = mcMemoryList.GetCache();
	}

	pcPreAllocationResult->muiCachedSize = iCachedSize;
	pcPreAllocationResult->mpsDescriptor = psCacheBasedDescriptor;  //psCacheBasedDescriptor will look like garbage until it is initialised in PostAllocate.

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::PostAllocate(CMemoryCacheAllocation* pcPreAllocated)
{
	SMemoryCacheDescriptor*		psCacheBasedDescriptor;
	SMemoryCacheDescriptor*		psLastOverlap;
	SMemoryCacheDescriptor*		psFirstOverlap;

	mcMemoryList.ValidateEnds();

	if (pcPreAllocated->muiCachedSize > mcMemoryList.GetCacheSize())
	{
		return NULL;
	}

	if (pcPreAllocated->HasOverlaps())
	{
		psLastOverlap = (SMemoryCacheDescriptor*)(pcPreAllocated->mapEvictedCacheDescriptors.GetPtr(pcPreAllocated->mapEvictedCacheDescriptors.NumElements() -1));
		psFirstOverlap = (SMemoryCacheDescriptor*)(pcPreAllocated->mapEvictedCacheDescriptors.GetPtr(0));

		if (mcMemoryList.IsLast(psLastOverlap))
		{
			psCacheBasedDescriptor = mcMemoryList.OneAllocation();  //If the last overlapping cache descriptor points to the last cache descriptor in the cache then everything is being evicted.
		}
		else
		{
			psCacheBasedDescriptor = pcPreAllocated->mpsDescriptor;

			mcMemoryList.SetEndsForPostAllocate(psCacheBasedDescriptor, psFirstOverlap, psLastOverlap);
		}
	}
	else
	{
		psCacheBasedDescriptor = mcMemoryList.InsertNext(pcPreAllocated->mpsDescriptor);
	}

	psCacheBasedDescriptor->SetSize(pcPreAllocated->muiSize);
	return mcMemoryList.GetData(psCacheBasedDescriptor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::Allocate(lsize uiDataSize)
{
	CMemoryCacheAllocation	cPreAllocation;
	bool					bResult;
	void*					pvCache;
	size					i;
	size					j;
	size					iNumEvictions;
	SMemoryCacheDescriptor*	psDescriptor;
	void*					pvEvictedData;

	cPreAllocation.Init(uiDataSize);

	bResult = PreAllocate(&cPreAllocation);
	if (!bResult)
	{
		cPreAllocation.Kill();
		return NULL;
	}

	if (mpcEvictionCallback)
	{
		iNumEvictions = cPreAllocation.NumElements();
		for (i = 0; i < iNumEvictions; i++)
		{
			psDescriptor = cPreAllocation.Get(i);
			pvEvictedData = mcMemoryList.GetData(psDescriptor);
			if (!mpcEvictionCallback->CacheDataEvicted(pvEvictedData, psDescriptor))
			{
				//It stays, so there is no room.  Those before it have gone.
				for (j = 0; j < i; j++)
				{
					mcMemoryList.Deallocate(cPreAllocation.Get(j));
				}
				cPreAllocation.Kill();
				return NULL;
			}
		}
	}

	pvCache = PostAllocate(&cPreAllocation);
	cPreAllocation.Kill();

	return pvCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryCache::GetSize(void* pvData)
{
	return mcMemoryList.GetSize(pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::StartIteration(void)
{
	return mcMemoryList.StartIteration();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::Iterate(void* pvCurrent)
{
	return mcMemoryList.Iterate(pvCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::GetFirst(void)
{
	return mcMemoryList.GetFirst();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::GetLast(void)
{
	return mcMemoryList.GetLast();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::GetNext(void* pvCurrent)
{
	return mcMemoryList.GetNext(pvCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::GetPrev(void* pvCurrent)
{
	return mcMemoryList.GetPrev(pvCurrent);
}


//////////////////////////////////////////////////////////////////////////
//
// Empties the cache; its memory is zeroed too only if bZeroMemory
// (CCircularMemoryList::Clear).
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCache::Clear(bool bZeroMemory)
{
	mcMemoryList.Clear(bZeroMemory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCache::Deallocate(void* pvCache)
{
	mcMemoryList.Deallocate(pvCache);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryCache::NumElements(void)
{
	return mcMemoryList.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryCache::NumElements(lsize iSize)
{
	return mcMemoryList.NumElements(iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryCache::GetDescriptorSize(void) const
{
	return mcMemoryList.GetDescriptorSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryCache::GetCacheSize(void) const
{
	return mcMemoryList.GetCacheSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CMemoryCache::GetCache(void) const
{
	return mpvCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CMemoryCache::GetAllocatedSize(void)
{
	return mcMemoryList.GetAllocatedSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryCache::CanCache(lsize uiDataSize)
{
	return mcMemoryList.CanCache(uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryCache::ValidateCache(void)
{
	return mcMemoryList.ValidateCache();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCache::Dump(void)
{
	mcMemoryList.Dump();
}

