#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/BehaviourChooser.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "BehaviourTestWorld.h"


#define TEST_CHOICES	300


static const uint8 gauiTestLevels[TEST_WORLD_NEEDS] = { 40, 120, 60 };
static const uint8 gauiTestUrgencies[TEST_WORLD_NEEDS] = { 180, 60, 100 };


//////////////////////////////////////////////////////////////////////////
//
// The task that's chosen, BEHAVIOUR_NONE for none.
//
//////////////////////////////////////////////////////////////////////////
static uint32 ChooseTestOffer(CChooser* pcChooser, CBehaviourWorld* pcWorld, uint16 uiWho, uint32 uiUnderWay)
{
	SWant	sWant;

	pcChooser->Begin(pcWorld, uiWho, gauiTestLevels, gauiTestUrgencies, uiUnderWay);
	pcChooser->LookIn(0);
	pcChooser->LookIn(1);
	if (!pcChooser->Choose(&sWant))
	{
		AssertInt(BEHAVIOUR_NONE, sWant.uiTask);
		return ITEM_NONE;
	}
	AssertInt(BL_Need, sWant.sReason.uiLevel);
	AssertInt(pcWorld->GetOffers()->Get(sWant.uiOffer)->uiTask, sWant.uiTask);
	AssertInt(pcWorld->GetOffers()->Get(sWant.uiOffer)->uiNeed, sWant.sReason.uiWhat);
	AssertInt(gauiTestUrgencies[sWant.sReason.uiWhat], sWant.uiStrength);
	return sWant.uiOffer;
}


