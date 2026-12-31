#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "PersonTestWorld.h"
#include "TestLib/Assert.h"


#define PICK_TRIES			300
#define PICK_ALONG			10		//Where in the street it is.
#define PICK_POCKET			100		//What's in it.
#define PICK_CASH_MOST		60
#define PICK_THIEF			4
#define PICK_FROM			0
#define PICK_WITNESS		5
#define PICK_KNIFE			(TEST_PIPE + 1)
#define PICK_PISTOL			(TEST_PIPE + 2)
#define PICK_FOUND_BY		(4 * 60)	//Minutes by which anybody has noticed.
#define PICK_DAYS			4000


//////////////////////////////////////////////////////////////////////////
//
// PICK_THIEF is crooked, and PICK_FROM is honest and out in the street, with a watch and two weapons.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakePickWorld(uint32 uiSeed)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sStreet;
	uint16					uiHousehold;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 9 * 60);
	pWorld->GetPerson(PICK_THIEF)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	pWorld->GetPerson(PICK_FROM)->uiScales = SetScaleSide(0, PSC_Honest, SS_First);
	sStreet.Init(PICK_ALONG, 0);
	pWorld->SetPlace(PICK_FROM, sStreet);
	pWorld->SetPlace(PICK_THIEF, sStreet);
	pWorld->GetHouseholds()->SetPocket(PICK_FROM, PICK_POCKET);
	uiHousehold = pWorld->GetPerson(PICK_FROM)->uiHousehold;
	AssertTrue(pWorld->GetBelongings()->Add(uiHousehold, PICK_KNIFE, PICK_FROM));
	AssertTrue(pWorld->GetBelongings()->Add(uiHousehold, TEST_WATCH, PICK_FROM));
	AssertTrue(pWorld->GetBelongings()->Add(uiHousehold, PICK_PISTOL, PICK_FROM));
	return pWorld;
}


/** They walk up to whoever it is, and it's done or left. **/
static void PickOnFoot(CPersonTestWorld* pcWorld, uint16 uiFrom)
{
	SCrime	sCrime;

	sCrime.Init(CRM_PickPocket);
	sCrime.uiWho = PICK_THIEF;
	sCrime.uiAgainst = uiFrom;
	pcWorld->GetCrimes()->Begin(&sCrime);
	AssertTrue(BeginAbout(pcWorld, PICK_THIEF, PTA_PickPocket, uiFrom));
	pcWorld->NextMinute();
	pcWorld->GetSteps()->TakeTurn(pcWorld, PICK_THIEF);
}


/** The same by somebody who's there already. **/
static void PickThere(CPersonTestWorld* pcWorld)
{
	SCrime	sCrime;

	sCrime.Init(CRM_PickPocket);
	sCrime.uiWho = PICK_THIEF;
	sCrime.uiAgainst = PICK_FROM;
	sCrime.uiState = CRS_At;
	pcWorld->GetCrimes()->PickInPassing(&sCrime);
}


