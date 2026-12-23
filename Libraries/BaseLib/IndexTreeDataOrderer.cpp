#include "IndexTreeDataOrderer.h"
#include "IndexTree.h"
#include "Logger.h"
#include "IndexTreeNode.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeDataOrderer::Init(void)
{
	mcDataOrder.Init();
	mpcIndexTree = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeDataOrderer::Kill(void)
{
	mcDataOrder.Kill();
	mpcIndexTree = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeDataOrderer::SetIndexTree(CIndexTree* pcIndexTree)
{
	if (pcIndexTree != NULL)
	{
		if (mpcIndexTree != NULL)
		{
			gcLogger.Error2(__METHOD__, " Index Tree is already set on Data Reorderer.", NULL);
		}
	}
	mpcIndexTree = pcIndexTree;
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets the nodes, without reading them: the tree has freed them.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeDataOrderer::Empty(void)
{
	mcDataOrder.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeDataOrderer::New(CIndexTreeDataNode* psNode)
{
	mcDataOrder.InsertBeforeHead(psNode->GetListNode());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeDataOrderer::StartIteration(SDataOrderIterator* psIter, uint8* puiDestKey, size* piKeySize, size iDestKeySize, void* pvDestData, size* piDataSize, size iDestDataSize)
{
	SLLNode*			psNode;

	psNode = mcDataOrder.GetHead();
	return IterateNode(psNode, psIter, puiDestKey, piKeySize, iDestKeySize, pvDestData, piDataSize, iDestDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeDataOrderer::Iterate(SDataOrderIterator* psIter, uint8* puiDestKey, size* piKeySize, size iDestKeySize, void* pvDestData, size* piDataSize, size iDestDataSize)
{
	SLLNode*	psNode;

	if (psIter->pcNode)
	{

		psNode = mcDataOrder.GetNext(psIter->pcNode->GetListNode());
		return IterateNode(psNode, psIter, puiDestKey, piKeySize, iDestKeySize, pvDestData, piDataSize, iDestDataSize);
	}
	else
	{
		SafeAssign(piDataSize, 0);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeDataOrderer::IterateNode(SLLNode* psNode, SDataOrderIterator* psIter, uint8* puiDestKey, size* piKeySize, size iDestKeySize, void* pvDestData, size* piDataSize, size iDestDataSize)
{
	CIndexTreeDataNode*	pcDataNode;
	CIndexTreeNode*		pcNode;
	size				iKeySize;
	size				iDataSize;

	if (psNode)
	{
		pcDataNode = (CIndexTreeDataNode*)psNode;
		psIter->pcNode = pcDataNode;
		pcNode = mpcIndexTree->GetNodeForDataNode(pcDataNode);

		iKeySize = mpcIndexTree->GetNodeKey(pcNode, puiDestKey, iDestKeySize);
		SafeAssign(piKeySize, iKeySize);

		iDataSize = mpcIndexTree->GetNodeData(pcNode, pvDestData, iDestDataSize);
		SafeAssign(piDataSize, iDataSize);
		return true;
	}
	else
	{
		psIter->pcNode = NULL;
		SafeAssign(piDataSize, 0);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNode* CIndexTreeDataOrderer::GetFirstTreeNode(void) const
{
	SLLNode*				psNode;
	CIndexTreeDataNode*		pcDataNode;
	CIndexTreeNode*			pcNode;

	psNode = mcDataOrder.GetHead();
	if (psNode != NULL)
	{
		pcDataNode = (CIndexTreeDataNode*)psNode;
		pcNode = mpcIndexTree->GetNodeForDataNode(pcDataNode);

		return pcNode;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNode* CIndexTreeDataOrderer::GetLastTreeNode(void) const
{
	SLLNode*				psNode;
	CIndexTreeDataNode*		pcDataNode;
	CIndexTreeNode*			pcNode;

	psNode = mcDataOrder.GetTail();
	if (psNode != NULL)
	{
		pcDataNode = (CIndexTreeDataNode*)psNode;
		pcNode = mpcIndexTree->GetNodeForDataNode(pcDataNode);

		return pcNode;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeDataOrderer::RemapNode(CIndexTreeDataNode* psOldNode, CIndexTreeDataNode* psNewNode)
{
	mcDataOrder.RemapNode(psOldNode->GetListNode(), psNewNode->GetListNode());
}

