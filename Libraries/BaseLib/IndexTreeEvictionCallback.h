#ifndef __INDEX_TREE_EVICTION_CALLBACK_H__
#define __INDEX_TREE_EVICTION_CALLBACK_H__


//Told of each key and its data as an evicting index tree drops them from memory.
class CIndexTreeEvictionCallback
{
public:
	virtual bool IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize) =0;
};


#endif // __INDEX_TREE_EVICTION_CALLBACK_H__

