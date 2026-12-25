#include "ProceduralLib/BehaviourWant.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Only one that's a good deal stronger breaks in, and a reaction always.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourWantBreaksIn(void)
{
	SWant	sNothing;
	SWant	sWork;
	SWant	sHunger;
	SWant	sFright;
	SWant	sWorse;

	sNothing.Init();
	sWork.Init(3, 120, 5, BL_Duty, 1, BEHAVIOUR_NONE);
	sHunger.Init(4, 120 + WANT_STRONGER, 6, BL_Need, 0, BEHAVIOUR_NONE);
	sFright.Init(5, 20, ITEM_NONE, BL_Reaction, 2, 41);
	sWorse.Init(6, 20 + WANT_STRONGER + 1, ITEM_NONE, BL_Reaction, 2, 42);

	AssertTrue(sWork.BreaksIn(&sNothing));
	AssertFalse(sNothing.BreaksIn(&sWork));
	AssertFalse(sNothing.BreaksIn(&sNothing));
	AssertFalse(sHunger.BreaksIn(&sWork));
	sHunger.uiStrength++;
	AssertTrue(sHunger.BreaksIn(&sWork));
	AssertFalse(sWork.BreaksIn(&sHunger));

	AssertTrue(sFright.BreaksIn(&sHunger));
	AssertFalse(sHunger.BreaksIn(&sFright));
	AssertFalse(sFright.BreaksIn(&sWorse));
	AssertTrue(sWorse.BreaksIn(&sFright));

	sWork.uiStrength = 250;
	sHunger.uiStrength = 255;
	AssertFalse(sHunger.BreaksIn(&sWork));
}


//////////////////////////////////////////////////////////////////////////
//
// Why is kept in four bytes.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourWantReason(void)
{
	SWant	sWant;

	AssertSize(4, sizeof(SReason));
	AssertSize(12, sizeof(SWant));
	sWant.Init(7, 90, 70000UL, BL_Tie, 3, 412);
	AssertInt(BL_Tie, sWant.sReason.uiLevel);
	AssertInt(3, sWant.sReason.uiWhat);
	AssertInt(412, sWant.sReason.uiWho);
	AssertInt(7, sWant.uiTask);
	AssertTrue(sWant.uiOffer == 70000UL);
}


void TestBehaviourWant(void)
{
	BeginTests();

	TestBehaviourWantBreaksIn();
	TestBehaviourWantReason();

	TestStatistics();
}

