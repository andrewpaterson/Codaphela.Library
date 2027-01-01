#include <time.h>
#include "ErrorTypes.h"
#include "FileReader.h"
#include "FileWriter.h"
#include "MersenneTwister.h"


#define MERSENNE_TWISTER_SHIFT_SIZE		397
#define MERSENNE_TWISTER_MATRIX_A		0x9908b0df
#define MERSENNE_TWISTER_UPPER_MASK		0x80000000
#define MERSENNE_TWISTER_LOWER_MASK		0x7fffffff
#define MERSENNE_TWISTER_INIT_MULTIPLIER	1812433253
#define MERSENNE_TWISTER_ARRAY_SEED					19650218	//The reference implementation's, for seeding with several words.
#define MERSENNE_TWISTER_ARRAY_FIRST_MULTIPLIER		1664525
#define MERSENNE_TWISTER_ARRAY_SECOND_MULTIPLIER	1566083941


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMersenneTwister::Init(void)
{
	uint32	uiSeed;

	//Not cryptographic.  Mixes the wall clock, processor time and the stack address.
	uiSeed = (uint32)time(NULL);
	uiSeed ^= (uint32)clock() * MERSENNE_TWISTER_INIT_MULTIPLIER;
	uiSeed ^= (uint32)(ptr)(&uiSeed);
	Init(uiSeed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMersenneTwister::Init(uint32 uiSeed)
{
	uint32	i;
	uint32	uiPrevious;

	mauiState[0] = uiSeed;
	for (i = 1; i < MERSENNE_TWISTER_STATE_SIZE; i++)
	{
		uiPrevious = mauiState[i - 1];
		mauiState[i] = MERSENNE_TWISTER_INIT_MULTIPLIER * (uiPrevious ^ (uiPrevious >> 30)) + i;
	}

	//Force a twist before the first number is returned.
	muiIndex = MERSENNE_TWISTER_STATE_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// The reference implementation's init_by_array: a seed of as many words as
// are wanted.  One word doesn't give what Init(uiSeed) does.
//
//////////////////////////////////////////////////////////////////////////
void CMersenneTwister::Init(const uint32* auiKey, size uiLength)
{
	uint32	i;
	uint32	uiPrevious;
	size	j;
	size	uiSteps;

	Init((uint32)MERSENNE_TWISTER_ARRAY_SEED);
	if (uiLength == 0)
	{
		return;
	}

	i = 1;
	j = 0;
	for (uiSteps = (uiLength > MERSENNE_TWISTER_STATE_SIZE) ? uiLength : MERSENNE_TWISTER_STATE_SIZE; uiSteps > 0; uiSteps--)
	{
		uiPrevious = mauiState[i - 1];
		mauiState[i] = (mauiState[i] ^ ((uiPrevious ^ (uiPrevious >> 30)) * MERSENNE_TWISTER_ARRAY_FIRST_MULTIPLIER)) + auiKey[j] + (uint32)j;
		i++;
		if (i == MERSENNE_TWISTER_STATE_SIZE)
		{
			mauiState[0] = mauiState[MERSENNE_TWISTER_STATE_SIZE - 1];
			i = 1;
		}
		j++;
		if (j == uiLength)
		{
			j = 0;
		}
	}
	for (uiSteps = MERSENNE_TWISTER_STATE_SIZE - 1; uiSteps > 0; uiSteps--)
	{
		uiPrevious = mauiState[i - 1];
		mauiState[i] = (mauiState[i] ^ ((uiPrevious ^ (uiPrevious >> 30)) * MERSENNE_TWISTER_ARRAY_SECOND_MULTIPLIER)) - i;
		i++;
		if (i == MERSENNE_TWISTER_STATE_SIZE)
		{
			mauiState[0] = mauiState[MERSENNE_TWISTER_STATE_SIZE - 1];
			i = 1;
		}
	}

	//So that the state is never all zeros.
	mauiState[0] = MERSENNE_TWISTER_UPPER_MASK;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMersenneTwister::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMersenneTwister::Twist(void)
{
	uint32	i;
	uint32	uiCombined;
	uint32	uiTwisted;

	for (i = 0; i < MERSENNE_TWISTER_STATE_SIZE; i++)
	{
		uiCombined = (mauiState[i] & MERSENNE_TWISTER_UPPER_MASK) | (mauiState[(i + 1) % MERSENNE_TWISTER_STATE_SIZE] & MERSENNE_TWISTER_LOWER_MASK);
		uiTwisted = uiCombined >> 1;
		if (uiCombined & 1)
		{
			uiTwisted ^= MERSENNE_TWISTER_MATRIX_A;
		}
		mauiState[i] = mauiState[(i + MERSENNE_TWISTER_SHIFT_SIZE) % MERSENNE_TWISTER_STATE_SIZE] ^ uiTwisted;
	}
	muiIndex = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CMersenneTwister::Next(void)
{
	uint32	y;

	if (muiIndex >= MERSENNE_TWISTER_STATE_SIZE)
	{
		Twist();
	}

	y = mauiState[muiIndex];
	muiIndex++;

	//Tempering.
	y ^= y >> 11;
	y ^= (y << 7) & 0x9d2c5680;
	y ^= (y << 15) & 0xefc60000;
	y ^= y >> 18;
	return y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CMersenneTwister::Next(int32 iMin, int32 iMaxInclusive)
{
	uint32	uiRange;
	uint32	uiThreshold;
	uint32	uiValue;

	if (iMaxInclusive <= iMin)
	{
		return iMin;
	}

	uiRange = (uint32)iMaxInclusive - (uint32)iMin + 1;
	if (uiRange == 0)
	{
		//The whole 32 bit range.
		return (int32)Next();
	}

	//Reject the lowest (2^32 % uiRange) values so that every value in the range is equally likely.
	uiThreshold = (0 - uiRange) % uiRange;
	do
	{
		uiValue = Next();
	}
	while (uiValue < uiThreshold);

	return (int32)((uint32)iMin + (uiValue % uiRange));
}


//////////////////////////////////////////////////////////////////////////
//
// The highest uiBits bits, 1 to 32, of the next number.
//
//////////////////////////////////////////////////////////////////////////
uint32 CMersenneTwister::NextBits(uint16 uiBits)
{
	return Next() >> (32 - uiBits);
}


//////////////////////////////////////////////////////////////////////////
//
// From 0 up to 1 and never 1, with all of a float64's 53 bits: the reference
// implementation's genrand_res53.
//
//////////////////////////////////////////////////////////////////////////
float64 CMersenneTwister::NextUnit(void)
{
	uint32	uiHigh;
	uint32	uiLow;

	uiHigh = NextBits(27);
	uiLow = NextBits(26);
	return ((float64)uiHigh * 67108864.0 + (float64)uiLow) * (1.0 / 9007199254740992.0);
}


//////////////////////////////////////////////////////////////////////////
//
// All of its state, so that what reads it gives the numbers that this one
// will.
//
//////////////////////////////////////////////////////////////////////////
bool CMersenneTwister::Write(CFileWriter* pcFileWriter)
{
	ReturnOnFalse(pcFileWriter->WriteData(mauiState, sizeof(mauiState)));
	return pcFileWriter->WriteInt32(muiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// False if it isn't a state there can be: an index past the end, or noughts,
// which would give nothing but noughts.
//
//////////////////////////////////////////////////////////////////////////
bool CMersenneTwister::Read(CFileReader* pcFileReader)
{
	uint32	i;
	uint32	uiAny;

	ReturnOnFalse(pcFileReader->ReadData(mauiState, sizeof(mauiState)));
	ReturnOnFalse(pcFileReader->ReadInt32(&muiIndex));
	uiAny = 0;
	for (i = 0; i < MERSENNE_TWISTER_STATE_SIZE; i++)
	{
		uiAny |= mauiState[i];
	}
	return (muiIndex <= MERSENNE_TWISTER_STATE_SIZE) && (uiAny != 0);
}
