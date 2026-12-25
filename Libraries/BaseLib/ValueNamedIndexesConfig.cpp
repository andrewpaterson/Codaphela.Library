#include "ValueNamedIndexesConfig.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueNamedIndexesConfig::Init(const char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy)
{
	Init(szSubDirectory, uiIndexCacheSize, cEvictionStrategy, NULL, LifeNull<CIndexTreeDataOrderer>());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueNamedIndexesConfig::Init(const char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcEvictionCallback, CLifeInit<CIndexTreeDataOrderer> cIndexTreeDataOrderer)
{
	muiIndexCacheSize = uiIndexCacheSize;
	mcEvictionStrategy = cEvictionStrategy;
	mpEvictionCallback = pcEvictionCallback;
	mszSubDirectory = szSubDirectory;
	mcIndexTreeDataOrderer = cIndexTreeDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueNamedIndexesConfig::Kill(void)
{
	CNamedIndexesConfig::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CValueNamedIndexesConfig::GetIndexCacheSize(void) const
{
	return muiIndexCacheSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexTreeEvictionStrategy> CValueNamedIndexesConfig::GetEvictionStrategy(void) const
{
	return mcEvictionStrategy;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeEvictionCallback* CValueNamedIndexesConfig::GetIndexTreeEvictionCallback(void) const
{
	return mpEvictionCallback;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CValueNamedIndexesConfig::GetSubDirectory(void) const
{
	return mszSubDirectory;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CIndexTreeDataOrderer> CValueNamedIndexesConfig::GetIndexTreeDataOrderer(void) const
{
	return mcIndexTreeDataOrderer;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CNamedIndexesConfig> CValueNamedIndexesConfig::Create(const char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy)
{
	CLifeInit<CNamedIndexesConfig> cLife = LifeAlloc<CValueNamedIndexesConfig, CNamedIndexesConfig>(szSubDirectory, uiIndexCacheSize, cEvictionStrategy);
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CNamedIndexesConfig> CValueNamedIndexesConfig::Create(const char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcEvictionCallback)
{
	CIndexTreeEvictionStrategy*			pcEvictionStrategy;
	CLifeInit<CIndexTreeDataOrderer>	cIndexTreeDataOrderer;
	CIndexTreeDataOrderer*				pcIndexTreeDataOrderer;

	pcEvictionStrategy = cEvictionStrategy.GetLife();
	pcIndexTreeDataOrderer = pcEvictionStrategy->GetDataOrderer();
	cIndexTreeDataOrderer.Init(pcIndexTreeDataOrderer, false, false);

	CLifeInit<CNamedIndexesConfig> cLife = LifeAlloc<CValueNamedIndexesConfig, CNamedIndexesConfig>(szSubDirectory, uiIndexCacheSize, cEvictionStrategy, pcEvictionCallback, cIndexTreeDataOrderer);
	return cLife;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLifeInit<CNamedIndexesConfig> CValueNamedIndexesConfig::Create(char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcEvictionCallback, CLifeInit<CIndexTreeDataOrderer> cIndexTreeDataOrderer)
{

	CLifeInit<CNamedIndexesConfig> cLife = LifeAlloc<CValueNamedIndexesConfig, CNamedIndexesConfig>(szSubDirectory, uiIndexCacheSize, cEvictionStrategy, pcEvictionCallback, cIndexTreeDataOrderer);
	return cLife;
}

