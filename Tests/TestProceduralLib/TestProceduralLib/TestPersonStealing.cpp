#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "PersonTestWorld.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define STEAL_TRIES			200
#define STEAL_ALONG			20		//Where the shop is.
#define STEAL_THIEF			4
#define STEAL_KEEPER		0
#define STEAL_SHOP			7		//The town's number for it.
#define STEAL_WATCH			0		//What's on its shelf: this goes under a coat,
#define STEAL_TELEVISION	2		//and this doesn't.
#define STEAL_SHELF			9		//A kind of holder that nothing else here is.
#define STEAL_THINGS		40
#define STEAL_KEPT_DAYS		5		//By when somebody sells what they don't keep,
#define STEAL_FETCHES		40		//and what a watch fetches.


//What came of them.
struct SStealSeen
{
	int32	iTaken;
	int32	iChased;
	int32	iTakenBack;
	int32	iTold;		//The police will hear of it.
};


//////////////////////////////////////////////////////////////////////////
//
// 4 is crooked, and 0 minds the shop.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakeShopWorld(uint32 uiSeed, bool bShelf)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sShop;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 15 * 60);
	pWorld->GetPerson(STEAL_THIEF)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	pWorld->GetPerson(STEAL_KEEPER)->uiScales = SetScaleSide(0, PSC_Honest, SS_First);
	sShop.Init(STEAL_ALONG, 0);
	pWorld->SetPlace(STEAL_KEEPER, sShop);
	if (bShelf)
	{
		pWorld->muiShelf = pWorld->GetItems()->AddHolder(sShop, STEAL_SHELF, 8);
	}
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void BeginStealing(CPersonTestWorld* pcWorld)
{
	SCrime	sCrime;

	sCrime.Init(CRM_ShopTheft);
	sCrime.uiWho = STEAL_THIEF;
	sCrime.uiAgainst = STEAL_KEEPER;
	sCrime.uiWhat = STEAL_SHOP;
	sCrime.sPlace.Init(STEAL_ALONG, 0);
	pcWorld->BeginCrime(&sCrime);
	AssertTrue(BeginAbout(pcWorld, STEAL_THIEF, PTA_ShopTheft, BEHAVIOUR_NONE));
}


//////////////////////////////////////////////////////////////////////////
//
// Until there's nothing more to it.  Whoever minds the shop stays there until they run after them.  Whether they did.
//
//////////////////////////////////////////////////////////////////////////
static bool PassStealing(CPersonTestWorld* pcWorld)
{
	int32	iMinute;
	bool	bChased;

	bChased = false;
	for (iMinute = 0; (iMinute < 200) && (pcWorld->NumCrimes() > 0); iMinute++)
	{
		pcWorld->NextMinute();
		pcWorld->TakeTurn(STEAL_THIEF);
		if (pcWorld->IsRunAfter(STEAL_THIEF))
		{
			bChased = true;
			AssertInt(PTA_RunAfter, pcWorld->GetTaskOf(STEAL_KEEPER));
			pcWorld->TakeTurn(STEAL_KEEPER);
		}
	}
	AssertInt(0, (int)pcWorld->NumCrimes());
	return bChased;
}


//////////////////////////////////////////////////////////////////////////
//
// Something small goes from the shelf to the thief's home, and is known to be stolen.  It's back on the shelf if they were caught with it.
//
//////////////////////////////////////////////////////////////////////////
static void TestFromAShop(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SStealSeen				sSeen;
	uint32					uiSeed;
	uint32					uiWatch;
	uint32					uiTelevision;
	bool					bChased;
	bool					bBack;

	memset(&sSeen, 0, sizeof(SStealSeen));
	for (uiSeed = 1; uiSeed <= STEAL_TRIES; uiSeed++)
	{
		pWorld = MakeShopWorld(uiSeed, true);
		uiTelevision = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_TELEVISION, pWorld->muiShelf);
		uiWatch = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, pWorld->muiShelf);
		BeginStealing(&pWorld);
		bChased = PassStealing(&pWorld);

		AssertInt((int)pWorld->muiShelf, (int)pWorld->GetItems()->GetWhose(uiTelevision));
		AssertTrue(pWorld->GetItems()->IsItem(uiWatch));
		bBack = (pWorld->GetItems()->GetWhere(uiWatch) == IW_Held) && (pWorld->GetItems()->GetWhose(uiWatch) == pWorld->muiShelf);
		AssertTrue(bChased || !bBack);
		sSeen.iTaken += bBack ? 0 : 1;
		sSeen.iTakenBack += bBack ? 1 : 0;
		sSeen.iChased += bChased ? 1 : 0;
		sSeen.iTold += (pWorld->GetCases()->Num() > 0) ? 1 : 0;
		if (bBack)
		{
			AssertTrue(pWorld->FindStolen(uiWatch) == NULL);
			AssertInt(THD_Owned, pWorld->GetBelongings()->GetHeldHow(uiWatch));
		}
		else
		{
			AssertTrue(pWorld->FindStolen(uiWatch) != NULL);
			AssertInt(STEAL_SHOP, pWorld->FindStolen(uiWatch)->uiShop);
			AssertInt(STEAL_THIEF, pWorld->FindStolen(uiWatch)->uiBy);
			AssertInt(THD_Stolen, pWorld->GetBelongings()->GetHeldHow(uiWatch));
			AssertInt((int)pWorld->GetHouseholdOf(STEAL_THIEF)->uiThings, (int)pWorld->GetItems()->GetWhose(uiWatch));
		}
		if (pWorld->GetCases()->Num() > 0)
		{
			AssertInt(CK_ShopTheft, pWorld->GetCases()->Get(0)->uiKind);
			AssertInt(STEAL_THIEF, pWorld->GetCases()->Get(0)->uiWho);
			AssertInt(STEAL_KEEPER, pWorld->GetCases()->Get(0)->uiTells);
		}
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(STEAL_TRIES), " in a shop, ", IntToString(sSeen.iChased), " were run after, ", IntToString(sSeen.iTakenBack), " of them caught, and the police will hear of ", IntToString(sSeen.iTold), NULL);
	AssertTrue((sSeen.iChased > STEAL_TRIES / 4) && (sSeen.iChased < STEAL_TRIES * 2 / 3));
	AssertTrue((sSeen.iTakenBack > sSeen.iChased / 5) && (sSeen.iTakenBack < sSeen.iChased));
	AssertTrue((sSeen.iTold > sSeen.iChased / 3) && (sSeen.iTold < sSeen.iChased));
}


