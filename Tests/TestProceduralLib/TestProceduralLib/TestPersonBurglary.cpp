#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "PersonTestWorld.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define BURGLE_TRIES		200
#define BURGLE_THIEF		4
#define BURGLE_LOOKOUT		5
#define BURGLE_VICTIM		0		//Who lives with 1, 2 and 3.
#define BURGLE_AWAY			40		//Where they are meanwhile.
#define BURGLE_WATCH		0		//These go in a pocket and under an arm,
#define BURGLE_ARMFUL		1
#define BURGLE_VAN			2		//and this needs a van.
#define BURGLE_CASH			90


//////////////////////////////////////////////////////////////////////////
//
// 4 is crooked and 5 is with them, and everybody's out at the home of 0.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakeBurgledWorld(uint32 uiSeed, SCrime* psCrime, uint16 uiWith)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sAway;
	uint16					uiWho;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 11 * 60);
	pWorld->GetPerson(BURGLE_THIEF)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	pWorld->GetHouseholdOf(BURGLE_VICTIM)->uiAtHome = BURGLE_CASH;
	pWorld->GetHouseholdOf(BURGLE_VICTIM)->iMoney = 1000;
	sAway.Init(BURGLE_AWAY, 0);
	for (uiWho = 0; uiWho <= 3; uiWho++)
	{
		pWorld->SetPlace(uiWho, sAway);
	}
	psCrime->Init(CRM_Burglary);
	psCrime->uiWho = BURGLE_THIEF;
	psCrime->uiWith = uiWith;
	psCrime->uiAgainst = BURGLE_VICTIM;
	psCrime->uiWhat = pWorld->GetHouseholdOf(BURGLE_VICTIM)->uiDwelling;
	psCrime->sPlace = pWorld->GetCreature(BURGLE_VICTIM)->sHome;
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// Until there's nothing more to it.
//
//////////////////////////////////////////////////////////////////////////
static void PassBurglary(CPersonTestWorld* pcWorld)
{
	int32	iMinute;

	for (iMinute = 0; (iMinute < 200) && (pcWorld->GetCrimes()->Num() > 0); iMinute++)
	{
		pcWorld->NextMinute();
		pcWorld->TakeTurn(BURGLE_THIEF);
		pcWorld->TakeTurn(BURGLE_LOOKOUT);
	}
	AssertInt(0, (int)pcWorld->GetCrimes()->Num());
}