/** The first of a kind that somebody's household has, or ITEM_NONE. **/
static uint32 FindOfKind(CPersonTestWorld* pcWorld, uint16 uiWho, uint8 uiThing)
{
	CItemStore*	pcItems;
	uint32		uiItem;

	pcItems = pcWorld->GetItems();
	if (pcWorld->GetHouseholdOf(uiWho)->uiThings == ITEM_NONE)
	{
		return ITEM_NONE;
	}
	for (uiItem = pcItems->GetFirstHeld(pcWorld->GetHouseholdOf(uiWho)->uiThings); (uiItem != ITEM_NONE) && (pcItems->GetState(uiItem) != uiThing); uiItem = pcItems->GetNext(uiItem))
	{
	}
	return uiItem;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the cash or the watch, and never a weapon.  All of the money's still somewhere.  One in five notices, and only then does whoever
// had it run and does anybody feel unsafe.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhatIsTaken(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiSeed;
	uint32					uiWatch;
	int32					iBoth;
	int32					iCash;
	int32					iTookCash;
	int32					iTookWatch;
	int32					iNoticed;
	bool					bNoticed;

	iTookCash = 0;
	iTookWatch = 0;
	iNoticed = 0;
	for (uiSeed = 1; uiSeed <= PICK_TRIES; uiSeed++)
	{
		pWorld = MakePickWorld(uiSeed);
		uiWatch = FindOfKind(&pWorld, PICK_FROM, TEST_WATCH);
		iBoth = pWorld->GetHouseholdOf(PICK_FROM)->iMoney + pWorld->GetHouseholdOf(PICK_THIEF)->iMoney;
		PickOnFoot(&pWorld, PICK_FROM);

		iCash = PICK_POCKET - pWorld->GetHouseholds()->GetPocket(PICK_FROM);
		AssertInt(iBoth, pWorld->GetHouseholdOf(PICK_FROM)->iMoney + pWorld->GetHouseholdOf(PICK_THIEF)->iMoney);
		AssertTrue((iCash >= 0) && (iCash <= PICK_CASH_MOST));
		AssertTrue(FindOfKind(&pWorld, PICK_FROM, PICK_KNIFE) != ITEM_NONE);
		AssertTrue(FindOfKind(&pWorld, PICK_FROM, PICK_PISTOL) != ITEM_NONE);
		AssertInt(PICK_FROM, pWorld->GetItems()->GetOwner(uiWatch));
		AssertTrue(pWorld->GetItems()->GetFirstCarried(PICK_THIEF) == ITEM_NONE);
		AssertBool(iCash == 0, FindOfKind(&pWorld, PICK_THIEF, TEST_WATCH) == uiWatch);		//One or the other.
		AssertBool(iCash == 0, pWorld->GetStealing()->Find(uiWatch) != NULL);
		iTookCash += (iCash > 0) ? 1 : 0;
		iTookWatch += (iCash == 0) ? 1 : 0;

		bNoticed = pWorld->GetCases()->Num() == 1;
		iNoticed += bNoticed ? 1 : 0;
		AssertInt(bNoticed ? (int)CTA_Leave : (int)PTA_PickPocket, pWorld->GetTaskOf(PICK_THIEF));
		AssertBool(bNoticed, pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM));
		AssertBool(bNoticed, pWorld->GetTies()->GetFeeling(PICK_FROM, PICK_THIEF) < 0);
		AssertTrue(pWorld->GetCrimes()->IsRobbedLately(PICK_FROM));
		AssertFalse(pWorld->GetCrimes()->MayBeRobbed(PICK_FROM));
		AssertTrue(PassUntilDone(&pWorld, PICK_THIEF, 100));
		pWorld->NextMinute();
		AssertInt(0, (int)pWorld->GetCrimes()->Num());
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(PICK_TRIES), " pockets, ", IntToString(iTookCash), " lost cash and ", IntToString(iTookWatch), " a watch, and ", IntToString(iNoticed), " noticed", NULL);
	AssertInt(PICK_TRIES, iTookCash + iTookWatch);
	AssertTrue((iTookWatch > PICK_TRIES / 5) && (iTookWatch < PICK_TRIES * 2 / 5));
	AssertTrue((iNoticed > PICK_TRIES / 8) && (iNoticed < PICK_TRIES * 3 / 10));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever noticed nothing finds out in some hours, feels unsafe from then on and tells the police, who seldom find who it was.  Until then
