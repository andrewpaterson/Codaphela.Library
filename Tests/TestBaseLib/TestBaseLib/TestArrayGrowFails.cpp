#include "BaseLib/SystemAllocator.h"
#include "BaseLib/ArrayIntAndPointer.h"
#include "BaseLib/ArrayNameIntAndPointer.h"
#include "BaseLib/ArrayBit.h"
#include "BaseLib/ArrayBlockSorted.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayRecords.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/TreeTemplate.h"
#include "BaseLib/ArrayTemplateEmbeddedPtr.h"
#include "BaseLib/ArrayTemplateEmbeddedPrimitive.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/BinaryHeap.h"
#include "BaseLib/Chars.h"
#include "BaseLib/CharsImmutable.h"
#include "BaseLib/Constructors.h"
#include "BaseLib/CountingAllocator.h"
#include "BaseLib/DataFree.h"
#include "BaseLib/DataMemory.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/IndexTreeFile.h"
#include "BaseLib/IndexTreeHelper.h"
#include "BaseLib/IndexTreeMemory.h"
#include "BaseLib/ListBlock.h"
#include "BaseLib/ListVariable.h"
#include "BaseLib/MemoryAllocator.h"
#include "BaseLib/MemoryBlock.h"
#include "BaseLib/MemoryCache.h"
#include "BaseLib/QueueTemplate.h"
#include "BaseLib/MapBlock.h"
#include "BaseLib/SafeArrayBlock.h"
#include "BaseLib/ScratchPadAllocator.h"
#include "BaseLib/SetBlock.h"
#include "BaseLib/TemporaryMemory.h"
#include "BaseLib/UTF8.h"
#include "BaseLib/UnicodeWriter.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"


//More bytes than a program can be given.  malloc takes no more than a pointer can count, and lsize is wider than that
//in a 32 bit program.
#ifdef BUILD_64
static volatile lsize	guiTooMuchMemory = MAX_LSIZE / 2;  //Volatile, so that a compiler can't warn of the size.
#else
static volatile lsize	guiTooMuchMemory = 0xF0000000;
#endif // BUILD_64


//An element with a virtual function table, which the arrays give it as it is added.
class CTestGrowVirtual
{
public:
	int32	miValue;

	virtual int32 Value(void) { return miValue; }
};


