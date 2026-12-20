#ifndef __INDEXED_DATA_EVICTED_LIST_H__
#define __INDEXED_DATA_EVICTED_LIST_H__
#include "ArrayInt64.h"
#include "ListVariable.h"
#include "IndexedDataEvictionCallback.h"


//Keeps a copy of each record an indexed data's cache evicts, for a test to check.
class CIndexedDataEvictedList : public CIndexedDataEvictionCallback
{
private:
	CArrayOIndex	mcKeys;
	CListVariable	mcDatas;

public:
	void	Init(void);
	void	Kill(void);

	bool	IndexEvicted(OIndex oi, void* pvData, lsize iDataSize) override;

	size	NumElements(void) const;
	OIndex	GetKey(size iIndex);
	void*	GetData(size iIndex, lsize* piDataSize = NULL);
	void	Clear(void);

};


#endif // __INDEXED_DATA_EVICTED_LIST_H__

