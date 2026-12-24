#include "BaseLib/Atomic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NativeThread.h"
#include "TestLib/Assert.h"


//Both are read by one thread and written by the other: AtomicLoad and AtomicStore.
struct STestNativeThread
{
	int32	iGo;
	int32	iDone;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestNativeThreadWaits(void* pvData)
{
	STestNativeThread*	psThread;

	psThread = (STestNativeThread*)pvData;
	while (AtomicLoad(&psThread->iGo) == 0)
	{
		ThreadSleep(1);
	}
	AtomicStore(&psThread->iDone, 1);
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

	sFirst.iGo = 0;
	sFirst.iDone = 0;
	sSecond.iGo = 1;
	sSecond.iDone = 0;

	cThread.Init();
	AssertFalse(cThread.IsStarted());
	AssertTrue(cThread.Start(TestNativeThreadWaits, &sFirst));
	sLogConfig = gcLogger.SetSilent();
	bStarted = cThread.Start(TestNativeThreadWaits, &sSecond);
	gcLogger.SetConfig(&sLogConfig);
	AssertFalse(bStarted);
	AssertTrue(cThread.IsStarted());

	AtomicStore(&sFirst.iGo, 1);
	cThread.Join();
	AssertInt(1, AtomicLoad(&sFirst.iDone));
	AssertInt(0, AtomicLoad(&sSecond.iDone));
	AssertFalse(cThread.IsStarted());

	AssertTrue(cThread.Start(TestNativeThreadWaits, &sSecond));
	cThread.Join();
	AssertInt(1, AtomicLoad(&sSecond.iDone));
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
