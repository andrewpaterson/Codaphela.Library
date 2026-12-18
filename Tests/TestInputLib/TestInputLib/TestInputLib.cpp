#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestInputChords(void);
void TestInputChordCriteria(void);
void TestInputClock(void);
void TestKeyboardKeyList(void);
void TestInputDevicesReader(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{	
	InitTotalStatistics();

	TestInputChords();
	TestInputChordCriteria();
	TestInputClock();
	TestKeyboardKeyList();
	TestInputDevicesReader();

	return TestTotalStatistics();
}

