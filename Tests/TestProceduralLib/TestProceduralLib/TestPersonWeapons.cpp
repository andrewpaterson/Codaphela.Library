#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "PersonTestWorld.h"
#include "TestLib/Assert.h"


#define ARMS_ALONG		10		//How far along the street they are.
#define ARMS_TRIES		200
#define ARMS_TURNED		40


//What came of all of the times that something was used or shown.
struct SArmsSeen
{
	int32	iHurt;
	int32	iKilled;
	int32	iOthers;		//Hurt or killed as well.
	int32	iRan;
	int32	iNothing;
};


//////////////////////////////////////////////////////////////////////////
//
// Everybody's in the street, 4 with a weapon and iFar cells from the others.  2's a child and 3 a baby.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakeArmedWorld(uint32 uiSeed, uint8 uiWeapon, uint16 uiFar)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sPlace;
	uint16					uiWho;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 14 * 60);
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		sPlace.Init(ARMS_ALONG + ((uiWho == 4) ? uiFar : 0), 0);
		pWorld->SetPlace(uiWho, sPlace);
	}
	if (uiWeapon != WE_None)
	{
		AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(4)->uiHousehold, (uint8)(TEST_PIPE + uiWeapon - WE_Pipe), 4));
	}
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// The worst that somebody has is what they'd use.  A child has none, whatever's theirs.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoIsArmed(void)
{
	Ptr<CPersonTestWorld>	pWorld;

	pWorld = MakeArmedWorld(3, WE_Knife, 0);
	AssertInt(WE_Knife, pWorld->GetWeapons()->Get(4));
	AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(4)->uiHousehold, TEST_PIPE, 4));
	AssertInt(WE_Knife, pWorld->GetWeapons()->Get(4));
	AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(4)->uiHousehold, TEST_PIPE + WE_Shotgun - WE_Pipe, 4));
	AssertInt(WE_Shotgun, pWorld->GetWeapons()->Get(4));
	AssertInt(WE_None, pWorld->GetWeapons()->Get(0));

	AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(2)->uiHousehold, TEST_PIPE + WE_Pistol - WE_Pipe, 2));
	AssertInt(WE_None, pWorld->GetWeapons()->Get(2));
	AssertInt(WE_None, pWorld->GetWeapons()->Get(0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing that somebody has touches a child, a baby, a medic, or whoever's at prayer.  Anybody else is badly hurt.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoIsTouched(void)
{
	static const uint8		auiBy[WE_Num] = { HB_Beaten, HB_Beaten, HB_Stabbed, HB_Shot, HB_Shot, HB_Shot };
	Ptr<CPersonTestWorld>	pWorld;
	uint8					uiWeapon;
	uint8					uiDress;

	for (uiWeapon = WE_None; uiWeapon < WE_Num; uiWeapon++)
	{
		pWorld = MakeArmedWorld(3 + uiWeapon, uiWeapon, 0);
		AssertFalse(pWorld->GetWeapons()->Wound(2, uiWeapon, 4, 0));
		AssertFalse(pWorld->GetWeapons()->Wound(3, uiWeapon, 4, 0));
		pWorld->GetCreature(2)->uiAge = CAG_Teen;
		AssertFalse(pWorld->GetWeapons()->Wound(2, uiWeapon, 4, 0));
		uiDress = pWorld->GetPerson(0)->uiDress;
		pWorld->GetPerson(0)->uiDress = PDR_Medical;
		AssertFalse(pWorld->GetWeapons()->Wound(0, uiWeapon, 4, 0));
		pWorld->GetPerson(0)->uiDress = PDR_StreetMedic;
		AssertFalse(pWorld->GetWeapons()->Wound(0, uiWeapon, 4, 0));
		pWorld->GetPerson(0)->uiDress = uiDress;
		pWorld->GetSteps()->Get(0)->sWant.uiTask = PTA_Pray;
		AssertFalse(pWorld->GetWeapons()->Wound(0, uiWeapon, 4, 0));
		AssertFalse(pWorld->MayFight(0));
		pWorld->GetSteps()->Get(0)->Init();
		AssertInt(0, (int)pWorld->GetHurt()->Num());

		AssertTrue(pWorld->GetWeapons()->Wound(0, uiWeapon, 4, 0));
		AssertInt(1, (int)pWorld->GetHurt()->Num());
		AssertInt(0, pWorld->GetHurt()->Get(0)->uiWho);
		AssertInt(auiBy[uiWeapon], pWorld->GetHurt()->Get(0)->uiBy);
		AssertFalse(pWorld->GetWeapons()->Wound(0, uiWeapon, 4, 0));
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// 4 shoots at 0 once in each of many worlds.  A child's by them every time.
//
//////////////////////////////////////////////////////////////////////////
static SArmsSeen ShootOften(uint8 uiWeapon, uint16 uiFar, bool bBlocked)
{
	Ptr<CPersonTestWorld>	pWorld;
	SArmsSeen				sSeen;
	uint32					uiSeed;
	size					ui;

	memset(&sSeen, 0, sizeof(SArmsSeen));
	for (uiSeed = 1; uiSeed <= ARMS_TRIES; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, uiWeapon, uiFar);
		pWorld->mbShotBlocked = bBlocked;
		pWorld->GetWeapons()->Shoot(4, 0);
		AssertTrue(pWorld->GetHurt()->Find(4) == NULL);
		for (ui = 0; ui < pWorld->GetHurt()->Num(); ui++)
		{
			if (pWorld->GetHurt()->Get(ui)->uiBy == HB_Leaves)
			{
				AssertTrue(pWorld->IsDead(0) && pWorld->IsDead(1));		//A child who's nobody left.
				continue;
			}
			AssertTrue((pWorld->GetHurt()->Get(ui)->uiWho != 2) && (pWorld->GetHurt()->Get(ui)->uiWho != 3));
			sSeen.iHurt += (pWorld->GetHurt()->Get(ui)->uiWho == 0) ? 1 : 0;
			sSeen.iKilled += pWorld->IsDead(pWorld->GetHurt()->Get(ui)->uiWho) ? 1 : 0;
			sSeen.iOthers += (pWorld->GetHurt()->Get(ui)->uiWho != 0) ? 1 : 0;
		}
		sSeen.iNothing += (pWorld->GetHurt()->Num() == 0) ? 1 : 0;
		ORoot()->RemoveAll();
	}
	return sSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// A shotgun's deadly close up and does little from further off, an automatic hits several, and something solid stops all of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestShots(void)
{
	SArmsSeen	asNear[WE_Num];
	SArmsSeen	asFar[WE_Num];
	uint8		uiWeapon;

	for (uiWeapon = WE_Pistol; uiWeapon < WE_Num; uiWeapon++)
	{
		asNear[uiWeapon] = ShootOften(uiWeapon, 1, false);
		asFar[uiWeapon] = ShootOften(uiWeapon, 6, false);
		gcLogger.Info2("Of ", IntToString(ARMS_TRIES), " shot at with ", IntToString(uiWeapon), ", ", IntToString(asNear[uiWeapon].iHurt), " are hit from near and ", IntToString(asFar[uiWeapon].iHurt), " from further off, ",
			IntToString(asNear[uiWeapon].iKilled), " and ", IntToString(asFar[uiWeapon].iKilled), " are killed, and ", IntToString(asNear[uiWeapon].iOthers), " and ", IntToString(asFar[uiWeapon].iOthers), " others are hit", NULL);
		AssertTrue(asNear[uiWeapon].iHurt > ARMS_TRIES / 2);
		AssertTrue((asFar[uiWeapon].iHurt > 0) && (asFar[uiWeapon].iHurt < asNear[uiWeapon].iHurt));
		AssertInt(ARMS_TRIES, ShootOften(uiWeapon, 1, true).iNothing);
		AssertInt(ARMS_TRIES, ShootOften(uiWeapon, 30, false).iNothing);
	}
	AssertTrue(asNear[WE_Shotgun].iKilled > asNear[WE_Pistol].iKilled * 2);
	AssertTrue(asNear[WE_Shotgun].iKilled > asFar[WE_Shotgun].iKilled * 2);
	AssertTrue(asNear[WE_Automatic].iOthers > asNear[WE_Pistol].iOthers + asNear[WE_Shotgun].iOthers);
	AssertInt(ARMS_TRIES, ShootOften(WE_Knife, 1, false).iNothing);
}


//////////////////////////////////////////////////////////////////////////
//
// 4 goes for 0 in each of many worlds.  Whoever shows a gun mostly only shows it.
//
//////////////////////////////////////////////////////////////////////////
static void TestShown(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SArmsSeen				sSeen;
	uint32					uiSeed;
	uint16					ui;

	memset(&sSeen, 0, sizeof(SArmsSeen));
	for (uiSeed = 1; uiSeed <= ARMS_TRIES; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, WE_Pistol, 0);
		pWorld->SetPlace(5, pWorld->GetCreature(5)->sHome);
		AssertTrue(BeginAbout(&pWorld, 4, PTA_Fight, 0));
		for (ui = 0; (ui < 30) && ((ui < 3) || pWorld->GetFights()->IsFighting(4)); ui++)
		{
			pWorld->NextMinute();
			pWorld->GetSteps()->TakeTurn(&pWorld, 4);
			pWorld->GetSteps()->TakeTurn(&pWorld, 0);
		}
		AssertFalse(pWorld->GetFights()->IsFighting(0));
		sSeen.iHurt += (pWorld->GetHurt()->Find(0) != NULL) ? 1 : 0;
		sSeen.iKilled += pWorld->IsDead(0) ? 1 : 0;
		sSeen.iRan += (pWorld->GetTaskOf(0) == CTA_Leave) ? 1 : 0;
		AssertTrue(pWorld->IsDead(0) || (pWorld->GetTies()->GetFeeling(0, 4) < 0));
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(ARMS_TRIES), " who fought somebody with a pistol ", IntToString(sSeen.iRan), " ran, ", IntToString(sSeen.iHurt), " were shot or badly beaten and ", IntToString(sSeen.iKilled), " of them were killed", NULL);
	AssertTrue(sSeen.iRan > ARMS_TRIES / 2);
	AssertTrue((sSeen.iHurt > ARMS_TRIES / 20) && (sSeen.iHurt < ARMS_TRIES / 2));
	AssertTrue(sSeen.iKilled < sSeen.iHurt / 3);
}


//////////////////////////////////////////////////////////////////////////
//
// A knife that's drawn in a fight is in their hand for a moment, and then it's away.  So is a robber's while they rob somebody.
//
//////////////////////////////////////////////////////////////////////////
static void TestInHand(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint32					uiSeed;
	uint16					ui;
	int32					iDrawn;
	int32					iAway;

	iDrawn = 0;
	iAway = 0;
	for (uiSeed = 1; uiSeed <= ARMS_TRIES; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, WE_Knife, 0);
		pWorld->SetPlace(5, pWorld->GetCreature(5)->sHome);
		AssertTrue(BeginAbout(&pWorld, 4, PTA_Fight, 0));
		for (ui = 0; (ui < 30) && ((ui < 3) || pWorld->GetFights()->IsFighting(4)); ui++)
		{
			AssertInt(WE_None, pWorld->GetFights()->IsFighting(4) ? pWorld->GetWeapons()->GetInHand(4) : (uint8)WE_None);
			pWorld->NextMinute();
			pWorld->GetSteps()->TakeTurn(&pWorld, 4);
			pWorld->GetSteps()->TakeTurn(&pWorld, 0);
		}
		if (pWorld->GetTaskOf(4) == PTA_Aim)
		{
			AssertInt(WE_Knife, pWorld->GetWeapons()->GetInHand(4));
			AssertInt(WE_None, pWorld->GetWeapons()->GetInHand(0));
			iDrawn++;
			pWorld->Pass(5);
			iAway += (pWorld->GetWeapons()->GetInHand(4) == WE_None) ? 1 : 0;
		}
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(ARMS_TRIES), " who fought with a knife on them ", IntToString(iDrawn), " drew it", NULL);
	AssertTrue(iDrawn > ARMS_TRIES / 3);
	AssertInt(iDrawn, iAway);

	pWorld = MakeArmedWorld(3, WE_Knife, 0);
	sCrime.Init(CRM_Mugging);
	sCrime.uiWho = 4;
	sCrime.uiAgainst = 0;
	pWorld->GetCrimes()->Begin(&sCrime);
	AssertTrue(BeginAbout(&pWorld, 4, PTA_Mug, 0));
	pWorld->GetCrimes()->FindBy(4)->uiState = CRS_Going;
	AssertInt(WE_None, pWorld->GetWeapons()->GetInHand(4));
	pWorld->GetCrimes()->FindBy(4)->uiState = CRS_At;
	AssertInt(WE_Knife, pWorld->GetWeapons()->GetInHand(4));
	pWorld->GetCrimes()->FindBy(4)->uiState = CRS_Away;
	AssertInt(WE_None, pWorld->GetWeapons()->GetInHand(4));
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody near gets down or runs, but for whoever's asleep or at prayer, and the police.  A child gets down.  Far off, some run.
//
//////////////////////////////////////////////////////////////////////////
static void TestShotHeard(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SPlace					sFar;
	uint32					uiSeed;
	int32					iDown;
	int32					iRan;
	int32					iFar;

	iDown = 0;
	iRan = 0;
	iFar = 0;
	for (uiSeed = 1; uiSeed <= ARMS_TRIES; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, WE_Pistol, 1);
		pWorld->mbShotBlocked = true;
		sFar.Init(ARMS_ALONG + 25, 0);
		pWorld->SetPlace(5, sFar);
		if (uiSeed % 4 == 0)
		{
			pWorld->GetPerson(1)->uiDress = PDR_Police;
		}
		if (uiSeed % 4 == 1)
		{
			pWorld->GetSteps()->Get(1)->sWant.uiTask = PTA_Pray;
		}
		pWorld->GetWeapons()->Shoot(4, 0);
		AssertInt(PTA_GetDown, pWorld->GetTaskOf(2));
		if (uiSeed % 4 <= 1)
		{
			AssertTrue((pWorld->GetTaskOf(1) != PTA_GetDown) && (pWorld->GetTaskOf(1) != CTA_Leave));
		}
		else
		{
			AssertTrue((pWorld->GetTaskOf(1) == PTA_GetDown) || (pWorld->GetTaskOf(1) == CTA_Leave));
			iDown += (pWorld->GetTaskOf(1) == PTA_GetDown) ? 1 : 0;
			iRan += (pWorld->GetTaskOf(1) == CTA_Leave) ? 1 : 0;
		}
		AssertTrue(pWorld->GetTaskOf(5) != PTA_GetDown);
		iFar += (pWorld->GetTaskOf(5) == CTA_Leave) ? 1 : 0;
		ORoot()->RemoveAll();
	}
	AssertTrue((iDown > ARMS_TRIES / 8) && (iRan > ARMS_TRIES / 8));
	AssertTrue((iFar > ARMS_TRIES / 8) && (iFar < ARMS_TRIES / 2));

	pWorld = MakeArmedWorld(3, WE_Pistol, 1);
	pWorld->mbShotBlocked = true;
	pWorld->GetWeapons()->Shoot(4, 0);
	AssertInt(PTA_GetDown, pWorld->GetTaskOf(2));
	AssertTrue(PassUntilDone(&pWorld, 2, 20));		//It's soon over.
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing in their hands it's up to the world how often one of them doesn't get up.
//
//////////////////////////////////////////////////////////////////////////
static void TestBeaten(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					uiSeed;
	uint16					ui;
	int32					iBeaten;

	iBeaten = 0;
	for (uiSeed = 1; uiSeed <= ARMS_TRIES; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, WE_None, 0);
		pWorld->SetPlace(5, pWorld->GetCreature(5)->sHome);
		pWorld->muiBeatenOf = ((uiSeed & 1) != 0) ? 30 : 0;
		AssertTrue(BeginAbout(&pWorld, 4, PTA_Fight, 0));
		for (ui = 0; (ui < 30) && ((ui < 3) || pWorld->GetFights()->IsFighting(4)); ui++)
		{
			pWorld->NextMinute();
			pWorld->GetSteps()->TakeTurn(&pWorld, 4);
			pWorld->GetSteps()->TakeTurn(&pWorld, 0);
		}
		AssertTrue(((uiSeed & 1) != 0) || (pWorld->GetHurt()->Num() == 0));
		if (pWorld->GetHurt()->Num() != 0)
		{
			AssertInt(1, (int)pWorld->GetHurt()->Num());
			AssertInt(HB_Beaten, pWorld->GetHurt()->Get(0)->uiBy);
			iBeaten++;
		}
		ORoot()->RemoveAll();
	}
	AssertTrue((iBeaten > ARMS_TRIES / 14) && (iBeaten < ARMS_TRIES / 4));
}


//////////////////////////////////////////////////////////////////////////
//
// How many of those with the nerve for it don't stand still for a robber who has that, and whether any are hurt.
//
//////////////////////////////////////////////////////////////////////////
static SArmsSeen RobOften(uint8 uiWeapon, uint8 uiTheirs)
{
	Ptr<CPersonTestWorld>	pWorld;
	SArmsSeen				sSeen;
	SCrime					sCrime;
	uint32					uiSeed;

	memset(&sSeen, 0, sizeof(SArmsSeen));
	for (uiSeed = 1; uiSeed <= ARMS_TRIES; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, uiWeapon, 0);
		pWorld->GetCreature(0)->uiScales = SetScaleSide(0, CSC_Bold, SS_First);
		pWorld->GetPerson(0)->uiScales = 0;
		if (uiTheirs != WE_None)
		{
			AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(0)->uiHousehold, (uint8)(TEST_PIPE + uiTheirs - WE_Pipe), 0));
		}
		sCrime.Init(CRM_Mugging);
		sCrime.uiWho = 4;
		sCrime.uiAgainst = 0;
		pWorld->GetCrimes()->Begin(&sCrime);
		pWorld->GetCrimes()->HoldUp(pWorld->GetCrimes()->Get(0));
		sSeen.iNothing += ((pWorld->GetCrimes()->Num() > 0) && (pWorld->GetCrimes()->Get(0)->uiState == CRS_Refused)) ? 1 : 0;
		sSeen.iHurt += (pWorld->GetHurt()->Find(0) != NULL) ? 1 : 0;
		sSeen.iOthers += (pWorld->GetHurt()->Find(4) != NULL) ? 1 : 0;
		sSeen.iRan += (pWorld->GetTaskOf(4) == CTA_Leave) ? 1 : 0;
		AssertTrue((pWorld->GetTaskOf(0) == PTA_HandOver) || (pWorld->GetHurt()->Num() != 0) || (pWorld->GetCases()->Num() == 1));		//A shot that missed is told of too.
		ORoot()->RemoveAll();
	}
	return sSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// A robber who shows a gun is refused less.  One who picks on somebody with a worse weapon than their own runs, or is hurt.
