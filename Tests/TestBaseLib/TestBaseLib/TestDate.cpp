#include <string.h>
#include <time.h>
#include "BaseLib/DateTime.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A known local time as its date and the nanoseconds into its day.
//
//////////////////////////////////////////////////////////////////////////
void TestDateTimeInitTime(void)
{
	CDateTime	cDateTime;
	tm			sTime;

	memset(&sTime, 0, sizeof(tm));
	sTime.tm_year = 2026 - 1900;
	sTime.tm_mon = 12 - 1;
	sTime.tm_mday = 23;
	sTime.tm_hour = 13;
	sTime.tm_min = 45;
	sTime.tm_sec = 7;
	sTime.tm_isdst = -1;

	cDateTime.Init(mktime(&sTime));
	AssertInt(2026, cDateTime.mcDate.miYear);
	AssertInt(12, cDateTime.mcDate.miMonth);
	AssertInt(23, cDateTime.mcDate.miDay);
	AssertLong(49507000000000LL, cDateTime.miNanosecondsInDay);
}


//////////////////////////////////////////////////////////////////////////
//
// Now is no earlier than the clock was before and no later than after.
//
//////////////////////////////////////////////////////////////////////////
void TestDateTimeInitNow(void)
{
	CDateTime	cBefore;
	CDateTime	cNow;
	CDateTime	cAfter;
	CDate		cToday;
	time_t		tBefore;
	time_t		tAfter;

	//Again if midnight fell between: the days must be one to compare the times.
	do
	{
		tBefore = time(NULL);
		memset(&cNow, 0xAB, sizeof(CDateTime));
		memset(&cToday, 0xAB, sizeof(CDate));
		cNow.Init();
		cToday.Init();
		tAfter = time(NULL);
		cBefore.Init(tBefore);
		cAfter.Init(tAfter);
	}
	while (cBefore.mcDate.miDay != cAfter.mcDate.miDay);

	AssertInt(cBefore.mcDate.miYear, cNow.mcDate.miYear);
	AssertInt(cBefore.mcDate.miMonth, cNow.mcDate.miMonth);
	AssertInt(cBefore.mcDate.miDay, cNow.mcDate.miDay);
	AssertTrue(cNow.miNanosecondsInDay >= cBefore.miNanosecondsInDay);
	AssertTrue(cNow.miNanosecondsInDay <= cAfter.miNanosecondsInDay);

	AssertInt(cBefore.mcDate.miYear, cToday.miYear);
	AssertInt(cBefore.mcDate.miMonth, cToday.miMonth);
	AssertInt(cBefore.mcDate.miDay, cToday.miDay);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDate(void)
{
	BeginTests();

	TestDateTimeInitTime();
	TestDateTimeInitNow();

	TestStatistics();
}

