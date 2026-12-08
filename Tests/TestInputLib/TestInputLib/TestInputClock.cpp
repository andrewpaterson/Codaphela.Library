#include "InputLib/InputClock.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Another clock's times (an X server's) taken to ours: matched by the
// first event; an event read late keeps its own time, one read too soon
// for the match moves it; an event read over INPUT_CLOCK_MAX_AGE late,
// or the other clock going back, match it again; 32 bits wrap.
//
//////////////////////////////////////////////////////////////////////////
void TestInputClockTimes(void)
{
	SInputClock	sClock;

	sClock.Init();

	//The first event is taken as made when it is read: their 1000 is our 50000.
	AssertLong(50000, sClock.Tick(1000, 50000));

	//Read at once, and read 600 ms late after a paint: made when their clock says.
	AssertLong(50100, sClock.Tick(1100, 50100));
	AssertLong(50200, sClock.Tick(1200, 50800));

	//Read sooner than the match allows (the first was read 30 ms late): the clocks are matched by it.
	AssertLong(50870, sClock.Tick(1900, 50870));
	AssertLong(50900, sClock.Tick(1930, 50960));

	//Read 6 s late: taken as made when read, and matched by it; the next, read 130 ms late, is ahead of that match and
	//taken as made when read too, and matched again; the one after is made when their clock says.
	AssertLong(58000, sClock.Tick(2000, 58000));
	AssertLong(58100, sClock.Tick(9000, 58100));
	AssertLong(58200, sClock.Tick(9100, 58300));

	//Their clock went back (the server restarted): matched again.
	AssertLong(60000, sClock.Tick(10, 60000));
	AssertLong(60040, sClock.Tick(50, 60100));

	//Our clock runs 2 ms in 1000 fast of theirs (a remote display's): an event read at once seems older each time,
	//until one is over 5 s old and they are matched again.
	AssertLong(1060000, sClock.Tick(1000010, 1062000));
	AssertLong(3066000, sClock.Tick(3000010, 3066000));
	AssertLong(3066100, sClock.Tick(3000110, 3066100));

	//Their 32 bits wrap: still made when their clock says.
	sClock.Init();
	AssertLong(70000, sClock.Tick(0xFFFFFF00, 70000));
	AssertLong(70356, sClock.Tick(100, 70400));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInputClock(void)
{
	BeginTests();

	TestInputClockTimes();

	TestStatistics();
}

