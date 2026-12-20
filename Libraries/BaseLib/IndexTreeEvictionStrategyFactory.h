#ifndef __INDEX_TREE_EVICTION_STRATEGY_FACTORY_H__
#define __INDEX_TREE_EVICTION_STRATEGY_FACTORY_H__
#include "IndexTreeEvctionStrategySystemTypes.h"
#include "IndexTreeEvictionStrategyRandom.h"
#include "IndexTreeEvictionStrategyDataOrderer.h"


//Makes an eviction strategy by its type, for an evicting index tree.
class CIndexTreeEvictionStrategyFactory
{
public:
	static CLifeInit<CIndexTreeEvictionStrategy> Create(EIndexTreeEvctionStrategySystemType eType);
};


#endif // __CODABASE_FACTORY_H__