//////////////////////////////////////////////////////////////////////////
//
// What can be carried goes, with the cash that was there, half of which is for whoever looked out.  Nobody knows until one of them's home.
//
//////////////////////////////////////////////////////////////////////////
static void TestTakenFromAHome(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint32					uiThings;
	uint32					uiSeed;
	uint32					uiWatch;
	uint32					uiArmful;
	uint32					uiVan;
	int32					iMoney;
	int32					iThief;
	int32					iLookout;
	int32					iTraced;

	iTraced = 0;
	for (uiSeed = 1; uiSeed <= BURGLE_TRIES; uiSeed++)
	{
		pWorld = MakeBurgledWorld(uiSeed, &sCrime, BURGLE_LOOKOUT);
		uiThings = pWorld->GetHouseholdOf(BURGLE_VICTIM)->uiThings;
		uiWatch = pWorld->GetItems()->AddHeld(PIT_Valuable, BURGLE_WATCH, uiThings);
		uiArmful = pWorld->GetItems()->AddHeld(PIT_Valuable, BURGLE_ARMFUL, uiThings);
		uiVan = pWorld->GetItems()->AddHeld(PIT_Valuable, BURGLE_VAN, uiThings);
		iThief = pWorld->GetHouseholdOf(BURGLE_THIEF)->iMoney;
		iLookout = pWorld->GetHouseholdOf(BURGLE_LOOKOUT)->iMoney;
		iMoney = pWorld->GetHouseholdOf(BURGLE_VICTIM)->iMoney + iThief + iLookout;

		pWorld->GetCrimes()->Begin(&sCrime);
		AssertTrue(BeginAbout(&pWorld, BURGLE_THIEF, PTA_Burgle, BURGLE_VICTIM));
		AssertTrue(BeginAbout(&pWorld, BURGLE_LOOKOUT, PTA_LookOut, BURGLE_THIEF));
		PassBurglary(&pWorld);

		AssertInt(0, pWorld->GetHouseholdOf(BURGLE_VICTIM)->uiAtHome);
		AssertInt(1000 - BURGLE_CASH, pWorld->GetHouseholdOf(BURGLE_VICTIM)->iMoney);
		AssertInt(iThief + BURGLE_CASH / 2, pWorld->GetHouseholdOf(BURGLE_THIEF)->iMoney);
		AssertInt(iLookout + BURGLE_CASH / 2, pWorld->GetHouseholdOf(BURGLE_LOOKOUT)->iMoney);
		AssertInt(iMoney, pWorld->GetHouseholdOf(BURGLE_VICTIM)->iMoney + pWorld->GetHouseholdOf(BURGLE_THIEF)->iMoney + pWorld->GetHouseholdOf(BURGLE_LOOKOUT)->iMoney);
		AssertInt((int)uiThings, (int)pWorld->GetItems()->GetWhose(uiVan));
		AssertTrue((pWorld->GetStealing()->Find(uiWatch) != NULL) && (pWorld->GetStealing()->Find(uiArmful) != NULL));
		AssertTrue(pWorld->GetStealing()->Find(uiVan) == NULL);
		AssertInt(BURGLE_THIEF, pWorld->GetStealing()->Find(uiWatch)->uiBy);
		AssertInt(BURGLE_VICTIM, pWorld->GetStealing()->Find(uiWatch)->uiFrom);

		AssertInt(0, pWorld->GetCases()->Num());
		AssertInt(0, pWorld->muiMadeSafe);
		AssertFalse(pWorld->GetCrimes()->FeelsUnsafe(BURGLE_VICTIM));
		AssertTrue(pWorld->GetCrimes()->IsRobbedLately(BURGLE_VICTIM));

		//The other of the two comes home to it.
		pWorld->SetPlace(1, pWorld->GetCreature(1)->sHome);
		pWorld->GetCrimes()->Pass();
		pWorld->GetCrimes()->Pass();
		AssertInt(1, pWorld->muiMadeSafe);
		AssertTrue(pWorld->GetCrimes()->FeelsUnsafe(BURGLE_VICTIM) && pWorld->GetCrimes()->FeelsUnsafe(1));
		AssertFalse(pWorld->GetCrimes()->IsRobbedLately(2));
		if (pWorld->GetCases()->Num() > 0)
		{
			iTraced++;
			AssertInt(CK_Burglary, pWorld->GetCases()->Get(0)->uiKind);
			AssertInt(BURGLE_THIEF, pWorld->GetCases()->Get(0)->uiWho);
			AssertInt(1, pWorld->GetCases()->Get(0)->uiTells);
		}
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(BURGLE_TRIES), " burglaries nobody heard, what was missing said who it was in ", IntToString(iTraced), NULL);
	AssertTrue((iTraced > BURGLE_TRIES / 8) && (iTraced < BURGLE_TRIES / 2));
}


