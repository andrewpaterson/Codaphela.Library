#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestInputChords(void);
void TestInputClock(void);
void TestKeyboardKeyList(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{	
	InitTotalStatistics();

	TestInputChords();
	TestInputClock();
	TestKeyboardKeyList();

	return TestTotalStatistics();
}