//
//////////////////////////////////////////////////////////////////////////
static void TestArmedMugging(void)
{
	SArmsSeen	sNone;
	SArmsSeen	sGun;
	SArmsSeen	sTheirs;

	sNone = RobOften(WE_None, WE_None);
	sGun = RobOften(WE_Pistol, WE_None);
	sTheirs = RobOften(WE_Knife, WE_Shotgun);
	gcLogger.Info2("Of ", IntToString(ARMS_TRIES), " bold ones ", IntToString(sNone.iNothing), " refuse a robber with nothing and ", IntToString(sGun.iNothing), " one with a pistol, who shoots ", IntToString(sGun.iHurt), ", and with a shotgun of their own ",
		IntToString(sTheirs.iRan), " robbers run and ", IntToString(sTheirs.iOthers), " are shot", NULL);
	AssertInt(0, sNone.iHurt + sNone.iOthers);
	AssertTrue((sNone.iNothing > sGun.iNothing * 3) && (sGun.iHurt > 0) && (sGun.iHurt < ARMS_TRIES / 10));
	AssertInt(0, sTheirs.iHurt);
	AssertTrue((sTheirs.iRan > ARMS_TRIES / 3) && (sTheirs.iOthers > 0));
	AssertInt(ARMS_TRIES, sTheirs.iRan + sTheirs.iOthers);
}


