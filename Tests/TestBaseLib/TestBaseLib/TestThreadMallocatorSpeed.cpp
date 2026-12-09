//CThreadMallocator isn't built for the 65C64 or the W65C816, whose compiler is given every test's source.
#ifndef __LIBC65__
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Define.h"
#ifdef LINUX_GNU
#include <unistd.h>
#else
#include "BaseLib/WindowsHeaders.h"
//Define.h targets Windows XP, where psapi.h has only psapi.lib's GetProcessMemoryInfo; version 2 makes it kernel32's
//K32GetProcessMemoryInfo (Windows 7 on), so nothing more is linked.
#define PSAPI_VERSION 2
#include <psapi.h>
#endif // LINUX_GNU
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/ThreadMallocator.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "TestLib/Assert.h"


//How long CThreadMallocator takes beside malloc, in the ways allocators get used.  It asserts only that each ran;
//set THREAD_MALLOCATOR_SPEED (to how many times longer to run, 1 or more) and it logs the nanoseconds each
//operation took, which are the numbers in StandardLib/ThreadSafetyPlan.txt's allocator tables.  Measure a Release
//build.

#define TEST_THREAD_MALLOCATOR_SPEED_THREADS	12


struct STestMallocatorSpeed
{
	const char*		szName;
	void*			(*Malloc)(lsize uiBytes);
	void*			(*Realloc)(void* pv, lsize uiBytes);
	void			(*Free)(void* pv);
};


static void* TestMallocatorSpeedSystemMalloc(lsize uiBytes) { return malloc(uiBytes); }
static void* TestMallocatorSpeedSystemRealloc(void* pv, lsize uiBytes) { return realloc(pv, uiBytes); }
static void  TestMallocatorSpeedSystemFree(void* pv) { free(pv); }
static void* TestMallocatorSpeedThreadMalloc(lsize uiBytes) { return gcThreadMallocator.Malloc(uiBytes); }
static void* TestMallocatorSpeedThreadRealloc(void* pv, lsize uiBytes) { return gcThreadMallocator.Realloc(pv, uiBytes); }
static void  TestMallocatorSpeedThreadFree(void* pv) { gcThreadMallocator.Free(pv); }


static STestMallocatorSpeed	gasTestMallocatorSpeed[2] =
{
	{ "malloc",				TestMallocatorSpeedSystemMalloc, TestMallocatorSpeedSystemRealloc, TestMallocatorSpeedSystemFree },
	{ "CThreadMallocator",	TestMallocatorSpeedThreadMalloc, TestMallocatorSpeedThreadRealloc, TestMallocatorSpeedThreadFree },
};


//////////////////////////////////////////////////////////////////////////
//
// How many times longer than the quick run that is the test: 1 unless THREAD_MALLOCATOR_SPEED says.
//
//////////////////////////////////////////////////////////////////////////
static size TestMallocatorSpeedScale(void)
{
	char*	szScale;
	int		iScale;

	szScale = getenv("THREAD_MALLOCATOR_SPEED");
	iScale = szScale ? atoi(szScale) : 1;
	return (iScale < 1) ? 1 : (size)iScale;
}