// nobody knows of it.
//
//////////////////////////////////////////////////////////////////////////
static void TestFoundOutLater(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SWant					sWant;
	uint32					uiSeed;
	uint16					uiTook;
	int32					iLater;
	int32					iTraced;

	iLater = 0;
	iTraced = 0;
	for (uiSeed = 1; uiSeed <= PICK_TRIES; uiSeed++)
	{
		pWorld = MakePickWorld(uiSeed);
		PickThere(&pWorld);
		if (pWorld->GetCases()->Num() == 1)
		{
			ORoot()->RemoveAll();
			continue;
		}
		iLater++;
		for (uiTook = 0; (uiTook <= PICK_FOUND_BY) && !pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM); uiTook++)
		{
			AssertInt(0, pWorld->GetCases()->Num());
			pWorld->NextMinute();
		}
		AssertTrue((uiTook >= 20) && (uiTook <= PICK_FOUND_BY));
		AssertInt(1, pWorld->GetCases()->Num());
		AssertInt(CK_Theft, pWorld->GetCases()->Get(0)->uiKind);
		AssertInt(PICK_FROM, pWorld->GetCases()->Get(0)->uiTells);
		AssertTrue(pWorld->GetCases()->Get(0)->uiUnseen != 0);
		AssertInt(0, pWorld->GetTies()->GetFeeling(PICK_FROM, PICK_THIEF));		//They don't know who it was,
		sWant.Init();
		pWorld->GetCases()->FindWant(PICK_FROM, &sWant);
		AssertInt(PTA_TellPolice, sWant.uiTask);
		AssertInt(BEHAVIOUR_NONE, sWant.sReason.uiWho);							//and don't say.
		pWorld->GetCases()->Tell(PICK_FROM);
		AssertTrue(pWorld->GetCases()->Num() <= 1);
		if (pWorld->GetCases()->Num() == 1)
		{
			iTraced++;
			AssertInt(CS_Told, pWorld->GetCases()->Get(0)->uiState);
			AssertInt(PICK_THIEF, pWorld->GetCases()->Get(0)->uiWho);
		}
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(iLater), " who found out later, the police found who it was for ", IntToString(iTraced), NULL);
	AssertTrue(iLater > PICK_TRIES / 2);
	AssertTrue((iTraced > 0) && (iTraced < iLater / 8));
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then somebody else sees it and tells of who it was.  Whoever was robbed still finds out later, and has nothing to add.
//
//////////////////////////////////////////////////////////////////////////
static void TestSeenByAnother(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiSeed;
	uint16					ui;
	int32					iSeen;
	int32					iNotNoticed;

	iSeen = 0;
	iNotNoticed = 0;
	for (uiSeed = 1; uiSeed <= PICK_TRIES; uiSeed++)
	{
		pWorld = MakePickWorld(uiSeed);
		pWorld->muiWitness = PICK_WITNESS;
		pWorld->GetPerson(PICK_WITNESS)->uiScales = SetScaleSide(0, PSC_Honest, SS_First);
		PickThere(&pWorld);
		iNotNoticed += pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM) ? 0 : 1;
		if ((pWorld->GetCases()->Num() == 1) && (pWorld->GetCases()->Get(0)->uiTells == PICK_WITNESS))
		{
			iSeen++;
			AssertFalse(pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM));
			AssertInt(0, pWorld->GetCases()->Get(0)->uiUnseen);
			AssertInt(0, pWorld->GetTies()->GetFeeling(PICK_FROM, PICK_THIEF));
			for (ui = 0; ui <= PICK_FOUND_BY; ui++)
			{
				AssertTrue(pWorld->GetCases()->Num() <= 1);
				AssertTrue((pWorld->GetCases()->Num() == 0) || (pWorld->GetCases()->Get(0)->uiTells == PICK_WITNESS));
				pWorld->NextMinute();
			}
			AssertTrue(pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM));
		}
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(iNotNoticed), " who noticed nothing, somebody else saw it for ", IntToString(iSeen), NULL);
	AssertTrue((iSeen > 0) && (iSeen < iNotNoticed / 7));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody else who's crooked says nothing of what they see, so whoever was robbed has it to tell when they find out.
