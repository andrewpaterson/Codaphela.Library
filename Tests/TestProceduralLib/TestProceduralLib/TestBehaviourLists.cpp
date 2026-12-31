#include "TestLib/Assert.h"
#include "ProceduralLib/BehaviourLists.h"


//////////////////////////////////////////////////////////////////////////
//
// A list is in the order of its numbers, however they came.
//
//////////////////////////////////////////////////////////////////////////
static void AssertNumberList(CNumberLists* pcLists, uint32 uiFirst, uint32 uiSecond, uint32 uiThird)
{
	AssertTrue(uiFirst < uiSecond);
	AssertTrue(pcLists->GetNext(uiFirst) == uiSecond);
	AssertTrue(pcLists->GetNext(uiSecond) == uiThird);
	AssertTrue(pcLists->GetNext(uiThird) == ITEM_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourListsOrder(void)
{
	CNumberLists	cLists;
	uint32			uiEven;
	uint32			uiOdd;
	uint32			ui;

	uiEven = ITEM_NONE;
	uiOdd = ITEM_NONE;
	cLists.Init(4);
	AssertFalse(cLists.IsUsed(3));
	for (ui = 4; ui > 0; ui--)
	{
		cLists.Insert(((ui - 1) % 2 == 0) ? &uiEven : &uiOdd, ui - 1);
	}
	AssertTrue(uiEven == 0);
	AssertTrue(cLists.GetNext(0) == 2);
	AssertTrue(uiOdd == 1);

	AssertTrue(cLists.FindFree() == 4);
	AssertTrue(cLists.FindFree() == 4);			//It's free until it's in a list.
	AssertTrue(cLists.GetEnd() == 5);
	cLists.Insert(&uiEven, 4);
	AssertNumberList(&cLists, 0, 2, 4);

	cLists.TakeOut(&uiEven, 0);
	cLists.Insert(&uiOdd, 0);
	AssertTrue(uiEven == 2);
	AssertTrue(uiOdd == 0);
	AssertNumberList(&cLists, 0, 1, 3);
	cLists.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourListsFree(void)
{
	CNumberLists	cLists;
	uint32			uiFirst;
	uint32			ui;

	uiFirst = ITEM_NONE;
	cLists.Init(0);
	AssertFalse(cLists.IsUsed(0));
	for (ui = 0; ui < 5; ui++)
	{
		AssertTrue(cLists.FindFree() == ui);
		cLists.Insert(&uiFirst, ui);
	}
	cLists.Free(&uiFirst, 3);
	cLists.Free(&uiFirst, 1);
	AssertFalse(cLists.IsUsed(1));
	AssertNumberList(&cLists, 0, 2, 4);

	AssertTrue(cLists.FindFree() == 1);			//The lowest there is, and then the next.
	cLists.Insert(&uiFirst, 1);
	AssertNumberList(&cLists, 1, 2, 4);
	AssertTrue(cLists.FindFree() == 3);
	cLists.Insert(&uiFirst, 3);
	AssertTrue(cLists.FindFree() == 5);
	cLists.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestBehaviourLists(void)
{
	BeginTests();

	TestBehaviourListsOrder();
	TestBehaviourListsFree();

	TestStatistics();
}

