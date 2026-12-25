#ifndef __INDEX_TREE_DATA_ORDERER_H__
#define __INDEX_TREE_DATA_ORDERER_H__
#include "LinkedList.h"
#include "Constructable.h"
#include "Killable.h"
#include "IndexTreeDataNode.h"


class CIndexTreeNode;
//Where a walk of a CIndexTreeDataOrderer's list is.
struct SDataOrderIterator
{
	CIndexTreeDataNode* pcNode;
};


class CIndexTree;
//An order kept over an index tree's data, for a walk or an eviction by it.
//Design page: Docs/libraries/baselib/collections.md
class CIndexTreeDataOrderer : public CConstructable, public CKillable
{
protected:
	CLinkedList		mcDataOrder;
	CIndexTree*		mpcIndexTree;

public:
			void				Init(void);
	virtual void				Kill(void) override;

			void				Empty(void);
			void				New(CIndexTreeDataNode* psNode);
	virtual void				Put(CIndexTreeDataNode* psNode) =0;
	virtual void				Get(CIndexTreeDataNode* psNode) =0;
	virtual void				Remove(CIndexTreeDataNode* psNode) =0;
	virtual void				HasKey(CIndexTreeDataNode* psNode) =0;

			void				SetIndexTree(CIndexTree* pcIndexTree);

			//This is not safe.  The tree could change under the SDataOrderIterator.
			bool				StartIteration(SDataOrderIterator* psIter, uint8* puiDestKey, size* piKeySize, size iDestKeySize, void* pvDestData, size* piDataSize, size iDestDataSize);
			bool				Iterate(SDataOrderIterator* psIter, uint8* puiDestKey, size* piKeySize, size iDestKeySize, void* pvDestData, size* piDataSize, size iDestDataSize);

			CIndexTreeNode*		GetLastTreeNode(void) const;
			CIndexTreeNode*		GetTreeNodeBefore(CIndexTreeNode* pcNode);
			void				RemapNode(CIndexTreeDataNode* psOldNode, CIndexTreeDataNode* psNewNode);

protected:
			bool				IterateNode(SLLNode* psNode, SDataOrderIterator* psIter, uint8* puiDestKey, size* piKeySize, size iDestKeySize, void* pvDestData, size* piDataSize, size iDestDataSize);
};


#endif // __INDEX_TREE_DATA_ORDERER_H__

