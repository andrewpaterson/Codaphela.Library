#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "BehaviourTestWorld.h"


static const STaskStep gasTestEatAtHome[] =
{
	//Act			At				Pose	Item		State				Tidy		Flags					Minutes
	{ TA_Go,		AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	0,						0 },
	{ TA_Take,		AT_Offer,		0,		TK_Food,	0,					TIDY_NONE,	0,						0 },
	{ TA_Go,		TEST_AT_COOKER,	0,		TK_None,	0,					9,			0,						0 },
	{ TA_Change,	TEST_AT_COOKER,	0,		TK_Food,	TEST_FOOD_COOKED,	9,			0,						10 },
	{ TA_Go,		TEST_AT_TABLE,	0,		TK_None,	0,					9,			0,						0 },
	{ TA_Do,		AT_Here,		0,		TK_None,	0,					9,			TS_MEETS | TS_LONG,		20 },
	{ TA_Use,		AT_Here,		0,		TK_Food,	0,					9,			0,						0 },
	{ TA_Make,		AT_Here,		0,		TK_Dish,	0,					TIDY_NONE,	0,						0 },
	{ TA_PutDown,	AT_Here,		0,		TK_Dish,	0,					TIDY_NONE,	TS_LAST,				0 },
	{ TA_PutDown,	AT_Here,		0,		TK_None,	0,					TIDY_NONE,	TS_LAST,				0 },
};


static const STaskStep gasTestEatOut[] =
{
	{ TA_Go,		AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	0,						0 },
	{ TA_Wait,		AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	0,						60 },
	{ TEST_ACT_PAY,	AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	0,						2 },
	{ TA_Make,		AT_Offer,		0,		TK_Food,	TEST_FOOD_COOKED,	TIDY_NONE,	TS_FREES,				0 },
	{ TA_Find,		TEST_AT_SEAT,	0,		TK_None,	0,					8,			0,						0 },
	{ TA_Go,		AT_Found,		0,		TK_None,	0,					8,			0,						0 },
	{ TA_Do,		AT_Found,		0,		TK_None,	0,					8,			TS_MEETS | TS_LONG,		15 },
	{ TA_Use,		AT_Found,		0,		TK_Food,	0,					8,			TS_LAST,				0 },
	{ TA_PutDown,	AT_Here,		0,		TK_None,	0,					TIDY_NONE,	TS_LAST,				0 },
};


static const STaskStep gasTestSleep[] =
{
	{ TA_Go,		AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	0,						0 },
	{ TA_Do,		AT_Offer,		1,		TK_None,	0,					TIDY_NONE,	TS_MEETS | TS_UNTIL | TS_LONG | TS_LAST,	480 },
};


static const STaskStep gasTestWatch[] =
{
	{ TA_Go,		AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	0,						0 },
	{ TA_Do,		AT_Offer,		2,		TK_None,	0,					TIDY_NONE,	TS_MEETS | TS_LAST,		30 },
};


static const STaskStep gasTestRun[] =
{
	{ TA_Go,		TEST_AT_AWAY,	0,		TK_None,	0,					TIDY_NONE,	TS_LAST,				0 },
};


static const STaskStep gasTestChange[] =
{
	{ TA_Do,		AT_Here,		0,		TK_None,	0,					TIDY_NONE,	TS_FREES,				1 },
	{ TA_Do,		AT_Here,		0,		TK_None,	0,					TIDY_NONE,	TS_LAST,				1 },
};


static const STaskStep gasTestFollow[] =
{
	{ TA_Do,		AT_Here,		0,		TK_None,	0,					TIDY_NONE,	0,						1 },
	{ TA_Go,		AT_Offer,		0,		TK_None,	0,					TIDY_NONE,	TS_LAST,				0 },
};


const STaskKind gasTestTasks[TT_Num] =
{
	{ "eat at home",	TASK_STEPS(gasTestEatAtHome), FOR_ALL, 0 },
	{ "eat out",		TASK_STEPS(gasTestEatOut), FOR_ALL, 0 },
	{ "sleep",			TASK_STEPS(gasTestSleep), FOR_ALL, 0 },
	{ "watch",			TASK_STEPS(gasTestWatch), FOR_ALL, 0 },
	{ "run",			TASK_STEPS(gasTestRun), FOR_ALL, 0 },
	{ "change",			TASK_STEPS(gasTestChange), FOR_ALL, 0 },
	{ "follow",			TASK_STEPS(gasTestFollow), FOR_ALL, 0 },
};


