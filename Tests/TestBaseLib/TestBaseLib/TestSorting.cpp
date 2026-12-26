#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayIntAndPointer.h"
#include "BaseLib/ArrayTemplateEmbedded.h"
#include "BaseLib/BinarySearch.h"
#include "BaseLib/LinkedListTemplate.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArraySorting2(void)
{
	CArrayInt	cInts;

	cInts.Init();
	cInts.Add(4);
	cInts.Add(3);
	cInts.Add(2);
	cInts.Add(1);

	cInts.QuickSort();

	AssertInt(1, cInts.GetValue(0));
	AssertInt(2, cInts.GetValue(1));
	AssertInt(3, cInts.GetValue(2));
	AssertInt(4, cInts.GetValue(3));

	cInts.Kill();

	cInts.Init();
	cInts.Add(4);
	cInts.Add(3);
	cInts.Add(2);
	cInts.Add(1);

	cInts.BubbleSort();

	AssertInt(1, cInts.GetValue(0));
	AssertInt(2, cInts.GetValue(1));
	AssertInt(3, cInts.GetValue(2));
	AssertInt(4, cInts.GetValue(3));

	cInts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListSorting(void)
{
	CLinkedListTemplate<int>	cInts;
	int*					pi;

	cInts.Init();
	pi = cInts.InsertAfterTail();
	*pi = 4;
	pi = cInts.InsertAfterTail();
	*pi = 3;
	pi = cInts.InsertAfterTail();
	*pi = 2;
	pi = cInts.InsertAfterTail();
	*pi = 1;

	cInts.BubbleSort(&ComparePrimitive<int>);

	pi = cInts.GetHead();
	AssertInt(1, *pi);
	pi = cInts.GetNext(pi);
	AssertInt(2, *pi);
	pi = cInts.GetNext(pi);
	AssertInt(3, *pi);
	pi = cInts.GetNext(pi);
	AssertInt(4, *pi);

	cInts.Kill();
}


int32	gaiSearched[20];


//////////////////////////////////////////////////////////////////////////
//
// The even numbers from 0, for a search that fetches them.
//
//////////////////////////////////////////////////////////////////////////
void* GetSearched(size iIndex)
{
	return &gaiSearched[iIndex];
}


//////////////////////////////////////////////////////////////////////////
//
// The four sorted searches over 1 to 20 even numbers: each number and each gap round them is found, or not, at the
// index that counting the smaller ones gives.
//
//////////////////////////////////////////////////////////////////////////
void TestBinarySearches(void)
{
	CArrayTemplate<int32>			aiBlock;
	CArrayIntAndPointer				apvPointers;
	CArrayTemplateEmbedded<int32, 8>	aiEmbedded;
	size							uiNum;
	size							uiExpected;
	size							uiIndex;
	int32							iKey;
	bool							bExpected;

	aiBlock.Init();
	apvPointers.Init();
	aiEmbedded.Init();
	for (uiNum = 1; uiNum <= 20; uiNum++)
	{
		gaiSearched[uiNum - 1] = (int32)(uiNum - 1) * 2;
		aiBlock.Add(&gaiSearched[uiNum - 1]);
		apvPointers.Add(&gaiSearched[uiNum - 1], 0);
		aiEmbedded.Add(&gaiSearched[uiNum - 1]);

		for (iKey = -1; iKey <= (int32)uiNum * 2; iKey++)
		{
			uiExpected = (size)((iKey + 1) / 2);
			if (uiExpected > uiNum)
			{
				uiExpected = uiNum;
			}
			bExpected = (iKey >= 0) && ((iKey % 2) == 0) && (uiExpected < uiNum);

			AssertBool(bExpected, aiBlock.FindInSorted(&iKey, &ComparePrimitive<int32>, &uiIndex));
			AssertSize(uiExpected, uiIndex);
			AssertBool(bExpected, apvPointers.FindInSorted(&iKey, &ComparePrimitive<int32>, &uiIndex));
			AssertSize(uiExpected, uiIndex);
			AssertBool(bExpected, aiEmbedded.FindInSorted(&iKey, &ComparePrimitive<int32>, &uiIndex));
			AssertSize(uiExpected, uiIndex);
			AssertBool(bExpected, BinarySearch(&iKey, 0, uiNum - 1, &ComparePrimitive<int32>, &uiIndex, &GetSearched));
			AssertSize(uiExpected, uiIndex);
		}
	}
	aiEmbedded.Kill();
	apvPointers.Kill();
	aiBlock.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSorting(void)
{
	BeginTests();

	TestArraySorting2();
	TestListSorting();
	TestBinarySearches();

	TestStatistics();
}

