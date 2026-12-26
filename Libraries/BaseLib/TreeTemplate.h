/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __TREE_TEMPLATE_H__
#define __TREE_TEMPLATE_H__
#include "DataTypes.h"
#include "FreeList.h"
#include "GlobalMemory.h"
#include "ConstructorCall.h"


#define MAX_TREE_DEPTH	1024


//A CTreeTemplate node's links: its first child, next sibling and parent.
struct STNode
{
	STNode*		psUp;
	STNode*		psAcross;
	STNode*		psDown;
};


//A tree of parents and children, each node an M: never use this tree.
//Design page: Docs/libraries/baselib/collections.md
template<class M>
class CTreeTemplate : public CMalloc, protected CPostMalloc<M>
{
protected:
	using CPostMalloc<M>::PostMalloc;

	STNode*		mpsRoot;
	size		miNumElements;

public:
	size		miLevel;  //Level is only valid during traversals.  WTF? A traversal object should hold this.

public:
	void	Init(void);
	void	Init(CMallocator* pcMalloc);
	void	Kill(void);
	bool	Copy(CTreeTemplate* pcTreeSrc);
	size	NumElements(void) const;
	lsize	ByteSize(void);

	//Create the root node
	M*		InsertRoot();
	void	InsertRoot(M* psData);

	//Insert on the right of the parents children nodes.
	void	InsertDetachedOnRightOfChildren(M* psParent, M* psChild);
	M*		InsertOnRightOfChildren(M* psParent);
	M*		InsertOnRightOfChildren(M* psParent, M* psData);

	//Insert on the left of the parents children nodes.
	void	InsertDetachedOnLeftOfChildren(M* psParent, M* psChild);
	M*		InsertOnLeftOfChildren(M* psParent);
	M*		InsertOnLeftOfChildren(M* psParent, M* psData);

	//Insert the node at specific position.
	void	InsertDetachedAtChildNum(M* psParent, size iChildNum, M* psChild);
	M*		InsertAtChildNum(M* psParent, size iChildNum);
	M*		InsertAtChildNum(M* psParent, size iChildNum, M* psData);

	//Insert the node at the position at the end of the path.
	void	InsertDetachedOnPath(size* auiPos, size uiLevel, M* psData);
	void	InsertDetachedOnPath(size* auiPos, size uiLevel, M* psData, size* aiOldPos, size uiOldLevel, M* psOldData);
	M*		InsertOnPath(size* auiPos, size uiLevel, size* aiOldPos, size uiOldLevel, M* psOldData);
	M*		InsertOnPath(size* auiPos, size uiLevel);
	M*		InsertOnPath(size* puiPos, size uiLevel, M* psData);

	//Traversal functions.
	M*		StartTraversal(void);
	M*		TraverseFrom(M* psCurrent);
	M*		TraverseSubTreeFrom(STNode* psSubRoot, M* psCurrent);
	M*		TraverseSubTreeFrom(M* psSubRoot, M* psCurrent);
	M*		TraversePath(size* auiPos, size uiLevel);

	size	GetNumChildren(M* psPos);
	M*		GetRoot(void) const;
	M*		GetDown(M* psPos);
	M*		GetUp(M* psPos);
	M*		GetRight(M* psPos);
	size	GetPathTo(size* auiPath, M* psNode);
	M*		GetChildNum(M* psParent, size iChildNum);
	size	GetChildNum(M* psChild);
	size	GetNodeDepth(M* psNode);

	//Tree insertion functions.
	bool	InitTreeFromNode(CTreeTemplate<M>* pcTreeSource, M* psNodeSource);

	//Comparison functions.
	bool	Equals(CTreeTemplate<M>* pcTree);
	bool	Equals(CTreeTemplate<M>* pcTree, size iKeyOffset, size iKeySize);

	//Insertion functions assuming a good understanding of internal tree structure.
	void	InsertDetachedOnUp(M* psPosData, M* psNewData);
	M*		InsertOnUp(M* psPos);
	M*		InsertOnUp(M* psPos, M* psNewData);

	void	InsertDetachedOnAcross(M* psPosData, M* psNewData);
	M*		InsertOnAcross(M* psPos);
	M*		InsertOnAcross(M* psPos, M* psNewData);

