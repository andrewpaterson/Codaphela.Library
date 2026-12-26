#ifndef __INDEX_TREE_NODE_H__
#define __INDEX_TREE_NODE_H__
#include <string.h>
#include "DataTypes.h"
#include "Atomic.h"


class CChars;
class CIndexTreeDataNode;
class CIndexTreeDataOrderer;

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


class CIndexTree;
//The head of an index tree's node: its tree, parent, slot range and flags.
class CIndexTreeNode
{
protected:
	CIndexTree*			mpcIndexTree;
	CIndexTreeNode*		mpcParent;

	uint16				muiMagic;  //Always set to INDEX_TREE_NODE_MAGIC

	uint8				muiFirstIndex;
	uint8				muiLastIndex;  // Inclusive (because 255 is a legitimate last index and 256 can't be represented)

	uint8				muiIndexInParent;
	uint8				muiFlags;

public:
	void				Init(CIndexTree* pcIndexTree, CIndexTreeNode* pcParent, size uiFirstIndex, size uiLastIndex, size uiDataSize, uint8 uiClearValue, size uiIndexInParent);
	void				Init(CIndexTree* pcIndexTree, CIndexTreeNode* pcParent, size uiIndexInParent);

	void				SetData(const void* pvObject, size uiSize);

	size				GetDataSize(void) const;
	CIndexTreeDataNode*	GetNodeData(void) const;
	void*				GetDataPtr(void) const;
	bool				HasData(void) const;
	void				SetData(bool bHasData);

	void				RemapDataLinks(CIndexTreeNode* pcOldNode, CIndexTreeDataOrderer* pcDataOrderer);

	void*				GetNodesMemory(void);

	CIndexTreeNode*		GetParent(void) const;
	size				GetIndexInParent(void) const;
	size				GetFlags(void) const;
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

	bool				HasFlags(size uiFlags);
	void				ClearFlags(size uiFlags);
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

	void				Contain(size uiIndex, uint8 uiClearValue);
	void				ClearOnlyNode(size uiIndex, uint8 uiClearValue);
	void				MoveNodesLeft(size uiNextFirstIndex);
	void				MoveNodesRight(size uiNewFirstIndex, uint8 uiClearValue);
	void				ClearLastNodes(size uiNewLastIndex, uint8 uiClearValue);

	size				SizeofNodeAndData(void);  //Rename to SizeofNode.
	size				SizeofNode(void);  //Remove this.
	size				SizeofNodePtr(void) const;

	void				Print(CChars* psz, bool bHex);
	void				PrintDescription(CChars* psz, size uiIndexFromParent) const;
	char*				GetFlagsString(CChars* psz);
	void				PrintFlagsAndSize(CChars* psz, bool bShowFlags, bool bShowSize);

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
// rewrites in place while another reads them.  A memcpy is a race to
// ThreadSanitizer, though it compiles to the same one load or store.
// Libc65's atomics hold the interrupts off, so on the 65s the data is
// whole at any alignment, and nothing there is aligned: a memcpy would
// be four byte copies, which a switch of the HCP65's threads can come between.
// There it goes as an int32, the size of a W65C816's pointer: the data
// needn't be a pointer, and a pointer's top byte is no part of its value
// on the W65C816 (an address is 24 bits), so a copy made through a void*
// lost the data's fourth byte.
//
//////////////////////////////////////////////////////////////////////////
inline void IndexTreeCopyData(void* pvDest, const void* pvSource, size uiSize)
{
#ifdef __LIBC65__
	if (uiSize == sizeof(int32))
	{
		AtomicStore((int32*)pvDest, AtomicLoad((int32*)pvSource));
	}
#else
	void*	pv;

	if ((uiSize == sizeof(void*)) && ((((ptr)pvDest | (ptr)pvSource) & (sizeof(void*) - 1)) == 0))
	{
		pv = AtomicLoadPointer((void**)pvSource);
		AtomicStorePointer((void**)pvDest, pv);
	}
#endif // __LIBC65__
	else
	{
		memcpy(pvDest, pvSource, uiSize);
	}
}


#endif // __INDEX_TREE_NODE_H__

