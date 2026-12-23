#include <stdlib.h>
#include "BaseLib/Timer.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NumberControl.h"
#include "BaseLib/Validation.h"
#include "AssertStatistics.h"


CAssertStatistics	gcAssertStatistics;


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::Init(void)
{
	mcTotalTimer.Init();
	mcTestTimer.Init();

	//The log is Log.txt, or what TESTLIB_LOG names: processes run side by side in one folder each have their own.
	//Libc65 (the 65C64 and the W65C816) has no environment.
#ifdef __LIBC65__
	gcLogger.Init("Log.txt");
#else
	gcLogger.Init(getenv("TESTLIB_LOG") ? getenv("TESTLIB_LOG") : "Log.txt");
#endif // __LIBC65__

	miTotalTestsRun = 0;
	miTotalTestsPassed = 0;
	miTotalTestsFailed = 0;
	miTestsRun = 0;
	miTestsPassed = 0;
	miTestsFailed = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::Kill(void)
{
	mcTestTimer.Kill();
	mcTotalTimer.Kill();

	if (gbNumberControl)
	{
		NumberKill();
	}

	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::PrintTest(CChars* psz)
{
	float	fTotalTime;

	fTotalTime = mcTestTimer.GetTotalTimeInSeconds();

	if (miTestsRun > 0)
	{
		psz->Append("Tests Run: ");
		psz->Append((uint64)miTestsRun);
		psz->AppendNewLine();
		psz->Append("Passed: ");
		psz->Append((uint64)miTestsPassed);
		psz->AppendNewLine();
		psz->Append("Failed: ");
		psz->Append((uint64)miTestsFailed);
	}
	else
	{
		psz->Append("No Tests Run!");
	}
#if !defined(__LIBC65__)
	//The 65 targets' programs leave it out: CNumber prints a float for a hundred million cycles or so on a simulator
	//that counts cycles anyway.
	if (gbNumberControl)
	{
		psz->AppendNewLine();
		psz->Append("Time:   ");
		psz->Append(fTotalTime, 2);
		psz->Append("s");
	}
#else
	(void)fTotalTime;
#endif
	psz->AppendNewLine();
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::PrintTotal(CChars* psz)
{
	float	fTotalTime;

	mcTotalTimer.Update();
	fTotalTime = mcTotalTimer.GetTotalTimeInSeconds();

	psz->Append("------------------------------ Total Results ------------------------------\n");

	if (!gbNumberControl)
	{
		NumberInit();
	}

	//Said even when nothing was run (a suite whose every test needs something the machine hasn't, a graphics driver
	//say): what reads the results can then tell a program that tested nothing from one that stopped before the end.
	psz->Append("Total Tests Run: ");
	psz->Append((uint64)miTotalTestsRun);
	psz->AppendNewLine();
	psz->Append("Total Passed: ");
	psz->Append((uint64)miTotalTestsPassed);
	psz->AppendNewLine();
	psz->Append("Total Failed: ");
	psz->Append((uint64)miTotalTestsFailed);
	psz->AppendNewLine();
#if !defined(__LIBC65__)
	psz->AppendNewLine();
	psz->Append("Total Time:   ");
	psz->Append(fTotalTime, 2);
	psz->Append("s");
	psz->AppendNewLine();
#else
	(void)fTotalTime;
#endif
	psz->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CAssertStatistics::GetTotalTestsFailed(void) const
{
	return (int)miTotalTestsFailed;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::Failed(void)
{
	miTestsRun++;
	miTestsFailed++;

	miTotalTestsRun++;
	miTotalTestsFailed++;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::Passed(void)
{
	miTestsRun++;
	miTestsPassed++;

	miTotalTestsRun++;
	miTotalTestsPassed++;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::Begin(const char* szFile)
{
	CChars	sz;

	miTestsRun = 0;
	miTestsPassed = 0;
	miTestsFailed = 0;
	mcTestTimer.Reset();

	sz.Init();
	sz.Append("--------------- ");
	sz.Append(szFile);
	sz.Append(" ---------------\n");
	gcLogger.Add(sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CAssertStatistics::End(void)
{
	mcTestTimer.Update();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool Failed(void)
{
	gcAssertStatistics.Failed();

	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool Pass(void)
{
	gcAssertStatistics.Passed();

	return true;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PrivateBeginTests(const char* szFile)
{
	gcAssertStatistics.Begin(szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The tests the file being run (since BeginTests) has run so far.
//
//////////////////////////////////////////////////////////////////////////
lsize TestsRun(void)
{
	return gcAssertStatistics.GetTestsRun();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CAssertStatistics::GetTestsRun(void) const
{
	return miTestsRun;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PrivateTestStatistics(void)
{
	CChars		sz;

	gcAssertStatistics.End();
	sz.Init();
	gcAssertStatistics.PrintTest(&sz);
	gcLogger.Add(sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InitTotalStatistics(void)
{
	gcAssertStatistics.Init();

#ifdef __LIBC65__
	//The HCP65 has no BASELIB_BREAK: a failed assert stops under a debugger and is counted without one.
	__BreakGoesOnUnwatched(true);
#endif // __LIBC65__
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int TestTotalStatistics(void)
{
	CChars		sz;
	int			iTotalFailures;

	sz.Init();
	gcAssertStatistics.PrintTotal(&sz);
	gcLogger.Add(sz.Text());
	sz.Kill();

	iTotalFailures = gcAssertStatistics.GetTotalTestsFailed();
	gcAssertStatistics.Kill();
	return iTotalFailures;
}