//
//////////////////////////////////////////////////////////////////////////
static void TestSeenNotTold(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiSeed;

	for (uiSeed = 1; uiSeed <= PICK_TRIES; uiSeed++)
	{
		pWorld = MakePickWorld(uiSeed);
		pWorld->muiWitness = PICK_WITNESS;
		pWorld->GetPerson(PICK_WITNESS)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
		PickThere(&pWorld);
		AssertTrue(pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM) || (pWorld->GetCrimes()->GetRobbed(0)->uiBy == PICK_THIEF));
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not of a child, nor of somebody who's got home.  Nobody who's crooked themselves goes to the police, and nobody finds out in their sleep.
// If whoever had it has died by then there's nobody to be after.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoIsLeftBe(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sStreet;
	uint32					uiSeed;
	uint16					ui;
	int32					iTheirs;

	pWorld = MakePickWorld(3);
	sStreet.Init(PICK_ALONG, 0);
	pWorld->SetPlace(2, sStreet);
	pWorld->GetHouseholds()->SetPocket(2, PICK_POCKET);
	iTheirs = pWorld->GetHouseholdOf(PICK_FROM)->iMoney;
	PickOnFoot(&pWorld, 2);
	AssertInt(PICK_POCKET, pWorld->GetHouseholds()->GetPocket(2));
	AssertInt(iTheirs, pWorld->GetHouseholdOf(PICK_FROM)->iMoney);
	AssertInt(0, (int)pWorld->GetCrimes()->NumRobbed());

	pWorld->SetPlace(PICK_FROM, pWorld->GetCreature(PICK_FROM)->sHome);
	pWorld->GetSteps()->Get(PICK_THIEF)->Init();
	pWorld->GetCrimes()->Forget(PICK_THIEF);
	PickOnFoot(&pWorld, PICK_FROM);
	AssertInt(iTheirs, pWorld->GetHouseholdOf(PICK_FROM)->iMoney);
	AssertInt(0, (int)pWorld->GetCrimes()->NumRobbed());
	ORoot()->RemoveAll();

	for (uiSeed = 1; uiSeed <= 40; uiSeed++)
	{
		pWorld = MakePickWorld(uiSeed);
		PickThere(&pWorld);
		AssertInt(1, (int)pWorld->GetCrimes()->NumRobbed());
		if (pWorld->GetCrimes()->GetRobbed(0)->uiNotices != 0)
		{
			AssertInt(PICK_THIEF, pWorld->GetCrimes()->GetRobbed(0)->uiBy);
			pWorld->GetCrimes()->Forget(PICK_THIEF);
			AssertInt(BEHAVIOUR_NONE, pWorld->GetCrimes()->GetRobbed(0)->uiBy);
			pWorld->GetCrimes()->GetRobbed(0)->uiBy = PICK_THIEF;

			pWorld->GetPerson(PICK_FROM)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
			pWorld->SetPlace(PICK_FROM, pWorld->GetCreature(PICK_FROM)->sHome);
			AssertTrue(BeginTask(&pWorld, PICK_FROM, CTA_Doze, ITEM_NONE));
			AssertTrue(pWorld->IsAsleep(PICK_FROM));
			for (ui = 0; ui <= PICK_FOUND_BY; ui++)
			{
				pWorld->NextMinute();
			}
			AssertFalse(pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM));
			pWorld->GetSteps()->Get(PICK_FROM)->Init();
			pWorld->NextMinute();
			AssertTrue(pWorld->GetCrimes()->FeelsUnsafe(PICK_FROM));
			AssertInt(0, pWorld->GetCases()->Num());
		}
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A fine the first time, hours in a cell the second and then prison, as for what's taken from a shop.
//
//////////////////////////////////////////////////////////////////////////
static void TestPickingSentences(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCase					sCase;

	pWorld = MakePickWorld(3);
	pWorld->mbPrison = true;
	memset(&sCase, 0, sizeof(SCase));
	sCase.uiWho = PICK_THIEF;
	sCase.uiAgainst = PICK_FROM;
	sCase.uiKind = CK_Theft;
	AssertFalse(pWorld->GetCrimes()->Sentence(&sCase));
	AssertTrue(pWorld->GetCrimes()->Sentence(&sCase));
	AssertInt(0, sCase.uiDays);
	AssertTrue(pWorld->GetCrimes()->Sentence(&sCase));
	AssertTrue((sCase.uiDays >= 2) && (sCase.uiDays <= 4));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A gang has 40 of every 100 of the cash.
//
//////////////////////////////////////////////////////////////////////////
static void TestGangsPart(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiSeed;
	uint8					uiGang;
	int32					iTheirs;
	int32					iCash;
	int32					iShared;

	iShared = 0;
	for (uiSeed = 1; uiSeed <= 40; uiSeed++)
	{
		pWorld = MakePickWorld(uiSeed);
		uiGang = pWorld->GetGangs()->Add(GK_Free, 1, 10, 7);
		AssertTrue(pWorld->GetGangs()->Join(PICK_THIEF, uiGang));
		pWorld->GetGangs()->Get(uiGang)->iMoney = 0;
		iTheirs = pWorld->GetHouseholdOf(PICK_THIEF)->iMoney;
		PickThere(&pWorld);
		iCash = PICK_POCKET - pWorld->GetHouseholds()->GetPocket(PICK_FROM);
		AssertInt(iCash * 40 / 100, pWorld->GetGangs()->Get(uiGang)->iMoney);
		AssertInt(iTheirs + iCash - iCash * 40 / 100, pWorld->GetHouseholdOf(PICK_THIEF)->iMoney);
		iShared += (iCash > 0) ? 1 : 0;
		ORoot()->RemoveAll();
	}
	AssertTrue(iShared > 10);
}


//////////////////////////////////////////////////////////////////////////
//
// As many as there should be for how many live there, hardly any of them at night.
//
//////////////////////////////////////////////////////////////////////////
static void TestPickingDrawn(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiDay;
	uint16					uiMinute;
	int32					iDrawn;
	int32					iAtNight;

	pWorld = MakePickWorld(3);
	iDrawn = 0;
	iAtNight = 0;
	for (uiDay = 0; uiDay < PICK_DAYS; uiDay++)
	{
		for (uiMinute = 0; uiMinute < MINUTES_IN_DAY; uiMinute++)
		{
			pWorld->SetTime(uiDay, uiMinute);
			if (pWorld->GetCrimes()->IsDue(CRM_PickPocket))
			{
				iDrawn++;
				iAtNight += (uiMinute < 4 * 60) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iDrawn), " pockets were drawn for ", IntToString(TEST_PEOPLE), " people in ", IntToString(PICK_DAYS), " days", NULL);
	AssertTrue((iDrawn > PICK_DAYS * TEST_PEOPLE * 25 / 10000 * 6 / 10) && (iDrawn < PICK_DAYS * TEST_PEOPLE * 25 / 10000 * 14 / 10));
	AssertInt(0, iAtNight);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonPickPockets(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestWhatIsTaken();
	TestFoundOutLater();
	TestSeenByAnother();
	TestSeenNotTold();
	TestWhoIsLeftBe();
	TestPickingSentences();
	TestGangsPart();
	TestPickingDrawn();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
