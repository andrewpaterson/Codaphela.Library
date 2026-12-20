#ifndef __INDEXED_DATA_EVICTION_CALLBACK_H__
#define __INDEXED_DATA_EVICTION_CALLBACK_H__
#include "IndexedGeneral.h"

//Told of each record's data as an indexed data's cache drops it from memory.
class CIndexedDataEvictionCallback
{
public:
	virtual bool IndexEvicted(OIndex oi, void* pvData, lsize iDataSize) =0;
};


#endif // __INDEXED_EVICTION_CALLBACK_H__

