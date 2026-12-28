#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/StdRandom.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/BehaviourItems.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"


#define TEST_CARRIERS		20
#define TEST_CARRY_MOST		3
#define TEST_HOLDERS		12
#define TEST_PLACES			30


enum ETestItem
{
	TI_None,
	TI_Meal,
	TI_Shirt,
	TI_Plate,
	TI_Num,
};


static SPlace TestBehaviourItemsPlace(uint32 ui)
{
	SPlace	sPlace;

	sPlace.Init((uint16)(ui * 7), (uint16)(ui % 5));
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// Every item is found where it says it is, in no other list, and in the
// order of the items' numbers.
//
//////////////////////////////////////////////////////////////////////////
static void AssertItemsInPlace(CItemStore* pcItems)
{
	uint32	uiFound;
	uint32	uiItem;
	uint32	uiLast;
	uint32	ui;
	int		iWrong;
	uint8	uiHeld;

	uiFound = 0;
	iWrong = 0;
	for (ui = 0; ui < pcItems->NumHolders(); ui++)
	{
		uiHeld = 0;
		uiLast = 0;
		for (uiItem = pcItems->GetFirstHeld(ui); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
		{
			iWrong += (pcItems->GetWhere(uiItem) != IW_Held) || (pcItems->GetWhose(uiItem) != ui) || !pcItems->IsItem(uiItem) || (uiItem + 1 <= uiLast);
			uiLast = uiItem + 1;
			uiHeld++;
			uiFound++;
		}
		iWrong += (pcItems->GetHolder(ui)->uiItems != uiHeld) || (uiHeld > pcItems->GetHolder(ui)->uiRoom);
	}
	for (ui = 0; ui < TEST_CARRIERS; ui++)
	{
		for (uiItem = pcItems->GetFirstCarried((uint16)ui); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
		{
			iWrong += (pcItems->GetWhere(uiItem) != IW_Carried) || (pcItems->GetWhose(uiItem) != ui);
			uiFound++;
		}
		iWrong += pcItems->NumCarried((uint16)ui) > TEST_CARRY_MOST;
	}
	for (ui = 0; ui < TEST_PLACES; ui++)
	{
		for (uiItem = pcItems->GetFirstLying(TestBehaviourItemsPlace(ui)); uiItem != ITEM_NONE; uiItem = pcItems->GetNext(uiItem))
		{
			iWrong += pcItems->GetWhere(uiItem) != IW_Lying;
			uiFound += pcItems->GetPlace(uiItem).Is(TestBehaviourItemsPlace(ui));
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(uiFound == pcItems->NumItems());
	for (uiItem = 0; uiItem < pcItems->GetItemsEnd(); uiItem++)
	{
		uiFound -= pcItems->IsItem(uiItem) ? 1 : 0;
	}
	AssertTrue(uiFound == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A meal from the fridge to the table by hand.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourItemsMoving(void)
{
	Ptr<CItemStore>	pItems;
	SPlace			sKitchen;
	SPlace			sTable;
	uint32			uiFridge;
	uint32			uiMeal;
	uint32			uiPlate;

	AssertSize(8, sizeof(SItem));
	pItems = OPMalloc<CItemStore>(TEST_CARRIERS, TEST_CARRY_MOST, 1);  //All places share a list.
	ORoot()->Add(pItems);
	sKitchen.Init(4, 1);
	sTable.Init(5, 1);
	uiFridge = pItems->AddHolder(sKitchen, 3, 2);
	AssertInt(3, pItems->GetHolder(uiFridge)->uiKind);

	uiMeal = pItems->AddHeld(TI_Meal, 5, uiFridge);
	uiPlate = pItems->AddLying(TI_Plate, 0, sTable);
	AssertTrue(pItems->NumItems() == 2);
	AssertInt(IW_Held, pItems->GetWhere(uiMeal));
	AssertTrue(pItems->GetPlace(uiMeal).Is(sKitchen));
	AssertTrue(pItems->GetWhose(uiMeal) == uiFridge);
	AssertInt(5, pItems->GetState(uiMeal));
	AssertTrue(pItems->FindHeld(uiFridge, TI_Meal) == uiMeal);
	AssertTrue(pItems->FindHeld(uiFridge, TI_Shirt) == ITEM_NONE);

	AssertTrue(pItems->PickUp(uiMeal, 7));
	pItems->SetState(uiMeal, 6);
	AssertInt(ITEM_NO_OWNER, pItems->GetOwner(uiMeal));
	pItems->SetOwner(uiMeal, 3);			//Whose it is stays, whoever has it.
	AssertInt(3, pItems->GetOwner(uiMeal));
	AssertTrue(pItems->GetFirstHeld(uiFridge) == ITEM_NONE);
	AssertInt(0, pItems->GetHolder(uiFridge)->uiItems);
	AssertTrue(pItems->FindCarried(7, TI_Meal) == uiMeal);
	AssertTrue(pItems->FindCarried(8, TI_Meal) == ITEM_NONE);
	AssertInt(IW_Carried, pItems->GetWhere(uiMeal));
	AssertInt(6, pItems->GetState(uiMeal));
	AssertInt(TI_Meal, pItems->GetKind(uiMeal));

	AssertTrue(pItems->PutDown(uiMeal, sTable));
	AssertInt(0, pItems->NumCarried(7));
	AssertTrue(pItems->GetFirstLying(sKitchen) == ITEM_NONE);
	AssertTrue(pItems->GetFirstLying(sTable) == uiMeal);
	AssertTrue(pItems->FindLying(sTable, TI_Plate) == uiPlate);
	AssertTrue(pItems->FindLying(sKitchen, TI_Plate) == ITEM_NONE);
	AssertInt(6, pItems->GetState(uiMeal));

	pItems->Remove(uiMeal);
	AssertFalse(pItems->IsItem(uiMeal));
	AssertTrue(pItems->GetFirstLying(sTable) == uiPlate);
	AssertTrue(pItems->NumItems() == 1);
	AssertTrue(pItems->AddCarried(TI_Shirt, 0, 2) == uiMeal);  //Its number's free for the next.
	AssertFalse(pItems->IsItem(uiPlate + 1));
	ORoot()->Remove(pItems);
}


//////////////////////////////////////////////////////////////////////////
//
// What doesn't fit stays where it was.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourItemsFull(void)
{
	Ptr<CItemStore>	pItems;
	SPlace			sPlace;
	uint32			uiHolder;
	uint32			uiOther;
	uint32			uiLoose;
	uint32			ui;

	pItems = OPMalloc<CItemStore>(TEST_CARRIERS, TEST_CARRY_MOST, 8);
	ORoot()->Add(pItems);
	sPlace.Init(1, 0);
	uiHolder = pItems->AddHolder(sPlace, 0, 2);
	uiOther = pItems->AddHolder(sPlace, 0, 0);
	AssertTrue(pItems->AddHeld(TI_Shirt, 0, uiHolder) != ITEM_NONE);
	AssertTrue(pItems->AddHeld(TI_Shirt, 0, uiHolder) != ITEM_NONE);
	AssertTrue(pItems->AddHeld(TI_Shirt, 0, uiHolder) == ITEM_NONE);
	AssertTrue(pItems->AddHeld(TI_Shirt, 0, uiOther) == ITEM_NONE);
	AssertTrue(pItems->NumItems() == 2);

	uiLoose = pItems->AddLying(TI_Shirt, 1, sPlace);
	AssertFalse(pItems->PutIn(uiLoose, uiHolder));
	AssertInt(IW_Lying, pItems->GetWhere(uiLoose));
	AssertTrue(pItems->GetFirstLying(sPlace) == uiLoose);
	AssertTrue(pItems->PutIn(pItems->GetFirstHeld(uiHolder), uiHolder));  //It's there already.

	for (ui = 0; ui < TEST_CARRY_MOST; ui++)
	{
		AssertTrue(pItems->AddCarried(TI_Plate, 0, 3) != ITEM_NONE);
	}
	AssertTrue(pItems->AddCarried(TI_Plate, 0, 3) == ITEM_NONE);
	AssertFalse(pItems->PickUp(uiLoose, 3));
	AssertTrue(pItems->PickUp(uiLoose, 4));
	pItems->Remove(pItems->GetFirstHeld(uiHolder));
	AssertTrue(pItems->PutIn(uiLoose, uiHolder));
	AssertInt(2, pItems->GetHolder(uiHolder)->uiItems);
	AssertItemsInPlace(&pItems);
	ORoot()->Remove(pItems);
}


//////////////////////////////////////////////////////////////////////////
//
// Moved about at random, every item stays in one place at a time, and the
// lists made on loading are the same as those that were saved.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourItemsOnePlace(void)
{
	Ptr<CItemStore>	pItems;
	CRandom			cRandom;
	uint32			auiFirst[TEST_HOLDERS + TEST_PLACES];
	uint32			uiItem;
	uint32			uiItems;
	int				i;

	pItems = OPNMalloc<CItemStore>(BEHAVIOUR_FILE_NAME, TEST_CARRIERS, TEST_CARRY_MOST, 16);
	ORoot()->Add(pItems);
	cRandom.Init(31);
	for (i = 0; i < TEST_HOLDERS; i++)
	{
		pItems->AddHolder(TestBehaviourItemsPlace((uint32)i), 0, (uint8)(i % 6));
	}
	for (i = 0; i < 100; i++)
	{
		pItems->AddLying((uint8)cRandom.Next(1, TI_Num - 1), 0, TestBehaviourItemsPlace((uint32)cRandom.Next(0, TEST_PLACES - 1)));
	}
	for (i = 0; i < 2000; i++)
	{
		uiItem = (uint32)cRandom.Next(0, 99);
		switch (pItems->IsItem(uiItem) ? cRandom.Next(0, 4) : 5)
		{
		case 0:		pItems->PutDown(uiItem, TestBehaviourItemsPlace((uint32)cRandom.Next(0, TEST_PLACES - 1)));	break;
		case 1:
		case 2:		pItems->PutIn(uiItem, (uint32)cRandom.Next(0, TEST_HOLDERS - 1));	break;
		case 3:		pItems->PickUp(uiItem, (uint16)cRandom.Next(0, TEST_CARRIERS - 1));	break;
		case 4:		pItems->Remove(uiItem);	break;
		default:	AssertTrue(pItems->AddLying(TI_Meal, 9, TestBehaviourItemsPlace((uint32)cRandom.Next(0, TEST_PLACES - 1))) < 100);	break;
		}
		if (i % 200 == 0)
		{
			AssertItemsInPlace(&pItems);
		}
	}
	AssertItemsInPlace(&pItems);
	cRandom.Kill();

	uiItems = pItems->NumItems();
	for (i = 0; i < TEST_HOLDERS + TEST_PLACES; i++)
	{
		auiFirst[i] = (i < TEST_HOLDERS) ? pItems->GetFirstHeld((uint32)i) : pItems->GetFirstLying(TestBehaviourItemsPlace((uint32)(i - TEST_HOLDERS)));
	}
	WriteBehaviourFile(pItems);
	pItems = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CItemStore>();
	pItems = ReadBehaviourFile();
	AssertTrue(pItems->NumItems() == uiItems);
	AssertItemsInPlace(&pItems);
	for (i = 0; i < TEST_HOLDERS + TEST_PLACES; i++)
	{
		AssertTrue(auiFirst[i] == ((i < TEST_HOLDERS) ? pItems->GetFirstHeld((uint32)i) : pItems->GetFirstLying(TestBehaviourItemsPlace((uint32)(i - TEST_HOLDERS)))));
	}
	AssertTrue(pItems->AddLying(TI_Meal, 0, TestBehaviourItemsPlace(3)) != ITEM_NONE);
	AssertItemsInPlace(&pItems);
}


void TestBehaviourItems(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestBehaviourItemsMoving();
	TestBehaviourItemsFull();
	TestBehaviourItemsOnePlace();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

