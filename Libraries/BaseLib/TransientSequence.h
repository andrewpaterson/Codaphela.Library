#ifndef __TRANSIENT_SEQUENCE_H__
#define __TRANSIENT_SEQUENCE_H__
#include "SequenceConnection.h"


//Hands out indices from memory only, starting again each run.
class CTransientSequence : public CSequenceConnection
{
protected:
	OIndex	moiNext;

public:
	void	Init(void);
	void	Kill(void);

	OIndex	GetNext(void) override;
	OIndex	PeekNext(void) override;
};


extern CTransientSequence	gcTransientSequence;


void TransientSequenceInit(void);
void TransientSequenceKill(void);


#endif // __TRANSIENT_SEQUENCE_H__

