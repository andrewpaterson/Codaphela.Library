#ifndef __VALUE_INDEXED_DATA_CONFIG_H__
#define __VALUE_INDEXED_DATA_CONFIG_H__
#include "IndexedDataConfig.h"
#include "IndexTreeEvictionStrategy.h"


//A CIndexedDataConfig that holds the values it is given and returns them.
class CValueIndexedDataConfig : public CIndexedDataConfig
{
protected:
	lsize									muiDataCacheSize;
	lsize									muiIndexCacheSize;
	EIndexWriteThrough						meWriteThrough;
	CIndexTreeEvictionCallback*				mpcIndexTreeEvictionUserCallback;
	CIndexedDataEvictionCallback*			mpcIndexedDataEvictionUserCallback;
	const char*								mszSubDirectory;
	CLifeInit<CIndexTreeEvictionStrategy>	mcEvictionStrategy;
	CLifeInit<CIndexTreeDataOrderer>		mcIndexTreeDataOrderer;

public:
	void									Init(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy);
	void									Init(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcIndexTreeEvictionUserCallback, CIndexedDataEvictionCallback* pcIndexedDataEvictionUserCallback, CLifeInit<CIndexTreeDataOrderer> cIndexTreeDataOrderer);
	void									Kill(void) override;

	const char*								GetSubdirectory(void) const override;
	lsize									GetDataCacheSize(void) const override;
	lsize									GetIndexCacheSize(void) const override;
	EIndexWriteThrough						GetWriteThrough(void) const override;
	CIndexTreeEvictionCallback*				GetIndexTreeEvictionUserCallback(void) const override;
	CIndexedDataEvictionCallback*			GetIndexedDataEvictionUserCallback(void) const override;
	CLifeInit<CIndexTreeEvictionStrategy>	GetEvictionStrategy(void) const override;
	CLifeInit<CIndexTreeDataOrderer>		GetIndexTreeDataOrderer(void) const override;

public:
	static CLifeInit<CIndexedDataConfig>	Create(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy);
	static CLifeInit<CIndexedDataConfig>	Create(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcIndexTreeEvictionUserCallback, CIndexedDataEvictionCallback* pcIndexedDataEvictionUserCallback);
	static CLifeInit<CIndexedDataConfig>	Create(char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, EIndexWriteThrough eWriteThrough, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcIndexTreeEvictionUserCallback, CIndexedDataEvictionCallback* pcIndexedDataEvictionUserCallback, CLifeInit<CIndexTreeDataOrderer> cIndexTreeDataOrderer);
};


#endif // __VALUE_INDEXED_DATA_CONFIG_H__