SPlace StreetPlace(uint16 uiMinutesAlong)
{
	SPlace	sPlace;

	sPlace.Init(uiMinutesAlong, 0);
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CBehaviourTestWorld> MakeTestWorld(void)
{
	Ptr<CBehaviourTestWorld>	pWorld;

	pWorld = OPMalloc<CBehaviourTestWorld>();
	ORoot()->Add(pWorld);
	return pWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourTestWorld::Init(void)
{
	Ptr<CItemStore>		pItems;
	Ptr<COfferTable>	pOffers;
	int					i;

	pItems = OPMalloc<CItemStore>(TEST_WORLD_WHOS, 2, 8);
	pOffers = OPMalloc<COfferTable>(TEST_WORLD_WHOS, TEST_WORLD_AREAS);

	PreInit();
	CBehaviourWorld::Init(TEST_WORLD_WHOS, 77, pItems, pOffers);
	mcSteps.Init(this, TEST_WORLD_WHOS);
	muiSink = ITEM_NONE;
	muiSeat = ITEM_NONE;
	muiPaid = 0;
	muiMost = 0;
	muiInTick = 0;
	miLiking = 0;
	mbCanPay = true;
	mbEnough = false;
	for (i = 0; i < TEST_WORLD_NEEDS; i++)
	{
		mauiMet[i] = 0;
	}
	for (i = 0; i < TEST_WORLD_WHOS; i++)
	{
		mauiTurns[i] = 0;
		mauiSeenTurns[i] = 0;
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBehaviourTestWorld::Class(void)
{
	CBehaviourWorld::Class();

	U_Unknown(CStepQueue, mcSteps);
	U_UInt32(muiSink);
	U_UInt32(muiSeat);
	U_UInt16Array(mauiMet, TEST_WORLD_NEEDS);
	U_UInt16Array(mauiTurns, TEST_WORLD_WHOS);
	U_UInt16Array(mauiSeenTurns, TEST_WORLD_WHOS);
	U_UInt16(muiPaid);
	U_UInt16(muiMost);
	U_UInt16(muiInTick);
	U_Int16(miLiking);
	U_Bool(mbCanPay);
	U_Bool(mbEnough);
}


void CBehaviourTestWorld::Free(void)
{
	mcSteps.Kill();
	CBehaviourWorld::Free();
}


bool CBehaviourTestWorld::Save(CObjectWriter* pcFile)
{
	return CBehaviourWorld::Save(pcFile) && mcSteps.Write(pcFile);
}


bool CBehaviourTestWorld::Load(CObjectReader* pcFile)
{
	mcSteps.Init(this, 0);
	return CBehaviourWorld::Load(pcFile) && mcSteps.Read(pcFile);
}


void CBehaviourTestWorld::TakeTurn(uint16 uiWho)
{
	mauiTurns[uiWho]++;
	muiInTick++;
	muiMost = (muiInTick > muiMost) ? muiInTick : muiMost;
}


void CBehaviourTestWorld::TakeSeenTurn(uint16 uiWho)
{
	mauiSeenTurns[uiWho]++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CBehaviourTestWorld::GetDistance(uint16 uiWho, SPlace sFrom, SPlace sTo)
{
	return (sFrom.uiLow > sTo.uiLow) ? (uint16)(sFrom.uiLow - sTo.uiLow) : (uint16)(sTo.uiLow - sFrom.uiLow);
}


SPlace CBehaviourTestWorld::GetPlaceOnWay(uint16 uiWho, SPlace sFrom, SPlace sTo, uint16 uiMinutes, uint16 uiAll)
{
	uiMinutes = (uiMinutes > uiAll) ? uiAll : uiMinutes;
	return StreetPlace((sFrom.uiLow > sTo.uiLow) ? (uint16)(sFrom.uiLow - uiMinutes) : (uint16)(sFrom.uiLow + uiMinutes));
}


int16 CBehaviourTestWorld::GetLiking(uint16 uiWho, uint32 uiOffer)
{
	return ((uiOffer & 1) == 0) ? miLiking : (int16)0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const STaskKind* CBehaviourTestWorld::GetTask(uint16 uiTask)
{
	return (uiTask < TT_Num) ? &gasTestTasks[uiTask] : CBehaviourWorld::GetTask(uiTask);
}


bool CBehaviourTestWorld::FindAt(uint16 uiWho, uint8 uiAt, const STaskStep* psStep, SStepAt* psAt)
{
	switch (uiAt)
	{
	case TEST_AT_COOKER:	psAt->sPlace = StreetPlace(TEST_COOKER);	return true;
	case TEST_AT_TABLE:		psAt->sPlace = StreetPlace(TEST_TABLE);		return true;
	case TEST_AT_AWAY:		psAt->sPlace = StreetPlace(200);			return true;
	case TEST_AT_SINK:		psAt->sPlace = StreetPlace(TEST_SINK);
							psAt->uiHolder = muiSink;
							return true;
	case TEST_AT_SEAT:
		if ((muiSeat == ITEM_NONE) || !GetOffers()->CanTake(muiSeat, uiWho, GetNow()))
		{
			return false;
		}
		psAt->sPlace = GetOffers()->Get(muiSeat)->sPlace;
		psAt->uiOffer = muiSeat;
		return true;
	default:
		return CBehaviourWorld::FindAt(uiWho, uiAt, psStep, psAt);
	}
}


bool CBehaviourTestWorld::DoAct(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	if ((psStep->uiAct != TEST_ACT_PAY) || !mbCanPay)
	{
		return false;
	}
	muiPaid++;
	return true;
}


bool CBehaviourTestWorld::IsEnough(uint16 uiWho, const STaskStep* psStep, uint32 uiOffer)
{
	return mbEnough;
}


void CBehaviourTestWorld::Meet(uint16 uiWho, uint8 uiNeed, uint8 uiAmount)
{
	mauiMet[uiNeed] = (uint16)(mauiMet[uiNeed] + uiAmount);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CBehaviourTestWorld::AddOffer(uint16 uiTask, uint8 uiNeed, uint8 uiAmount, uint16 uiMinutesAlong, uint16 uiArea)
{
	SOffer	sOffer;

	sOffer.Init(uiTask, uiArea, StreetPlace(uiMinutesAlong), uiNeed, uiAmount);
	return GetOffers()->Add(&sOffer);
}


uint16 CBehaviourTestWorld::GetAlong(uint16 uiWho)
{
	return GetPlace(uiWho).uiLow;
}

