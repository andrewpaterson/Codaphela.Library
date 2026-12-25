#include "BaseLib/ListVariable.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListVariableAdd(void)
{
	CListVariable	cList;
	char*			pszData;
	char*			pszResult;
	size			i;
	void*			pv;
	size			uiMaxSize;
	size			uiSize;
	size			uiExpectedSize;
	size			uiCount;
	void*			pvExpected;
	int				iResult;

	cList.Init();
	AssertSize(0, cList.NumElements());

	pszData = (char*)cList.Add(5);
	strcpy(pszData, "Door");

	AssertSize(1, cList.NumElements());
	pszResult = (char*)cList.Get(0);
	AssertString(pszData, pszResult);
	AssertPointer(pszData, pszResult);
	cList.Kill();

	uiCount = 0;
#ifdef __W65C816__
	uiMaxSize = 2048;	//1 MB of elements: the 16 MB of the others' is all the processor's memory.
#else
	uiMaxSize = 8192;
#endif // __W65C816__
	cList.Init();
	
	for (i = 1; i < uiMaxSize; i += 2)
	{
		pv = cList.Add(i);
		if (pv == NULL)
		{
			AssertNotNull(pv);
		}
		memset(pv, (int)i, i);
		uiCount++;
	}
	AssertSize(uiCount, cList.NumElements());

	pvExpected = malloc(uiMaxSize + 10);
	memset(pvExpected, 0, uiMaxSize + 10);
	uiCount = 0;
	for (i = 0; i < uiMaxSize / 2; i++)
	{
		uiSize = cList.GetSize(i);
		uiExpectedSize = i * 2 + 1;
		AssertSize(uiExpectedSize, uiSize);
		pv = cList.Get(i);
		memset(pvExpected, (int)(i * 2 + 1), uiSize);
		iResult = memcmp(pvExpected, pv, uiSize);
		if (iResult != 0)
		{
			AssertInt(0, iResult);
		}
		uiCount++;
	}
	AssertSize(uiCount, cList.NumElements());

	free(pvExpected);
	
	cList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An index past the end inserts nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestListVariableInsertPastEnd(void)
{
	CListVariable	cList;
	char*			szText;

	cList.Init();
	AssertNull(cList.InsertAt(1, 8));
	AssertSize(0, cList.NumElements());

	szText = (char*)cList.InsertAt(0, 6);
	StrCpySafe(szText, "Hello", 6);
	AssertNull(cList.InsertAt(2, 8));
	AssertSize(1, cList.NumElements());
	AssertPointer(szText, cList.Get(0));
	AssertString("Hello", szText);
	cList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// There is no element past the end, however it is asked for.
//
//////////////////////////////////////////////////////////////////////////
void TestListVariableGetPastEnd(void)
{
	CListVariable	cList;
	void*			pvData;
	lsize			uiSize;

	cList.Init();
	cList.Add(8);
	AssertTrue(cList.Get(0, &pvData));
	AssertPointer(cList.Get(0), pvData);
	AssertFalse(cList.Get(1, &pvData));
	AssertNull(pvData);
	AssertNull(cList.Get(1));
	AssertNull(cList.Get(1, &uiSize));
	cList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// By the first character of the elements' text.
//
//////////////////////////////////////////////////////////////////////////
static int CompareListVariableText(const void* pvLeft, const void* pvRight)
{
	return *((char*)((SPointerAndSize*)pvLeft)->pvData) - *((char*)((SPointerAndSize*)pvRight)->pvData);
}


//////////////////////////////////////////////////////////////////////////
//
// An element goes in before the greater ones, which are kept.
//
//////////////////////////////////////////////////////////////////////////
void TestListVariableInsertIntoSorted(void)
{
	CListVariable	cList;

	cList.Init();
	AssertSize(0, cList.InsertIntoSorted(CompareListVariableText, (void*)"M 1", false, 4));
	AssertSize(1, cList.InsertIntoSorted(CompareListVariableText, (void*)"T 1", false, 4));
	AssertSize(0, cList.InsertIntoSorted(CompareListVariableText, (void*)"C 1", true, 4));
	AssertSize(2, cList.InsertIntoSorted(CompareListVariableText, (void*)"P 1", true, 4));
	AssertSize(4, cList.NumElements());

	//An equal one is kept, or overwritten if asked.
	AssertSize(1, cList.InsertIntoSorted(CompareListVariableText, (void*)"M 2 longer", false, 11));
	AssertSize(5, cList.NumElements());
	AssertSize(0, cList.InsertIntoSorted(CompareListVariableText, (void*)"C 2 longer", true, 11));
	AssertSize(5, cList.NumElements());
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cList.InsertIntoSorted(CompareListVariableText, (void*)"A", false, 0));

	AssertString("C 2 longer", (char*)cList.Get(0));
	AssertString("M 2 longer", (char*)cList.Get(1));
	AssertString("M 1", (char*)cList.Get(2));
	AssertString("P 1", (char*)cList.Get(3));
	AssertString("T 1", (char*)cList.Get(4));
	cList.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListVariable(void)
{
	BeginTests();
	DataMemoryInit();

	TestListVariableAdd();
	TestListVariableInsertPastEnd();
	TestListVariableGetPastEnd();
	TestListVariableInsertIntoSorted();

	DataMemoryKill();
	TestStatistics();
}

