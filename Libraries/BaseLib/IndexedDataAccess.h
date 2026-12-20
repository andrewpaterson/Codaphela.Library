#ifndef __INDEXED_DATA_ACCESS_H__
#define __INDEXED_DATA_ACCESS_H__
#include "IndexAccess.h"
#include "IndexedData.h"

//A CIndexAccess over a CIndexedData, its keys 8-byte OIndexes.
class CIndexedDataAccess : public CIndexAccess
{
protected:
	CIndexedData*	mpcIndexData;

public:
	bool				Init(CIndexedData* pcIndexData);
	bool				Kill(void) override;
	bool				Flush(void) override;
	int64				NumElements(void) const override;
	bool				ValidateIndex(void) override;
	void				Dump(void) override;

	CIndexTreeIterator*	CreateIterator(void) override;
	void				FreeIterator(CIndexTreeIterator* pcIter) override;

protected:
	bool	Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize) override;
	bool	Get(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize) override;
	size	DataSize(uint8* puiKey, size iKeySize) override;
	bool	Remove(uint8* puiKey, size iKeySize) override;
	bool	Has(uint8* puiKey, size iKeySize) override;
	bool	Flush(uint8* puiKey, size iKeySize) override;
	bool	Evict(uint8* puiKey, size iKeySize) override;
};


#endif // __INDEXED_DATA_ACCESS_H__

