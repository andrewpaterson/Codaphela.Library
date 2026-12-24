#include "BaseLib/GlobalMemory.h"
#include "BaseLib/ListCharsMinimal.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListCharsMinimalStuff(void)
{
	CListCharsMinimal*	pcListChars;
	const char*			sz1 = "Hello";
	const char*			sz2 = "3rd";
	const char*			sz3 = "World";
	int					iLen1 = (int)strlen(sz1);
	int					iLen2 = (int)strlen(sz2);
	int					iLen3 = (int)strlen(sz3);
	
	pcListChars = NULL;
	pcListChars = (CListCharsMinimal*)malloc(pcListChars->TotalSize(3, iLen1 + iLen2 + iLen3));

	pcListChars->Init(3, iLen1 + iLen2 + iLen3);
	AssertSize(0, pcListChars->NumElements());

	pcListChars->Add(sz1, iLen1);
	AssertSize(1, pcListChars->NumElements());
	AssertString(sz1, pcListChars->Get(0));

	pcListChars->Add(sz2, iLen2);
	AssertSize(2, pcListChars->NumElements());
	AssertString(sz1, pcListChars->Get(0));
	AssertString(sz2, pcListChars->Get(1));

	pcListChars->Add(sz3, iLen3);
	AssertSize(3, pcListChars->NumElements());
	AssertString(sz1, pcListChars->Get(0));
	AssertString(sz2, pcListChars->Get(1));
	AssertString(sz3, pcListChars->Get(2));

	//A full list adds nothing.
	pcListChars->Add(sz1, iLen1);
	AssertSize(3, pcListChars->NumElements());
	AssertString(sz3, pcListChars->Get(2));

	pcListChars->Kill();
	free(pcListChars);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListTemplateMinimal(void)
{
	CListTemplateMinimal<int32>*	pcList;
	int32							ai1[] = {1, 2, 3};
	int32							ai2[] = {40};
	int32							ai3[] = {500, 600};
	int32*							pi;
	size							uiSize;
	size							uiRowLength;

	//Room for the three elements and four bytes more.
	uiRowLength = sizeof(ai1) + sizeof(ai2) + sizeof(ai3) + 4;
	pcList = (CListTemplateMinimal<int32>*)malloc(CListTemplateMinimal<int32>::TotalSize(3, uiRowLength));
	pcList->Init(3, uiRowLength);
	AssertSize(0, pcList->NumElements());
	AssertSize(3, pcList->AllocatedElements());
	AssertNull(pcList->Get(0));

	pi = pcList->Add(ai1, sizeof(ai1));
	AssertSize(1, pcList->NumElements());
	AssertInt(1, pi[0]);
	AssertInt(3, pi[2]);
	AssertFalse(pi == ai1);

	//An element's size is right before the list is full, and an index past the elements added has none.
	pi = pcList->Get(0, &uiSize);
	AssertInt(1, pi[0]);
	AssertSize(sizeof(ai1), uiSize);
	AssertNull(pcList->Get(1));
	AssertNull(pcList->Get(1, &uiSize));
	AssertSize(0, uiSize);

	pcList->Add(ai2, sizeof(ai2));
	pi = pcList->Get(1, &uiSize);
	AssertSize(sizeof(ai2), uiSize);
	AssertInt(40, pi[0]);
	pcList->Get(0, &uiSize);
	AssertSize(sizeof(ai1), uiSize);

	pcList->Add(ai3, sizeof(ai3));
	AssertSize(3, pcList->NumElements());
	pi = pcList->Get(0, &uiSize);
	AssertSize(sizeof(ai1), uiSize);
	AssertInt(1, pi[0]);
	AssertInt(2, pi[1]);
	AssertInt(3, pi[2]);
	pi = pcList->Get(2, &uiSize);
	AssertSize(sizeof(ai3), uiSize);
	AssertInt(500, pi[0]);
	AssertInt(600, pi[1]);

	//The elements lie one after another.
	AssertPointer(pcList->Get(0) + 3, pcList->Get(1));
	AssertPointer(pcList->Get(1) + 1, pcList->Get(2));

	//A full list adds nothing, though its row has room.
	AssertNull(pcList->Add(ai2, sizeof(ai2)));
	AssertSize(3, pcList->NumElements());

	pcList->Kill();
	AssertSize(0, pcList->NumElements());
	free(pcList);

	//Nor does a list whose row hasn't room for the element.
	pcList = (CListTemplateMinimal<int32>*)malloc(CListTemplateMinimal<int32>::TotalSize(3, 10));
	pcList->Init(3, 10);
	AssertNull(pcList->Add(ai1, sizeof(ai1)));
	AssertNotNull(pcList->Add(ai2, sizeof(ai2)));
	AssertNull(pcList->Add(ai3, sizeof(ai3)));
	AssertSize(1, pcList->NumElements());
	pcList->Kill();
	free(pcList);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestListCharsMinimal(void)
{
	BeginTests();
	MemoryInit();

	TestListCharsMinimalStuff();
	TestListTemplateMinimal();

	MemoryKill();
	TestStatistics();
}

