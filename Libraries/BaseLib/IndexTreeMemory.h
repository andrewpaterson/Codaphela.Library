#ifndef __INDEX_TREE_MEMORY_H__
#define __INDEX_TREE_MEMORY_H__
#include "ArrayTemplateEmbedded.h"
#include "PrimitiveTypes.h"
#include "DataFree.h"
#include "DataIO.h"
#include "IndexTreeNodeMemory.h"
#include "IndexTreeRecursor.h"
#include "IndexTreeMemoryConfig.h"
#include "IndexTree.h"


//Where a walk of a CIndexTreeMemory is, as a pointer to its node.
struct SIndexTreeMemoryUnsafeIterator
{
	//noinspection LockConsistency: an iterator is the walk's own, on its caller's stack.
	CIndexTreeNodeMemory*	pcNode;
	size					iIndex;
};


//Where a walk of a CIndexTreeMemory is, as the last key it gave.
struct SIndexTreeMemoryIterator
{
	//noinspection LockConsistency: an iterator is the walk's own, on its caller's stack.
	CArrayTemplateEmbedded<uint8, INDEX_TREE_ITERATOR_KEY_SIZE>	acKey;
	//noinspection LockConsistency: as acKey.
	size	iKeyLength;
	size	iIndex;

	void	Init(void);
	void	Kill(void);
	bool	IsLive(void) const;
};


//A key's sizes and a pointer, given to the callback that writes or reads data.
struct SIndexIOElement
{
	size	iKeySize;
	size	iValueSize;
	void*	pvData;

	void	Init(size iKeySize, size iValueSize, void* pvData);
};


//Says how many bytes a CIndexTreeMemory key's data takes in a file.
class CIndexTreeDataSize
{
public:
	virtual size AdjustDataSize(void* pvValue, size iValueSize) =0;
};


//A trie in memory, a node for each byte of a key: for prefix look-ups only.
//Design page: Docs/libraries/baselib/collections.md
class CIndexTreeMemory : public CIndexTree, public CDataIO, public CIndexTreeDataSize
{
friend class CIndexTreeWriter;
friend class CIndexTreeMemoryIterator;
protected:
	CIndexTreeNodeMemory*	mpcRoot;
	size					miSize;
	CDataFree*				mpcDataFree;
	CDataIO*				mpcDataIO;
	CIndexTreeDataSize*		mpcDataSize;

public:
	void					_Init(void);
	void					Init(void);
	void					Init(EIndexKeyReverse eKeyReverse);
	void					Init(EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	void					Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse);
	void					Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize);
	void					Init(CLifeInit<CMallocator> cMalloc, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree);
	void					Init(CIndexTreeConfig* pcConfig, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree);
	void					Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	void					Init(CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, size iMaxDataSize, size iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree);
	void					Kill(void) override;
	void					ReInit(void) override;

	bool					Get(uint8* puiKey, size iKeySize, void* pvDestData, size* puiDataSize, size uiMaxDataSize);
	bool					GetLongestPartial(uint8* puiKey, size iKeySize, void* pvDestData, size* puiDataSize, size uiMaxDataSize);
	void*					Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize);
	bool					Remove(uint8* puiKey, size iKeySize) override;
	bool					HasKey(uint8* puiKey, size iKeySize) override;
	size					GetDataSize(uint8* puiKey, size iKeySize);

	void					FindAll(CArrayVoidPtr* papvElements);
	size					GetKey(void* pvData, uint8* puiDestKey, size iDestKeySize);

	size					NumElements(void) const;
	void					SetDataFreeCallback(CDataFree* pcDataFree);  //For testing
	void					SetDataIOCallback(CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize);  //For testing

	bool					StartIteration(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* puiDataSize, size uiMaxDataSize);
	bool					Iterate(SIndexTreeMemoryIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* puiDataSize, size uiMaxDataSize);
	bool					StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* puiDataSize);
	bool					Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* puiDataSize);
	bool					StartIteration(SIndexTreeMemoryUnsafeIterator* psIterator, void** ppvData, size* puiDataSize);
	bool					Iterate(SIndexTreeMemoryUnsafeIterator* psIterator, void** ppvData, size* puiDataSize);

	lsize					ByteSize(void);

	bool					Write(CFileWriter* pcFileWriter);
	bool					Read(CFileReader* pcFileReader);
	bool					Read(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree);

	bool					WriteConfig(CFileWriter* pcFileWriter);
	bool					ReadConfig(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree);
	bool					WriteElement(CFileWriter* pcFileWriter, void* pvKey, size iKeySize, void* pvData, size iDataSize);
	bool					ReadElement(CFileReader* pcFileReader);
	bool					WriteIndexTreeHeader(CFileWriter* pcFileWriter);
	size					ReadIndexTreeHeader(CFileReader* pcFileReader);
	size					ReadIndexTreeHeader(CFileReader* pcFileReader, CDataIO* pcDataIO, CIndexTreeDataSize* pcDataSize, CDataFree* pcDataFree);
	bool					WriteElements(CFileWriter* pcFileWriter);
	bool					ReadElements(CFileReader* pcFileReader, size iCount);

	bool					WriteData(CFileWriter* pcFileWriter, void* pvData) override;
	bool					ReadData(CFileReader* pcFileReader, void* pvData) override;

	bool					ValidateIndexTree(void);
	CIndexTreeNodeMemory*	GetRoot(void) const;

	size					CountListSize(void);
	size					NonNullElements(void);

	void					Print(CChars* pszDest, bool bShowFlags, bool bShowSize);
	void					Dump(void) override;

