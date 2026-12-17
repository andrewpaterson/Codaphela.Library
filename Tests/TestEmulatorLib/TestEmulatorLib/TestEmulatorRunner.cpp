#include "BaseLib/Timer.h"
#include "EmulatorLib/EmulatorRunner.h"
#include "TestLib/Assert.h"


#define TEST_RUNNER_CLOCK_RATE		1000000		//Ticks a second.
#define TEST_RUNNER_WAIT_MS			10000		//The longest a test waits for the runner's thread.


//A computer that only counts: a cycle is a tick, or two when it's slow.  It stops, or is done, once it has run so many
//ticks.
class CTestRunner : public CEmulatorRunner
{
public:
	uint64	muiTicks;
	uint64	muiCycles;
	uint64	muiMostCycles;		//The most run at once.
	uint64	muiStopTicks;		//0 for never.
	uint64	muiDoneTicks;
	int		miResets;
	bool	mbSlow;

	void Init(void)
	{
		CEmulatorRunner::Init(NULL);
		muiTicks = 0;
		muiCycles = 0;
		muiMostCycles = 0;
		muiStopTicks = 0;
		muiDoneTicks = 0;
		miResets = 0;
		mbSlow = false;
	}

protected:
	uint64	GetClockRate(void) override { return TEST_RUNNER_CLOCK_RATE; }
	uint64	NumTicks(void) override { return muiTicks; }
	bool	IsStopped(void) override { return (muiStopTicks != 0) && (muiTicks >= muiStopTicks); }
	bool	IsDone(void) override { return (muiDoneTicks != 0) && (muiTicks >= muiDoneTicks); }
	uint64	TicksToCycles(uint64 uiTicks) override { return mbSlow ? (uiTicks + 1) / 2 : uiTicks; }

	void RunMachine(uint64 uiCycles) override
	{
		muiCycles += uiCycles;
		muiTicks += mbSlow ? uiCycles * 2 : uiCycles;
		muiMostCycles = (uiCycles > muiMostCycles) ? uiCycles : muiMostCycles;
	}

	void ResetMachine(void) override
	{
		muiCycles = 0;
		miResets++;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The computer's ticks, read with it paused.
//
//////////////////////////////////////////////////////////////////////////
static uint64 TestRunnerTicks(CTestRunner* pcRunner)
{
	uint64	uiTicks;

	pcRunner->Pause();
	uiTicks = pcRunner->muiTicks;
	pcRunner->Resume();
	return uiTicks;
}


//////////////////////////////////////////////////////////////////////////
//
// Until it has run uiTicks in all, or too long has passed.
//
//////////////////////////////////////////////////////////////////////////
static bool TestRunnerWait(CTestRunner* pcRunner, uint64 uiTicks)
{
	int		i;

	for (i = 0; i < TEST_RUNNER_WAIT_MS; i++)
	{
		if (TestRunnerTicks(pcRunner) >= uiTicks)
		{
			return true;
		}
		ThreadSleep(1);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// It runs at its clock's rate and no faster, whatever the host does.
// Reading its ticks pauses it, which starts its clock again, so the time
// is measured without.
//
//////////////////////////////////////////////////////////////////////////
void TestEmulatorRunnerRate(void)
{
	CTestRunner	cRunner;
	int64		iStart;
	int64		iEnd;
	int			iPass;

	for (iPass = 0; iPass < 2; iPass++)
	{
		cRunner.Init();
		cRunner.mbSlow = (iPass == 1);
		iStart = GetDebugTickCount();
		AssertTrue(cRunner.Start());
		ThreadSleep(100);
		cRunner.Stop();
		iEnd = GetDebugTickCount();

		//A millisecond's ticks over, as a slow cycle rounds up.
		AssertTrue(cRunner.muiTicks > 0);
		AssertTrue(cRunner.muiTicks <= (uint64)(iEnd - iStart + 1) * (TEST_RUNNER_CLOCK_RATE / 1000));
		AssertLong(cRunner.muiTicks, cRunner.mbSlow ? cRunner.muiCycles * 2 : cRunner.muiCycles);
		AssertFalse(cRunner.IsFinished());
		cRunner.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing runs in a pause, which can nest, and the time it lasts is never
// made up.  A reset is the computer's.
//
//////////////////////////////////////////////////////////////////////////
void TestEmulatorRunnerPause(void)
{
	CTestRunner	cRunner;
	uint64		uiTicks;

	cRunner.Init();
	AssertTrue(cRunner.Start());
	AssertTrue(TestRunnerWait(&cRunner, 1000));

	cRunner.Pause();
	cRunner.Pause();
	uiTicks = cRunner.muiTicks;
	ThreadSleep(50);
	AssertLong(uiTicks, cRunner.muiTicks);
	cRunner.Resume();
	ThreadSleep(5);
	AssertLong(uiTicks, cRunner.muiTicks);
	cRunner.Resume();
	AssertTrue(TestRunnerWait(&cRunner, uiTicks + 1));

	cRunner.Reset();
	cRunner.Pause();
	AssertInt(1, cRunner.miResets);
	AssertTrue(cRunner.muiCycles < cRunner.muiTicks);
	cRunner.Resume();

	//It stops in a pause too.
	cRunner.Pause();
	cRunner.Stop();
	cRunner.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A stopped processor isn't run, and the runner isn't finished.  Fast, it
// runs as much at once as it may each time; done, it finishes.
//
//////////////////////////////////////////////////////////////////////////
void TestEmulatorRunnerFast(void)
{
	CTestRunner	cRunner;
	int			i;

	cRunner.Init();
	cRunner.SetFast(true);
	cRunner.muiStopTicks = 50 * TEST_RUNNER_CLOCK_RATE;
	AssertTrue(cRunner.Start());
	AssertTrue(TestRunnerWait(&cRunner, cRunner.muiStopTicks));
	ThreadSleep(10);
	AssertLong(cRunner.muiStopTicks, TestRunnerTicks(&cRunner));
	AssertFalse(cRunner.IsFinished());
	cRunner.Stop();
	AssertLong((uint64)TEST_RUNNER_CLOCK_RATE * EMULATOR_RUNNER_MAX_RUN_MS / 1000, cRunner.muiMostCycles);

	cRunner.muiStopTicks = 0;
	cRunner.muiDoneTicks = 100 * TEST_RUNNER_CLOCK_RATE;
	AssertTrue(cRunner.Start());
	for (i = 0; (i < TEST_RUNNER_WAIT_MS) && !cRunner.IsFinished(); i++)
	{
		ThreadSleep(1);
	}
	AssertTrue(cRunner.IsFinished());
	AssertLong(cRunner.muiDoneTicks, cRunner.muiTicks);
	cRunner.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestEmulatorRunner(void)
{
	BeginTests();

	TestEmulatorRunnerRate();
	TestEmulatorRunnerPause();
	TestEmulatorRunnerFast();

	TestStatistics();
}
