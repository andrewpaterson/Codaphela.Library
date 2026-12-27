#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "AssertStatistics.h"
#include "TestFiles.h"


//The part being run (TestFiles.h): -part p/n, or the calls -calls lists, and -only's files.
#define TEST_PART_MAX_CALLS		1024
static size			guiTestPart = 0;
static size			guiTestParts = 1;
static bool			gbTestPartCalls = false;
static bool			gabTestPartCalls[TEST_PART_MAX_CALLS];
static size			guiTestPartRest = TEST_PART_MAX_CALLS;	//-rest: every call from it runs too.
static size			guiTestPartCall = 0;
static const char*	gszTestPartFile = "";
static int64		giTestPartStart = 0;	//Microseconds: a clock_t of 32 bits is negative after 36 minutes.
static lsize		giTestPartTests = 0;
static bool			gbTestPartTimes = false;
static const char*	gszTestFilesOnly = NULL;


//////////////////////////////////////////////////////////////////////////
//
// An environment variable, or NULL: a 65 program (Libc65) has none.
//
//////////////////////////////////////////////////////////////////////////
static const char* TestFilesVariable(const char* szName)
{
#ifdef __LIBC65__
	return NULL;
#else
	return getenv(szName);
#endif // __LIBC65__
}


//////////////////////////////////////////////////////////////////////////
//
// A file that can be run in parts begins: its calls are counted from 0.
//
//////////////////////////////////////////////////////////////////////////
void TestPartBegin(const char* szFile)
{
	guiTestPartCall = 0;
	gszTestPartFile = szFile;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the file's next call is this part's (TEST_PART).
//
//////////////////////////////////////////////////////////////////////////
bool TestPartStarts(void)
{
	size	uiCall;
	bool	bRuns;

	uiCall = guiTestPartCall;
	guiTestPartCall++;
	if (gbTestPartCalls)
	{
		bRuns = (uiCall >= guiTestPartRest) || ((uiCall < TEST_PART_MAX_CALLS) && gabTestPartCalls[uiCall]);
	}
	else
	{
		bRuns = (uiCall % guiTestParts) == guiTestPart;
	}
	if (!bRuns && gbTestPartTimes)
	{
		printf("TESTSKIP %s %d\n", gszTestPartFile, (int)uiCall);
	}
	giTestPartStart = GetDebugMicroseconds();
	giTestPartTests = TestsRun();
	return bRuns;
}


//////////////////////////////////////////////////////////////////////////
//
// A call TestPartStarts let run has: its time, with TEST_PART_TIMES.
//
//////////////////////////////////////////////////////////////////////////
void TestPartEnds(void)
{
	if (gbTestPartTimes)
	{
		printf("TESTPART %s %d %.3f %d\n", gszTestPartFile, (int)(guiTestPartCall - 1), (double)(GetDebugMicroseconds() - giTestPartStart) / 1000000.0, (int)(TestsRun() - giTestPartTests));
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The process's part's name, for what it writes where the other parts write
// too: its log's name (TESTLIB_LOG) without Log.txt, or "" without one.
//
//////////////////////////////////////////////////////////////////////////
const char* TestPartLabel(void)
{
	static char	szLabel[128];
	const char*	szLog;
	size		uiLength;

	szLog = TestFilesVariable("TESTLIB_LOG");
	if (!szLog)
	{
		return "";
	}
	uiLength = strlen(szLog);
	if ((uiLength >= 7) && (StringCompare(szLog + uiLength - 7, "Log.txt") == 0))
	{
		uiLength -= 7;
	}
	if (uiLength >= sizeof(szLabel))
	{
		uiLength = sizeof(szLabel) - 1;
	}
	memcpy(szLabel, szLog, uiLength);
	szLabel[uiLength] = '\0';
	return szLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// -calls' list (call numbers, comma separated) as the part's calls.  False if
// it isn't a list of numbers under TEST_PART_MAX_CALLS.
//
//////////////////////////////////////////////////////////////////////////
static bool TestPartCalls(const char* szCalls)
{
	const char*	sz;
	int			iCall;

	memset(gabTestPartCalls, 0, sizeof(gabTestPartCalls));
	gbTestPartCalls = true;
	for (sz = szCalls; *sz; sz++)
	{
		if ((*sz < '0') || (*sz > '9'))
		{
			return false;
		}
		iCall = atoi(sz);
		if (iCall >= TEST_PART_MAX_CALLS)
		{
			return false;
		}
		gabTestPartCalls[iCall] = true;
		while ((*sz >= '0') && (*sz <= '9'))
		{
			sz++;
		}
		if (*sz == '\0')
		{
			break;
		}
		if (*sz != ',')
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// -part's p/n.  False if it isn't two numbers with p from 0 to n - 1.
//
//////////////////////////////////////////////////////////////////////////
static bool TestPartOf(const char* szPart)
{
	const char*	szSlash;

	szSlash = strchr(szPart, '/');
	if (!szSlash || (szPart[0] < '0') || (szPart[0] > '9') || (szSlash[1] < '0') || (szSlash[1] > '9'))
	{
		return false;
	}
	guiTestPart = (size)atoi(szPart);
	guiTestParts = (size)atoi(szSlash + 1);
	return (guiTestParts != 0) && (guiTestPart < guiTestParts);
}


//////////////////////////////////////////////////////////////////////////
//
// True if the file is one -only names (a comma separated list of names,
// NULL for every file).
//
//////////////////////////////////////////////////////////////////////////
static bool TestFileChosen(const char* szName, const char* szOnly)
{
	const char*	szAt;
	size		uiLength;

	if (!szOnly)
	{
		return true;
	}
	uiLength = strlen(szName);
	for (szAt = strstr(szOnly, szName); szAt; szAt = strstr(szAt + 1, szName))
	{
		if (((szAt == szOnly) || (szAt[-1] == ',')) && ((szAt[uiLength] == '\0') || (szAt[uiLength] == ',')))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The program's arguments, as TestFiles.h says.  -1 if the files are to
// run, else what main returns: 0 after -list, 2 for an argument it doesn't
// know.
//
//////////////////////////////////////////////////////////////////////////
int TestFilesArguments(int argc, char** argv, const char* szProgram, const STestFile* asFiles, size uiFiles)
{
	int			i;
	size		ui;

	gszTestFilesOnly = NULL;
	for (i = 1; i < argc; i++)
	{
		if (StringCompare(argv[i], "-list") == 0)
		{
			for (ui = 0; ui < uiFiles; ui++)
			{
				printf("%s %d\n", asFiles[ui].szName, asFiles[ui].bParts ? 1 : 0);
			}
			return 0;
		}
		else if ((StringCompare(argv[i], "-only") == 0) && (i + 1 < argc))
		{
			gszTestFilesOnly = argv[++i];
		}
		else if ((StringCompare(argv[i], "-calls") == 0) && (i + 1 < argc))
		{
			if (!TestPartCalls(argv[++i]))
			{
				printf("-calls n,n,...: call numbers under %d\n", TEST_PART_MAX_CALLS);
				return 2;
			}
		}
		else if ((StringCompare(argv[i], "-rest") == 0) && (i + 1 < argc))
		{
			guiTestPartRest = (size)atoi(argv[++i]);
		}
		else if ((StringCompare(argv[i], "-part") == 0) && (i + 1 < argc))
		{
			i++;
			if (!TestPartOf(argv[i]))
			{
				printf("-part p/n: p from 0 to n - 1\n");
				return 2;
			}
		}
		else
		{
			printf("%s [-list] [-only Name[,Name]] [-part p/n | -calls n,n,... [-rest n]]\n", szProgram);
			return 2;
		}
	}
	gbTestPartTimes = TestFilesVariable("TEST_PART_TIMES") != NULL;
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The files the arguments chose, in order: -only's, and in a part only
// those that can be run in parts.
//
//////////////////////////////////////////////////////////////////////////
void TestFilesRun(const STestFile* asFiles, size uiFiles)
{
	size	ui;

	for (ui = 0; ui < uiFiles; ui++)
	{
		if (TestFileChosen(asFiles[ui].szName, gszTestFilesOnly) && ((guiTestParts == 1 && !gbTestPartCalls) || asFiles[ui].bParts))
		{
			asFiles[ui].fTest();
		}
	}
}

