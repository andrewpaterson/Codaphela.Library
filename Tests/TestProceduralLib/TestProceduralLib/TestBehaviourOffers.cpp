#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/BehaviourOffers.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"


#define TEST_TAKERS		12
#define TEST_AREAS		4


static uint32 AddTestOffer(COfferTable* pcOffers, uint16 uiTask, uint16 uiArea, uint8 uiQueueMost)
{
	SOffer	sOffer;
	SPlace	sPlace;

	sPlace.Init(uiTask, uiArea);
	sOffer.Init(uiTask, uiArea, sPlace, 0, 40);
	sOffer.uiQueueMost = uiQueueMost;
	return pcOffers->Add(&sOffer);
}


//////////////////////////////////////////////////////////////////////////
//
// One bathroom: whoever takes it has it until they've done or been too long.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourOffersHolding(void)
{
	Ptr<COfferTable>	pOffers;
	uint32				uiBath;

	pOffers = OPMalloc<COfferTable>(TEST_TAKERS, TEST_AREAS);
	ORoot()->Add(pOffers);
	uiBath = AddTestOffer(&pOffers, 1, 0, 0);

	AssertTrue(pOffers->CanTake(uiBath, 2, 100));
	AssertTrue(pOffers->Take(uiBath, 2, 100, 10));
	AssertTrue(pOffers->CanTake(uiBath, 2, 101));
	AssertFalse(pOffers->CanTake(uiBath, 3, 101));
	AssertFalse(pOffers->Take(uiBath, 3, 101, 10));
	AssertTrue(pOffers->IsHeldBy(uiBath, 2, 109));
	AssertFalse(pOffers->IsHeldBy(uiBath, 3, 109));

	AssertTrue(pOffers->Keep(uiBath, 2, 109, 20));
	AssertTrue(pOffers->IsHeldBy(uiBath, 2, 128));
	pOffers->Leave(uiBath, 3, 128);  //It wasn't theirs.
	AssertTrue(pOffers->IsHeldBy(uiBath, 2, 128));
	pOffers->Leave(uiBath, 2, 128);
	AssertFalse(pOffers->IsHeldBy(uiBath, 2, 128));
	AssertTrue(pOffers->Take(uiBath, 3, 128, 10));

	//Too long in coming.
	AssertFalse(pOffers->CanTake(uiBath, 4, 137));
	AssertFalse(pOffers->Keep(uiBath, 3, 138, 10));
	AssertTrue(pOffers->CanTake(uiBath, 4, 138));

	//Over the end of what 16 bits count.
	AssertTrue(pOffers->Take(uiBath, 4, 65530U, 10));
	AssertTrue(pOffers->IsHeldBy(uiBath, 4, 65535U));
	AssertTrue(pOffers->IsHeldBy(uiBath, 4, 3));
	AssertFalse(pOffers->IsHeldBy(uiBath, 4, 4));
	ORoot()->Remove(pOffers);
}


//////////////////////////////////////////////////////////////////////////
//
// A lift with room for three to wait.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourOffersQueueing(void)
{
	Ptr<COfferTable>	pOffers;
	uint32				uiLift;

	pOffers = OPMalloc<COfferTable>(TEST_TAKERS, TEST_AREAS);
	ORoot()->Add(pOffers);
	uiLift = AddTestOffer(&pOffers, 1, 0, 3);

	AssertTrue(pOffers->Take(uiLift, 1, 0, 20));
	AssertTrue(pOffers->Take(uiLift, 5, 1, 20));
	AssertTrue(pOffers->Take(uiLift, 3, 1, 20));
	AssertTrue(pOffers->Take(uiLift, 4, 2, 20));
	AssertFalse(pOffers->Take(uiLift, 6, 2, 20));
	AssertTrue(pOffers->Take(uiLift, 3, 2, 20));  //Already waiting: they keep their place.
	AssertInt(0, pOffers->GetPlaceInQueue(uiLift, 1));
	AssertInt(1, pOffers->GetPlaceInQueue(uiLift, 5));
	AssertInt(2, pOffers->GetPlaceInQueue(uiLift, 3));
	AssertInt(3, pOffers->GetPlaceInQueue(uiLift, 4));
	AssertInt(3, pOffers->Get(uiLift)->uiQueued);

	//One gives up and those behind move on.
	pOffers->Leave(uiLift, 3, 3);
	AssertInt(2, pOffers->GetPlaceInQueue(uiLift, 4));
	AssertTrue(pOffers->Take(uiLift, 6, 3, 20));
	AssertInt(3, pOffers->GetPlaceInQueue(uiLift, 6));

	//The next has it as soon as it's free, though they've only so long to step up.
	pOffers->Leave(uiLift, 1, 4);
	AssertTrue(pOffers->IsHeldBy(uiLift, 5, 4));
	AssertFalse(pOffers->IsHeldBy(uiLift, 5, 4 + OFFER_GRACE));
	AssertTrue(pOffers->IsHeldBy(uiLift, 4, 4 + OFFER_GRACE));
	AssertTrue(pOffers->Take(uiLift, 4, 10, 20));
	AssertInt(1, pOffers->GetPlaceInQueue(uiLift, 6));

	pOffers->Leave(uiLift, 4, 20);
	pOffers->Leave(uiLift, 6, 20);
	AssertInt(BEHAVIOUR_NONE, pOffers->Get(uiLift)->uiHeldBy);
	AssertInt(0, pOffers->Get(uiLift)->uiQueued);

	//Whoever waits for one that's taken away waits no longer.
	AssertTrue(pOffers->Take(uiLift, 1, 30, 20));
	AssertTrue(pOffers->Take(uiLift, 5, 30, 20));
	AssertTrue(pOffers->Take(uiLift, 3, 30, 20));
	pOffers->Remove(uiLift);
	AssertInt(0, pOffers->GetPlaceInQueue(uiLift, 5));
	AssertFalse(pOffers->IsHeldBy(uiLift, 1, 30));
	ORoot()->Remove(pOffers);
}