//////////////////////////////////////////////////////////////////////////
//
// Where there's only food it's something to eat, and nothing comes of it with nobody there or nothing that's small.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhatIsTaken(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;

	pWorld = MakeShopWorld(3, false);
	sCrime.Init(CRM_ShopTheft);
	sCrime.uiWho = STEAL_THIEF;
	sCrime.uiAgainst = STEAL_KEEPER;
	sCrime.uiWhat = STEAL_SHOP;
	AssertTrue(pWorld->TakeUnpaid(&sCrime));
	AssertTrue(pWorld->GetItems()->FindCarried(STEAL_THIEF, PIT_Bag) != ITEM_NONE);
	AssertInt(0, (int)pWorld->NumStolen());
	ORoot()->RemoveAll();

	pWorld = MakeShopWorld(3, true);
	pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_TELEVISION, pWorld->muiShelf);
	AssertFalse(pWorld->TakeUnpaid(&sCrime));
	pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, pWorld->muiShelf);
	sCrime.uiAgainst = BEHAVIOUR_NONE;
	AssertFalse(pWorld->TakeUnpaid(&sCrime));
	AssertInt(0, (int)pWorld->NumStolen());
	AssertInt(0, pWorld->GetCases()->Num());
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The police find all that somebody still has.  What was a shop's is back on its shelf, and nobody else's is touched.
//
//////////////////////////////////////////////////////////////////////////
static void TestFoundByThePolice(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiThings;
	uint32					uiStolen;
	uint32					uiOwn;
	uint32					uiOthers;

	pWorld = MakeShopWorld(3, true);
	uiThings = pWorld->GetHouseholdOf(STEAL_THIEF)->uiThings;
	uiStolen = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, uiThings);
	uiOwn = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, uiThings);
	uiOthers = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, uiThings);
	pWorld->AddStolen(uiStolen, STEAL_THIEF, BEHAVIOUR_NONE, STEAL_SHOP);
	pWorld->AddStolen(uiOthers, STEAL_KEEPER, BEHAVIOUR_NONE, STEAL_SHOP);
	pWorld->GiveBackStolen(STEAL_THIEF, false);
	AssertInt((int)pWorld->muiShelf, (int)pWorld->GetItems()->GetWhose(uiStolen));
	AssertInt((int)uiThings, (int)pWorld->GetItems()->GetWhose(uiOwn));
	AssertInt((int)uiThings, (int)pWorld->GetItems()->GetWhose(uiOthers));
	AssertInt(1, (int)pWorld->NumStolen());

	//Whoever takes it from a thief is who has it, and it's still whose it was.
	pWorld->AddStolen(uiOthers, STEAL_THIEF, STEAL_KEEPER, BEHAVIOUR_NONE);
	AssertInt(1, (int)pWorld->NumStolen());
	AssertInt(STEAL_THIEF, pWorld->FindStolen(uiOthers)->uiBy);
	AssertInt(STEAL_SHOP, pWorld->FindStolen(uiOthers)->uiShop);

	//Somebody new has their number, and didn't steal it.
	pWorld->ForgetStolen(STEAL_THIEF);
	AssertInt(BEHAVIOUR_NONE, pWorld->FindStolen(uiOthers)->uiBy);
	pWorld->GetItems()->Remove(uiOthers);
	pWorld->PassStolen();
	AssertInt(0, (int)pWorld->NumStolen());
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Some of it they keep, and the rest is sold after some days.  The police have it back from the shop as long as nobody's bought it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSold(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiThings;
	uint32					uiWatch;
	uint32					uiOffer;
	int32					iMoney;
	int32					iSold;
	int32					i;

	pWorld = MakeShopWorld(3, true);
	uiThings = pWorld->GetHouseholdOf(STEAL_THIEF)->uiThings;
	uiOffer = pWorld->AddOffer(PTA_Pawn, TEST_STREET, STEAL_ALONG, NEED_NONE, 0);
	iSold = 0;
	for (i = 0; i < STEAL_THINGS; i++)
	{
		uiWatch = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, uiThings);
		pWorld->AddStolen(uiWatch, STEAL_THIEF, STEAL_KEEPER, BEHAVIOUR_NONE);
		AssertFalse(pWorld->IsToSell(pWorld->FindStolen(uiWatch)));
		pWorld->FindStolen(uiWatch)->uiDay = (uint16)(pWorld->GetDay() - STEAL_KEPT_DAYS - i);
		if (!pWorld->IsToSell(pWorld->FindStolen(uiWatch)))
		{
			pWorld->GetItems()->Remove(uiWatch);
			continue;
		}
		iSold++;
		AssertInt((int)uiWatch, (int)pWorld->FindLoot(STEAL_THIEF));
		iMoney = pWorld->GetHouseholdOf(STEAL_THIEF)->iMoney;
		AssertTrue(BeginTask(&pWorld, STEAL_THIEF, PTA_SellStolen, uiOffer));
		AssertTrue(PassUntilDone(&pWorld, STEAL_THIEF, 300));
		AssertInt(iMoney + STEAL_FETCHES, pWorld->GetHouseholdOf(STEAL_THIEF)->iMoney);
		AssertInt((int)pWorld->muiShelf, (int)pWorld->GetItems()->GetWhose(uiWatch));
		AssertTrue(pWorld->IsForSale(uiWatch) && (pWorld->FindStolen(uiWatch) != NULL));

		if ((iSold & 1) == 0)
		{
			pWorld->DropStolen(uiWatch);		//Somebody's bought it.
			pWorld->GetItems()->Remove(uiWatch);
			continue;
		}
		pWorld->GiveBackStolen(STEAL_THIEF, false);
		AssertTrue(pWorld->FindStolen(uiWatch) == NULL);
		if (pWorld->GetItems()->IsItem(uiWatch))
		{
			AssertFalse(pWorld->IsForSale(uiWatch));
			pWorld->GetItems()->Remove(uiWatch);
		}
	}
	AssertTrue((iSold > STEAL_THINGS / 2) && (iSold < STEAL_THINGS));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// After long enough nobody knows, and it's whoever stole it's.
