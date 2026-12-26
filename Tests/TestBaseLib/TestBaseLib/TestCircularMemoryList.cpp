#include <string.h>
#include "BaseLib/CircularMemoryList.h"
#include "BaseLib/Chars.h"
#include "BaseLib/Logger.h"
#include "TestLib/Assert.h"


//A list whose ends a test can ask about.
class CTestCircularMemoryList : public CCircularMemoryList
{
public:
	void	AssertNoBlock(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestCircularMemoryList::AssertNoBlock(void)
{
	SLogConfig	sLogConfig;

	AssertTrue(IsEmpty());
	AssertTrue(IsFirst(NULL));
	AssertTrue(IsLast(NULL));
	AssertLSize(0, RemainingAfterTail());
	AssertNull(OneAllocation());
	AssertNull(GetFirst());
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(ValidateEnds());
	gcLogger.SetConfig(&sLogConfig);
}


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
// A list with no block is an empty one.
//
//////////////////////////////////////////////////////////////////////////
void TestCircularMemoryListNoBlock(void)
{
	CTestCircularMemoryList		cList;
	SCircularMemoryList			sBlock;

	//Too small a block for the list's header, and no block.
	cList.Init(&sBlock, sizeof(SCircularMemoryList) - 1);
	cList.AssertNoBlock();
	cList.Kill();
	//noinspection KillPaths: a killed list is an empty one, which is what is tested.
	cList.AssertNoBlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The line the cache's dumps have for an element: its length, address and links, and the bytes after its descriptor.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryCacheDescriptorPrint(void)
{
	struct
	{
		SMemoryCacheDescriptor	sDescriptor;
		char					acData[8];
	} sElement;
	SMemoryCacheDescriptor*		psDescriptor;
	CChars						szExpected;
	CChars						sz;

	psDescriptor = &sElement.sDescriptor;
	psDescriptor->SetSize(5);
	psDescriptor->SetNext((SMemoryCacheDescriptor*)(ptr)0x12);
	psDescriptor->SetPrev((SMemoryCacheDescriptor*)(ptr)0x34);
	memcpy(sElement.acData, "Hello...", 8);

	szExpected.Init("(Ln:00000005 Da:");
	szExpected.AppendHexHiLo(&psDescriptor, 4);
	szExpected.Append(" Nx:00000012 Pv:00000034) Hello\n");
	sz.Init();
	psDescriptor->Print(&sz, sizeof(SMemoryCacheDescriptor));
	AssertString(szExpected.Text(), sz.Text());
	sz.Kill();
	szExpected.Kill();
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
	TestCircularMemoryListNoBlock();
	TestMemoryCacheDescriptorPrint();

	TestStatistics();
}