	void	Detach(M* psNodeData);
	void	Detach(STNode* psNodeHeader, bool bDetachChildren = false);
	M*		AllocateDetached(void);
	void	FreeDetached(M* psNodeData);
	void	DetachTree(CTreeTemplate<M>* pcDestTree, M* psNodeData);

	bool	RemoveLeaf(M* psNodeData);
	size	RemoveBranch(M* psNodeData);
	bool	Remove(M* psNodeData);

	bool	WriteTreeTemplate(CFileWriter* pcFileWriter);
	bool	ReadTreeTemplate(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool	WriteTreeObject(CFileWriter* pcFileWriter);
	bool	ReadTreeObject(CFileReader* pcFileReader, size* puiNumElements);

protected:
	void	RecursiveFreeNodes(STNode* psNode);
	bool	RecursiveAddNodeForCreate(CTreeTemplate<M>* pcTreeSource, M* pvData1Source, M* pvData2Dest);
	STNode*	PrivateFindLeftChild(STNode* psNodeHeader);
	bool	PrivateRemove(STNode* psNodeHeader);
	bool	CanInsertOnPath(size* auiPos, size uiLevel);
	bool	ReadNodes(CFileReader* pcFileReader, size uiNumElements);

public:
	size		CountElements(void);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::Init(void)
{
	Init(&gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::Init(CMallocator* pcMalloc)
{
	CMalloc::Init(pcMalloc);
	mpsRoot = NULL;
	miNumElements = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::Copy(CTreeTemplate<M>* pcTreeSrc)
{
	return InitTreeFromNode(pcTreeSrc, pcTreeSrc->GetRoot());
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::TraversePath(size* auiPos, size uiLevel)
{
	STNode*	psNode;
	size	iNumAcross;
	size	i;
	size	j;

	psNode = mpsRoot;
	for (i = 0; i < uiLevel; i++)
	{
		iNumAcross = auiPos[i];
		psNode = psNode->psUp;
		for (j = 0; j < iNumAcross; j++)
		{
			psNode = psNode->psAcross;
		}
	}
	return HeaderGetData<STNode, M>(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertRoot()
{
	M*	psNode;

	psNode = InsertOnPath(NULL, 0);
	return psNode;
}


template<class M>
void CTreeTemplate<M>::InsertRoot(M* psData)
{
	M*	psNode;

	psNode = InsertRoot();
	if (psNode)
	{
		memcpy(psNode, psData, sizeof(M));
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::InsertDetachedOnRightOfChildren(M* psParent, M* psChild)
{
	STNode*		temp;
	STNode*		psPos;
	STNode*		psNode;

	psPos = DataGetHeader<STNode, M>(psParent);
	psNode = DataGetHeader<STNode, M>(psChild);
	temp = psPos;
	if (psPos->psUp != NULL)
	{
		psPos = psPos->psUp;
		while (psPos->psAcross != NULL)
		{
			psPos = psPos->psAcross;
		}
		psPos->psAcross = psNode;
	}
	else
	{
		psPos->psUp = psNode;
	}
	psNode->psUp = NULL;
	psNode->psAcross = NULL;
	psNode->psDown = temp;
	miNumElements++;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertOnRightOfChildren(M* psParent)
{
	M*	psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedOnRightOfChildren(psParent, psNode);
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertOnRightOfChildren(M* psParent, M* psData)
{
	M*	psNode;

	psNode = InsertOnRightOfChildren(psParent);
	if (psNode)
	{
		memcpy(psNode, psData, sizeof(M));
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::InsertDetachedOnLeftOfChildren(M* psParent, M* psChild)
{
	STNode*		temp;
	STNode*		psPos;
	STNode*		psNode;

	psPos = DataGetHeader<STNode, M>(psParent);
	psNode = DataGetHeader<STNode, M>(psChild);
	if (psPos->psUp != NULL)
	{
		temp = psPos;
		psPos = psPos->psUp;
		temp->psUp = psNode;
		psNode->psUp = NULL;
		psNode->psAcross = psPos;
		psNode->psDown = temp;
	}
	else
	{
		psPos->psUp = psNode;
		psNode->psUp = NULL;
		psNode->psAcross = NULL;
		psNode->psDown = psPos;
	}
	miNumElements++;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertOnLeftOfChildren(M* psParent)
{
	M* psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedOnLeftOfChildren(psParent, psNode);
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertOnLeftOfChildren(M* psParent, M* psData)
{
	M*		psNode;

	psNode = InsertOnLeftOfChildren(psParent);
	if (psNode)
	{
		memcpy(psNode, psData, sizeof(M));
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::InsertDetachedAtChildNum(M* psParent, size iChildNum, M* psChild)
{
	STNode*		psPos;
	STNode*		temp;
	STNode*		psDown;
	STNode*		psNode;
	size		uiCount;

	psPos = DataGetHeader<STNode, M>(psParent);
	psNode = DataGetHeader<STNode, M>(psChild);
	if (psPos->psUp != NULL)
	{

		temp = NULL;

		if (iChildNum == 0)
		{
			InsertDetachedOnLeftOfChildren(HeaderGetData<STNode, M>(psPos), HeaderGetData<STNode, M>(psNode));
			return;
		}
		psDown = psPos;
		psPos = psPos->psUp;
		uiCount = 0;
		while (iChildNum != uiCount)
		{
			temp = psPos;
			psPos = psPos->psAcross;
			uiCount++;
		}
		temp->psAcross = psNode;
		psNode->psUp = NULL;
		psNode->psAcross = psPos;
		psNode->psDown = psDown;
	}
	else
	{
		psPos->psUp = psNode;
		psNode->psUp = NULL;
		psNode->psAcross = NULL;
		psNode->psDown = psPos;
	}
	miNumElements++;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertAtChildNum(M* psParent, size iChildNum)
{
	M*	psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedAtChildNum(psParent, iChildNum, psNode);
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::InsertAtChildNum(M* psParent, size iChildNum, M* psData)
{
	M*	psNode;

	psNode = InsertAtChildNum(psParent, iChildNum);
	if (psNode)
	{
		memcpy(psNode, psData, sizeof(M));
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::InsertDetachedOnPath(size* auiPos, size uiLevel, M* psData)
{
	STNode*		psNode;
	M*			psThing;

	if (uiLevel == 0)
	{
		//Setup the root psNode
		psNode = DataGetHeader<STNode, M>(psData);
		mpsRoot = psNode;
		psNode->psAcross = NULL;
		psNode->psUp = NULL;
		psNode->psDown = NULL;
		miNumElements++;
	}
	else
	{
		psThing = TraversePath(auiPos, uiLevel - 1);
		InsertDetachedAtChildNum(psThing, auiPos[uiLevel - 1], psData);
	}
}

template<class M>
void CTreeTemplate<M>::InsertDetachedOnPath(size* auiPos, size uiLevel, M* psData, size* aiOldPos, size uiOldLevel, M* psOldData)
{
	//If we're the root node or the new path is not exactly one right of the old path.
	if ((uiLevel == 0) || (uiOldLevel != uiLevel) || (auiPos[uiLevel - 1] != aiOldPos[uiLevel - 1] + 1))
	{
		//Then just call the general method.
		InsertDetachedOnPath(auiPos, uiLevel, psData);
	}
	else
	{
		InsertDetachedOnAcross(psOldData, psData);
	}
}


template<class M>
M* CTreeTemplate<M>::InsertOnPath(size* auiPos, size uiLevel, size* aiOldPos, size uiOldLevel, M* psOldData)
{
	M*	psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedOnPath(auiPos, uiLevel, psNode, aiOldPos, uiOldLevel, psOldData);
	}
	return psNode;
}


//Whether the tree has a place for a new node there: none yet for the root's, or its parent and the children before it.
template<class M>
bool CTreeTemplate<M>::CanInsertOnPath(size* auiPos, size uiLevel)
{
	STNode*	psNode;
	size	i;
	size	j;

	if (uiLevel == 0)
	{
		return mpsRoot == NULL;
	}

	psNode = mpsRoot;
	for (i = 0; (i < uiLevel - 1) && (psNode != NULL); i++)
	{
		psNode = psNode->psUp;
		for (j = 0; (j < auiPos[i]) && (psNode != NULL); j++)
		{
			psNode = psNode->psAcross;
		}
	}
	if (psNode == NULL)
	{
		return false;
	}

	psNode = psNode->psUp;
	for (j = 0; (j < auiPos[uiLevel - 1]) && (psNode != NULL); j++)
	{
		psNode = psNode->psAcross;
	}
	return j == auiPos[uiLevel - 1];
}

template<class M>
M* CTreeTemplate<M>::InsertOnPath(size* auiPos, size uiLevel)
{
	M*	psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedOnPath(auiPos, uiLevel, psNode);
	}
	return psNode;
}


template<class M>
M* CTreeTemplate<M>::InsertOnPath(size* puiPos, size uiLevel, M* psData)
{
	M*	psNode;

	psNode = InsertOnPath(puiPos, uiLevel);
	if (psNode)
	{
		memcpy(psNode, psData, sizeof(M));
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::StartTraversal(void)
{
	miLevel = 0;
	return HeaderGetData<STNode, M>(mpsRoot);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::TraverseFrom(M* psCurrent)
{
	return TraverseSubTreeFrom(mpsRoot, psCurrent);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::TraverseSubTreeFrom(M* psSubRoot, M* psCurrent)
{
	STNode*	psSubrRootHeader;

	psSubrRootHeader = DataGetHeader<STNode, M>(psSubRoot);
	return TraverseSubTreeFrom(psSubrRootHeader, psCurrent);
}


template<class M>
M* CTreeTemplate<M>::TraverseSubTreeFrom(STNode* psSubRoot, M* psCurrent)
{
	STNode*		psNode;

	psNode = DataGetHeader<STNode, M>(psCurrent);
	if (psNode->psUp != NULL)
	{
		psNode = psNode->psUp;
		miLevel++;
	}
	else
	{
		if (psNode == psSubRoot)
		{
			//Its siblings, and its parent's, aren't in its branch.
			return NULL;
		}
		while (psNode->psAcross == NULL)
		{
			psNode = psNode->psDown;
			miLevel--;
			if ((psNode == psSubRoot) || (psNode == NULL))
			{
				return NULL;
			}
		}
		psNode = psNode->psAcross;
	}
	return HeaderGetData<STNode, M>(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::Kill()
{
	RecursiveFreeNodes(mpsRoot);
	mpsRoot = NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::RecursiveFreeNodes(STNode *psNode)
{
	STNode*		psTemp;

	while (psNode != NULL)
	{
		RecursiveFreeNodes(psNode->psUp);
		psTemp = psNode->psAcross;
		Free(psNode);
		miNumElements--;
		psNode = psTemp;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::GetNumChildren(M *psParent)
{
	size	iNumChildren;
	STNode*	psPos;

	psPos = DataGetHeader<STNode, M>(psParent);
	iNumChildren = 0;
	if (psPos->psUp != NULL)
	{
		iNumChildren++;
		psPos = psPos->psUp;
		while (psPos->psAcross != NULL)
		{
			iNumChildren++;
			psPos = psPos->psAcross;
		}
	}
	return iNumChildren;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::GetRoot(void) const
{
	return HeaderGetData<STNode, M>(mpsRoot);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::GetChildNum(M* psParent, size iChildNum)
{
	size		i;
	STNode*		psPos;

	psPos = DataGetHeader<STNode, M>(psParent);
	psPos = psPos->psUp;  //First child
	if (psPos == NULL)
	{
		return NULL;
	}

	for	(i = 0; i < iChildNum; i++)
	{
		psPos = psPos->psAcross;
		if (psPos == NULL)
		{
			return NULL;
		}
	}
	return HeaderGetData<STNode, M>(psPos);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::NumElements(void) const
{
	return miNumElements;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::GetDown(M* psPos)
{
	STNode*	psNode;

	psNode = DataGetHeader<STNode, M>(psPos);
	return HeaderGetData<STNode, M>(psNode->psDown);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::GetUp(M* psPos)
{
	STNode*	psNode;

	psNode = DataGetHeader<STNode, M>(psPos);
	return HeaderGetData<STNode, M>(psNode->psUp);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::GetRight(M* psPos)
{
	STNode*	psNode;

	psNode = DataGetHeader<STNode, M>(psPos);
	return HeaderGetData<STNode, M>(psNode->psAcross);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::GetNodeDepth(M* psNode)
{
	size		i;
	STNode*		psPos;

	psPos = DataGetHeader<STNode, M>(psNode);
	i = 0;
	while (psPos != mpsRoot)
	{
		i++;
		psPos = psPos->psDown;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::GetChildNum(M* psChild)
{
	STNode*		psNode;
	size		iChildNum;
	STNode*		psPos;

	psPos = DataGetHeader<STNode, M>(psChild);

	//Copy the psPosition of psPos.
	psNode = psPos;

	//Make sure we're not on the root psNode.
	if (psNode != mpsRoot)
	{
		iChildNum = 0;

		//Get the first child in this set of children.
		psNode = psNode->psDown;
		psNode = psNode->psUp;

		while (psNode != psPos)
		{
			iChildNum++;

			psNode = psNode->psAcross;
		}
		return iChildNum;
	}
	else
	{
		//The can only ever be one root 'child'.
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::GetPathTo(size* auiPath, M* psData)
{
	size		iDistFromRoot;
	size		i;
	STNode*		psPos;

	iDistFromRoot = GetNodeDepth(psData);
	psPos = DataGetHeader<STNode, M>(psData);

	if (iDistFromRoot != 0)
	{
		i = iDistFromRoot;
		do
		{
			i--;
			auiPath[i] = GetChildNum(HeaderGetData<STNode, M>(psPos));
			psPos = psPos->psDown;
		}
		while (i != 0);
	}

	return iDistFromRoot;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
lsize CTreeTemplate<M>::ByteSize()
{
	return (lsize)(sizeof(M) + sizeof(STNode)) * miNumElements;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::Equals(CTreeTemplate<M>* pcTree)
{
	return Equals(pcTree, 0, sizeof(M));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::Equals(CTreeTemplate<M>* pcTree, size iKeyOffset, size iKeySize)
{
	M*		pvData1;
	M*		pvData2;
	size	iDepth1;
	size	iDepth2;
	size	iNum1;
	size	iNum2;

	if (pcTree->miNumElements == miNumElements)
	{
		pvData1 = StartTraversal();
		pvData2 = pcTree->StartTraversal();

		while ((pvData1 != NULL) && (pvData2 != NULL))
		{
			//Check the elements are the same.
			if (memcmp((M*)((ptr) pvData1 + (ptr) iKeyOffset), (M*)((ptr) pvData2 + (ptr) iKeyOffset), iKeySize) != 0)
			{
				return false;
			}

			//Check the topology of the trees are the same.
			iDepth1 = GetNodeDepth(pvData1);
			iDepth2 = pcTree->GetNodeDepth(pvData2);
			iNum1 = GetChildNum(pvData1);
			iNum2 = pcTree->GetChildNum(pvData2);
			if ((iDepth1 != iDepth2) || (iNum1 != iNum2))
			{
				return false;
			}

			pvData1 = TraverseFrom(pvData1);
			pvData2 = pcTree->TraverseFrom(pvData2);
		}

		if ((pvData1 == NULL) && (pvData2 == NULL))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::InitTreeFromNode(CTreeTemplate<M>* pcTreeSource, M* psNodeSource)
{
	M*			pvData1;
	M*			pvData2;
	STNode*		pNode;

	Init();
	pNode = DataGetHeader<STNode, M>(psNodeSource);
	if (pNode != NULL)
	{
		pvData1 = psNodeSource;
		pvData2 = InsertOnPath(NULL, 0);
		if ((pvData2 == NULL) || !RecursiveAddNodeForCreate(pcTreeSource, pvData1, pvData2))
		{
			Kill();
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::RecursiveAddNodeForCreate(CTreeTemplate* pcTreeSource, M* pvData1Source, M* pvData2Dest)
{
	size	iNumNodes;
	size	i;
	M*		pvChildData1;
	M*		pvChildData2;

	memcpy(pvData2Dest, pvData1Source, sizeof(M));

	iNumNodes = GetNumChildren(pvData1Source);

	for (i = 0; i < iNumNodes; i++)
	{
		pvChildData1 = pcTreeSource->GetChildNum(pvData1Source, i);
		pvChildData2 = InsertOnRightOfChildren(pvData2Dest);
		if ((pvChildData2 == NULL) || !RecursiveAddNodeForCreate(pcTreeSource, pvChildData1, pvChildData2))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::InsertDetachedOnUp(M* psPosData, M* psNewData)
{
	STNode*		psPos;
	STNode*		psNew;
	STNode*		psOld;

	psPos = DataGetHeader<STNode, M>(psPosData);
	psNew = DataGetHeader<STNode, M>(psNewData);

	psOld = psPos->psUp;

	psPos->psUp = psNew;
	psNew->psDown = psPos;
	psNew->psUp = psOld;
	while (psOld)
	{
		psOld->psDown = psNew;
		psOld = psOld->psAcross;
	}
	psNew->psAcross = NULL;
	miNumElements++;
}


template<class M>
M* CTreeTemplate<M>::InsertOnUp(M* psPos)
{
	M*	psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedOnUp(psPos, psNode);
	}
	return psNode;
}


template<class M>
M* CTreeTemplate<M>::InsertOnUp(M* psPos, M* psNewData)
{
	M*	psNode;

	psNode = InsertOnUp(psPos);
	if (psNode)
	{
		memcpy(psNode, psNewData, sizeof(M));
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::InsertDetachedOnAcross(M* psPosData, M* psNewData)
{
	STNode*		psPos;
	STNode*		psNew;
	STNode*		psOld;

	psPos = DataGetHeader<STNode, M>(psPosData);
	psNew = DataGetHeader<STNode, M>(psNewData);

	psOld = psPos->psAcross;

	psPos->psAcross = psNew;
	psNew->psDown = psPos->psDown;
	//noinspection CloneInconsistency: a node put across from another has its parent and no children of its own.
	psNew->psUp = NULL;
	psNew->psAcross = psOld;
	miNumElements++;
}


template<class M>
M* CTreeTemplate<M>::InsertOnAcross(M* psPos)
{
	M*	psNode;

	psNode = AllocateDetached();
	if (psNode)
	{
		InsertDetachedOnAcross(psPos, psNode);
	}
	return psNode;
}


template<class M>
M* CTreeTemplate<M>::InsertOnAcross(M* psPos, M* psNewData)
{
	M*	psNode;

	psNode = InsertOnAcross(psPos);
	if (psNode)
	{
		memcpy(psNode, psNewData, sizeof(M));
	}
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::FreeDetached(M* psNodeData)
{
	STNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<STNode, M>(psNodeData);
	if (psNodeHeader)
	{
		Free(psNodeHeader);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
M* CTreeTemplate<M>::AllocateDetached(void)
{
	STNode*		psNode;

	psNode = (STNode*)Malloc(sizeof(STNode) + sizeof(M));
	if (psNode == NULL)
	{
		return NULL;
	}
	return PostMalloc((M*)HeaderGetData<STNode, M>(psNode));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::Detach(STNode* psNodeHeader, bool bDetachChildren)
{
	STNode*		psNodeLeft;
	STNode*		psNodeUp;
	STNode*		psNodeRight;
	STNode*		psNodeDown;
	STNode*		psNode;

	if (psNodeHeader == mpsRoot)
	{
		//It is not possible to detach the root.
		return;
	}

	psNodeRight = psNodeHeader->psAcross;
	psNodeDown = psNodeHeader->psDown;
	psNodeLeft = PrivateFindLeftChild(psNodeHeader);
	psNodeUp = psNodeHeader->psUp;

	if (!bDetachChildren)
	{
		psNodeHeader->psUp = NULL;
	}
	psNodeHeader->psAcross = NULL;
	psNodeHeader->psDown = NULL;

	//If there were nodes upwards then they must be brought down and inserted where the detached node was.
	//If detach children is true then the upwards structure on the detached node must be maintained
	//(This means all children become detached from the tree).
	if ((psNodeUp) && (!bDetachChildren))
	{
		if (psNodeLeft)
		{
			psNodeLeft->psAcross = psNodeUp;
		}
		else
		{
			psNodeDown->psUp = psNodeUp;
		}
		psNode = psNodeUp;
		for (;;)
		{
			psNode->psDown = psNodeDown;
			if (psNode->psAcross)
			{
				psNode = psNode->psAcross;
			}
			else
			{
				break;
			}
		}
		psNode->psAcross = psNodeRight;
	}
	else
	{
		if (psNodeLeft)
		{
			psNodeLeft->psAcross = psNodeRight;
		}
		else
		{
			psNodeDown->psUp = psNodeRight;
		}
	}
	miNumElements--;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::Detach(M* psNodeData)
{
	STNode*		psNodeHeader;

	if (psNodeData)
	{
		psNodeHeader = DataGetHeader<STNode, M>(psNodeData);
		Detach(psNodeHeader);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::RemoveLeaf(M* psNodeData)
{
	STNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<STNode, M>(psNodeData);
	if ((psNodeData == NULL) || (psNodeHeader->psUp))
	{
		//This wasn't a leaf so we can't detach it.
		return false;
	}
	if (psNodeHeader == mpsRoot)
	{
		mpsRoot = NULL;
		miNumElements = 0;
	}
	else
	{
		Detach(psNodeHeader);
	}
	Free(psNodeHeader);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::RemoveBranch(M* psNodeData)
{
	CTreeTemplate<M>	cTree;
	size				iNum;

	if (psNodeData == NULL)
	{
		return 0;
	}
	if (!RemoveLeaf(psNodeData))
	{
		cTree.Init(mpcMalloc);
		DetachTree(&cTree, psNodeData);
		iNum = cTree.NumElements();
		cTree.Kill();
		return iNum;
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::Remove(M* psNodeData)
{
	STNode*		psNodeHeader;

	if (psNodeData == NULL)
	{
		return false;
	}

	psNodeHeader = DataGetHeader<STNode, M>(psNodeData);
	if (!PrivateRemove(psNodeHeader))
	{
		return false;
	}
	Free(psNodeHeader);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes a node out of the tree for Remove, which frees it.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::PrivateRemove(STNode* psNodeHeader)
{
	if (psNodeHeader != mpsRoot)
	{
		Detach(psNodeHeader);
		return true;
	}

	if (psNodeHeader->psUp && psNodeHeader->psUp->psAcross)
	{
		//A tree has one root: its children can't all take its place.
		return false;
	}
	mpsRoot = psNodeHeader->psUp;
	if (mpsRoot)
	{
		mpsRoot->psDown = NULL;
	}
	miNumElements--;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CTreeTemplate<M>::DetachTree(CTreeTemplate<M>* pcDestTree, M* psNodeData)
{
	STNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<STNode, M>(psNodeData);
	if (psNodeHeader == mpsRoot)
	{
		//The whole tree moves.
		mpsRoot = NULL;
	}
	else
	{
		Detach(psNodeHeader, true);
		miNumElements++;
	}

	//Initialise the destination tree.
	pcDestTree->mpsRoot = psNodeHeader;
	pcDestTree->miNumElements = pcDestTree->CountElements();
	pcDestTree->miLevel = 0;

	miNumElements -= pcDestTree->miNumElements;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
size CTreeTemplate<M>::CountElements()
{
	M*		pcNode;
	size	uiNumElements;

	pcNode = StartTraversal();
	uiNumElements = 0;
	while (pcNode)
	{
		uiNumElements ++;
		pcNode = TraverseFrom(pcNode);
	}
	return uiNumElements;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
STNode* CTreeTemplate<M>::PrivateFindLeftChild(STNode* psNodeHeader)
{
	STNode*		psNodeLeft;

	if (psNodeHeader == mpsRoot)
	{
		return NULL;
	}
	psNodeLeft = psNodeHeader->psDown->psUp;
	if (psNodeHeader == psNodeLeft)
	{
		return NULL;
	}
	while (psNodeLeft->psAcross != psNodeHeader)
	{
		psNodeLeft = psNodeLeft->psAcross;
	}
	return psNodeLeft;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::WriteTreeTemplate(CFileWriter* pcFileWriter)
{
	M*		pvData;
	size	iElementSize;
	size	uiPathSize;
	size	auiPath[MAX_TREE_DEPTH];
	bool	bResult;

	bResult = WriteMallocator(pcFileWriter, mpcMalloc);
	if (!bResult)
	{
		return false;
	}

	iElementSize = sizeof(M);
	if (!pcFileWriter->WriteSize(iElementSize))
	{
		return false;
	}

	if (!WriteTreeObject(pcFileWriter))
	{
		return false;
	}

	if (NumElements() != 0)
	{
		pvData = StartTraversal();
		while (pvData != NULL)
		{
			if (GetNodeDepth(pvData) >= MAX_TREE_DEPTH)
			{
				return false;
			}
			uiPathSize = GetPathTo(auiPath, pvData);
			if (!pcFileWriter->WriteSize(uiPathSize))
			{
				return false;
			}

			if (uiPathSize != 0)
			{
				if (!pcFileWriter->WriteSizes(auiPath, uiPathSize))
				{
					return false;
				}
			}
			if (!pcFileWriter->WriteData(pvData, sizeof(M)))
			{
				return false;
			}

			pvData = TraverseFrom(pvData);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::ReadTreeTemplate(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	size			iElementSize;
	size			uiNumElements;
	CMallocator*	pcMalloc;

	pcMalloc = ReadMallocator(pcFileReader, pcMallocLife);
	if (pcMalloc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	Init(pcMalloc);
	if (!pcFileReader->ReadSize(&iElementSize) || (iElementSize != sizeof(M)) || !ReadTreeObject(pcFileReader, &uiNumElements))
	{
		return MallocLifeFailed(pcMallocLife);
	}

	//A tree that can't be read holds nothing: its caller, which mustn't Init it, can't know to Kill it.
	if (!ReadNodes(pcFileReader, uiNumElements))
	{
		Kill();
		return MallocLifeFailed(pcMallocLife);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//Each node's path, and then its data.  The paths are the file's: one that is too long or has no place in the tree fails.
template<class M>
bool CTreeTemplate<M>::ReadNodes(CFileReader* pcFileReader, size uiNumElements)
{
	size	auiPath[2][MAX_TREE_DEPTH];
	size*	puiPath;
	size*	puiOldPath;
	size	uiPathSize;
	size	uiOldPathSize;
	size	i;
	bool	bNextAcross;
	M*		pvData;

	puiOldPath = auiPath[1];
	uiOldPathSize = 0;
	pvData = NULL;
	for (i = 0; i < uiNumElements; i++)
	{
		puiPath = auiPath[i % 2];
		if (!pcFileReader->ReadSize(&uiPathSize) || (uiPathSize >= MAX_TREE_DEPTH) || !pcFileReader->ReadSizes(puiPath, uiPathSize))
		{
			return false;
		}

		//One right of the node before, as most are, it goes after it without walking from the root.
		bNextAcross = (uiPathSize != 0) && (uiPathSize == uiOldPathSize) &&
					  (puiPath[uiPathSize - 1] == puiOldPath[uiPathSize - 1] + 1) &&
					  (memcmp(puiPath, puiOldPath, (uiPathSize - 1) * sizeof(size)) == 0);
		if (bNextAcross)
		{
			pvData = InsertOnPath(puiPath, uiPathSize, puiOldPath, uiOldPathSize, pvData);
		}
		else
		{
			if (!CanInsertOnPath(puiPath, uiPathSize))
			{
				return false;
			}
			pvData = InsertOnPath(puiPath, uiPathSize);
		}
		if ((pvData == NULL) || !pcFileReader->ReadData(pvData, sizeof(M)))
		{
			return false;
		}

		puiOldPath = puiPath;
		uiOldPathSize = uiPathSize;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//The tree is written as a 32 bit build lays out the object (mpcMalloc, mpsRoot, miNumElements and miLevel) so the
//file is the same in 32 and 64 bit builds.  Only the number of elements is read back so the pointers and the level
//(which is only valid during a traversal) are written as zero.
template<class M>
bool CTreeTemplate<M>::WriteTreeObject(CFileWriter* pcFileWriter)
{
	return pcFileWriter->WriteInt32((uint32)0) &&
		   pcFileWriter->WriteInt32((uint32)0) &&
		   pcFileWriter->WriteSize(miNumElements) &&
		   pcFileWriter->WriteInt32((uint32)0);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CTreeTemplate<M>::ReadTreeObject(CFileReader* pcFileReader, size* puiNumElements)
{
	uint32	uiIgnored;

	return pcFileReader->ReadInt32(&uiIgnored) &&
		   pcFileReader->ReadInt32(&uiIgnored) &&
		   pcFileReader->ReadSize(puiNumElements) &&
		   pcFileReader->ReadInt32(&uiIgnored);
}


#endif // __TREE_TEMPLATE_H__

