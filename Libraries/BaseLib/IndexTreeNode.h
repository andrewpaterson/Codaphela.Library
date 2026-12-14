#ifndef __INDEX_TREE_NODE_H__
#define __INDEX_TREE_NODE_H__
#include <string.h>
#include "Define.h"
#include "DataTypes.h"
#include "Chars.h"
#include "Atomic.h"


class CIndexTreeDataNode;

//
//  Bytes 0     [muiFirstIndex ..... muiLastIndex]       255
//
//  mpcIndexTree, mpcParent, muiFirstIndex, muiLastIndex, muiDataSize, mbNodesEmpty, Object[muiDataSize], Nodes[muiLastIndex-muiFirstIndex+1]


#define	INDEX_TREE_NODE_FLAG_DIRTY_NODE		0x02
#define	INDEX_TREE_NODE_FLAG_NODES_EMPTY	0x04
#define	INDEX_TREE_NODE_FLAG_DELETED_NODE	0x08
#define	INDEX_TREE_NODE_FLAG_DELETED_PATH	0x10
#define	INDEX_TREE_NODE_FLAG_DIRTY_PATH		0x20
#define	INDEX_TREE_NODE_FLAG_DATA			0x40
//#define	INDEX_TREE_NODE_FLAG_ROOT_NODE		0x80

#define INDEX_TREE_NODE_TRANSIENT_FLAGS			((uint8)(INDEX_TREE_NODE_FLAG_DIRTY_PATH | INDEX_TREE_NODE_FLAG_DELETED_PATH | INDEX_TREE_NODE_FLAG_DELETED_NODE | INDEX_TREE_NODE_FLAG_DIRTY_NODE))
#define INDEX_TREE_NODE_TRANSIENT_FLAGS_MASK		(~INDEX_TREE_NODE_TRANSIENT_FLAGS)

#define INDEX_TREE_NODE_MAGIC	0x5A37


//sizeof(CIndexTreeNode) is 16 bytes but only 14 bytes are used.
//You could reduce that size by removing mpcIndexTree (from all nodes except the root node).  Use INDEX_TREE_NODE_FLAG_ROOT_NODE to determine root node.
//You could reduce that size by removing muiMagic.
class CIndexTree;
class CIndexTreeNode
{
protected:
	CIndexTree*			mpcIndexTree;
	CIndexTreeNode*		mpcParent;

	uint16				muiMagic;  //Always set to INDEX_TREE_NODE_MAGIC

	uint8				muiFirstIndex;
	uint8				muiLastIndex;  // Inclusive (because 255 is a legitimate last index and 256 can't be represented)

	uint8				muiIndexInParent;
	uint8				msFlags;

public:
	void				Init(CIndexTree* pcIndexTree, CIndexTreeNode* pcParent, size uiFirstIndex, size uiLastIndex, size uiDataSize, uint8 iClearValue, size uiIndexInParent);
	void				Init(CIndexTree* pcIndexTree, CIndexTreeNode* pcParent, size uiIndexInParent);

	void				SetData(const void* pvObject, size uiSize);

	size				GetDataSize(void) const;
	CIndexTreeDataNode*	GetNodeData(void) const;
	void*				GetDataPtr(void) const;
	bool				HasData(void) const;
	void				SetData(bool bHasData);

	void*				GetNodesMemory(void);

	CIndexTreeNode*		GetParent(void) const;
	size				GetIndexInParent(void) const;
	size				GetFlags(void) const;
	size				GetTransientFlags(void) const;
	CIndexTree*			GetIndexTree(void) const;

	size				NumIndexes(void) const;
	static size			NumIndexes(size uiFirstIndex, size uiLastIndex);
	size				GetAdditionalIndexes(size uiIndex);

	bool				IsEmpty(void) const;
	bool				IsDirty(void) const;
	bool				IsPathDirty(void) const;
	bool				IsDeleted(void) const;
	bool				IsPathDeleted(void) const;
	bool				IsMagic(void) const;

	bool				HasFlags(size sFlags);
	void				ClearFlags(size sFlags);
	size				GetFirstIndex(void) const;
	size				GetLastIndex(void) const;
	bool				HasNodes(void) const;
	size				NumAllocatedNodes(void) const;
	bool				ContainsIndex(size uiIndex);
	void				SetNodesEmpty(bool bEmpty);
	void				SetDirtyNode(bool bDirty);
	void				SetDeletedNode(bool bDirty);
	void				SetDirtyPath(bool bDirty);
	void				SetDeletedPath(bool bDirty);

	void				Contain(size uiIndex, uint8 iClearValue);
	void				ClearOnlyNode(size uiIndex, uint8 iClearValue);
	void				MoveNodesLeft(size uiNextFirstIndex);
	void				MoveNodesRight(size uiNewFirstIndex, uint8 iClearValue);
	void				ClearLastNodes(size uiNewLastIndex, uint8 iClearValue);

	size				SizeofNodeAndData(void);  //Rename to SizeofNode.
	size				SizeofNode(void);  //Remove this.
	size				SizeofNodePtr(void) const;

	void				Print(CChars* psz, bool bHex);
	char*				GetFlagsString(CChars* psz);

	size				CalculateRequiredNodeSizeForIndex(size uiIndex);
	size				CalculateRequiredNodeSizeForData(size uiDataSize);
	size				CalculateRequiredNodeSizeForCurrent(void);

protected:
	void				ChangeDataSize(size uiSize);
};


//////////////////////////////////////////////////////////////////////////
//
// Copies a node's data in or out.  Data the size of a pointer, on a
// pointer's alignment, is read and written whole: StandardLib's
// CIndexObject keeps object pointers in nodes that a load on one thread
// rewrites in place while another reads them (ThreadSafetyPlan.txt step
// 33).  A memcpy is a race to ThreadSanitizer, though it compiles to the
// same one load or store.  Libc65's atomics hold the interrupts off, so
// on the 65s the data is whole at any alignment, and nothing there is
// aligned: a memcpy would be four byte copies, which a switch of the
// HCP65's threads can come between (HCP65's Kernal/ThreadsPlan.txt E2).
//
//////////////////////////////////////////////////////////////////////////
inline void IndexTreeCopyData(void* pvDest, const void* pvSource, size uiSize)
{
	void*	pv;

#ifdef __LIBC65__
	if (uiSize == sizeof(void*))
#else
	if ((uiSize == sizeof(void*)) && ((((ptr)pvDest | (ptr)pvSource) & (sizeof(void*) - 1)) == 0))
#endif // __LIBC65__
	{
		pv = AtomicLoadPointer((void**)pvSource);
		AtomicStorePointer((void**)pvDest, pv);
	}
	else
	{
		memcpy(pvDest, pvSource, uiSize);
	}
}


#endif // __INDEX_TREE_NODE_H__

