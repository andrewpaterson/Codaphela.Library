#include "TestLib/Assert.h"


void TestInputChords(void);
void TestInputClock(void);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{	
	InitTotalStatistics();

	TestInputChords();
	TestInputClock();

	return TestTotalStatistics();
}

