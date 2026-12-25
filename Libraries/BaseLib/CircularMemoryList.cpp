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
#include "PointerRemapper.h"
#include "Chars.h"
#include "CircularMemoryList.h"


//I don't understand
#define CIRCULAR_MEMORY_LIST_ONE ((SMemoryCacheDescriptor*)1)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Init(void* pvCache, lsize uiByteSize, lsize iDescriptorSize, bool bZeroMemory)
{
	miDescriptorSize = iDescriptorSize;

	if (uiByteSize >= sizeof(SCircularMemoryList))
	{
		mpsDetail = (SCircularMemoryList*)pvCache;
		mpvCache = (SMemoryCacheDescriptor*)RemapSinglePointer(pvCache, sizeof(SCircularMemoryList));
		mpsDetail->muiCacheSize = uiByteSize - sizeof(SCircularMemoryList);
		Clear(bZeroMemory);
	}
	else
	{
		mpvCache = NULL;
		mpsDetail = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::InitExisting(void* pvCache, lsize uiByteSize, lsize iDescriptorSize)
{
	miDescriptorSize = iDescriptorSize;
	mpsDetail = (SCircularMemoryList*)pvCache;
	mpvCache = (SMemoryCacheDescriptor*)RemapSinglePointer(pvCache, sizeof(SCircularMemoryList));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Kill(void)
{
	mpvCache = NULL;
	mpsDetail = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Remap(void* pvNewCache, lsize uiByteSize)
{
	if (pvNewCache != mpsDetail)
	{
		RemapDifferentMemory(RemapSinglePointer(pvNewCache, sizeof(SCircularMemoryList)), uiByteSize - sizeof(SCircularMemoryList));
	}
	else
	{
		RemapSameMemory(uiByteSize - sizeof(SCircularMemoryList));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Remap(SCircularMemoryList* pvNewCache, lsize uiByteSize)
{
	if (pvNewCache)
	{
		mpsDetail = pvNewCache;
		mpvCache = (SMemoryCacheDescriptor*)RemapSinglePointer(pvNewCache, sizeof(SCircularMemoryList));
		if (mpsDetail->muiCacheSize != uiByteSize - sizeof(SCircularMemoryList))
		{
			RemapSameMemory(uiByteSize - sizeof(SCircularMemoryList));
		}
	}
	else
	{
		mpsDetail = NULL;
		mpvCache = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::RemapDifferentMemory(void* pvNewCache, lsize uiCacheSize)
{
	SMemoryCacheDescriptor*		psCacheBasedDescriptor;
	lsize						uiSize;
	SMemoryCacheDescriptor*		psNewPrev;
	SMemoryCacheDescriptor*		psNew;

	if (!IsEmpty())
	{

		psCacheBasedDescriptor = GetFirstDescriptor();
		psNewPrev = NULL;
		psNew = (SMemoryCacheDescriptor*)pvNewCache;
		do
		{
			uiSize = miDescriptorSize + psCacheBasedDescriptor->GetSize();
			memcpy(psNew, psCacheBasedDescriptor, uiSize);

			psNew->ClearNext();
			psNew->SetPrev(MapFromCacheBasedToZeroBased(pvNewCache, psNewPrev));
			if (psNewPrev != NULL)
			{
				psNewPrev->SetNext(MapFromCacheBasedToZeroBased(pvNewCache, psNew));
			}

			psNewPrev = psNew;
			psNew = (SMemoryCacheDescriptor*)RemapSinglePointer(psNew, uiSize);
			psCacheBasedDescriptor = GetNextDescriptor(psCacheBasedDescriptor);
		}
		while (!IsFirst(psCacheBasedDescriptor));

		mpvCache = (SMemoryCacheDescriptor*)pvNewCache;
		mpsDetail = (SCircularMemoryList*)RemapSinglePointer(pvNewCache, -((ptrdiff_t)sizeof(SCircularMemoryList)));
		mpsDetail->muiCacheSize = uiCacheSize;

		//Both ends before either's descriptor is asked for: a list with no tail is empty, and has none.
		mpsDetail->mpsHead = CIRCULAR_MEMORY_LIST_ONE;
		mpsDetail->mpsTail = MapFromCacheBasedToZeroBased(psNewPrev);
		//noinspection RepeatedExpression: the ring's two ends joined, a call each; a function would say no more.
		GetFirstDescriptor()->SetPrev(mpsDetail->mpsTail);
		GetLastDescriptor()->SetNext(mpsDetail->mpsHead);
	}
	else
	{
		mpvCache = (SMemoryCacheDescriptor*)pvNewCache;
		mpsDetail = (SCircularMemoryList*)RemapSinglePointer(pvNewCache, -((ptrdiff_t)sizeof(SCircularMemoryList)));
		mpsDetail->muiCacheSize = uiCacheSize;

		mpsDetail->mpsHead = NULL;
		mpsDetail->mpsTail = NULL;
	}

#ifdef _DEBUG
	ValidateCache();
#endif
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::RemapSameMemory(lsize uiCacheSize)
{
	SMemoryCacheDescriptor*		psCacheBasedDescriptor;
	SMemoryCacheDescriptor*		psLargest;
	SMemoryCacheDescriptor*		psNew;
	SMemoryCacheDescriptor*		psNext;
	lsize						uiSize;
	lsize						uiRemaining;

	mpsDetail->muiCacheSize = uiCacheSize;
	if (mpvCache == GetFirst() || mpsDetail->mpsHead == NULL)
	{
		return;
	}

	psCacheBasedDescriptor = GetFirstDescriptor();
	psLargest = NULL;
	do
	{
		if (psCacheBasedDescriptor < GetPrevDescriptor(psCacheBasedDescriptor))
		{
			if (!psCacheBasedDescriptor->IsPrev(mpsDetail->mpsTail))
			{
				psLargest = GetPrevDescriptor(psCacheBasedDescriptor);
				break;
			}
		}
		psCacheBasedDescriptor = GetNextDescriptor(psCacheBasedDescriptor);
	}
	while (!IsFirst(psCacheBasedDescriptor));

	if (psLargest == NULL)
	{
		return;
	}

	psNew = NULL;
	psCacheBasedDescriptor = GetNextDescriptor(psLargest);
	do
	{
		uiSize = miDescriptorSize + psCacheBasedDescriptor->GetSize();
		uiRemaining = RemainingAfter(psLargest);
		if (uiRemaining >= uiSize)
		{
			psNew = (SMemoryCacheDescriptor*)RemapSinglePointer(psLargest, psLargest->GetSize() + miDescriptorSize);
		}
		else
		{
			psNew = (SMemoryCacheDescriptor*)mpvCache;
		}

		//Moved to the block's start it can lie over its old place, whose link is wanted after.
		psNext = GetNextDescriptor(psCacheBasedDescriptor);
		memmove(psNew, psCacheBasedDescriptor, uiSize);

		psLargest->SetNext(MapFromCacheBasedToZeroBased(psNew));
		psNew->SetPrev(MapFromCacheBasedToZeroBased(psLargest));
		GetPrevDescriptor(psNew)->SetNext(MapFromCacheBasedToZeroBased(psNew));

		psLargest = psNew;

		psCacheBasedDescriptor = psNext;
	}
	while (!IsFirst(psCacheBasedDescriptor));

	mpsDetail->mpsTail = MapFromCacheBasedToZeroBased(psLargest);
	GetFirstDescriptor()->SetPrev(mpsDetail->mpsTail);
	GetLastDescriptor()->SetNext(mpsDetail->mpsHead);
}


//////////////////////////////////////////////////////////////////////////
//
// Empties the list.  The cache's bytes are left as they are unless
// bZeroMemory: nothing reads them but through the descriptors Allocate
// writes (as a cache grown by Remap isn't cleared).  Clearing them all was
// most of an object test's time on the W65C816 (12% of TestStandardLib65
// 816).
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Clear(bool bZeroMemory)
{
	if (mpsDetail == NULL)
	{
		return;
	}

	mpsDetail->mpsTail = NULL;
	mpsDetail->mpsHead = NULL;
	if (bZeroMemory)
	{
		memset(mpvCache, 0, mpsDetail->muiCacheSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Deallocate(void* pvData)
{
	SMemoryCacheDescriptor* psDescriptor;

	if (pvData)
	{
		psDescriptor = (SMemoryCacheDescriptor*)RemapSinglePointer(pvData, -((ptrdiff)miDescriptorSize));
		Deallocate(psDescriptor);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Deallocate(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	if (IsEmpty())
	{
		return;
	}

	if (IsFirst(psCacheBasedDescriptor) && IsLast(psCacheBasedDescriptor))
	{
		mpsDetail->mpsHead = NULL;
		mpsDetail->mpsTail = NULL;
		return;
	}

	if (!IsFirst(psCacheBasedDescriptor))
	{
		GetPrevDescriptor(psCacheBasedDescriptor)->SetNext(psCacheBasedDescriptor->GetNext());
	}
	else
	{
		GetPrevDescriptor(psCacheBasedDescriptor)->SetNext(psCacheBasedDescriptor->GetNext());
		mpsDetail->mpsHead = psCacheBasedDescriptor->GetNext();
	}

	if (!IsLast(psCacheBasedDescriptor))
	{
		GetNextDescriptor(psCacheBasedDescriptor)->SetPrev(psCacheBasedDescriptor->GetPrev());
	}
	else
	{
		GetNextDescriptor(psCacheBasedDescriptor)->SetPrev(psCacheBasedDescriptor->GetPrev());
		mpsDetail->mpsTail = psCacheBasedDescriptor->GetPrev();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// 0 for a list with no memory (its cache couldn't be allocated): nothing
// fits in it.
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::GetCacheSize(void) const
{
	return (mpsDetail != NULL) ? mpsDetail->muiCacheSize : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::GetAllocatedSize(void)
{
	SMemoryCacheDescriptor*	psIter;
	lsize					uiSize;

	uiSize = 0;
	psIter = StartDescriptorIteration();
	while (psIter)
	{
		uiSize += psIter->GetSize() + miDescriptorSize;
		psIter = IterateDescriptor(psIter);
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::GetFirstDescriptor(void)
{
	return (mpsDetail != NULL) ? MapFromZeroBasedToCacheBased(mpsDetail->mpsHead) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::GetNextDescriptor(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	if (!psCacheBasedDescriptor)
	{
		return NULL;
	}

	return MapFromZeroBasedToCacheBased(psCacheBasedDescriptor->GetNext());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::GetPrevDescriptor(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	if (!psCacheBasedDescriptor)
	{
		return NULL;
	}

	return MapFromZeroBasedToCacheBased(psCacheBasedDescriptor->GetPrev());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::GetLastDescriptor(void)
{
	return (mpsDetail != NULL) ? MapFromZeroBasedToCacheBased(mpsDetail->mpsTail) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::GetSize(void* pvCacheBasedData)
{
	SMemoryCacheDescriptor* psDescriptor;

	psDescriptor = GetDescriptorNoRemap(pvCacheBasedData);
	return psDescriptor->GetSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::NumElements(void)
{
	SMemoryCacheDescriptor*			psDescriptor;
	lsize							iNum;

	if (IsEmpty())
	{
		return 0;
	}

	iNum = 0;
	psDescriptor = StartDescriptorIteration();
	while (psDescriptor)
	{
		iNum++;
		psDescriptor = IterateDescriptor(psDescriptor);
	}
	return iNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::GetDescriptorSize(void) const
{
	return miDescriptorSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::GetData(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	if (psCacheBasedDescriptor)
	{
		return RemapSinglePointer(psCacheBasedDescriptor, miDescriptorSize);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::GetDescriptorNoRemap(void* pvCacheBasedData)
{
	if (pvCacheBasedData)
	{
		return (SMemoryCacheDescriptor*)RemapSinglePointer(pvCacheBasedData, -((ptrdiff)(miDescriptorSize)));
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::GetCache(void) const
{
	return mpvCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::CanCache(lsize uiDataSize)
{
	//The first test is for a size that wraps with the descriptor's.
	return (uiDataSize <= GetCacheSize()) && ((miDescriptorSize + uiDataSize) <= GetCacheSize());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::NumElements(lsize iSize)
{
	SMemoryCacheDescriptor*		psDescriptor;
	lsize						iNum;

	if (IsEmpty())
	{
		return 0;
	}

	iNum = 0;
	psDescriptor = StartDescriptorIteration();
	while (psDescriptor)
	{
		if (psDescriptor->IsSize(iSize))
		{
			iNum++;
		}
		psDescriptor = IterateDescriptor(psDescriptor);
	}
	return iNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::IsEmpty(void) const
{
	return mpsDetail == NULL || mpsDetail->mpsTail == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::StartDescriptorIteration(void)
{
	return GetFirstDescriptor();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::IterateDescriptor(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	SMemoryCacheDescriptor*		mpsCacheBasedHead;

	if (!psCacheBasedDescriptor)
	{
		return NULL;
	}

	mpsCacheBasedHead = GetFirstDescriptor();
	psCacheBasedDescriptor = MapFromZeroBasedToCacheBased(psCacheBasedDescriptor->GetNext());
	if (psCacheBasedDescriptor != mpsCacheBasedHead)
	{
		return psCacheBasedDescriptor;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::Dump(void)
{
	SMemoryCacheDescriptor*		psDescriptor;
	CChars						sz;
	char*						pvData;
	lsize						iLen;
	SMemoryCacheDescriptor*		psCurrent;
	SMemoryCacheDescriptor*		psNext;
	SMemoryCacheDescriptor*		psPrev;

	sz.Init();

	sz.Append("Data Cache (Elements: ");
	sz.Append(NumElements());
	sz.Append(", Size: ");
	sz.Append(GetCacheSize());
	sz.Append(")\n");
	sz.Append("---------------\n");

	psDescriptor = StartDescriptorIteration();
	while (psDescriptor)
	{
		pvData = (char*)RemapSinglePointer(psDescriptor, miDescriptorSize);
		iLen = psDescriptor->GetSize();
		psNext = psDescriptor->GetNext();
		psPrev = psDescriptor->GetPrev();

		psCurrent = MapFromCacheBasedToZeroBased(psDescriptor);
		sz.AppendHexHiLo(&psCurrent, 4);
		sz.Append(": (Ln:");
		sz.AppendHexHiLo(&iLen, 4);
		sz.Append(" Da:");
		sz.AppendHexHiLo(&psDescriptor, 4);
		sz.Append(" Nx:");
		sz.AppendHexHiLo(&psNext, 4);
		sz.Append(" Pv:");
		sz.AppendHexHiLo(&psPrev, 4);
		sz.Append(") ");

		sz.AppendData(pvData, iLen, 80);
		sz.AppendNewLine();
		psDescriptor = IterateDescriptor(psDescriptor);
	}
	sz.AppendNewLine();
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::OneAllocation(void)
{
	SMemoryCacheDescriptor* psCacheBasedDescriptor;

	if (mpsDetail == NULL)
	{
		return NULL;
	}

	psCacheBasedDescriptor = (SMemoryCacheDescriptor*)mpvCache;

	mpsDetail->mpsHead = CIRCULAR_MEMORY_LIST_ONE;
	mpsDetail->mpsTail = CIRCULAR_MEMORY_LIST_ONE;

	psCacheBasedDescriptor->SetNext(mpsDetail->mpsHead);
	psCacheBasedDescriptor->SetPrev(mpsDetail->mpsHead);

	return psCacheBasedDescriptor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::InsertNext(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	SMemoryCacheDescriptor*	psTail;
	SMemoryCacheDescriptor*	psHead;

	if (IsEmpty())
	{
		psCacheBasedDescriptor = OneAllocation();
	}
	else
	{
		psTail = MapFromZeroBasedToCacheBased(mpsDetail->mpsTail);
		psHead = MapFromZeroBasedToCacheBased(mpsDetail->mpsHead);
		psTail->SetNext(MapFromCacheBasedToZeroBased(psCacheBasedDescriptor));
		psHead->SetPrev(MapFromCacheBasedToZeroBased(psCacheBasedDescriptor));

		psCacheBasedDescriptor->SetNext(mpsDetail->mpsHead);
		psCacheBasedDescriptor->SetPrev(mpsDetail->mpsTail);

		mpsDetail->mpsTail = MapFromCacheBasedToZeroBased(psCacheBasedDescriptor);
	}

	return psCacheBasedDescriptor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::Overlaps(SMemoryCacheDescriptor* pvCacheBasedNew, lsize uiNewSize, SMemoryCacheDescriptor* psCacheBasedExisting)
{
	ptr		uiNewStart;
	ptr		uiNewEnd;  //Inclusive

	ptr		uiNextStart;
	ptr		uiNextEnd; //Inclusive

	if (psCacheBasedExisting == NULL)
	{
		return false;
	}

	uiNewStart = (ptr)pvCacheBasedNew;
	uiNewEnd = uiNewStart + uiNewSize - 1;

	uiNextStart = (ptr)psCacheBasedExisting;
	uiNextEnd = uiNextStart + psCacheBasedExisting->GetSize() + miDescriptorSize - 1;

	if ((uiNewStart <= uiNextStart) && (uiNewEnd >= uiNextStart))
	{
		return true;
	}
	if ((uiNewStart <= uiNextEnd) && (uiNewEnd >= uiNextEnd))
	{
		return true;
	}
	if ((uiNewStart >= uiNextStart) && (uiNewStart <= uiNextEnd))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::RemainingAfterTail(void)
{
	if (IsEmpty())
	{
		return GetCacheSize();
	}
	else
	{
		return RemainingAfter(GetLastDescriptor());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CCircularMemoryList::RemainingAfter(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	lsize		iAllocated;

	iAllocated = (lsize)((ptr)psCacheBasedDescriptor - (ptr)mpvCache);
	iAllocated += (psCacheBasedDescriptor->GetSize() + miDescriptorSize);
	if (iAllocated < mpsDetail->muiCacheSize)
	{
		return mpsDetail->muiCacheSize - iAllocated;
	}
	else
	{
		return 0;
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::ValidateEnds(void)
{
	SMemoryCacheDescriptor*		psTail;
	SMemoryCacheDescriptor*		psHead;

	if (mpsDetail == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cache is NULL.", NULL);
	}

	psHead = mpsDetail->mpsHead;
	psTail = mpsDetail->mpsTail;

	if (psHead == NULL)
	{
		if (psTail != NULL)
		{
			return gcLogger.Error2(__METHOD__, " Head is NULL but Tail is not NULL.", NULL);
		}
	}

	if (psTail == NULL)
	{
		if (psHead != NULL)
		{
			return gcLogger.Error2(__METHOD__, " Tail is NULL but Head is not NULL.", NULL);
		}
	}

	if (psHead > (SMemoryCacheDescriptor*)mpsDetail->muiCacheSize)
	{
		return gcLogger.Error2(__METHOD__, " Head pointer [", PointerToString(psHead), "] is corrupt.", NULL);
	}

	if (psTail > (SMemoryCacheDescriptor*)mpsDetail->muiCacheSize)
	{
		return gcLogger.Error2(__METHOD__, " Tail pointer [", PointerToString(psTail), "] is corrupt.", NULL);
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::ValidateCache(void)
{
	SMemoryCacheDescriptor*		psCacheBasedDescriptor;
	lsize						iCount;
	void*						pvLastCacheByte;
	void*						pvEndDesc;

	if (mpvCache == NULL)
	{
		return gcLogger.Error2(__METHOD__, " Cache is NULL.", NULL);
	}
	if (mpsDetail->muiCacheSize == 0)
	{
		return gcLogger.Error2(__METHOD__, " Cache Size is zero.", NULL);
	}

	if (!ValidateEnds())
	{
		return false;
	}

	if (mpsDetail->mpsHead == NULL)
	{
		return true;
	}

	pvLastCacheByte = RemapSinglePointer(mpvCache, mpsDetail->muiCacheSize);
	iCount = 0;
	psCacheBasedDescriptor = GetFirstDescriptor();
	do
	{
		if (psCacheBasedDescriptor->GetNext() == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Descriptor [", SizeToString(iCount), "] Next is NULL.", NULL);
		}
		if (psCacheBasedDescriptor->GetPrev() == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Descriptor [", SizeToString(iCount), "] Prev is NULL.", NULL);
		}

		if (GetPrevDescriptor(psCacheBasedDescriptor)->GetNext() != MapFromCacheBasedToZeroBased(psCacheBasedDescriptor))
		{
			return gcLogger.Error2(__METHOD__, " Descriptor [", SizeToString(iCount), "] Prev.Next is not Descriptor.", NULL);
		}
		if (GetNextDescriptor(psCacheBasedDescriptor)->GetPrev() != MapFromCacheBasedToZeroBased(psCacheBasedDescriptor))
		{
			return gcLogger.Error2(__METHOD__, " Descriptor [", SizeToString(iCount), "] Next.Prev is not Descriptor.", NULL);
		}

		if (psCacheBasedDescriptor->GetSize() == 0)
		{
			return gcLogger.Error2(__METHOD__, " Descriptor [", SizeToString(iCount), "] Next.Size is zero.", NULL);
		}

		pvEndDesc = RemapSinglePointer(psCacheBasedDescriptor, psCacheBasedDescriptor->GetSize() + miDescriptorSize);
		if (pvEndDesc > pvLastCacheByte)
		{
			return gcLogger.Error2(__METHOD__, " Descriptor [", SizeToString(iCount), "]'s bytes extend passed the end of the cache.", NULL);
		}

		iCount++;
		psCacheBasedDescriptor = GetNextDescriptor(psCacheBasedDescriptor);
	}
	while (!IsFirst(psCacheBasedDescriptor));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::MapFromZeroBasedToCacheBased(SMemoryCacheDescriptor* psZeroBasedDescriptor)
{
	if (psZeroBasedDescriptor)
	{
		return (SMemoryCacheDescriptor*)RemapSinglePointer(psZeroBasedDescriptor, ((ptrdiff_t)mpvCache) - 1);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::MapFromCacheBasedToZeroBased(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	if (psCacheBasedDescriptor)
	{
		return (SMemoryCacheDescriptor*)RemapSinglePointer(psCacheBasedDescriptor, (-(ptrdiff_t)mpvCache) + 1);
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::MapFromZeroBasedToCacheBased(void* pvCache, SMemoryCacheDescriptor* psZeroBasedDescriptor)
{
	return (SMemoryCacheDescriptor*)RemapSinglePointer(psZeroBasedDescriptor, ((ptrdiff_t)pvCache) - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SMemoryCacheDescriptor* CCircularMemoryList::MapFromCacheBasedToZeroBased(void* pvCache, SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	return (SMemoryCacheDescriptor*)RemapSinglePointer(psCacheBasedDescriptor, (-(ptrdiff_t)pvCache) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCircularMemoryList::SetEndsForPostAllocate(SMemoryCacheDescriptor* psCacheBasedDescriptor, SMemoryCacheDescriptor* psFirstOverlap, SMemoryCacheDescriptor* psLastOverlap)
{
	SMemoryCacheDescriptor*	psFirstPrev;
	SMemoryCacheDescriptor*	psNextAfterLast;

	if (IsLast(psLastOverlap))
	{
		gcLogger.Error2(__METHOD__, " The last overlapped element may not be the newest.", NULL);
		return;
	}

	psFirstPrev = GetPrevDescriptor(psFirstOverlap);
	psFirstPrev->SetNext(MapFromCacheBasedToZeroBased(psCacheBasedDescriptor));

	psNextAfterLast = GetNextDescriptor(psLastOverlap);
	mpsDetail->mpsTail = MapFromCacheBasedToZeroBased(psCacheBasedDescriptor);
	mpsDetail->mpsHead = MapFromCacheBasedToZeroBased(psNextAfterLast);
	GetFirstDescriptor()->SetPrev(mpsDetail->mpsTail);

	GetLastDescriptor()->SetNext(mpsDetail->mpsHead);
	GetLastDescriptor()->SetPrev(MapFromCacheBasedToZeroBased(psFirstPrev));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::IsFirst(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	return GetFirstDescriptor() == psCacheBasedDescriptor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCircularMemoryList::IsLast(SMemoryCacheDescriptor* psCacheBasedDescriptor)
{
	return GetLastDescriptor() == psCacheBasedDescriptor;
}





//////////////////////////////////////////////////////////////////////////
//
// The elements in the way of uiNewSize bytes at psCachedBasedNew, oldest
// first, from the head on: a new element goes after the tail or at the
// cache's start, so they are in a row.  At the start of a cache whose tail
// is below its head, the elements from the head to the cache's end are
// older than those the new one lies over, and lie past the space it didn't
// fit in: they are in the way too, or the row would stop at the first of
// them and the new one be written over elements still in the list.
//
//////////////////////////////////////////////////////////////////////////
size CCircularMemoryList::FindOverlapping(SMemoryCacheDescriptor* psCachedBasedNew, lsize uiNewSize, CArrayVoidPtr* pasOverlappingCacheDescriptors)
{
	SMemoryCacheDescriptor*	psCacheBasedNext;
	SMemoryCacheDescriptor*	psTail;
	lsize					iCount;
	bool					bAtStart;

	iCount = 0;
	psCacheBasedNext = GetFirstDescriptor();
	psTail = GetLastDescriptor();
	bAtStart = psCachedBasedNew <= psTail;
	for (;;)
	{
		if ((bAtStart && (psCacheBasedNext > psTail)) || Overlaps(psCachedBasedNew, uiNewSize, psCacheBasedNext))
		{
			pasOverlappingCacheDescriptors->Add(psCacheBasedNext);
			psCacheBasedNext = GetNextDescriptor(psCacheBasedNext);
			iCount++;
			if (IsFirst(psCacheBasedNext))
			{
				return iCount;
			}
		}
		else
		{
			return iCount;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::StartIteration(void)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = StartDescriptorIteration();
	pvData = GetData(psDesc);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::Iterate(void* pvCurrent)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetDescriptorNoRemap(pvCurrent);
	psDesc = IterateDescriptor(psDesc);
	pvData = GetData(psDesc);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::GetFirst(void)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetFirstDescriptor();
	pvData = GetData(psDesc);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::GetLast(void)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetLastDescriptor();
	pvData = GetData(psDesc);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::GetNext(void* pvCurrent)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetDescriptorNoRemap(pvCurrent);
	psDesc = GetNextDescriptor(psDesc);
	pvData = GetData(psDesc);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CCircularMemoryList::GetPrev(void* pvCurrent)
{
	SMemoryCacheDescriptor*	psDesc;
	void*					pvData;

	psDesc = GetDescriptorNoRemap(pvCurrent);
	psDesc = GetPrevDescriptor(psDesc);
	pvData = GetData(psDesc);
	return pvData;
}
