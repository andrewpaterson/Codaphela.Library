#include "BaseLib/LeakDetector.h"
#include "BaseLib/NumberControl.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"
#include "TestLib/TestFiles.h"


void TestCppErrors(void);
void TestPreprocessor(void);
void TestProject(void);
void TestCppTokeniser(void);
void TestCppParser(void);
void TestCPPSyntaxBlock(void);
void TestCppLazyHeaders(void);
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


//The files, in the order they run.  The tests that compile and run 65 code are HCP65's TestCppCompiler65Lib.
static const STestFile gasTestFiles[] =
{
	{ TestCppErrors, "TestCppErrors", false },
	{ TestPreprocessor, "TestPreprocessor", false },
	{ TestDefineMap, "TestDefineMap", false },
	{ TestCPPClassLayout, "TestCPPClassLayout", false },
	{ TestCPPContext, "TestCPPContext", false },
	{ TestPreprocessorHeaderCache, "TestPreprocessorHeaderCache", false },
	{ TestProject, "TestProject", false },
	{ TestCppTokeniser, "TestCppTokeniser", false },
	{ TestCppParser, "TestCppParser", false },
	{ TestCPPSyntaxBlock, "TestCPPSyntaxBlock", false },
	{ TestCppLazyHeaders, "TestCppLazyHeaders", false },
	{ TestCppHighlighter, "TestCppHighlighter", false },
	{ TestCppIndex, "TestCppIndex", false },
	{ TestIR, "TestIR", false },
	{ TestIRInterpreter, "TestIRInterpreter", false },
	{ TestIRInterprocedural, "TestIRInterprocedural", false },
	{ TestIRImportsTurns, "TestIRImportsTurns", false },
};
#define NUM_TEST_FILES	(sizeof(gasTestFiles) / sizeof(STestFile))


//////////////////////////////////////////////////////////////////////////
//
// Every test file, or what the arguments choose (TestLib's TestFiles.h).
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char** argv)
{
	int			iTotalTestsFailed;

	iTotalTestsFailed = TestFilesArguments(argc, argv, "TestCppCompilerLib", gasTestFiles, NUM_TEST_FILES);
	if (iTotalTestsFailed >= 0)
	{
		return iTotalTestsFailed;
	}

	BreakOnAllocation(0);
	InitTotalStatistics();
	NumberInit();

	TestFilesRun(gasTestFiles, NUM_TEST_FILES);

	iTotalTestsFailed = TestTotalStatistics();

	LeakDetection();
	return iTotalTestsFailed;
}

