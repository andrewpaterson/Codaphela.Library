#ifndef __INDEX_DESCRIPTORS_FILE_H__
#define __INDEX_DESCRIPTORS_FILE_H__
#include "PrimitiveTypes.h"
#include "IndexTreeEvicting.h"
#include "IndexTreeEvictionCallback.h"
#include "IndexTreeEvictionStrategy.h"
#include "IndexTreeEvictionCallbackWrapper.h"

#include "IndexedGeneral.h"


class CIndexedDataDescriptor;
class CIndexedDataCommon;
//The tree from each record's OIndex to its descriptor: its size and where it is.
class CIndexedDescriptorsFile : public CIndexTreeEvictionCallback, public CIndexTreeFileDataCallback
{
protected:
	CIndexTreeEvicting					mcIndexTree;
	CIndexedDataCommon*					mpcIndexedData;

	CIndexTreeEvictionCallbackWrapper	mcEvictionCallbackWrapper;

public:
	bool			Init(CIndexedDataCommon* pcIndexedData, CDurableFileController* pcDurableFileController, const char* szSubDirectory, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy);
	//noinspection LongParameterList, DataClump: what the tree's Init takes, handed on by one caller, which has them in its config.
	bool			Init(CIndexedDataCommon* pcIndexedData, CDurableFileController* pcDurableFileController, const char* szSubDirectory, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcEvictionCallback, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	void			Kill(void);

	bool			Remove(OIndex oi);
	bool			Get(CIndexedDataDescriptor* pcDescriptor, OIndex oi);
	bool			Get(CIndexedDataDescriptor* pcDescriptor, OIndex oi, bool bNoEviction);
	bool			Set(CIndexedDataDescriptor* pcDescriptor, OIndex oi);
	bool			Set(CIndexedDataDescriptor* pcDescriptor, OIndex oi, bool bNoEviction);
	bool			SetCache(void* pvCache, lsize uiDataSize, OIndex oi);
	bool			Flush(void);

	int64			NumElements(void);
	int64			NumIndices(void);
	lsize			NumIndicesCached(void);
	lsize			NumIndicesCached(size iSize);
	int64			NumDatas(void) const;
	bool			IsFlushed(void);

	bool			Evict(OIndex oi);
	bool			Flush(OIndex oi);

	OIndex			StartIteration(SIndexTreeFileIterator* psIterator, void* pvData, size* piDataSize, size iMaxDataSize);
	OIndex			Iterate(SIndexTreeFileIterator* psIterator, void* pvData, size* piDataSize, size iMaxDataSize);

	bool			IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize) override;

	size			IndexTreeDataSize(size uiSourceSize) override;
	bool			IndexTreeWriteData(void* pvDataBuffer, void* pvSource, size iFileDataSize, size uiSourceDataSize) override;
	bool			IndexTreeReadData(void* pvDest, void* pvDataBuffer, size uiDestDataSize, size iFileDataSize) override;
	size			IndexTreeSourceSizeToFile(size uiSourceSize) override;
	size			IndexTreeSourceSizeFromFile(size uiWrittenSize) override;

	bool			GetIfInMemory(CIndexedDataDescriptor* pcDescriptor, OIndex oi);

	lsize			GetSystemMemorySize(void);
	size			GetRootFlags(void) const;

	void			Dump(void);
	bool			ValidateIndex(void);
};


#endif // __INDEX_DESCRIPTORS_FILE_H__

