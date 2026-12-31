#include "BaseLib/ErrorTypes.h"
#include "BaseLib/NativeThread.h"
#include "TestLib/Assert.h"


static ETristate TestReturnOnErrorAndFalse(ETristate e) { ReturnOnErrorAndFalse(e); return TRITRUE; }
static ETristate TestReturnOnErrorAndTrue(ETristate e) { ReturnOnErrorAndTrue(e); return TRIFALSE; }
static ETristate TestReturnFalseOnErrorAndFalse(ETristate e) { ReturnFalseOnErrorAndFalse(e); return TRITRUE; }
static ETristate TestReturnErrorOnErrorAndFalse(ETristate e) { ReturnErrorOnErrorAndFalse(e); return TRITRUE; }


//////////////////////////////////////////////////////////////////////////
//
// How many times the loop was gone round, or -1 for an error: a break or a
// continue in a macro is the loop's.
//
//////////////////////////////////////////////////////////////////////////
static int TestLoopBreakOnFalse(ETristate e)
{
	int		i;

	for (i = 0; i < 3; i++)
	{
		ReturnOnErrorBreakOnFalse(e);
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestLoopBreakOnTrue(ETristate e)
{
	int		i;

	for (i = 0; i < 3; i++)
	{
		ReturnOnErrorBreakOnTrue(e);
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestLoopContinueOnTrue(ETristate e)
{
	int		i;
	int		iPassed;

	iPassed = 0;
	for (i = 0; i < 3; i++)
	{
		ContinueOnTrueReturnOnError(e);
		iPassed++;
	}
	return iPassed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever of the two is false, what's asked is whether both are true.
//
//////////////////////////////////////////////////////////////////////////
static bool TestReturnOnFalseOfTwo(bool bFirst, bool bSecond)
{
	ReturnOnFalse(bFirst && bSecond);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestReturnOnTrueOfTwo(bool bFirst, bool bSecond)
{
	ReturnOnTrue(bFirst || bSecond);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestErrorTypesMacros(void)
{
	AssertTritrue(TestReturnOnErrorAndFalse(TRITRUE));
	AssertTrifalse(TestReturnOnErrorAndFalse(TRIFALSE));
	AssertTrierror(TestReturnOnErrorAndFalse(TRIERROR));
	AssertTritrue(TestReturnOnErrorAndTrue(TRITRUE));
	AssertTrifalse(TestReturnOnErrorAndTrue(TRIFALSE));
	AssertTrierror(TestReturnOnErrorAndTrue(TRIERROR));
	AssertTritrue(TestReturnFalseOnErrorAndFalse(TRITRUE));
	AssertTrifalse(TestReturnFalseOnErrorAndFalse(TRIFALSE));
	AssertTrifalse(TestReturnFalseOnErrorAndFalse(TRIERROR));
	AssertTritrue(TestReturnErrorOnErrorAndFalse(TRITRUE));
	AssertTrierror(TestReturnErrorOnErrorAndFalse(TRIFALSE));
	AssertTrierror(TestReturnErrorOnErrorAndFalse(TRIERROR));

	AssertTrue(TestReturnOnFalseOfTwo(true, true));
	AssertFalse(TestReturnOnFalseOfTwo(true, false));
	AssertFalse(TestReturnOnFalseOfTwo(false, true));
	AssertFalse(TestReturnOnFalseOfTwo(false, false));
	AssertTrue(TestReturnOnTrueOfTwo(true, false));
	AssertTrue(TestReturnOnTrueOfTwo(false, true));
	AssertFalse(TestReturnOnTrueOfTwo(false, false));

	AssertInt(3, TestLoopBreakOnFalse(TRITRUE));
	AssertInt(0, TestLoopBreakOnFalse(TRIFALSE));
	AssertInt(-1, TestLoopBreakOnFalse(TRIERROR));
	AssertInt(0, TestLoopBreakOnTrue(TRITRUE));
	AssertInt(3, TestLoopBreakOnTrue(TRIFALSE));
	AssertInt(-1, TestLoopBreakOnTrue(TRIERROR));
	AssertInt(0, TestLoopContinueOnTrue(TRITRUE));
	AssertInt(3, TestLoopContinueOnTrue(TRIFALSE));
	AssertInt(-1, TestLoopContinueOnTrue(TRIERROR));
}


#ifndef NO_65X	//The simulated processor runs one thread at a time.
#define TEST_ERROR_TYPES_STEPS	2000000


struct STestErrorTypesThread
{
	CNativeThread	cThread;
	ETristate		eGiven;
	size			uiWrong;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestErrorTypesThread(void* pvData)
{
	STestErrorTypesThread*	psThread;
	uint32					i;

	psThread = (STestErrorTypesThread*)pvData;
	for (i = 0; i < TEST_ERROR_TYPES_STEPS; i++)
	{
		if (TestReturnOnErrorAndFalse(psThread->eGiven) != psThread->eGiven)
		{
			psThread->uiWrong++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each thread's macros answer for that thread: they once kept the answer in
// one global.  It showed in Debug, which reads the global back.
//
//////////////////////////////////////////////////////////////////////////
void TestErrorTypesThreads(void)
{
	STestErrorTypesThread	asThreads[4];
	size					i;

	for (i = 0; i < 4; i++)
	{
		asThreads[i].eGiven = (i & 1) ? TRITRUE : TRIFALSE;
		asThreads[i].uiWrong = 0;
		asThreads[i].cThread.Init();
		AssertTrue(asThreads[i].cThread.Start(TestErrorTypesThread, &asThreads[i]));
	}
	for (i = 0; i < 4; i++)
	{
		asThreads[i].cThread.Join();
		asThreads[i].cThread.Kill();
		AssertSize(0, asThreads[i].uiWrong);
	}
}
#endif // !NO_65X


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestErrorTypes(void)
{
	BeginTests();

	TestErrorTypesMacros();
#ifndef NO_65X	//The simulated processor runs one thread at a time.
	TestErrorTypesThreads();
#endif

	TestStatistics();
}
