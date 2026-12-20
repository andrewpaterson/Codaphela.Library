#ifndef __INDEX_TREE_EVICTED_LIST_H__
#define __INDEX_TREE_EVICTED_LIST_H__
#include "ListVariable.h"
#include "IndexTreeEvictionCallback.h"


//Keeps a copy of each key and data an index tree evicts, for a test to check.
class CIndexTreeEvictedList : public CIndexTreeEvictionCallback
{
private:
	CListVariable	mcKeys;
	CListVariable	mcDatas;

public:
	void	Init(void);
	void	Kill(void);

	bool	IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize) override;

	size	NumElements(void) const;
	void*	GetKey(size iIndex, size* piKeySize = NULL);
	void*	GetData(size iIndex, size* piDataSize = NULL);
	void	Clear(void);
};


#endif // __INDEX_TREE_EVICTED_LIST_H__