protected:
	CIndexTreeNodeMemory*	GetNode(uint8* puiKey, size iKeySize);
	CIndexTreeNodeMemory*	GetNodeFromLongestPartialKey(uint8* puiKey, size iKeySize);
	CIndexTreeNodeMemory*	GetNodeForData(void* pvData);
	size					GetNodeKeySize(CIndexTreeNode* pcNode) override;
	size					GetNodeKey(CIndexTreeNode* pcNode, uint8* puiDestKey, size iDestKeySize) override;
	size					GetNodeDataSize(CIndexTreeNode* pcNode) override;
	size					GetNodeData(CIndexTreeNode* pcNode, void* pvDestData, size iDestDataSize) override;
	bool					GetNodeData(CIndexTreeNodeMemory* pcNode, size& uiDataSize, size* puiDataSize, void* pvDestData, size uiMaxDataSize);

	void					RecurseKill(CIndexTreeNodeMemory* pcNode);

	CIndexTreeNodeMemory*	AllocateRoot(void);
	CIndexTreeNodeMemory*	AllocateNode(CIndexTreeNodeMemory* pcParent, size uiIndexInParent);
	bool					Remove(CIndexTreeNodeMemory* pcCurrent);

	CIndexTreeNodeMemory*	ReallocateNodeForIndex(CIndexTreeNodeMemory* pcNode, size uiIndex);
	CIndexTreeNodeMemory*	ReallocateNodeForLargerData(CIndexTreeNodeMemory* pcNode, const void* pvData, size uiDataSize);
	CIndexTreeNodeMemory*	ReallocateNodeForSmallerData(CIndexTreeNodeMemory* pcNode, const void* pvData, size uiDataSize);
	CIndexTreeNodeMemory*	ReallocateNodeForRemove(CIndexTreeNodeMemory* pcNode, size uiNewNodeSize);

	CIndexTreeNodeMemory*	GetOrAllocateKey(uint8* puiKey, size iKeySize);
	CIndexTreeNodeMemory*	SetNodeData(CIndexTreeNodeMemory* pcCurrent, const void* pvData, size uiDataSize);
	void					RemoveEmptyNodes(CIndexTreeNodeMemory* pcNode);
	void					FreeNodeData(CIndexTreeNodeMemory* pcNode);

	void					RemapNodePointers(CIndexTreeNodeMemory* pcOldNode, CIndexTreeNodeMemory* pcNode);

	CIndexTreeNodeMemory*	SetOldWithCurrent(CIndexTreeNodeMemory* pcParent, size uiIndexInParent);
	void					RecurseFindAll(CIndexTreeNodeMemory* pcNode, CArrayVoidPtr* papvElements);
	size					RecurseSize(CIndexTreeNodeMemory* pcNode);
	size					RecurseNumNodes(CIndexTreeNodeMemory* pcNode);
	size					RecurseCountListSize(CIndexTreeNodeMemory* pcNode);
	lsize					RecurseByteSize(CIndexTreeNodeMemory* pcNode);
	bool					ValidateLimits(void);
	bool					RecurseValidateLimits(CIndexTreeRecursor* pcCursor);
	bool					ValidateParentIndex(void);
	bool					RecurseValidateParentIndex(CIndexTreeRecursor* pcCursor);
	bool					ValidateNodeTree(void);
	bool					RecurseValidateNodeTree(CIndexTreeRecursor* pcCursor);
	size					RecurseNonNullElements(CIndexTreeNodeMemory* pcNode);

	size					NumAllocatedNodes(void);

	CIndexTreeNodeMemory*	GetIteratorNode(uint8* puiKey, size iKeySize, size* piIndex);
	bool					StepNext(SIndexTreeMemoryUnsafeIterator* psIterator);
	void					SetIteratorKey(SIndexTreeMemoryIterator* psIterator, CIndexTreeNodeMemory* pcNode);

	bool					ValidateSize(void);
	size					RecurseSize(void);

	void					PrintChildren(CChars* pszDest, bool bShowFlags, bool bShowSize);
	void					DebugNodeChildren(CChars* pszDest, CIndexTreeNodeMemory* pcCurrent, size uiIndexFromParent, bool bShowFlags, bool bShowSize);
	void					RecursePrintNodes(CChars* pszDest, CIndexTreeRecursor* pcCursor, bool bShowFlags, bool bShowSize);
	void					DebugKey(CChars* pszDest, uint8* puiKey, size iKeySize, bool bSkipRoot, bool bShowFlags, bool bShowSize, bool bKeyAlreadyReversed);
	CIndexTreeNodeMemory*	DebugNode(CChars* pszDest, CIndexTreeNodeMemory* pcParent, size uiIndexInParent, bool bShowFlags, bool bShowSize);

	size					AdjustDataSize(void* pvValue, size iValueSize) override;
};


#endif // __INDEX_TREE_MEMORY_H__

