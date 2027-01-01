#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "PersonTestWorld.h"


#define COUPLES_DAYS		56
#define COUPLES_SEEDS		6
#define COUPLES_SAVED_DAY	20


//////////////////////////////////////////////////////////////////////////
//
// People leave one and join another, and a household's number is used again once nobody's in it.
//
//////////////////////////////////////////////////////////////////////////
static void TestHouseholdMembers(void)
{
	Ptr<CHouseholds>	pHouseholds;
	uint16				ui;

	pHouseholds = OPMalloc<CHouseholds>((uint16)4, (uint16)5);
	ORoot()->Add(pHouseholds);
	pHouseholds->Add(0, 0, 3, 100);
	pHouseholds->Add(1, 3, 2, 50);
	pHouseholds->Get(0)->auiClaimer[PCH_Food] = 1;
	pHouseholds->Get(0)->auiClaimed[PCH_Food] = 500;

	pHouseholds->Leave(0, 1, 400);
	pHouseholds->Join(1, 1);
	AssertInt(2, pHouseholds->Get(0)->uiPeople);
	AssertInt(3, pHouseholds->Get(1)->uiPeople);
	AssertInt(2, pHouseholds->GetNext(0));
	AssertInt(BEHAVIOUR_NONE, pHouseholds->GetNext(2));
	AssertInt(1, pHouseholds->GetMember(1, 2));
	AssertInt(400, pHouseholds->Get(0)->auiClaimed[PCH_Food]);
	AssertInt(0, pHouseholds->Get(0)->auiClaimer[PCH_Food]);

	pHouseholds->Leave(0, 0, 400);
	AssertInt(2, pHouseholds->Get(0)->uiFirst);
	pHouseholds->Leave(0, 2, 400);
	pHouseholds->Close(0);
	AssertInt(BEHAVIOUR_NONE, pHouseholds->GetDwelling(0)->uiHousehold);
	AssertInt(BEHAVIOUR_NONE, pHouseholds->Get(0)->uiDwelling);

	AssertInt(0, pHouseholds->Open(3, 700));
	AssertInt(2, pHouseholds->Open(2, 700));
	pHouseholds->Join(0, 0);
	pHouseholds->Join(2, 2);
	AssertInt(0, pHouseholds->Get(0)->uiFirst);
	AssertInt(3, pHouseholds->Get(0)->uiDwelling);
	AssertInt(0, pHouseholds->GetDwelling(3)->uiHousehold);
	for (ui = 0; ui < PCH_Num; ui++)
	{
		AssertInt(700, pHouseholds->Get(2)->auiClaimed[ui]);
	}
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// 4 and 5, who each live alone.
//
//////////////////////////////////////////////////////////////////////////
static SCouple* MakeTwoCouple(CPersonTestWorld* pcWorld)
{
	pcWorld->GetTies()->Add(4, 5, CTI_Partner, 70, CTR_TimeTogether, 0);
	pcWorld->GetTies()->Add(5, 4, CTI_Partner, 70, CTR_TimeTogether, 0);
	pcWorld->GetCouples()->Add(4, 5, CU_GoingOut);
	return pcWorld->GetCouples()->Find(5);
}


//////////////////////////////////////////////////////////////////////////
//
// They live apart while there's nowhere for two, in the home of whoever has room, or in an empty one that they can pay for.
//
//////////////////////////////////////////////////////////////////////////
static void TestMovingIn(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	int32					iMoney;

	pWorld = MakePersonTestWorld(5);
	AssertFalse(pWorld->GetCouples()->MayBe(4, 5));		//They don't know each other.
	pWorld->GetTies()->Add(4, 5, PTI_Friend, 70, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(5, 4, PTI_Friend, 70, CTR_TimeTogether, 0);
	AssertTrue(pWorld->GetCouples()->MayBe(4, 5));
	AssertFalse(pWorld->GetCouples()->MayBe(4, 0));		//They have somebody.
	pWorld->GetCouples()->LiveTogether(MakeTwoCouple(&pWorld));
	AssertSize(0, pWorld->GetCouples()->NumMoves());
	AssertInt(5, pWorld->GetCouples()->GetPartner(4));
	AssertFalse(pWorld->GetCouples()->MayBe(4, 5));

	pWorld->GetHouseholds()->GetDwelling(1)->uiBeds = 2;
	pWorld->GetHouseholdOf(5)->uiWeeksOwed = 1;
	pWorld->GetCouples()->LiveTogether(pWorld->GetCouples()->Find(4));
	AssertSize(0, pWorld->GetCouples()->NumMoves());
	pWorld->GetHouseholdOf(5)->uiWeeksOwed = 0;
	pWorld->GetHouseholdOf(5)->uiDebt = 40;
	pWorld->GetCouples()->LiveTogether(pWorld->GetCouples()->Find(4));
	AssertSize(1, pWorld->GetCouples()->NumMoves());
	AssertTrue(pWorld->GetCouples()->FindMove(4) == NULL);
	AssertInt(1, pWorld->GetCouples()->GetMoveTo(5));
	iMoney = pWorld->GetHouseholdOf(4)->iMoney + pWorld->GetHouseholdOf(5)->iMoney;
	AssertTrue(pWorld->GetCouples()->MoveIn(5));
	AssertInt(1 << 3, (int32)pWorld->muiLeft);
	AssertInt(iMoney, pWorld->GetHouseholdOf(4)->iMoney);
	AssertInt(40, pWorld->GetHouseholdOf(4)->uiDebt);
	AssertInt(pWorld->GetPerson(4)->uiHousehold, pWorld->GetPerson(5)->uiHousehold);
	AssertInt(1, pWorld->GetCreature(5)->uiHome);
	AssertInt(CU_Together, pWorld->GetCouples()->Find(4)->uiState);
	AssertInt(4, pWorld->GetCouples()->Find(4)->uiOwner);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetDwelling(3)->uiHousehold);
	AssertSize(0, pWorld->GetCouples()->NumMoves());
	AssertFalse(pWorld->GetCouples()->MoveIn(5));
	ORoot()->RemoveAll();

	//Both to an empty one, in their own time.
	pWorld = MakePersonTestWorld(5);
	pWorld->GetHouseholds()->GetDwelling(5)->uiBeds = 2;
	pWorld->GetHouseholds()->Earn(1, 300);
	MakeTwoCouple(&pWorld)->uiState = CU_GoingOut;
	pWorld->GetCouples()->LiveTogether(pWorld->GetCouples()->Find(4));
	AssertSize(2, pWorld->GetCouples()->NumMoves());
	pWorld->Pass(3 * MINUTES_IN_DAY);
	AssertSize(0, pWorld->GetCouples()->NumMoves());
	AssertInt(5, pWorld->GetHouseholdOf(4)->uiDwelling);
	AssertInt(5, pWorld->GetHouseholdOf(5)->uiDwelling);
	AssertInt((1 << 1) | (1 << 3), (int32)pWorld->muiLeft);
	AssertInt(CU_Together, pWorld->GetCouples()->Find(4)->uiState);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetCouples()->Find(4)->uiOwner);
	AssertTrue(pWorld->GetMinutes(4, PTA_MoveHome) + pWorld->GetMinutes(5, PTA_MoveHome) > 0);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody takes a home that's promised to somebody, and whoever lives alone moves into it even if they couldn't pay their rent meanwhile.
//
//////////////////////////////////////////////////////////////////////////
static void TestPromisedHome(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiHousehold;
	uint16					uiTo;

	pWorld = MakePersonTestWorld(5);
	uiHousehold = pWorld->GetPerson(4)->uiHousehold;
	uiTo = pWorld->GetHouseholds()->FindOnLadder(uiHousehold, false);
	AssertTrue(uiTo != BEHAVIOUR_NONE);
	pWorld->GetCouples()->AddMove(5, BEHAVIOUR_NONE, uiTo);
	pWorld->GetHomes()->MoveOn(uiHousehold, false);
	AssertInt(1, pWorld->GetHouseholdOf(4)->uiDwelling);

	pWorld->GetHouseholdOf(5)->uiWeeksOwed = 1;
	AssertTrue(pWorld->GetCouples()->MoveIn(5));
	AssertInt(uiTo, pWorld->GetHouseholdOf(5)->uiDwelling);
	AssertInt(uiTo, pWorld->GetCreature(5)->uiHome);
	AssertSize(0, pWorld->GetCouples()->NumMoves());
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetDwelling(3)->uiHousehold);

	pWorld->GetHomes()->MoveOn(uiHousehold, false);
	AssertTrue(pWorld->GetHouseholdOf(4)->uiDwelling != 1);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The children stay with whoever they're closest to, the money's halved, and the other lives somewhere else before long.  They've
// kept away from each other, and that wears off.
//
//////////////////////////////////////////////////////////////////////////
static void TestParting(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SPlace					sHome;
	uint16					ui;
	int32					iMoney;

	pWorld = MakePersonTestWorld(7);
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	AssertInt(1, pWorld->GetCouples()->GetWhoGoes(pWorld->GetCouples()->Find(0)));		//0 has the wage.
	pWorld->GetTies()->Change(2, 1, 30, CTR_TimeTogether, 0);
	AssertInt(0, pWorld->GetCouples()->GetWhoGoes(pWorld->GetCouples()->Find(0)));
	psHousehold = pWorld->GetHouseholdOf(0);
	psHousehold->iMoney = 1001;
	psHousehold->uiDebt = 100;
	pWorld->GetCouples()->Part(pWorld->GetCouples()->Find(1));
	AssertSize(0, pWorld->GetCouples()->Num());
	AssertInt(PTI_Parted, pWorld->GetTies()->Find(0, 1)->uiKind);
	AssertInt(PTI_Parted, pWorld->GetTies()->Find(1, 0)->uiKind);
	AssertTrue(pWorld->GetTies()->GetFeeling(1, 0) < TIE_AVOIDED);
	AssertTrue(pWorld->GetCouples()->LivesWithEx(0));
	AssertInt(5, pWorld->GetCouples()->GetMoveTo(0));		//The best that's empty and for one.
	AssertTrue(pWorld->GetCouples()->MoveIn(0));
	AssertFalse(pWorld->GetCouples()->LivesWithEx(0));
	iMoney = pWorld->GetHouseholdOf(0)->iMoney;
	AssertInt(500, iMoney);
	AssertInt(501, pWorld->GetHouseholdOf(1)->iMoney);
	AssertInt(50, pWorld->GetHouseholdOf(0)->uiDebt);
	AssertInt(50, pWorld->GetHouseholdOf(1)->uiDebt);
	AssertInt(3, pWorld->GetHouseholdOf(1)->uiPeople);
	AssertInt(pWorld->GetPerson(1)->uiHousehold, pWorld->GetPerson(2)->uiHousehold);
	AssertInt(pWorld->GetPerson(1)->uiHousehold, pWorld->GetPerson(3)->uiHousehold);
	for (ui = 0; ui < 10; ui++)
	{
		pWorld->GetCouples()->MendParted(0);
	}
	AssertInt(0, pWorld->GetTies()->GetFeeling(0, 1));

	//With a baby along: it's where its parent is from then on, and what's in the larder there is theirs.
	pWorld->GetHouseholds()->GetDwelling(5)->uiBeds = 4;
	pWorld->GetTies()->Add(1, 0, CTI_Partner, 70, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(0, 1, CTI_Partner, 70, CTR_TimeTogether, 0);
	pWorld->GetCouples()->Add(1, 0, CU_GoingOut);
	pWorld->GetHouseholds()->GetDwelling(0)->uiRung = 1;
	pWorld->GetCouples()->LiveTogether(pWorld->GetCouples()->Find(0));
	AssertInt(5, pWorld->GetCouples()->GetMoveTo(1));
	AssertTrue(pWorld->GetCouples()->MoveIn(1));
	sHome = pWorld->GetCreature(0)->sHome;
	AssertInt(4, pWorld->GetHouseholdOf(0)->uiPeople);
	AssertInt(1001, pWorld->GetHouseholdOf(0)->iMoney);
	AssertTrue(pWorld->GetPlace(3).Is(sHome));
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetDwelling(0)->uiHousehold);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// It's over after seven days that one of them thinks little of the other.
//
//////////////////////////////////////////////////////////////////////////
static void TestLowDays(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					ui;

	pWorld = MakePersonTestWorld(7);
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	pWorld->GetTies()->Change(0, 1, -100, CTR_Quarrel, 0);
	for (ui = 0; ui < 6; ui++)
	{
		pWorld->GetCouples()->PassCouple(0);
	}
	AssertSize(1, pWorld->GetCouples()->Num());
	pWorld->GetCouples()->PassCouple(0);
	AssertSize(0, pWorld->GetCouples()->Num());
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A bed in a home that's let by the bed goes to somebody who lives alone and for less.
//
//////////////////////////////////////////////////////////////////////////
static void TestBedLet(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					ui;

	pWorld = MakePersonTestWorld(9);
	pWorld->muiLetByBed = 1;
	pWorld->GetCouples()->LetBed(pWorld->GetPerson(4)->uiHousehold);
	AssertSize(0, pWorld->GetCouples()->NumMoves());
	pWorld->GetHouseholds()->GetDwelling(1)->uiBeds = 2;
	for (ui = 0; (ui < 20) && (pWorld->GetCouples()->NumMoves() == 0); ui++)
	{
		pWorld->GetCouples()->LetBed(pWorld->GetPerson(4)->uiHousehold);
	}
	AssertSize(1, pWorld->GetCouples()->NumMoves());
	AssertInt(1, pWorld->GetCouples()->GetMoveTo(5));
	AssertTrue(pWorld->GetCouples()->MoveIn(5));
	AssertInt(PTI_Flatmate, pWorld->GetTies()->Find(4, 5)->uiKind);
	AssertInt(350, pWorld->GetHouseholdOf(4)->iMoney);

	//They part with nothing of each other's but an even part of the money.
	pWorld->GetCouples()->LookForRoom(5);
	AssertTrue(pWorld->GetCouples()->MoveIn(5));
	AssertInt(175, pWorld->GetHouseholdOf(5)->iMoney);
	AssertInt(1, pWorld->GetHouseholdOf(4)->uiPeople);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone's in one household that has a home with room for them, no child is without somebody grown, and every couple's two agree.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrong(CPersonTestWorld* pcWorld)
{
	CHouseholds*	pcHouseholds;
	SHousehold*		psHousehold;
	SCouple*		psCouple;
	uint16			ui;
	uint16			uiWho;
	uint8			uiPeople;
	size			uiCouple;
	int32			iWrong;
	int32			iPeople;
	bool			bGrown;

	pcHouseholds = pcWorld->GetHouseholds();
	iWrong = 0;
	iPeople = 0;
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		psHousehold = pcHouseholds->Get(ui);
		if (psHousehold->uiDwelling == BEHAVIOUR_NONE)
		{
			iWrong += ((psHousehold->uiPeople != 0) || (psHousehold->iMoney != 0)) ? 1 : 0;
			continue;
		}
		uiPeople = 0;
		bGrown = false;
		for (uiWho = psHousehold->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcHouseholds->GetNext(uiWho))
		{
			uiPeople++;
			bGrown = bGrown || (pcWorld->GetCreature(uiWho)->uiAge >= CAG_Grown);
			iWrong += ((pcWorld->GetPerson(uiWho)->uiHousehold != ui) || (pcWorld->GetCreature(uiWho)->uiHome != psHousehold->uiDwelling)) ? 1 : 0;
		}
		iPeople += uiPeople;
		iWrong += (!bGrown || (uiPeople != psHousehold->uiPeople) || (uiPeople > pcHouseholds->GetDwelling(psHousehold->uiDwelling)->uiBeds) || (pcHouseholds->GetDwelling(psHousehold->uiDwelling)->uiHousehold != ui)) ? 1 : 0;
	}
	iWrong += (iPeople != TEST_PEOPLE) ? 1 : 0;
	for (uiCouple = 0; uiCouple < pcWorld->GetCouples()->Num(); uiCouple++)
	{
		psCouple = pcWorld->GetCouples()->Get(uiCouple);
		iWrong += ((pcWorld->GetCouples()->GetPartner(psCouple->uiWho) != psCouple->uiOther) || (pcWorld->GetCouples()->GetPartner(psCouple->uiOther) != psCouple->uiWho)) ? 1 : 0;
		iWrong += ((psCouple->uiState == CU_Together) && (pcWorld->GetPerson(psCouple->uiWho)->uiHousehold != pcWorld->GetPerson(psCouple->uiOther)->uiHousehold)) ? 1 : 0;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Eight weeks of several streets where two are parting: it's as it should be each day, and goes on the same way once it's been
// loaded from a file.
//
//////////////////////////////////////////////////////////////////////////
static void TestCouplesWeeks(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					auiLarders[TEST_DWELLINGS];
	uint32					auiBins[TEST_DWELLINGS];
	uint32					uiDiary;
	uint16					ui;
	uint16					uiDay;
	uint32					uiSeed;
	int32					iWrong;
	int32					iFormed;
	int32					iPass;

	iWrong = 0;
	iFormed = 0;
	uiDiary = 0;
	for (uiSeed = 1; uiSeed <= COUPLES_SEEDS; uiSeed++)
	{
		for (iPass = 0; iPass < ((uiSeed == COUPLES_SEEDS) ? 2 : 1); iPass++)
		{
			pWorld = OPNMalloc<CPersonTestWorld>(BEHAVIOUR_FILE_NAME, uiSeed);
			ORoot()->Add(pWorld);
			pWorld->GetHouseholds()->GetDwelling(1)->uiBeds = 2;
			pWorld->GetCouples()->Add(0, 1, CU_Together);
			pWorld->GetTies()->Change(0, 1, -70, CTR_Quarrel, 0);
			pWorld->GetTies()->Add(4, 5, PTI_Friend, 60, CTR_TimeTogether, 0);
			pWorld->GetTies()->Add(5, 4, PTI_Friend, 60, CTR_TimeTogether, 0);
			for (uiDay = 0; uiDay < COUPLES_DAYS; uiDay++)
			{
				pWorld->Pass(MINUTES_IN_DAY);
				iWrong += CountWrong(&pWorld);
				if (uiDay == COUPLES_SAVED_DAY)
				{
					WriteBehaviourFile(pWorld);		//Which begins chance again, and so in both of them.
				}
				if ((iPass == 1) && (uiDay == COUPLES_SAVED_DAY))
				{
					for (ui = 0; ui < TEST_DWELLINGS; ui++)
					{
						auiLarders[ui] = pWorld->mauiLarders[ui];
						auiBins[ui] = pWorld->mauiBins[ui];
					}
					pWorld = NULL;
					RestartObjects();
					gcObjects.AddConstructor<CPersonTestWorld>();
					gcObjects.AddConstructor<CHouseholds>();
					gcObjects.AddConstructor<CItemStore>();
					gcObjects.AddConstructor<COfferTable>();
					gcObjects.AddConstructor<CTieTable>();
					pWorld = ReadBehaviourFile();
					pWorld->GoOn();
					for (ui = 0; ui < TEST_DWELLINGS; ui++)
					{
						pWorld->mauiLarders[ui] = auiLarders[ui];		//The street's own aren't in the file.
						pWorld->mauiBins[ui] = auiBins[ui];
					}
					pWorld->muiOffice = ITEM_NONE;
					pWorld->mbServed = true;
					pWorld->mbCell = true;
					pWorld->muiLetByBed = BEHAVIOUR_NONE;
					pWorld->muiHomeWidth = TEST_HOME_WIDTH;
				}
				pWorld->muiDiary = (uiDay == COUPLES_SAVED_DAY) ? 0 : pWorld->muiDiary;
			}
			iFormed += (iPass == 0) ? (int32)pWorld->GetCouples()->Num() : 0;
			if (iPass == 1)
			{
				AssertTrue(uiDiary == pWorld->muiDiary);
			}
			uiDiary = pWorld->muiDiary;
			pWorld = NULL;
			RestartObjects();
		}
	}
	gcLogger.Info2(IntToString(iFormed), " couples in ", IntToString(COUPLES_SEEDS), " streets after ", IntToString(COUPLES_DAYS), " days, and ", IntToString(iWrong), " times something was wrong", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iFormed > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// 5 goes 95 minutes to work, and moves to the home that's 45 from it when it's empty, they can pay for it and it's their week to look.
//
//////////////////////////////////////////////////////////////////////////
static void TestMovingNearer(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SHousehold*				psHousehold;
	SPost*					psPost;
	uint16					uiHousehold;

	pWorld = MakePersonTestWorld(5);
	pWorld->muiHomeWidth = 50;
	uiHousehold = pWorld->GetPerson(5)->uiHousehold;
	psHousehold = pWorld->GetHouseholdOf(5);
	psPost = pWorld->GetWork()->Get(pWorld->GetPerson(5)->uiPost);
	AssertInt(3, psHousehold->uiDwelling);
	psPost->sPlace.Init(245, 0);
	pWorld->GetCreature(5)->sHome.Init(150, 0);
	AssertInt(95, pWorld->GetHomes()->GetLongestWay(uiHousehold));
	pWorld->muiDay = (uint16)((3 - uiHousehold % 3) * DAYS_IN_WEEK);

	psHousehold->iMoney = 119;		//Its rent is 60, and they've to have two weeks' of it.
	AssertFalse(pWorld->GetHomes()->MoveNearer(uiHousehold));
	psHousehold->iMoney = 1000;
	pWorld->GetHouseholds()->GetDwelling(4)->iPrice = 5000;
	AssertFalse(pWorld->GetHomes()->MoveNearer(uiHousehold));
	pWorld->GetHouseholds()->GetDwelling(4)->iPrice = 0;
	pWorld->GetHouseholds()->GetDwelling(3)->iPrice = 5000;
	AssertFalse(pWorld->GetHomes()->MoveNearer(uiHousehold));
	pWorld->GetHouseholds()->GetDwelling(3)->iPrice = 0;
	psHousehold->uiWeeksOwed = 1;
	AssertFalse(pWorld->GetHomes()->MoveNearer(uiHousehold));
	psHousehold->uiWeeksOwed = 0;
	psPost->sPlace.Init(240, 0);
	AssertFalse(pWorld->GetHomes()->MoveNearer(uiHousehold));		//90 isn't too far.
	psPost->sPlace.Init(245, 0);
	pWorld->muiDay = (uint16)(pWorld->muiDay + DAYS_IN_WEEK);
	AssertFalse(pWorld->GetHomes()->MoveNearer(uiHousehold));
	pWorld->muiDay = (uint16)(pWorld->muiDay - DAYS_IN_WEEK);

	AssertTrue(pWorld->GetHomes()->MoveNearer(uiHousehold));
	AssertInt(4, psHousehold->uiDwelling);
	AssertInt(4, pWorld->GetCreature(5)->uiHome);
	AssertInt(uiHousehold, pWorld->GetHouseholds()->GetDwelling(4)->uiHousehold);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetDwelling(3)->uiHousehold);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonCouples(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestHouseholdMembers();
	TestMovingIn();
	TestMovingNearer();
	TestPromisedHome();
	TestParting();
	TestLowDays();
	TestBedLet();
	TestCouplesWeeks();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
