#ifndef __INDEX_TREE_EVICTION_STRATEGY_RANDOM_H__
#define __INDEX_TREE_EVICTION_STRATEGY_RANDOM_H__
#include "StdRandom.h"
#include "IndexTreeEvictionStrategy.h"


//Evicts a node found by a random walk down the nodes in memory.
class CIndexTreeEvictionStrategyRandom : public CIndexTreeEvictionStrategy
{
protected:
	CRandom			mcRandom;
	size			miMaxAttempts;

public:
	void		Init(void);
	void		Init(size iMaxAttempts);
	void		Init(size iMaxAttempts, uint32 uiSeed);
	void		Kill(void) override;

	bool		Run(CIndexTreeNodeFile* pcDontEvict) override;
	CRandom*	GetRandom(void);

protected:
	bool		EvictRandomNode(CIndexTreeNodeFile* pcDontEvict);
};


#endif // __INDEX_TREE_EVICTION_STRATEGY_RANDOM_H__

