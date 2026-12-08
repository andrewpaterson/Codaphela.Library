#include "BaseLib/LogString.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogStringStringToString(void)
{
	char		sz[] = "InThe";
	const char*	szResult;

	szResult = StringToString(&sz[0], &sz[1]);
	AssertString("In", szResult);
}


//////////////////////////////////////////////////////////////////////////
//
// SIntToString prints an int and a uint at the width of a size: past 16
// bits whatever that width (the 32 bit branch cast to int16), where an
// int holds them.
//
//////////////////////////////////////////////////////////////////////////
void TestLogStringSIntToString(void)
{
	AssertString("-32000", SIntToString((int)-32000));
	AssertString("12", SIntToString((uint)12));
	if (sizeof(int) >= sizeof(int32))
	{
		AssertString("100000", SIntToString((int)100000));
		AssertString("-100000", SIntToString((int)-100000));
		AssertString("3000000000", SIntToString((uint)3000000000U));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLogToString(void)
{
	BeginTests();

	TestLogStringStringToString();
	TestLogStringSIntToString();

	TestStatistics();
}

