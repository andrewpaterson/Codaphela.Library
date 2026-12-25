#include "Logger.h"
#include "IndexTreeEvicting.h"
#include "IndexTreeEvictionStrategyDataOrderer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvictionStrategyDataOrderer::Init(CLifeInit<CIndexTreeDataOrderer> cOrderer)
{
	CIndexTreeEvictionStrategy::Init();
	cOrderer.ConfigureLife(&mcLifeOrderer, &mpcOrderer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvictionStrategyDataOrderer::Kill(void)
{
	mcLifeOrderer.Kill();
	mpcIndexTree = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvictionStrategyDataOrderer::SetIndexTree(CIndexTreeEvicting* pcIndexTree)
{
	CIndexTreeDataOrderer* pcTreeOrderer;

	CIndexTreeEvictionStrategy::SetIndexTree(pcIndexTree);
	if (pcIndexTree == NULL)
	{
		return;
	}

	pcTreeOrderer = pcIndexTree->GetDataOrderer();
	if (pcTreeOrderer == NULL)
	{
		gcLogger.Error2(__METHOD__, " IndexTree data orderer [NULL] must be set to this eviction strategy data orderer.", NULL);
	}
	else if (pcTreeOrderer != mpcOrderer)
	{
		gcLogger.Error2(__METHOD__, " IndexTree data orderer [Unknown] must be set to this eviction strategy data orderer.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvictionStrategyDataOrderer::Run(CIndexTreeNodeFile* pcDontEvict)
{
	CIndexTreeNodeFile*		pcNode;

	pcNode = (CIndexTreeNodeFile*)mpcOrderer->GetLastTreeNode();
	while (pcNode)
	{
		//A key that starts longer ones stays while one of those is in memory.
		if ((pcNode != pcDontEvict) && pcNode->HasOnlyFileNodes())
		{
			return EvictNode(pcNode);
		}
		pcNode = (CIndexTreeNodeFile*)mpcOrderer->GetTreeNodeBefore(pcNode);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeDataOrderer* CIndexTreeEvictionStrategyDataOrderer::GetDataOrderer(void) const
{
	return mpcOrderer;
}

