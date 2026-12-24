#include "BaseLib/CircularMemoryList.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The size given is the block's, as Init's is: the list's own header is taken off it.
//
//////////////////////////////////////////////////////////////////////////
void TestCircularMemoryListRemapSize(void)
{
	CCircularMemoryList		cList;
	void*					pvFirst;
	void*					pvSecond;

	pvFirst = malloc(200);
	pvSecond = malloc(400);
	cList.Init(pvFirst, 200);
	AssertLSize(200 - sizeof(SCircularMemoryList), cList.GetCacheSize());
	cList.Remap(pvSecond, 400);
	AssertLSize(400 - sizeof(SCircularMemoryList), cList.GetCacheSize());
	cList.Remap(pvSecond, 300);
	AssertLSize(300 - sizeof(SCircularMemoryList), cList.GetCacheSize());
	cList.Kill();
	free(pvFirst);
	free(pvSecond);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCircularMemoryList(void)
{
	BeginTests();

	//TestCircularMemoryListPush();
	TestCircularMemoryListRemapSize();

	TestStatistics();
}