//
//////////////////////////////////////////////////////////////////////////
static void TestForgotten(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiWatch;

	pWorld = MakeShopWorld(3, false);
	uiWatch = pWorld->GetItems()->AddHeld(PIT_Valuable, STEAL_WATCH, pWorld->GetHouseholdOf(STEAL_THIEF)->uiThings);
	pWorld->GetItems()->SetOwner(uiWatch, STEAL_KEEPER);
	pWorld->AddStolen(uiWatch, STEAL_THIEF, STEAL_KEEPER, BEHAVIOUR_NONE);
	pWorld->PassStolen();
	AssertInt(STEAL_KEEPER, pWorld->GetItems()->GetOwner(uiWatch));
	AssertInt(THD_Stolen, pWorld->GetBelongings()->GetHeldHow(uiWatch));
	pWorld->FindStolen(uiWatch)->uiDay = (uint16)(pWorld->GetDay() - 60);
	pWorld->PassStolen();
	AssertInt(STEAL_THIEF, pWorld->GetItems()->GetOwner(uiWatch));
	AssertInt(THD_Owned, pWorld->GetBelongings()->GetHeldHow(uiWatch));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A fine the first time, some hours in a cell the next, and then days in prison.
//
//////////////////////////////////////////////////////////////////////////
static void TestShopSentences(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCase					sCase;

	pWorld = MakeShopWorld(3, false);
	pWorld->mbPrison = true;
	memset(&sCase, 0, sizeof(SCase));
	sCase.uiWho = STEAL_THIEF;
	sCase.uiAgainst = STEAL_KEEPER;
	sCase.uiKind = CK_ShopTheft;
	AssertFalse(pWorld->Sentence(&sCase));
	AssertTrue(pWorld->Sentence(&sCase));
	AssertInt(0, sCase.uiDays);
	AssertTrue(pWorld->Sentence(&sCase));
	AssertTrue((sCase.uiDays >= 2) && (sCase.uiDays <= 4));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonStealing(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestFromAShop();
	TestWhatIsTaken();
	TestFoundByThePolice();
	TestSold();
	TestForgotten();
	TestShopSentences();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
