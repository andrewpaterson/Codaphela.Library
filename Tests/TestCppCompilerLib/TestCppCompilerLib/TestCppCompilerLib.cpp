#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/NumberControl.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestCppErrors(void);
void TestPreprocessor(void);
void TestProject(void);
void TestCppTokeniser(void);
void TestCppParser(void);
void TestCPPSyntaxBlock(void);
void TestCppHighlighter(void);
void TestCppIndex(void);
void TestIR(void);
void TestIRInterpreter(void);
void TestIRInterprocedural(void);
void TestIRImportsTurns(void);
void TestDefineMap(void);
void TestCPPClassLayout(void);
void TestCPPContext(void);
void TestPreprocessorHeaderCache(void);


//A test file's entry point and its name.
struct STestCppCompilerLibFile
{
	void		(*fTest)(void);
	const char*	szName;
};


//The files, in the order they run.  The tests that compile and run 65 code are HCP65's TestCppCompiler65Lib.
static const STestCppCompilerLibFile gasTestFiles[] =
{
	{ TestCppErrors, "TestCppErrors" },
	{ TestPreprocessor, "TestPreprocessor" },
	{ TestDefineMap, "TestDefineMap" },
	{ TestCPPClassLayout, "TestCPPClassLayout" },
	{ TestCPPContext, "TestCPPContext" },
	{ TestPreprocessorHeaderCache, "TestPreprocessorHeaderCache" },
	{ TestProject, "TestProject" },
	{ TestCppTokeniser, "TestCppTokeniser" },
	{ TestCppParser, "TestCppParser" },
	{ TestCPPSyntaxBlock, "TestCPPSyntaxBlock" },
	{ TestCppHighlighter, "TestCppHighlighter" },
	{ TestCppIndex, "TestCppIndex" },
	{ TestIR, "TestIR" },
	{ TestIRInterpreter, "TestIRInterpreter" },
	{ TestIRInterprocedural, "TestIRInterprocedural" },
	{ TestIRImportsTurns, "TestIRImportsTurns" },
};
#define NUM_TEST_FILES	(sizeof(gasTestFiles) / sizeof(STestCppCompilerLibFile))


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
// Every test file, or with arguments: -list prints each file's name and
// runs nothing; -only Name[,Name] runs those files.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char** argv)
{
	int			iTotalTestsFailed;
	const char*	szOnly;
	int			i;
	size		ui;

	szOnly = NULL;
	for (i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], "-list") == 0)
		{
			for (ui = 0; ui < NUM_TEST_FILES; ui++)
			{
				printf("%s\n", gasTestFiles[ui].szName);
			}
			return 0;
		}
		else if ((strcmp(argv[i], "-only") == 0) && (i + 1 < argc))
		{
			szOnly = argv[++i];
		}
		else
		{
			printf("TestCppCompilerLib [-list] [-only Name[,Name]]\n");
			return 2;
		}
	}

	BreakOnAllocation(0);
	InitTotalStatistics();
	NumberInit();

	for (ui = 0; ui < NUM_TEST_FILES; ui++)
	{
		if (TestFileChosen(gasTestFiles[ui].szName, szOnly))
		{
			gasTestFiles[ui].fTest();
		}
	}

	iTotalTestsFailed = TestTotalStatistics();

	LeakDetection();
	return iTotalTestsFailed;
}
