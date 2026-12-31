#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "PersonTestWorld.h"
#include "TestLib/Assert.h"


#define CRIME_ALONG		10		//How far along the street somebody's robbed.
#define CRIME_TRIES		200
#define CRIME_TEST_DAYS	10000


//What came of all of the robberies.
struct SCrimeSeen
{
	int32	iHandedOver;
	int32	iStoodStill;	//Minutes.
	int32	iRan;
	int32	iFought;
	int32	iThings;		//Taken as well.
};


//////////////////////////////////////////////////////////////////////////
//
// 4 is crooked and has no work, and 0 is honest and out in the street by themselves.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakeCrimeWorld(uint32 uiSeed)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sStreet;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 19 * 60);
	pWorld->GetPerson(4)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	pWorld->GetPerson(0)->uiScales = SetScaleSide(0, PSC_Honest, SS_First);
	sStreet.Init(CRIME_ALONG, 0);
	pWorld->SetPlace(0, sStreet);
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void BeginMugging(CPersonTestWorld* pcWorld)
{
	SCrime	sCrime;

	sCrime.Init(CRM_Mugging);
	sCrime.uiWho = 4;
	sCrime.uiAgainst = 0;
	pcWorld->GetCrimes()->Begin(&sCrime);
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody robs a child, somebody at home or at prayer, the police, a medic, or whoever was robbed not long ago.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoIsRobbed(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sStreet;
	uint8					uiDress;

	pWorld = MakeCrimeWorld(3);
	sStreet.Init(CRIME_ALONG, 0);
	AssertTrue(pWorld->GetCrimes()->MayBeRobbed(0));
	pWorld->SetPlace(2, sStreet);
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(2));
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(3));
	pWorld->SetPlace(4, pWorld->GetCreature(4)->sHome);
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(4));
	uiDress = pWorld->GetPerson(0)->uiDress;
	pWorld->GetPerson(0)->uiDress = PDR_Police;
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(0));
	pWorld->GetPerson(0)->uiDress = PDR_StreetMedic;
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(0));
	pWorld->GetPerson(0)->uiDress = uiDress;
	pWorld->GetSteps()->Get(0)->sWant.uiTask = PTA_Pray;
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(0));
	pWorld->GetSteps()->Get(0)->Init();
	AssertTrue(pWorld->GetCrimes()->MayBeRobbed(0));
	pWorld->GetCrimes()->AddRobbed(0, CRM_Mugging);
	AssertFalse(pWorld->GetCrimes()->MayBeRobbed(0));
	AssertTrue(pWorld->GetCrimes()->FeelsUnsafe(0));
	AssertFalse(pWorld->GetCrimes()->FeelsUnsafe(4));

	pWorld->SetTime(7, 19 * 60);
	pWorld->GetCrimes()->Pass();
	AssertFalse(pWorld->GetCrimes()->FeelsUnsafe(0));
	AssertTrue(pWorld->GetCrimes()->IsRobbedLately(0));
	pWorld->SetTime(23, 19 * 60);
	pWorld->GetCrimes()->Pass();
	AssertFalse(pWorld->GetCrimes()->IsRobbedLately(0));
	AssertInt(0, (int)pWorld->GetCrimes()->NumRobbed());
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// It's the crooked, more so with nothing, and somebody who's neither only if they've nothing.  Never the honest or the young.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoRobs(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint8					uiProne;

	pWorld = MakeCrimeWorld(3);
	pWorld->GetHouseholdOf(4)->iMoney = 500;
	uiProne = pWorld->GetCrimes()->GetProneness(4);
	AssertTrue(uiProne > 0);
	pWorld->GetHouseholdOf(4)->iMoney = 0;
	AssertTrue(pWorld->GetCrimes()->GetProneness(4) > uiProne);
	pWorld->GetPerson(4)->uiScales = 0;
	AssertTrue((pWorld->GetCrimes()->GetProneness(4) > 0) && (pWorld->GetCrimes()->GetProneness(4) < uiProne));
	pWorld->GetHouseholdOf(4)->iMoney = 500;
	AssertInt(0, pWorld->GetCrimes()->GetProneness(4));
	pWorld->GetHouseholdOf(4)->iMoney = 0;
	pWorld->GetPerson(4)->uiScales = SetScaleSide(0, PSC_Honest, SS_First);
	AssertInt(0, pWorld->GetCrimes()->GetProneness(4));

	pWorld->GetPerson(2)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	pWorld->GetHouseholdOf(2)->iMoney = 0;
	AssertInt(0, pWorld->GetCrimes()->GetProneness(2));

	//Not for some days after they've been caught.
	pWorld->GetPerson(4)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	pWorld->GetCrimes()->AddRecord(4, CK_Mugging);
	AssertInt(0, pWorld->GetCrimes()->GetProneness(4));
	pWorld->SetTime(6, 19 * 60);
	AssertTrue(pWorld->GetCrimes()->GetProneness(4) > 0);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Those who did a job have half of it if they've a gang, and all of it if they haven't.
