#include <string.h>
#include "BaseLib/SystemRandom.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Only the length asked for is filled, a length that isn't a whole number
// of words too, and two calls don't give the same.  Every byte of many is
// some of each half of the values: a source that gave nothing, or the
// same again, would fail it.
//
//////////////////////////////////////////////////////////////////////////
void TestSystemRandomFills(void)
{
	uint8	auiFirst[1024];
	uint8	auiSecond[1024];
	int		iHigh;
	int		i;

	memset(auiFirst, 0xCD, sizeof(auiFirst));
	AssertTrue(SystemRandomBytes(auiFirst, 0));
	AssertInt(0xCD, auiFirst[0]);

	AssertTrue(SystemRandomBytes(auiFirst, 1021));
	AssertInt(0xCD, auiFirst[1021]);
	AssertInt(0xCD, auiFirst[1022]);
	AssertInt(0xCD, auiFirst[1023]);

	AssertTrue(SystemRandomBytes(auiFirst, sizeof(auiFirst)));
	AssertTrue(SystemRandomBytes(auiSecond, sizeof(auiSecond)));
	AssertTrue(memcmp(auiFirst, auiSecond, 16) != 0);
	AssertTrue(memcmp(auiFirst, auiSecond, sizeof(auiFirst)) != 0);
	iHigh = 0;
	for (i = 0; i < 1024; i++)
	{
		iHigh += (auiFirst[i] >= 128) ? 1 : 0;
	}
	//512 expected; as far from it as this is twelve standard deviations.
	AssertTrue((iHigh > 320) && (iHigh < 704));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestSystemRandom(void)
{
	BeginTests();

	TestSystemRandomFills();

	TestStatistics();
}

