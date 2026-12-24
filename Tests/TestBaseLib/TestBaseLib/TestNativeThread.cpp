#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "TestLib/Assert.h"


struct STestNativeThread
{
	volatile bool	bGo;
	volatile bool	bDone;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestNativeThreadWaits(void* pvData)
{
	STestNativeThread*	psThread;

	psThread = (STestNativeThread*)pvData;
	while (!psThread->bGo)
	{
		ThreadSleep(1);
	}
	psThread->bDone = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A thread that is started can't be started again until it is joined: the
// first would have been lost, with nothing left to join it by.
//
//////////////////////////////////////////////////////////////////////////
void TestNativeThreadStartedAgain(void)
{
	CNativeThread		cThread;
	STestNativeThread	sFirst;
	STestNativeThread	sSecond;
	SLogConfig			sLogConfig;
	bool				bStarted;

	sFirst.bGo = false;
	sFirst.bDone = false;
	sSecond.bGo = true;
	sSecond.bDone = false;

	cThread.Init();
	AssertFalse(cThread.IsStarted());
	AssertTrue(cThread.Start(TestNativeThreadWaits, &sFirst));
	sLogConfig = gcLogger.SetSilent();
	bStarted = cThread.Start(TestNativeThreadWaits, &sSecond);
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bStarted);
	AssertTrue(cThread.IsStarted());

	sFirst.bGo = true;
	cThread.Join();
	AssertTrue(sFirst.bDone);
	AssertFalse(sSecond.bDone);
	AssertFalse(cThread.IsStarted());

	AssertTrue(cThread.Start(TestNativeThreadWaits, &sSecond));
	cThread.Join();
	AssertTrue(sSecond.bDone);
	cThread.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNativeThread(void)
{
	BeginTests();

	TestNativeThreadStartedAgain();

	TestStatistics();
}
