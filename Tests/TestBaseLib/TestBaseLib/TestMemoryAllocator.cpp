#include "BaseLib/GlobalMemory.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/DataMemory.h"
#include "BaseLib/DataMemoryAllocator.h"
#include "BaseLib/FreeListAllocator.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "TestLib/Assert.h"
#include "ConstructorsTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorFree(void)
{
	MemoryInit();

	CMemoryAllocator		cAlloc;
	CConstructorTestClass*	pcTest;

	gcConstructors.Add<CConstructorTestClass>("CConstructorTestClass");

	cAlloc.Init();
	AssertSize(0, cAlloc.GetMemory()->NumElements());

	pcTest = (CConstructorTestClass*)gcConstructors.Construct("CConstructorTestClass", &cAlloc);
	AssertSize(1, cAlloc.GetMemory()->NumElements());

	pcTest->k = 7;
	AssertInt(3, pcTest->Method1());
	AssertInt(7, pcTest->k);
	
	cAlloc.Free(pcTest);
	AssertSize(0, cAlloc.GetMemory()->NumElements());

	cAlloc.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocatorReadWrite(void)
{
	MemoryInit();

	CMemoryAllocator		cAlloc;
	CFileBasic				cFile;
	CMemoryAllocator		cAllocIn;
	int32					i;
	SMemoryFreeListParams*	psBlockParams;

	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);

	cFile.WriteInt32(789);

	cAlloc.Init(16, false);
	cAlloc.GetMemory()->GetFreeListParams()->AddParamBlock(24  , 16  , 32*32);
	cAlloc.GetMemory()->GetFreeListParams()->AddParamBlock(32  , 24  , 28*32);
	cAlloc.GetMemory()->GetFreeListParams()->AddParamBlock(40  , 32  , 24*32);

	AssertTrue(cAlloc.Write(&cFile));

	cFile.WriteInt32(124);

	cFile.Close();
	cAlloc.Kill();

	cFile.Open(EFM_Read);

	cFile.ReadInt32(&i);
	AssertInt((int32)789, i);

	AssertTrue(cAllocIn.Read(&cFile));

	cFile.ReadInt32(&i);
	cFile.Close();
	cFile.Kill();
	AssertInt((int32)124, i);

#ifdef BUILD_64
	AssertSize(32, cAllocIn.GetMemory()->ByteSize());
#elif defined(__W65C816__)
	AssertSize(14, cAllocIn.GetMemory()->ByteSize());
#else
	AssertSize(16, cAllocIn.GetMemory()->ByteSize());
#endif // BUILD_64
	AssertSize(16, cAllocIn.GetMemory()->GetDefaultAlignment());
#ifdef BUILD_64
	AssertSize(64, cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListSizeLimit());
#else
	AssertSize(56, cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListSizeLimit());
#endif // BUILD_64
	AssertSize(3, cAllocIn.GetMemory()->GetFreeListParams()->NumParams());

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(0);
	AssertNotNull(psBlockParams);
	AssertSize(32*32, psBlockParams->iChunkSize);
	AssertSize(17, psBlockParams->iMinElementSize);
	AssertSize(24, psBlockParams->iMaxElementSize);

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(1);
	AssertNotNull(psBlockParams);
	AssertSize(28*32, psBlockParams->iChunkSize);
	AssertSize(25, psBlockParams->iMinElementSize);
	AssertSize(32, psBlockParams->iMaxElementSize);

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(2);
	AssertNotNull(psBlockParams);
	AssertSize(24*32, psBlockParams->iChunkSize);
	AssertSize(33, psBlockParams->iMinElementSize);
	AssertSize(40, psBlockParams->iMaxElementSize);

	psBlockParams = cAllocIn.GetMemory()->GetFreeListParams()->GetFreeListParams(3);
	AssertNull(psBlockParams);

	cAllocIn.Kill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mallocator whose name in the file is too long for the buffer it is read
// into (it was logged, and then read past the buffer's end all the same), or
// doesn't end, isn't read.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorsReadBadName(void)
{
	CFileBasic		cFile;
	SLogConfig		sLogConfig;
	char			szName[2000];
	int				i;

	MemoryInit();

	memset(szName, 'M', sizeof(szName));
	for (i = 0; i < 3; i++)
	{
		cFile.Init(MemoryFile());
		cFile.Open(EFM_Write_Create);
		if (i == 0)
		{
			AssertTrue(cFile.WriteSize((size)sizeof(szName)));
			AssertTrue(cFile.WriteData(szName, sizeof(szName)));
		}
		else if (i == 1)
		{
			AssertTrue(cFile.WriteSize((size)4));
			AssertTrue(cFile.WriteData(szName, 4));
		}
		else
		{
			AssertTrue(cFile.WriteSize((size)0));
		}
		cFile.Close();

		cFile.Open(EFM_Read);
		sLogConfig = gcLogger.SetSilent();
		AssertNull(gcMallocators.Read(&cFile));
		gcLogger.SetConfig(&sLogConfig);
		cFile.Close();
		cFile.Kill();
	}

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// As the system allocator: freeing NULL does nothing, and a Realloc of NULL
// is a Malloc, which is how an array asks for its first memory.
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorNull(CMallocator* pcMalloc)
{
	CArrayTemplate<int32>	aiValues;
	void*					pv;
	int32					i;

	AssertFalse(pcMalloc->Free(NULL));

	pv = pcMalloc->Realloc(NULL, 24);
	AssertNotNull(pv);
	memset(pv, 1, 24);
	AssertTrue(pcMalloc->Free(pv));

	aiValues.Init(pcMalloc);
	for (i = 0; i < 100; i++)
	{
		*aiValues.Add() = i;
	}
	AssertInt(0, *aiValues.Get(0));
	AssertInt(99, *aiValues.Get(99));
	aiValues.Kill();
	aiValues.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMallocatorsNull(void)
{
	CMemoryAllocator		cMemory;
	CDataMemoryAllocator	cDataMemory;
	CGlobalMemoryAllocator	cGlobal;
	CFreeListAllocator		cFreeList;
	void*					pv;

	MemoryInit();
	DataMemoryInit();

	cMemory.Init();
	TestMallocatorNull(&cMemory);
	AssertSize(0, cMemory.GetMemory()->NumElements());
	cMemory.Kill();

	cDataMemory.Init();
	TestMallocatorNull(&cDataMemory);
	AssertSize(0, cDataMemory.GetMemory()->NumElements());
	cDataMemory.Kill();

	TestMallocatorNull(&cGlobal);

	//A free list's allocator gives elements of one size only, and leaves one that can't grow as it was.
	cFreeList.Init(2000);
	TestMallocatorNull(&cFreeList);
	pv = cFreeList.Realloc(NULL, 100);
	AssertNull(cFreeList.Realloc(pv, 2001));
	AssertPointer(pv, cFreeList.Realloc(pv, 2000));
	AssertTrue(cFreeList.Free(pv));
	cFreeList.Kill();

	DataMemoryKill();
	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryAllocator(void)
{
	BeginTests();

	TestMemoryAllocatorFree();
	TestMemoryAllocatorReadWrite();
	TestMallocatorsReadBadName();
	TestMallocatorsNull();

	TestStatistics();
}

