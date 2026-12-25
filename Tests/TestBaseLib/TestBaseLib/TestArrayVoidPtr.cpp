#include "BaseLib/ArrayIntAndPointer.h"
#include "BaseLib/ArrayVoidPtr.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayVoidPtrGet(void)
{
	CArrayVoidPtr	cArray;
	int				iValue;
	int*			pi;

	iValue = 55;

	cArray.Init();
	cArray.Add(&iValue);

	pi = NULL;
	cArray.Get(0, (void**)&pi);
	AssertInt(55, *pi);

	pi = (int*)cArray.GetPtr(0);
	AssertInt(55, *pi);

	cArray.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayVoidPtrFind(void)
{
	CArrayVoidPtr	cArray;
	int				aiValue[5];
	int				iMissing;

	iMissing = 11;
	aiValue[0] = 55;
	aiValue[1] = 66;
	aiValue[2] = 77;
	aiValue[3] = 88;
	aiValue[4] = 99;

	cArray.Init();
	cArray.Add(&aiValue[4]);
	cArray.Add(&aiValue[3]);
	cArray.Add(&aiValue[2]);
	cArray.Add(&aiValue[1]);
	cArray.Add(&aiValue[0]);

	AssertInt(55, *((int*)cArray.GetPtr(4)));
	AssertSize(4, cArray.Find(&aiValue[0]));
	AssertSize(0, cArray.Find(&aiValue[4]));
	AssertSize(2, cArray.Find(&aiValue[2]));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cArray.Find(&iMissing));

	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Remove takes the pointer Add was given, and only looks at the pointer.
//
//////////////////////////////////////////////////////////////////////////
void TestArrayIntAndPointerRemove(void)
{
	CArrayIntAndPointer		cArray;
	int						ai[3];

	cArray.Init();
	cArray.Add(&ai[0], 10);
	cArray.Add(&ai[1], 11);
	cArray.Add(&ai[2], 12);
	cArray.Add(NULL, 13);

	cArray.Remove(&ai[1]);
	AssertSize(3, cArray.NumElements());
	AssertPointer(&ai[0], cArray.GetPtr(0));
	AssertPointer(&ai[2], cArray.GetPtr(1));
	AssertTrue(cArray.GetType(1) == 12);

	cArray.Remove(&ai[1]);
	AssertSize(3, cArray.NumElements());
	cArray.Remove(NULL);
	AssertSize(2, cArray.NumElements());
	cArray.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestArrayVoidPtr(void)
{
	BeginTests();
	TestArrayIntAndPointerRemove();

	TestArrayVoidPtrGet();
	TestArrayVoidPtrFind();

	TestStatistics();
}

