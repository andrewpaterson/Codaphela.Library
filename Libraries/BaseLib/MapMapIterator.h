#ifndef __MAP_MAP_ITERATOR_H__
#define __MAP_MAP_ITERATOR_H__
#include "MapBlock.h"
#include "MapIterator.h"


//The CMapIterator a CMapMapAccess makes: walks a CMapBlock's keys and values.
class CMapMapIterator : public CMapIterator
{
protected:
	CMapBlock*		mpcMap;
	bool			mbStarted;
	SMapIterator	msIter;

public:
	void	Init(CMapBlock* pcMapBlock);
	void	Kill(void) override;

	void*	Iterate(size* piDataSize = NULL, void* pvDestKey = NULL, size* puiKeySize = NULL, size uiMaxKeySize = 0) override;
};


#endif // __MAP_MAP_ITERATOR_H__

