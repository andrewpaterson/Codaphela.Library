#include "BaseLib/RedirectPrintf.h"
#include "TestLib/Assert.h"



CChars	gszTestPrintFunction;


void TestPrintFunction(const char* szString)
{
	gszTestPrintFunction.Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRedirectPrintfLongParameter(void)
{
	char	szLong[2001];

	//Longer than eprintf's 1KB stack buffer so the formatted parameter is malloc'd.
	memset(szLong, 'x', 2000);
	szLong[2000] = 0;

	gszTestPrintFunction.Init();
	SetPrintFunction(TestPrintFunction);
	eprintf("%s", szLong);
	AssertString(szLong, gszTestPrintFunction.Text());
	gszTestPrintFunction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each argument is read as its format says.
//
//////////////////////////////////////////////////////////////////////////
void TestRedirectPrintfTypes(void)
{
	gszTestPrintFunction.Init();
	SetPrintFunction(TestPrintFunction);
	AssertInt(21, eprintf("%d %s %c %x %5.2f%%\n", -7, "seven", 'c', 255, 1.5));
	AssertString("-7 seven c ff  1.50%\n", gszTestPrintFunction.Text());
	gszTestPrintFunction.Kill();

	gszTestPrintFunction.Init();
	AssertInt(5, eprintf("plain"));
	AssertString("plain", gszTestPrintFunction.Text());
	AssertInt(0, eprintf("%s", ""));
	gszTestPrintFunction.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRedirectPrintf(void)
{
	BeginTests();

	gszTestPrintFunction.Init();
	SetPrintFunction(TestPrintFunction);
	eprintf("%s %s\n", "Hello", "World");
	AssertString("Hello World\n", gszTestPrintFunction.Text());
	gszTestPrintFunction.Kill();

	TestRedirectPrintfLongParameter();
	TestRedirectPrintfTypes();

	TestStatistics();
}

