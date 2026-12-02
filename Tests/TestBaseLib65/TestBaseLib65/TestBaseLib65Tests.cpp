#include "TestLib/Assert.h"
#include "TestProject65.h"


//////////////////////////////////////////////////////////////////////////
//
// TestBaseLib's tests, with BaseLib and TestLib, each run on the 65C64 (see TestProject65.cpp).
//
//////////////////////////////////////////////////////////////////////////


static const char* gaszTestBaseLib65Libraries[] = { "TestLib", "BaseLib", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBaseLib65Tests(void)
{
	STestProject65	sProject;

	BeginTests();

	sProject.szTestProject = "TestBaseLib";
	sProject.aszLibraries = gaszTestBaseLib65Libraries;
	sProject.uiMinPrograms = 101;
	sProject.iMinTestsRun = 30001;
	sProject.uiMinProgramsW65C816 = 155;
	sProject.iMinTestsRunW65C816 = 30001;
	TestProject65RunTests(&sProject);

	TestStatistics();
}
