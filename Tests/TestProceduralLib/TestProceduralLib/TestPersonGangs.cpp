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
		AssertInt(GANG_NONE, pWorld->GetGangs()->GetOf(uiWho));
		iGrown += pWorld->GetGangs()->MayJoin(uiWho, 0) ? 1 : 0;
	}
	AssertTrue(iGrown >= GANG_TEST_MOST);
	uiGang = pWorld->GetGangs()->Add(GK_Free, 1, GANG_TEST_MOST, 7);
	AssertInt(0, uiGang);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetGangs()->Get(uiGang)->uiLeader);
	for (iDay = 0; iDay < GANG_TEST_MOST + 2; iDay++)
	{
		AssertInt((iDay < GANG_TEST_MOST) ? iDay : GANG_TEST_MOST, pWorld->GetGangs()->Count(uiGang));
		pWorld->SetTime((uint16)(iDay + 1), 10 * 60 - 2);
		pWorld->Pass(5);
	}
	AssertTrue(pWorld->GetGangs()->Get(uiGang)->uiLeader != BEHAVIOUR_NONE);
	AssertTrue(pWorld->GetGangs()->IsLeader(pWorld->GetGangs()->Get(uiGang)->uiLeader));
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		AssertTrue((pWorld->GetGangs()->GetOf(uiWho) == GANG_NONE) || (pWorld->GetCreature(uiWho)->uiAge == CAG_Grown));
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
	uiGang = pWorld->GetGangs()->Add(GK_Free, 1, GANG_TEST_MOST, 7);
	AssertFalse(pWorld->GetGangs()->Join(2, uiGang));
	AssertFalse(pWorld->GetGangs()->Join(3, uiGang));
	pWorld->GetPerson(0)->uiScales = SetScaleSide(pWorld->GetPerson(0)->uiScales, PSC_Honest, SS_First);
	AssertFalse(pWorld->GetGangs()->Join(0, uiGang));
	AssertTrue(pWorld->GetGangs()->Join(4, uiGang));
	AssertFalse(pWorld->GetGangs()->Join(4, uiGang));
	sPlace.Init(5, 0);
	pWorld->GetWork()->Give(5, pWorld->GetWork()->Add(sPlace, &sAlways, 100, PDR_Police, 0));
	AssertFalse(pWorld->GetGangs()->Join(5, uiGang));
	AssertInt(1, pWorld->GetGangs()->Count(uiGang));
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
	uiGang = pWorld->GetGangs()->Add(GK_Free, 1, GANG_TEST_MOST, 7);
	AssertTrue(pWorld->GetGangs()->Join(0, uiGang) && pWorld->GetGangs()->Join(4, uiGang));
	pWorld->GetGangs()->ChooseLeader(uiGang);
	uiLeader = pWorld->GetGangs()->Get(uiGang)->uiLeader;
	AssertTrue((uiLeader == 0) || (uiLeader == 4));
	AssertTrue(pWorld->GetGangs()->GetStanding(uiLeader) >= pWorld->GetGangs()->GetStanding((uint16)(4 - uiLeader)));
	AssertTrue(pWorld->GetHurt()->GoDown(uiLeader, HB_Illness));
	pWorld->GetGangs()->Get(uiGang)->uiMost = 0;		//Nobody's to come instead.
	pWorld->Pass(122);
	AssertTrue(pWorld->IsDead(uiLeader));
	AssertInt(GANG_NONE, pWorld->GetGangs()->GetOf(uiLeader));
	AssertInt(4 - uiLeader, pWorld->GetGangs()->Get(uiGang)->uiLeader);
	AssertInt(1, pWorld->GetGangs()->Count(uiGang));
	pWorld->GetGangs()->Leave((uint16)(4 - uiLeader));
	AssertInt(BEHAVIOUR_NONE, pWorld->GetGangs()->Get(uiGang)->uiLeader);
	AssertInt(0, pWorld->GetGangs()->Count(uiGang));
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
	uiGang = pWorld->GetGangs()->Add(uiKind, 1, 0, 7);
	AssertInt(PDR_Street, pWorld->GetStreetDress(4));
	AssertTrue(pWorld->GetGangs()->Join(0, uiGang) && pWorld->GetGangs()->Join(4, uiGang));
	AssertInt(PDR_Gang, pWorld->GetStreetDress(4));
	pWorld->GetGangs()->Get(uiGang)->iMoney = iMoney;
	iAll = pWorld->GetHouseholdOf(0)->iMoney + pWorld->GetHouseholdOf(4)->iMoney;
	pWorld->SetTime(1, 10 * 60 - 1);
	pWorld->Pass(1);
	AssertInt(iMoney - iExpected, pWorld->GetGangs()->Get(uiGang)->iMoney);
	AssertInt(iAll + iExpected, pWorld->GetHouseholdOf(0)->iMoney + pWorld->GetHouseholdOf(4)->iMoney);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//
// A gang has to pay another back for one of its own who dies of what they did, and not for one who gets over it and dies of something else.
//
//////////////////////////////////////////////////////////////////////////
static void TestOwed(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint8					uiTheirs;
	uint8					uiOurs;

	pWorld = MakeGangWorld(3);
	uiTheirs = pWorld->GetGangs()->Add(GK_Free, 1, 0, 7);
	uiOurs = pWorld->GetGangs()->Add(GK_Free, 2, 0, 7);
	AssertTrue(pWorld->GetGangs()->Join(4, uiTheirs) && pWorld->GetGangs()->Join(0, uiOurs));
	AssertTrue(pWorld->GetHurt()->GoDown(0, HB_Shot));
	pWorld->GetFeuds()->AddOwed(4, 0);
	AssertSize(1, pWorld->GetFeuds()->NumOwed());
	AssertInt(OS_Hurt, pWorld->GetFeuds()->GetOwed(0)->uiState);
	pWorld->GetHurt()->Heal(0);
	AssertSize(0, pWorld->GetFeuds()->NumOwed());

	AssertTrue(pWorld->GetHurt()->GoDown(0, HB_Shot));
	pWorld->GetFeuds()->AddOwed(4, 0);
	pWorld->GetFeuds()->OweFor(0);
	AssertInt(OS_Killed, pWorld->GetFeuds()->GetOwed(0)->uiState);
	pWorld->GetFeuds()->OweNothingFor(0);
	AssertSize(1, pWorld->GetFeuds()->NumOwed());
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
void TestPersonGangs(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestWhoMayJoin();
	TestJoining();
	TestLeaderLost();
	TestOwed();
	TestPaid(GK_Owned, 1000, 90);
	TestPaid(GK_Owned, 60, 45);		//The other has none.
	TestPaid(GK_Free, 60, 20);
	TestPaid(GK_Free, 1000, 90);
	TestPaid(GK_Free, 3, 0);

	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
