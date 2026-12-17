#include "DataMacro.h"
#include "StringHelper.h"
#include "SetNode.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SSNode::Compare(const void* pv1, const void* pv2)
{
	return fCompare(pv1, pv2);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareSNode(const void* pv1, const void* pv2)
{
	SSNode*		pNode1;
	SSNode*		pNode2;
	void*		pvData1;
	void*		pvData2;
	int			iResult;

	pNode1 = *((SSNode**)pv1);
	pNode2 = *((SSNode**)pv2);
	pvData1 = HeaderGetData<SSNode, void>(pNode1);
	pvData2 = HeaderGetData<SSNode, void>(pNode2);

	iResult = pNode1->Compare(pvData1, pvData2);
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareSNodeData(const void* pv1, const void* pv2)
{
	SSNode*		pNode1;
	SSNode*		pNode2;
	void*		pvData1;
	void*		pvData2;
	int			iResult;

	pNode1 = *((SSNode**)pv1);
	pNode2 = *((SSNode**)pv2);
	pvData1 = HeaderGetData<SSNode, void>(pNode1);
	pvData2 = HeaderGetData<SSNode, void>(pNode2);

	iResult = MemCmp(pvData1, pNode1->iDataSize, pvData2, pNode2->iDataSize);
	return iResult;
}