//////////////////////////////////////////////////////////////////////////
//
// How often each of the first offers is chosen.
//
//////////////////////////////////////////////////////////////////////////
static void CountTestChoices(CChooser* pcChooser, CBehaviourWorld* pcWorld, uint16* puiCounts, int iOffers)
{
	uint32	uiOffer;
	int		i;

	for (i = 0; i < iOffers; i++)
	{
		puiCounts[i] = 0;
	}
	for (i = 0; i < TEST_CHOICES; i++)
	{
		uiOffer = ChooseTestOffer(pcChooser, pcWorld, 0, ITEM_NONE);
		if (uiOffer < (uint32)iOffers)
		{
			puiCounts[(int)uiOffer]++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What an offer's worth goes up with the need and with what it gives, up to
// what's missing, and down with the distance: more the more urgent it is.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourChooserScore(void)
{
	AssertInt(100, CChooser::Score(200, 0, 128, 0));
	AssertInt(200, CChooser::Score(200, 0, 255, 0));
	AssertInt(50, CChooser::Score(100, 0, 128, 0));
	AssertInt(CChooser::Score(200, 155, 100, 0), CChooser::Score(200, 155, 255, 0));
	AssertInt(0, CChooser::Score(0, 0, 255, 0));

	AssertTrue(CChooser::Score(200, 0, 128, 40) < CChooser::Score(200, 0, 128, 10));
	AssertTrue(CChooser::Score(200, 0, 128, 0) - CChooser::Score(200, 0, 128, 60) > CChooser::Score(100, 0, 128, 0) - CChooser::Score(100, 0, 128, 60));
	AssertTrue(CChooser::Score(200, 0, 128, 60) > CChooser::Score(200, 0, 60, 0));  //A good one an hour off over a poor one here.
	AssertTrue(CChooser::Score(255, 0, 255, 65535U) <= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the best three, at random, but not one that's a good deal worse.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourChooserBest(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CChooser>				pChooser;
	uint16						auiCounts[6];

	pWorld = MakeTestWorld();
	pChooser = OPMalloc<CChooser>();
	ORoot()->Add(pChooser);
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == ITEM_NONE);

	pWorld->AddOffer(TT_EatAtHome, TN_Hunger, 150, 4, 0);
	pWorld->AddOffer(TT_EatOut, TN_Hunger, 170, 12, 0);
	pWorld->AddOffer(TT_EatOut, TN_Hunger, 170, 8, 1);
	pWorld->AddOffer(TT_EatOut, TN_Hunger, 170, 90, 1);
	pWorld->AddOffer(TT_Watch, TN_Fun, 200, 0, 0);
	pWorld->AddOffer(TT_Sleep, TN_Sleep, 255, 0, 0);
	CountTestChoices(&pChooser, &pWorld, auiCounts, 6);
	AssertInt(TEST_CHOICES, auiCounts[0] + auiCounts[1] + auiCounts[2]);
	AssertTrue((auiCounts[0] > 70) && (auiCounts[1] > 70) && (auiCounts[2] > 70));

	//Someone who's a long way off has the nearest as the only one that's near the best.
	pWorld->SetPlace(0, StreetPlace(300));
	pWorld->GetOffers()->Get(1)->sPlace = StreetPlace(290);
	CountTestChoices(&pChooser, &pWorld, auiCounts, 6);
	AssertInt(TEST_CHOICES, auiCounts[1]);

	//One that's liked.
	pWorld->SetPlace(0, StreetPlace(10));
	pWorld->miLiking = 60;
	CountTestChoices(&pChooser, &pWorld, auiCounts, 6);
	AssertInt(0, auiCounts[1] + auiCounts[3]);
	pWorld->miLiking = -200;
	CountTestChoices(&pChooser, &pWorld, auiCounts, 6);
	AssertInt(0, auiCounts[0] + auiCounts[2] + auiCounts[4]);
	AssertTrue(auiCounts[3] > 0);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// What they can't have isn't chosen, and a queue is as good as a distance.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourChooserCan(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CChooser>				pChooser;
	COfferTable*				pcOffers;
	uint32						uiNear;
	uint32						uiFar;

	pWorld = MakeTestWorld();
	pChooser = OPMalloc<CChooser>();
	ORoot()->Add(pChooser);
	pcOffers = pWorld->GetOffers();
	uiNear = pWorld->AddOffer(TT_EatOut, TN_Hunger, 200, 0, 0);
	uiFar = pWorld->AddOffer(TT_EatOut, TN_Hunger, 200, 90, 0);
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiNear);

	pcOffers->Get(uiNear)->uiRole = 1;
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiFar);
	pcOffers->Get(uiNear)->uiRole = 0;
	pcOffers->Get(uiNear)->uiFlags = OFFER_SHUT;
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiFar);
	pcOffers->Get(uiNear)->uiFlags = 0;

	pcOffers->Take(uiNear, 1, 0, 100);
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiFar);
	pcOffers->Get(uiNear)->uiQueueMost = 6;
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiNear);
	pcOffers->Get(uiFar)->sPlace = StreetPlace(20);
	pcOffers->Take(uiNear, 2, 0, 100);
	pcOffers->Take(uiNear, 3, 0, 100);
	pcOffers->Take(uiNear, 4, 0, 100);
	pcOffers->Take(uiNear, 5, 0, 100);
	pcOffers->Take(uiNear, 6, 0, 100);
	pcOffers->Get(uiNear)->uiAmount = 140;
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiFar);

	//Those behind somebody in a queue don't make their wait any longer.
	pcOffers->Get(uiNear)->uiAmount = 28;
	pcOffers->Get(uiFar)->uiAmount = 28;
	pcOffers->Get(uiFar)->sPlace = StreetPlace(16);
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 2, ITEM_NONE) == uiNear);
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 6, ITEM_NONE) == uiFar);

	//What's under way counts for a little more.
	pcOffers->Get(uiNear)->uiHeldBy = BEHAVIOUR_NONE;
	pcOffers->Get(uiNear)->uiAmount = 200;
	pcOffers->Get(uiFar)->sPlace = StreetPlace(4);
	pcOffers->Get(uiFar)->uiAmount = 140;
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, ITEM_NONE) == uiNear);
	pcOffers->Get(uiFar)->uiAmount = 190;
	pWorld->miLiking = -30;
	AssertTrue(ChooseTestOffer(&pChooser, &pWorld, 0, uiFar) == uiFar);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The clock, and chance that goes the same way from a saved world as in the one that was saved, and as if it never had been.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourWorldSaved(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CBehaviourTestWorld>	pUnsaved;
	int16						aiThrows[20];
	uint32						uiDaySeed;
	int							i;

	pWorld = OPNMalloc<CBehaviourTestWorld>(BEHAVIOUR_FILE_NAME);
	ORoot()->Add(pWorld);
	pWorld->SetTime(2, 1438);
	AssertInt(2 * 1440 + 1438, pWorld->GetNow());
	uiDaySeed = pWorld->GetDaySeed(3);
	AssertTrue(uiDaySeed != pWorld->GetDaySeed(4));
	pWorld->NextMinute();
	AssertInt(1439, pWorld->GetMinuteOfDay());
	AssertTrue(uiDaySeed == pWorld->GetDaySeed(3));
	pWorld->NextMinute();
	AssertInt(0, pWorld->GetMinuteOfDay());
	AssertInt(3, pWorld->GetDay());
	AssertInt(3 * 1440, pWorld->GetNow());
	AssertTrue(uiDaySeed != pWorld->GetDaySeed(3));

	pWorld->SetPlace(5, StreetPlace(31));
	pWorld->AddOffer(TT_Watch, TN_Fun, 9, 12, 1);
	uiDaySeed = pWorld->GetDaySeed(3);
	pUnsaved = OPMalloc<CBehaviourTestWorld>();
	for (i = 0; i < 50; i++)
	{
		pWorld->Random(0, 99);
		pUnsaved->Random(0, 99);
	}
	WriteBehaviourFile(pWorld);
	for (i = 0; i < 20; i++)
	{
		aiThrows[i] = pWorld->Random(-1000, 1000);
		AssertInt(aiThrows[i], pUnsaved->Random(-1000, 1000));
	}
	pUnsaved = NULL;
	pWorld = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CBehaviourTestWorld>();
	gcObjects.AddConstructor<CItemStore>();
	gcObjects.AddConstructor<COfferTable>();
	pWorld = ReadBehaviourFile();
	for (i = 0; i < 20; i++)
	{
		AssertInt(aiThrows[i], pWorld->Random(-1000, 1000));
	}
	AssertTrue(uiDaySeed == pWorld->GetDaySeed(3));
	AssertInt(31, pWorld->GetAlong(5));
	AssertInt(3, pWorld->GetDay());
	AssertInt(TEST_WORLD_WHOS, pWorld->NumWhos());
	AssertInt(9, pWorld->GetOffers()->Get(0)->uiAmount);
	AssertTrue(pWorld->GetItems()->NumItems() == 0);
}


void TestBehaviourChooser(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestBehaviourChooserScore();
	TestBehaviourChooserBest();
	TestBehaviourChooserCan();
	TestBehaviourWorldSaved();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

