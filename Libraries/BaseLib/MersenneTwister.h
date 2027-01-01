#ifndef __MERSENNE_TWISTER_H__
#define __MERSENNE_TWISTER_H__
#include "PrimitiveTypes.h"


#define MERSENNE_TWISTER_STATE_SIZE		624
#define MERSENNE_TWISTER_DEFAULT_SEED	5489


class CFileReader;
class CFileWriter;


//MT19937, the 32 bit Mersenne Twister: a seed gives the same numbers anywhere.
//Design page: Docs/libraries/baselib/numbers.md
class CMersenneTwister
{
private:
	uint32	mauiState[MERSENNE_TWISTER_STATE_SIZE];
	uint32	muiIndex;

	void	Twist(void);

public:
	void	Init(void);
	void	Init(uint32 uiSeed);
	void	Init(const uint32* auiKey, size uiLength);
	void	Kill(void);

	uint32	Next(void);
	int32	Next(int32 iMin, int32 iMaxInclusive);
	uint32	NextBits(uint16 uiBits);
	float64	NextUnit(void);

	bool	Write(CFileWriter* pcFileWriter);
	bool	Read(CFileReader* pcFileReader);
};


#endif // __MERSENNE_TWISTER_H__

