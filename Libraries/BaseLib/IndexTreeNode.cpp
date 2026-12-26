#include "IndexTree.h"
#include "IntegerHelper.h"
#include "PointerRemapper.h"
#include "IndexTreeDataNode.h"
#include "IndexTreeDataOrderer.h"
#include "IndexTreeNode.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::Init(CIndexTree* pcIndexTree, CIndexTreeNode* pcParent, size uiFirstIndex, size uiLastIndex, size uiDataSize, uint8 uiClearValue, size uiIndexInParent)
{
	size	uiSize;

	muiMagic = INDEX_TREE_NODE_MAGIC;
	mpcIndexTree = pcIndexTree;
	muiFirstIndex = (uint8)uiFirstIndex;
	muiLastIndex = (uint8)uiLastIndex;
	muiFlags = 0;
	muiIndexInParent = (uint8)uiIndexInParent;
	mpcParent = pcParent;

	if (uiDataSize != 0)
	{
		SetData(true);
		GetNodeData()->Init(uiDataSize);
	}
	uiSize = (uiLastIndex - uiFirstIndex + 1) * SizeofNodePtr();
	memset(GetNodesMemory(), (int)uiClearValue, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::Init(CIndexTree* pcIndexTree, CIndexTreeNode* pcParent, size uiIndexInParent)
{
	muiMagic = INDEX_TREE_NODE_MAGIC;
	mpcIndexTree = pcIndexTree;
	mpcParent = pcParent;
	muiFirstIndex = 0;
	muiLastIndex = 0;
	muiFlags = 0;
	muiIndexInParent = (uint8)uiIndexInParent;
	SetNodesEmpty(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::GetDataSize(void) const
{
	if (!HasData())
	{
		return 0;
	}
	else
	{
		return GetNodeData()->GetDataSize();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexTreeNode::GetDataPtr(void) const
{
	if (!HasData())
	{
		return NULL;
	}
	else
	{
		return RemapSinglePointer(this, mpcIndexTree->SizeofDataNode());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeDataNode* CIndexTreeNode::GetNodeData(void) const
{
	if (!HasData())
	{
		return NULL;
	}
	else
	{
		return (CIndexTreeDataNode*)RemapSinglePointer(this, mpcIndexTree->SizeofNode());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::SizeofNode(void)
{
	if (HasData())
	{
		return mpcIndexTree->SizeofDataNode();
	}
	else
	{
		return mpcIndexTree->SizeofNode();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::SizeofNodeAndData(void)
{
	if (HasData())
	{
		return mpcIndexTree->SizeofDataNode() + GetNodeData()->GetDataSize();
	}
	else
	{
		return mpcIndexTree->SizeofNode();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::SizeofNodePtr(void) const
{
	return mpcIndexTree->SizeofNodePtr();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexTreeNode::GetNodesMemory(void)
{
	if (HasNodes())
	{
		return RemapSinglePointer(this, SizeofNodeAndData());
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
CIndexTreeNode* CIndexTreeNode::GetParent(void) const
{
	return mpcParent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::GetIndexInParent(void) const
{
	return muiIndexInParent;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::GetFlags(void) const
{
	return muiFlags;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTree* CIndexTreeNode::GetIndexTree(void) const
{
	return mpcIndexTree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::CalculateRequiredNodeSizeForIndex(size uiIndex)
{
	size	uiSize;
	size	iRequiredIndices;

	if (HasNodes())
	{
		iRequiredIndices = GetAdditionalIndexes(uiIndex);
		uiSize = SizeofNodeAndData() + iRequiredIndices * SizeofNodePtr();
		return uiSize;
	}
	else
	{
		uiSize = mpcIndexTree->CalculateNodeSize(1, GetDataSize());
		return uiSize;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::CalculateRequiredNodeSizeForData(size uiDataSize)
{
	size	uiSize;
	size	iExistingIndices;

	iExistingIndices = NumIndexes();
	uiSize = mpcIndexTree->CalculateNodeSize(iExistingIndices, uiDataSize);

	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::CalculateRequiredNodeSizeForCurrent(void)
{
	size	uiSize;
	size	iExistingIndices;

	iExistingIndices = NumIndexes();
	uiSize = mpcIndexTree->CalculateNodeSize(iExistingIndices, GetDataSize());

	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::Contain(size uiIndex, uint8 uiClearValue)
{
	//Contain assumes that the memory this node resides in has already been sized large enough.
	if (!HasNodes())
	{
		SetNodesEmpty(false);
		ClearOnlyNode(uiIndex, uiClearValue);
		return;
	}

	if (uiIndex < muiFirstIndex)
	{
		MoveNodesRight(uiIndex, uiClearValue);
	}
	else if (uiIndex > muiLastIndex)
	{
		ClearLastNodes(uiIndex, uiClearValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::ClearOnlyNode(size uiIndex, uint8 uiClearValue)
{
	size	uiSize;
	void*	pvNodes;

	pvNodes = GetNodesMemory();
	muiFirstIndex = (uint8)uiIndex;
	muiLastIndex = (uint8)uiIndex;
	uiSize = SizeofNodePtr();
	memset(pvNodes, (int)uiClearValue, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::MoveNodesLeft(size uiNextFirstIndex)
{
	size	uiSize;
	void*	pvSource;
	void*	pvNodes;
	size	iNewNumIndexes;

	pvNodes = GetNodesMemory();

	iNewNumIndexes = NumIndexes(uiNextFirstIndex, muiLastIndex);
	uiSize = (uiNextFirstIndex - muiFirstIndex) * SizeofNodePtr();
	pvSource = (CIndexTreeNode**)RemapSinglePointer(pvNodes, uiSize);
	memmove(pvNodes, pvSource, (size)(iNewNumIndexes * SizeofNodePtr()));
	muiFirstIndex = (uint8)uiNextFirstIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::MoveNodesRight(size uiNewFirstIndex, uint8 uiClearValue)
{
	size		uiSize;
	void*		pvNodes;
	void*		pvDest;
	size		uiOldNumIndexes;

	pvNodes = GetNodesMemory();
	uiOldNumIndexes = NumIndexes();

	uiSize = (muiFirstIndex - uiNewFirstIndex) * SizeofNodePtr();
	pvDest = (CIndexTreeNode**)RemapSinglePointer(pvNodes, uiSize);
	memmove(pvDest, pvNodes, (size)(uiOldNumIndexes * SizeofNodePtr()));
	memset(pvNodes, (int)uiClearValue, uiSize);
	muiFirstIndex = (uint8)uiNewFirstIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::ClearLastNodes(size uiNewLastIndex, uint8 uiClearValue)
{
	size		uiOldNumIndexes;
	void*		pvDest;
	size		uiSize;
	void*		pvNodes;

	pvNodes = GetNodesMemory();
	uiOldNumIndexes = NumIndexes();

	uiSize = (uiNewLastIndex - muiLastIndex) * SizeofNodePtr();
	pvDest = (CIndexTreeNode**)RemapSinglePointer(pvNodes, (size)(uiOldNumIndexes * SizeofNodePtr()));
	memset(pvDest, (int)uiClearValue, uiSize);
	muiLastIndex = (uint8)uiNewLastIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::NumIndexes(void) const
{
	if (!HasNodes())
	{
		return 0;
	}
	return NumIndexes(muiFirstIndex, muiLastIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::NumIndexes(size uiFirstIndex, size uiLastIndex)
{
	return (uiLastIndex - uiFirstIndex) + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::GetAdditionalIndexes(size uiIndex)
{
	size	uiFirstIndex;
	size	uiLastIndex;

	if (uiIndex < muiFirstIndex)
	{
		uiFirstIndex = uiIndex;
		uiLastIndex = muiLastIndex;
	}
	else if (uiIndex > muiLastIndex)
	{
		uiFirstIndex = muiFirstIndex;
		uiLastIndex = uiIndex;
	}
	else
	{
		uiFirstIndex = muiFirstIndex;
		uiLastIndex = muiLastIndex;
	}

	return (uiLastIndex - uiFirstIndex + 1);   //+1 because uiLast is inclusive.  -1 because CIndexTreeNodeMemory already includes 1.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::IsEmpty(void) const
{
	if (HasData())
	{
		return false;
	}

	return !HasNodes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::IsDirty(void) const
{
	return FixBool(muiFlags & INDEX_TREE_NODE_FLAG_DIRTY_NODE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::IsPathDirty(void) const
{
	return FixBool(muiFlags & INDEX_TREE_NODE_FLAG_DIRTY_PATH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::IsDeleted(void) const
{
	return FixBool(muiFlags & INDEX_TREE_NODE_FLAG_DELETED_NODE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::IsPathDeleted(void) const
{
	return FixBool(muiFlags & INDEX_TREE_NODE_FLAG_DELETED_PATH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::IsMagic(void) const
{
	return muiMagic == INDEX_TREE_NODE_MAGIC;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::HasFlags(size uiFlags)
{
	//True if any flag matches (including all flags matching).
	return (muiFlags & uiFlags) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::ClearFlags(size uiFlags)
{
	SetFlagByte(&muiFlags, (uint8)uiFlags, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::GetFirstIndex(void) const
{
	return muiFirstIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::GetLastIndex(void) const
{
	return muiLastIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::HasNodes(void) const
{
	return !FixBool(muiFlags & INDEX_TREE_NODE_FLAG_NODES_EMPTY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::HasData(void) const
{
	return FixBool(muiFlags & INDEX_TREE_NODE_FLAG_DATA);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::SetData(bool bHasData)
{
	return SetFlagByte(&muiFlags, INDEX_TREE_NODE_FLAG_DATA, bHasData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeNode::NumAllocatedNodes(void) const
{
	return NumIndexes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeNode::ContainsIndex(size uiIndex)
{
	if (!HasNodes())
	{
		return false;
	}

	if ((uiIndex >= muiFirstIndex) && (uiIndex <= muiLastIndex))
	{
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::SetDirtyNode(bool bDirty)
{
	SetFlagByte(&muiFlags, INDEX_TREE_NODE_FLAG_DIRTY_NODE, bDirty);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::SetDeletedNode(bool bDeleted)
{
	SetFlagByte(&muiFlags, INDEX_TREE_NODE_FLAG_DELETED_NODE, bDeleted);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::SetDirtyPath(bool bDirty)
{
	SetFlagByte(&muiFlags, INDEX_TREE_NODE_FLAG_DIRTY_PATH, bDirty);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::SetDeletedPath(bool bDeleted)
{
	SetFlagByte(&muiFlags, INDEX_TREE_NODE_FLAG_DELETED_PATH, bDeleted);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::SetData(const void* pvData, size uiDataSize)
{
	if (GetDataSize() != uiDataSize)
	{
		ChangeDataSize(uiDataSize);
	}

	if (uiDataSize > 0)
	{
		if (pvData)
		{
			IndexTreeCopyData(GetDataPtr(), pvData, uiDataSize);
		}
		else
		{
			memset(GetDataPtr(), 0, uiDataSize);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::ChangeDataSize(size uiSize)
{
	size				tIndexSize;
	void*				apcChildren;
	int					iDataSizeDiff;
	void*				apcMovedChildren;
	bool				bHasData;
	size				iOldDataSize;

	bHasData = HasData();
	iOldDataSize = GetDataSize();
	if (uiSize != 0)
	{
		if (bHasData)
		{
			//Had data and will have data.
			if (HasNodes())
			{
				tIndexSize = (muiLastIndex - muiFirstIndex + 1) * SizeofNodePtr();
				iDataSizeDiff = (int)uiSize - (int)iOldDataSize;

				apcChildren = GetNodesMemory();
				apcMovedChildren = RemapSinglePointer(apcChildren, iDataSizeDiff);
				memmove(apcMovedChildren, apcChildren, tIndexSize);
			}
			GetNodeData()->SetDataSize(uiSize);
		}
		else
		{
			//Had NO data and will have data.
			if (HasNodes())
			{
				tIndexSize = (muiLastIndex - muiFirstIndex + 1) * SizeofNodePtr();
				iDataSizeDiff = (int)uiSize + (int)(mpcIndexTree->SizeofDataNode() - mpcIndexTree->SizeofNode());

				apcChildren = GetNodesMemory();
				apcMovedChildren = RemapSinglePointer(apcChildren, iDataSizeDiff);
				memmove(apcMovedChildren, apcChildren, tIndexSize);
			}
			SetData(true);
			GetNodeData()->Init(uiSize);
		}
	}
	else // uiSize == 0
	{
		if (bHasData)
		{
			//Had data and will NOT have data.
			apcChildren = GetNodesMemory();
			GetNodeData()->Kill();
			if (HasNodes())
			{
				tIndexSize = (muiLastIndex - muiFirstIndex + 1) * SizeofNodePtr();
				iDataSizeDiff = -(int)((iOldDataSize + (mpcIndexTree->SizeofDataNode() - mpcIndexTree->SizeofNode())));

				apcMovedChildren = RemapSinglePointer(apcChildren, iDataSizeDiff);
				memmove(apcMovedChildren, apcChildren, tIndexSize);
			}
			SetData(false);
		}
		else
		{
			//Had NO data and will NOT have data.
		}
	}

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::Print(CChars* psz, bool bHex)
{
	if (IsEmpty())
	{
		psz->Append("Empty");
	}
	else
	{
		if (!bHex)
		{
			psz->Append((uint16)GetFirstIndex());
			psz->Append(":");
			psz->Append((uint16)GetLastIndex());
		}
		else
		{
			psz->Append((int32)GetFirstIndex(), (uint16)16);
			psz->Append(":");
			psz->Append((int32)GetLastIndex(), (uint16)16);
		}
	}

	if (GetDataSize() > 0)
	{
		psz->Append(" (");
		psz->Append((uint16)GetDataSize());
		psz->Append(")");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CIndexTreeNode::GetFlagsString(CChars* psz)
{
	bool	bAppendComma;

	bAppendComma = psz->AppendFlag(muiFlags, INDEX_TREE_NODE_FLAG_DIRTY_NODE, "DIRTY_NODE");
	bAppendComma |= psz->AppendFlag(muiFlags, INDEX_TREE_NODE_FLAG_DIRTY_PATH, "DIRTY_PATH", bAppendComma);
	bAppendComma |= psz->AppendFlag(muiFlags, INDEX_TREE_NODE_FLAG_DELETED_NODE, "DELETED_NODE", bAppendComma);
	bAppendComma |= psz->AppendFlag(muiFlags, INDEX_TREE_NODE_FLAG_DELETED_PATH, "DELETED_PATH", bAppendComma);
	bAppendComma |= psz->AppendFlag(muiFlags, INDEX_TREE_NODE_FLAG_DATA, "HAS_DATA", bAppendComma);
	bAppendComma |= psz->AppendFlag(muiFlags, INDEX_TREE_NODE_FLAG_NODES_EMPTY, "NODES_EMPTY", bAppendComma);
	return psz->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// What a printed tree says after a node: its flags in round brackets and its size in bytes in square ones.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::PrintFlagsAndSize(CChars* psz, bool bShowFlags, bool bShowSize)
{
	if (bShowFlags)
	{
		psz->Append(" (");
		GetFlagsString(psz);
		psz->Append(")");
	}
	if (bShowSize)
	{
		psz->Append(" [");
		psz->Append(CalculateRequiredNodeSizeForCurrent());
		psz->Append("]");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// This node has been reallocated from pcOldNode: pcDataOrderer's list is pointed
// at it.  pcOldNode has been freed, so only its address is used.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::RemapDataLinks(CIndexTreeNode* pcOldNode, CIndexTreeDataOrderer* pcDataOrderer)
{
	CIndexTreeDataNode*		pcDataNode;
	CIndexTreeDataNode*		pcOldDataNode;

	pcDataNode = GetNodeData();
	if (pcDataNode)
	{
		pcOldDataNode = (CIndexTreeDataNode*)RemapSinglePointer(pcOldNode, (ptr)pcDataNode - (ptr)this);
		pcDataOrderer->RemapNode(pcOldDataNode, pcDataNode);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The node's line in a printed tree: its index in its parent, (X) if it has data and an arrow if it has nodes.
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeNode::PrintDescription(CChars* psz, size uiIndexFromParent) const
{
	char	szArrow[] = " -> ";
	bool	bHasChildren;
	bool	bHasObject;

	if (uiIndexFromParent == MAX_SIZE)
	{
		psz->Append("  root -> ");
	}
	else
	{
		if ((uiIndexFromParent >= 32) && (uiIndexFromParent <= 126))
		{
			psz->Append("  ");
			psz->Append((char)uiIndexFromParent);
		}
		else
		{
			if (uiIndexFromParent < 10)
			{
				psz->Append("  ");
			}
			else if (uiIndexFromParent < 100)
			{
				psz->Append(" ");
			}
			psz->Append(uiIndexFromParent);
		}

		bHasObject = HasData();
		if (bHasObject)
		{
			psz->Append("(X)");
		}
		else
		{
			psz->Append("   ");
		}

		bHasChildren = HasNodes();
		if (bHasChildren)
		{
			psz->Append(szArrow);
		}
	}
}