//
//////////////////////////////////////////////////////////////////////////
static void TestSharedOut(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SJob					sJob;
	uint8					uiGang;

	pWorld = MakeCrimeWorld(3);
	pWorld->GetHouseholdOf(0)->iMoney = 1000;
	pWorld->GetHouseholdOf(4)->iMoney = 1000;
	uiGang = pWorld->GetGangs()->Add(GK_Free, 1, 0, 7);
	pWorld->GetGangs()->Get(uiGang)->iMoney = 0;
	sJob.Init(CRM_HomeRobbery);
	AssertTrue(sJob.Add(0, JP_Leads) && sJob.Add(4, JP_Covers));
	sJob.uiGang = GANG_NONE;
	pWorld->GetJobs()->Share(&sJob, 200);
	AssertInt(1100, pWorld->GetHouseholdOf(0)->iMoney);
	AssertInt(1100, pWorld->GetHouseholdOf(4)->iMoney);
	sJob.uiGang = uiGang;
	pWorld->GetJobs()->Share(&sJob, 200);
	AssertInt(1150, pWorld->GetHouseholdOf(0)->iMoney);
	AssertInt(1150, pWorld->GetHouseholdOf(4)->iMoney);
	AssertInt(100, pWorld->GetGangs()->Get(uiGang)->iMoney);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Most hand over what they have, some run and a few fight.  All of the money's still somewhere, and what was taken is still its owner's.
//
//////////////////////////////////////////////////////////////////////////
static void TestMugging(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrimeSeen				sSeen;
	uint32					uiSeed;
	uint32					uiWatch;
	uint16					ui;
	uint8					uiState;
	int32					iBoth;
	bool					bFought;
	bool					bRan;

	memset(&sSeen, 0, sizeof(SCrimeSeen));
	for (uiSeed = 1; uiSeed <= CRIME_TRIES; uiSeed++)
	{
		pWorld = MakeCrimeWorld(uiSeed);
		pWorld->GetHouseholds()->SetPocket(0, 100);
		iBoth = pWorld->GetHouseholdOf(0)->iMoney + pWorld->GetHouseholdOf(4)->iMoney;
		AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(0)->uiHousehold, TEST_WATCH, 0));
		uiWatch = pWorld->GetItems()->GetFirstHeld(pWorld->GetHouseholdOf(0)->uiThings);
		BeginMugging(&pWorld);
		AssertInt(1, (int)pWorld->GetCrimes()->Num());
		AssertTrue(pWorld->GetCrimes()->FindBy(4) != NULL);
		AssertTrue(BeginAbout(&pWorld, 4, PTA_Mug, 0));
		bFought = false;
		bRan = false;
		uiState = CRS_Going;
		for (ui = 0; (ui < 90) && (pWorld->GetCrimes()->Num() > 0); ui++)
		{
			pWorld->NextMinute();
			pWorld->GetSteps()->TakeTurn(&pWorld, 4);
			uiState = (pWorld->GetCrimes()->Num() > 0) ? pWorld->GetCrimes()->Get(0)->uiState : uiState;
			sSeen.iStoodStill += (pWorld->GetTaskOf(0) == PTA_HandOver) ? 1 : 0;
			bFought = bFought || (pWorld->GetTaskOf(0) == PTA_Fight);
			bRan = bRan || (pWorld->GetTaskOf(0) == CTA_Leave);
			if ((uiState == CRS_At) && (pWorld->GetCrimes()->Num() > 0))
			{
				AssertInt(PTA_HandOver, pWorld->GetTaskOf(0));
			}
		}
		AssertInt(0, (int)pWorld->GetCrimes()->Num());
		AssertTrue(pWorld->GetCrimes()->IsRobbedLately(0));
		AssertInt(1, pWorld->GetCases()->Num());
		AssertInt(CK_Mugging, pWorld->GetCases()->Get(0)->uiKind);
		AssertInt(4, pWorld->GetCases()->Get(0)->uiWho);
		AssertInt(0, pWorld->GetCases()->Get(0)->uiAgainst);
		AssertInt(iBoth, pWorld->GetHouseholdOf(0)->iMoney + pWorld->GetHouseholdOf(4)->iMoney);
		AssertInt(0, pWorld->GetItems()->GetOwner(uiWatch));
		if (pWorld->GetHouseholds()->GetPocket(0) == 0)
		{
			sSeen.iHandedOver++;
			AssertFalse(bFought);
			sSeen.iThings += ((pWorld->GetItems()->GetWhere(uiWatch) != IW_Held) || (pWorld->GetItems()->GetWhose(uiWatch) != pWorld->GetHouseholdOf(0)->uiThings)) ? 1 : 0;
		}
		else
		{
			AssertTrue(bFought || bRan);
			sSeen.iFought += bFought ? 1 : 0;
			sSeen.iRan += !bFought ? 1 : 0;
		}
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(CRIME_TRIES), " robbed, ", IntToString(sSeen.iHandedOver), " handed it over, ", IntToString(sSeen.iThings), " of those with something of theirs, ", IntToString(sSeen.iRan), " ran and ",
		IntToString(sSeen.iFought), " fought", NULL);
	AssertTrue(sSeen.iHandedOver > CRIME_TRIES / 2);
	AssertTrue(sSeen.iStoodStill >= sSeen.iHandedOver);
	AssertTrue(sSeen.iRan > CRIME_TRIES / 20);
	AssertTrue((sSeen.iFought > 0) && (sSeen.iFought < CRIME_TRIES / 3));
	AssertTrue((sSeen.iThings > sSeen.iHandedOver / 4) && (sSeen.iThings < sSeen.iHandedOver));
}


