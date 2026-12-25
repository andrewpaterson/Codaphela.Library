#include <string.h>
#include "BaseLib/MemoryCache.h"
#include "BaseLib/CircularMemoryList.h"
#include "BaseLib/MemoryCacheEvictedData.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StdRandom.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void FillCachedElement(void* pvData, int iSize, char c)
{
	memset(pvData, c, iSize-1);
	((char*)pvData)[iSize-1] = '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertElement(void* pvData, size uiDataSize, char cExpected)
{
	char* szData;
	CChars	szExpected;

	szData = (char*)pvData;
	szExpected.Init();
	szExpected.Append(cExpected, uiDataSize - 1);
	AssertString(szExpected.Text(), szData);
	szExpected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertCacheElement(CMemoryCache* pcCache, void* pvData, size uiDataSize, char cExpected)
{
	AssertLSize(uiDataSize, pcCache->GetSize(pvData));

	AssertElement(pvData, uiDataSize, cExpected);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertLinkOrder(CMemoryCache* pcCache)
{
	void*					psCacheDesc;
	void*					psCacheDescReverse;
	CArrayVoidPtr			cPointers;
	size						i;

	AssertPointer(pcCache->GetPrev(pcCache->GetFirst()), pcCache->GetLast());
	AssertPointer(pcCache->GetNext(pcCache->GetLast()), pcCache->GetFirst());

	cPointers.Init();
	psCacheDesc = pcCache->GetFirst();

	for (;;)
	{
		cPointers.Add(psCacheDesc);
		psCacheDesc = pcCache->GetNext(psCacheDesc);
		if (psCacheDesc == pcCache->GetFirst())
		{
			break;
		}
	}

	psCacheDesc = pcCache->GetLast();
	i = cPointers.NumElements();
	do
	{
		i--;
		psCacheDescReverse = (SMemoryCacheDescriptor*)cPointers.GetPtr(i);
		
		AssertPointer(psCacheDesc, psCacheDescReverse);

		psCacheDesc = pcCache->GetPrev(psCacheDesc);
	}
	while (i != 0);

	cPointers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertCache(CMemoryCache* pcCache, int iFirstLength, char cFirstChar)
{
	void*		psFirst;
	void*		psLast;

	AssertLSize(1, pcCache->NumElements());
	
	psFirst = pcCache->GetFirst();
	AssertNotNull(psFirst);
	AssertPointer(psFirst, pcCache->GetNext(psFirst));

	psLast = pcCache->GetLast();
	AssertPointer(psFirst, psLast);

	AssertPointer(psLast, pcCache->GetNext(psLast));
	
	AssertCacheElement(pcCache, psFirst, iFirstLength, cFirstChar);

	AssertLinkOrder(pcCache);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertCache(CMemoryCache* pcCache, int iFirstLength, char cFirstChar, int iSecondLength, char cSecondChar)
{
	void*		psFirst;
	void*		psLast;

	AssertLSize(2, pcCache->NumElements());

	psFirst = pcCache->GetFirst();
	psLast = pcCache->GetLast();
	AssertNotNull(psFirst);
	AssertFalse(psFirst == psLast);

	AssertPointer(psLast, pcCache->GetNext(psFirst));
	AssertPointer(psFirst, pcCache->GetNext(psLast));

	AssertCacheElement(pcCache, psFirst, iFirstLength, cFirstChar);
	AssertCacheElement(pcCache, psLast, iSecondLength, cSecondChar);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertCache(CMemoryCache* pcCache, int iLen1, char c1, int iLen2, char c2, int iLen3, char c3)
{
	void*		psFirst;
	void*		psLast;

	AssertLSize(3, pcCache->NumElements());

	psFirst = pcCache->GetFirst();
	psLast = pcCache->GetLast();
	AssertNotNull(psFirst);
	AssertFalse(psFirst == psLast);
	AssertFalse(pcCache->GetNext(psFirst) == psLast);

	AssertPointer(pcCache->GetNext(pcCache->GetNext(psFirst)), psLast);
	AssertPointer(pcCache->GetNext(psLast), psFirst);

	AssertCacheElement(pcCache, psFirst, iLen1, c1);
	AssertCacheElement(pcCache, pcCache->GetNext(psFirst), iLen2, c2);
	AssertCacheElement(pcCache, pcCache->GetNext(pcCache->GetNext(psFirst)), iLen3, c3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheSimple(void)
{
	CMemoryCache	cCache;
	void*			pvData;

	cCache.Init(52 + 2 * sizeof(SMemoryCacheDescriptor), NULL);

	pvData = cCache.Allocate(52);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 52, 'A');
	AssertCache(&cCache, 52, 'A');

	pvData = cCache.Allocate(20);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 20, 'B');
	AssertCache(&cCache, 20, 'B');

	pvData = cCache.Allocate(20);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 20, 'C');
	AssertCache(&cCache, 20, 'B', 20, 'C');

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheBrokenExample(void)
{
	CMemoryCache	cCache;
	void*			pvData;

	cCache.Init(52 + 2 * sizeof(SMemoryCacheDescriptor), NULL);

	pvData = cCache.Allocate(20);
	FillCachedElement(pvData, 20, 'A');
	AssertCache(&cCache, 20, 'A');

	pvData = cCache.Allocate(20);
	FillCachedElement(pvData, 20, 'B');
	AssertCache(&cCache, 20, 'A', 20, 'B');

	pvData = cCache.Allocate(20);
	FillCachedElement(pvData, 20, 'C');
	AssertCache(&cCache, 20, 'B', 20, 'C');

	pvData = cCache.Allocate(20);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 20, 'D');
	AssertCache(&cCache, 20, 'C', 20, 'D');

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheEvictAll(void)
{
	CMemoryCache	cCache;
	void*			pvData;

	cCache.Init(52 + 2 * sizeof(SMemoryCacheDescriptor), NULL);

	pvData = cCache.Allocate(17);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 17, 'A');
	AssertCache(&cCache, 17, 'A');

	pvData = cCache.Allocate(6);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 6, 'B');
	AssertCache(&cCache, 17, 'A', 6, 'B');

	pvData = cCache.Allocate(47);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 47, 'C');
	AssertCache(&cCache, 47, 'C');

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheEvictLeftmost(void)
{
	CMemoryCache	cCache;
	void*			pvData;

	cCache.Init(52 + 2 * sizeof(SMemoryCacheDescriptor), NULL);

	pvData = cCache.Allocate(8);
	FillCachedElement(pvData, 8, 'A');
	pvData = cCache.Allocate(9);
	FillCachedElement(pvData, 9, 'B');
	pvData = cCache.Allocate(8);
	FillCachedElement(pvData, 8, 'C');
	AssertCache(&cCache, 8, 'A', 9, 'B', 8, 'C');

	//Um, not sure why testing this here...
	pvData = cCache.Allocate(47);
	AssertNotNull(pvData);
	FillCachedElement(pvData, 47, 'C');
	AssertCache(&cCache, 47, 'C');

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheEvictRightmost(void)
{
	CMemoryCache	cCache;
	void*			pvData;
	size			uiCacheSize;
	size			uiLargest;

	//76 bytes in a 32 bit build.  The sizes below only evict as expected for a cache about this big.
	uiCacheSize = 40 + 3 * sizeof(SMemoryCacheDescriptor);
	uiLargest = uiCacheSize - sizeof(SMemoryCacheDescriptor);

	cCache.Init(uiCacheSize, NULL);
	AssertLSize(0, cCache.GetAllocatedSize());

	pvData = cCache.Allocate(8);
	FillCachedElement(pvData, 8, 'A');
	AssertLSize(8 + sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	pvData = cCache.Allocate(9);
	FillCachedElement(pvData, 9, 'B');
	AssertLSize(8 + 9 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	pvData = cCache.Allocate(8);
	FillCachedElement(pvData, 8, 'C');
	AssertLSize(8 + 9 + 8 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertLSize(25 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 8, 'A', 9, 'B', 8, 'C');

	pvData = cCache.Allocate(7);
	FillCachedElement(pvData, 7, 'D');
	AssertLSize(7 + 9 + 8 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertLSize(24 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 9, 'B', 8, 'C', 7, 'D');

	pvData = cCache.Allocate(6);
	FillCachedElement(pvData, 6, 'E');
	AssertLSize(8 + 7 + 6 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 8, 'C', 7, 'D', 6, 'E');

	pvData = cCache.Allocate(9);
	FillCachedElement(pvData, 9, 'F');
	AssertLSize(7 + 6 + 9 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 7, 'D', 6, 'E', 9, 'F');

	pvData = cCache.Allocate(8);
	FillCachedElement(pvData, 8, 'A');
	AssertLSize(9 + 8 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertLSize(17 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 9, 'F', 8, 'A');

	pvData = cCache.Allocate(17);
	FillCachedElement(pvData, 17, 'B');
	AssertLSize(17 + 8 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertLSize(25 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 8, 'A', 17, 'B');

	pvData = cCache.Allocate(9);
	FillCachedElement(pvData, 9, 'Z');
	AssertLSize(8 + 17 + 9 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 8, 'A', 17, 'B', 9, 'Z');

	pvData = cCache.Allocate(uiLargest);
	FillCachedElement(pvData, (int)uiLargest, 'Q');
	AssertLSize(uiCacheSize, cCache.GetAllocatedSize());
	AssertCache(&cCache, (int)uiLargest, 'Q');

	pvData = cCache.Allocate(uiLargest + 1);
	AssertNull(pvData);

	pvData = cCache.Allocate(32);
	FillCachedElement(pvData, 32, 'P');
	AssertLSize(32 + sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 32, 'P');

	pvData = cCache.Allocate(16);
	FillCachedElement(pvData, 16, 'R');
	AssertLSize(32 + 16 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCache(&cCache, 32, 'P', 16, 'R');

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheDeallocate(void)
{
	CMemoryCache	cCache;
	void*			pvA;
	void*			pvB;
	void*			pvC;

	cCache.Init(80 + 4 * sizeof(SMemoryCacheDescriptor), NULL);

	pvA = cCache.Allocate(8);
	FillCachedElement(pvA, 8, 'A');
	pvB = cCache.Allocate(9);
	FillCachedElement(pvB, 9, 'B');
	pvC = cCache.Allocate(8);
	FillCachedElement(pvC, 8, 'C');

	AssertCache(&cCache, 8, 'A', 9, 'B', 8, 'C');
	AssertLSize(25 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvA);
	AssertCache(&cCache, 9, 'B', 8, 'C');
	AssertLSize(17 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvC);
	AssertCache(&cCache, 9, 'B');
	AssertLSize(9 + sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvB);
	AssertLSize(0, cCache.GetAllocatedSize());

	pvA = cCache.Allocate(8);
	FillCachedElement(pvA, 8, 'A');
	pvB = cCache.Allocate(9);
	FillCachedElement(pvB, 9, 'B');
	pvC = cCache.Allocate(8);
	FillCachedElement(pvC, 8, 'C');

	AssertCache(&cCache, 8, 'A', 9, 'B', 8, 'C');
	AssertLSize(25 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvB);
	AssertCache(&cCache, 8, 'A', 8, 'C');
	AssertLSize(16 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvA);
	AssertCache(&cCache, 8, 'C');
	AssertLSize(8 + sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvC);
	AssertLSize(0, cCache.GetAllocatedSize());

	pvA = cCache.Allocate(8);
	FillCachedElement(pvA, 8, 'A');
	pvB = cCache.Allocate(9);
	FillCachedElement(pvB, 9, 'B');
	pvC = cCache.Allocate(8);
	FillCachedElement(pvC, 8, 'C');

	AssertCache(&cCache, 8, 'A', 9, 'B', 8, 'C');
	AssertLSize(25 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvB);
	AssertCache(&cCache, 8, 'A', 8, 'C');
	AssertLSize(16 + 2 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvC);
	AssertCache(&cCache, 8, 'A');
	AssertLSize(8 + sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	cCache.Deallocate(pvA);
	AssertLSize(0, cCache.GetAllocatedSize());

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCachePreallocate(void)
{
	CMemoryCache			cCache;
	void*					pvA;
	void*					pvB;
	void*					pvC;
	void*					pvD;
	void*					pv;
	CMemoryCacheEvictedData	cEvictedData;

	cCache.Init(80 + 4 * sizeof(SMemoryCacheDescriptor), &cEvictedData);

	cEvictedData.Init();
	pvA = cCache.Allocate(40);
	FillCachedElement(pvA, 40, 'A');
	AssertInt(0, cEvictedData.NumElements());
	cEvictedData.Kill();

	cEvictedData.Init();
	pvB = cCache.Allocate(40);
	FillCachedElement(pvB, 40, 'B');
	AssertInt(0, cEvictedData.NumElements());
	cEvictedData.Kill();

	cEvictedData.Init();
	pvC = cCache.Allocate(38);
	AssertInt(1, cEvictedData.NumElements());
	pv = cEvictedData.Get(0);
	AssertElement(pv, 40, 'A');
	FillCachedElement(pvC, 38, 'C');
	AssertCacheElement(&cCache, pvC, 38, 'C');
	cEvictedData.Kill();

	cEvictedData.Init();
	pvD = cCache.Allocate(38);
	AssertInt(1, cEvictedData.NumElements());
	pv = cEvictedData.Get(0);
	AssertElement(pv, 40, 'B');
	FillCachedElement(pvD, 38, 'D');
	AssertCacheElement(&cCache, pvD, 38, 'D');
	cEvictedData.Kill();

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheReallocate(void)
{
	CMemoryCache	cCache;
	void*			pvA;
	void*			pvB;
	void*			pvC;
	void*			pvD;
	void*			pvE;
	void*			pvF;
	void*			pvG;
	void*			pvH;
	void*			pvI;
	void*			psIter;
	void*			pvCache;
	size			uiOffsetB;
	size			uiOffsetC;
	size			uiOffsetD;

	cCache.Init(80 + 4 * sizeof(SMemoryCacheDescriptor), NULL);

	pvA = cCache.Allocate(20);
	FillCachedElement(pvA, 20, 'A');
	AssertTrue(cCache.ValidateCache());

	pvB = cCache.Allocate(24);
	FillCachedElement(pvB, 24, 'B');
	AssertTrue(cCache.ValidateCache());

	pvC = cCache.Allocate(28);
	FillCachedElement(pvC, 28, 'C');
	AssertTrue(cCache.ValidateCache());

	pvD = cCache.Allocate(18);
	FillCachedElement(pvD, 18, 'D');
	AssertTrue(cCache.ValidateCache());

	AssertLSize(3, cCache.NumElements());
	AssertLSize(70 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());
	AssertCacheElement(&cCache, pvB, 24, 'B');
	AssertCacheElement(&cCache, pvC, 28, 'C');
	AssertCacheElement(&cCache, pvD, 18, 'D');

	//Resize reallocs the cache which may or may not move it so compare offsets from the start of the cache, not pointers.
	pvCache = cCache.GetCache();
	uiOffsetB = (size)((ptr)pvB - (ptr)pvCache);
	uiOffsetC = (size)((ptr)pvC - (ptr)pvCache);
	uiOffsetD = (size)((ptr)pvD - (ptr)pvCache);

	cCache.Resize(172 + 7 * sizeof(SMemoryCacheDescriptor));
	Pass();

	AssertLSize(3, cCache.NumElements());
	AssertLSize(70 + 3 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	pvCache = cCache.GetCache();
	psIter = cCache.StartIteration();
	AssertSize(uiOffsetB, (size)((ptr)psIter - (ptr)pvCache));
	AssertCacheElement(&cCache, psIter, 24, 'B');

	psIter = cCache.Iterate(psIter);
	AssertSize(uiOffsetC, (size)((ptr)psIter - (ptr)pvCache));
	AssertCacheElement(&cCache, psIter, 28, 'C');

	//D had wrapped around to the start of the cache and is moved to after C.
	psIter = cCache.Iterate(psIter);
	AssertTrue(uiOffsetD != (size)((ptr)psIter - (ptr)pvCache));
	AssertCacheElement(&cCache, psIter, 18, 'D');

	psIter = cCache.Iterate(psIter);
	AssertNull(psIter);
	Pass();

	pvE = cCache.Allocate(20);
	FillCachedElement(pvE, 20, 'E');

	AssertLSize(4, cCache.NumElements());
	AssertLSize(90 + 4 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	pvF = cCache.Allocate(24);
	FillCachedElement(pvF, 24, 'F');

	pvG = cCache.Allocate(28);
	FillCachedElement(pvG, 28, 'G');

	pvH = cCache.Allocate(18);
	FillCachedElement(pvH, 18, 'H');

	AssertLSize(7, cCache.NumElements());
	AssertLSize(160 + 7 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	psIter = cCache.StartIteration();
	AssertCacheElement(&cCache, psIter, 24, 'B');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 28, 'C');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 18, 'D');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 20, 'E');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 24, 'F');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 28, 'G');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 18, 'H');

	psIter = cCache.Iterate(psIter);
	AssertNull(psIter);
	Pass();

	pvI = cCache.Allocate(32);
	FillCachedElement(pvI, 32, 'I');

	AssertLSize(6, cCache.NumElements());
	AssertLSize(140 + 6 * sizeof(SMemoryCacheDescriptor), cCache.GetAllocatedSize());

	psIter = cCache.StartIteration();
	AssertCacheElement(&cCache, psIter, 18, 'D');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 20, 'E');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 24, 'F');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 28, 'G');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 18, 'H');

	psIter = cCache.Iterate(psIter);
	AssertCacheElement(&cCache, psIter, 32, 'I');

	psIter = cCache.Iterate(psIter);
	AssertNull(psIter);
	Pass();

	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A circular memory list's cache is left as it is by Init and Clear, and
// zeroed only when they are asked to (bZeroMemory); the list is empty
// either way.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheClearZeroMemory(void)
{
	CCircularMemoryList	cList;
	uint8				auiBuffer[sizeof(SCircularMemoryList) + 64];
	uint8*				puiCache;
	size				i;
	size				uiZeros;
	size				uiPattern;

	puiCache = &auiBuffer[sizeof(SCircularMemoryList)];

	memset(auiBuffer, 0xA5, sizeof(auiBuffer));
	cList.Init(auiBuffer, sizeof(auiBuffer));
	AssertTrue(cList.IsEmpty());
	for (i = 0, uiPattern = 0; i < 64; i++)
	{
		uiPattern += (puiCache[i] == 0xA5) ? 1 : 0;
	}
	AssertSize(64, uiPattern);

	memset(puiCache, 0x5A, 64);
	cList.Clear();
	AssertTrue(cList.IsEmpty());
	for (i = 0, uiPattern = 0; i < 64; i++)
	{
		uiPattern += (puiCache[i] == 0x5A) ? 1 : 0;
	}
	AssertSize(64, uiPattern);

	cList.Clear(true);
	AssertTrue(cList.IsEmpty());
	for (i = 0, uiZeros = 0; i < 64; i++)
	{
		uiZeros += (puiCache[i] == 0) ? 1 : 0;
	}
	AssertSize(64, uiZeros);
	cList.Kill();

	memset(auiBuffer, 0xA5, sizeof(auiBuffer));
	cList.Init(auiBuffer, sizeof(auiBuffer), sizeof(SMemoryCacheDescriptor), true);
	AssertTrue(cList.IsEmpty());
	for (i = 0, uiZeros = 0; i < 64; i++)
	{
		uiZeros += (puiCache[i] == 0) ? 1 : 0;
	}
	AssertSize(64, uiZeros);
	cList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A cache with no memory, as one that couldn't be allocated has: its size
// is 0, it is empty, and nothing fits in it.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheNoMemory(void)
{
	CCircularMemoryList	cList;

	cList.Init(NULL, 0);
	AssertTrue(cList.IsEmpty());
	AssertInt(0, (int)cList.GetCacheSize());
	AssertInt(0, (int)cList.GetAllocatedSize());
	AssertInt(0, (int)cList.NumElements());
	AssertNull(cList.StartIteration());
	AssertNull(cList.GetFirst());
	AssertNull(cList.GetLast());
	cList.Clear(true);
	AssertTrue(cList.IsEmpty());
	cList.Kill();
}


#ifndef __LIBC65__
//////////////////////////////////////////////////////////////////////////
//
// More memory than a machine has leaves a cache that takes nothing.  (Not
// on the 65s, whose sizes don't go that far.)
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheTooBig(void)
{
	CMemoryCache	cCache;
	SLogConfig		sLogConfig;

	sLogConfig = gcLogger.SetSilent();
	cCache.Init((MAX_LSIZE / 4) * 3, NULL);
	gcLogger.SetConfig(&sLogConfig);
	AssertNull(cCache.GetCache());
	AssertFalse(cCache.CanCache(1));
	AssertNull(cCache.Allocate(16));
	AssertNull(cCache.StartIteration());
	cCache.Clear();
	cCache.Kill();
}
#endif // __LIBC65__


//Refuses to let an element of one size be evicted.
class CMemoryCacheRefuser : public CMemoryCacheEvictionCallback
{
public:
	lsize	muiRefused;
	int		miEvicted;

	bool	CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryCacheRefuser::CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor)
{
	if (psDescriptor->GetSize() == muiRefused)
	{
		return false;
	}
	miEvicted++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An element that can't be evicted stays, with those after it, and there is no
// room for the new one.  Those before it have gone.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheEvictionRefused(void)
{
	CMemoryCache			cCache;
	CMemoryCacheRefuser		cRefuser;
	void*					pvA;
	void*					pvB;
	void*					pvC;
	void*					pvD;

	cRefuser.muiRefused = 9;
	cRefuser.miEvicted = 0;
	cCache.Init(25 + 3 * sizeof(SMemoryCacheDescriptor), &cRefuser);
	//noinspection DuplicatedCode: a test's steps read as the case they check.
	pvA = cCache.Allocate(8);
	FillCachedElement(pvA, 8, 'A');
	pvB = cCache.Allocate(9);
	FillCachedElement(pvB, 9, 'B');
	pvC = cCache.Allocate(8);
	FillCachedElement(pvC, 8, 'C');

	AssertNull(cCache.Allocate(20));
	AssertInt(1, cRefuser.miEvicted);
	AssertLSize(2, cCache.NumElements());
	AssertPointer(pvB, cCache.GetFirst());
	AssertCacheElement(&cCache, pvB, 9, 'B');
	AssertCacheElement(&cCache, pvC, 8, 'C');
	AssertTrue(cCache.ValidateCache());

	//Room for one where the first was, and then none again.
	pvD = cCache.Allocate(8);
	AssertNotNull(pvD);
	FillCachedElement(pvD, 8, 'D');
	AssertNull(cCache.Allocate(8));
	AssertCacheElement(&cCache, pvB, 9, 'B');
	AssertCacheElement(&cCache, pvC, 8, 'C');
	AssertCacheElement(&cCache, pvD, 8, 'D');

	//Once it may be evicted there is.
	cRefuser.muiRefused = 0;
	AssertNotNull(cCache.Allocate(20));
	AssertTrue(cCache.ValidateCache());
	cCache.Kill();
}


#define TEST_MEMORY_CACHE_MODEL_ELEMENTS	300


//Every element allocated, in order, and whether the cache still holds it.
class CMemoryCacheModel : public CMemoryCacheEvictionCallback
{
public:
	void*	mapvData[TEST_MEMORY_CACHE_MODEL_ELEMENTS];
	size	mauiSize[TEST_MEMORY_CACHE_MODEL_ELEMENTS];
	bool	mabHeld[TEST_MEMORY_CACHE_MODEL_ELEMENTS];
	size	muiNumElements;
	size	muiWrong;	//Evicted when it wasn't held, before an older one, or with its bytes changed.

	void	Init(void);
	void	Add(void* pvData, size uiSize);
	bool	IsWhole(size uiIndex);
	size	Oldest(void);
	size	NumHeld(void);
	bool	CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCacheModel::Init(void)
{
	muiNumElements = 0;
	muiWrong = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The element's bytes are all its number.
//
//////////////////////////////////////////////////////////////////////////
void CMemoryCacheModel::Add(void* pvData, size uiSize)
{
	memset(pvData, (int)(muiNumElements & 0xff), uiSize);
	mapvData[muiNumElements] = pvData;
	mauiSize[muiNumElements] = uiSize;
	mabHeld[muiNumElements] = true;
	muiNumElements++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryCacheModel::IsWhole(size uiIndex)
{
	size	i;

	for (i = 0; i < mauiSize[uiIndex]; i++)
	{
		if (((uint8*)mapvData[uiIndex])[i] != (uint8)(uiIndex & 0xff))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest element held; muiNumElements if none is.
//
//////////////////////////////////////////////////////////////////////////
size CMemoryCacheModel::Oldest(void)
{
	size	i;

	for (i = 0; i < muiNumElements; i++)
	{
		if (mabHeld[i])
		{
			return i;
		}
	}
	return muiNumElements;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMemoryCacheModel::NumHeld(void)
{
	size	i;
	size	uiHeld;

	uiHeld = 0;
	for (i = 0; i < muiNumElements; i++)
	{
		if (mabHeld[i])
		{
			uiHeld++;
		}
	}
	return uiHeld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMemoryCacheModel::CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor)
{
	size	uiOldest;

	uiOldest = Oldest();
	if ((uiOldest == muiNumElements) || (mapvData[uiOldest] != pvData) || (psDescriptor->GetSize() != mauiSize[uiOldest]) || !IsWhole(uiOldest))
	{
		muiWrong++;
		return true;
	}
	mabHeld[uiOldest] = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The newest element is part of the way along, with older ones after it,
// when one too big for the space to the cache's end is added.  It goes at
// the start: the older ones to the end are evicted and then those it lies
// over, and the one it doesn't reach stays.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheEvictWrapped(void)
{
	CMemoryCache		cCache;
	CMemoryCacheModel	cModel;
	size				uiUnit;
	size				uiBig;
	size				i;
	void*				pv;

	//Eight elements fill it.  Five more take the places of the first five.
	uiUnit = 16 + sizeof(SMemoryCacheDescriptor);
	cModel.Init();
	cCache.Init(uiUnit * 8, &cModel);
	for (i = 0; i < 13; i++)
	{
		pv = cCache.Allocate(16);
		AssertNotNull(pv);
		cModel.Add(pv, 16);
	}
	AssertSize(5, cModel.Oldest());
	AssertPointer(cModel.mapvData[0], cModel.mapvData[8]);

	//Three elements' space is left after the newest.  This wants four.
	uiBig = uiUnit * 4 - sizeof(SMemoryCacheDescriptor);
	pv = cCache.Allocate(uiBig);
	AssertPointer(cModel.mapvData[0], pv);
	cModel.Add(pv, uiBig);

	AssertSize(0, cModel.muiWrong);
	AssertSize(12, cModel.Oldest());
	AssertSize(2, cModel.NumHeld());
	AssertLSize(2, cCache.NumElements());
	AssertPointer(cModel.mapvData[12], cCache.GetFirst());
	AssertPointer(pv, cCache.GetLast());
	AssertTrue(cModel.IsWhole(12));
	AssertTrue(cCache.ValidateCache());
	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Elements of random sizes, most of them small and some near half the
// cache, and now and then one taken out: what the cache holds is what the
// model does, whole, and the oldest always goes first.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheRandomSizes(void)
{
	CMemoryCache		cCache;
	CMemoryCacheModel	cModel;
	CRandom				cRandom;
	size				uiSize;
	size				uiTaken;
	size				uiBad;
	size				i;
	void*				pv;

	cRandom.Init(97);
	cModel.Init();
	cCache.Init(1 KB, &cModel);
	uiBad = 0;
	while (cModel.muiNumElements < TEST_MEMORY_CACHE_MODEL_ELEMENTS)
	{
		uiSize = (size)cRandom.Next(1, 40);
		if (cRandom.Next(0, 9) == 0)
		{
			uiSize = (size)cRandom.Next(100, 500);
		}
		pv = cCache.Allocate(uiSize);
		if (pv == NULL)
		{
			uiBad++;
			break;
		}
		cModel.Add(pv, uiSize);

		if (cRandom.Next(0, 5) == 0)
		{
			uiTaken = (size)cRandom.Next((int32)cModel.Oldest(), (int32)cModel.muiNumElements - 1);
			if (cModel.mabHeld[uiTaken])
			{
				cCache.Deallocate(cModel.mapvData[uiTaken]);
				cModel.mabHeld[uiTaken] = false;
			}
		}

		if (!cCache.ValidateCache() || (cCache.NumElements() != cModel.NumHeld()))
		{
			uiBad++;
			break;
		}
		for (i = cModel.Oldest(); i < cModel.muiNumElements; i++)
		{
			if (cModel.mabHeld[i] && !cModel.IsWhole(i))
			{
				uiBad++;
			}
		}
	}
	AssertSize(0, uiBad);
	AssertSize(0, cModel.muiWrong);
	AssertSize(TEST_MEMORY_CACHE_MODEL_ELEMENTS, cModel.muiNumElements);
	cCache.Kill();
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A cache grown after it went round: the oldest element at the block's start moves to the new room, and the larger one
// after it, which doesn't fit there, moves down over its own old bytes.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheGrowWrapped(void)
{
	CMemoryCache	cCache;
	size			uiUnit;
	size			uiLarge;
	char*			pcB;
	char*			pcC;
	char*			pcD;
	char*			pcE;

	//Three elements of 48 bytes and a descriptor fill it.  An 8 byte element and a larger one take the first's place.
	uiUnit = 48 + sizeof(SMemoryCacheDescriptor);
	uiLarge = uiUnit - 8 - 2 * sizeof(SMemoryCacheDescriptor);
	cCache.Init(uiUnit * 3, NULL);
	FillCachedElement(cCache.Allocate(48), 48, 'A');
	FillCachedElement(cCache.Allocate(48), 48, 'B');
	FillCachedElement(cCache.Allocate(48), 48, 'C');
	FillCachedElement(cCache.Allocate(8), 8, 'D');
	FillCachedElement(cCache.Allocate(uiLarge), (int)uiLarge, 'E');
	AssertLSize(4, cCache.NumElements());

	cCache.Resize(uiUnit * 3 + 8 + sizeof(SMemoryCacheDescriptor));
	AssertTrue(cCache.ValidateCache());
	AssertLSize(4, cCache.NumElements());
	pcB = (char*)cCache.GetFirst();
	pcC = (char*)cCache.GetNext(pcB);
	pcD = (char*)cCache.GetNext(pcC);
	pcE = (char*)cCache.GetNext(pcD);
	AssertElement(pcB, 48, 'B');
	AssertElement(pcC, 48, 'C');
	AssertElement(pcD, 8, 'D');
	AssertElement(pcE, uiLarge, 'E');
	AssertPointer(pcE, cCache.GetLast());
	AssertTrue(pcD > pcC);
	AssertTrue(pcE < pcB);
	cCache.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A size over 4 GB is refused, not cut to 32 bits.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheOver4GB(void)
{
#ifdef BUILD_64
	CMemoryCache	cCache;

	cCache.Init(1 KB, NULL);
	AssertNotNull(cCache.Allocate(16));
	AssertNull(cCache.Allocate(((lsize)1 << 32) + 16));
	AssertNull(cCache.Allocate(MAX_LSIZE - 8));
	AssertLSize(1, cCache.NumElements());
	cCache.Kill();
#endif // BUILD_64
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCache(void)
{
	BeginTests();
	DataMemoryInit();

	TestMemoryCacheSimple();
	TestMemoryCacheBrokenExample();
	TestMemoryCacheEvictAll();
	TestMemoryCacheEvictLeftmost();
	TestMemoryCacheEvictRightmost();
	TestMemoryCacheDeallocate();
	TestMemoryCachePreallocate();
	TestMemoryCacheReallocate();
	TestMemoryCacheClearZeroMemory();
	TestMemoryCacheNoMemory();
	TestMemoryCacheEvictWrapped();
	TestMemoryCacheRandomSizes();
#ifndef __LIBC65__
	TestMemoryCacheTooBig();
	TestMemoryCacheEvictionRefused();
	TestMemoryCacheGrowWrapped();
	TestMemoryCacheOver4GB();
#endif // __LIBC65__

	DataMemoryKill();
	TestStatistics();
}

