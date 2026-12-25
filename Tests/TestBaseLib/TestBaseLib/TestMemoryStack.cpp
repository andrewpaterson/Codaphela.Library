#include "BaseLib/MemoryStack.h"
#include "BaseLib/MemoryStackExtended.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStackAdd(void)
{
	CMemoryStack	cStack;
	char			szNumbers[] = {"0123456789"};
	char			szLetters[] = {"ABCDEFGHIJ"};
	char			szStuff[] = {"%^&"};
	char*			sz1;
	char*			sz2;
	char*			sz3;
	char*			sz4;

	cStack.Init(100);

	sz1 = (char*)cStack.Add(10);
	memcpy(sz1, szNumbers, 10);
	sz2 = (char*)cStack.Add(11);
	memcpy(sz2, szLetters, 11);
	
	AssertString("0123456789ABCDEFGHIJ", (char*)cStack.GetData());
	
	cStack.Remove();  //Removing doesn't do anything unless every item is removed.
	AssertString("0123456789ABCDEFGHIJ", (char*)cStack.GetData());
	((char*)cStack.GetData())[20] = '.';

	sz3 = (char*)cStack.Add(4);
	memcpy(sz3, szStuff, 4);	
	AssertString("0123456789ABCDEFGHIJ.%^&", (char*)cStack.GetData());

	cStack.Remove(2);
	sz4 = (char*)cStack.Add(4);
	memcpy(sz4, szStuff, 4);	
	AssertString("%^&", (char*)cStack.GetData());
	
	cStack.Kill();

	AssertNull(cStack.GetData());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStackOutOfMemory(void)
{
	CMemoryStack	cStack;
	void*			pvData;

	cStack.Init(3);
	pvData = cStack.Add(2);
	AssertNotNull(pvData);

	pvData = cStack.Add(2);
	AssertNull(pvData);

	pvData = cStack.Add(1);
	AssertNotNull(pvData);

	pvData = cStack.Add(1);
	AssertNull(pvData);

	cStack.Clear();

	pvData = cStack.Add(3);
	AssertNotNull(pvData);

	pvData = cStack.Add(1);
	AssertNull(pvData);

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStackExtendedAdd(void)
{
	CMemoryStackExtended	cStack;
	CStackMarkExtended		cMark;
	char*					sz1;
	char*					sz2;
	char*					sz3;
	char*					sz4;
	char*					szLarge;

	cStack.Init(16);
	AssertSize(0, cStack.NumElements());
	AssertSize(0, cStack.NumStacks());
	AssertLSize(0, cStack.GetTotalMemory());

	sz1 = (char*)cStack.Add(10);
	memcpy(sz1, "012345678", 10);
	AssertSize(1, cStack.NumStacks());
	AssertLSize(16, cStack.GetTotalMemory());
	AssertLSize(10, cStack.GetUsedMemory());

	//An Add that fits in a chunk goes after the one before it.
	sz2 = (char*)cStack.Add(6);
	memcpy(sz2, "ABCDE", 6);
	AssertPointer(sz1 + 10, sz2);
	AssertSize(1, cStack.NumStacks());

	//One that doesn't starts a new chunk.
	sz3 = (char*)cStack.Add(8);
	memcpy(sz3, "abcdefg", 8);
	AssertSize(2, cStack.NumStacks());
	AssertLSize(32, cStack.GetTotalMemory());

	//One larger than a chunk gets a stack of its own size.
	szLarge = (char*)cStack.Add(40);
	AssertNotNull(szLarge);
	AssertSize(3, cStack.NumStacks());
	AssertLSize(72, cStack.GetTotalMemory());
	AssertLSize(40, cStack.GetStack(2)->GetTotalMemory());
	AssertNull(cStack.GetStack(3));

	//A small Add goes in the last stack with room for it.
	sz4 = (char*)cStack.Add(4);
	AssertPointer(sz3 + 8, sz4);
	AssertSize(3, cStack.NumStacks());
	AssertSize(5, cStack.NumElements());
	AssertLSize(68, cStack.GetUsedMemory());
	AssertString("012345678", sz1);
	AssertString("ABCDE", sz2);
	AssertString("abcdefg", sz3);

	//Rollback goes back to the mark, emptying the stacks started after it.
	cStack.Mark(&cMark);
	cStack.Add(12);
	cStack.Add(2);
	AssertSize(4, cStack.NumStacks());
	AssertSize(7, cStack.NumElements());
	AssertLSize(82, cStack.GetUsedMemory());
	cStack.Rollback(&cMark);
	cMark.Kill();
	AssertSize(5, cStack.NumElements());
	AssertLSize(68, cStack.GetUsedMemory());
	AssertString("abcdefg", sz3);

	//Remove counts elements, and frees nothing until every one is removed.
	cStack.Remove(2);
	AssertSize(3, cStack.NumElements());
	AssertLSize(68, cStack.GetUsedMemory());
	cStack.Remove();
	AssertSize(2, cStack.NumElements());
	cStack.Remove(10);
	AssertSize(0, cStack.NumElements());
	AssertSize(1, cStack.NumStacks());
	AssertLSize(0, cStack.GetUsedMemory());
	AssertLSize(16, cStack.GetTotalMemory());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStackExtendedRecycle(void)
{
	CMemoryStackExtended	cStack;
	char*					sz0;
	char*					sz1;
	char*					sz;

	cStack.Init(16);
	sz0 = (char*)cStack.Add(16);
	sz1 = (char*)cStack.Add(16);
	cStack.Add(16);
	cStack.Add(40);
	AssertSize(4, cStack.NumStacks());
	AssertSize(0, cStack.NumSpares());

	//Recycle keeps chunks, up to the size given, for the Adds after; it frees the rest.
	cStack.Recycle(32);
	AssertSize(0, cStack.NumStacks());
	AssertSize(2, cStack.NumSpares());
	AssertSize(0, cStack.NumElements());
	AssertLSize(0, cStack.GetTotalMemory());

	sz = (char*)cStack.Add(5);
	AssertPointer(sz1, sz);
	AssertSize(1, cStack.NumSpares());
	sz = (char*)cStack.Add(16);
	AssertPointer(sz0, sz);
	AssertSize(0, cStack.NumSpares());
	AssertSize(2, cStack.NumStacks());

	cStack.Recycle(0);
	AssertSize(0, cStack.NumStacks());
	AssertSize(0, cStack.NumSpares());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A size that wraps past what is used is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStackSizeWraps(void)
{
	CMemoryStack	cStack;

	cStack.Init(100);
	AssertNotNull(cStack.Add(50));
	AssertNull(cStack.Add(MAX_LSIZE - 20));
	AssertLSize(50, cStack.GetUsedMemory());
	AssertNotNull(cStack.Add(50));
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStackExtendedClear(void)
{
	CMemoryStackExtended	cStack;
	char*					sz0;

	//With nothing in it there is nothing to keep.
	cStack.Init(16);
	cStack.Clear();
	AssertSize(0, cStack.NumStacks());

	//Every chunk but the first is freed, and the first is empty where it was.
	sz0 = (char*)cStack.Add(16);
	cStack.Add(16);
	cStack.Add(40);
	AssertSize(3, cStack.NumStacks());
	cStack.Clear();
	AssertSize(1, cStack.NumStacks());
	AssertSize(0, cStack.NumElements());
	AssertLSize(16, cStack.GetTotalMemory());
	AssertLSize(0, cStack.GetUsedMemory());
	AssertPointer(sz0, cStack.Add(16));
	AssertSize(1, cStack.NumStacks());

	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryStack(void)
{
	BeginTests();

	TestMemoryStackAdd();
	TestMemoryStackOutOfMemory();
	TestMemoryStackExtendedAdd();
	TestMemoryStackExtendedClear();
	TestMemoryStackExtendedRecycle();
	TestMemoryStackSizeWraps();

	TestStatistics();
}


