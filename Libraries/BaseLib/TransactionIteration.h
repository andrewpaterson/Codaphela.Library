#ifndef __TRANSACTION_ITERATION_H__
#define __TRANSACTION_ITERATION_H__
#include "Chars.h"
#include "ArrayChars.h"
#include "IndexedGeneral.h"


//The sorted lists of indices and names a transaction iterates.
class CTransactionIteration
{
protected:
	CArrayOIndex	maoiIndices;
	lsize			miIndexPosition;
	CArrayChars		maszNames;
	size			miNamePosition;

public:
	void			Init(void);
	void			Kill(void);

	CArrayOIndex*	StartIndices(void);
	void			SortIndices(void);
	bool			NextIndex(OIndex* poi);

	CArrayChars*	StartNames(void);
	void			SortNames(void);
	char*			NextName(void);
};


bool CopyTransactionName(CChars* pszName, bool bFound, char* szName, size* puiNameLength, size uiMaxNameLength);


#endif // __TRANSACTION_ITERATION_H__