//////////////////////////////////////////////////////////////////////////
//
// A fridge offers a meal while there's one in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourOffersFromHolder(void)
{
	Ptr<COfferTable>	pOffers;
	Ptr<CItemStore>		pItems;
	SPlace				sPlace;
	uint32				uiFridge;
	uint32				uiMeal;
	uint32				uiEat;

	pOffers = OPMalloc<COfferTable>(TEST_TAKERS, TEST_AREAS);
	pItems = OPMalloc<CItemStore>(TEST_TAKERS, 2, 4);
	ORoot()->Add(pOffers);
	ORoot()->Add(pItems);
	sPlace.Init(1, 1);
	uiFridge = pItems->AddHolder(sPlace, 0, 4);
	uiEat = AddTestOffer(&pOffers, 1, 0, 0);
	AssertTrue(pOffers->IsOn(uiEat, &pItems));

	pOffers->Get(uiEat)->uiHolder = uiFridge;
	pOffers->Get(uiEat)->uiItemKind = 2;
	AssertFalse(pOffers->IsOn(uiEat, &pItems));
	pItems->AddHeld(1, 0, uiFridge);
	AssertFalse(pOffers->IsOn(uiEat, &pItems));
	uiMeal = pItems->AddHeld(2, 0, uiFridge);
	AssertTrue(pOffers->IsOn(uiEat, &pItems));
	pOffers->Get(uiEat)->uiFlags = OFFER_SHUT;
	AssertFalse(pOffers->IsOn(uiEat, &pItems));
	pOffers->Get(uiEat)->uiFlags = 0;
	pItems->PickUp(uiMeal, 0);
	AssertFalse(pOffers->IsOn(uiEat, &pItems));
	ORoot()->Remove(pItems);
	ORoot()->Remove(pOffers);
}


//////////////////////////////////////////////////////////////////////////
//
// Each area's are a list in order, before saving and after.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourOffersAreas(void)
{
	Ptr<COfferTable>	pOffers;
	uint32				auiOffers[6];
	int					i;

	pOffers = OPNMalloc<COfferTable>(BEHAVIOUR_FILE_NAME, TEST_TAKERS, TEST_AREAS);
	ORoot()->Add(pOffers);
	for (i = 0; i < 6; i++)
	{
		auiOffers[i] = AddTestOffer(&pOffers, (uint16)i, (uint16)(i % 2), 4);
	}
	AssertTrue(pOffers->GetFirst(0) == auiOffers[0]);
	AssertTrue(pOffers->GetNext(auiOffers[0]) == auiOffers[2]);
	AssertTrue(pOffers->GetNext(auiOffers[4]) == ITEM_NONE);
	AssertTrue(pOffers->GetFirst(1) == auiOffers[1]);
	AssertTrue(pOffers->GetFirst(2) == ITEM_NONE);

	pOffers->Remove(auiOffers[2]);
	AssertTrue(pOffers->GetNext(auiOffers[0]) == auiOffers[4]);
	AssertTrue(AddTestOffer(&pOffers, 9, 1, 4) == auiOffers[2]);
	AssertTrue(pOffers->GetNext(auiOffers[1]) == auiOffers[2]);
	AssertTrue(pOffers->GetNext(auiOffers[2]) == auiOffers[3]);
	pOffers->Remove(auiOffers[5]);

	pOffers->Take(auiOffers[3], 7, 50, 30);
	pOffers->Take(auiOffers[3], 8, 50, 30);
	pOffers->Take(auiOffers[3], 6, 50, 30);
	WriteBehaviourFile(pOffers);
	pOffers = NULL;
	RestartObjects();

	gcObjects.AddConstructor<COfferTable>();
	pOffers = ReadBehaviourFile();
	AssertTrue(pOffers->GetFirst(0) == auiOffers[0]);
	AssertTrue(pOffers->GetNext(auiOffers[0]) == auiOffers[4]);
	AssertTrue(pOffers->GetNext(auiOffers[1]) == auiOffers[2]);
	AssertTrue(pOffers->GetNext(auiOffers[2]) == auiOffers[3]);
	AssertTrue(pOffers->GetNext(auiOffers[3]) == ITEM_NONE);
	AssertTrue(pOffers->IsHeldBy(auiOffers[3], 7, 79));
	AssertInt(1, pOffers->GetPlaceInQueue(auiOffers[3], 8));
	AssertInt(2, pOffers->GetPlaceInQueue(auiOffers[3], 6));
	AssertTrue(AddTestOffer(&pOffers, 9, 3, 4) == auiOffers[5]);
}


void TestBehaviourOffers(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestBehaviourOffersHolding();
	TestBehaviourOffersQueueing();
	TestBehaviourOffersFromHolder();
	TestBehaviourOffersAreas();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

