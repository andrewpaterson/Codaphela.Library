#include "Chars.h"
#include "Logger.h"
#include "SystemAllocator.h"
#include "IndexTreeRecursor.h"
#include "PointerFunctions.h"
#include "MapHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeRecursor::Init(CIndexTreeNode* pcRoot)
{
	CIndexTreeNodeDebug::Init();
	macKey.Init(&gcSystemAllocator, INDEX_TREE_RECURSOR_KEY_CHUNK_SIZE);
	mapcParents.Init(&gcSystemAllocator, INDEX_TREE_RECURSOR_KEY_CHUNK_SIZE);
	mpcCurrent = pcRoot;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeRecursor::Kill(void)
{
	CIndexTreeNodeDebug::Kill();
	mapcParents.Kill();
	macKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeRecursor::Push(CIndexTreeNode *pcChild, uint8 c)
{
	if (!macKey.Add(c))
	{
		return gcLogger.Error2(__METHOD__, " There is no memory for the key.", NULL);
	}
	if (!mapcParents.Add(mpcCurrent))
	{
		macKey.FakeSetUsedElements(macKey.NumElements() - 1);
		return gcLogger.Error2(__METHOD__, " There is no memory for the nodes above.", NULL);
	}
	mpcCurrent = pcChild;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeRecursor::Pop(void)
{
	size	uiKeySize;

	//Popping goes back to the node the last Push left and shortens the key.  It never shrinks the buffers, a later
	//Push would just reallocate them again.
	uiKeySize = macKey.NumElements();
	if (uiKeySize > 0)
	{
		mpcCurrent = mapcParents.GetPtr(uiKeySize - 1);
		mapcParents.FakeSetUsedElements(uiKeySize - 1);
		macKey.FakeSetUsedElements(uiKeySize - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeRecursor::GenerateBad(void)
{
	CIndexTreeNodeDebug::GenerateBad(mpcCurrent, &macKey);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeRecursor::GetKey(void* pc, size* piKeySize, size uiMaxKeySize)
{
	size	iKeySize;

	iKeySize = macKey.NumElements();
	memcpy(pc, macKey.GetData(), MinDataSize(iKeySize, uiMaxKeySize));
	SafeAssign(piKeySize, iKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeRecursor::GetKeySize(void) const
{
	return macKey.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNode* CIndexTreeRecursor::GetNode(void) const {	return mpcCurrent; }

