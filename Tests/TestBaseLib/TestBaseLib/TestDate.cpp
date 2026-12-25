#include <string.h>
#include <time.h>
#include "BaseLib/DateTime.h"
#include "BaseLib/Date.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Timer.h"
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
// A write or a read that fails is the last.
//
//////////////////////////////////////////////////////////////////////////
void TestDateSaveFails(void)
{
	class CFailingFile : public CMemoryFile
	{
	public:
		int		miCalls;

		lsize	Write(const void*, lsize, lsize) override { miCalls++; return 0; }
		lsize	Read(void*, lsize, lsize) override { miCalls++; return 0; }
	};
	CFailingFile	cFailing;
	CFileBasic		cFile;
	CDate			cDate;

	cFailing.Init();
	cFailing.mbBasicFileMustFree = false;
	cFailing.miCalls = 0;
	cFile.Init(&cFailing);
	cDate.Init(2026, 12, 24);
	AssertFalse(cDate.Save(&cFile));
	AssertInt(1, cFailing.miCalls);
	AssertFalse(cDate.Load(&cFile));
	AssertInt(2, cFailing.miCalls);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A reset clears both totals, and updates can come closer together than a millisecond.
// Not on a 65: the simulator has no clock, so waiting for one never ends, and the kernal's ticks are 4 milliseconds.
//
//////////////////////////////////////////////////////////////////////////
#ifndef __LIBC65__
void TestTimer(void)
{
	CTimer	cTimer;
	int64	iStart;
	float	fMost;
	int		i;

	cTimer.Init();
	iStart = GetDebugTickCount();
	while (GetDebugTickCount() < iStart + 3)
	{
	}
	cTimer.Update();
	AssertTrue(cTimer.GetTotalTimeInSeconds() > 0.0f);
	cTimer.Reset();
	AssertFloat(0.0f, cTimer.GetTotalTimeInSeconds(), 5);

	fMost = 0.0f;
	for (i = 0; i < 1000; i++)
	{
		cTimer.Update();
		iStart = GetDebugMicroseconds();
		while (GetDebugMicroseconds() < iStart + 20)
		{
		}
		fMost = (cTimer.mfUpdatesPerSecond > fMost) ? cTimer.mfUpdatesPerSecond : fMost;
	}
	AssertTrue(fMost > 1000.0f);
	cTimer.Kill();
}
#endif // !__LIBC65__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDateCompare(void)
{
	CDate	cDate;
	CDate	cOther;

	cDate.Init(2026, 5, 10);
	cOther.Init(2026, 5, 10);
	AssertTrue(cDate.Equals(&cOther));
	AssertFalse(cDate.Before(&cOther));
	AssertFalse(cDate.After(&cOther));

	//A later day, month or year, those after it earlier.
	cOther.Init(2026, 5, 11);
	AssertFalse(cDate.Equals(&cOther));
	AssertTrue(cDate.Before(&cOther));
	AssertFalse(cDate.After(&cOther));
	cOther.Init(2026, 6, 1);
	AssertFalse(cDate.Equals(&cOther));
	AssertTrue(cDate.Before(&cOther));
	AssertTrue(cOther.After(&cDate));
	cOther.Init(2027, 1, 1);
	AssertFalse(cDate.Equals(&cOther));
	AssertTrue(cDate.Before(&cOther));
	AssertTrue(cOther.After(&cDate));
	AssertFalse(cOther.Before(&cDate));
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
	TestDateSaveFails();
#ifndef __LIBC65__
	TestTimer();
	TestDateCompare();
#endif // !__LIBC65__

	TestStatistics();
}

