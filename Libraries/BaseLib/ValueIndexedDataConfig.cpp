#include "ValueIndexedDataConfig.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueIndexedDataConfig::Init(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy)
{
	Init(szSubDirectory, uiDataCacheSize, uiIndexCacheSize, cEvictionStrategy, NULL, NULL, LifeNull<CIndexTreeDataOrderer>());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueIndexedDataConfig::Init(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcIndexTreeEvictionUserCallback, CIndexedDataEvictionCallback* pcIndexedDataEvictionUserCallback, CLifeInit<CIndexTreeDataOrderer> cIndexTreeDataOrderer)
{
	mszSubDirectory = szSubDirectory;

	muiDataCacheSize = uiDataCacheSize;
	muiIndexCacheSize = uiIndexCacheSize;
	mpcIndexTreeEvictionUserCallback = pcIndexTreeEvictionUserCallback;
	mpcIndexedDataEvictionUserCallback = pcIndexedDataEvictionUserCallback;
	mcEvictionStrategy = cEvictionStrategy;
	mcIndexTreeDataOrderer = cIndexTreeDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueIndexedDataConfig::Kill(void)
{
	CIndexedDataConfig::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CValueIndexedDataConfig::GetSubdirectory(void) const
{
	return mszSubDirectory;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CValueIndexedDataConfig::GetDataCacheSize(void) const
{
	return muiDataCacheSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CValueIndexedDataConfig::GetIndexCacheSize(void) const
{
	return muiIndexCacheSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeEvictionCallback* CValueIndexedDataConfig::GetIndexTreeEvictionUserCallback(void) const
{
	return mpcIndexTreeEvictionUserCallback;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexedDataEvictionCallback* CValueIndexedDataConfig::GetIndexedDataEvictionUserCallback(void) const
{
	return mpcIndexedDataEvictionUserCallback;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexTreeEvictionStrategy> CValueIndexedDataConfig::GetEvictionStrategy(void) const
{
	return mcEvictionStrategy;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexTreeDataOrderer> CValueIndexedDataConfig::GetIndexTreeDataOrderer(void) const
{
	return mcIndexTreeDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexedDataConfig> CValueIndexedDataConfig::Create(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy)
{
	CLifeInit<CIndexedDataConfig> cLife = LifeAlloc<CValueIndexedDataConfig, CIndexedDataConfig>(szSubDirectory, uiDataCacheSize, uiIndexCacheSize, cEvictionStrategy);
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexedDataConfig> CValueIndexedDataConfig::Create(const char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcIndexTreeEvictionUserCallback, CIndexedDataEvictionCallback* pcIndexedDataEvictionUserCallback)
{
	CIndexTreeEvictionStrategy*			pcEvictionStrategy;
	CLifeInit<CIndexTreeDataOrderer>	cIndexTreeDataOrderer;
	CIndexTreeDataOrderer*				pcIndexTreeDataOrderer;

	pcEvictionStrategy = cEvictionStrategy.GetLife();
	pcIndexTreeDataOrderer = NULL;
	if (pcEvictionStrategy)
	{
		pcIndexTreeDataOrderer = pcEvictionStrategy->GetDataOrderer();
	}
	cIndexTreeDataOrderer.Init(pcIndexTreeDataOrderer, false, false);

	CLifeInit<CIndexedDataConfig> cLife = LifeAlloc<CValueIndexedDataConfig, CIndexedDataConfig>(szSubDirectory, uiDataCacheSize, uiIndexCacheSize, cEvictionStrategy, pcIndexTreeEvictionUserCallback, pcIndexedDataEvictionUserCallback, cIndexTreeDataOrderer);
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexedDataConfig> CValueIndexedDataConfig::Create(char* szSubDirectory, lsize uiDataCacheSize, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcIndexTreeEvictionUserCallback, CIndexedDataEvictionCallback* pcIndexedDataEvictionUserCallback, CLifeInit<CIndexTreeDataOrderer> cIndexTreeDataOrderer)
{
	CLifeInit<CIndexedDataConfig> cLife = LifeAlloc<CValueIndexedDataConfig, CIndexedDataConfig>(szSubDirectory, uiDataCacheSize, uiIndexCacheSize, cEvictionStrategy, pcIndexTreeEvictionUserCallback, pcIndexedDataEvictionUserCallback, cIndexTreeDataOrderer);
	return cLife;
}

