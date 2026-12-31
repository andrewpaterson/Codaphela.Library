#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "CreatureTestWorld.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureNeeds(void)
{
	uint8	uiScales;

	//A child is bored faster than an old one, and the lively faster than the quiet.
	AssertTrue(GetCreatureFall(CN_Fun, CAG_Child, 0) > GetCreatureFall(CN_Fun, CAG_Old, 0));
	AssertInt(gasCreatureNeeds[CN_Hunger].uiFall, GetCreatureFall(CN_Hunger, CAG_Grown, 0));
	uiScales = SetScaleSide(0, CSC_Lively, SS_First);
	AssertTrue(GetCreatureFall(CN_Fun, CAG_Grown, uiScales) > GetCreatureFall(CN_Fun, CAG_Grown, 0));
	uiScales = SetScaleSide(0, CSC_Sociable, SS_Second);
	AssertTrue(GetCreatureFall(CN_Company, CAG_Grown, uiScales) < GetCreatureFall(CN_Company, CAG_Grown, 0));
	AssertInt(0, GetCreatureFall(CN_Safety, CAG_Grown, uiScales));

	//Six hours of an ordinary bed's 240 in eight make up for a day, and a child needs more.
	AssertInt(6 * 240 / 8, 18 * GetCreatureFall(CN_Tiredness, CAG_Grown, 0));
	AssertInt(6 * 240 / 8, 18 * GetCreatureFall(CN_Tiredness, CAG_Teen, 0));
	AssertInt(6 * 240 / 8, 18 * GetCreatureFall(CN_Tiredness, CAG_Old, 0));
	AssertInt(16, GetCreatureFall(CN_Tiredness, CAG_Child, 0));

	//A night goes past midnight, is an owl's later, and a child's sooner.
	AssertFalse(IsCreaturesNight(CAG_Grown, 0, 24 * 60 - 1));
	AssertTrue(IsCreaturesNight(CAG_Grown, 0, 0));
	AssertTrue(IsCreaturesNight(CAG_Grown, 0, 6 * 60 + 14));
	AssertFalse(IsCreaturesNight(CAG_Grown, 0, 6 * 60 + 15));
	AssertFalse(IsCreaturesNight(CAG_Grown, NIGHT_OWL, 2 * 60 - 1));
	AssertTrue(IsCreaturesNight(CAG_Grown, NIGHT_OWL, 8 * 60));
	AssertTrue(IsCreaturesNight(CAG_Child, 0, 20 * 60));

	//The same tiredness counts for more at night, and none for nothing.
	AssertTrue(GetTirednessUrgency(60, true) > 60);
	AssertInt(7, GetTirednessUrgency(60, false));
	AssertInt(0, GetTirednessUrgency(0, true));

	//The bold mind less.
	AssertTrue(GetSafetyUrgency(120, SetScaleSide(0, CSC_Bold, SS_First)) < GetSafetyUrgency(120, 0));
	AssertTrue(GetSafetyUrgency(120, SetScaleSide(0, CSC_Bold, SS_Second)) > GetSafetyUrgency(120, 0));
	AssertInt(0, GetSafetyUrgency(NEED_MET, 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureTasks(void)
{
	uint16	ui;

	for (ui = 0; ui < CTA_Num; ui++)
	{
		AssertTrue(IsTaskSound(&gasCreatureTasks[ui]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureTies(void)
{
	Ptr<CTieTable>	pTies;
	SCreatureTie*	psTie;
	uint16			ui;
	int				iTies;

	pTies = OPMalloc<CTieTable>((uint16)20);
	ORoot()->Add(pTies);
	AssertNull(pTies->Find(1, 2));
	AssertInt(0, pTies->GetFeeling(1, 2));
	AssertTrue(pTies->Add(1, 2, CTI_Family, 5, CTR_None, 300));
	AssertInt(5, pTies->GetFeeling(1, 2));
	AssertInt(0, pTies->GetFeeling(2, 1));
	AssertInt(300 - 256, pTies->Find(1, 2)->uiMet);

	//Family is kept however little it's felt for, and the weakest of the rest makes room.
	for (ui = 3; ui < 10; ui++)
	{
		AssertTrue(pTies->Add(1, ui, CTI_Own, (int8)((ui == 6) ? -12 : ui * 5), CTR_TimeTogether, 1));
	}
	AssertFalse(pTies->Add(1, 15, CTI_Own, 10, CTR_TimeTogether, 1));
	AssertTrue(pTies->Add(1, 15, CTI_Own, -30, CTR_Quarrel, 1));
	AssertNull(pTies->Find(1, 6));
	AssertNotNull(pTies->Find(1, 2));
	AssertInt(-30, pTies->GetFeeling(1, 15));

	//It moves no further than it can, and a reason's only one for the way it went.
	AssertInt(-20, pTies->Change(1, 15, 10, CTR_TimeTogether, 9));
	AssertInt(CTR_Quarrel, pTies->Find(1, 15)->uiReason);
	AssertInt(9, pTies->Find(1, 15)->uiMet);
	AssertInt(-TIE_MOST, pTies->Change(1, 15, -120, CTR_Fight, 9));
	AssertInt(CTR_Fight, pTies->Find(1, 15)->uiReason);
	AssertInt(0, pTies->Change(1, 19, 50, CTR_TimeTogether, 9));
	pTies->Remove(1, 15);
	AssertNull(pTies->Find(1, 15));

	//They're walked without the ones they haven't, and one may go on the way.
	AssertNull(pTies->GetFirst(19));
	iTies = 0;
	for (psTie = pTies->GetFirst(1); psTie != NULL; psTie = pTies->GetNext(1, psTie))
	{
		AssertTrue(pTies->Find(1, psTie->uiWho) == psTie);
		iTies++;
		if (iTies == 1)
		{
			pTies->Remove(1, 2);
		}
	}
	AssertInt(TIES_EACH - 1, iTies);
	AssertTrue(pTies->GetFirst(1) != pTies->Get(1, 0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// They're a year older on their birthday, and not before.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureBirthdays(void)
{
	Ptr<CCreatureTestWorld>	pWorld;

	pWorld = MakeCreatureTestWorld(3);
	pWorld->GetCreature(0)->uiBorn = 10 * DAYS_IN_YEAR - 3;
	pWorld->SetTime(0, 0);
	AssertInt(9, pWorld->GetYears(0));
	AssertInt(3, pWorld->GetDaysToBirthday(0));
	pWorld->SetTime(2, 0);
	AssertInt(9, pWorld->GetYears(0));
	AssertInt(1, pWorld->GetDaysToBirthday(0));
	pWorld->SetTime(3, 0);
	AssertInt(10, pWorld->GetYears(0));
	AssertInt(0, pWorld->GetDaysToBirthday(0));
	pWorld->SetTime(4, 0);
	AssertInt(10, pWorld->GetYears(0));
	AssertInt(DAYS_IN_YEAR - 1, pWorld->GetDaysToBirthday(0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Some days go by as days do, and the same way each time.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureDays(void)
{
	Ptr<CCreatureTestWorld>	pWorld;
	uint32					uiDiary;
	uint16					uiDay;
	uint16					ui;
	int						iSlept;

	pWorld = MakeCreatureTestWorld(3);
	for (uiDay = 0; uiDay < 4; uiDay++)
	{
		pWorld->Pass(MINUTES_IN_DAY);
		for (ui = 0; ui < TEST_CREATURES; ui++)
		{
			AssertTrue(pWorld->GetCreature(ui)->auiLevels[CN_Hunger] > 40);
			AssertTrue(pWorld->GetCreature(ui)->auiLevels[CN_Toilet] > ((ui == 2) ? 0 : 20));
		}
	}
	for (ui = 0; ui < TEST_CREATURES; ui++)
	{
		iSlept = pWorld->GetMinutes(ui, CTA_Sleep) / 4;
		if (ui == 2)
		{
			AssertInt(0, iSlept);  //Nothing's a baby's own doing.
			continue;
		}
		AssertTrue((iSlept > 5 * 60) && (iSlept < 12 * 60));
		AssertTrue((pWorld->GetMinutes(ui, CTA_Eat) / 4 >= 20) && (pWorld->GetMinutes(ui, CTA_Eat) / 4 < 120));
		AssertTrue(pWorld->GetMinutes(ui, CTA_Wash) > 0);
		AssertTrue(pWorld->GetMinutes(ui, CTA_Relieve) > 0);
		AssertTrue(pWorld->GetMinutes(ui, CTA_Play) > 0);
	}
	AssertTrue(pWorld->GetMinutes(0, CTA_Tend) + pWorld->GetMinutes(1, CTA_Tend) > 60);
	AssertInt(0, pWorld->GetMinutes(3, CTA_Tend) + pWorld->GetMinutes(4, CTA_Tend));
	AssertTrue(pWorld->GetMinutes(3, CTA_SeekOut) > 0);
	uiDiary = pWorld->muiDiary;
	ORoot()->RemoveAll();

	pWorld = MakeCreatureTestWorld(3);
	pWorld->Pass(4 * MINUTES_IN_DAY);
	AssertTrue(uiDiary == pWorld->muiDiary);
	ORoot()->RemoveAll();

	pWorld = MakeCreatureTestWorld(4);
	pWorld->Pass(4 * MINUTES_IN_DAY);
	AssertFalse(uiDiary == pWorld->muiDiary);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Someone they avoid comes near and they get away, saying who from.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureAvoids(void)
{
	Ptr<CCreatureTestWorld>	pWorld;
	SPlace					sPlace;
	SWant					sWant;

	pWorld = MakeCreatureTestWorld(3);
	pWorld->GetCreature(0)->uiScales = 0;
	sPlace.Init(40, 0);
	pWorld->SetPlace(0, sPlace);
	pWorld->SetPlace(1, sPlace);
	pWorld->SetPlace(5, sPlace);
	pWorld->NextMinute();
	pWorld->TakeTurn(0);
	pWorld->TakeTurn(1);
	AssertTrue(pWorld->GetCreature(0)->auiLevels[CN_Safety] < 160);
	AssertInt(NEED_MET, pWorld->GetCreature(1)->auiLevels[CN_Safety]);
	AssertInt(CTA_Leave, pWorld->GetTaskOf(0));
	AssertInt(BL_Reaction, pWorld->GetSteps()->Get(0)->sWant.sReason.uiLevel);
	AssertInt(5, pWorld->GetThem(0));
	AssertTrue(pWorld->GetTaskOf(1) != CTA_Leave);

	//It breaks in on what they were doing, and they don't care for what's offered beside them.
	pWorld->NextMinute();
	pWorld->SetPlace(5, pWorld->GetOffers()->Get(0)->sPlace);
	AssertInt(-70, pWorld->GetLiking(0, 0));
	AssertInt(0, pWorld->GetLiking(1, 0));

	//At home at night the dark doesn't matter, but far along the street it does.
	pWorld->SetTime(1, 60);
	sPlace.Init(TEST_CREATURE_DARK + 5, 0);
	pWorld->SetPlace(4, sPlace);
	pWorld->GetCreature(4)->uiScales = SetScaleSide(0, CSC_Bold, SS_Second);
	pWorld->NextMinute();
	pWorld->TakeTurn(4);
	sWant.Init();
	pWorld->FindWant(4, &sWant);
	AssertInt(CTA_GoHome, sWant.uiTask);
	AssertInt(CN_Safety, sWant.sReason.uiWhat);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Time together is worth something to both, and the hot-tempered fall out in
// the end.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreatureCompany(void)
{
	Ptr<CCreatureTestWorld>	pWorld;
	SWant					sWant;
	int						i;
	int						iWorst;

	pWorld = MakeCreatureTestWorld(3);
	pWorld->GetCreature(0)->uiScales = SetScaleSide(0, CSC_Calm, SS_Second);
	pWorld->GetCreature(1)->uiScales = 0;
	iWorst = TIE_MOST;
	for (i = 0; i < 80; i++)
	{
		pWorld->GetCreature(0)->auiLevels[CN_Company] = 20;
		pWorld->GetCreature(1)->auiLevels[CN_Company] = 20;
		sWant.Init(CTA_SeekOut, 100, ITEM_NONE, BL_Tie, CN_Company, 1);
		AssertTrue(pWorld->GetSteps()->Begin(0, &sWant));
		do
		{
			pWorld->NextMinute();
		}
		while (pWorld->GetSteps()->TakeTurn(0) == ST_Doing);
		AssertInt(20 + CREATURE_COMPANY, pWorld->GetCreature(0)->auiLevels[CN_Company]);
		AssertInt(20 + CREATURE_COMPANY, pWorld->GetCreature(1)->auiLevels[CN_Company]);
		iWorst = (pWorld->GetTies()->GetFeeling(0, 1) < iWorst) ? pWorld->GetTies()->GetFeeling(0, 1) : iWorst;
	}
	AssertTrue(iWorst < 60 + 80 * 2 - 24);
	AssertInt(pWorld->GetTies()->GetFeeling(0, 1), pWorld->GetTies()->GetFeeling(1, 0));

	//A sleeper isn't sought out.
	sWant.Init(CTA_Sleep, 200, 4, BL_Need, CN_Tiredness, BEHAVIOUR_NONE);
	pWorld->SetTime(5, 60);
	for (i = 0; i < CN_Num; i++)
	{
		pWorld->GetCreature(1)->auiLevels[i] = (uint8)((i == CN_Tiredness) ? 100 : NEED_MET);
	}
	AssertTrue(pWorld->CanSeekOut(0, 1));
	AssertTrue(pWorld->GetSteps()->Begin(1, &sWant));
	pWorld->Pass(6);
	AssertTrue(pWorld->IsAsleep(1));
	AssertFalse(pWorld->CanSeekOut(0, 1));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a family are a little alike, and most are neither way on most.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreaturePersonality(void)
{
	Ptr<CCreatureTestWorld>	pWorld;
	int						i;
	int						iAlike;
	int						iNeither;
	uint8					ui;

	pWorld = MakeCreatureTestWorld(3);
	iAlike = 0;
	iNeither = 0;
	for (i = 0; i < 200; i++)
	{
		pWorld->MakePersonality(0, BEHAVIOUR_NONE);
		pWorld->MakePersonality(1, 0);
		for (ui = 0; ui < CSC_Num; ui++)
		{
			iNeither += (GetScaleSide(pWorld->GetCreature(0)->uiScales, ui) == SS_Neither) ? 1 : 0;
			iAlike += ((GetScaleSide(pWorld->GetCreature(0)->uiScales, ui) != SS_Neither) && (GetScaleSide(pWorld->GetCreature(0)->uiScales, ui) == GetScaleSide(pWorld->GetCreature(1)->uiScales, ui))) ? 1 : 0;
		}
	}
	AssertTrue((iNeither > 440) && (iNeither < 600));
	AssertTrue(iAlike > (800 - iNeither) * 38 / 100);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody has a new one in hand, whatever the minute is: minutes begin again,
// and a set one would be still to come for half of them.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreaturesNew(void)
{
	SCreature	sCreature;

	sCreature.Init(40000);
	AssertTrue(IsMinutePast(40000, sCreature.uiTended));
	AssertTrue(IsMinutePast(40001, sCreature.uiTended));
}


//////////////////////////////////////////////////////////////////////////
//
// Where they all are and how they all feel.
//
//////////////////////////////////////////////////////////////////////////
static uint16 SumUp(CCreatureTestWorld* pcWorld)
{
	uint16	uiSum;
	uint16	ui;
	uint8	uiNeed;

	uiSum = 0;
	for (ui = 0; ui < TEST_CREATURES; ui++)
	{
		uiSum = (uint16)(uiSum * 7 + pcWorld->GetPlace(ui).uiLow);
		for (uiNeed = 0; uiNeed < CN_Num; uiNeed++)
		{
			uiSum = (uint16)(uiSum * 7 + pcWorld->GetCreature(ui)->auiLevels[uiNeed]);
		}
	}
	return uiSum;
}


//////////////////////////////////////////////////////////////////////////
//
// It goes on from where it was saved the same way as if it hadn't been.
//
//////////////////////////////////////////////////////////////////////////
static void TestCreaturesSaved(void)
{
	Ptr<CCreatureTestWorld>	pWorld;
	uint16					uiBefore;

	pWorld = OPNMalloc<CCreatureTestWorld>(BEHAVIOUR_FILE_NAME, (uint32)3);
	ORoot()->Add(pWorld);
	pWorld->Pass(900);
	WriteBehaviourFile(pWorld);
	pWorld->Pass(600);
	uiBefore = SumUp(&pWorld);
	pWorld = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CCreatureTestWorld>();
	gcObjects.AddConstructor<CItemStore>();
	gcObjects.AddConstructor<COfferTable>();
	gcObjects.AddConstructor<CTieTable>();
	pWorld = ReadBehaviourFile();
	AssertTrue(pWorld->GetTies()->GetFeeling(0, 2) >= 60);
	pWorld->Pass(600);
	AssertInt(uiBefore, SumUp(&pWorld));
}


void TestCreatures(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestCreatureNeeds();
	TestCreatureTasks();
	TestCreatureTies();
	TestCreatureBirthdays();
	TestCreaturePersonality();
	TestCreaturesNew();
	TestCreatureDays();
	TestCreatureAvoids();
	TestCreatureCompany();
	TestCreaturesSaved();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

