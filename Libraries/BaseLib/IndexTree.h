#ifndef __INDEX_TREE_H__
#define __INDEX_TREE_H__
#include "Chars.h"
#include "PrimitiveTypes.h"
#include "Numbers.h"
#include "IndexTreeNode.h"
#include "IndexKeyReverse.h"
#include "LifeCycle.h"
#include "MapHelper.h"
#include "IndexTreeDataOrderer.h"




#define MAX_DATA_SIZE ((size)(8 KB))

//An iterator's key starts in the iterator (most keys are short); a longer one grows onto the heap, which the end of the
//iteration frees (the iterator's Kill frees it if the iteration is stopped early).
#define INDEX_TREE_ITERATOR_KEY_SIZE	16


//The base of the index trees: a trie's settings, key order and node sizes.
class CIndexTree
{
friend class CIndexTreeDataOrderer;
protected:
	CLife<CMallocator>				mcMallocLife;
	CMallocator*					mpcMalloc;

	CLife<CIndexTreeDataOrderer>	mcDataOrdererLife;
	CIndexTreeDataOrderer*			mpcDataOrderer;

	EIndexKeyReverse				meReverseKey;
	size							muiSizeofNode;
	size							muiSizeofNodePtr;
	size							muiSizeofDataNode;
	size							miMaxDataSize;
	size							miMaxKeySize;

public:
			void					_Init(void);
			bool					Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size uiSizeofNode, size uiSizeofDataNode, size uiSizeofNodePtr, size iMaxDataSize, size	iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	virtual void					Kill(void);
	virtual void					ReInit(void) =0;

	virtual bool					Remove(uint8* puiKey, size iKeySize) =0;
	virtual bool					HasKey(uint8* puiKey, size iKeySize) =0;

			size					SizeofNode(void) const;
			size					SizeofDataNode(void);
			size					SizeofNodePtr(void) const;
			EIndexKeyReverse		ReverseKeys(void);

			size					CalculateRootNodeSize(void);
			size					CalculateNodeSize(size iRequiredIndices, size iDataSize);

			void					GetNodeKey(CIndexTreeNode* pcNode, CArrayChar* pacKey);
	virtual void					Dump(void) =0;

			CIndexTreeDataOrderer*	GetDataOrderer(void) const;
			CMallocator*			GetMalloc(void) const;

protected:
			void					ClearFields(void);

			void*					Malloc(lsize uiSize);
			void*					Realloc(void* pv, lsize uiSize);
			void					Free(void* pv);

			bool					ValidatePut(size iKeySize, size iDataSize);
			bool					ValidateKeySize(size iKeySize);

			void					InsertReorderData(CIndexTreeNode* pcNode);
			void					GetReorderData(CIndexTreeNode* pcNode);
			void					PutReorderData(CIndexTreeNode* pcNode);
			void					RemoveReorderData(CIndexTreeNode* pcNode);
			void					HasKeyReorderData(CIndexTreeNode* pcNode);

			void					FreeNode(CIndexTreeNode* pcNode);

			bool					StartKey(size* pi, size iKeySize);
			bool					LoopKey(size* pi, size iKeySize);

			CIndexTreeNode*			GetNodeForDataNode(CIndexTreeDataNode* pcDataNode);
			CIndexTreeNode*			GetNodeForData(void* pvData);
			void*					GetDataForNode(CIndexTreeNode* pcNode);

			size					GetNodeKeyBelow(CIndexTreeNode* pcNode, CIndexTreeNode* pcRoot, uint8* puiDestKey, size iDestKeySize);

	virtual	size					GetNodeKey(CIndexTreeNode* pcNode, uint8* puiDestKey, size iDestKeySize) =0;
	virtual	size					GetNodeKeySize(CIndexTreeNode* pcNode) =0;
	virtual	size					GetNodeDataSize(CIndexTreeNode* pcNode) =0;
	virtual	size					GetNodeData(CIndexTreeNode* pcNode, void* pvDestData, size iDestDataSize) =0;
};


#endif // __INDEX_TREE_H__

