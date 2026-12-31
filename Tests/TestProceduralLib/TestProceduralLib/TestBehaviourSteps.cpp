#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ArrayObject.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/BehaviourNeeds.h"
#include "ProceduralLib/BehaviourSteps.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "BehaviourTestWorld.h"


#define TEST_FRIDGE		10


//Two people, a fridge ten minutes along with two raw meals in it, and nothing under way.
struct STestHome
{
	CBehaviourTestWorld*	pcWorld;
	CStepQueue*				pcSteps;
	CItemStore*				pcItems;
	uint32					uiFridge;
	uint32					uiEat;

	void		Init(void);
	void		Use(CBehaviourTestWorld* pcSetWorld, CStepQueue* pcSetSteps);
	bool		Begin(uint16 uiWho, uint16 uiTask, uint8 uiStrength, uint32 uiOffer);
	bool		BreakIn(uint16 uiWho, EBehaviourLevel eLevel, uint8 uiStrength);
	EStepsTurn	Pass(uint16 uiWho, uint16 uiMinutes);
	int			GetStep(uint16 uiWho);
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STestHome::Init(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CStepQueue>				pSteps;

	pWorld = MakeTestWorld();
	pSteps = OPMalloc<CStepQueue>(TEST_WORLD_WHOS);
	ORoot()->Add(pSteps);
	Use(&pWorld, &pSteps);
	uiFridge = pcItems->AddHolder(StreetPlace(TEST_FRIDGE), 0, 5);
	pcItems->AddHeld(TK_Food, TEST_FOOD_RAW, uiFridge);
	pcItems->AddHeld(TK_Food, TEST_FOOD_RAW, uiFridge);
	uiEat = pcWorld->AddOffer(TT_EatAtHome, TN_Hunger, 180, TEST_FRIDGE, 0);
	pcWorld->GetOffers()->Get(uiEat)->uiHolder = uiFridge;
	pcWorld->GetOffers()->Get(uiEat)->uiItemKind = TK_Food;
}


void STestHome::Use(CBehaviourTestWorld* pcSetWorld, CStepQueue* pcSetSteps)
{
	pcWorld = pcSetWorld;
	pcSteps = pcSetSteps;
	pcItems = pcWorld->GetItems();
}


bool STestHome::Begin(uint16 uiWho, uint16 uiTask, uint8 uiStrength, uint32 uiOffer)
{
	SWant	sWant;

	sWant.Init(uiTask, uiStrength, uiOffer, BL_Need, 0, BEHAVIOUR_NONE);
	return pcSteps->Begin(pcWorld, uiWho, &sWant);
}


bool STestHome::BreakIn(uint16 uiWho, EBehaviourLevel eLevel, uint8 uiStrength)
{
	SWant	sWant;

	sWant.Init(TT_Run, uiStrength, ITEM_NONE, eLevel, 0, BEHAVIOUR_NONE);
	return pcSteps->BreakIn(pcWorld, uiWho, &sWant);
}


//////////////////////////////////////////////////////////////////////////
//
// How their turns end over some minutes: the last, or the one that left them
// free.
//
//////////////////////////////////////////////////////////////////////////
EStepsTurn STestHome::Pass(uint16 uiWho, uint16 uiMinutes)
{
	EStepsTurn	eTurn;

	eTurn = pcSteps->TakeTurn(pcWorld, uiWho);
	for (; (uiMinutes > 0) && ((eTurn == ST_Doing) || (eTurn == ST_Free)); uiMinutes--)
	{
		pcWorld->NextMinute();
		eTurn = pcSteps->TakeTurn(pcWorld, uiWho);
	}
	return eTurn;
}


int STestHome::GetStep(uint16 uiWho)
{
	return pcSteps->IsFree(uiWho) ? -1 : (int)pcSteps->Get(uiWho)->uiStep;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourTasksSound(void)
{
	STaskStep	asSteps[2];
	STaskKind	sTask;
	int			i;

	for (i = 0; i < TT_Num; i++)
	{
		AssertTrue(IsTaskSound(&gasTestTasks[i]));
	}

	asSteps[0] = gasTestTasks[TT_Sleep].asSteps[0];
	asSteps[1] = gasTestTasks[TT_Sleep].asSteps[1];
	sTask.szName = "";
	sTask.asSteps = asSteps;
	sTask.uiSteps = 2;
	AssertTrue(IsTaskSound(&sTask));
	asSteps[0].uiTidy = 2;
	AssertFalse(IsTaskSound(&sTask));
	asSteps[0].uiTidy = 0;
	AssertFalse(IsTaskSound(&sTask));
	asSteps[0].uiTidy = 1;
	AssertTrue(IsTaskSound(&sTask));
	asSteps[1].uiFlags = 0;
	AssertFalse(IsTaskSound(&sTask));
}


//////////////////////////////////////////////////////////////////////////
//
// Out of view a meal at home takes the time it takes, and what needs none is
// done in one go.  Cooking and eating are brief, and take two minutes of the
// clock's for each three of theirs.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsMeal(void)
{
	STestHome	sHome;
	uint32		uiMeal;

	sHome.Init();
	uiMeal = sHome.pcItems->GetFirstHeld(sHome.uiFridge);
	AssertInt(ST_Free, sHome.pcSteps->TakeTurn(sHome.pcWorld, 0));
	AssertNull(sHome.pcSteps->GetStep(sHome.pcWorld, 0));
	AssertTrue(sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat));
	AssertFalse(sHome.pcWorld->GetOffers()->CanTake(sHome.uiEat, 1, 0));

	AssertInt(ST_Doing, sHome.Pass(0, 9));
	AssertInt(0, sHome.GetStep(0));
	AssertInt(ST_Doing, sHome.Pass(0, 1));
	AssertInt(2, sHome.GetStep(0));  //There, with the meal in hand, and off to the cooker.
	AssertInt(TEST_FRIDGE, sHome.pcWorld->GetAlong(0));
	AssertInt(IW_Carried, sHome.pcItems->GetWhere(uiMeal));
	sHome.Pass(0, 2);
	AssertInt(3, sHome.GetStep(0));
	sHome.Pass(0, 6);
	AssertInt(3, sHome.GetStep(0));
	sHome.Pass(0, 1);
	AssertInt(TEST_FOOD_COOKED, sHome.pcItems->GetState(uiMeal));
	AssertInt(TEST_COOKER, sHome.pcWorld->GetAlong(0));
	sHome.Pass(0, 2);
	AssertInt(5, sHome.GetStep(0));		//It began a third of a minute before.
	AssertInt(180 * 10 / 400, sHome.pcWorld->mauiMet[TN_Hunger]);
	sHome.Pass(0, 6);
	AssertInt(180 * 190 / 400, sHome.pcWorld->mauiMet[TN_Hunger]);
	AssertInt(ST_Doing, sHome.Pass(0, 6));
	AssertInt(ST_Done, sHome.Pass(0, 1));

	AssertInt(180, sHome.pcWorld->mauiMet[TN_Hunger]);
	AssertTrue(sHome.pcSteps->IsFree(0));
	AssertInt(34, sHome.pcWorld->GetNow());
	AssertInt(0, sHome.pcItems->NumCarried(0));
	AssertTrue(sHome.pcItems->FindLying(StreetPlace(TEST_TABLE), TK_Dish) != ITEM_NONE);
	AssertTrue(sHome.pcItems->NumItems() == 2);
	AssertTrue(sHome.pcWorld->GetOffers()->CanTake(sHome.uiEat, 1, 34));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Broken in on at the cooker they finish cooking and put the meal down
// there, where it stays.  Asleep they get up at once.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsBrokenOff(void)
{
	STestHome	sHome;
	uint32		uiMeal;
	uint32		uiBed;

	sHome.Init();
	uiMeal = sHome.pcItems->GetFirstHeld(sHome.uiFridge);
	AssertTrue(sHome.BreakIn(0, BL_Need, 1));  //They're free.
	sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat);
	sHome.Pass(0, 15);
	AssertInt(3, sHome.GetStep(0));
	AssertFalse(sHome.BreakIn(0, BL_Need, 100));
	sHome.Pass(0, 1);
	AssertInt(0, sHome.pcSteps->Get(0)->uiFlags);
	AssertFalse(sHome.BreakIn(0, BL_Need, 120));
	AssertFalse(sHome.BreakIn(0, BL_Need, 130));
	AssertInt(ST_Doing, sHome.Pass(0, 2));
	AssertInt(ST_BrokenOff, sHome.Pass(0, 1));
	AssertInt(TEST_FOOD_COOKED, sHome.pcItems->GetState(uiMeal));
	AssertTrue(sHome.pcItems->FindLying(StreetPlace(TEST_COOKER), TK_Food) == uiMeal);
	AssertInt(0, sHome.pcWorld->mauiMet[TN_Hunger]);
	AssertTrue(sHome.pcWorld->GetOffers()->CanTake(sHome.uiEat, 1, sHome.pcWorld->GetNow()));

	uiBed = sHome.pcWorld->AddOffer(TT_Sleep, TN_Sleep, 240, 20, 0);
	sHome.Begin(0, TT_Sleep, 90, uiBed);
	sHome.Pass(0, 8 + 60);
	AssertInt(30, sHome.pcWorld->mauiMet[TN_Sleep]);
	AssertTrue(sHome.BreakIn(0, BL_Reaction, 5));
	AssertTrue(sHome.pcSteps->IsFree(0));
	AssertInt(20, sHome.pcWorld->GetAlong(0));

	//On the way somewhere they stop where they've got to.
	sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat);
	sHome.Pass(0, 4);
	AssertTrue(sHome.BreakIn(0, BL_Reaction, 5));
	AssertInt(16, sHome.pcWorld->GetAlong(0));

