#include "TestLib/Assert.h"
#include "../../TestBaseLib65/TestBaseLib65/TestProject65.h"


//////////////////////////////////////////////////////////////////////////
//
// TestSupportLib's tests, with SupportLib, StandardLib, BaseLib and TestLib, each run on the 65C64 (see
// TestProject65.cpp).
//
//////////////////////////////////////////////////////////////////////////


static const char* gaszTestSupportLib65Libraries[] = { "TestLib", "SupportLib", "StandardLib", "BaseLib", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSupportLib65Tests(void)
{
	STestProject65	sProject;

	BeginTests();

	sProject.szTestProject = "TestSupportLib";
	sProject.aszLibraries = gaszTestSupportLib65Libraries;
	sProject.uiMinPrograms = 51;
	sProject.iMinTestsRun = 25533;
	sProject.uiMinProgramsW65C816 = 47;
	sProject.iMinTestsRunW65C816 = 17051;
	TestProject65RunTests(&sProject);

	TestStatistics();
}