//////////////////////////////////////////////////////////////////////////
//
// It's in the middle of robbing somebody that the robber's shown a shotgun, and they run or lie hurt from that very turn.
//
//////////////////////////////////////////////////////////////////////////
static void TestRobberTurned(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint32					uiSeed;
	uint16					ui;
	int32					iRan;
	int32					iDown;

	iRan = 0;
	iDown = 0;
	for (uiSeed = 1; uiSeed <= ARMS_TURNED; uiSeed++)
	{
		pWorld = MakeArmedWorld(uiSeed, WE_Knife, 0);
		pWorld->GetCreature(0)->uiScales = SetScaleSide(0, CSC_Bold, SS_First);
		AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(0)->uiHousehold, (uint8)(TEST_PIPE + WE_Shotgun - WE_Pipe), 0));
		sCrime.Init(CRM_Mugging);
		sCrime.uiWho = 4;
		sCrime.uiAgainst = 0;
		pWorld->GetCrimes()->Begin(&sCrime);
		AssertTrue(BeginAbout(&pWorld, 4, PTA_Mug, 0));
		for (ui = 0; (ui < 30) && (pWorld->GetTaskOf(4) == PTA_Mug); ui++)
		{
			pWorld->NextMinute();
			pWorld->GetSteps()->TakeTurn(&pWorld, 4);
		}
		iRan += (pWorld->GetTaskOf(4) == CTA_Leave) ? 1 : 0;
		iDown += ((pWorld->GetHurt()->Find(4) != NULL) && ((pWorld->GetTaskOf(4) == PTA_LieHurt) || pWorld->IsDead(4))) ? 1 : 0;
		ORoot()->RemoveAll();
	}
	AssertTrue((iRan > 0) && (iDown > 0));
	AssertInt(ARMS_TURNED, iRan + iDown);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonWeapons(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestWhoIsArmed();
	TestWhoIsTouched();
	TestShots();
	TestShown();
	TestInHand();
	TestShotHeard();
	TestBeaten();
	TestArmedMugging();
	TestRobberTurned();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
