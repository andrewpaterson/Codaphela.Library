#include "BaseLib/GlobalMemory.h"
#include "BaseLib/JobsGroup.h"
#include "BaseLib/NativeThread.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "ThreadLib/AtomicInt.h"
#include "TestLib/Assert.h"


#define TEST_JOBS_GROUP_THREADS		4
#define TEST_JOBS_GROUP_ROUNDS		50
#define TEST_JOBS_GROUP_JOBS		40


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestJobsGroupCount(void* pvCount)
{
	((CAtomicInt*)pvCount)->Increment();
}


//////////////////////////////////////////////////////////////////////////
//
// Every job given has run by the time Wait returns, over the caller's
// thread, a pool of one and a pool of four.  With none given Wait returns
// at once, and Kill waits for what's been given.
//
//////////////////////////////////////////////////////////////////////////
static void TestJobsGroupRunAll(CJobs* pcJobs)
{
	CJobsGroup	cGroup;
	CAtomicInt	iRun;
	int			i;

	iRun.Set(0);
	cGroup.Init(pcJobs);
	AssertInt(pcJobs->NumThreads(), cGroup.NumThreads());
	cGroup.Wait();
	for (i = 0; i < TEST_JOBS_GROUP_JOBS; i++)
	{
		cGroup.Run(TestJobsGroupCount, &iRun);
	}
	cGroup.Wait();
	AssertInt(TEST_JOBS_GROUP_JOBS, iRun.Get());
	for (i = 0; i < TEST_JOBS_GROUP_JOBS; i++)
	{
		cGroup.Run(TestJobsGroupCount, &iRun);
	}
	cGroup.Kill();
	AssertInt(TEST_JOBS_GROUP_JOBS * 2, iRun.Get());
}


void TestJobsGroupThreads(void)
{
	CSerialJobs			cSerial;
	CWorkerThreadJobs	cOne;
	CWorkerThreadJobs	cFour;

	TestJobsGroupRunAll(&cSerial);
	cOne.Init(1);
	TestJobsGroupRunAll(&cOne);
	cOne.Kill();
	cFour.Init(4);
	TestJobsGroupRunAll(&cFour);
	cFour.Kill();
}


//A job that says it's begun and doesn't finish until it's let go.
struct STestJobsGroupHeld
{
	CAtomicInt	iBegun;
	CAtomicInt	iLetGo;
	CAtomicInt	iFinished;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestJobsGroupHold(void* pvHeld)
{
	STestJobsGroupHeld*	psHeld;

	psHeld = (STestJobsGroupHeld*)pvHeld;
	psHeld->iBegun.Increment();
	psHeld->iLetGo.WaitUntilAtLeast(1, 10000);
	psHeld->iFinished.Increment();
}


//////////////////////////////////////////////////////////////////////////
//
// A group's Wait returns with another's job still running on the pool,
// and the pool's own Wait is for them both.
//
//////////////////////////////////////////////////////////////////////////
void TestJobsGroupWaitsForItsOwn(void)
{
	CWorkerThreadJobs	cJobs;
	CJobsGroup			cHeld;
	CJobsGroup			cQuick;
	STestJobsGroupHeld	sHeld;
	CAtomicInt			iRun;
	int					i;

	sHeld.iBegun.Set(0);
	sHeld.iLetGo.Set(0);
	sHeld.iFinished.Set(0);
	iRun.Set(0);
	cJobs.Init(2);
	cHeld.Init(&cJobs);
	cQuick.Init(&cJobs);
	cHeld.Run(TestJobsGroupHold, &sHeld);
	AssertTrue(sHeld.iBegun.WaitUntilAtLeast(1, 10000));
	for (i = 0; i < TEST_JOBS_GROUP_JOBS; i++)
	{
		cQuick.Run(TestJobsGroupCount, &iRun);
	}
	cQuick.Wait();
	AssertInt(TEST_JOBS_GROUP_JOBS, iRun.Get());
	AssertInt(0, sHeld.iFinished.Get());

	sHeld.iLetGo.Set(1);
	cJobs.Wait();
	AssertInt(1, sHeld.iFinished.Get());
	cQuick.Kill();
	cHeld.Kill();
	cJobs.Kill();
}


//One of the threads sharing a pool: how many of its rounds had every job run by the time they'd been waited for.
struct STestJobsGroupSharer
{
	CJobs*	pcJobs;
	int		iWhole;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestJobsGroupShare(void* pvSharer)
{
	STestJobsGroupSharer*	psSharer;
	CJobsGroup				cGroup;
	CAtomicInt				iRun;
	int						iRound;
	int						i;

	psSharer = (STestJobsGroupSharer*)pvSharer;
	cGroup.Init(psSharer->pcJobs);
	for (iRound = 0; iRound < TEST_JOBS_GROUP_ROUNDS; iRound++)
	{
		iRun.Set(0);
		for (i = 0; i < TEST_JOBS_GROUP_JOBS; i++)
		{
			cGroup.Run(TestJobsGroupCount, &iRun);
		}
		cGroup.Wait();
		psSharer->iWhole += (iRun.Get() == TEST_JOBS_GROUP_JOBS) ? 1 : 0;
	}
	cGroup.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Several threads with a group each give one pool jobs at the same time,
// again and again.
//
//////////////////////////////////////////////////////////////////////////
void TestJobsGroupShared(void)
{
	CWorkerThreadJobs		cJobs;
	STestJobsGroupSharer	asSharers[TEST_JOBS_GROUP_THREADS];
	CNativeThread			acThreads[TEST_JOBS_GROUP_THREADS];
	int						i;

	cJobs.Init(3);
	for (i = 0; i < TEST_JOBS_GROUP_THREADS; i++)
	{
		asSharers[i].pcJobs = &cJobs;
		asSharers[i].iWhole = 0;
		acThreads[i].Init();
		AssertTrue(acThreads[i].Start(TestJobsGroupShare, &asSharers[i]));
	}
	for (i = 0; i < TEST_JOBS_GROUP_THREADS; i++)
	{
		acThreads[i].Join();
		acThreads[i].Kill();
		AssertInt(TEST_JOBS_GROUP_ROUNDS, asSharers[i].iWhole);
	}
	cJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestJobsGroup(void)
{
	BeginTests();
	MemoryInit();

	TestJobsGroupThreads();
	TestJobsGroupWaitsForItsOwn();
	TestJobsGroupShared();

	MemoryKill();
	TestStatistics();
}

