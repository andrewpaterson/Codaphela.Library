#ifndef __STD_RANDOM_H__
#define __STD_RANDOM_H__
#include "PrimitiveTypes.h"
#include "MersenneTwister.h"


//Random integers in a range from a seeded CMersenneTwister.
class CRandom
{
private:
	CMersenneTwister	mcRNG;

public:
	void	Init(void);
	void	Init(uint32 uiSeed);
	void	Kill(void);

	int32	Next(int32 iMin, int32 iMaxInclusive);

	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);
};


#endif // __STD_RANDOM_H__

