#ifndef __SEQUENCE_FACTORY_H__
#define __SEQUENCE_FACTORY_H__
#include "Sequence.h"


//Makes a sequence over a directory, whole or limited to a range.
class CSequenceFactory
{
public:
	static CSequence*	Create(const char* szDirectory, EDurableSync eSync, size uiBlockSize = SEQUENCE_BLOCK_SIZE);
	static CSequence*	CreateRange(const char* szDirectory, EDurableSync eSync, OIndex oiFirst, OIndex oiEnd, size uiBlockSize = SEQUENCE_BLOCK_SIZE);
};


#endif // __SEQUENCE_FACTORY_H__

