#ifndef __MAP_ITERATOR_H__
#define __MAP_ITERATOR_H__
#include "Killable.h"
#include "PrimitiveTypes.h"


//A walk over a map's values, whichever kind of map made it.
class CMapIterator : public CKillable
{
public:
	virtual void*	Iterate(size* piDataSize = NULL, void* pvDestKey = NULL, size* puiKeySize = NULL, size uiMaxKeySize = 0) =0;
};


#endif // __MAP_ITERATOR_H__

