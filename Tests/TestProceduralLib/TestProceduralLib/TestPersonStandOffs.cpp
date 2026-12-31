#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "StandardLib/Objects.h"
#include "PersonTestWorld.h"
#include "TestLib/Assert.h"


#define LAW_TRIES		120
#define LAW_ALONG		12		//How far along the street it is.
#define LAW_STATION		30		//Where the police are.
#define LAW_MOST		3000	//Minutes that it takes at most, with all the times that they get away.
#define LAW_OFFICER		5
#define LAW_SUSPECT		4
#define LAW_ENFORCER	0


//What came of all of them.
struct SLawSeen
{
	int32	iCaught;
	int32	iShot;			//Whoever the police came for.
	int32	iOfficers;		//Of theirs who were hurt,
	int32	iEnforcers;		//and these.
	int32	iGotAway;
	int32	iCameBack;		//Whom the police came for again.
	int32	iKeptBack;		//How often an officer did.
	int32	iCame;			//How often an enforcer did.
	int32	iRan;			//Minutes that an enforcer did, which they never do.
	int32	iTooNear;		//Minutes that an officer was near a heavy gun.
};


//////////////////////////////////////////////////////////////////////////
//
// One of the police is at work, and an enforcer if there's to be one.  Somebody's out in the street with a weapon, and a child's by them.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CPersonTestWorld> MakeLawWorld(uint32 uiSeed, uint8 uiWeapon, bool bEnforcer)
{
	static const STimetableEntry	sAlways = { 0, MINUTES_IN_DAY - 1, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>			pWorld;
	SPlace							sPlace;
	uint16							uiPost;

	pWorld = MakePersonTestWorld(uiSeed);
	pWorld->SetTime(1, 9 * 60);
	pWorld->GetHouseholdOf(LAW_SUSPECT)->iMoney = 5000;
	pWorld->GetPerson(1)->uiScales = 0;		//Honest.
	sPlace.Init(LAW_STATION, 0);
	uiPost = pWorld->GetWork()->Add(sPlace, &sAlways, 100, PDR_Police, 0);
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_Patrol;
	pWorld->GetWork()->Give(LAW_OFFICER, uiPost);
	pWorld->GetPerson(LAW_OFFICER)->uiDress = PDR_Police;
	pWorld->SetPlace(LAW_OFFICER, sPlace);
	AssertTrue(BeginTask(&pWorld, LAW_OFFICER, PTA_Patrol, ITEM_NONE));
	if (bEnforcer)
	{
		uiPost = pWorld->GetWork()->Add(sPlace, &sAlways, 100, PDR_Enforcer, 0);
		pWorld->GetWork()->Get(uiPost)->uiTask = PTA_StandReady;
		pWorld->GetWork()->Give(LAW_ENFORCER, uiPost);
		pWorld->GetPerson(LAW_ENFORCER)->uiDress = PDR_Enforcer;
		pWorld->SetPlace(LAW_ENFORCER, sPlace);
		AssertTrue(BeginTask(&pWorld, LAW_ENFORCER, PTA_StandReady, ITEM_NONE));
	}
	sPlace.Init(LAW_ALONG, 0);
	pWorld->SetPlace(LAW_SUSPECT, sPlace);
	pWorld->SetPlace(2, sPlace);
	if (uiWeapon != WE_None)
	{
		AssertTrue(pWorld->GetBelongings()->Add(pWorld->GetPerson(LAW_SUSPECT)->uiHousehold, (uint8)(TEST_PIPE + uiWeapon - WE_Pipe), LAW_SUSPECT));
	}
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody has told of them, and it goes on until it's over.  No child is ever hurt by it.
//
//////////////////////////////////////////////////////////////////////////
static void GoAfter(Ptr<CPersonTestWorld> pWorld, uint8 uiKind, SLawSeen* psSeen)
{
	uint16	ui;
	uint16	uiTask;
	size	uiHurt;
	uint8	uiWeapon;
	bool	bKept;
	bool	bCame;
	bool	bCaught;
	bool	bAgain;

	uiWeapon = pWorld->GetWeapons()->Get(LAW_SUSPECT);
	pWorld->GetCases()->AddReport(LAW_SUSPECT, 1, uiKind, 1);
	AssertInt(1, pWorld->GetCases()->Num());
	pWorld->GetCases()->Get(0)->uiState = CS_Told;
	bKept = false;
	bCame = false;
	bCaught = false;
	bAgain = false;
	for (ui = 0; (ui < LAW_MOST) && !bCaught && (pWorld->GetCases()->Num() > 0) && (pWorld->GetCreature(LAW_SUSPECT)->uiLife == CLF_Well); ui++)
	{
		pWorld->Pass(1);
		bCaught = pWorld->GetCases()->FindOf(LAW_SUSPECT, CS_Caught) != NULL;
		bAgain = bAgain || ((pWorld->GetCases()->Num() > 0) && (pWorld->GetCases()->Get(0)->uiTries > 0) && (pWorld->GetCases()->Get(0)->uiState == CS_Sent));
		bKept = bKept || (pWorld->GetTaskOf(LAW_OFFICER) == PTA_KeepBack);
		uiTask = (uint16)pWorld->GetTaskOf(LAW_ENFORCER);
		bCame = bCame || (uiTask == PTA_Enforce);
		psSeen->iRan += ((pWorld->GetPerson(LAW_ENFORCER)->uiDress == PDR_Enforcer) && (uiTask == PTA_Arrest)) ? 1 : 0;
		psSeen->iTooNear += (!bCaught && (pWorld->GetTaskOf(LAW_SUSPECT) == PTA_HoldOut) && (pWorld->GetSteps()->Get(LAW_OFFICER)->uiStep > 0) && (pWorld->GetPlace(LAW_OFFICER).uiLow == pWorld->GetPlace(LAW_SUSPECT).uiLow)) ? 1 : 0;
	}
	AssertTrue(ui < LAW_MOST);
	for (uiHurt = 0; uiHurt < pWorld->GetHurt()->Num(); uiHurt++)
	{
		AssertTrue((pWorld->GetHurt()->Get(uiHurt)->uiBy == HB_Leaves) || (pWorld->GetCreature(pWorld->GetHurt()->Get(uiHurt)->uiWho)->uiAge >= CAG_Grown));
	}
	psSeen->iCaught += bCaught ? 1 : 0;
	psSeen->iShot += (pWorld->GetCreature(LAW_SUSPECT)->uiLife != CLF_Well) ? 1 : 0;
	psSeen->iGotAway += (!bCaught && (pWorld->GetCases()->Num() == 0) && (pWorld->GetCreature(LAW_SUSPECT)->uiLife == CLF_Well)) ? 1 : 0;
	psSeen->iOfficers += (pWorld->GetCreature(LAW_OFFICER)->uiLife != CLF_Well) ? 1 : 0;
	psSeen->iEnforcers += ((pWorld->GetPerson(LAW_ENFORCER)->uiDress == PDR_Enforcer) && (pWorld->GetCreature(LAW_ENFORCER)->uiLife != CLF_Well)) ? 1 : 0;
	psSeen->iCameBack += bAgain ? 1 : 0;
	psSeen->iKeptBack += bKept ? 1 : 0;
	psSeen->iCame += bCame ? 1 : 0;
	if (bCaught && (uiWeapon != WE_None))
	{
		AssertInt(WE_None, pWorld->GetWeapons()->Get(LAW_SUSPECT));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SLawSeen GoAfterOften(uint8 uiWeapon, uint8 uiKind, bool bEnforcer)
{
	Ptr<CPersonTestWorld>	pWorld;
	SLawSeen				sSeen;
	uint32					uiSeed;

	memset(&sSeen, 0, sizeof(SLawSeen));
	for (uiSeed = 1; uiSeed <= LAW_TRIES; uiSeed++)
	{
		pWorld = MakeLawWorld(uiSeed, uiWeapon, bEnforcer);
		GoAfter(pWorld, uiKind, &sSeen);
		pWorld = NULL;
		ORoot()->RemoveAll();
	}
	gcLogger.Info2("Of ", IntToString(LAW_TRIES), " with weapon ", IntToString(uiWeapon), bEnforcer ? ", and an enforcer to send, " : ", ", IntToString(sSeen.iCaught), " were caught, ", IntToString(sSeen.iShot), " were shot and ", IntToString(sSeen.iGotAway), " got away; ",
		IntToString(sSeen.iOfficers), " officers and ", IntToString(sSeen.iEnforcers), " enforcers were hurt; ", IntToString(sSeen.iKeptBack), " officers kept back, and ", IntToString(sSeen.iCame), " enforcers came", NULL);
	AssertInt(0, sSeen.iRan);
	AssertInt(0, sSeen.iTooNear);
	return sSeen;
}


//////////////////////////////////////////////////////////////////////////
//
// An officer brings in whoever has nothing, and mostly whoever has a knife or a pistol.  They only shoot at somebody who shoots.
//
//////////////////////////////////////////////////////////////////////////
static void TestOfficers(void)
{
	SLawSeen	sNone;
	SLawSeen	sKnife;
	SLawSeen	sPistol;

	sNone = GoAfterOften(WE_None, CK_Mugging, false);
	sKnife = GoAfterOften(WE_Knife, CK_Wounding, false);
	sPistol = GoAfterOften(WE_Pistol, CK_Gun, false);
	AssertInt(0, sNone.iShot + sNone.iOfficers + sNone.iKeptBack);
	AssertTrue(sNone.iCaught > LAW_TRIES * 8 / 10);
	AssertInt(0, sKnife.iShot + sKnife.iKeptBack);
	AssertTrue(sKnife.iCaught > LAW_TRIES * 7 / 10);
	AssertTrue((sPistol.iShot > 0) && (sPistol.iShot < LAW_TRIES / 3));
	AssertTrue((sPistol.iOfficers > 0) && (sPistol.iOfficers < LAW_TRIES / 3));
	AssertTrue(sPistol.iCaught > LAW_TRIES / 2);
	AssertInt(0, sPistol.iKeptBack);
}


//////////////////////////////////////////////////////////////////////////
//
// Officers can't do anything about a heavy gun, and with nobody else to send whoever has it gets away for now, and they come for them again.  An enforcer stops
// them.
//
//////////////////////////////////////////////////////////////////////////
static void TestEnforcers(void)
{
	SLawSeen	sAlone;
	SLawSeen	sWith;
	uint8		uiWeapon;

	for (uiWeapon = WE_Shotgun; uiWeapon <= WE_Automatic; uiWeapon++)
	{
		sAlone = GoAfterOften(uiWeapon, CK_Killing, false);
		sWith = GoAfterOften(uiWeapon, CK_Killing, true);
		AssertTrue(sAlone.iKeptBack > LAW_TRIES / 2);
		AssertInt(0, sAlone.iCame + sWith.iEnforcers);
		AssertTrue(sAlone.iGotAway > LAW_TRIES / 5);		//The others are caught in bed some other time.
		AssertInt(0, sAlone.iShot);
		AssertTrue(sAlone.iCameBack > LAW_TRIES / 2);
		AssertTrue(sWith.iCame > LAW_TRIES / 2);
		AssertTrue(sWith.iCaught + sWith.iShot > LAW_TRIES * 9 / 10);
		AssertTrue((sWith.iCaught > LAW_TRIES / 5) && (sWith.iShot > LAW_TRIES / 5));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They came to work in what they wear at home, and are sent out in what they should be.
//
//////////////////////////////////////////////////////////////////////////
static void TestDressed(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					ui;

	pWorld = MakeLawWorld(3, WE_Automatic, true);
	pWorld->GetPerson(LAW_OFFICER)->uiDress = PDR_Home;
	pWorld->GetPerson(LAW_ENFORCER)->uiDress = PDR_Home;
	pWorld->GetCases()->AddReport(LAW_SUSPECT, 1, CK_Killing, 1);
	pWorld->GetCases()->Get(0)->uiState = CS_Told;
	pWorld->Pass(2);
	AssertInt(PDR_Police, pWorld->GetPerson(LAW_OFFICER)->uiDress);
	AssertInt(PDR_Home, pWorld->GetPerson(LAW_ENFORCER)->uiDress);
	for (ui = 0; (ui < LAW_MOST) && (pWorld->GetTaskOf(LAW_ENFORCER) != PTA_Enforce); ui++)
	{
		pWorld->Pass(1);
	}
	AssertInt(PTA_Enforce, pWorld->GetTaskOf(LAW_ENFORCER));
	AssertInt(PDR_Enforcer, pWorld->GetPerson(LAW_ENFORCER)->uiDress);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


/** An officer who's badly hurt on the way isn't left with it: it's for somebody else of the police at once. */
static void TestHandedBack(void)
{
	Ptr<CPersonTestWorld>	pWorld;

	pWorld = MakeLawWorld(3, WE_None, false);
	pWorld->GetCases()->AddReport(LAW_SUSPECT, 1, CK_Killing, 1);
	pWorld->GetCases()->Get(0)->uiState = CS_Told;
	pWorld->Pass(2);
	AssertInt(CS_Sent, pWorld->GetCases()->Get(0)->uiState);
	AssertInt(LAW_OFFICER, pWorld->GetCases()->Get(0)->uiOfficer);
	AssertTrue(pWorld->GetHurt()->GoDown(LAW_OFFICER, HB_Shot));
	pWorld->Pass(1);
	AssertInt(1, pWorld->GetCases()->Num());
	AssertInt(CS_Told, pWorld->GetCases()->Get(0)->uiState);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetCases()->Get(0)->uiOfficer);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing brings an enforcer down but an automatic, held on them for long.
//
//////////////////////////////////////////////////////////////////////////
static void TestArmour(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCase*					psCase;
	uint16					ui;
	uint8					uiWeapon;

	pWorld = MakeLawWorld(3, WE_Automatic, true);
	pWorld->Pass(5);
	for (uiWeapon = WE_None; uiWeapon < WE_Num; uiWeapon++)
	{
		for (ui = 0; ui < 50; ui++)
		{
			AssertFalse(pWorld->GetWeapons()->Wound(LAW_ENFORCER, uiWeapon, LAW_SUSPECT, 0));
		}
	}
	pWorld->GetCases()->AddReport(LAW_SUSPECT, 1, CK_Killing, 1);
	psCase = pWorld->GetCases()->Get(0);
	psCase->uiState = CS_Told;
	psCase->uiStand = SO_HoldsOut;
	psCase->uiStood = pWorld->GetNow();
	psCase->uiEnforcer = LAW_ENFORCER;
	psCase->uiHeldOn = 3;
	for (ui = 0; ui < 50; ui++)
	{
		AssertFalse(pWorld->GetWeapons()->Wound(LAW_ENFORCER, WE_Automatic, LAW_SUSPECT, 0));
	}
	psCase->uiHeldOn = 10;
	for (ui = 0; ui < 50; ui++)
	{
		AssertFalse(pWorld->GetWeapons()->Wound(LAW_ENFORCER, WE_Shotgun, LAW_SUSPECT, 0));
	}
	for (ui = 0; (ui < 50) && !pWorld->GetWeapons()->Wound(LAW_ENFORCER, WE_Automatic, LAW_SUSPECT, 0); ui++)
	{
	}
	AssertTrue(ui < 50);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// It only comes to anything if somebody sees it, and mostly not if they can't say who it was.  Whoever shoots a robber is fined.
//
//////////////////////////////////////////////////////////////////////////
static void TestWhoTells(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	SCrime					sCrime;
	uint32					uiSeed;
	int32					iTold;
	int32					iMoney;

	iTold = 0;
	for (uiSeed = 1; uiSeed <= LAW_TRIES; uiSeed++)
	{
		pWorld = MakeLawWorld(uiSeed, WE_Pistol, false);
		pWorld->muiWitness = (uint16)((uiSeed % 3 == 0) ? BEHAVIOUR_NONE : 1);
		pWorld->mbSmuggled = uiSeed % 3 == 1;
		AssertTrue(pWorld->GetWeapons()->Wound(0, WE_Pistol, LAW_SUSPECT, 1));
		AssertTrue(pWorld->GetCases()->Num() <= 1);
		AssertTrue((uiSeed % 3 != 0) || (pWorld->GetCases()->Num() == 0));
		AssertTrue((uiSeed % 3 != 2) || (pWorld->GetCases()->Num() == 1));
		iTold += ((uiSeed % 3 == 1) && (pWorld->GetCases()->Num() == 1)) ? 1 : 0;
		if (pWorld->GetCases()->Num() == 1)
		{
			AssertInt(pWorld->IsDead(0) ? CK_Killing : CK_Wounding, pWorld->GetCases()->Get(0)->uiKind);
			AssertInt(LAW_SUSPECT, pWorld->GetCases()->Get(0)->uiWho);
		}
		pWorld = NULL;
		ORoot()->RemoveAll();
	}
	AssertTrue((iTold > LAW_TRIES / 3 / 5) && (iTold < LAW_TRIES / 3 * 4 / 5));

	pWorld = MakeLawWorld(3, WE_Pistol, false);
	pWorld->muiWitness = 1;
	sCrime.Init(CRM_Mugging);
	sCrime.uiWho = 0;
	sCrime.uiAgainst = LAW_SUSPECT;
	sCrime.uiUntil = (uint16)(pWorld->GetNow() + 60);
	sCrime.sPlace = pWorld->GetPlace(LAW_SUSPECT);
	pWorld->GetCrimes()->Begin(&sCrime);
	AssertTrue(pWorld->GetWeapons()->Wound(0, WE_Pistol, LAW_SUSPECT, 1));
	AssertInt(1, pWorld->GetCases()->Num());
	AssertInt(CK_Defence, pWorld->GetCases()->Get(0)->uiKind);
	pWorld->GetCases()->Get(0)->uiOfficer = LAW_OFFICER;
	pWorld->GetCases()->Get(0)->uiState = CS_Sent;
	pWorld->GetCases()->Get(0)->uiStand = SO_GivesUp;		//They come along.
	iMoney = pWorld->GetHouseholdOf(LAW_SUSPECT)->iMoney;
	AssertFalse(pWorld->GetCases()->Catch(LAW_OFFICER, LAW_SUSPECT));
	AssertInt(0, pWorld->GetCases()->Num());
	AssertInt(iMoney - 120, pWorld->GetHouseholdOf(LAW_SUSPECT)->iMoney);
	AssertInt(WE_None, pWorld->GetWeapons()->Get(LAW_SUSPECT));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's caught for something else keeps a knife, or a pistol that's on the register.
//
//////////////////////////////////////////////////////////////////////////
static void TestWeaponsTaken(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint8					uiWeapon;

	for (uiWeapon = WE_Pipe; uiWeapon < WE_Num; uiWeapon++)
	{
		pWorld = MakeLawWorld(3, uiWeapon, false);
		pWorld->GetStandOffs()->TakeWeapons(1, CK_Killing);
		AssertInt(uiWeapon, pWorld->GetWeapons()->Get(LAW_SUSPECT));
		pWorld->GetStandOffs()->TakeWeapons(LAW_SUSPECT, CK_ShopTheft);
		AssertInt(IsHeavyWeapon(uiWeapon) ? (uint8)WE_None : uiWeapon, pWorld->GetWeapons()->Get(LAW_SUSPECT));
		pWorld->mbSmuggled = true;
		pWorld->GetStandOffs()->TakeWeapons(LAW_SUSPECT, CK_ShopTheft);
		AssertInt(WE_None, pWorld->GetWeapons()->Get(LAW_SUSPECT));
		pWorld = NULL;
		ORoot()->RemoveAll();

		pWorld = MakeLawWorld(3, uiWeapon, false);
		pWorld->GetStandOffs()->TakeWeapons(LAW_SUSPECT, CK_Gun);
		AssertInt(WE_None, pWorld->GetWeapons()->Get(LAW_SUSPECT));
		pWorld = NULL;
		ORoot()->RemoveAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonStandOffs(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestWeaponsTaken();
	TestWhoTells();
	TestDressed();
	TestHandedBack();
	TestArmour();
	TestOfficers();
	TestEnforcers();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