//////////////////////////////////////////////////////////////////////////
//
// Not even a baby who's asleep.
//
//////////////////////////////////////////////////////////////////////////
static void TestNobodyIsIn(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint16					uiWho;

	for (uiWho = 0; uiWho <= 3; uiWho++)
	{
		pWorld = MakeBurgledWorld(3, &sCrime, BEHAVIOUR_NONE);
		AssertTrue(pWorld->GetBurglaries()->IsEverybodyOut(pWorld->GetPerson(BURGLE_VICTIM)->uiHousehold));
		pWorld->SetPlace(uiWho, pWorld->GetCreature(uiWho)->sHome);
		AssertFalse(pWorld->GetBurglaries()->OpenUp(&sCrime));
		AssertInt(CRS_Away, sCrime.uiState);
		AssertInt(0, (int)pWorld->GetCrimes()->NumRobbed());
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A neighbour hears a door being forced, whether or not it gives, and doesn't hear one that's opened.
//
//////////////////////////////////////////////////////////////////////////
static void TestHeard(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint8					uiHow;
	bool					bForced;

	for (uiHow = WI_None; uiHow <= WI_Forced; uiHow++)
	{
		pWorld = MakeBurgledWorld(3, &sCrime, BEHAVIOUR_NONE);
		pWorld->muiWayIn = uiHow;
		pWorld->muiHears = BURGLE_LOOKOUT;
		AssertBool(uiHow != WI_None, pWorld->GetBurglaries()->OpenUp(&sCrime));
		bForced = (uiHow == WI_None) || (uiHow == WI_Forced);
		AssertInt(bForced ? 1 : 0, pWorld->GetCases()->Num());
		if (bForced)
		{
			AssertInt(BURGLE_LOOKOUT, pWorld->GetCases()->Get(0)->uiTells);
			AssertInt(BURGLE_VICTIM, pWorld->GetCases()->Get(0)->uiAgainst);
		}
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They run for it when somebody comes home, and it's known who it was if there was nobody to warn them.
//
//////////////////////////////////////////////////////////////////////////
static void TestWalkedInOn(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	SCrime*					psCrime;
	int32					i;

	for (i = 0; i < 2; i++)
	{
		pWorld = MakeBurgledWorld(3, &sCrime, (uint16)((i == 0) ? BEHAVIOUR_NONE : BURGLE_LOOKOUT));
		pWorld->GetCrimes()->Begin(&sCrime);		//Whoever looks out has to know of it.
		psCrime = pWorld->GetCrimes()->Get(0);
		if (i != 0)
		{
			pWorld->SetPlace(BURGLE_LOOKOUT, psCrime->sPlace);
			AssertTrue(BeginAbout(&pWorld, BURGLE_LOOKOUT, PTA_LookOut, BURGLE_THIEF));
			pWorld->GetSteps()->Get(BURGLE_LOOKOUT)->uiStep = 1;
		}
		AssertTrue(pWorld->GetBurglaries()->OpenUp(psCrime));
		AssertFalse(pWorld->GetBurglaries()->IsWalkedInOn(psCrime));
		pWorld->SetPlace(BURGLE_THIEF, psCrime->sPlace);
		pWorld->SetPlace(BURGLE_VICTIM, psCrime->sPlace);
		AssertTrue(pWorld->GetBurglaries()->IsWalkedInOn(psCrime));
		AssertInt(CRS_Away, psCrime->uiState);
		AssertInt((i == 0) ? 1 : 0, pWorld->GetCases()->Num());
		AssertFalse(pWorld->GetBurglaries()->IsWalkedInOn(psCrime));
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From a shop that's shut it's what's on the shelf, and there's nobody whom it's against.
//
//////////////////////////////////////////////////////////////////////////
static void TestTakenFromAShop(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint32					uiWatch;

	pWorld = MakeBurgledWorld(3, &sCrime, BEHAVIOUR_NONE);
	pWorld->muiShelf = pWorld->GetItems()->AddHolder(sCrime.sPlace, 9, 8);
	uiWatch = pWorld->GetItems()->AddHeld(PIT_Valuable, BURGLE_WATCH, pWorld->muiShelf);
	sCrime.uiAgainst = BEHAVIOUR_NONE;
	sCrime.uiWhat = 7;
	pWorld->muiWayIn = WI_Forced;
	pWorld->muiHears = BURGLE_LOOKOUT;
	AssertTrue(pWorld->GetBurglaries()->OpenUp(&sCrime));
	AssertInt(1, pWorld->GetCases()->Num());
	AssertInt(BEHAVIOUR_NONE, pWorld->GetCases()->Get(0)->uiAgainst);
	AssertTrue(pWorld->GetBurglaries()->Ransack(&sCrime));
	AssertInt(IW_Carried, pWorld->GetItems()->GetWhere(uiWatch));
	AssertInt(7, pWorld->GetStealing()->Find(uiWatch)->uiShop);
	AssertInt(1, pWorld->muiMadeSafe);
	AssertInt(0, (int)pWorld->GetCrimes()->NumRobbed());
	AssertFalse(pWorld->GetBurglaries()->Ransack(&sCrime));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonBurglary(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestTakenFromAHome();
	TestNobodyIsIn();
	TestHeard();
	TestWalkedInOn();
	TestTakenFromAShop();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
