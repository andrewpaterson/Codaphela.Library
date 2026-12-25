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
#include "TreeBlock.h"



//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertRoot(size uiDataSize)
{
	void*		psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnPath(NULL, 0, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertOnPath(size* auiPos, size uiLevel, size uiDataSize)
{
	void*		psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnPath(auiPos, uiLevel, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertOnPath(size* auiPos, size uiLevel, size uiDataSize, size* auiOldPos, size uiOldLevel, void* pvOldNode)
{
	void*		psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnPath(auiPos, uiLevel, psNode, auiOldPos, uiOldLevel, pvOldNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertOnRightOfChildren(void* pvParent, size uiDataSize)
{
	void*		psNode;

	//Allocate memory for the user data and the attached tree data
	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnRightOfChildren(pvParent, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertOnLeftOfChildren(void* pvParent, size uiDataSize)
{
	void* psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnLeftOfChildren(pvParent, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertAtChildNum(void* pvParent, size iChildNum, size uiDataSize)
{
	void*	psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedAtChildNum(pvParent, iChildNum, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertOnUp(void* pvPos, size uiDataSize)
{
	void*	psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnUp(pvPos, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::InsertOnAcross(void* pvPos, size uiDataSize)
{
	void*	psNode;

	psNode = AllocateDetached(uiDataSize);
	__CTreeBlock::InsertDetachedOnAcross(pvPos, psNode);
	return psNode;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTreeBlock::RecursiveFreeNodes(STNode *psNode)
{
	STNode*		psTemp;
	void*		pvData;
	STUNode*	psFree;

	while (psNode != NULL)
	{
		RecursiveFreeNodes(psNode->psUp);
		psTemp = psNode->psAcross;
		pvData = HeaderGetData<STNode, void>(psNode);
		psFree = DataGetHeader<STUNode, void>(pvData);
		__CTreeBlock::Free(psFree);
		miNumElements--;
		psNode = psTemp;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTreeBlock::Kill(void)
{
	RecursiveFreeNodes(mpsRoot);
	mpsRoot = NULL;
}



//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CTreeBlock::AllocateDetached(size uiDataSize)
{
	STUNode*	psNode;

	psNode = (STUNode*)Malloc(sizeof(STUNode) + uiDataSize);
	if (psNode == NULL)
	{
		return NULL;
	}
	psNode->iSize = uiDataSize;
	return HeaderGetData<STUNode, void>(psNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTreeBlock::FreeDetached(void* pvNodeData)
{
	STUNode*	psNodeHeader;

	psNodeHeader = DataGetHeader<STUNode, void>(pvNodeData);
	if (psNodeHeader)
	{
		__CTreeBlock::Free(psNodeHeader);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CTreeBlock::ByteSize(void)
{
	void*	pvNode;
	lsize	iSize;

	iSize = 0;
	pvNode = StartTraversal();
	while (pvNode)
	{
		iSize += (GetNodeSize(pvNode) + sizeof(STUNode));
		pvNode = TraverseFrom(pvNode);
	}
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size	CTreeBlock::GetNodeSize(void* pvData)
{
	STUNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<STUNode, void>(pvData);
	return psNodeHeader->iSize;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CTreeBlock::Detach(void* pvNodeData)
{
	STUNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<STUNode, void>(pvNodeData);
	__CTreeBlock::Detach(&psNodeHeader->sTNode);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTreeBlock::RemoveLeaf(void* pvNodeData)
{
	STUNode*		psNodeHeader;

	psNodeHeader = DataGetHeader<STUNode, void>(pvNodeData);
	if ((pvNodeData == NULL) || (psNodeHeader->sTNode.psUp))
	{
		//This wasn't a leaf so we can't detach it.
		return false;
	}
	if (&psNodeHeader->sTNode == mpsRoot)
	{
		mpsRoot = NULL;
		miNumElements = 0;
	}
	else
	{
		Detach(pvNodeData);
	}
	__CTreeBlock::Free(psNodeHeader);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CTreeBlock::RemoveBranch(void* pvNodeData)
{
	CTreeBlock			cTree;
	size				iNum;

	if (pvNodeData == NULL)
	{
		return 0;
	}
	if (!RemoveLeaf(pvNodeData))
	{
		cTree.Init(mpcMalloc);
		//Whilst __CTreeBlock::DetachTree reassigns the root it is not a problem that this is and STUNode and not an STNode.
		__CTreeBlock::DetachTree(&cTree, pvNodeData);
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
bool CTreeBlock::Remove(void* pvNodeData)
{
	STUNode*	psNodeHeader;

	if (pvNodeData == NULL)
	{
		return false;
	}

	psNodeHeader = DataGetHeader<STUNode, void>(pvNodeData);
	if (!PrivateRemove(&psNodeHeader->sTNode))
	{
		return false;
	}
	__CTreeBlock::Free(psNodeHeader);
	return true;
}




//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CTreeBlock::WriteTreeUnknown(CFileWriter* pcFileWriter)
{
	void*				pvData;
	size				iPathSize;
	size				aiPath[MAX_TREE_DEPTH];
	size				iSize;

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
			iPathSize = GetPathTo(aiPath, pvData);
			iSize = GetNodeSize(pvData);
			if (!pcFileWriter->WriteSize(iSize))
			{
				return false;
			}
			if (!pcFileWriter->WriteSize(iPathSize))
			{
				return false;
			}
			if (!pcFileWriter->WriteSizes(aiPath, iPathSize))
			{
				return false;
			}
			if (!pcFileWriter->WriteData(pvData, iSize))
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
bool CTreeBlock::ReadTreeUnknown(CFileReader* pcFileReader)
{
	void*				pvData;
	size				i;
	size				iPathSize;
	size				aiPath[MAX_TREE_DEPTH];
	size				iNumElements;
	size				iSize;

	if (!ReadTreeObject(pcFileReader, &iNumElements))
	{
		return false;
	}

	Init();

	for (i = 0; i < iNumElements; i++)
	{
		//The sizes and the path are the file's: the node's size mustn't wrap round, and the path must have a place.
		if (!pcFileReader->ReadSize(&iSize) || (iSize > MAX_SIZE - sizeof(STUNode)) ||
			!pcFileReader->ReadSize(&iPathSize) || (iPathSize >= MAX_TREE_DEPTH) ||
			!pcFileReader->ReadSizes(aiPath, iPathSize) || !CanInsertOnPath(aiPath, iPathSize))
		{
			Kill();
			return false;
		}
		pvData = AllocateDetached(iSize);
		if (pvData == NULL)
		{
			Kill();
			return false;
		}
		InsertDetachedOnPath(aiPath, iPathSize, pvData);
		if (!pcFileReader->ReadData(pvData, iSize))
		{
			Kill();
			return false;
		}
	}
	return true;
}