//////////////////////////////////////////////////////////////////////////
//
// The array holds 0 to iCount - 1.
//
//////////////////////////////////////////////////////////////////////////
static bool TestGrowFailsHolds(CArrayTemplate<int32>* paValues, int32 iCount)
{
	int32	i;

	if (paValues->NumElements() != (size)iCount)
	{
		return false;
	}
	for (i = 0; i < iCount; i++)
	{
		if (*paValues->Get((size)i) != i)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An array whose memory is full when the allocator starts failing: each
// way of growing it fails, gives NULL (or not found, or false), and leaves
// it as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsBlock(void)
{
	CTestFailingAllocator	cAlloc;
	CArrayTemplate<int32>	aValues;
	CArrayTemplate<int32>	aOther;
	int32					i;
	int32					iValue;
	int32					aiBlock[3];
	size					uiIndex;

	cAlloc.Init();
	aValues.Init(&cAlloc);
	aOther.Init();
	for (i = 0; i < 3; i++)
	{
		aiBlock[i] = 100 + i;
		aOther.Add(&aiBlock[i]);
	}

	//Filled to exactly what it has room for, so that the next element needs more memory.
	i = 0;
	do
	{
		*aValues.Add() = i;
		i++;
	}
	while (aValues.NumElements() < aValues.AllocatedElements());
	cAlloc.mbFail = true;

	AssertNull(aValues.Add());
	AssertTrue(TestGrowFailsHolds(&aValues, i));
	iValue = -1;
	AssertNull(aValues.Add(&iValue));
	aValues.Push(&iValue);
	AssertNull(aValues.PushCopy());
	AssertNull(aValues.AddGetIndex(&uiIndex));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, uiIndex);
	AssertNull(aValues.InsertAt(0));
	AssertNull(aValues.InsertAt(&iValue, 1));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aValues.AddNum(5));
	AssertNull(aValues.InsertNumAt(2, 1));
	AssertNull(aValues.InsertArrayAfterEnd(&aOther));
	AssertNull(aValues.InsertArrayBeforeStart(&aOther));
	AssertNull(aValues.InsertArrayAt(&aOther, 1));
	AssertNull(aValues.InsertBlockAfterEnd(aiBlock, 3));
	AssertNull(aValues.InsertBlockBeforeStart(aiBlock, 3));
	AssertNull(aValues.InsertBlockAt(aiBlock, 3, 1));
	AssertNull(aValues.GrowToAtLeastNumElements((size)i + 10));
	AssertFalse(aValues.SafeSet((size)i + 3, &iValue));
	AssertTrue(TestGrowFailsHolds(&aValues, i));
	AssertTrue(cAlloc.miFailures > 10);

	//Memory again: it grows as before.
	cAlloc.mbFail = false;
	*aValues.Add() = i;
	AssertTrue(TestGrowFailsHolds(&aValues, i + 1));

	aOther.Kill();
	aValues.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// A shrink whose realloc fails keeps the memory it has and the elements
// it keeps.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsShrink(void)
{
	CTestFailingAllocator	cAlloc;
	CArrayTemplate<int32>	aValues;
	int32					i;

	cAlloc.Init();
	aValues.Init(&cAlloc);
	for (i = 0; i < 100; i++)
	{
		*aValues.Add() = i;
	}
	cAlloc.mbFail = true;
	aValues.SetUsedElements(10);
	AssertTrue(TestGrowFailsHolds(&aValues, 10));
	cAlloc.mbFail = false;
	aValues.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// Copy into an array that can't grow leaves it as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsCopy(void)
{
	CTestFailingAllocator	cAlloc;
	CArrayTemplate<int32>	aValues;
	CArrayTemplate<int32>	aSource;
	int32					i;

	cAlloc.Init();
	aValues.Init(&cAlloc);
	aSource.Init();
	for (i = 0; i < 4; i++)
	{
		*aValues.Add() = i;
	}
	for (i = 0; i < 200; i++)
	{
		*aSource.Add() = -i;
	}
	cAlloc.mbFail = true;
	aValues.Copy(&aSource);
	AssertTrue(TestGrowFailsHolds(&aValues, 4));
	cAlloc.mbFail = false;

	aSource.Kill();
	aValues.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// An element with a virtual function table: a failed Add gives NULL (no
// table is put at NULL), and InsertNumAt gives the first element it made.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsVirtual(void)
{
	CTestFailingAllocator				cAlloc;
	CArrayTemplate<CTestGrowVirtual>	aValues;
	CTestGrowVirtual*					pcElement;

	cAlloc.Init();
	aValues.Init(&cAlloc);
	do
	{
		pcElement = aValues.Add();
		pcElement->miValue = (int32)aValues.NumElements();
	}
	while (aValues.NumElements() < aValues.AllocatedElements());
	cAlloc.mbFail = true;
	AssertNull(aValues.Add());
	AssertNull(aValues.InsertNumAt(3, 0));
	cAlloc.mbFail = false;

	pcElement = aValues.InsertNumAt(3, 1);
	AssertPointer(aValues.Get(1), pcElement);
	pcElement->miValue = 42;
	AssertInt(42, aValues.Get(1)->Value());
	AssertInt(1, aValues.Get(0)->Value());

	aValues.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// A string that can't grow is as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsChars(void)
{
	CTestFailingAllocator	cAlloc;
	CChars					sz;
	CChars					szExpected;
	int32					iFailures;
	int32					i;

	cAlloc.Init();
	sz.Init(&cAlloc);
	sz.Append("Hello");
	cAlloc.mbFail = true;
	sz.Append(" world, which is longer than any chunk the string has room for already, by a long way");
	AssertString("Hello", sz.Text());
	sz.Insert(0, "Say this, which is also longer than any room the string has, by a long way: ");
	AssertString("Hello", sz.Text());
	sz.Insert(0, '-', 200);
	AssertString("Hello", sz.Text());
	AssertSize(0, sz.Replace("l", "LLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLLL"));
	AssertString("Hello", sz.Text());
	cAlloc.mbFail = false;
	sz.Append(" world");
	AssertString("Hello world", sz.Text());

	//One character at a time, until there is no more room.
	szExpected.Init(sz.Text());
	cAlloc.mbFail = true;
	iFailures = cAlloc.miFailures;
	for (i = 0; (i < 1000) && (cAlloc.miFailures == iFailures); i++)
	{
		sz.Append('x');
		if (cAlloc.miFailures == iFailures)
		{
			szExpected.Append('x');
		}
	}
	AssertTrue(i < 1000);
	AssertString(szExpected.Text(), sz.Text());
	szExpected.Kill();
	sz.Kill();

	//With no memory for its zero it is an ordinary empty string, which the system allocator's memory fills.
	sz.Init(&cAlloc);
	AssertString("", sz.Text());
	AssertTrue(sz.Empty());
	cAlloc.mbFail = false;
	sz.Append('x');
	AssertString("x", sz.Text());
	sz.Set("");
	sz.Append("Hello world");
	AssertString("Hello world", sz.Text());
	sz.Kill();

	//Nor is there a NULL text when there is no memory for a length.
	cAlloc.mbFail = true;
	sz.InitLength(&cAlloc, 100);
	AssertString("", sz.Text());
	AssertSize(0, sz.Length());
	sz.Append("Hello");
	AssertString("Hello", sz.Text());
	sz.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// A string that borrows its text can't be added to, and leaves the text as it
// was.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsBorrowed(void)
{
	char	szText[] = "Hello world";
	CChars	sz;

	sz.Fake(szText);
	sz.Append('x');
	sz.Append("xyz");
	AssertString("Hello world", szText);
	AssertString("Hello world", sz.Text());

	sz.Fake(szText, 0, 5);
	sz.Append('x');
	AssertString("Hello world", szText);
	AssertSize(5, sz.Length());
}


//////////////////////////////////////////////////////////////////////////
//
// A queue that can't grow keeps what it had.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsQueue(void)
{
	CTestFailingAllocator	cAlloc;
	CQueueTemplate<int32>	cQueue;
	int32					i;
	bool					bResult;

	cAlloc.Init();
	cQueue.Init(&cAlloc);
	for (i = 0; i < 50; i++)
	{
		*cQueue.Push() = i;
	}
	for (i = 0; i < 20; i++)
	{
		cQueue.Pop();
	}
	cAlloc.mbFail = true;
	for (i = 0; i < 1000; i++)
	{
		if (cQueue.Push() == NULL)
		{
			break;
		}
		*cQueue.Back() = 50 + i;
	}
	AssertTrue(i < 1000);
	bResult = true;
	for (i = 0; i < (int32)cQueue.NumElements(); i++)
	{
		bResult &= (*cQueue.Get((size)i) == 20 + i);
	}
	AssertTrue(bResult);
	cAlloc.mbFail = false;
	cQueue.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


struct STestGrowBig
{
	uint8	auiBytes[1000];
};


struct STestGrowBigger
{
	uint8	auiBytes[1030];
};


//////////////////////////////////////////////////////////////////////////
//
// Where size is 16 bits an array (counted in size) holds at most MAX_SIZE
// bytes: an Add past that, or past the memory free (which on the W65C816
// may come first), gives NULL and the array keeps what it had.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsMaxSize(void)
{
#if defined(SIZE_16)
	CArrayTemplate<STestGrowBig>	aBig;
	STestGrowBig*					ps;
	int32							i;
	int32							iFilled;
	bool							bResult;

	aBig.Init();
	for (i = 0; i < 100; i++)
	{
		ps = aBig.Add();
		if (ps == NULL)
		{
			break;
		}
		ps->auiBytes[0] = (uint8)i;
		ps->auiBytes[999] = (uint8)(i + 1);
	}
	AssertTrue(i < 100);
	AssertTrue(i > 0);
	AssertSize((size)i, aBig.NumElements());
	iFilled = i;
	bResult = true;
	for (i = 0; i < iFilled; i++)
	{
		bResult &= (aBig.Get((size)i)->auiBytes[0] == (uint8)i);
		bResult &= (aBig.Get((size)i)->auiBytes[999] == (uint8)(i + 1));
	}
	AssertTrue(bResult);
	aBig.Kill();
#endif // SIZE_16
}


//////////////////////////////////////////////////////////////////////////
//
// A safe array that can't grow to take a copy is left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsSafeCopy(void)
{
	CTestFailingAllocator	cAlloc;
	CSafeArrayBlock			cSource;
	CSafeArrayBlock			cDest;
	int32					i;
	int32					iValue;

	cAlloc.Init();
	cSource.Init(sizeof(int32));
	for (i = 0; i < 300; i++)
	{
		cSource.Add(&i);
	}
	cDest.Init(&cAlloc, sizeof(int32));
	i = 77;
	cDest.Add(&i);

	cAlloc.mbFail = true;
	cDest.Copy(&cSource);
	cAlloc.mbFail = false;

	AssertSize(1, cDest.NumElements());
	AssertTrue(cDest.Get(0, &iValue));
	AssertInt(77, (int)iValue);
	cDest.Kill();
	cSource.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// A map and a set that can't replace an entry keep the one they have.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsMapAndSetPut(void)
{
	CTestFailingAllocator	cAlloc;
	CMapBlock				cMap;
	CSetBlock				cSet;

	cAlloc.Init();
	cMap.Init(&cAlloc);
	AssertTrue(cMap.Put("Key", 4, "Value", 6));
	cSet.Init(&cAlloc);
	AssertNotNull(cSet.Put("Text", 5));

	cAlloc.mbFail = true;
	AssertFalse(cMap.Put("Key", 4, "Other", 6));
	AssertNull(cSet.Put("Text", 5));
	cAlloc.mbFail = false;

	AssertString("Value", (char*)cMap.Get("Key", 4));
	AssertString("Text", (char*)cSet.Get("Text", 5));
	cSet.Kill();
	cMap.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestGrowLess(int32* piLeft, int32* piRight)
{
	return *piLeft < *piRight;
}


//////////////////////////////////////////////////////////////////////////
//
// Arrays of pointers and strings, a heap and a safe array add nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsPointers(void)
{
	CTestFailingAllocator		cAlloc;
	CArrayTemplatePtr<int32>	apValues;
	CArrayTemplate<int32>		aiHeap;
	CArrayChars					aszNames;
	CSafeArrayBlock				cSafe;
	int32						i;
	size						uiPointers;
	size						uiHeap;
	size						uiNames;
	size						uiSafe;

	cAlloc.Init();
	apValues.Init(&cAlloc);
	aiHeap.Init(&cAlloc);
	aszNames.Init(&cAlloc);
	cSafe.Init(&cAlloc, sizeof(int32));
	i = 5;
	apValues.Add(&i);
	AssertTrue(BinaryHeapPush(&aiHeap, &i, TestGrowLess));
	aszNames.Add("One");
	AssertSize(0, cSafe.AddGetIndex(&i));

	cAlloc.mbFail = true;
	for (i = 0; i < 1000; i++)
	{
		uiPointers = apValues.NumElements();
		apValues.Add(&i);
		if (apValues.NumElements() == uiPointers)
		{
			break;
		}
	}
	AssertTrue(i < 1000);
	for (i = 0; i < 1000; i++)
	{
		uiHeap = aiHeap.NumElements();
		if (!BinaryHeapPush(&aiHeap, &i, TestGrowLess))
		{
			break;
		}
	}
	AssertTrue(i < 1000);
	AssertSize(uiHeap, aiHeap.NumElements());
	for (i = 0; i < 1000; i++)
	{
		uiNames = aszNames.NumElements();
		if (aszNames.Add() == NULL)
		{
			break;
		}
	}
	AssertTrue(i < 1000);
	AssertNull(aszNames.Add("Two"));
	AssertSize(uiNames, aszNames.NumElements());
	aszNames.Remove(uiNames);
	AssertSize(uiNames, aszNames.NumElements());
	for (i = 0; i < 1000; i++)
	{
		uiSafe = cSafe.NumElements();
		if (cSafe.AddGetIndex(&i) == ARRAY_ELEMENT_NOT_FOUND)
		{
			break;
		}
	}
	AssertTrue(i < 1000);
	AssertSize(uiSafe, cSafe.NumElements());
	cAlloc.mbFail = false;

	AssertString("One", aszNames.GetText(0));
	cSafe.Kill();
	aszNames.Kill();
	aiHeap.Kill();
	apValues.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// A bit array keeps its bits, moving to a block and growing it.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsBits(void)
{
	CTestFailingAllocator	cAlloc;
	CArrayBit				cBits;
	int32					i;

	cAlloc.Init();
	cBits.Init(&cAlloc);
	for (i = 0; i < 96; i++)
	{
		AssertTrue(cBits.Add((i % 3) == 0));
	}
	cAlloc.mbFail = true;
	AssertFalse(cBits.Add(true));
	AssertFalse(cBits.GrowTo(1000));
	AssertLSize(96, cBits.NumElements());
	AssertLSize(32, cBits.CountSet());

	cAlloc.mbFail = false;
	AssertTrue(cBits.GrowTo(104));
	for (i = 96; i < 104; i++)
	{
		cBits.Set(i, true);
	}
	cAlloc.mbFail = true;
	AssertFalse(cBits.GrowBy(1));
	AssertLSize(104, cBits.NumElements());
	AssertLSize(40, cBits.CountSet());
	cAlloc.mbFail = false;
	cBits.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// A sorted array, a set and a map keep what they have when their holding
// arrays can't be merged, and lose nothing they said they added.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsSorted(void)
{
	CTestFailingAllocator	cAlloc;
	CArrayBlockSorted		cSorted;
	CSetBlock				cSet;
	CMapBlock				cMap;
	int32					i;
	int32					iAllowed;
	int32					iAdded;
	int32					iRefused;
	int32					iFound;

	cAlloc.Init();
	for (iAllowed = 0; iAllowed < 4; iAllowed++)
	{
		cSorted.Init(&cAlloc, sizeof(int32), 4, 2, &CompareInt);
		for (i = 0; i < 28; i += 4)
		{
			AssertTrue(cSorted.Add(&i));
		}
		cAlloc.FailAfter(iAllowed);
		cSorted.InsertHoldingIntoSorted();
		cAlloc.FailNever();
		AssertSize(7, cSorted.NumElements());
		iFound = 0;
		for (i = 0; i < 28; i += 4)
		{
			iFound += (cSorted.Get(&i) != NULL) ? 1 : 0;
		}
		AssertInt(7, (int)iFound);
		AssertTrue(cSorted.IsSorted());
		cSorted.Kill();
		AssertInt(0, (int)cAlloc.miAllocations);
	}

	cSorted.Init(&cAlloc, sizeof(int32), 4, 2, &CompareInt);
	cSet.Init(&cAlloc);
	cMap.Init(&cAlloc);
	iAdded = 0;
	iRefused = 0;
	for (i = 0; i < 60; i++)
	{
		if (i == 5)
		{
			cAlloc.mbFail = true;
		}
		if (i == 40)
		{
			cAlloc.mbFail = false;
		}
		if (cSorted.Add(&i))
		{
			iAdded++;
			iRefused += cSorted.Contains(&i) ? 0 : 1;
		}
		cSet.Put(&i, sizeof(int32));
		cMap.Put(&i, sizeof(int32), &i, sizeof(int32));
	}
	AssertInt(0, (int)iRefused);
	AssertTrue(iAdded < 60);
	AssertSize((size)iAdded, cSorted.NumElements());
	AssertSize(25, cSet.NumElements());
	AssertSize(25, cMap.NumElements());
	cAlloc.mbFail = true;
	cMap.Kill();
	cSet.Kill();
	cSorted.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// Strings whose text can't be allocated are empty, and the unicode writer
// says what it couldn't write.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsStrings(void)
{
	CTestFailingAllocator	cAlloc;
	CCharsImmutable			sz;
	CArrayUint8				auiDest;
	CUTF8					cReader;
	CUnicodeWriter			cWriter;
	CHashMapString<int32>	cMap;
	CArrayChars				aszTexts;
	bool					bAdded;
	lsize					uiMaxDebugAllocatorSize;
#if defined(BASELIB_SIZE16) && !defined(__W65C816__)
	CChars					szLong;
	char*					szText;
#endif

	//A debug build breaks on an allocation as big as these.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(MAX_LSIZE);

	cAlloc.Init();
	cAlloc.mbFail = true;
	sz.Init("A text too long to be held in the object", &cAlloc);
	AssertSize(0, sz.Length());
	AssertString("", sz.Text());
	sz.Kill();
	sz.Init("A text too long to be held in the object", 30, &cAlloc);
	AssertString("", sz.Text());
	sz.Kill();

	auiDest.Init(&cAlloc);
	cReader.Init((uint8*)"ABC", 3);
	cWriter.Init(&cReader, UE_UTF8BOM, &auiDest);
	AssertFalse(cWriter.WriteBOM());
	AssertInt(0, cWriter.WriteCharacters());
	AssertSize(0, auiDest.NumElements());
	cWriter.Kill();
	cWriter.Init(&cReader, UE_Latin1, &auiDest);
	AssertInt(0, cWriter.WriteCharacters());
	AssertSize(0, auiDest.NumElements());
	cWriter.Kill();
	cWriter.Init(&cReader, UE_UTF8, &auiDest);
	AssertTrue(cWriter.WriteBOM());
	AssertSize(0, auiDest.NumElements());
	cWriter.Kill();
	cAlloc.mbFail = false;
	auiDest.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);

	//A list has a text whole or not at all.
	aszTexts.Init(&cAlloc);
	AssertNotNull(aszTexts.Add("One"));
	cAlloc.mbFail = true;
	AssertNull(aszTexts.Add("Two"));
	AssertNull(aszTexts.Add(aszTexts.Get(0)));
	AssertNull(aszTexts.Add("Three", 1, 3));
	AssertNull(aszTexts.AddLength(5));
	AssertSize(1, aszTexts.NumElements());
	AssertString("One", aszTexts.GetText(0));
	cAlloc.mbFail = false;
	AssertNotNull(aszTexts.Add(""));
	AssertNotNull(aszTexts.Add("Three", 1, 3));
	AssertSize(3, aszTexts.NumElements());
	AssertString("", aszTexts.GetText(1));
	AssertString("hr", aszTexts.GetText(2));
	AssertNotNull(aszTexts.AddLength(0));
	AssertNotNull(aszTexts.AddLength(5));
	AssertSize(5, aszTexts.Tail()->Length());
	aszTexts.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);

	//The map's texts go in chunks no memory is large enough for.
	cMap.Init(&gcSystemAllocator, guiTooMuchMemory);
	bAdded = true;
	AssertNull(cMap.FindOrAdd("Key", 3, &bAdded));
	AssertFalse(bAdded);
	AssertSize(0, cMap.NumElements());
	cMap.Kill();

#if defined(BASELIB_SIZE16) && !defined(__W65C816__)
	//Longer than a string counted with 16 bits can be.
	szText = (char*)malloc(60001);
	memset(szText, 'a', 60000);
	szText[60000] = '\0';
	szLong.Init(szText);
	AssertString("", szLong.Text());
	szLong.Kill();
	szLong.Init(szText, 1);
	AssertString("", szLong.Text());
	szLong.Kill();
	free(szText);
#endif

	InitAllocatorDebug(uiMaxDebugAllocatorSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Allocators and blocks keep what they have, and give NULL.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsMemory(void)
{
	CTestFailingAllocator	cAlloc;
	CCountingAllocator		cCounting;
	CMemoryBlock			cBlock;
	CTemporaryMemory		cTemp;
	CMemoryCache			cCache;
	CScratchPadAllocator	cScratch;
	CMemoryAllocator		cMemory;
	CConstructors			cConstructors;
	void*					pv;
	void*					pvOther;
	char					(*pacDebugName)[4];
	lsize					uiSize;
	lsize					uiMaxDebugAllocatorSize;

	//A debug build breaks on an allocation as big as these.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(MAX_LSIZE);

	cAlloc.Init();
	cCounting.Init(&cAlloc);
	pv = cCounting.Malloc(100);
	uiSize = cCounting.AllocatedSystemSize();
	cAlloc.mbFail = true;
	AssertNull(cCounting.Realloc(pv, 200));
	AssertLSize(100, cCounting.AllocatedUserSize());
	AssertLSize(uiSize, cCounting.AllocatedSystemSize());
	cAlloc.mbFail = false;
	pv = cCounting.Realloc(pv, 300);
	AssertLSize(300, cCounting.AllocatedUserSize());
	cCounting.Free(pv);
	AssertLSize(0, cCounting.AllocatedUserSize());
	AssertLSize(0, cCounting.AllocatedSystemSize());
	cCounting.Kill();

	cBlock.Init(&cAlloc);
	pv = cBlock.Allocate(10);
	memcpy(pv, "Something", 10);
	cAlloc.mbFail = true;
	AssertNull(cBlock.Allocate(1000));
	cAlloc.mbFail = false;
	AssertSize(10, cBlock.GetSize());
	AssertString("Something", (char*)cBlock.GetMemory());
	cBlock.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);

	cTemp.Init();
	AssertNull(cTemp.Size(guiTooMuchMemory));
	AssertNotNull(cTemp.Size(10));
	cTemp.Kill();

	cCache.Init(200, NULL);
	pv = cCache.Allocate(20);
	memcpy(pv, "Something", 10);
	cCache.Resize(guiTooMuchMemory);
	AssertString("Something", (char*)pv);
	AssertPointer(pv, cCache.GetFirst());
	cCache.Kill();

	cScratch.Init();
	pv = cScratch.Malloc(10);
	memcpy(pv, "Something", 10);
	AssertNull(cScratch.Realloc(pv, guiTooMuchMemory));
	AssertString("Something", (char*)pv);
	cScratch.Kill();

	cMemory.Init();
	pacDebugName = (char(*)[4])&cAlloc;
	AssertNull(cMemory.Malloc(0, &pacDebugName));
	AssertNull(pacDebugName);
	pvOther = cMemory.Malloc(10, &pacDebugName);
	AssertNotNull(pvOther);
	AssertNotNull(pacDebugName);
	AssertNull(cMemory.Malloc(guiTooMuchMemory));
	cMemory.Free(pvOther);
	cMemory.Kill();

	cConstructors.Init();
	cConstructors.Add<CTestFailingAllocator>();
	cAlloc.mbFail = true;
	AssertNull(cConstructors.Construct("CTestFailingAllocator", &cAlloc));
	cAlloc.mbFail = false;
	cConstructors.Kill();

	InitAllocatorDebug(uiMaxDebugAllocatorSize);
}


//The number of times it was given an index tree's data, and what it held.
class CTestGrowDataFree : public CDataFree
{
public:
	int32	miFreed;
	char	mcLast;

	void FreeData(void* pvData) override
	{
		miFreed++;
		mcLast = *((char*)pvData);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A list whose elements or places can't be allocated adds nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsLists(void)
{
	CListVariable	cVariable;
	CListBlock		cList;
	int32			i;
	size			uiAdded;
	lsize			uiMaxDebugAllocatorSize;
	char			szText[] = "Kept as it was";

	//A debug build breaks on an allocation as big as these.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(MAX_LSIZE);

	cVariable.Init();
	AssertNotNull(cVariable.Add(10));
	AssertNull(cVariable.Add(guiTooMuchMemory));
	AssertNull(cVariable.InsertAt(0, guiTooMuchMemory));
	AssertSize(1, cVariable.NumElements());

	//An element that can't have another size keeps the one it has.
	AssertTrue(cVariable.Set(0, szText, sizeof(szText)));
	AssertNull(cVariable.Resize(0, guiTooMuchMemory));
	AssertNull(cVariable.Grow(0, guiTooMuchMemory));
	AssertFalse(cVariable.Set(0, szText, guiTooMuchMemory));
	AssertFalse(cVariable.Set(1, szText, sizeof(szText)));
	AssertLong(sizeof(szText), (int64)cVariable.GetSize(0));
	AssertString("Kept as it was", (char*)cVariable.Get(0));
	cVariable.Kill();

	//Where size is 16 bits the list's places are full before 20,000.
	cList.Init(sizeof(int32));
	uiAdded = 0;
	for (i = 0; i < 20000; i++)
	{
		uiAdded += (cList.Add(&i) != NULL) ? 1 : 0;
	}
	AssertTrue(uiAdded > 0);
	AssertSize(uiAdded, cList.NumElements());
	AssertSize(uiAdded, cList.NumElementsFromFreeList());
	cList.Kill();

	InitAllocatorDebug(uiMaxDebugAllocatorSize);
}


//////////////////////////////////////////////////////////////////////////
//
// An index tree in memory is as it was whichever of a Put's allocations
// fails, and the old data isn't freed until the new is in.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsIndexTree(void)
{
	CTestFailingAllocator	cAlloc;
	CTestGrowDataFree		cFree;
	CIndexTreeMemory		cTree;
	int32					iAllowed;
	int32					iNodes;
	void*					pv;
	char					szData[16];

	cAlloc.Init();
	cFree.miFreed = 0;
	cFree.mcLast = 0;
	cTree.Init(LifeLocal<CMallocator>(&cAlloc), NULL, NULL, &cFree);
	AssertNotNull(cTree.Put((uint8*)"MMa", 3, "One", 4));
	iNodes = cAlloc.miAllocations;

	//The new key branches off the old one's second node, so nodes are widened and made.
	for (iAllowed = 0; iAllowed < 100; iAllowed++)
	{
		cAlloc.FailAfter(iAllowed);
		pv = cTree.Put((uint8*)"MAbcd", 5, "Another", 8);
		cAlloc.FailNever();
		AssertTrue(cTree.ValidateIndexTree());
		if (pv)
		{
			break;
		}
		AssertSize(1, cTree.NumElements());
		AssertInt((int)iNodes, (int)cAlloc.miAllocations);
		AssertFalse(cTree.HasKey((uint8*)"MAbcd", 5));
		AssertTrue(cTree.Get((uint8*)"MMa", 3, szData, NULL, sizeof(szData)));
		AssertString("One", szData);
	}
	AssertTrue((iAllowed > 5) && (iAllowed < 100));
	AssertSize(2, cTree.NumElements());
	AssertInt(0, (int)cFree.miFreed);

	cAlloc.mbFail = true;
	AssertNull(cTree.Put((uint8*)"MMa", 3, "A longer text", 14));
	AssertInt(0, (int)cFree.miFreed);
	AssertTrue(cTree.Get((uint8*)"MMa", 3, szData, NULL, sizeof(szData)));
	AssertString("One", szData);

	//Smaller data and a removal need no memory.
	AssertNotNull(cTree.Put((uint8*)"MMa", 3, "1", 2));
	AssertInt(1, (int)cFree.miFreed);
	AssertInt('O', cFree.mcLast);
	AssertTrue(cTree.Get((uint8*)"MMa", 3, szData, NULL, sizeof(szData)));
	AssertString("1", szData);
	AssertTrue(cTree.Remove((uint8*)"MAbcd", 5));
	AssertInt(2, (int)cFree.miFreed);
	cAlloc.mbFail = false;
	AssertNotNull(cTree.Put((uint8*)"MMa", 3, "A longer text", 14));
	AssertInt(3, (int)cFree.miFreed);
	AssertInt('1', cFree.mcLast);
	AssertTrue(cTree.ValidateIndexTree());
	AssertSize(1, cTree.NumElements());
	cTree.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);

	//With no root there is nothing in the tree and nothing goes in it.
	cAlloc.mbFail = true;
	cTree.Init(LifeLocal<CMallocator>(&cAlloc), IKR_No);
	AssertNull(cTree.Put((uint8*)"Key", 3, "One", 4));
	AssertFalse(cTree.Get((uint8*)"Key", 3, szData, NULL, sizeof(szData)));
	AssertFalse(cTree.Remove((uint8*)"Key", 3));
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A Put in an index tree in files fails whichever of its allocations does,
// and the tree goes on.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsIndexTreeFile(void)
{
	CTestFailingAllocator	cAlloc;
	CIndexTreeHelper		cHelper;
	CDurableFileController	cController;
	CIndexTreeFile			cTree;
	int32					iAllowed;
	bool					bResult;

	cAlloc.Init();
	cHelper.Init("Output" _FS_"GrowFails", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cController.Begin();
	AssertTrue(cTree.Init(&cController, NULL, LifeLocal<CMallocator>(&cAlloc), IKR_No));
	AssertTrue(cTree.Put((uint8*)"MMa", 3, "One", 4));

	for (iAllowed = 0; iAllowed < 100; iAllowed++)
	{
		cAlloc.FailAfter(iAllowed);
		bResult = cTree.Put((uint8*)"MAbcd", 5, "Another", 8);
		cAlloc.FailNever();
		if (bResult)
		{
			break;
		}
		AssertFalse(cTree.HasKey((uint8*)"MAbcd", 5));
		AssertTrue(cTree.HasKey((uint8*)"MMa", 3));
	}
	AssertTrue((iAllowed > 0) && (iAllowed < 100));
	AssertTrue(cTree.HasKey((uint8*)"MAbcd", 5));
	cAlloc.mbFail = true;
	AssertFalse(cTree.Put((uint8*)"MMa", 3, "A longer text", 14));
	AssertTrue(cTree.Put((uint8*)"MMa", 3, "1", 2));
	cAlloc.mbFail = false;
	AssertTrue(cTree.Flush());
	AssertTrue(cTree.ValidateIndexTree());
	AssertTrue(cController.End());
	cTree.Kill();
	cController.Kill();
	cHelper.Kill(true);
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// An array that starts in its object stays there if its elements can't move.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: its asserts are in the 16 bit host build, the only one an array of 60 can't grow in.
void TestArrayGrowFailsEmbedded(void)
{
#if defined(BASELIB_SIZE16) && !defined(__W65C816__)
	CArrayTemplateEmbedded<STestGrowBigger, 60>*	paBig;
	STestGrowBigger									sBig;
	size											i;

	//60 of them are within what an array counted with 16 bits can hold and 64 aren't.
	paBig = (CArrayTemplateEmbedded<STestGrowBigger, 60>*)malloc(sizeof(CArrayTemplateEmbedded<STestGrowBigger, 60>));
	paBig->Init();
	for (i = 0; i < 60; i++)
	{
		memset(&sBig, (int)i, sizeof(STestGrowBigger));
		AssertNotNull(paBig->Add(&sBig));
	}
	AssertNull(paBig->Add(&sBig));
	AssertNull(paBig->InsertAt(0));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, paBig->AddNum(20));
	paBig->Push(&sBig);
	AssertNull(paBig->Push());
	AssertNull(paBig->PushCopy());
	AssertSize(60, paBig->NumElements());
	AssertInt(59, paBig->Get(59)->auiBytes[1029]);
	AssertInt(0, paBig->Get(0)->auiBytes[0]);
	paBig->Kill();
	free(paBig);
#endif
}


//////////////////////////////////////////////////////////////////////////
//
// An add that finds no memory says so, and never gives the index of an
// element it didn't add.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsIndices(void)
{
	CTestFailingAllocator		cAlloc;
	CArrayTemplate<int32>		aiValues;
	CArrayIntAndPointer			apvTyped;
	CArrayNameIntAndPointer		apvNamed;
	int32						iValue;
	int							iTypes;
	size						uiCount;

	cAlloc.Init();
	aiValues.Init(&cAlloc);
	apvTyped.Init(&cAlloc);
	apvNamed.Init(&cAlloc);
	iValue = 2;
	AssertSize(0, aiValues.InsertIntoSorted(&CompareInt, &iValue, false));
	AssertTrue(apvTyped.Add(&iValue, 1));
	AssertTrue(apvNamed.Add(&iValue, 1, (char*)"One"));
	iTypes = 0;

	//Until each has no room left, and then none is added.
	cAlloc.mbFail = true;
	for (iValue = 4; aiValues.InsertIntoSorted(&CompareInt, &iValue, false) != ARRAY_ELEMENT_NOT_FOUND; iValue += 2)
	{
	}
	uiCount = aiValues.NumElements();
	AssertInt((int)uiCount * 2, *aiValues.Tail());
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiValues.AddIfUniqueKey(&iValue, 0, sizeof(int32)));
	iValue = 1;
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiValues.InsertIntoSorted(&CompareInt, &iValue, true));
	iValue = 2;
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, aiValues.InsertIntoSorted(&CompareInt, &iValue, false));
	AssertSize(0, aiValues.InsertIntoSorted(&CompareInt, &iValue, true));
	AssertSize(0, aiValues.AddIfUniqueKey(&iValue, 0, sizeof(int32)));
	AssertSize(uiCount, aiValues.NumElements());

	while (apvTyped.Add(&iTypes, 2))
	{
		iTypes++;
	}
	uiCount = apvTyped.NumElements();
	AssertFalse(apvTyped.AddIfUnique(&iTypes, 3));
	AssertTrue(apvTyped.AddIfUnique(&iValue, 1));
	AssertPointer(&iValue, apvTyped.InsertIntoSorted(&CompareInt, &iValue, 4));
	AssertSize(uiCount, apvTyped.NumElements());

	while (apvNamed.Add(&iTypes, 2, (char*)"Two"))
	{
		iTypes++;
	}
	AssertSize((size)(iTypes + 2), (size)(uiCount + apvNamed.NumElements()));

	apvNamed.Kill();
	apvTyped.Kill();
	aiValues.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//A record, for the reading of them into an array that can't grow.
struct STestGrowRecord
{
	uint32	uiValue;

	bool	Write(CFileWriter* pcFile)	{ return pcFile->WriteInt32(uiValue); }
	bool	Read(CFileReader* pcFile)	{ return pcFile->ReadInt32(&uiValue); }
	void	Kill(void)					{ }
};


//////////////////////////////////////////////////////////////////////////
//
// A tree with no memory for a node is left as it was, and records read
// into an array that can't grow fail.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsTrees(void)
{
	CTestFailingAllocator			cAlloc;
	CTreeTemplate<int32>			cTree;
	CTreeTemplate<int32>			cCopy;
	CArrayTemplate<STestGrowRecord>	asRecords;
	CMemoryFile*					pcMemory;
	CFileBasic						cFile;
	STestGrowRecord					sRecord;
	int32*							piRoot;
	int32							iValue;
	size							auiPath[1];

	cAlloc.Init();
	cTree.Init(&cAlloc);
	iValue = 7;
	cAlloc.mbFail = true;
	AssertNull(cTree.InsertRoot());
	cTree.InsertRoot(&iValue);
	AssertNull(cTree.GetRoot());
	cAlloc.mbFail = false;
	piRoot = cTree.InsertRoot();
	*piRoot = 1;
	AssertNotNull(cTree.InsertOnRightOfChildren(piRoot, &iValue));

	cAlloc.mbFail = true;
	auiPath[0] = 0;
	AssertNull(cTree.InsertOnRightOfChildren(piRoot));
	AssertNull(cTree.InsertOnRightOfChildren(piRoot, &iValue));
	AssertNull(cTree.InsertOnLeftOfChildren(piRoot));
	AssertNull(cTree.InsertOnLeftOfChildren(piRoot, &iValue));
	AssertNull(cTree.InsertAtChildNum(piRoot, 0));
	AssertNull(cTree.InsertAtChildNum(piRoot, 0, &iValue));
	AssertNull(cTree.InsertOnPath(auiPath, 1));
	AssertNull(cTree.InsertOnPath(auiPath, 1, &iValue));
	AssertNull(cTree.InsertOnUp(piRoot));
	AssertNull(cTree.InsertOnUp(piRoot, &iValue));
	AssertNull(cTree.InsertOnAcross(cTree.GetUp(piRoot)));
	AssertNull(cTree.InsertOnAcross(cTree.GetUp(piRoot), &iValue));
	AssertPointer(piRoot, cTree.GetRoot());
	AssertSize(2, cTree.NumElements());
	AssertSize(1, cTree.GetNumChildren(piRoot));
	AssertInt(7, (int)*cTree.GetUp(piRoot));
	cAlloc.mbFail = false;

	AssertTrue(cCopy.Copy(&cTree));
	AssertTrue(cCopy.Equals(&cTree));
	cCopy.Kill();
	cTree.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);

	//Records read into an array that can't grow.
	asRecords.Init(&cAlloc);
	sRecord.uiValue = 5;
	asRecords.Add(&sRecord);
	pcMemory = MemoryFile();
	cFile.Init(pcMemory);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(WriteRecords(&cFile, &asRecords));
	asRecords.Kill();
	asRecords.Init(&cAlloc);
	cAlloc.mbFail = true;
	AssertTrue(cFile.Seek(0));
	AssertFalse(ReadRecords(&cFile, &asRecords));
	AssertSize(0, asRecords.NumElements());
	cAlloc.mbFail = false;
	AssertTrue(cFile.Seek(0));
	AssertTrue(ReadRecords(&cFile, &asRecords));
	AssertSize(1, asRecords.NumElements());
	AssertInt(5, (int)asRecords.Get(0)->uiValue);
	AssertTrue(cFile.Close());
	cFile.Kill();
	asRecords.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// Putting over what a set or a map holds doesn't lose it when there is no
// memory to add it again.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsOverwrite(void)
{
	CTestFailingAllocator	cAlloc;
	CSetBlock				cSet;
	CMapBlock				cMap;
	int32					i;
	int32					iValue;

	cAlloc.Init();
	cSet.Init(&cAlloc);
	cMap.Init(&cAlloc);
	for (i = 0; i < 4; i++)
	{
		cSet.Pack();
		cMap.Pack();
		AssertNotNull(cSet.Put(&i, sizeof(int32)));
		AssertTrue(cMap.Put(&i, sizeof(int32), &i, sizeof(int32)));
	}
	cSet.Pack();
	cMap.Pack();

	//Memory for the new node and no more: it takes the old one's place.
	i = 2;
	iValue = 20;
	cAlloc.FailAfter(1);
	AssertNotNull(cSet.Put(&i, sizeof(int32)));
	cAlloc.FailNever();
	cAlloc.FailAfter(1);
	AssertTrue(cMap.Put(&i, sizeof(int32), &iValue, sizeof(int32)));
	cAlloc.mbFail = true;
	AssertNull(cSet.Put(&i, sizeof(int32)));
	AssertFalse(cMap.Put(&i, sizeof(int32), &i, sizeof(int32)));
	cAlloc.FailNever();
	AssertSize(4, cSet.NumElements());
	AssertSize(4, cMap.NumElements());
	AssertTrue(cSet.Has(&i, sizeof(int32)));
	AssertInt(20, (int)*(int32*)cMap.Get(&i, sizeof(int32)));

	//The bytes put may be the ones there.
	AssertNotNull(cSet.Put(cSet.Get(&i, sizeof(int32)), sizeof(int32)));
	AssertTrue(cMap.Put(&i, sizeof(int32), cMap.Get(&i, sizeof(int32)), sizeof(int32)));
	AssertInt(20, (int)*(int32*)cMap.Get(&i, sizeof(int32)));
	AssertTrue(cSet.Remove(&i, sizeof(int32)));
	AssertTrue(cMap.Remove(&i, sizeof(int32)));
	cSet.Kill();
	cMap.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsCharsImmutable(void)
{
	CTestFailingAllocator	cAlloc;
	CCharsImmutable			sz;

	cAlloc.Init();
	cAlloc.mbFail = true;
	sz.InitLength(100, &cAlloc);
	AssertString("", sz.Text());
	AssertSize(0, sz.Length());
	sz.Kill();

	cAlloc.mbFail = false;
	sz.InitLength(5, &cAlloc);
	AssertSize(5, sz.Length());
	memcpy(sz.Text(), "Hello", 6);
	AssertString("Hello", sz.Text());
	sz.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsPaths(void)
{
	CTestFailingAllocator	cAlloc;
	CFileUtil				cFileUtil;
	CChars					szPath;
	CChars					szFull;
	CChars					szExpected;
	size					uiLength;

	cAlloc.Init();
	szPath.Init(&cAlloc);
	AssertTrue(cFileUtil.AppendToPath(&szPath, "Folder"));
	AssertTrue(cFileUtil.AppendToPath(&szPath, "Sub"));
	AssertTrue(cFileUtil.AppendToPath(&szPath, NULL));
	AssertTrue(cFileUtil.AppendToPath(&szPath, ""));
	AssertString("Folder" _FS_ "Sub", szPath.Text());

	//The separator fits and the name doesn't: neither is there.
	szPath.Append(_FS_ ".." _FS_ "A" _FS_ "." _FS_ "B");
	szExpected.Init(szPath.Text());
	cAlloc.mbFail = true;
	AssertFalse(cFileUtil.AppendToPath(&szPath, "A name which is longer than any room the path has for already, by a long way, so that it must grow"));
	AssertString(szExpected.Text(), szPath.Text());

	szExpected.Kill();

	//Nor is a path that can't be made whole left as that of another folder.  It has no room left for even a short one.
	cAlloc.mbFail = false;
	szFull.Init(&cAlloc);
	szFull.Append("Folder");
	cAlloc.mbFail = true;
	do
	{
		uiLength = szFull.Length();
		szFull.Append('A');
	}
	while (szFull.Length() != uiLength);
	szExpected.Init(szFull.Text());
	AssertFalse(cFileUtil.FullPath(&szFull));
	AssertString(szExpected.Text(), szFull.Text());
	szExpected.Kill();
	szFull.Kill();

	//Collapsing one takes no memory.
	AssertTrue(cFileUtil.CollapsePath(&szPath));
	AssertString("Folder" _FS_ "A" _FS_ "B", szPath.Text());

	cAlloc.mbFail = false;
	AssertTrue(cFileUtil.FullPath(&szPath));
	AssertTrue(cFileUtil.IsAbsolutePath(szPath.Text()));
	AssertTrue(szPath.EndsWith(_FS_ "Folder" _FS_ "A" _FS_ "B"));
	szPath.Kill();
	AssertInt(0, cAlloc.miAllocations);
}


//////////////////////////////////////////////////////////////////////////
//
// An index tree whose search for marked nodes can be called.
//
//////////////////////////////////////////////////////////////////////////
class CTestGrowIndexTreeFile : public CIndexTreeFile
{
public:
	bool Find(CArrayVoidPtr* papNodes, uint8 uiFollowFlags, uint8 uiAddFlags)
	{
		return FindWithFlags(papNodes, uiFollowFlags, uiAddFlags);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A search of an index tree for its marked nodes says when its list can't
// grow, and leaves the marks as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFailsIndexTreeFlags(void)
{
	CTestFailingAllocator	cAlloc;
	CIndexTreeHelper		cHelper;
	CDurableFileController	cController;
	CTestGrowIndexTreeFile	cTree;
	CArrayVoidPtr			apvNodes;
	char					szKey[4];
	char					c;

	cHelper.Init("Output" _FS_"GrowFailsFlags", "primary", "backup", true);
	cController.Init(cHelper.GetPrimaryDirectory(), cHelper.GetBackupDirectory());
	cController.SetSync(DS_No);
	cController.Begin();
	AssertTrue(cTree.Init(&cController, NULL, IKR_No));
	for (c = 'A'; c <= 'Z'; c++)
	{
		sprintf(szKey, "%cx", c);
		AssertTrue(cTree.Put((uint8*)szKey, 2, "One", 4));
	}

	cAlloc.Init();
	apvNodes.Init(&cAlloc, 4);
	cAlloc.FailAfter(3);
	AssertFalse(cTree.Find(&apvNodes, INDEX_TREE_NODE_FLAG_DIRTY_PATH, INDEX_TREE_NODE_FLAG_DIRTY_NODE));
	AssertTrue(apvNodes.NumElements() < 26);
	cAlloc.FailNever();
	apvNodes.ReInit();
	AssertTrue(cTree.Find(&apvNodes, INDEX_TREE_NODE_FLAG_DIRTY_PATH, INDEX_TREE_NODE_FLAG_DIRTY_NODE));
	AssertTrue(apvNodes.NumElements() >= 26);
	apvNodes.Kill();
	AssertInt(0, (int)cAlloc.miAllocations);

	AssertFalse(cTree.IsFlushed());
	AssertTrue(cTree.Flush());
	AssertTrue(cTree.IsFlushed());
	AssertTrue(cTree.ValidateIndexTree());
	cController.End();
	cTree.Kill();
	cController.Kill();
	cHelper.Kill(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayGrowFails(void)
{
	BeginTests();

	TestArrayGrowFailsBlock();
	TestArrayGrowFailsShrink();
	TestArrayGrowFailsCopy();
	TestArrayGrowFailsVirtual();
	TestArrayGrowFailsChars();
	TestArrayGrowFailsCharsImmutable();
	TestArrayGrowFailsPaths();
	TestArrayGrowFailsBorrowed();
	TestArrayGrowFailsQueue();
	TestArrayGrowFailsSafeCopy();
	TestArrayGrowFailsMapAndSetPut();
	TestArrayGrowFailsOverwrite();
	TestArrayGrowFailsMaxSize();
	TestArrayGrowFailsPointers();
	TestArrayGrowFailsBits();
	TestArrayGrowFailsSorted();
	TestArrayGrowFailsIndices();
	TestArrayGrowFailsTrees();
	TestArrayGrowFailsStrings();
	TestArrayGrowFailsMemory();
	TestArrayGrowFailsLists();
	TestArrayGrowFailsIndexTree();
	TestArrayGrowFailsIndexTreeFile();
	TestArrayGrowFailsIndexTreeFlags();
	TestArrayGrowFailsEmbedded();

	TestStatistics();
}

