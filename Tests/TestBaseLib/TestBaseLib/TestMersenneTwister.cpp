#include "BaseLib/MersenneTwister.h"
#include "TestLib/Assert.h"


#define TEST_MERSENNE_LONG_KEY	700


//////////////////////////////////////////////////////////////////////////
//
// The first numbers of the default seed, which are published: 3499211612 is
// the reference implementation's first, and 4123659995 its 10,000th.
//
//////////////////////////////////////////////////////////////////////////
void TestMersenneTwisterSeed(void)
{
	CMersenneTwister	cRandom;
	uint32				uiValue;
	size				ui;

	cRandom.Init(MERSENNE_TWISTER_DEFAULT_SEED);
	AssertInt(3499211612u, cRandom.Next());
	uiValue = 0;
	for (ui = 1; ui < 10000; ui++)
	{
		uiValue = cRandom.Next();
	}
	AssertInt(4123659995u, uiValue);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The reference implementation's own test of init_by_array, then a key of one
// word and one longer than the state, as Python's random module gives them.
//
//////////////////////////////////////////////////////////////////////////
void TestMersenneTwisterSeedWithWords(void)
{
	CMersenneTwister	cRandom;
	uint32				auiKey[4] = {0x123, 0x234, 0x345, 0x456};
	uint32				auiExpected[5] = {1067595299u, 955945823u, 477289528u, 4107218783u, 4228976476u};
	uint32				auiOne[3] = {577090037u, 2444712010u, 3639700191u};
	uint32				auiMany[3] = {1179226133u, 532799835u, 517808143u};
	uint32				auiLong[TEST_MERSENNE_LONG_KEY];
	uint32				uiSeed;
	uint32				i;

	cRandom.Init(auiKey, 4);
	for (i = 0; i < 5; i++)
	{
		AssertInt(auiExpected[i], cRandom.Next());
	}
	cRandom.Kill();

	uiSeed = 1;
	cRandom.Init(&uiSeed, 1);
	for (i = 0; i < 3; i++)
	{
		AssertInt(auiOne[i], cRandom.Next());
	}
	cRandom.Kill();

	for (i = 0; i < TEST_MERSENNE_LONG_KEY; i++)
	{
		auiLong[i] = i * 2654435761u;
	}
	auiLong[TEST_MERSENNE_LONG_KEY - 1] |= 1;
	cRandom.Init(auiLong, TEST_MERSENNE_LONG_KEY);
	for (i = 0; i < 3; i++)
	{
		AssertInt(auiMany[i], cRandom.Next());
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestMersenneTwisterUnitAndBits(void)
{
	CMersenneTwister	cRandom;
	uint32				uiSeed;
	float64				fValue;
	size				ui;
	bool				bInside;

	uiSeed = 12;
	cRandom.Init(&uiSeed, 1);
	AssertBool(true, cRandom.NextUnit() == 0.4745706786885481);
	AssertBool(true, cRandom.NextUnit() == 0.6574725026572553);
	AssertBool(true, cRandom.NextUnit() == 0.6664104711248381);
	AssertInt(0u, cRandom.NextBits(1));
	AssertInt(48u, cRandom.NextBits(7));
	AssertInt(728831u, cRandom.NextBits(26));
	AssertInt(4280459899u, cRandom.NextBits(32));

	bInside = true;
	for (ui = 0; ui < 1000; ui++)
	{
		fValue = cRandom.NextUnit();
		bInside = bInside && (fValue >= 0.0) && (fValue < 1.0);
	}
	AssertTrue(bInside);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestMersenneTwisterRange(void)
{
	CMersenneTwister	cRandom;
	int32				aiSeen[5];
	int32				iValue;
	int32				iInside;
	int32				i;

	for (i = 0; i < 5; i++)
	{
		aiSeen[i] = 0;
	}
	iInside = 0;
	cRandom.Init(7);
	for (i = 0; i < 1000; i++)
	{
		iValue = cRandom.Next(-2, 2);
		if ((iValue >= -2) && (iValue <= 2))
		{
			aiSeen[iValue + 2]++;
			iInside++;
		}
	}
	AssertInt(1000, iInside);
	for (i = 0; i < 5; i++)
	{
		AssertTrue(aiSeen[i] > 100);
	}
	AssertInt(4, cRandom.Next(4, 4));
	AssertInt(4, cRandom.Next(4, 1));
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestMersenneTwister(void)
{
	BeginTests();

	TestMersenneTwisterSeed();
	TestMersenneTwisterSeedWithWords();
	TestMersenneTwisterUnitAndBits();
	TestMersenneTwisterRange();

	TestStatistics();
}
