#ifndef __INDEX_TREE_EVICTION_COUNTER_H__
#define __INDEX_TREE_EVICTION_COUNTER_H__
#include "PrimitiveTypes.h"
#include "IndexTreeEvictionCallback.h"


//Counts the keys with data an evicting index tree drops from memory.
class CIndexTreeEvictionCounter : public CIndexTreeEvictionCallback
{
private:
	int64	miEvictions;

public:
	void	Init(void);
	void	Reset(void);
	bool	IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize) override;
	int64	EvictionCount(void);
};


#endif // __INDEX_TREE_EVICTION_COUNTER_H__

