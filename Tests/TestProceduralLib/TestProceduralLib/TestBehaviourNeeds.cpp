#include "ProceduralLib/BehaviourNeeds.h"
#include "TestLib/Assert.h"


static const SNeedKind gsTestHunger = { "food", 12, 2, 200 };
static const SNeedKind gsTestComfort = { "comfort", 30, 1, 100 };


//////////////////////////////////////////////////////////////////////////
//
// Minute by minute, by the hour and all at once, a day's fall is the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourNeedsFalling(void)
{
	uint8	uiRate;
	uint8	uiLevel;
	uint16	uiMinute;
	uint16	uiFallen;

	for (uiRate = 0; uiRate < 11; uiRate++)
	{
		uiFallen = 0;
		uiLevel = NEED_MET;
		for (uiMinute = 0; uiMinute < 24 * 60; uiMinute++)
		{
			uiFallen = (uint16)(uiFallen + GetNeedFall(uiRate, (uint8)(uiMinute % 60), 1));
			uiLevel = LowerNeed(uiLevel, GetNeedFall(uiRate, (uint8)(uiMinute % 60), 1));
		}
		AssertInt(uiRate * 24, uiFallen);
		AssertInt(NEED_MET - uiRate * 24, uiLevel);
		AssertInt(uiRate * 24, GetNeedFall(uiRate, 0, 24 * 60));
		AssertInt(uiRate * 24, GetNeedFall(uiRate, 37, 24 * 60));
	}

	AssertInt(12, GetNeedFall(gsTestHunger.uiFall, 17, 60));
	AssertInt(15, GetNeedFall(gsTestComfort.uiFall, 0, 30));
	AssertInt(GetNeedFall(50, 40, 10) + GetNeedFall(50, 50, 25) + GetNeedFall(50, 15, 50), GetNeedFall(50, 40, 85));
	AssertInt(NEED_MET, GetNeedFall(200, 0, 120));
	AssertInt(NEED_MET, GetNeedFall(255, 59, 65535U));
	AssertInt(0, GetNeedFall(0, 59, 65535U));
}


//////////////////////////////////////////////////////////////////////////
//
// Neither goes past its end.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourNeedsLevels(void)
{
	AssertInt(90, LowerNeed(100, 10));
	AssertInt(0, LowerNeed(100, 100));
	AssertInt(0, LowerNeed(100, 101));
	AssertInt(110, RaiseNeed(100, 10));
	AssertInt(NEED_MET, RaiseNeed(100, 155));
	AssertInt(NEED_MET, RaiseNeed(100, 156));
	AssertInt(NEED_MET, RaiseNeed(NEED_MET, NEED_MET));
}


//////////////////////////////////////////////////////////////////////////
//
// A low need counts for far more than a middling one.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourNeedsUrgency(void)
{
	SNeedKind	sSteepest;
	uint8		auiUrgencies[4];
	int			iLevel;

	AssertInt(0, GetNeedUrgency(&gsTestHunger, NEED_MET));
	AssertInt(200, GetNeedUrgency(&gsTestHunger, 0));
	AssertInt(100, GetNeedUrgency(&gsTestComfort, 0));
	AssertInt(50, GetNeedUrgency(&gsTestHunger, 128));
	AssertInt(50, GetNeedUrgency(&gsTestComfort, 128));
	AssertTrue(GetNeedUrgency(&gsTestHunger, 230) < 5);
	AssertTrue(GetNeedUrgency(&gsTestHunger, 230) < GetNeedUrgency(&gsTestComfort, 230));

	sSteepest = gsTestHunger;
	sSteepest.uiSteep = 3;
	sSteepest.uiWeight = 255;
	AssertInt(255, GetNeedUrgency(&sSteepest, 0));
	for (iLevel = 0; iLevel < NEED_MET; iLevel++)
	{
		AssertTrue(GetNeedUrgency(&gsTestHunger, (uint8)iLevel) >= GetNeedUrgency(&gsTestHunger, (uint8)(iLevel + 1)));
		AssertTrue(GetNeedUrgency(&sSteepest, (uint8)iLevel) >= GetNeedUrgency(&sSteepest, (uint8)(iLevel + 1)));
	}

	auiUrgencies[0] = 0;
	auiUrgencies[1] = 0;
	auiUrgencies[2] = 0;
	auiUrgencies[3] = 0;
	AssertInt(NEED_NONE, FindUrgentNeed(auiUrgencies, 4));
	auiUrgencies[2] = 7;
	auiUrgencies[3] = 7;
	AssertInt(2, FindUrgentNeed(auiUrgencies, 4));
	auiUrgencies[3] = 8;
	AssertInt(3, FindUrgentNeed(auiUrgencies, 4));
	AssertInt(2, FindUrgentNeed(auiUrgencies, 3));
}


//////////////////////////////////////////////////////////////////////////
//
// Which way someone is on each of a byte's four scales, and what it does to
// an amount.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourNeedsScales(void)
{
	uint8	uiScales;

	uiScales = 0;
	uiScales = SetScaleSide(uiScales, 0, SS_Second);
	uiScales = SetScaleSide(uiScales, 2, SS_First);
	uiScales = SetScaleSide(uiScales, 3, SS_Second);
	AssertInt(SS_Second, GetScaleSide(uiScales, 0));
	AssertInt(SS_Neither, GetScaleSide(uiScales, 1));
	AssertInt(SS_First, GetScaleSide(uiScales, 2));
	AssertInt(SS_Second, GetScaleSide(uiScales, 3));
	uiScales = SetScaleSide(uiScales, 3, SS_First);
	AssertInt(SS_First, GetScaleSide(uiScales, 3));
	AssertInt(SS_First, GetScaleSide(uiScales, 2));

	AssertInt(100, ScaleAmount(100, SS_Neither, 64));
	AssertInt(125, ScaleAmount(100, SS_First, 64));
	AssertInt(75, ScaleAmount(100, SS_Second, 64));
	AssertInt(255, ScaleAmount(240, SS_First, 128));
	AssertInt(0, ScaleAmount(0, SS_First, 128));
}


void TestBehaviourNeeds(void)
{
	BeginTests();

	TestBehaviourNeedsFalling();
	TestBehaviourNeedsLevels();
	TestBehaviourNeedsUrgency();
	TestBehaviourNeedsScales();

	TestStatistics();
}

