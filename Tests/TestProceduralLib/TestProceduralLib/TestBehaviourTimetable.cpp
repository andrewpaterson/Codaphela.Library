#include "ProceduralLib/BehaviourTimetable.h"
#include "TestLib/Assert.h"


enum ETestHours
{
	TH_Day,
	TH_Night,
	TH_Coffee,
	TH_Bath,
	TH_Num,
};


static const STimetableEntry gasTestHours[TH_Num] =
{
	//From			To				Days		What		Strength	Chance				Vary
	{ 9 * 60,		17 * 60,		0x1f,		TH_Day,		120,		TIMETABLE_CERTAIN,	0 },
	{ 22 * 60,		6 * 60,			0x40,		TH_Night,	130,		TIMETABLE_CERTAIN,	0 },
	{ 15 * 60,		15 * 60 + 10,	DAYS_ALL,	TH_Coffee,	150,		64,					0 },
	{ 20 * 60,		21 * 60,		DAYS_ALL,	TH_Bath,	60,			TIMETABLE_CERTAIN,	30 },
};


static int GetTestHours(uint8 uiEntries, uint16 uiDay, uint16 uiMinute, uint32 uiWhose)
{
	const STimetableEntry*	psEntry;

	psEntry = FindInTimetable(gasTestHours, uiEntries, uiDay, uiMinute, uiWhose);
	return (psEntry == NULL) ? -1 : (int)psEntry->uiWhat;
}


//////////////////////////////////////////////////////////////////////////
//
// Five days of seven, and a night that ends the next morning.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourTimetableDays(void)
{
	AssertInt(-1, GetTestHours(2, 0, 9 * 60 - 1, 1));
	AssertInt(TH_Day, GetTestHours(2, 0, 9 * 60, 1));
	AssertInt(TH_Day, GetTestHours(2, 4, 17 * 60 - 1, 1));
	AssertInt(-1, GetTestHours(2, 4, 17 * 60, 1));
	AssertInt(-1, GetTestHours(2, 5, 12 * 60, 1));
	AssertInt(-1, GetTestHours(2, 6, 12 * 60, 1));
	AssertInt(TH_Day, GetTestHours(2, 7, 12 * 60, 1));

	AssertInt(-1, GetTestHours(2, 6, 1 * 60, 1));
	AssertInt(TH_Night, GetTestHours(2, 6, 22 * 60, 1));
	AssertInt(TH_Night, GetTestHours(2, 7, 0, 1));
	AssertInt(TH_Night, GetTestHours(2, 7, 6 * 60 - 1, 1));
	AssertInt(-1, GetTestHours(2, 7, 6 * 60, 1));
	AssertInt(-1, GetTestHours(2, 0, 0, 1));  //There's no day before the first.
	AssertNull(FindInTimetable(gasTestHours, 0, 0, 0, 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Coffee has a chance in four, breaks in on work when it happens, and is on
// for all of its ten minutes or none.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourTimetableChance(void)
{
	uint16	uiDay;
	uint16	uiMinute;
	uint16	uiCoffees;
	uint16	uiHad;
	uint32	uiWhose;

	uiCoffees = 0;
	for (uiWhose = 0; uiWhose < 10; uiWhose++)
	{
		for (uiDay = 0; uiDay < 40; uiDay++)
		{
			uiHad = 0;
			for (uiMinute = 15 * 60; uiMinute < 15 * 60 + 10; uiMinute++)
			{
				uiHad = (uint16)(uiHad + (GetTestHours(3, uiDay, uiMinute, uiWhose) == TH_Coffee));
			}
			AssertTrue((uiHad == 0) || (uiHad == 10));
			uiCoffees = (uint16)(uiCoffees + (uiHad == 10));
		}
	}
	AssertTrue((uiCoffees > 75) && (uiCoffees < 125));
}


//////////////////////////////////////////////////////////////////////////
//
// A bath is an hour long and up to half an hour early or late, which differs
// from day to day.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourTimetableVary(void)
{
	uint16	uiDay;
	uint16	uiMinute;
	uint16	uiFirst;
	uint16	uiMinutes;
	uint16	uiEarliest;
	uint16	uiLatest;

	uiEarliest = 24 * 60;
	uiLatest = 0;
	for (uiDay = 0; uiDay < 30; uiDay++)
	{
		uiFirst = 0;
		uiMinutes = 0;
		for (uiMinute = 19 * 60; uiMinute < 22 * 60; uiMinute++)
		{
			if (GetTestHours(TH_Num, uiDay, uiMinute, 9) == TH_Bath)
			{
				uiFirst = (uiMinutes == 0) ? uiMinute : uiFirst;
				uiMinutes++;
			}
		}
		AssertInt(60, uiMinutes);
		uiEarliest = (uiFirst < uiEarliest) ? uiFirst : uiEarliest;
		uiLatest = (uiFirst > uiLatest) ? uiFirst : uiLatest;
	}
	AssertTrue((uiEarliest >= 20 * 60 - 30) && (uiEarliest < 20 * 60 - 15));
	AssertTrue((uiLatest <= 20 * 60 + 30) && (uiLatest > 20 * 60 + 15));
}


//////////////////////////////////////////////////////////////////////////
//
// Both are counted in 16 bits, and what's past goes on being so after they've begun again.
//
//////////////////////////////////////////////////////////////////////////
static void TestBehaviourTimePast(void)
{
	AssertTrue(IsMinutePast(100, 100));
	AssertTrue(IsMinutePast(20, 65500));
	AssertFalse(IsMinutePast(65500, 20));
	AssertTrue(IsDayPast(9, 9));
	AssertTrue(IsDayPast(10, 9));
	AssertFalse(IsDayPast(8, 9));
	AssertTrue(IsDayPast(3, 65530));
}


void TestBehaviourTimetable(void)
{
	BeginTests();

	TestBehaviourTimePast();
	TestBehaviourTimetableDays();
	TestBehaviourTimetableChance();
	TestBehaviourTimetableVary();

	TestStatistics();
}

