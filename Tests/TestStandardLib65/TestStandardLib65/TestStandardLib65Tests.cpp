#include "TestLib/Assert.h"
#include "../../TestBaseLib65/TestBaseLib65/TestProject65.h"


//////////////////////////////////////////////////////////////////////////
//
// TestStandardLib's tests, with StandardLib, BaseLib and TestLib, each run on the 65C64 (see TestProject65.cpp).
//
//////////////////////////////////////////////////////////////////////////


static const char* gaszTestStandardLib65Libraries[] = { "TestLib", "StandardLib", "BaseLib", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStandardLib65Tests(void)
{
	STestProject65	sProject;

	BeginTests();

	sProject.szTestProject = "TestStandardLib";
	sProject.aszLibraries = gaszTestStandardLib65Libraries;
	sProject.uiMinPrograms = 57;
	sProject.iMinTestsRun = 4877;
	sProject.uiMinProgramsW65C816 = 55;
	sProject.iMinTestsRunW65C816 = 4662;
	TestProject65RunTests(&sProject);

	TestStatistics();
}
