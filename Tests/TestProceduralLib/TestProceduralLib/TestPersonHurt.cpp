#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "PersonTestWorld.h"


#define HURT_DAYS			56
#define HURT_SEEDS			6
#define HURT_SAVED_DAY		20
#define HURT_OFTEN			15		//Days, for each of them.
#define TEST_MEDIC_ALONG	30		//Where a street medic stands.
#define HURT_MOST_DAYS		20		//That it takes at most until somebody new has come.


//////////////////////////////////////////////////////////////////////////
//
// Everybody who lives here is in one household that has a home, with somebody grown in it.  Whoever's dead, leaving or gone is in none, and
// has no work, partner or move left behind.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWrong(CPersonTestWorld* pcWorld)
{
	CHouseholds*	pcHouseholds;
	uint16			ui;
	uint16			uiWho;
	size			uiAt;
	int32			iWrong;
	int32			iHoused;
	int32			iGrown;
	int32			iPeople;

	pcHouseholds = pcWorld->GetHouseholds();
	iWrong = 0;
	iHoused = 0;
	for (ui = 0; ui < pcHouseholds->NumHouseholds(); ui++)
	{
		iPeople = 0;
		iGrown = 0;
		for (uiWho = pcHouseholds->Get(ui)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = pcHouseholds->GetNext(uiWho))
		{
			iPeople++;
			iGrown += (pcWorld->GetCreature(uiWho)->uiAge >= CAG_Grown) ? 1 : 0;
			iWrong += (pcWorld->GetPerson(uiWho)->uiHousehold != ui) ? 1 : 0;
		}
		iHoused += iPeople;
		iWrong += (iPeople != pcHouseholds->Get(ui)->uiPeople) ? 1 : 0;
		if (pcHouseholds->Get(ui)->uiDwelling == BEHAVIOUR_NONE)
		{
			iWrong += ((iPeople != 0) || (pcHouseholds->Get(ui)->iMoney != 0)) ? 1 : 0;
			continue;
		}
		iWrong += ((iPeople == 0) || (iGrown == 0) || (pcHouseholds->GetDwelling(pcHouseholds->Get(ui)->uiDwelling)->uiHousehold != ui)) ? 1 : 0;
	}
	for (uiWho = 0; uiWho < TEST_PEOPLE; uiWho++)
	{
		iHoused += (pcWorld->GetPerson(uiWho)->uiHousehold == BEHAVIOUR_NONE) ? 1 : 0;
		if (pcWorld->GetCreature(uiWho)->uiLife > CLF_Hurt)
		{
			iWrong += ((pcWorld->GetPerson(uiWho)->uiHousehold != BEHAVIOUR_NONE) || (pcWorld->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) || (pcWorld->GetCouples()->Find(uiWho) != NULL) || (pcWorld->GetCouples()->FindMove(uiWho) != NULL)) ? 1 : 0;
		}
		iWrong += ((pcWorld->GetCreature(uiWho)->uiLife != CLF_Well) != (pcWorld->GetHurt()->Find(uiWho) != NULL)) ? 1 : 0;
	}
	for (uiAt = 0; uiAt < pcWorld->GetCouples()->Num(); uiAt++)
	{
		iWrong += ((pcWorld->GetPerson(pcWorld->GetCouples()->Get(uiAt)->uiWho)->uiHousehold == BEHAVIOUR_NONE) || (pcWorld->GetPerson(pcWorld->GetCouples()->Get(uiAt)->uiOther)->uiHousehold == BEHAVIOUR_NONE)) ? 1 : 0;
	}
	return iWrong + ((iHoused != TEST_PEOPLE) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's alone and has no help dies after two hours, lies there until nobody's come for them, and some days later there's somebody else.
//
//////////////////////////////////////////////////////////////////////////
static void TestDyingAlone(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiDays;

	pWorld = MakePersonTestWorld(3);
	AssertTrue(pWorld->GetBelongings()->Add(1, TEST_RADIO, 4));
	pWorld->GetTies()->Add(5, 4, PTI_Friend, 50, CTR_TimeTogether, 0);
	AssertTrue(pWorld->GetHurt()->GoDown(4, HB_Fall));
	AssertFalse(pWorld->GetHurt()->GoDown(4, HB_Fall));
	AssertFalse(pWorld->GetHurt()->GoDown(3, HB_Fall));		//A baby.
	pWorld->Pass(30);
	AssertInt(PTA_LieHurt, pWorld->GetTaskOf(4));
	AssertInt(HS_Down, pWorld->GetHurt()->Find(4)->uiState);
	AssertInt(HURT_CALLED, pWorld->GetHurt()->Find(4)->uiFlags);
	AssertTrue(pWorld->IsAsleep(4));

	pWorld->Pass(92);
	AssertTrue(pWorld->IsDead(4));
	AssertInt(PTA_BeDead, pWorld->GetTaskOf(4));
	AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(4)->uiHousehold);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHouseholds()->GetDwelling(1)->uiHousehold);
	AssertInt(1, (int)pWorld->GetEstate()->NumDead());
	AssertInt(HB_Fall, pWorld->GetEstate()->FindDead(4)->uiBy);
	AssertInt(1, (int)pWorld->GetLosing()->Num());		//The radio's out in the street.
	AssertInt(0, CountWrong(&pWorld));

	pWorld->Pass(13 * 60);
	AssertTrue(pWorld->IsGone(4));
	AssertInt(-1, pWorld->GetTaskOf(4));
	for (uiDays = 0; (uiDays < HURT_MOST_DAYS) && pWorld->IsGone(4); uiDays++)
	{
		pWorld->Pass(MINUTES_IN_DAY);
		AssertInt(0, CountWrong(&pWorld));
	}
	AssertTrue(uiDays >= 2);
	AssertTrue(uiDays < HURT_MOST_DAYS);
	AssertInt(CLF_Well, pWorld->GetCreature(4)->uiLife);
	AssertTrue(pWorld->GetPerson(4)->uiHousehold != BEHAVIOUR_NONE);
	AssertInt(CAG_Grown, pWorld->GetCreature(4)->uiAge);
	AssertPointer(NULL, pWorld->GetTies()->Find(5, 4));
	AssertInt(1, (int)pWorld->GetEstate()->NumDead());
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A street medic runs to them and keeps them alive.  If no ambulance comes they're up again by themselves in the end, and very ill.
//
//////////////////////////////////////////////////////////////////////////
static void TestFirstAid(void)
{
	static const STimetableEntry	sAlways = { 0, MINUTES_IN_DAY - 1, 0x7f, 0, 0, TIMETABLE_CERTAIN, 0 };
	Ptr<CPersonTestWorld>			pWorld;
	SPlace							sPlace;
	uint16							uiPost;

	pWorld = MakePersonTestWorld(3);
	sPlace.Init(TEST_MEDIC_ALONG, 0);
	uiPost = pWorld->GetWork()->Add(sPlace, &sAlways, 90, PDR_Medical, 0);
	pWorld->GetWork()->Get(uiPost)->uiTask = PTA_StandReady;
	pWorld->GetWork()->Give(5, uiPost);
	pWorld->SetPlace(5, sPlace);
	AssertTrue(BeginTask(&pWorld, 5, PTA_StandReady, ITEM_NONE));
	pWorld->Pass(5);
	AssertTrue(pWorld->GetWork()->IsWorking(5));
	pWorld->GetHurt()->GoDown(4, HB_Fall);
	pWorld->Pass(12);
	AssertInt(PTA_GiveAid, pWorld->GetTaskOf(5));
	AssertInt(5, pWorld->GetHurt()->Find(4)->uiHelper);
	pWorld->Pass(48);
	AssertInt(HS_Kept, pWorld->GetHurt()->Find(4)->uiState);
	pWorld->Pass(2 * 60);
	AssertInt(HS_Kept, pWorld->GetHurt()->Find(4)->uiState);
	AssertInt(PTA_GiveAid, pWorld->GetTaskOf(5));
	pWorld->Pass(7 * 60);
	AssertPointer(NULL, pWorld->GetHurt()->Find(4));
	AssertInt(CLF_Well, pWorld->GetCreature(4)->uiLife);
	AssertInt(WARD_UNWELL, pWorld->GetCreature(4)->uiUnwell);
	AssertTrue(pWorld->GetTaskOf(5) != PTA_GiveAid);
	AssertInt(0, (int)pWorld->GetEstate()->NumDead());
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's at home with them runs to a telephone, and it's known sooner than if nobody were.
//
//////////////////////////////////////////////////////////////////////////
static void TestCallingFor(void)
{
	Ptr<CPersonTestWorld>	pWorld;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetSteps()->Drop(&pWorld, 1);
	pWorld->GetHurt()->GoDown(0, HB_Illness);
	pWorld->NextMinute();
	AssertInt(1, pWorld->GetHurt()->Find(0)->uiCaller);
	AssertInt(PTA_CallAmbulance, pWorld->GetTaskOf(1));
	AssertInt(0, pWorld->GetHurt()->Find(0)->uiFlags);
	pWorld->Pass(7);
	AssertInt(HURT_CALLED, pWorld->GetHurt()->Find(0)->uiFlags);
	AssertInt(BEHAVIOUR_NONE, pWorld->GetHurt()->Find(0)->uiCaller);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Out of a tank they're well, and owe for it.  It's paid off week by week.
//
//////////////////////////////////////////////////////////////////////////
static void TestHealing(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint16					uiOwed;
	int32					iMoney;
	int32					iWeeks;

	pWorld = MakePersonTestWorld(3);
	pWorld->GetHurt()->GoDown(4, HB_Machine);
	pWorld->GetCreature(4)->auiLevels[CN_Hunger] = 3;
	pWorld->GetHurt()->Heal(4);
	AssertInt(CLF_Well, pWorld->GetCreature(4)->uiLife);
	AssertInt(200, pWorld->GetCreature(4)->auiLevels[CN_Hunger]);
	uiOwed = pWorld->GetHouseholds()->Get(1)->uiCareOwed;
	AssertInt(240, uiOwed);
	iMoney = pWorld->GetHouseholds()->Get(1)->iMoney;
	for (iWeeks = 0; (iWeeks < 20) && (pWorld->GetHouseholds()->Get(1)->uiCareOwed != 0); iWeeks++)
	{
		pWorld->GetHouseholds()->Earn(1, 60);
		pWorld->GetHurt()->PayCare(1);
	}
	AssertTrue(iWeeks > 1);
	AssertTrue(iWeeks < 20);
	AssertInt(iMoney + iWeeks * 60 - uiOwed, pWorld->GetHouseholds()->Get(1)->iMoney);
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The first of the parents leaves it all to the other, and after the second the children go together to whoever they're closest to, with what
// there was.
//
//////////////////////////////////////////////////////////////////////////
static void TestOrphans(bool bFriend)
{
	Ptr<CPersonTestWorld>	pWorld;
	CHouseholds*			pcHouseholds;
	int32					iMoney;
	uint16					ui;

	pWorld = MakePersonTestWorld(3);
	pcHouseholds = pWorld->GetHouseholds();
	pWorld->muiStation = 90;
	pWorld->GetCouples()->Add(0, 1, CU_Together);
	pWorld->GetBelongings()->Add(0, TEST_WATCH, 0);
	if (bFriend)
	{
		pWorld->GetTies()->Add(2, 5, PTI_Friend, 20, CTR_TimeTogether, 0);
		pWorld->GetTies()->Add(2, 4, PTI_Friend, 45, CTR_TimeTogether, 0);
	}
	AssertInt(1, pWorld->GetEstate()->FindHeir(0));
	pWorld->GetHurt()->GoDown(0, HB_Illness);
	pWorld->Pass(121);
	AssertTrue(pWorld->IsDead(0));
	AssertInt(3, pcHouseholds->Get(0)->uiPeople);
	AssertPointer(NULL, pWorld->GetCouples()->Find(1));
	AssertTrue(pWorld->GetBelongings()->GetOf(0, 1) == (1 << TEST_WATCH));
	AssertInt(0, CountWrong(&pWorld));

	pWorld->GetHurt()->GoDown(1, HB_Illness);
	iMoney = pcHouseholds->Get(0)->iMoney + pcHouseholds->Get(1)->iMoney;
	pWorld->Pass(121);
	AssertTrue(pWorld->IsDead(1));
	AssertInt(BEHAVIOUR_NONE, pcHouseholds->Get(0)->uiDwelling);
	if (bFriend)
	{
		AssertInt(1, pWorld->GetPerson(2)->uiHousehold);
		AssertInt(1, pWorld->GetPerson(3)->uiHousehold);
		AssertInt(CTI_Family, pWorld->GetTies()->Find(4, 3)->uiKind);
		AssertTrue(pcHouseholds->Get(1)->iMoney > iMoney - 100);
		AssertTrue((pWorld->GetBelongings()->Get(1) & (1 << TEST_WATCH)) != 0);
	}
	else
	{
		for (ui = 2; ui <= 3; ui++)
		{
			AssertInt(CLF_Leaving, pWorld->GetCreature(ui)->uiLife);
			AssertInt(BEHAVIOUR_NONE, pWorld->GetPerson(ui)->uiHousehold);
		}
		pWorld->Pass(6 * 60 + 2);
		AssertTrue(pWorld->IsGone(2));
		AssertTrue(pWorld->IsGone(3));
	}
	AssertInt(0, CountWrong(&pWorld));
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// One who lives alone leaves what's theirs to family elsewhere, and what a friend owed them isn't owed any more.
//
//////////////////////////////////////////////////////////////////////////
static void TestLeavingToFamily(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	CHouseholds*			pcHouseholds;
	int32					iMoney;

	pWorld = MakePersonTestWorld(3);
	pcHouseholds = pWorld->GetHouseholds();
	pWorld->GetBelongings()->Add(1, TEST_PIANO);
	pWorld->GetTies()->Add(4, 5, CTI_Family, 40, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(5, 4, CTI_Family, 40, CTR_TimeTogether, 0);
	pWorld->GetTies()->Add(4, 0, PTI_IsOwed, 40, PTR_Favour, 0);
	pWorld->GetTies()->Add(0, 4, PTI_Owes, 40, PTR_Favour, 0);
	pWorld->GetHurt()->GoDown(4, HB_Fall);
	iMoney = pcHouseholds->Get(1)->iMoney + pcHouseholds->Get(2)->iMoney;
	pWorld->Pass(121);
	AssertTrue(pWorld->IsDead(4));
	AssertInt(BEHAVIOUR_NONE, pcHouseholds->GetDwelling(1)->uiHousehold);
	AssertTrue(pcHouseholds->Get(2)->iMoney > iMoney - 60);
	AssertTrue((pWorld->GetBelongings()->Get(2) & (1 << TEST_PIANO)) != 0);
	AssertInt(PTI_Friend, pWorld->GetTies()->Find(0, 4)->uiKind);
	AssertInt(0, (int)pWorld->GetLosing()->Num());
	pWorld = NULL;
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Eight weeks of several streets where somebody goes down every few days: it's as it should be each day, and goes on the same way once it's
// been loaded from a file.
//
//////////////////////////////////////////////////////////////////////////
static void TestHurtWeeks(void)
{
	Ptr<CPersonTestWorld>	pWorld;
	uint32					auiLarders[TEST_DWELLINGS];
	uint32					auiBins[TEST_DWELLINGS];
	uint32					uiDiary;
	uint32					uiSeed;
	uint16					ui;
	uint16					uiDay;
	int32					iWrong;
	int32					iDied;
	int32					iPass;

	iWrong = 0;
	iDied = 0;
	uiDiary = 0;
	for (uiSeed = 1; uiSeed <= HURT_SEEDS; uiSeed++)
	{
		for (iPass = 0; iPass < ((uiSeed == HURT_SEEDS) ? 2 : 1); iPass++)
		{
			pWorld = OPNMalloc<CPersonTestWorld>(BEHAVIOUR_FILE_NAME, uiSeed);
			ORoot()->Add(pWorld);
			pWorld->GetCouples()->Add(0, 1, CU_Together);
			pWorld->GetTies()->Add(4, 5, PTI_Friend, 60, CTR_TimeTogether, 0);
			pWorld->GetTies()->Add(5, 4, PTI_Friend, 60, CTR_TimeTogether, 0);
			pWorld->muiHurtOneIn = HURT_OFTEN;
			pWorld->muiStation = 90;
			for (uiDay = 0; uiDay < HURT_DAYS; uiDay++)
			{
				pWorld->Pass(MINUTES_IN_DAY);
				iWrong += CountWrong(&pWorld);
				if (uiDay == HURT_SAVED_DAY)
				{
					WriteBehaviourFile(pWorld);		//Which begins chance again, and so in both of them.
				}
				if ((iPass == 1) && (uiDay == HURT_SAVED_DAY))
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
					gcObjects.AddConstructor<CStepQueue>();
					pWorld = ReadBehaviourFile();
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
					pWorld->muiHurtOneIn = HURT_OFTEN;
					pWorld->muiStation = 90;
				}
				pWorld->muiDiary = (uiDay == HURT_SAVED_DAY) ? 0 : pWorld->muiDiary;
			}
			iDied += (iPass == 0) ? (int32)pWorld->GetEstate()->NumDead() : 0;
			if (iPass == 1)
			{
				AssertTrue(uiDiary == pWorld->muiDiary);
			}
			uiDiary = pWorld->muiDiary;
			pWorld = NULL;
			RestartObjects();
		}
	}
	gcLogger.Info2(IntToString(iDied), " died in ", IntToString(HURT_SEEDS), " streets in ", IntToString(HURT_DAYS), " days, and ", IntToString(iWrong), " times something was wrong", NULL);
	AssertInt(0, iWrong);
	AssertTrue(iDied > 2 * TEST_PEOPLE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestPersonHurt(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestDyingAlone();
	TestFirstAid();
	TestCallingFor();
	TestHealing();
	TestOrphans(true);
	TestOrphans(false);
	TestLeavingToFamily();
	TestHurtWeeks();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}
