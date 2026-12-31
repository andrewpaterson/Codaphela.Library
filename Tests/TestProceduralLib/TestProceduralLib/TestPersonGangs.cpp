#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/PersonTasks.h"
#include "PersonTestWorld.h"
#include "TestLib/Assert.h"


#define GANG_TEST_MOST	3


//////////////////////////////////////////////////////////////////////////
//
// Everybody's crooked, whatever their age.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakeGangWorld(uint32 uiSeed)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiWho;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 9 * 60);
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		pWorld->GetPerson(uiWho)->uiScales = SetScaleSide(pWorld->GetPerson(uiWho)->uiScales, PSC_Honest, SS_Second);
	}
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// One gets somebody a day until it has as many as it would, all of them grown, and somebody leads it.
//
//////////////////////////////////////////////////////////////////////////
static void TestJoining(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiWho;
	uint8					uiGang;
	int32					iDay;
	int32					iGrown;

	pWorld = MakeGangWorld(3);
	iGrown = 0;
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		AssertInt(GANG_NONE, pWorld->GetGangOf(uiWho));
		iGrown += pWorld->MayJoinGang(uiWho, 0) ? 1 : 0;
	}
	AssertTrue(iGrown >= GANG_TEST_MOST);
	uiGang = pWorld->AddGang(GK_Free, 1, GANG_TEST_MOST, 7);
	AssertInt(0, uiGang);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetGang(uiGang)->uiLeader);
	for (iDay = 0; iDay < GANG_TEST_MOST + 2; iDay++)
	{
		AssertInt((iDay < GANG_TEST_MOST) ? iDay : GANG_TEST_MOST, pWorld->CountGang(uiGang));
		pWorld->SetTime((uint16)(iDay + 1), 10 * 60 - 2);
		pWorld->Pass(5);
	}
	AssertTrue(pWorld->GetGang(uiGang)->uiLeader != BEHAVIOUR_NONE);
	AssertTrue(pWorld->IsGangLeader(pWorld->GetGang(uiGang)->uiLeader));
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		AssertTrue((pWorld->GetGangOf(uiWho) == GANG_NONE) || (pWorld->GetCreature(uiWho)->uiAge == CAG_Grown));
	}
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// No child, nobody honest, nobody of the police and nobody who's in one already.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoMayJoin(void)
{
	static const STimetableEntry	sAlways = { 0, MINUTES_IN_DAY - 1, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sPlace;
	uint8					uiGang;

	pWorld = MakeGangWorld(3);
	uiGang = pWorld->AddGang(GK_Free, 1, GANG_TEST_MOST, 7);
	AssertFalse(pWorld->JoinGang(2, uiGang));
	AssertFalse(pWorld->JoinGang(3, uiGang));
	pWorld->GetPerson(0)->uiScales = SetScaleSide(pWorld->GetPerson(0)->uiScales, PSC_Honest, SS_First);
	AssertFalse(pWorld->JoinGang(0, uiGang));
	AssertTrue(pWorld->JoinGang(4, uiGang));
	AssertFalse(pWorld->JoinGang(4, uiGang));
	sPlace.Init(5, 0);
	pWorld->GivePost(5, pWorld->AddPost(sPlace, &sAlways, 100, PDR_Police, 0));
	AssertFalse(pWorld->JoinGang(5, uiGang));
	AssertInt(1, pWorld->CountGang(uiGang));
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever dies isn't in it, and if they led it another does.
//
//////////////////////////////////////////////////////////////////////////
static void TestLeaderLost(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiLeader;
	uint8					uiGang;

	pWorld = MakeGangWorld(3);
	uiGang = pWorld->AddGang(GK_Free, 1, GANG_TEST_MOST, 7);
	AssertTrue(pWorld->JoinGang(0, uiGang) && pWorld->JoinGang(4, uiGang));
	pWorld->ChooseLeader(uiGang);
	uiLeader = pWorld->GetGang(uiGang)->uiLeader;
	AssertTrue((uiLeader == 0) || (uiLeader == 4));
	AssertTrue(pWorld->GetGangStanding(uiLeader) >= pWorld->GetGangStanding((uint16)(4 - uiLeader)));
	AssertTrue(pWorld->GetHurt()->GoDown(uiLeader, HB_Illness));
	pWorld->GetGang(uiGang)->uiMost = 0;		//Nobody's to come instead.
	pWorld->Pass(122);
	AssertTrue(pWorld->IsDead(uiLeader));
	AssertInt(GANG_NONE, pWorld->GetGangOf(uiLeader));
	AssertInt(4 - uiLeader, pWorld->GetGang(uiGang)->uiLeader);
	AssertInt(1, pWorld->CountGang(uiGang));
	pWorld->LeaveGang((uint16)(4 - uiLeader));
	AssertInt(BEHAVIOUR_NONE, pWorld->GetGang(uiGang)->uiLeader);
	AssertInt(0, pWorld->CountGang(uiGang));
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Two in one have their day's money out of what it has, and what they get is all that's gone from it.  They're in its colours in the street.
//
//////////////////////////////////////////////////////////////////////////
static void TestPaid(uint8 uiKind, int32 iMoney, int32 iExpected)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint8					uiGang;
	int32					iAll;

	pWorld = MakeGangWorld(3);
	uiGang = pWorld->AddGang(uiKind, 1, 0, 7);
	AssertInt(PDR_Street, pWorld->GetStreetDress(4));
	AssertTrue(pWorld->JoinGang(0, uiGang) && pWorld->JoinGang(4, uiGang));
	AssertInt(PDR_Gang, pWorld->GetStreetDress(4));
	pWorld->GetGang(uiGang)->iMoney = iMoney;
	iAll = pWorld->GetHouseholdOf(0)->iMoney + pWorld->GetHouseholdOf(4)->iMoney;
	pWorld->SetTime(1, 10 * 60 - 1);
	pWorld->Pass(1);
	AssertInt(iMoney - iExpected, pWorld->GetGang(uiGang)->iMoney);
	AssertInt(iAll + iExpected, pWorld->GetHouseholdOf(0)->iMoney + pWorld->GetHouseholdOf(4)->iMoney);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonGangs(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestWhoMayJoin();
	TestJoining();
	TestLeaderLost();
	TestPaid(GK_Owned, 1000, 90);
	TestPaid(GK_Owned, 60, 45);		//The other has none.
	TestPaid(GK_Free, 60, 20);
	TestPaid(GK_Free, 1000, 90);
	TestPaid(GK_Free, 3, 0);

	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
