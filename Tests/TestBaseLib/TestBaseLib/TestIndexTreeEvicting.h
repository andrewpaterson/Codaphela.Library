#ifndef __TEST_INDEX_TREE_EVICTING_H__
#define __TEST_INDEX_TREE_EVICTING_H__
#include "BaseLib/IndexTreeEvicting.h"


class CTestIndexTreeEvicting : public CIndexTreeEvicting
{
public:
	CIndexTreeNodeFile* GetRoot(void)
	{
		return CIndexTreeEvicting::GetRoot();
	}

	lsize GetSystemMemorySize(void)
	{
		return CIndexTreeEvicting::GetSystemMemorySize();
	}

	lsize NumMemoryNodes(void)
	{
		return CIndexTreeEvicting::NumMemoryNodes();
	}

	bool GetWithoutEviction(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize)
	{
		return CIndexTreeEvicting::GetWithoutEviction(puiKey, iKeySize, pvData, piDataSize, uiMaxDataSize);
	}

	lsize NumMemoryElements(void)
	{
		return CIndexTreeEvicting::NumMemoryElements();
	}
};


#endif // __TEST_INDEX_TREE_EVICTING_H__

