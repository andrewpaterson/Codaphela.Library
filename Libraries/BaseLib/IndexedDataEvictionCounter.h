#ifndef __INDEXED_DATA_EVICTION_COUNTER_H__
#define __INDEXED_DATA_EVICTION_COUNTER_H__
#include "PrimitiveTypes.h"
#include "IndexedDataEvictionCallback.h"


//Counts the records an indexed data's cache drops from memory.
class CIndexedDataEvictionCounter : public CIndexedDataEvictionCallback
{
private:
	int64	miEvictions;

public:
	void	Init(void);
	void	Reset(void);
	bool	IndexEvicted(OIndex oi, void* pvData, lsize iDataSize) override;
	int64	EvictionCount(void);
};


#endif // __INDEXED_DATA_EVICTION_COUNTER_H__

