#include "TestLib/Assert.h"
#include "BaseLib/ArrayDenseTemplate.h"


struct STestArrayDenseTemplateItem
{
	int32	i1;
};


typedef CArrayDenseTemplate<STestArrayDenseTemplateItem> CTestDenseArray;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayDenseTemplateInsertion(void)
{
	CTestDenseArray					cArray;
	STestArrayDenseTemplateItem*	psItem0;
	STestArrayDenseTemplateItem*	psItem1;
	STestArrayDenseTemplateItem*	psItem2;
	STestArrayDenseTemplateItem*	psItem3;
	STestArrayDenseTemplateItem*	psItem;
	int32							i;
	int32							iEnd;

	cArray.Init();

	psItem0 = cArray.Add();
	psItem0->i1 = 0;
	AssertPointer(psItem0, cArray.TestGetRoot()->GetLeft());

	psItem1 = cArray.Add();
	psItem1->i1 = 1;
	AssertPointer(psItem1, cArray.TestGetRoot()->GetRight());
	AssertSize(2, cArray.NumUsedElements());

	psItem2 = cArray.Add();
	psItem2->i1 = 2;

	psItem3 = cArray.Add();
	psItem3->i1 = 3;
	AssertSize(4, cArray.NumUsedElements());
	AssertSize(3, cArray.NumUsedNodes());

	for (i = 0; i < (int32)cArray.NumUsedElements(); i++)
	{
		psItem = cArray.Get(i);
		AssertInt(i, psItem->i1);
	}

	iEnd = (int32)cArray.NumUsedElements() + 100;
	for (i = (int32)cArray.NumUsedElements(); i < iEnd; i++)
	{
		psItem = cArray.Add();
		psItem->i1 = i;
	}
	for (i = 0; i < (int32)cArray.NumUsedElements(); i++)
	{
		psItem = cArray.Get(i);
		AssertInt(i, psItem->i1);
	}
	cArray.Kill();

	cArray.Init();
	psItem = cArray.Add();
	psItem->i1 = 0;

	psItem = cArray.InsertAt(0);
	psItem->i1 = -1;

	psItem = cArray.Get(0);
	AssertInt((int32)-1, psItem->i1);
	psItem = cArray.Get(1);
	AssertInt((int32)0, psItem->i1);

	iEnd = (int32)cArray.NumUsedElements()+100;
	for (i = (int32)cArray.NumUsedElements(); i < iEnd; i++)
	{
		psItem = cArray.InsertAt(0);
		psItem->i1 = -((int32)i);
	}
	for (i = 0; i < (int32)cArray.NumUsedElements(); i++)
	{
		psItem = cArray.Get(i);
		AssertInt(i-((int)cArray.NumUsedElements()-1), psItem->i1);
	}

	cArray.Kill();

	cArray.Init();
	psItem = cArray.Add();
	psItem->i1 = 0;

	psItem = cArray.InsertAt(1);
	psItem->i1 = 2;
	psItem = cArray.InsertAt(1);
	psItem->i1 = 1;
	psItem = cArray.InsertAt(3);
	psItem->i1 = 3;
	psItem = cArray.InsertAt(1);
	psItem->i1 = 100;
	psItem = cArray.InsertAt(0);
	psItem->i1 = 101;
	psItem = cArray.InsertAt(3);
	psItem->i1 = 102;
	psItem = cArray.InsertAt(6);
	psItem->i1 = 103;
	psItem = cArray.InsertAt(5);
	psItem->i1 = 104;

	AssertSize(9, cArray.NumUsedElements());

	psItem = cArray.Get(0);
	AssertInt((int32)101, psItem->i1);
	psItem = cArray.Get(1);
	AssertInt((int32)0, psItem->i1);
	psItem = cArray.Get(2);
	AssertInt((int32)100, psItem->i1);
	psItem = cArray.Get(3);
	AssertInt((int32)102, psItem->i1);
	psItem = cArray.Get(4);
	AssertInt((int32)1, psItem->i1);
	psItem = cArray.Get(5);
	AssertInt((int32)104, psItem->i1);
	psItem = cArray.Get(6);
	AssertInt((int32)2, psItem->i1);
	psItem = cArray.Get(7);
	AssertInt((int32)103, psItem->i1);
	psItem = cArray.Get(8);
	AssertInt((int32)3, psItem->i1);

	cArray.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayDenseTemplateRemoval(void)
{
	CTestDenseArray					cArray;
	STestArrayDenseTemplateItem*	psItem;
	size							i;
	bool							bResult;

	cArray.Init();

	for (i = 0; i < 10; i++)
	{
		psItem = cArray.Add();
		psItem->i1 = (int)i;

		bResult = cArray.TestStructure();
		AssertTrue(bResult);
		if (!bResult)
		{
			cArray.Kill();
			return;
		}
	}

	cArray.RemoveAt(5);
	psItem = cArray.Get(5);
	AssertInt((int32)6, psItem->i1);

	cArray.RemoveAt(2);
	psItem = cArray.Get(2);
	AssertInt((int32)3, psItem->i1);

	cArray.RemoveAt(6);
	psItem = cArray.Get(6);
	AssertInt((int32)9, psItem->i1);

	cArray.RemoveAt(0);
	psItem = cArray.Get(0);
	AssertInt((int32)1, psItem->i1);

	cArray.RemoveAt(1);
	psItem = cArray.Get(1);
	AssertInt((int32)4, psItem->i1);

	cArray.RemoveAt(2);
	psItem = cArray.Get(2);
	AssertInt((int32)7, psItem->i1);

	cArray.RemoveAt(2);
	psItem = cArray.Get(2);
	AssertInt((int32)9, psItem->i1);

	cArray.RemoveAt(0);
	psItem = cArray.Get(0);
	AssertInt((int32)4, psItem->i1);

	cArray.RemoveAt(1);
	psItem = cArray.Get(0);
	AssertInt((int32)4, psItem->i1);

	cArray.RemoveAt(0);
	AssertSize(0, cArray.NumUsedElements());

	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Elements added and removed all over the array, against a plain array that
// has the same done to it.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayDenseTemplateMixed(void)
{
	CTestDenseArray		cArray;
	int32				aiExpected[64];
	int32				iNum;
	int32				iPos;
	int32				i;
	int32				j;
	uint32				uiSeed;
	bool				bSame;

	cArray.Init();
	iNum = 0;
	uiSeed = 1;
	bSame = true;
	for (i = 0; (i < 500) && bSame; i++)
	{
		uiSeed = uiSeed * 1103515245 + 12345;
		iPos = (int32)((uiSeed >> 16) % (uint32)(iNum + 1));
		if ((iNum < 64) && (((uiSeed >> 8) & 3) != 0))
		{
			memmove(&aiExpected[iPos + 1], &aiExpected[iPos], (size)(iNum - iPos) * sizeof(int32));
			aiExpected[iPos] = i;
			cArray.InsertAt((size)iPos)->i1 = i;
			iNum++;
		}
		else if (iPos < iNum)
		{
			memmove(&aiExpected[iPos], &aiExpected[iPos + 1], (size)(iNum - iPos - 1) * sizeof(int32));
			cArray.RemoveAt((size)iPos);
			iNum--;
		}

		bSame = (cArray.NumUsedElements() == (size)iNum) && cArray.TestStructure();
		for (j = 0; (j < iNum) && bSame; j++)
		{
			bSame = cArray.Get((size)j)->i1 == aiExpected[j];
		}
	}
	AssertTrue(bSame);
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayDenseTemplateRemoveRange(void)
{
	CTestDenseArray		cArray;
	int32				i;

	cArray.Init();
	for (i = 0; i < 8; i++)
	{
		cArray.Add()->i1 = i;
	}

	//Nothing is in an empty range, wherever it is.
	cArray.RemoveRange(0, 0);
	cArray.RemoveRange(3, 3);
	cArray.RemoveRange(5, 2);
	AssertSize(8, cArray.NumUsedElements());

	cArray.RemoveRange(2, 5);
	AssertSize(5, cArray.NumUsedElements());
	AssertInt(1, cArray.Get(1)->i1);
	AssertInt(5, cArray.Get(2)->i1);
	cArray.RemoveRange(0, 5);
	AssertSize(0, cArray.NumUsedElements());
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayDenseTemplate(void)
{
	BeginTests();

	TestArrayDenseTemplateInsertion();
	TestArrayDenseTemplateRemoval();
	TestArrayDenseTemplateMixed();
	TestArrayDenseTemplateRemoveRange();

	TestStatistics();
}

