#include "BaseLib/ArrayChars.h"
#include "BaseLib/DataMemory.h"
#include "BaseLib/DataMemoryAllocator.h"
#include "TestLib/Words.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemorySizeof(void)
{
#ifdef BUILD_64
	AssertSize(176, sizeof(CDataMemory));
#elif defined(__W65C816__)
	AssertSize(68, sizeof(CDataMemory));
#elif defined(SIZE_16)
	AssertSize(72, sizeof(CDataMemory));
#else
	AssertSize(88, sizeof(CDataMemory));
#endif // BUILD_64
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryAdd(void)
{
	CDataMemory		cMemory;
	size				i;
	CChars*			psz;
	void*			pv;
	size				iAllocated;
	CArrayVoidPtr	apv;

	cMemory.Init(&gcDataMemoryFreeListParams);
	AssertSize(0, cMemory.NumElements());
#ifdef BUILD_64
	AssertSize(32, cMemory.ByteSize());
#elif defined(__W65C816__)
	AssertSize(14, cMemory.ByteSize());
#else
	AssertSize(16, cMemory.ByteSize());
#endif // BUILD_64
	AssertSize(0, cMemory.NumFreeLists());


	apv.Init();
	iAllocated = 0;
	for (i = 0; i < gaszArchaicDefinitions.NumElements(); i++)
	{
		psz = gaszArchaicDefinitions.Get(i);
		pv = cMemory.Add(psz->Length());
		strcpy((char*)pv, psz->Text());
		apv.Add(pv);

		iAllocated += psz->Length() + 1;
	}

	AssertSize(433, gaszArchaicDefinitions.NumElements());
	AssertSize(gaszArchaicDefinitions.NumElements(), cMemory.NumElements());
#ifdef BUILD_64
	AssertSize(39122, cMemory.ByteSize());
	AssertSize(9, cMemory.NumFreeLists());
#elif defined(__W65C816__)
	AssertSize(30199, cMemory.ByteSize());
	AssertSize(8, cMemory.NumFreeLists());
#elif defined(SIZE_16)
	AssertSize(30341, cMemory.ByteSize());
	AssertSize(8, cMemory.NumFreeLists());
#else
	AssertSize(30373, cMemory.ByteSize());
	AssertSize(8, cMemory.NumFreeLists());
#endif // BUILD_64
	AssertSize(13665, iAllocated);

	for (i = 0; i < apv.NumElements(); i += 2)
	{
		pv = apv.GetPtr(i);
		cMemory.Remove(pv);
	}
	cMemory.Compact();

	AssertSize(216, cMemory.NumElements());
#ifdef BUILD_64
	AssertSize(33740, cMemory.ByteSize());
#elif defined(__W65C816__)
	AssertSize(30199, cMemory.ByteSize());
#elif defined(SIZE_16)
	AssertSize(30341, cMemory.ByteSize());
#else
	AssertSize(30373, cMemory.ByteSize());
#endif // BUILD_64
	AssertSize(8, cMemory.NumFreeLists());

	for (i = 1; i < apv.NumElements(); i += 2)
	{
		pv = apv.GetPtr(i);
		cMemory.Remove(pv);
	}

	AssertSize(0, cMemory.NumElements());
	AssertSize(8, cMemory.NumFreeLists());
	cMemory.Compact();
#ifdef BUILD_64
	AssertSize(32, cMemory.ByteSize());
#elif defined(__W65C816__)
	AssertSize(14, cMemory.ByteSize());
#else
	AssertSize(16, cMemory.ByteSize());
#endif // BUILD_64
	AssertSize(0, cMemory.NumFreeLists());

	apv.Kill();

	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryIteration(void)
{
	CDataMemory			cMemory;
	void*				pv8192;
	void*				pv48;
	void*				pv64;
	void*				pv9036;
	SMemoryIterator		sIterator;
	SMemory				sResult;

	cMemory.Init(&gcDataMemoryFreeListParams);

	sResult = cMemory.StartIteration(&sIterator);
	AssertFalse(sResult.bValid);


	pv8192 = cMemory.Add(8192);
	sResult = cMemory.StartIteration(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(8192, sResult.uiSize);
	AssertPointer(pv8192, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertFalse(sResult.bValid);


	pv48 = cMemory.Add(48);
	sResult = cMemory.StartIteration(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(48, sResult.uiSize);
	AssertPointer(pv48, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(8192, sResult.uiSize);
	AssertPointer(pv8192, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertFalse(sResult.bValid);


	pv64 = cMemory.Add(64);
	sResult = cMemory.StartIteration(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(48, sResult.uiSize);
	AssertPointer(pv48, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(64, sResult.uiSize);
	AssertPointer(pv64, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(8192, sResult.uiSize);
	AssertPointer(pv8192, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertFalse(sResult.bValid);


	cMemory.Remove(pv8192);
	sResult = cMemory.StartIteration(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(48, sResult.uiSize);
	AssertPointer(pv48, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(64, sResult.uiSize);
	AssertPointer(pv64, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertFalse(sResult.bValid);


	pv8192 = cMemory.Add(8192);
	pv9036 = cMemory.Add(9036);
	sResult = cMemory.StartIteration(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(48, sResult.uiSize);
	AssertPointer(pv48, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(64, sResult.uiSize);
	AssertPointer(pv64, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(8192, sResult.uiSize);
	AssertPointer(pv8192, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertTrue(sResult.bValid);
	AssertSize(9036, sResult.uiSize);
	AssertPointer(pv9036, sResult.pvMem);

	sResult = cMemory.Iterate(&sIterator);
	AssertFalse(sResult.bValid);

	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryAfterParamsKilled(void)
{
	CMemoryFreeListParams	cParams;
	CDataMemory				cMemory;
	void*					pv;

	cParams.Init(sizeof(SDataMemoryAllocation), true);
	AssertTrue(cParams.GetMaxFreeListElementSize() > 0);
	AssertNotNull(cParams.GetFreeListParamsForSize(16));

	//Killed params are as params that were never initialised: no free lists, so everything is large.
	cParams.Kill();
	AssertSize(0, cParams.GetMaxFreeListElementSize());
	AssertNull(cParams.GetFreeListParamsForSize(16));

	cMemory.Init(&cParams);
	pv = cMemory.Add(16);
	AssertNotNull(pv);
	AssertSize(1, cMemory.NumElements());
	AssertTrue(cMemory.Remove(pv));
	AssertSize(0, cMemory.NumElements());
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A Debug build fills a freed allocation with MEMORY_FREED_FILL, all but
// its header's uiSize, to its last byte.  A second allocation in the same
// free list keeps the slab the freed one is in.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryRemoveFillsFreed(void)
{
#ifdef _DEBUG
	CDataMemory	cMemory;
	void*			pvKept;
	void*			pvFreed;
	uint8*			puiFreed;
	size			i;
	size			uiEnd;
	size			uiWrong;

	cMemory.Init(&gcDataMemoryFreeListParams);
	pvKept = cMemory.Add(24);
	pvFreed = cMemory.Add(24);
	memset(pvFreed, 0x12, 24);
	AssertTrue(cMemory.Remove(pvFreed));

	puiFreed = (uint8*)DATA_MEMORY_GET_ALLOCATION(pvFreed);
	AssertLSize(24, ((SDataMemoryAllocation*)puiFreed)->uiSize);
	uiEnd = sizeof(SDataMemoryAllocation) + 24;
	uiWrong = 0;
	for (i = sizeof(((SDataMemoryAllocation*)puiFreed)->uiSize); i < uiEnd; i++)
	{
		if (puiFreed[i] != MEMORY_FREED_FILL)
		{
			uiWrong++;
		}
	}
	AssertSize(0, uiWrong);

	AssertTrue(cMemory.Remove(pvKept));
	cMemory.Kill();
#endif // _DEBUG
}


//////////////////////////////////////////////////////////////////////////
//
// Blocks of every size, large ones too, freed together.  Add of no bytes
// gives none.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryRemoveMultiple(void)
{
	CDataMemory		cMemory;
	CArrayVoidPtr	apv;
	size			auiSizes[] = { 24, 5000, 24, 8, 6000, 5000 };
	size			i;

	cMemory.Init();
	AssertNull(cMemory.Add(0));
	AssertSize(0, cMemory.NumElements());

	apv.Init();
	for (i = 0; i < 6; i++)
	{
		apv.Add(cMemory.Add(auiSizes[i]));
	}
	AssertSize(6, cMemory.NumElements());
	AssertSize(6, cMemory.RemoveMultiple(&apv));
	AssertSize(0, cMemory.NumElements());
	apv.Kill();

	//Growing a block to nothing frees it.
	AssertNull(cMemory.Grow(cMemory.Add(24), 0));
	AssertNull(cMemory.Grow(cMemory.Add(5000), 0));
	AssertSize(0, cMemory.NumElements());
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The allocator over a data memory frees many as CMallocator says, by their number, and gives no label.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryAllocator(void)
{
	CDataMemoryAllocator	cAlloc;
	CArrayVoidPtr			apv;
	char					acLabel[4];
	char(*					pacLabel)[4];
	size					i;

	cAlloc.Init();
	apv.Init();
	for (i = 0; i < 5; i++)
	{
		pacLabel = &acLabel;
		apv.Add(cAlloc.Malloc(20, &pacLabel));
		AssertNull(pacLabel);
	}
	AssertSize(5, cAlloc.FreeMultiple(&apv));
	AssertSize(0, cAlloc.GetMemory()->NumElements());
	apv.Kill();
	cAlloc.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a debug build every block freed with others is filled.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryRemovedFill(void)
{
	CDataMemory		cMemory;
	CArrayVoidPtr	apv;
	uint8*			apui[40];
	size			i;

	cMemory.Init();
	for (i = 0; i < 40; i++)
	{
		apui[i] = (uint8*)cMemory.Add(100);
	}
	apv.Init();
	for (i = 0; i < 40; i += 2)
	{
		apv.Add(apui[i]);
	}
	AssertSize(20, cMemory.RemoveMultiple(&apv));
	AssertSize(20, cMemory.NumElements());
#ifdef _DEBUG
	for (i = 0; i < 40; i += 2)
	{
		AssertInt(MEMORY_FREED_FILL, apui[i][0]);
		AssertInt(MEMORY_FREED_FILL, apui[i][99]);
	}
#endif // _DEBUG
	apv.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block that grows within the smallest class that holds anything stays where it is.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryGrowSmall(void)
{
	CDataMemory			cMemory;
	CMemoryFreeListParams	cParams;
	void*				pv;
	size				uiSize;

	cMemory.Init();
	pv = cMemory.Add(1);
	for (uiSize = 2; uiSize <= 8; uiSize++)
	{
		AssertPointer(pv, cMemory.Grow(pv, uiSize));
	}
	cMemory.Kill();

	cParams.Init(8, true);
	AssertSize(1, cParams.GetFreeListParams(0)->iMinElementSize);
	AssertSize(16, cParams.GetFreeListParams(0)->iMaxElementSize);
	AssertSize(17, cParams.GetFreeListParams(1)->iMinElementSize);
	cParams.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Blocks made without the size classes are grown and freed with them, and
// blocks made with them without: a block knows which it is.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryClassesChanged(void)
{
	CMemoryFreeListParams	cParams;
	CDataMemory				cMemory;
	CArrayVoidPtr			apv;
	uint8*					apui[6];
	size					i;
	int						iTimes;

	for (iTimes = 0; iTimes < 2; iTimes++)
	{
		cParams.Init(sizeof(SDataMemoryAllocation), true);
		if (iTimes == 0)
		{
			cParams.Kill();
		}
		cMemory.Init(&cParams);
		for (i = 0; i < 6; i++)
		{
			apui[i] = (uint8*)cMemory.Add(24);
			AssertNotNull(apui[i]);
			memset(apui[i], (int)i + 1, 24);
		}

		if (iTimes == 0)
		{
			cParams.Init(sizeof(SDataMemoryAllocation), true);
		}
		else
		{
			cParams.Kill();
		}
		AssertTrue(cMemory.Remove(apui[0]));
		apui[1] = (uint8*)cMemory.Grow(apui[1], 25);
		apui[2] = (uint8*)cMemory.Grow(apui[2], 4000);
		apui[3] = (uint8*)cMemory.Grow(apui[3], 8);
		AssertSize(5, cMemory.NumElements());
		AssertInt(2, apui[1][23]);
		AssertInt(3, apui[2][23]);
		AssertInt(4, apui[3][7]);

		apv.Init();
		for (i = 1; i < 6; i++)
		{
			apv.Add(apui[i]);
		}
		AssertSize(5, cMemory.RemoveMultiple(&apv));
		AssertSize(0, cMemory.NumElements());
		apv.Kill();
		cMemory.Kill();
		cParams.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each DataMemoryInit is ended by a DataMemoryKill, and the last ends the size classes.
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemoryInitCounted(void)
{
	size	uiNumParams;

	uiNumParams = gcDataMemoryFreeListParams.NumParams();
	AssertTrue(uiNumParams > 0);
	DataMemoryInit();
	AssertSize(uiNumParams, gcDataMemoryFreeListParams.NumParams());
	DataMemoryKill();
	AssertSize(uiNumParams, gcDataMemoryFreeListParams.NumParams());
	DataMemoryKill();
	AssertSize(0, gcDataMemoryFreeListParams.NumParams());
	DataMemoryInit();
	AssertSize(uiNumParams, gcDataMemoryFreeListParams.NumParams());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDataMemory(void)
{
	BeginTests();
	WordsInit();
	DataMemoryInit();

	TestDataMemorySizeof();
	TestDataMemoryAdd();
	TestDataMemoryIteration();
	TestDataMemoryAfterParamsKilled();
	TestDataMemoryRemoveFillsFreed();
	TestDataMemoryRemoveMultiple();
	TestDataMemoryAllocator();
	TestDataMemoryRemovedFill();
	TestDataMemoryGrowSmall();
	TestDataMemoryClassesChanged();
	TestDataMemoryInitCounted();

	DataMemoryKill();
	WordsKill();
	TestStatistics();
}

