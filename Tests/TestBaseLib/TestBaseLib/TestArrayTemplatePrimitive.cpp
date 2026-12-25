#include "BaseLib/ArrayFloat32.h"
#include "BaseLib/ArrayFloat64.h"
#include "BaseLib/ArrayChar.h"
#include "BaseLib/ArrayInt64.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Add(M*, Count): a block of elements added to an empty array, to one with
// elements, of no elements, past the array's chunks, and to a large array.
//
//////////////////////////////////////////////////////////////////////////
static void TestArrayTemplatePrimitiveAddBlock(void)
{
	CArrayInt64			aLongs;
	CArrayChar			aChars;
	CArrayLargeChar		aLargeChars;
	int64				alli[300];
	char				ac[300];
	size				i;
	size				uiWrong;

	for (i = 0; i < 300; i++)
	{
		alli[i] = (int64)(0x0102030405060708ULL * (uint64)(i + 1));  //In uint64: from i = 127 the product is past an int64's largest, and a signed overflow is undefined.
		ac[i] = (char)(i * 7 + 3);
	}

	aLongs.Init();
	aLongs.Add(alli, 0);
	AssertSize(0, aLongs.NumElements());
	aLongs.Add(alli, 3);
	AssertSize(3, aLongs.NumElements());
	AssertLong(alli[0], aLongs.GetValue(0));
	AssertLong(alli[2], aLongs.GetValue(2));
	aLongs.Add(-1LL);
	aLongs.Add(&alli[3], 297);
	AssertSize(301, aLongs.NumElements());
	AssertLong(-1LL, aLongs.GetValue(3));
	uiWrong = 0;
	for (i = 3; i < 300; i++)
	{
		if (aLongs.GetValue(i + 1) != alli[i])
		{
			uiWrong++;
		}
	}
	AssertSize(0, uiWrong);
	aLongs.Add(alli, 0);
	AssertSize(301, aLongs.NumElements());
	aLongs.Add(alli, 1);
	AssertSize(302, aLongs.NumElements());
	AssertLong(alli[0], aLongs.GetValue(301));
	aLongs.Kill();

	aChars.Init();
	aChars.Add('x');
	aChars.Add(ac, 300);
	aChars.Add(ac, 300);
	AssertSize(601, aChars.NumElements());
	AssertChar('x', aChars.GetValue(0));
	AssertMemory(ac, aChars.GetData() + 1, 300);
	AssertMemory(ac, aChars.GetData() + 301, 300);
	aChars.Kill();

	aLargeChars.Init();
	for (i = 0; i < 20; i++)
	{
		aLargeChars.Add(ac, 300);
	}
	AssertLSize(6000, aLargeChars.NumElements());
	AssertMemory(ac, aLargeChars.GetData(), 300);
	AssertMemory(ac, aLargeChars.GetData() + 5700, 300);
	aLargeChars.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The elements AddRemap fills with are -1, so RemoveRemap cuts them off, also
// where M is wider than the count or isn't an integer.
//
//////////////////////////////////////////////////////////////////////////
template<class ARRAY>
void TestArrayTemplatePrimitiveRemap(void)
{
	ARRAY	cArray;

	cArray.Init();
	cArray.AddRemap(0, 5);
	cArray.AddRemap(3, 9);
	AssertSize(4, cArray.NumElements());
	AssertTrue(cArray.GetValue(0) == 5);
	AssertTrue(cArray.GetValue(1) == -1);
	AssertTrue(cArray.GetValue(2) == -1);
	AssertTrue(cArray.GetValue(3) == 9);

	cArray.RemoveRemap(3);
	AssertSize(1, cArray.NumElements());
	cArray.RemoveRemap(0);
	AssertSize(0, cArray.NumElements());
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayTemplatePrimitive(void)
{
	CArrayChar		aChars;
	CArrayLargeChar	aLargeChars;
	CArrayFloat32	aFloats;
	CArrayFloat64	aDoubles;
	CArrayInt64		aLongs;
	size				iIndex;

	BeginTests();

	aChars.Init();
	aChars.Add('A');
	AssertChar('A', aChars.GetValue(0));
	aChars.Kill();

	aLargeChars.Init();
	aLargeChars.AddList(0, 'C', 'A', 'B', 0);
	AssertSize(3, aLargeChars.NumElements());
	aLargeChars.QuickSort();
	AssertChar('A', aLargeChars.GetValue(0));
	AssertChar('C', aLargeChars.GetValue(2));
	AssertSize(1, aLargeChars.Find('B'));
	AssertTrue(aLargeChars.Find('Z') == ARRAY_LARGE_ELEMENT_NOT_FOUND);
	aLargeChars.GrowToAtLeastNumElements(70000, true, 0);
	aLargeChars.SetValue(69999, 'Z');
	AssertLSize(70000, aLargeChars.NumElements());
	AssertLSize(69999, aLargeChars.Find('Z'));
	aLargeChars.Kill();

	aFloats.Init();
	aFloats.InsertAt(5.1f, 0);
	AssertFloat(5.1f, aFloats.GetValue(0), 2);
	AssertSize(1, aFloats.AllocatedElements());
	AssertSize(1, aFloats.ChunkSize());
	AssertSize(1, aFloats.NumElements());
	aFloats.Kill();

	aDoubles.Init();
	aDoubles.Add(0.0);
	aDoubles.Add(0.1);
	aDoubles.Add(0.2);
	aDoubles.Add(0.3);
	aDoubles.Add(0.4);
	AssertTrue(aDoubles.IsSorted());
	aDoubles.InsertAt(0.5, 2);
	AssertFalse(aDoubles.IsSorted());
	aDoubles.Kill();

	aLongs.Init();
	aLongs.AddList(0LL, 4LL, 0x3122345482773411LL, 2LL, 1LL, 0LL);
	iIndex = aLongs.Find(0x3122345482773411LL);
	AssertSize(1, iIndex);
	aLongs.Kill();

	TestArrayTemplatePrimitiveAddBlock();
	TestArrayTemplatePrimitiveRemap<CArrayInt64>();
	TestArrayTemplatePrimitiveRemap<CArrayFloat32>();

	TestStatistics();
}

