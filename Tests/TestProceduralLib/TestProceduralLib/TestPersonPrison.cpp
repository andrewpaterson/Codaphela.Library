#include <string.h>
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "PersonTestWorld.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"


#define PRISON_WHO			4		//Lives alone, and
#define PRISON_FRIEND		5		//so does this one.
#define PRISON_FATHER		0		//These have two children.
#define PRISON_MOTHER		1
#define PRISON_CHILD		2
#define PRISON_BABY			3


//////////////////////////////////////////////////////////////////////////
//
// Straight to a bunk, for so many days.
//
//////////////////////////////////////////////////////////////////////////
static void PutInside(CPersonTestWorld* pcWorld, uint16 uiWho, uint16 uiDays)
{
	SCase	sCase;

	memset(&sCase, 0, sizeof(SCase));
	sCase.uiWho = uiWho;
	sCase.uiKind = CK_Burglary;
	sCase.uiDays = uiDays;
	sCase.sPlace.Init(TEST_PRISON_ALONG, 0);
	pcWorld->GetPrison()->GoInside(&sCase);
	AssertTrue(pcWorld->GetPrison()->IsIn(uiWho));
	AssertTrue(pcWorld->GetCases()->IsLockedUp(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PassMinute(CPersonTestWorld* pcWorld)
{
	uint16	uiWho;

	pcWorld->NextMinute();
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		pcWorld->TakeTurn(uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're taken there, and do what's done there by the hour until their days are over.  Their work's lost, and nothing else is.
//
//////////////////////////////////////////////////////////////////////////
static void TestInPrison(void)
{
	static const STimetableEntry	sWork = { 8 * 60 + 30, 17 * 60, 0x1f, 0, 0, TIMETABLE_CERTAIN, 5 };
	Ptr<CPersonTestWorld>			pWorld;
	SPlace							sPlace;
	int32							aiMinutes[PTA_End];
	uint16							uiPost;
	uint16							uiDays;
	int32							i;

	pWorld = MakePersonTestWorld(3);
	pWorld->mbPrison = true;
	pWorld->SetTime(1, 10 * 60);
	sPlace.Init(TEST_WORK_ALONG, 0);
	uiPost = pWorld->GetWork()->Add(sPlace, &sWork, 100, PDR_Work, 0);
	pWorld->GetWork()->Give(PRISON_WHO, uiPost);
	pWorld->GetCases()->AddReport(PRISON_WHO, PRISON_FATHER, CK_Burglary, PRISON_FATHER);
	AssertInt(1, pWorld->GetCases()->Num());
	pWorld->GetCases()->Get(0)->uiState = CS_Sent;
	pWorld->GetCases()->Get(0)->uiOfficer = PRISON_FRIEND;
	pWorld->GetCases()->Get(0)->uiUntil = (uint16)(pWorld->GetNow() + 100);
	pWorld->SetPlace(PRISON_FRIEND, pWorld->GetPlace(PRISON_WHO));
	AssertTrue(pWorld->GetCases()->Catch(PRISON_FRIEND, PRISON_WHO));
	uiDays = pWorld->GetCases()->Get(0)->uiDays;
	AssertTrue((uiDays >= 3) && (uiDays <= 6));
	AssertFalse(pWorld->GetPrison()->IsIn(PRISON_WHO));
	for (i = 0; (i < 200) && !pWorld->GetPrison()->IsIn(PRISON_WHO); i++)
	{
		PassMinute(&pWorld);
	}
	AssertTrue(pWorld->GetPrison()->IsIn(PRISON_WHO));
	AssertInt(0, pWorld->GetCases()->Num());
	AssertInt(1, (int)pWorld->GetPrison()->Num());
	AssertInt(TEST_PRISON_ALONG, pWorld->GetPlace(PRISON_WHO).uiLow);
	AssertInt(PDR_Prisoner, pWorld->GetPerson(PRISON_WHO)->uiDress);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(PRISON_WHO)->uiPost);
	AssertTrue(pWorld->GetPerson(PRISON_WHO)->uiHousehold != BEHAVIOUR_NONE);

	memset(aiMinutes, 0, sizeof(aiMinutes));
	for (i = 0; i < MINUTES_IN_DAY; i++)
	{
		PassMinute(&pWorld);
		AssertInt(TEST_PRISON_ALONG, pWorld->GetPlace(PRISON_WHO).uiLow);
		aiMinutes[pWorld->GetTaskOf(PRISON_WHO)]++;
	}
	AssertTrue((aiMinutes[PTA_PrisonSleep] > 500) && (aiMinutes[PTA_PrisonSleep] <= 545));
	AssertTrue((aiMinutes[PTA_PrisonEat] > 135) && (aiMinutes[PTA_PrisonEat] <= 155));
	AssertTrue((aiMinutes[PTA_PrisonYard] > 135) && (aiMinutes[PTA_PrisonYard] <= 155));
	AssertTrue(aiMinutes[PTA_InPrisonCell] > 570);
	AssertInt(MINUTES_IN_DAY, aiMinutes[PTA_PrisonSleep] + aiMinutes[PTA_PrisonEat] + aiMinutes[PTA_PrisonYard] + aiMinutes[PTA_InPrisonCell]);

	for (i = 0; (i < 7 * MINUTES_IN_DAY) && pWorld->GetPrison()->IsIn(PRISON_WHO); i++)
	{
		PassMinute(&pWorld);
	}
	AssertInt(1 + uiDays, pWorld->GetDay());
	AssertInt(0, (int)pWorld->GetPrison()->Num());
	AssertInt(PDR_Street, pWorld->GetPerson(PRISON_WHO)->uiDress);
	for (i = 0; (i < 600) && !pWorld->IsHome(PRISON_WHO); i++)
	{
		PassMinute(&pWorld);
	}
	AssertTrue(pWorld->IsHome(PRISON_WHO));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// They wait in a cell until somebody with a car's there for them, and are only let out of the prison once their days in that are over.
//
//////////////////////////////////////////////////////////////////////////
static void TestFetchedToPrison(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCase*					psCase;
	int32					i;

	pWorld = MakePersonTestWorld(3);
	pWorld->mbPrison = true;
	pWorld->mbCell = true;
	pWorld->mbPrisonFar = true;
	pWorld->SetTime(1, 10 * 60);
	pWorld->GetWork()->Give(PRISON_FRIEND, BEHAVIOUR_NONE);
	pWorld->GetCases()->AddReport(PRISON_WHO, PRISON_FATHER, CK_Burglary, PRISON_FATHER);
	psCase = pWorld->GetCases()->Get(0);
	psCase->uiState = CS_Sent;
	psCase->uiOfficer = PRISON_MOTHER;
	AssertTrue(pWorld->GetCases()->Catch(PRISON_MOTHER, PRISON_WHO));
	AssertInt(CM_Waits, pWorld->GetCases()->FindOf(PRISON_WHO, CS_Caught)->uiMove);
	for (i = 0; i < 240; i++)
	{
		PassMinute(&pWorld);
		AssertFalse(pWorld->GetPrison()->IsIn(PRISON_WHO));
	}
	AssertTrue(pWorld->GetCases()->IsLockedUp(PRISON_WHO));
	AssertInt(TEST_CELL_ALONG, pWorld->GetPlace(PRISON_WHO).uiLow);

	pWorld->muiFetcher = PRISON_FRIEND;
	for (i = 0; (i < 240) && !pWorld->GetPrison()->IsIn(PRISON_WHO); i++)
	{
		PassMinute(&pWorld);
		pWorld->muiFetcher = (pWorld->GetCases()->FindOf(PRISON_WHO, CS_Caught) == NULL) || (pWorld->GetCases()->FindOf(PRISON_WHO, CS_Caught)->uiMove == CM_Waits) ? PRISON_FRIEND : BEHAVIOUR_NONE;
	}
	AssertTrue(pWorld->GetPrison()->IsIn(PRISON_WHO));
	AssertInt(TEST_PRISON_ALONG, pWorld->GetPlace(PRISON_WHO).uiLow);
	AssertTrue(pWorld->GetPrison()->Find(PRISON_WHO)->uiOut >= pWorld->GetDay() + 2);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A friend comes when they've been there some days, and not each day.  The two talk, and are closer for it.
//
//////////////////////////////////////////////////////////////////////////
static void TestVisited(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPrisoner*				psPrisoner;
	int32					iTogether;
	int32					iDays;
	int32					i;
	int8					iBefore;
	bool					bVisitor;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(5, 7 * 60);
	pWorld->GetWork()->Give(PRISON_FRIEND, BEHAVIOUR_NONE);
	pWorld->GetTies()->Add(PRISON_WHO, PRISON_FRIEND, PTI_Friend, 50, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(PRISON_FRIEND, PRISON_WHO, PTI_Friend, 50, CTR_TimeTogether, 0);
	PutInside(&pWorld, PRISON_WHO, 12);
	iBefore = pWorld->GetTies()->GetFeeling(PRISON_WHO, PRISON_FRIEND);
	iTogether = 0;
	iDays = 0;
	for (i = 0; i < 9 * MINUTES_IN_DAY; i++)
	{
		PassMinute(&pWorld);
		psPrisoner = pWorld->GetPrison()->Find(PRISON_WHO);
		AssertNotNull(psPrisoner);
		bVisitor = psPrisoner->uiVisitor == PRISON_FRIEND;
		AssertTrue(bVisitor || (psPrisoner->uiVisitor == BEHAVIOUR_NONE));
		iTogether += ((pWorld->GetTaskOf(PRISON_WHO) == PTA_PrisonVisited) && (pWorld->GetTaskOf(PRISON_FRIEND) == PTA_VisitPrison)) ? 1 : 0;
		iDays += (bVisitor && ((7 * 60 + 1 + i) % MINUTES_IN_DAY == 12 * 60)) ? 1 : 0;
	}
	AssertTrue((iDays >= 2) && (iDays <= 3));
	AssertTrue((iTogether >= 25) && (iTogether <= iDays * 60));
	AssertTrue(pWorld->GetTies()->GetFeeling(PRISON_WHO, PRISON_FRIEND) > iBefore);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// They stay with whichever parent's at home.  Once neither is they're with a friend, and come back to the first who's out.
//
//////////////////////////////////////////////////////////////////////////
static void TestChildrenLeft(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiHome;
	uint16					uiFriends;
	int32					i;

	pWorld = MakePersonTestWorld(3);
	pWorld->SetTime(1, 7 * 60);
	uiHome = pWorld->GetPerson(PRISON_FATHER)->uiHousehold;
	uiFriends = pWorld->GetPerson(PRISON_WHO)->uiHousehold;
	AssertTrue(pWorld->GetPrison()->MayGo(PRISON_MOTHER));
	PutInside(&pWorld, PRISON_MOTHER, 9);
	AssertInt(0, (int)pWorld->GetPrison()->NumLeftChildren());
	AssertInt(uiHome, pWorld->GetPerson(PRISON_CHILD)->uiHousehold);

	//There's nobody else that they know.
	AssertFalse(pWorld->GetPrison()->MayGo(PRISON_FATHER));
	pWorld->GetTies()->Add(PRISON_CHILD, PRISON_WHO, PTI_Friend, 40, CTR_TimeTogether, 0);
	AssertTrue(pWorld->GetPrison()->MayGo(PRISON_FATHER));
	PutInside(&pWorld, PRISON_FATHER, 3);
	AssertInt(2, (int)pWorld->GetPrison()->NumLeftChildren());
	AssertInt(uiFriends, pWorld->GetPerson(PRISON_CHILD)->uiHousehold);
	AssertInt(uiFriends, pWorld->GetPerson(PRISON_BABY)->uiHousehold);
	AssertInt(2, pWorld->GetHouseholds()->Get(uiHome)->uiPeople);
	AssertInt(3, pWorld->GetHouseholds()->Get(uiFriends)->uiPeople);

	for (i = 0; (i < 5 * MINUTES_IN_DAY) && pWorld->GetPrison()->IsIn(PRISON_FATHER); i++)
	{
		PassMinute(&pWorld);
	}
	AssertTrue(pWorld->GetPrison()->IsIn(PRISON_MOTHER));
	AssertInt(0, (int)pWorld->GetPrison()->NumLeftChildren());
	AssertInt(uiHome, pWorld->GetPerson(PRISON_CHILD)->uiHousehold);
	AssertInt(uiHome, pWorld->GetPerson(PRISON_BABY)->uiHousehold);
	AssertInt(4, pWorld->GetHouseholds()->Get(uiHome)->uiPeople);
	AssertInt(1, pWorld->GetHouseholds()->Get(uiFriends)->uiPeople);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonPrison(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestInPrison();
	TestFetchedToPrison();
	TestVisited();
	TestChildrenLeft();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