static uint32 TestMallocatorSpeedNext(uint32* puiRandom)
{
	uint32	ui;

	ui = *puiRandom;
	ui ^= ui << 13;
	ui ^= ui >> 17;
	ui ^= ui << 5;
	*puiRandom = ui;
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of these returns the nanoseconds one operation took.
//
//////////////////////////////////////////////////////////////////////////
static float TestMallocatorSpeedPairs(STestMallocatorSpeed* psMallocator, lsize uiBytes, size uiCount)
{
	void*	pv;
	int64	iStart;
	size	i;

	iStart = GetDebugMicroseconds();
	for (i = 0; i < uiCount; i++)
	{
		pv = psMallocator->Malloc(uiBytes);
		*(volatile uint8*)pv = 1;
		psMallocator->Free(pv);
	}
	return (float)(GetDebugMicroseconds() - iStart) * 1000.0f / (float)uiCount;
}


static float TestMallocatorSpeedChurn(STestMallocatorSpeed* psMallocator, size uiLive, lsize uiMaxBytes, size uiCount, uint32 uiSeed)
{
	void**	apv;
	int64	iStart;
	uint32	uiRandom;
	size	uiSlot;
	size	i;
	float	fNanoseconds;

	uiRandom = uiSeed;
	apv = (void**)malloc(uiLive * sizeof(void*));
	for (i = 0; i < uiLive; i++)
	{
		apv[i] = psMallocator->Malloc(16 + TestMallocatorSpeedNext(&uiRandom) % uiMaxBytes);
	}

	iStart = GetDebugMicroseconds();
	for (i = 0; i < uiCount; i++)
	{
		uiSlot = TestMallocatorSpeedNext(&uiRandom) % uiLive;
		psMallocator->Free(apv[uiSlot]);
		apv[uiSlot] = psMallocator->Malloc(16 + TestMallocatorSpeedNext(&uiRandom) % uiMaxBytes);
		*(volatile uint8*)apv[uiSlot] = 1;
	}
	fNanoseconds = (float)(GetDebugMicroseconds() - iStart) * 1000.0f / (float)uiCount;

	for (i = 0; i < uiLive; i++)
	{
		psMallocator->Free(apv[i]);
	}
	free(apv);
	return fNanoseconds;
}


static float TestMallocatorSpeedBatches(STestMallocatorSpeed* psMallocator, size uiBatch, lsize uiBytes, size uiRounds)
{
	void**	apv;
	int64	iStart;
	size	uiRound;
	size	i;
	float	fNanoseconds;

	apv = (void**)malloc(uiBatch * sizeof(void*));
	iStart = GetDebugMicroseconds();
	for (uiRound = 0; uiRound < uiRounds; uiRound++)
	{
		for (i = 0; i < uiBatch; i++)
		{
			apv[i] = psMallocator->Malloc(uiBytes);
			*(volatile uint8*)apv[i] = 1;
		}
		for (i = 0; i < uiBatch; i++)
		{
			psMallocator->Free(apv[i]);
		}
	}
	fNanoseconds = (float)(GetDebugMicroseconds() - iStart) * 1000.0f / ((float)uiBatch * (float)uiRounds);
	free(apv);
	return fNanoseconds;
}


//An array that grows from uiFirst bytes to uiLast (doubling, or by uiStep bytes each time when that isn't 0) with
//another allocation made behind it: the object system's scratch arrays, and an index tree's nodes gaining children.
static float TestMallocatorSpeedGrowing(STestMallocatorSpeed* psMallocator, lsize uiFirst, lsize uiLast, lsize uiStep, size uiCount)
{
	void*	pv;
	void*	pvBehind;
	lsize	uiBytes;
	int64	iStart;
	size	uiReallocs;
	size	i;

	uiReallocs = 0;
	iStart = GetDebugMicroseconds();
	for (i = 0; i < uiCount; i++)
	{
		pv = psMallocator->Malloc(uiFirst);
		pvBehind = psMallocator->Malloc(48);
		for (uiBytes = uiStep ? uiFirst + uiStep : uiFirst * 2; uiBytes <= uiLast; uiBytes = uiStep ? uiBytes + uiStep : uiBytes * 2)
		{
			pv = psMallocator->Realloc(pv, uiBytes);
			*(volatile uint8*)pv = 1;
			uiReallocs++;
		}
		psMallocator->Free(pvBehind);
		psMallocator->Free(pv);
	}
	return (float)(GetDebugMicroseconds() - iStart) * 1000.0f / (float)uiReallocs;
}


struct STestMallocatorSpeedThread
{
	CNativeThread			cThread;
	STestMallocatorSpeed*	psMallocator;
	void**					apvShared;		//NULL: the thread churns blocks of its own.
	size					uiCount;
	uint32					uiSeed;
	float					fNanoseconds;
};


#define TEST_THREAD_MALLOCATOR_SPEED_SHARED		4096


static void TestMallocatorSpeedThread(void* pvThread)
{
	STestMallocatorSpeedThread*		psThread;
	void*							pvNew;
	uint32							uiRandom;
	int64							iStart;
	size							i;

	psThread = (STestMallocatorSpeedThread*)pvThread;
	if (!psThread->apvShared)
	{
		psThread->fNanoseconds = TestMallocatorSpeedChurn(psThread->psMallocator, 2000, 512, psThread->uiCount, psThread->uiSeed);
		return;
	}

	//Every block is freed by whichever thread next swaps one into its slot.
	uiRandom = psThread->uiSeed;
	iStart = GetDebugMicroseconds();
	for (i = 0; i < psThread->uiCount; i++)
	{
		pvNew = psThread->psMallocator->Malloc(16 + TestMallocatorSpeedNext(&uiRandom) % 512);
		*(volatile uint8*)pvNew = 1;
		psThread->psMallocator->Free(AtomicExchangePointer(&psThread->apvShared[TestMallocatorSpeedNext(&uiRandom) % TEST_THREAD_MALLOCATOR_SPEED_SHARED], pvNew));
	}
	psThread->fNanoseconds = (float)(GetDebugMicroseconds() - iStart) * 1000.0f / (float)psThread->uiCount;
}


//The nanoseconds an operation took on each thread, averaged: the same on any number of threads if the allocator
//doesn't get in its own way.
static float TestMallocatorSpeedThreads(STestMallocatorSpeed* psMallocator, size uiThreads, bool bShared, size uiCount)
{
	static void*				apvShared[TEST_THREAD_MALLOCATOR_SPEED_SHARED];
	STestMallocatorSpeedThread	asThreads[TEST_THREAD_MALLOCATOR_SPEED_THREADS];
	float						fNanoseconds;
	size						i;

	memset(apvShared, 0, sizeof(apvShared));
	for (i = 0; i < uiThreads; i++)
	{
		asThreads[i].psMallocator = psMallocator;
		asThreads[i].apvShared = bShared ? apvShared : NULL;
		asThreads[i].uiCount = uiCount;
		asThreads[i].uiSeed = 12345 + (uint32)i * 7919;
		asThreads[i].fNanoseconds = 0.0f;
		asThreads[i].cThread.Init();
		asThreads[i].cThread.Start(TestMallocatorSpeedThread, &asThreads[i]);
	}

	fNanoseconds = 0.0f;
	for (i = 0; i < uiThreads; i++)
	{
		asThreads[i].cThread.Join();
		asThreads[i].cThread.Kill();
		fNanoseconds += asThreads[i].fNanoseconds;
	}
	for (i = 0; i < TEST_THREAD_MALLOCATOR_SPEED_SHARED; i++)
	{
		psMallocator->Free(apvShared[i]);
	}
	return fNanoseconds / (float)uiThreads;
}


//The long run (ThreadSafetyPlan.txt step 30): whether an allocator holds more and more memory from the system as a
//program runs for a long time, its block sizes changing.  Off unless THREAD_MALLOCATOR_LONG gives its minutes;
//THREAD_MALLOCATOR_LONG_THREADS says how many threads (4 if not), and THREAD_MALLOCATOR_LONG_WITH=malloc runs it on
//malloc instead of CThreadMallocator.  Run each allocator in a process of its own: the memory measured is the
//process's resident memory.
//Each thread keeps TEST_THREAD_MALLOCATOR_LONG_LIVE blocks of its own and swaps blocks into slots shared by all
//threads (so other threads free them), and ends after a while, a new thread taking its place.  The blocks' sizes rise
//from 16 to 32 bytes up to 8 to 16 KB and back down, twice: a size's lists filled in one part of a cycle go unused in
//the rest.  The two cycles ask for the same, so an allocator that fragments holds more in the second.
#define TEST_THREAD_MALLOCATOR_LONG_LIVE		2000
#define TEST_THREAD_MALLOCATOR_LONG_SHARED		4096
#define TEST_THREAD_MALLOCATOR_LONG_LIFE		20000000	//A thread's life, microseconds.
#define TEST_THREAD_MALLOCATOR_LONG_LOG			10000000	//Between lines logged, microseconds.


struct STestMallocatorLongThread
{
	CNativeThread			cThread;
	STestMallocatorSpeed*	psMallocator;
	void**					apvShared;
	int64					iRunStart;		//When the run began, microseconds.
	int64					iRunLength;
	int64					iLife;			//How long this thread runs, microseconds.
	uint32					uiSeed;
	int32					iLive;			//Bytes this thread allocated less those it freed; it alone writes it.
	int32					iDone;
	int64					iOperations;
};


//////////////////////////////////////////////////////////////////////////
//
// The process's resident memory, bytes.
//
//////////////////////////////////////////////////////////////////////////
static int64 TestMallocatorLongResident(void)
{
#ifdef LINUX_GNU
	FILE*	pFile;
	long	iPages;
	long	iResident;

	iResident = 0;
	pFile = fopen("/proc/self/statm", "r");
	if (pFile)
	{
		if (fscanf(pFile, "%ld %ld", &iPages, &iResident) != 2)
		{
			iResident = 0;
		}
		fclose(pFile);
	}
	return (int64)iResident * (int64)sysconf(_SC_PAGESIZE);
#else
	PROCESS_MEMORY_COUNTERS	sCounters;

	if (!GetProcessMemoryInfo(GetCurrentProcess(), &sCounters, sizeof(sCounters)))
	{
		return 0;
	}
	return (int64)sCounters.WorkingSetSize;
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
// The size of a block asked for at iNow: its range rises and falls twice over the run.
//
//////////////////////////////////////////////////////////////////////////
static uint32 TestMallocatorLongSize(STestMallocatorLongThread* psThread, int64 iNow, uint32* puiRandom)
{
	int64	iCycle;
	int64	iPlace;
	int		iShift;
	uint32	uiMost;

	iCycle = psThread->iRunLength / 2;
	iPlace = ((iNow - psThread->iRunStart) % iCycle) * 2000 / iCycle;
	if (iPlace > 1000)
	{
		iPlace = 2000 - iPlace;
	}
	iShift = (int)(iPlace * 9 / 1000);
	uiMost = (uint32)32 << iShift;
	return uiMost / 2 + TestMallocatorSpeedNext(puiRandom) % (uiMost / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A block of uiBytes, its size kept in its first four bytes for whichever thread frees it.
//
//////////////////////////////////////////////////////////////////////////
static void* TestMallocatorLongMalloc(STestMallocatorLongThread* psThread, uint32 uiBytes, int32* piLive)
{
	void*	pv;

	pv = psThread->psMallocator->Malloc(uiBytes);
	*(uint32*)pv = uiBytes;
	*piLive += (int32)uiBytes;
	return pv;
}


static void TestMallocatorLongFree(STestMallocatorLongThread* psThread, void* pv, int32* piLive)
{
	if (pv)
	{
		*piLive -= (int32)*(uint32*)pv;
		psThread->psMallocator->Free(pv);
	}
}


static void TestMallocatorLongThread(void* pvThread)
{
	STestMallocatorLongThread*	psThread;
	void*						apv[TEST_THREAD_MALLOCATOR_LONG_LIVE];
	void*						pvNew;
	uint32						uiRandom;
	int64						iStart;
	int64						iNow;
	int64						iOperations;
	int32						iLive;
	size						uiSlot;
	size						i;

	psThread = (STestMallocatorLongThread*)pvThread;
	uiRandom = psThread->uiSeed;
	iStart = GetDebugMicroseconds();
	iNow = iStart;
	iLive = 0;
	for (i = 0; i < TEST_THREAD_MALLOCATOR_LONG_LIVE; i++)
	{
		apv[i] = TestMallocatorLongMalloc(psThread, TestMallocatorLongSize(psThread, iNow, &uiRandom), &iLive);
	}

	iOperations = 0;
	while ((iNow - iStart < psThread->iLife) && (iNow - psThread->iRunStart < psThread->iRunLength))
	{
		for (i = 0; i < 256; i++)
		{
			pvNew = TestMallocatorLongMalloc(psThread, TestMallocatorLongSize(psThread, iNow, &uiRandom), &iLive);
			if ((TestMallocatorSpeedNext(&uiRandom) & 7) == 0)
			{
				TestMallocatorLongFree(psThread, AtomicExchangePointer(&psThread->apvShared[TestMallocatorSpeedNext(&uiRandom) % TEST_THREAD_MALLOCATOR_LONG_SHARED], pvNew), &iLive);
			}
			else
			{
				uiSlot = TestMallocatorSpeedNext(&uiRandom) % TEST_THREAD_MALLOCATOR_LONG_LIVE;
				TestMallocatorLongFree(psThread, apv[uiSlot], &iLive);
				apv[uiSlot] = pvNew;
			}
		}
		iOperations += 256;
		AtomicStore(&psThread->iLive, iLive);
		iNow = GetDebugMicroseconds();
	}

	for (i = 0; i < TEST_THREAD_MALLOCATOR_LONG_LIVE; i++)
	{
		TestMallocatorLongFree(psThread, apv[i], &iLive);
	}
	psThread->iOperations = iOperations;
	AtomicStore(&psThread->iLive, iLive);
	AtomicStore(&psThread->iDone, 1);
}


static void TestMallocatorLongStart(STestMallocatorLongThread* psThread, int64 iLife, uint32 uiSeed)
{
	psThread->iLife = iLife;
	psThread->uiSeed = uiSeed;
	psThread->iDone = 0;
	psThread->iOperations = 0;
	psThread->cThread.Init();
	psThread->cThread.Start(TestMallocatorLongThread, psThread);
}


//////////////////////////////////////////////////////////////////////////
//
// Logs the live and resident megabytes every TEST_THREAD_MALLOCATOR_LONG_LOG, and asserts that the second cycle's
// most resident is within a quarter (and 16 MB) of the first's, and that when every thread has ended what is resident
// is about what is live (half as much again, 16 MB and 3 MB a thread).
//
//////////////////////////////////////////////////////////////////////////
static void TestThreadMallocatorLong(void)
{
	static void*				apvShared[TEST_THREAD_MALLOCATOR_LONG_SHARED];
	STestMallocatorLongThread	asThreads[TEST_THREAD_MALLOCATOR_SPEED_THREADS];
	STestMallocatorSpeed*		psMallocator;
	char*						szThreads;
	char*						szWith;
	size						uiThreads;
	int64						iStart;
	int64						iNow;
	int64						iNextLog;
	int64						iRunLength;
	int64						iBaseline;
	int64						iResident;
	int64						iEndedResident;
	int64						aiMostResident[2];
	int64						iLive;
	int64						iLiveEnded;		//What threads that have ended left live (blocks in the shared slots).
	int64						iOperations;
	size						uiRunning;
	size						uiRestarts;
	uint32						uiSeed;
	int							iHalf;
	size						i;

	iRunLength = (int64)atoi(getenv("THREAD_MALLOCATOR_LONG")) * 60000000;
	szThreads = getenv("THREAD_MALLOCATOR_LONG_THREADS");
	uiThreads = szThreads ? (size)atoi(szThreads) : 4;
	if ((uiThreads < 1) || (uiThreads > TEST_THREAD_MALLOCATOR_SPEED_THREADS) || (iRunLength <= 0))
	{
		AssertTrue(false);
		return;
	}
	szWith = getenv("THREAD_MALLOCATOR_LONG_WITH");
	psMallocator = (szWith && (StringCompare(szWith, "malloc") == 0)) ? &gasTestMallocatorSpeed[0] : &gasTestMallocatorSpeed[1];
	gcLogger.Info2("Long run: ", psMallocator->szName, ", ", SizeToString(uiThreads), " threads, ", IntToString((int)(iRunLength / 60000000)), " minutes", NULL);

	memset(apvShared, 0, sizeof(apvShared));
	iBaseline = TestMallocatorLongResident();
	iStart = GetDebugMicroseconds();
	uiSeed = 4321;
	for (i = 0; i < uiThreads; i++)
	{
		asThreads[i].psMallocator = psMallocator;
		asThreads[i].apvShared = apvShared;
		asThreads[i].iRunStart = iStart;
		asThreads[i].iRunLength = iRunLength;
		asThreads[i].iLive = 0;
		TestMallocatorLongStart(&asThreads[i], TEST_THREAD_MALLOCATOR_LONG_LIFE * (int64)(i + 1) / (int64)uiThreads, uiSeed++ * 7919);
	}

	aiMostResident[0] = 0;
	aiMostResident[1] = 0;
	iOperations = 0;
	iLiveEnded = 0;
	uiRestarts = 0;
	iNextLog = iStart + TEST_THREAD_MALLOCATOR_LONG_LOG;
	uiRunning = uiThreads;
	while (uiRunning > 0)
	{
		ThreadSleep(100);
		iNow = GetDebugMicroseconds();
		uiRunning = 0;
		iLive = 0;
		for (i = 0; i < uiThreads; i++)
		{
			if (AtomicLoad(&asThreads[i].iDone) == 1)
			{
				asThreads[i].cThread.Join();
				asThreads[i].cThread.Kill();
				iOperations += asThreads[i].iOperations;
				iLiveEnded += asThreads[i].iLive;
				asThreads[i].iLive = 0;
				asThreads[i].iDone = 2;
				if (iNow - iStart < iRunLength)
				{
					TestMallocatorLongStart(&asThreads[i], TEST_THREAD_MALLOCATOR_LONG_LIFE, uiSeed++ * 7919);
					uiRestarts++;
				}
			}
			if (asThreads[i].iDone != 2)
			{
				uiRunning++;
			}
			iLive += AtomicLoad(&asThreads[i].iLive);
		}
		iLive += iLiveEnded;

		iResident = TestMallocatorLongResident() - iBaseline;
		iHalf = (iNow - iStart < iRunLength / 2) ? 0 : 1;
		if (iResident > aiMostResident[iHalf])
		{
			aiMostResident[iHalf] = iResident;
		}
		if (iNow >= iNextLog)
		{
			gcLogger.Info2("Long run, second ", IntToString((int)((iNow - iStart) / 1000000)), ": live ", IntToString((int)(iLive >> 20)), " MB, resident ", IntToString((int)(iResident >> 20)), " MB, threads started ", SizeToString(uiThreads + uiRestarts), NULL);
			iNextLog += TEST_THREAD_MALLOCATOR_LONG_LOG;
		}
	}

	//Every thread has ended: what is resident is what the shared slots hold and what the allocator keeps.
	iEndedResident = TestMallocatorLongResident() - iBaseline;
	gcLogger.Info2("Long run, every thread ended: live ", IntToString((int)(iLiveEnded >> 20)), " MB, resident ", IntToString((int)(iEndedResident >> 20)), " MB, of which big blocks kept ", IntToString((int)(gcThreadMallocator.KeptBytes() >> 20)), " MB", NULL);

	for (i = 0; i < TEST_THREAD_MALLOCATOR_LONG_SHARED; i++)
	{
		if (apvShared[i])
		{
			psMallocator->Free(apvShared[i]);
		}
	}
	gcLogger.Info2("Long run, the shared slots freed too: resident ", IntToString((int)((TestMallocatorLongResident() - iBaseline) >> 20)), " MB", NULL);
	gcLogger.Info2("Long run done: ", IntToString((int)(iOperations / 1000000)), " million swaps, most resident ", IntToString((int)(aiMostResident[0] >> 20)), " MB in the first cycle and ", IntToString((int)(aiMostResident[1] >> 20)), " MB in the second", NULL);
	AssertTrue(aiMostResident[1] <= aiMostResident[0] + aiMostResident[0] / 4 + ((int64)16 << 20));

	//An ended thread's arena is emptied (ThreadSafetyPlan.txt question 5): 3 minutes at 12 threads left 201 MB
	//resident before, 33 after (glibc 35).  The other two ways keep memory for the next thread, by choice.
	if ((psMallocator != &gasTestMallocatorSpeed[1]) || (gcThreadMallocator.GetThreadEnded() == TME_GiveBack))
	{
		AssertTrue(iEndedResident <= iLiveEnded + iLiveEnded / 2 + ((int64)16 << 20) + (int64)uiThreads * ((int64)3 << 20));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//THREAD_MALLOCATOR_ENDED says what a thread that ends does with its arena: "giveback" (the default), "keepchunk" or
//"leave" (CThreadMallocator::SetThreadEnded).
static void TestMallocatorSpeedSetThreadEnded(void)
{
	char*	szEnded;

	szEnded = getenv("THREAD_MALLOCATOR_ENDED");
	if ((szEnded == NULL) || (StringCompare(szEnded, "giveback") == 0))
	{
		gcThreadMallocator.SetThreadEnded(TME_GiveBack);
	}
	else if (StringCompare(szEnded, "keepchunk") == 0)
	{
		gcThreadMallocator.SetThreadEnded(TME_KeepChunk);
	}
	else if (StringCompare(szEnded, "leave") == 0)
	{
		gcThreadMallocator.SetThreadEnded(TME_Leave);
	}
	else
	{
		AssertTrue(false);
		return;
	}
	gcLogger.Info2("A thread that ends: ", szEnded ? szEnded : "giveback", NULL);
}


static void TestMallocatorSpeedLog(const char* szWhat, float* afNanoseconds)
{
	if (getenv("THREAD_MALLOCATOR_SPEED"))
	{
		//In tenths, as whole numbers: printing a float needs the number control, which TestBaseLib doesn't start.
		gcLogger.Info2(szWhat, ": ", gasTestMallocatorSpeed[0].szName, " ", IntToString((int)afNanoseconds[0]), ".", IntToString((int)(afNanoseconds[0] * 10.0f) % 10), " ns, ",
				gasTestMallocatorSpeed[1].szName, " ", IntToString((int)afNanoseconds[1]), ".", IntToString((int)(afNanoseconds[1] * 10.0f) % 10), " ns", NULL);
	}
	AssertTrue(afNanoseconds[0] >= 0.0f);
	AssertTrue(afNanoseconds[1] >= 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestThreadMallocatorSpeed(void)
{
	static const size	auiThreads[5] = { 1, 2, 4, 8, TEST_THREAD_MALLOCATOR_SPEED_THREADS };
	float				afNanoseconds[2];
	char				szWhat[64];
	size				uiScale;
	size				uiThreads;
	size				i;
	size				j;

	BeginTests();

	TestMallocatorSpeedSetThreadEnded();
	if (getenv("THREAD_MALLOCATOR_LONG"))
	{
		TestThreadMallocatorLong();
		gcThreadMallocator.SetThreadEnded(TME_GiveBack);
		TestStatistics();
		return;
	}

	uiScale = TestMallocatorSpeedScale();
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedPairs(&gasTestMallocatorSpeed[i], 64, 20000 * uiScale); }
	TestMallocatorSpeedLog("malloc + free, 64 bytes", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedPairs(&gasTestMallocatorSpeed[i], 256, 20000 * uiScale); }
	TestMallocatorSpeedLog("malloc + free, 256 bytes", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedPairs(&gasTestMallocatorSpeed[i], 16384, 20000 * uiScale); }
	TestMallocatorSpeedLog("malloc + free, 16 KB", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedPairs(&gasTestMallocatorSpeed[i], 2 * THREAD_MALLOCATOR_ARENA_BYTES, 200 * uiScale); }
	TestMallocatorSpeedLog("malloc + free, 2 MB", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedChurn(&gasTestMallocatorSpeed[i], 2000, 512, 20000 * uiScale, 777); }
	TestMallocatorSpeedLog("churn, 2000 live, 16 to 528 bytes", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedChurn(&gasTestMallocatorSpeed[i], 20000, 4096, 20000 * uiScale, 778); }
	TestMallocatorSpeedLog("churn, 20000 live, 16 to 4112 bytes", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedBatches(&gasTestMallocatorSpeed[i], 10000, 100, uiScale); }
	TestMallocatorSpeedLog("10000 of 100 bytes, then all freed", afNanoseconds);
	//20000, not 2000: the first few thousand of these walk a chunk's memory before any is used again, and fault its
	//pages in (ThreadSafetyPlan.txt question 7).  At 2000 that was what was timed: 3 times glibc, where after it it
	//is quicker than glibc.
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedGrowing(&gasTestMallocatorSpeed[i], 16, 4096, 0, 20000 * uiScale); }
	TestMallocatorSpeedLog("realloc doubling, 16 to 4096 bytes", afNanoseconds);
	for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedGrowing(&gasTestMallocatorSpeed[i], 8, 256, 8, 1000 * uiScale); }
	TestMallocatorSpeedLog("realloc by 8 bytes, 8 to 256", afNanoseconds);

	for (j = 0; j < 5; j++)
	{
		uiThreads = auiThreads[j];
		for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedThreads(&gasTestMallocatorSpeed[i], uiThreads, false, 5000 * uiScale); }
		strcpy(szWhat, "churn, each thread its own blocks, threads ");
		strcat(szWhat, IntToString((int)uiThreads));
		TestMallocatorSpeedLog(szWhat, afNanoseconds);
	}
	for (j = 0; j < 5; j++)
	{
		uiThreads = auiThreads[j];
		for (i = 0; i < 2; i++) { afNanoseconds[i] = TestMallocatorSpeedThreads(&gasTestMallocatorSpeed[i], uiThreads, true, 5000 * uiScale); }
		strcpy(szWhat, "every block freed by another thread, threads ");
		strcat(szWhat, IntToString((int)uiThreads));
		TestMallocatorSpeedLog(szWhat, afNanoseconds);
	}

	TestStatistics();
}


#endif // !__LIBC65__

