#include "DataMacro.h"
#include "StringHelper.h"
#include "MapNode.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SMNode::KeyCompare(const void* pv1, const void* pv2)
{
	return fKeyCompare(pv1, pv2);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareMNode(const void* pv1, const void* pv2)
{
	SMNode*		pNode1;
	SMNode*		pNode2;
	void*		pvKey1;
	void*		pvKey2;
	int			iResult;

	pNode1 = *((SMNode**)pv1);
	pNode2 = *((SMNode**)pv2);

	pvKey1 = HeaderGetData<SMNode, void>(pNode1);
	pvKey2 = HeaderGetData<SMNode, void>(pNode2);

	iResult = pNode1->KeyCompare(pvKey1, pvKey2);
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareMNodeKey(const void* pv1, const void* pv2)
{
	SMNode*		pNode1;
	SMNode*		pNode2;
	void*		pvKey1;
	void*		pvKey2;
	int			iResult;

	pNode1 = *((SMNode**)pv1);
	pNode2 = *((SMNode**)pv2);
	pvKey1 = HeaderGetData<SMNode, void>(pNode1);
	pvKey2 = HeaderGetData<SMNode, void>(pNode2);

	iResult = MemCmp(pvKey1, pNode1->iKeySize, pvKey2, pNode2->iKeySize);
	return iResult;
}

