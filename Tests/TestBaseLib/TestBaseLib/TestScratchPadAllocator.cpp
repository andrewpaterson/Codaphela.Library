#include "BaseLib/GlobalMemory.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/ScratchPadAllocator.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/SystemAllocator.h"
#include "BaseLib/FileBasic.h"
#include "TestLib/Assert.h"
#include "ConstructorsTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScratchPadAllocatorPop(void)
{
	MemoryInit();

	CScratchPadAllocator		cAlloc;
	CConstructorTestClass*		pcTest1;
	CConstructorTestClass*		pcTest2;

	gcConstructors.Add<CConstructorTestClass>("CConstructorTestClass");

	cAlloc.Init();
	AssertSize(0, cAlloc.GetScratchPad()->GetUsedSize());

	pcTest1 = (CConstructorTestClass*)gcConstructors.Construct("CConstructorTestClass", &cAlloc);
	AssertSize(sizeof(SSPNode) + sizeof(CConstructorTestClass), cAlloc.GetScratchPad()->GetUsedSize());

	pcTest1->k = 7;
	AssertInt(3, pcTest1->Method1());
	AssertInt(7, pcTest1->k);

	pcTest2 = (CConstructorTestClass*)gcConstructors.Construct("CConstructorTestClass", &cAlloc);
	AssertSize(2 * (sizeof(SSPNode) + sizeof(CConstructorTestClass)), cAlloc.GetScratchPad()->GetUsedSize());

	cAlloc.Free(pcTest1);
	AssertSize(2 * (sizeof(SSPNode) + sizeof(CConstructorTestClass)), cAlloc.GetScratchPad()->GetUsedSize());
	cAlloc.Free(pcTest2);
	AssertSize(2 * (sizeof(SSPNode) + sizeof(CConstructorTestClass)), cAlloc.GetScratchPad()->GetUsedSize());

	cAlloc.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScratchPadAllocatorReadWrite(void)
{
	MemoryInit();

	CScratchPadAllocator	cAlloc;
	CFileBasic				cFile;
	CScratchPadAllocator	cAllocIn;
	int32						i;
	SScratchPadParams		sParams;

	cFile.Init(MemoryFile());
	cFile.Open(EFM_ReadWrite_Create);

	cFile.WriteInt32(789);

	cAlloc.Init(32 KB);
	AssertTrue(cAlloc.Write(&cFile));

	cFile.WriteInt32(124);

	cFile.Close();
	cAlloc.Kill();

	cFile.Open(EFM_Read);

	cFile.ReadInt32(&i);
	AssertInt((int32)789, i);

	AssertTrue(cAllocIn.Read(&cFile));

	cFile.ReadInt32(&i);
	AssertInt((int32)124, i);

	AssertSize(0, cAllocIn.GetScratchPad()->GetMemorySize());
	AssertSize(0, cAllocIn.GetScratchPad()->GetUsedSize());
	cAllocIn.GetScratchPad()->GetParams(&sParams);
	AssertInt((int32)(32 KB), sParams.iChunkSize);
	cFile.Close();
	cFile.Kill();
	cAllocIn.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Realloc of NULL allocates (as an array's first allocation is), and a
// block grown or shrunk keeps its data.  An array made with the allocator
// grows in it.
//
//////////////////////////////////////////////////////////////////////////
void TestScratchPadAllocatorRealloc(void)
{
	MemoryInit();

	CScratchPadAllocator	cAlloc;
	char*					sz;
	CArrayInt				ai;
	int						i;
	bool					bSame;

	cAlloc.Init();
	sz = (char*)cAlloc.Realloc(NULL, 4);
	AssertNotNull(sz);
	AssertSize(sizeof(SSPNode) + 4, cAlloc.GetScratchPad()->GetUsedSize());
	memcpy(sz, "abc", 4);

	sz = (char*)cAlloc.Realloc(sz, 8);
	AssertString("abc", sz);
	sz = (char*)cAlloc.Realloc(sz, 2);
	AssertInt('a', sz[0]);
	AssertInt('b', sz[1]);
	cAlloc.Free(sz);

	ai.Init(&cAlloc);
	for (i = 0; i < 1000; i++)
	{
		ai.Add(i);
	}
	bSame = true;
	for (i = 0; i < 1000; i++)
	{
		bSame &= ai.GetValue(i) == i;
	}
	AssertTrue(bSame);
	ai.Kill();

	cAlloc.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A CArrayChars initialised with the allocator keeps its strings in it as
// well as its array, and its strings work as any others do.
//
//////////////////////////////////////////////////////////////////////////
void TestScratchPadAllocatorArrayChars(void)
{
	MemoryInit();

	CScratchPadAllocator	cAlloc;
	CArrayChars				asz;
	lsize					uiUsed;

	cAlloc.Init();
	asz.Init(&cAlloc);
	asz.Add("one");
	uiUsed = cAlloc.GetScratchPad()->GetUsedSize();
	AssertTrue(uiUsed > 0);
	asz.Add("two", 0, 2);
	asz.Add()->Append("three");
	AssertTrue(cAlloc.GetScratchPad()->GetUsedSize() > uiUsed);
	AssertSize(3, asz.NumElements());
	AssertString("one", asz.GetText(0));
	AssertString("tw", asz.GetText(1));
	AssertString("three", asz.GetText(2));
	asz.ReInit();
	AssertSize(0, asz.NumElements());
	uiUsed = cAlloc.GetScratchPad()->GetUsedSize();
	AssertTrue(asz.Split("a,,bc", ','));
	AssertTrue(cAlloc.GetScratchPad()->GetUsedSize() > uiUsed);
	AssertSize(3, asz.NumElements());
	AssertString("a", asz.GetText(0));
	AssertString("", asz.GetText(1));
	AssertString("bc", asz.GetText(2));
	asz.Kill();

	uiUsed = cAlloc.GetScratchPad()->GetUsedSize();
	asz.Init(&gcSystemAllocator);
	asz.Add("system");
	AssertString("system", asz.GetText(0));
	AssertSize(uiUsed, cAlloc.GetScratchPad()->GetUsedSize());
	asz.Kill();

	cAlloc.Kill();

	MemoryKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk of more than 64KB: two pieces are in one of them.
//
//////////////////////////////////////////////////////////////////////////
void TestScratchPadAllocatorLargeChunk(void)
{
	CScratchPadAllocator	cAlloc;
	uint8*					pui1;
	uint8*					pui2;

	cAlloc.Init((lsize)128 KB);
	pui1 = (uint8*)cAlloc.Malloc(100);
	pui2 = (uint8*)cAlloc.Malloc(100);
	AssertInt((int32)(100 + sizeof(SSPNode)), (int32)(pui2 - pui1));
	AssertTrue(cAlloc.GetScratchPad()->GetMemorySize() >= (lsize)128 KB);
	cAlloc.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScratchPadAllocator(void)
{
	BeginTests();

	TestScratchPadAllocatorPop();
	TestScratchPadAllocatorReadWrite();
	TestScratchPadAllocatorRealloc();
	TestScratchPadAllocatorArrayChars();
	TestScratchPadAllocatorLargeChunk();

	TestStatistics();
}