//////////////////////////////////////////////////////////////////////////
//
// They leave it once whoever it is has got home.
//
//////////////////////////////////////////////////////////////////////////
static void TestMuggingLeftBe(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sFar;

	pWorld = MakeCrimeWorld(3);
	sFar.Init(60, 0);
	pWorld->SetPlace(4, sFar);
	BeginMugging(&pWorld);
	AssertTrue(BeginAbout(&pWorld, 4, PTA_Mug, 0));
	pWorld->NextMinute();
	pWorld->GetSteps()->TakeTurn(&pWorld, 4);
	AssertInt(PTA_Mug, pWorld->GetTaskOf(4));
	pWorld->SetPlace(0, pWorld->GetCreature(0)->sHome);
	pWorld->NextMinute();
	pWorld->TakeTurn(4);
	pWorld->NextMinute();
	AssertTrue(pWorld->GetTaskOf(4) != PTA_Mug);
	AssertInt(0, (int)pWorld->GetCrimes()->Num());
	AssertInt(0, pWorld->GetCases()->Num());
	AssertFalse(pWorld->GetCrimes()->IsRobbedLately(0));

	//Nothing's left of either of them once they've gone.
	pWorld->SetPlace(0, sFar);
	BeginMugging(&pWorld);
	pWorld->GetCrimes()->AddRobbed(4, CRM_Mugging);
	pWorld->GetCrimes()->AddRecord(4, CK_Theft);
	pWorld->GetCrimes()->Forget(4);
	AssertInt(0, (int)pWorld->GetCrimes()->Num());
	AssertInt(0, (int)pWorld->GetCrimes()->NumRobbed());
	AssertTrue(pWorld->GetCrimes()->FindRecord(4) == NULL);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Hours in a cell the first time, and then days in prison, more of them each time.  With no prison it's a day in a cell.
//
//////////////////////////////////////////////////////////////////////////
static void TestSentences(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCase					sCase;
	uint16					uiMinutes;

	pWorld = MakeCrimeWorld(3);
	pWorld->mbPrison = true;
	memset(&sCase, 0, sizeof(SCase));
	sCase.uiWho = 4;
	sCase.uiAgainst = 0;
	sCase.uiKind = CK_Mugging;
	AssertTrue(pWorld->GetCrimes()->Sentence(&sCase));
	uiMinutes = (uint16)(sCase.uiUntil - pWorld->GetNow());
	AssertInt(0, sCase.uiDays);
	AssertInt(TEST_CELL_ALONG, sCase.sPlace.uiLow);
	AssertTrue((uiMinutes >= 12 * 60) && (uiMinutes <= 26 * 60));
	AssertInt(1, pWorld->GetCrimes()->FindRecord(4)->uiTimes);

	AssertTrue(pWorld->GetCrimes()->Sentence(&sCase));
	AssertInt(TEST_PRISON_ALONG, sCase.sPlace.uiLow);
	AssertTrue((sCase.uiDays >= 4) && (sCase.uiDays <= 8));
	AssertTrue((uint16)(sCase.uiUntil - pWorld->GetNow()) < MINUTES_IN_DAY);		//To be there by.
	AssertTrue(pWorld->GetCrimes()->Sentence(&sCase));
	AssertTrue((sCase.uiDays >= 7) && (sCase.uiDays <= 14));
	AssertInt(3, pWorld->GetCrimes()->FindRecord(4)->uiTimes);

	pWorld->mbPrison = false;
	AssertTrue(pWorld->GetCrimes()->Sentence(&sCase));
	uiMinutes = (uint16)(sCase.uiUntil - pWorld->GetNow());
	AssertInt(0, sCase.uiDays);
	AssertTrue((uiMinutes >= 20 * 60) && (uiMinutes <= 32 * 60));
	pWorld->mbCell = false;
	pWorld->GetHouseholdOf(4)->iMoney = 1000;
	AssertFalse(pWorld->GetCrimes()->Sentence(&sCase));
	AssertInt(960, pWorld->GetHouseholdOf(4)->iMoney);		//Fined, as there's nowhere.
	sCase.uiWho = 0;
	sCase.uiKind = CK_Defence;
	pWorld->GetHouseholdOf(0)->iMoney = 1000;
	AssertFalse(pWorld->GetCrimes()->Sentence(&sCase));
	AssertInt(880, pWorld->GetHouseholdOf(0)->iMoney);

	//It's forgotten some weeks after the last.
	pWorld->SetTime(70, 12 * 60);
	pWorld->GetCrimes()->Pass();
	AssertTrue(pWorld->GetCrimes()->FindRecord(4) == NULL);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever gets to them first has them for what they were sent for, and not for what somebody else was.
//
//////////////////////////////////////////////////////////////////////////
static void TestTwoOfficers(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint8					ui;

	pWorld = MakeCrimeWorld(3);
	pWorld->GetCases()->AddTold(4, 0, CK_Mugging);
	pWorld->GetCases()->AddTold(4, 2, CK_Mugging);
	for (ui = 0; ui < 2; ui++)
	{
		pWorld->GetCases()->Get(ui)->uiState = CS_Sent;
		pWorld->GetCases()->Get(ui)->uiOfficer = (ui == 0) ? 5 : 1;
	}
	AssertTrue(pWorld->GetCases()->FindFor(5, 4) == pWorld->GetCases()->Get(0));
	AssertTrue(pWorld->GetCases()->FindFor(1, 4) == pWorld->GetCases()->Get(1));
	AssertTrue(pWorld->GetCases()->FindFor(0, 4) == pWorld->GetCases()->Get(0));
	AssertTrue(pWorld->GetCases()->Catch(1, 4));
	AssertInt(CS_Sent, pWorld->GetCases()->Get(0)->uiState);
	AssertInt(CS_Caught, pWorld->GetCases()->Get(1)->uiState);
	AssertInt(1, pWorld->GetCases()->Get(1)->uiOfficer);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// By what was done, a gun that was only shown isn't something that was stolen.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhyResented(void)
{
	Ptr<CPersonTestWorld>	pWorld;

	pWorld = MakeCrimeWorld(3);
	pWorld->GetPerson(0)->uiScales = 0;
	AssertTrue(pWorld->GetCases()->Add(4, 0, CK_Gun, true));
	AssertInt(CTR_Fight, pWorld->GetTies()->Find(0, 4)->uiReason);
	AssertTrue(pWorld->GetCases()->Add(4, 0, CK_Protection, true));
	AssertInt(PTR_Threatened, pWorld->GetTies()->Find(0, 4)->uiReason);
	AssertTrue(pWorld->GetCases()->Add(4, 0, CK_Theft, true));
	AssertInt(PTR_Stole, pWorld->GetTies()->Find(0, 4)->uiReason);
	pWorld->GetPerson(0)->uiScales = SetScaleSide(0, PSC_Honest, SS_Second);
	AssertFalse(pWorld->GetCases()->Add(4, 0, CK_Theft, true));		//There's nobody to tell of it.
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// As many as there should be for how many live there, and most of them after dark.
//
//////////////////////////////////////////////////////////////////////////
static void TestCrimesDrawn(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiDay;
	uint16					uiMinute;
	int32					iDrawn;
	int32					iByDay;

	pWorld = MakeCrimeWorld(3);
	iDrawn = 0;
	iByDay = 0;
	for (uiDay = 0; uiDay < CRIME_TEST_DAYS; uiDay++)
	{
		for (uiMinute = 0; uiMinute < MINUTES_IN_DAY; uiMinute++)
		{
			pWorld->SetTime(uiDay, uiMinute);
			if (pWorld->GetCrimes()->IsDue(CRM_Mugging))
			{
				iDrawn++;
				iByDay += ((uiMinute >= 8 * 60) && (uiMinute < 16 * 60)) ? 1 : 0;
			}
		}
	}
	gcLogger.Info2(IntToString(iDrawn), " robberies were drawn for ", IntToString(TEST_PEOPLE), " people in ", IntToString(CRIME_TEST_DAYS), " days, ", IntToString(iByDay), " of them by day", NULL);
	AssertTrue((iDrawn > 40) && (iDrawn < 95));		//66 by the table.
	AssertTrue(iByDay < iDrawn / 3);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonCrime(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestWhoIsRobbed();
	TestWhoRobs();
	TestSharedOut();
	TestMugging();
	TestMuggingLeftBe();
	TestSentences();
	TestTwoOfficers();
	TestWhyResented();
	TestCrimesDrawn();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
