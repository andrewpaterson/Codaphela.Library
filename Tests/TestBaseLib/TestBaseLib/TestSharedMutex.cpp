#include "BaseLib/NativeThread.h"
#include "BaseLib/SharedMutex.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/Timer.h"
#include "TestLib/Assert.h"


#define TEST_SHARED_MUTEX_THREADS	8
#define TEST_SHARED_MUTEX_STEPS		20000
#define TEST_SHARED_MUTEX_WAIT		10000		//Milliseconds a thread that should get the lock at once is given.


//////////////////////////////////////////////////////////////////////////
//
// Held and let go exclusively and shared, in turn, on one thread.
//
//////////////////////////////////////////////////////////////////////////
void TestSharedMutexLockUnlock(void)
{
	CSharedMutex	cMutex;
	int				iSteps;

	iSteps = 0;
	cMutex.Init();
	cMutex.Lock();
	iSteps++;
	cMutex.Unlock();
	cMutex.LockShared();
	iSteps++;
	cMutex.UnlockShared();
	cMutex.Lock();
	iSteps++;
	cMutex.Unlock();
	cMutex.Kill();
	AssertInt(3, iSteps);
}


//The threads are started on the hosts and the HCP65's kernal only (NO_65_THREADS).
#ifndef NO_65_THREADS


//A mutex another thread takes shared, and whether it got it.
struct STestSharedMutexReader
{
	CSharedMutex	cMutex;
	int32			iHeld;		//1 once the thread holds it (AtomicStore).
};


static void TestSharedMutexReaderThread(void* pvReader)
{
	STestSharedMutexReader*	psReader;

	psReader = (STestSharedMutexReader*)pvReader;
	psReader->cMutex.LockShared();
	AtomicStore(&psReader->iHeld, 1);
	psReader->cMutex.UnlockShared();
}


//Waits up to iMilliseconds for the reader to hold the mutex.
static bool TestSharedMutexWaitForReader(STestSharedMutexReader* psReader, int iMilliseconds)
{
	int64	iStart;

	iStart = GetDebugTickCount();
	while ((AtomicLoad(&psReader->iHeld) == 0) && (GetDebugTickCount() - iStart < iMilliseconds))
	{
		ThreadSleep(1);
	}
	return AtomicLoad(&psReader->iHeld) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Held shared, another thread takes it shared too, at once: on Linux too,
// where a CMutex's LockShared was its Lock (IndexLockPlan.txt B1).
//
//////////////////////////////////////////////////////////////////////////
void TestSharedMutexReaders(void)
{
	STestSharedMutexReader	sReader;
	CNativeThread			cThread;

	sReader.cMutex.Init();
	sReader.iHeld = 0;
	sReader.cMutex.LockShared();
	cThread.Init();
	AssertTrue(cThread.Start(TestSharedMutexReaderThread, &sReader));
	AssertTrue(TestSharedMutexWaitForReader(&sReader, TEST_SHARED_MUTEX_WAIT));
	sReader.cMutex.UnlockShared();
	cThread.Join();
	cThread.Kill();
	sReader.cMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Held exclusively, another thread can't take it shared until it is let
// go.
//
//////////////////////////////////////////////////////////////////////////
void TestSharedMutexWriterExcludes(void)
{
	STestSharedMutexReader	sReader;
	CNativeThread			cThread;

	sReader.cMutex.Init();
	sReader.iHeld = 0;
	sReader.cMutex.Lock();
	cThread.Init();
	AssertTrue(cThread.Start(TestSharedMutexReaderThread, &sReader));
	AssertFalse(TestSharedMutexWaitForReader(&sReader, 100));
	sReader.cMutex.Unlock();
	AssertTrue(TestSharedMutexWaitForReader(&sReader, TEST_SHARED_MUTEX_WAIT));
	cThread.Join();
	cThread.Kill();
	sReader.cMutex.Kill();
}


//Two counts writers keep equal under the lock, in steps another thread would come between, and readers check.
struct STestSharedMutexCounts
{
	CSharedMutex	cMutex;
	int64			iFirst;
	int64			iSecond;
	int32			iUnequal;	//Times a reader saw them differ (AtomicAdd).
};


static void TestSharedMutexWriterThread(void* pvCounts)
{
	STestSharedMutexCounts*	psCounts;
	size					i;

	psCounts = (STestSharedMutexCounts*)pvCounts;
	for (i = 0; i < TEST_SHARED_MUTEX_STEPS; i++)
	{
		psCounts->cMutex.Lock();
		psCounts->iFirst++;
		if ((i & 1023) == 0)
		{
			ThreadYield();
		}
		psCounts->iSecond++;
		psCounts->cMutex.Unlock();
	}
}


static void TestSharedMutexCheckerThread(void* pvCounts)
{
	STestSharedMutexCounts*	psCounts;
	size					i;

	psCounts = (STestSharedMutexCounts*)pvCounts;
	for (i = 0; i < TEST_SHARED_MUTEX_STEPS; i++)
	{
		psCounts->cMutex.LockShared();
		if (psCounts->iFirst != psCounts->iSecond)
		{
			AtomicAdd(&psCounts->iUnequal, 1);
		}
		psCounts->cMutex.UnlockShared();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writers and readers together: no writer's addition is lost and no
// reader sees one half made.
//
//////////////////////////////////////////////////////////////////////////
void TestSharedMutexWritersAndReaders(void)
{
	STestSharedMutexCounts	sCounts;
	CNativeThread			acThreads[TEST_SHARED_MUTEX_THREADS];
	size					i;

	sCounts.cMutex.Init();
	sCounts.iFirst = 0;
	sCounts.iSecond = 0;
	sCounts.iUnequal = 0;
	for (i = 0; i < TEST_SHARED_MUTEX_THREADS; i++)
	{
		acThreads[i].Init();
		acThreads[i].Start(((i & 1) == 0) ? TestSharedMutexWriterThread : TestSharedMutexCheckerThread, &sCounts);
	}
	for (i = 0; i < TEST_SHARED_MUTEX_THREADS; i++)
	{
		acThreads[i].Join();
		acThreads[i].Kill();
	}
	AssertLong((int64)(TEST_SHARED_MUTEX_THREADS / 2) * TEST_SHARED_MUTEX_STEPS, sCounts.iFirst);
	AssertLong(sCounts.iFirst, sCounts.iSecond);
	AssertInt(0, sCounts.iUnequal);
	sCounts.cMutex.Kill();
}


#endif // !NO_65_THREADS


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSharedMutex(void)
{
	BeginTests();

	TestSharedMutexLockUnlock();
#ifndef NO_65_THREADS
	TestSharedMutexReaders();
	TestSharedMutexWriterExcludes();
	TestSharedMutexWritersAndReaders();
#endif // !NO_65_THREADS

	TestStatistics();
}

