#include "BaseLib/GlobalMemory.h"
#include "BaseLib/SystemAllocator.h"
#include "StandardLib/GarbageMarks.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"


//////////////////////////////////////////////////////////////////////////
//
// Marks at the ends of words and pages, and those beside them left alone.
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageMarksGetSet(void)
{
	CGarbageMarks	cMarks;
	OIndex			aoi[] = { 0, 1, 15, 16, 17, 31, GARBAGE_PAGE_MARKS - 1, GARBAGE_PAGE_MARKS, GARBAGE_PAGE_MARKS + 1 };
	size			i;

	cMarks.Init(&gcSystemAllocator);
	AssertInt(GM_Unreached, cMarks.Get(1));
	AssertLong(0, (int64)cMarks.NumBytes());

	for (i = 0; i < sizeof(aoi) / sizeof(aoi[0]); i++)
	{
		AssertTrue(cMarks.Set(aoi[i], (EGarbageMark)(1 + i % 3)));
	}
	for (i = 0; i < sizeof(aoi) / sizeof(aoi[0]); i++)
	{
		AssertInt((int)(1 + i % 3), cMarks.Get(aoi[i]));
	}
	AssertInt(GM_Unreached, cMarks.Get(2));
	AssertInt(GM_Unreached, cMarks.Get(14));
	AssertInt(GM_Unreached, cMarks.Get(18));
	AssertInt(GM_Unreached, cMarks.Get(GARBAGE_PAGE_MARKS + 2));

	//A mark replaces the one before it, with fewer bits too.
	AssertTrue(cMarks.Set(16, GM_Garbage));
	AssertTrue(cMarks.Set(16, GM_Reached));
	AssertInt(GM_Reached, cMarks.Get(16));
	AssertInt(GM_Garbage, cMarks.Get(15));
	AssertInt(2, cMarks.Get(17));
	cMarks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Indices far apart take a page each, and looking for one that isn't marked
// takes none.
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageMarksSparse(void)
{
	CGarbageMarks			cMarks;
	SGarbageMarkIterator	sIter;
	OIndex					oiFar;

	oiFar = MAX_O_INDEX - 3;
	cMarks.Init(&gcSystemAllocator);
	AssertTrue(cMarks.Set(oiFar, GM_Read));
	AssertTrue(cMarks.Set(5, GM_Read));
	AssertTrue(cMarks.Set(((OIndex)1) << 40, GM_Garbage));
	AssertInt(GM_Unreached, cMarks.Get(((OIndex)1) << 50));
	AssertInt(GM_Unreached, cMarks.Get(oiFar - 1));
	AssertInt(GM_Read, cMarks.Get(oiFar));
	AssertInt(GM_Garbage, cMarks.Get(((OIndex)1) << 40));
	AssertLong(3 * 4096, (int64)cMarks.NumBytes());

	//The pages in the order they were made.
	sIter.Init();
	AssertLong(oiFar, cMarks.FindNext(&sIter, GM_Read));
	AssertLong(5, cMarks.FindNext(&sIter, GM_Read));
	AssertLong(INVALID_O_INDEX, cMarks.FindNext(&sIter, GM_Read));
	AssertLong(INVALID_O_INDEX, cMarks.FindNext(&sIter, GM_Read));
	cMarks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every index of one mark is found once among the others, whatever its
// place in a word, and changing the mark just found doesn't lose the next.
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageMarksFind(void)
{
	CGarbageMarks			cMarks;
	SGarbageMarkIterator	sIter;
	OIndex					oi;
	OIndex					oiFound;
	int						iMark;

	cMarks.Init(&gcSystemAllocator);
	for (oi = 0; oi < 20000; oi++)
	{
		AssertTrue(cMarks.Set(oi, (EGarbageMark)((oi * 7 + oi / 13) % 4)));
	}
	for (iMark = GM_Reached; iMark <= GM_Garbage; iMark++)
	{
		sIter.Init();
		for (oi = 0; oi < 20000; oi++)
		{
			if ((oi * 7 + oi / 13) % 4 == iMark)
			{
				oiFound = cMarks.FindNext(&sIter, (EGarbageMark)iMark);
				if (oiFound != oi)
				{
					AssertLong(oi, oiFound);
					break;
				}
			}
		}
		AssertLong(INVALID_O_INDEX, cMarks.FindNext(&sIter, (EGarbageMark)iMark));
	}

	sIter.Init();
	oiFound = cMarks.FindNext(&sIter, GM_Reached);
	AssertTrue(cMarks.Set(oiFound, GM_Read));
	oi = cMarks.FindNext(&sIter, GM_Reached);
	AssertTrue(oi > oiFound);
	sIter.Init();
	AssertLong(oi, cMarks.FindNext(&sIter, GM_Reached));
	cMarks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With no memory for a page the mark isn't made, those made before stay, and
// nothing leaks.
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageMarksNoMemory(void)
{
	CTestFailingAllocator	cAllocator;
	CGarbageMarks			cMarks;
	int32					iAllowed;
	bool					bSet;

	bSet = false;
	for (iAllowed = 0; !bSet; iAllowed++)
	{
		cAllocator.Init();
		cMarks.Init(&cAllocator);
		AssertTrue(cMarks.Set(1, GM_Read));
		cAllocator.FailAfter(iAllowed);
		bSet = cMarks.Set(GARBAGE_PAGE_MARKS, GM_Garbage);
		cAllocator.FailNever();
		AssertInt(bSet ? GM_Garbage : GM_Unreached, cMarks.Get(GARBAGE_PAGE_MARKS));
		AssertInt(GM_Read, cMarks.Get(1));
		cMarks.Kill();
		AssertInt(0, cAllocator.miAllocations);
	}
	AssertTrue(iAllowed > 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGarbageMarks(void)
{
	BeginTests();
	MemoryInit();

	TestGarbageMarksGetSet();
	TestGarbageMarksSparse();
	TestGarbageMarksFind();
	TestGarbageMarksNoMemory();

	MemoryKill();
	TestStatistics();
}

