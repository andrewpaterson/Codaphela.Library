#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/BehaviourStepper.h"
#include "TestLib/Assert.h"
#include "BehaviourFile.h"
#include "BehaviourTestWorld.h"


//////////////////////////////////////////////////////////////////////////
//
// A turn each a minute, none of them bunched in a tick, and every tick for
// those who are seen.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepperTurns(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CBehaviourStepper>		pStepper;
	int							i;

	pWorld = MakeTestWorld();
	pStepper = OPMalloc<CBehaviourStepper>();
	ORoot()->Add(pStepper);
	AssertTrue(pStepper->SetSeen(5, true));
	AssertTrue(pStepper->SetSeen(2, true));
	AssertFalse(pStepper->SetSeen(5, true));
	AssertInt(2, pStepper->NumSeen());
	AssertInt(2, pStepper->GetSeen(0));

	for (i = 0; i < 3 * TICKS_IN_MINUTE; i++)
	{
		pWorld->muiInTick = 0;
		pStepper->Tick(&pWorld);
		AssertInt(i / TICKS_IN_MINUTE + 1, pWorld->GetNow());
	}
	AssertInt(1, pWorld->muiMost);
	for (i = 0; i < TEST_WORLD_WHOS; i++)
	{
		AssertInt(3, pWorld->mauiTurns[i]);
		AssertInt(((i == 2) || (i == 5)) ? 3 * TICKS_IN_MINUTE : 0, pWorld->mauiSeenTurns[i]);
	}

	AssertTrue(pStepper->SetSeen(2, false));
	AssertFalse(pStepper->SetSeen(2, false));
	AssertFalse(pStepper->IsSeen(2));
	AssertTrue(pStepper->IsSeen(5));
	pStepper->Tick(&pWorld);
	AssertInt(3 * TICKS_IN_MINUTE, pWorld->mauiSeenTurns[2]);
	AssertInt(3 * TICKS_IN_MINUTE + 1, pWorld->mauiSeenTurns[5]);
	AssertInt(1, pStepper->GetTick());
	ORoot()->RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// It goes on from the tick it was at, with nobody seen.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourStepperSaved(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;
	Ptr<CBehaviourStepper>		pStepper;
	int							i;

	pWorld = MakeTestWorld();
	pStepper = OPNMalloc<CBehaviourStepper>(BEHAVIOUR_FILE_NAME);
	ORoot()->Add(pStepper);
	pStepper->SetSeen(3, true);
	for (i = 0; i < TICKS_IN_MINUTE + 7; i++)
	{
		pStepper->Tick(&pWorld);
	}
	WriteBehaviourFile(pStepper);
	pStepper = NULL;
	pWorld = NULL;
	RestartObjects();

	gcObjects.AddConstructor<CBehaviourStepper>();
	pStepper = ReadBehaviourFile();
	AssertInt(7, pStepper->GetTick());
	AssertInt(0, pStepper->NumSeen());
	AssertTrue(pStepper->SetSeen(3, true));
}


void TestBehaviourStepper(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestBehaviourStepperTurns();
	TestBehaviourStepperSaved();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