	//They wake when they've had enough.
	sHome.Begin(0, TT_Sleep, 90, uiBed);
	sHome.Pass(0, 100);
	sHome.pcWorld->mbEnough = true;
	AssertInt(ST_Done, sHome.Pass(0, 0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The last meal's gone when they get there.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsGone(void)
{
	STestHome	sHome;
	uint32		uiOther;

	sHome.Init();
	uiOther = sHome.pcWorld->AddOffer(TT_EatAtHome, TN_Hunger, 180, TEST_FRIDGE, 0);
	*sHome.pcWorld->GetOffers()->Get(uiOther) = *sHome.pcWorld->GetOffers()->Get(sHome.uiEat);
	sHome.pcItems->Remove(sHome.pcItems->GetFirstHeld(sHome.uiFridge));
	sHome.pcWorld->SetPlace(1, StreetPlace(5));
	AssertTrue(sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat));
	AssertFalse(sHome.Begin(1, TT_EatAtHome, 90, sHome.uiEat));
	AssertTrue(sHome.pcSteps->IsFree(1));
	AssertTrue(sHome.Begin(1, TT_EatAtHome, 90, uiOther));
	sHome.Pass(1, 6);
	AssertInt(ST_BrokenOff, sHome.Pass(0, 10));
	AssertTrue(sHome.pcSteps->IsFree(0));
	AssertInt(ST_Doing, sHome.Pass(1, 1));

	//Too late in coming: it's someone else's by now.
	sHome.pcWorld->GetOffers()->Get(sHome.uiEat)->uiHolder = ITEM_NONE;
	sHome.pcWorld->SetPlace(2, StreetPlace(TEST_FRIDGE));
	AssertTrue(sHome.Begin(2, TT_EatAtHome, 90, sHome.uiEat));
	sHome.pcWorld->GetOffers()->Leave(sHome.uiEat, 2, sHome.pcWorld->GetNow());
	sHome.pcWorld->GetOffers()->Take(sHome.uiEat, 3, sHome.pcWorld->GetNow(), 100);
	AssertInt(ST_BrokenOff, sHome.Pass(2, 1));
	AssertFalse(sHome.pcWorld->GetOffers()->CanTake(sHome.uiEat, 2, sHome.pcWorld->GetNow()));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Three at a counter: one is served while the others queue, and the one seat
// is held until whoever has it has eaten.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsQueue(void)
{
	STestHome	sHome;
	EStepsTurn	aeTurns[3];
	uint32		uiCounter;
	uint16		uiMinute;
	uint16		uiPaidAt;
	uint16		ui;
	int			aiDone[3];

	sHome.Init();
	uiCounter = sHome.pcWorld->AddOffer(TT_EatOut, TN_Hunger, 200, 5, 1);
	sHome.pcWorld->GetOffers()->Get(uiCounter)->uiQueueMost = 4;
	sHome.pcWorld->muiSeat = sHome.pcWorld->AddOffer(TT_Watch, NEED_NONE, 0, 6, 1);
	sHome.pcWorld->GetOffers()->Get(sHome.pcWorld->muiSeat)->uiRole = 1;
	uiPaidAt = 0;
	for (ui = 0; ui < 3; ui++)
	{
		aiDone[ui] = -1;
		AssertTrue(sHome.Begin(ui, TT_EatOut, 90, uiCounter));
	}
	AssertInt(2, sHome.pcWorld->GetOffers()->Get(uiCounter)->uiQueued);

	for (uiMinute = 0; uiMinute < 80; uiMinute++)
	{
		for (ui = 0; ui < 3; ui++)
		{
			aeTurns[ui] = sHome.pcSteps->TakeTurn(sHome.pcWorld, ui);
			if ((aeTurns[ui] == ST_Done) || (aeTurns[ui] == ST_BrokenOff))
			{
				AssertInt(-1, aiDone[ui]);
				aiDone[ui] = (int)uiMinute;
				uiPaidAt = (uint16)(uiPaidAt + (aeTurns[ui] == ST_Done));
			}
		}
		sHome.pcWorld->NextMinute();
	}

	//The first is at the table for ten minutes from a little after 7, and the others, served while there was no seat, put their meals down.
	AssertInt(18, aiDone[0]);
	AssertInt(1, uiPaidAt);
	AssertInt(3, sHome.pcWorld->muiPaid);
	AssertInt(200, sHome.pcWorld->mauiMet[TN_Hunger]);
	AssertTrue((aiDone[1] > 5) && (aiDone[1] < aiDone[2]) && (aiDone[2] < aiDone[0]));
	AssertInt(BEHAVIOUR_NONE, sHome.pcWorld->GetOffers()->Get(uiCounter)->uiHeldBy);
	AssertInt(BEHAVIOUR_NONE, sHome.pcWorld->GetOffers()->Get(sHome.pcWorld->muiSeat)->uiHeldBy);
	AssertTrue(sHome.pcItems->FindLying(StreetPlace(5), TK_Food) != ITEM_NONE);

	//An act of the world's that can't be done.
	sHome.pcWorld->mbCanPay = false;
	AssertTrue(sHome.Begin(0, TT_EatOut, 90, uiCounter));
	AssertInt(ST_BrokenOff, sHome.Pass(0, 10));
	AssertInt(3, sHome.pcWorld->muiPaid);

	//Nobody waits for ever.
	sHome.pcWorld->GetOffers()->Take(uiCounter, 7, sHome.pcWorld->GetNow(), 1000);
	AssertTrue(sHome.Begin(0, TT_EatOut, 90, uiCounter));
	AssertInt(ST_Doing, sHome.Pass(0, 39));
	AssertInt(ST_BrokenOff, sHome.Pass(0, 2));
	AssertInt(0, sHome.pcWorld->GetOffers()->Get(uiCounter)->uiQueued);
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who's seen gets about at their own pace, and every act takes long
// enough to be seen.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsSeen(void)
{
	STestHome	sHome;

	sHome.Init();
	sHome.pcSteps->SetSeen(0, true);
	sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat);
	sHome.Pass(0, 14);
	AssertInt(0, sHome.GetStep(0));  //Slower than was thought.
	sHome.pcSteps->Arrive(0);
	sHome.Pass(0, 0);
	AssertInt(1, sHome.GetStep(0));
	AssertInt(TA_Take, sHome.pcSteps->GetStep(sHome.pcWorld, 0)->uiAct);
	AssertInt(0, sHome.pcItems->NumCarried(0));
	sHome.Pass(0, 1);
	AssertInt(2, sHome.GetStep(0));
	AssertInt(1, sHome.pcItems->NumCarried(0));

	//Out of view on the way, and back.
	sHome.pcSteps->SetSeen(0, false);
	sHome.Pass(0, 5);
	AssertInt(3, sHome.GetStep(0));
	sHome.pcSteps->SetSeen(0, true);
	sHome.Pass(0, 7);
	AssertInt(4, sHome.GetStep(0));
	sHome.Pass(0, 50);
	AssertInt(4, sHome.GetStep(0));
	sHome.pcSteps->Arrive(0);
	AssertInt(ST_Doing, sHome.Pass(0, 16));
	AssertInt(8, sHome.GetStep(0));
	AssertInt(ST_Done, sHome.Pass(0, 1));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// How many ticks somebody who's seen is at what they've come to, when they
// begin on it in the middle of a minute.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountTicksAt(uint16 uiTask, uint8 uiFrom)
{
	STestHome	sHome;
	uint32		uiOffer;
	uint8		uiTick;
	int32		iTicks;

	sHome.Init();
	uiOffer = sHome.pcWorld->AddOffer(uiTask, TN_Sleep, 240, 20, 0);
	sHome.pcWorld->SetPlace(0, StreetPlace(20));
	sHome.pcWorld->SetTick(uiFrom);
	sHome.pcSteps->SetSeen(0, true);
	AssertTrue(sHome.Begin(0, uiTask, 90, uiOffer));
	sHome.pcSteps->Arrive(0);
	AssertInt(ST_Doing, sHome.pcSteps->TakeTurn(sHome.pcWorld, 0));
	AssertInt(1, sHome.GetStep(0));
	uiTick = uiFrom;
	iTicks = 0;
	do
	{
		uiTick = (uint8)((uiTick + 1) % TICKS_IN_MINUTE);
		sHome.pcWorld->SetTick(uiTick);
		if (uiTick == 0)
		{
			sHome.pcWorld->NextMinute();
		}
		iTicks++;
	}
	while (sHome.pcSteps->TakeTurn(sHome.pcWorld, 0) == ST_Doing);
	AssertInt(240, sHome.pcWorld->mauiMet[TN_Sleep]);
	ORoot()->RemoveAll();
	return iTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// What's brief is as long to watch however long a minute is, as is waiting, and
// what isn't goes by the clock.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsTicks(void)
{
	AssertInt(2 * STEP_BRIEF_TICKS, GetStepTicks(&gasTestTasks[TT_EatOut].asSteps[2]));
	AssertInt(60 * STEP_BRIEF_TICKS, GetStepTicks(&gasTestTasks[TT_EatOut].asSteps[1]));
	AssertInt(480 * TICKS_IN_MINUTE, GetStepTicks(&gasTestTasks[TT_Sleep].asSteps[1]));

	AssertInt(30 * STEP_BRIEF_TICKS, CountTicksAt(TT_Watch, 0));
	AssertInt(30 * STEP_BRIEF_TICKS, CountTicksAt(TT_Watch, 17));
	AssertInt(480 * TICKS_IN_MINUTE, CountTicksAt(TT_Sleep, 17));
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody who does what takes no time, and has a turn a minute later, sets
// off then however short the way is, as whoever's drawn has to be seen to go.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsSetOff(void)
{
	STestHome	sHome;

	sHome.Init();
	sHome.pcWorld->GetOffers()->Get(sHome.uiEat)->sPlace = StreetPlace(TEST_COOKER - 1);
	sHome.pcWorld->SetPlace(0, StreetPlace(TEST_COOKER - 1));
	sHome.pcWorld->SetTime(0, 1);
	AssertTrue(sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat));
	sHome.pcWorld->NextMinute();
	AssertInt(ST_Doing, sHome.pcSteps->TakeTurn(sHome.pcWorld, 0));
	AssertInt(2, sHome.GetStep(0));
	AssertInt(TEST_COOKER - 1, sHome.pcWorld->GetAlong(0));
	AssertInt(ST_Doing, sHome.Pass(0, 1));
	AssertInt(3, sHome.GetStep(0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A step that leaves the offer to anyone is as good without one.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsFrees(void)
{
	STestHome	sHome;

	sHome.Init();
	AssertTrue(sHome.Begin(0, TT_Change, 90, ITEM_NONE));
	AssertInt(ST_Done, sHome.Pass(0, 5));
	ORoot()->RemoveAll();
}


//How long they still have at their step.
static int32 GetTestTicksLeft(STestHome* psHome, uint16 uiWho)
{
	SDoing*	psDoing;

	psDoing = psHome->pcSteps->Get(uiWho);
	return (int32)(int16)(psDoing->uiEnds - psHome->pcWorld->GetNow()) * TICKS_IN_MINUTE + psDoing->uiEndTick - psHome->pcWorld->GetTick();
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody's on their way to moves off, and they're longer about it by just
// that, whatever part of a minute they set out in.  It's still theirs when they
// get there.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsAim(void)
{
	STestHome	sHome;
	uint32		uiOffer;
	SOffer*		psOffer;
	int32		iLeft;

	sHome.Init();
	uiOffer = sHome.pcWorld->AddOffer(TT_Follow, TN_Hunger, 90, 20, 0);
	psOffer = sHome.pcWorld->GetOffers()->Get(uiOffer);
	sHome.pcWorld->SetPlace(0, StreetPlace(10));
	AssertTrue(sHome.Begin(0, TT_Follow, 90, uiOffer));
	sHome.pcWorld->NextMinute();
	sHome.pcWorld->SetTick(2);
	AssertInt(ST_Doing, sHome.pcSteps->TakeTurn(sHome.pcWorld, 0));
	AssertInt(1, sHome.GetStep(0));
	iLeft = GetTestTicksLeft(&sHome, 0);
	AssertInt(10 * TICKS_IN_MINUTE - (TICKS_IN_MINUTE - STEP_BRIEF_TICKS + 2), iLeft);

	sHome.pcSteps->Aim(sHome.pcWorld, 0);
	AssertInt(iLeft, GetTestTicksLeft(&sHome, 0));
	psOffer->sPlace = StreetPlace(90);
	sHome.pcSteps->Aim(sHome.pcWorld, 0);
	AssertInt(90, sHome.pcSteps->Get(0)->sPlace.uiLow);
	AssertInt(iLeft + 70 * TICKS_IN_MINUTE, GetTestTicksLeft(&sHome, 0));
	AssertFalse(IsMinutePast(sHome.pcSteps->Get(0)->uiEnds, psOffer->uiHeldUntil));
	psOffer->sPlace = StreetPlace(12);
	sHome.pcSteps->Aim(sHome.pcWorld, 0);
	AssertInt(iLeft - 8 * TICKS_IN_MINUTE, GetTestTicksLeft(&sHome, 0));
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// Saved half way through a meal, and finished by whoever reads it.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepsSaved(void)
{
	Ptr<CArrayObject>			pBoth;
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CStepQueue>				pSteps;
	STestHome					sHome;

	pWorld = MakeTestWorld();
	pSteps = OPMalloc<CStepQueue>(TEST_WORLD_WHOS);
	pBoth = OPNMalloc<CArrayObject>(BEHAVIOUR_FILE_NAME);
	ORoot()->Add(pBoth);
	pBoth->Add(pWorld);
	pBoth->Add(pSteps);
	sHome.Use(&pWorld, &pSteps);
	sHome.uiFridge = sHome.pcItems->AddHolder(StreetPlace(TEST_FRIDGE), 0, 5);
	sHome.pcItems->AddHeld(TK_Food, TEST_FOOD_RAW, sHome.uiFridge);
	sHome.uiEat = pWorld->AddOffer(TT_EatAtHome, TN_Hunger, 180, TEST_FRIDGE, 0);
	pWorld->GetOffers()->Get(sHome.uiEat)->uiHolder = sHome.uiFridge;
	sHome.Begin(0, TT_EatAtHome, 90, sHome.uiEat);
	sHome.Pass(0, 30);
	AssertInt(5, sHome.GetStep(0));
	WriteBehaviourFile(pBoth);
	pBoth = NULL;
	pSteps = NULL;
	pWorld = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CBehaviourTestWorld>();
	gcObjects.AddConstructor<CItemStore>();
	gcObjects.AddConstructor<COfferTable>();
	gcObjects.AddConstructor<CStepQueue>();
	pBoth = ReadBehaviourFile();
	pWorld = pBoth->Get(0);
	pSteps = pBoth->Get(1);
	sHome.Use(&pWorld, &pSteps);
	AssertInt(30, pWorld->GetNow());
	AssertInt(5, sHome.GetStep(0));
	AssertFalse(pWorld->GetOffers()->CanTake(sHome.uiEat, 1, 30));
	AssertInt(ST_Doing, sHome.Pass(0, 3));
	AssertInt(ST_Done, sHome.Pass(0, 1));
	AssertInt(180, pWorld->mauiMet[TN_Hunger]);
	AssertInt(1, (int)pWorld->GetItems()->NumItems());
}


void TestBehaviourSteps(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestBehaviourTasksSound();
	TestBehaviourStepsMeal();
	TestBehaviourStepsBrokenOff();
	TestBehaviourStepsGone();
	TestBehaviourStepsQueue();
	TestBehaviourStepsSeen();
	TestBehaviourStepsTicks();
	TestBehaviourStepsSetOff();
	TestBehaviourStepsFrees();
	TestBehaviourStepsAim();
	TestBehaviourStepsSaved();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

