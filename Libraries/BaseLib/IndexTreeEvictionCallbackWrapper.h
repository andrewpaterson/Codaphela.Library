#ifndef __INDEX_TREE_EVICTION_CALLBACK_WRAPPER_H__
#define __INDEX_TREE_EVICTION_CALLBACK_WRAPPER_H__
#include "PrimitiveTypes.h"
#include "IndexTreeEvictionCallback.h"


//Passes each eviction to two callbacks; the node goes only if both agree.
class CIndexTreeEvictionCallbackWrapper : public CIndexTreeEvictionCallback
{
protected:
	CIndexTreeEvictionCallback*		mpcCallback1;
	CIndexTreeEvictionCallback*		mpcCallback2;

public:
	void	Init(CIndexTreeEvictionCallback* pcCallback1, CIndexTreeEvictionCallback* pcCallback2);

	bool	IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize) override;
};


#endif // __EVICTION_CALLBACK_WRAPPER_H__

