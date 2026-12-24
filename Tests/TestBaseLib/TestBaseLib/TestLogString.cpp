#include "BaseLib/LogString.h"
#include "BaseLib/WindowsError.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/NumberControl.h"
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
// bits whatever that width (the 32 bit branch cast to int16), where a
// size holds them: under BASELIB_SIZE16 an int is 32 bits and a size 16.
//
//////////////////////////////////////////////////////////////////////////
void TestLogStringSIntToString(void)
{
	AssertString("-32000", SIntToString((int)-32000));
	AssertString("12", SIntToString((uint)12));
	if (sizeof(size) >= sizeof(int32))
	{
		AssertString("100000", SIntToString((int)100000));
		AssertString("-100000", SIntToString((int)-100000));
		AssertString("3000000000", SIntToString((uint)3000000000U));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Windows' text for an error has no new line after it, and an error it has
// no text for is its number.
//
//////////////////////////////////////////////////////////////////////////
void TestLogStringWindowsError(void)
{
#ifdef _WIN32
	char*	szError;

	AssertString("", WindowsErrorCodeToString(0));
	szError = WindowsErrorCodeToString(ERROR_FILE_NOT_FOUND);
	AssertTrue(strlen(szError) > 2);
	AssertNull(strchr(szError, '\n'));
	AssertNull(strchr(szError, '\r'));
	AssertString("Error 536936447", WindowsErrorCodeToString(0x2000FFFF));
#endif // _WIN32
}


//////////////////////////////////////////////////////////////////////////
//
// No count of decimals writes those there are.
//
//////////////////////////////////////////////////////////////////////////
void TestLogStringFloat(void)
{
	AssertString("1.25", FloatToString(1.25f));
	AssertString("1.25", DoubleToString(1.25));
	AssertString("1.250", FloatToString(1.25f, 3));
	AssertString("1.250", DoubleToString(1.25, 3));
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
	TestLogStringWindowsError();

	TypeConverterInit();
	NumberInit();
	TestLogStringFloat();
	NumberKill();
	TypeConverterKill();

	TestStatistics();
}

