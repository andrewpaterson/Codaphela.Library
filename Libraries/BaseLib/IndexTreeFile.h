#ifndef __INDEX_TREE_FILE_H__
#define __INDEX_TREE_FILE_H__
#include "ArrayTemplateEmbedded.h"
#include "Chars.h"
#include "IndexTree.h"
#include "IndexTreeRecursor.h"
#include "ListCharsMinimal.h"
#include "CountingAllocator.h"
#include "IndexKeyReverse.h"
#include "IndexTreeIterator.h"
#include "DurableFileController.h"
#include "IndexTreeNodeFile.h"
#include "IndexTreeFileDebug.h"
#include "IndexedFiles.h"
#include "IndexTreeFileDiagnosticCallback.h"


//Where an unsafe walk of a CIndexTreeFile is: a node in memory and a slot.
struct SIndexTreeFileUnsafeIterator
{
	CIndexTreeNodeFile*		pcNode;
	size					iIndex;
	bool					bPassedOver;	//A node couldn't be read, so it and what is below it weren't given.
};


//Where a walk of a CIndexTreeFile is, kept as a key so the tree can change.
struct SIndexTreeFileIterator
{
	CArrayTemplateEmbedded<uint8, INDEX_TREE_ITERATOR_KEY_SIZE>	acKey;
	size	iKeyLength;
	size	iIndex;
	bool	bPassedOver;	//A node couldn't be read, so it and what is below it weren't given.  Kept at the end.

	void	Init(void);
	void	Kill(void);
	bool	IsLive(void) const;
	bool	HasGivenAll(void) const;
};


//An index tree on disk: nodes read as needed, written through durable files.
class CIndexTreeFile : public CIndexTree
{
friend class CIndexTreeEvicting;
friend class CIndexTreeWriter;
friend class CIndexTreeNodeFile;
friend class CIndexTreeFileIterator;
protected:
	CIndexTreeNodeFile*						mpcRoot;
	CIndexedFiles							mcIndexFiles;
	CDurableFileController*					mpcDurableFileControl;
	CDurableFile							mcRootIndex;

	CCountingAllocator						mcMalloc;
	CMallocator*							mpcPassThruMallocLife;
	CLife<CMallocator>						mcPassThruMallocLife;

	CIndexTreeFileDataCallback*				mpcDataCallback;
	CIndexTreeFileDiagnosticCallback*		mpcDiagnosticCallback;
	uint32									muiNumUnread;		//Times ReadNode couldn't read a node that is there.
	bool									mbRemovalFailed;	//A removed key may still be in the files, with nothing left in memory to say so.

public:
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, int iMaxDataSize, int iMaxKeySize);
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, EIndexKeyReverse eKeyReverse);
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse);
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, CIndexTreeFileDataCallback* pcWriterCallback, EIndexKeyReverse eKeyReverse);
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, int iMaxDataSize, int iMaxKeySize);
	//noinspection LongParameterList: all that a tree is made with, which the shorter Inits give defaults for.
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, int iMaxDataSize, int iMaxKeySize, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	void					Kill(void) override;
	void					Discard(void);
	void					ReInit(void) override;

	bool					Get(uint8* puiKey, size iKeySize, void* pvObject, size* piDataSize, size uiMaxDataSize);
	bool					Put(uint8* puiKey, size iKeySize, const void* pvObject, size iDataSize);
	bool					Remove(uint8* puiKey, size iKeySize) override;
	bool					HasKey(uint8* puiKey, size iKeySize) override;
	size					GetDataSize(uint8* puiKey, size iKeySize);

	bool					Flush(void);

	bool					StartIteration(SIndexTreeFileIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize);
	bool					Iterate(SIndexTreeFileIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize);
	bool					StartUnsafeIteration(SIndexTreeFileUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* piDataSize);
	bool					UnsafeIterate(SIndexTreeFileUnsafeIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void** ppvData, size* piDataSize);
	bool					StartUnsafeIteration(SIndexTreeFileUnsafeIterator* psIterator, void** ppvData, size* piDataSize);
	bool					UnsafeIterate(SIndexTreeFileUnsafeIterator* psIterator, void** ppvData, size* piDataSize);

	bool					Evict(uint8* puiKey, size iKeySize);
	bool					Flush(uint8* puiKey, size iKeySize);

	void					SetDiagnosticCallback(CIndexTreeFileDiagnosticCallback* pcCallback);

	bool					IsFlushed(void);
	bool					ValidateIndexTree(void);
	bool					ValidateParentIndex(void);

	uint32					NumElements(void);
	uint32					NumUnread(void) const;
	bool					HasDiagnosticCallback(void) const;
	CDurableFileController*	GetController(void) const;

	void					Print(CChars* pszDest, bool bShowFlags, bool bShowSize);
	void					Dump(void) override;

protected:
	bool					Evict(CIndexTreeNodeFile* pcNode);

	CIndexTreeNodeFile*		PutNewNode(CIndexTreeNodeFile* pcParent, size uiIndexInParent, CIndexTreeNodeFile* pcNode);

	CIndexTreeNodeFile*		ParentPut(CIndexTreeNodeFile* pcParent, size uiIndexInParent, size uiDataSize, uint8 uiFirstIndex, uint8 uiLastIndex);
	CIndexTreeNodeFile*		ParentPut(CIndexTreeNodeFile* pcParent, size uiIndexInParent, size uiDataSize);

	CIndexTreeNodeFile*		GetRoot(void) const;
	CIndexTreeNodeFile*		GetNode(uint8* puiKey, size iKeySize);
	CIndexTreeNodeFile*		GetMemoryNode(uint8* puiKey, size iKeySize);
	size					GetNodeKeySize(CIndexTreeNode* pcNode) override;
	size					GetNodeKey(CIndexTreeNode* pcNode, uint8* puiDestKey, size iDestKeySize) override;
	size					GetNodeDataSize(CIndexTreeNode* pcNode) override;
	size					GetNodeData(CIndexTreeNode* pcNode, void* pvDestData, size iDestDataSize) override;

	CListTemplateMinimal<char>*	GetNodesKeys(CArrayVoidPtr* apvNodes);
	CListCharsMinimal*			GetNodesStringKeys(CArrayVoidPtr* apvNodes);
	size						GetNodeKeysSize(CArrayVoidPtr* apvNodes);
	template<class LIST>
	LIST*						MakeNodesKeys(CArrayVoidPtr* apvNodes);

	bool					ValidateIndexTree(bool bReadNodes);
	bool					ValidateKey(uint8* puiKey, size iKeySize);
	bool					ValidateKey(char* pszKey);

	lsize					ByteSize(void);
	lsize					GetUserMemorySize(void);
	lsize					GetSystemMemorySize(void);

	CIndexedFiles*			GetIndexFiles(void);
	void					GetFiles(CArrayIndexedFilePtr* pac);
	CIndexedFile*			GetFile(int iFile);
	uint32					NumNodes(void);
	lsize					NumMemoryNodes(void);
	lsize					NumMemoryElements(void);

	void					DebugKey(CChars* pszDest, uint8* puiKey, size iKeySize, bool bSkipRoot, bool bShowFlags, bool bShowSize, bool bKeyAlreadyReversed);
	void					PrintChildren(CChars* pszDest, bool bShowFlags, bool bShowSize);

	bool					InitRoot(void);
	void					PrivateKill(void);
	void					RecurseKill(CIndexTreeNodeFile* pcNode);

	CIndexTreeNodeFile*		ReadNode(CIndexTreeNodeFile* pcParent, size c);
	CIndexTreeNodeFile*		ReadNode(CIndexTreeNodeFile* pcParent, size c, bool bReadNode);
	bool					Read(CIndexTreeChildNode* pcChildNode, CIndexTreeNodeFile* pcFileNodeParent, size uiIndexInParent);
	CIndexTreeNodeFile*		ReadMemoryNode(CIndexTreeNodeFile* pcParent, size c);
	bool					HasMemoryNodes(CIndexTreeNodeFile* pcNode);

	bool					Write(CIndexTreeNodeFile* pcNode);
	bool					Delete(CIndexTreeNodeFile* pcNode);

	CIndexTreeNodeFile*		AllocateRoot(void);
	CIndexTreeNodeFile*		AllocateRoot(CFileDataIndex cFileIndex);
	CIndexTreeNodeFile*		AllocateNodeSingle(CIndexTreeNodeFile* pcParent, size uiIndexInParent, size uiDataSize);
	CIndexTreeNodeFile*		AllocateNodeRange(CIndexTreeNodeFile* pcParent, size uiIndexInParent, size uiFirstIndex, size uiLastIndex, size uiDataSize);
	CIndexTreeNodeFile*		AllocateNodeFromBuffer(CIndexTreeNodeFile* pcParent, size uiIndexInParent, void* pvBuffer, int iMaxBufferSize);

	CIndexTreeNodeFile*		ReallocateNodeForContainIndex(CIndexTreeNodeFile* pcNode, size uiIndex);
	CIndexTreeNodeFile*		ReallocateNodeForLargerData(CIndexTreeNodeFile* pcNode, const void* pvData, size uiDataSize);
	CIndexTreeNodeFile*		ReallocateNodeForSmallerData(CIndexTreeNodeFile* pcNode, const void* pvData, size uiOriginalSize);
	CIndexTreeNodeFile*		ReallocateNodeForUncontainIndex(CIndexTreeNodeFile* pcNode, size c);

	CIndexTreeNodeFile*		AllocateChildNode(CIndexTreeNodeFile* pcParent, size uiIndexInParent);
	CIndexTreeNodeFile*		SetNodeData(CIndexTreeNodeFile* pcCurrent, const void* pvObject, size uiDataSize);
	CIndexTreeNodeFile*		AllocateKey(uint8* puiKey, size iKeySize);
	bool					HasData(CIndexTreeNodeFile* pcNode);
	void					RemapNodePointers(CIndexTreeNodeFile* pcOldNode, CIndexTreeNodeFile* pcNode);

	CIndexTreeNodeFile*		FreeRemovedNodes(CIndexTreeNodeFile* pcCurrent);
	bool					RemoveWaitForFlush(CIndexTreeNodeFile* pcCurrent);
	bool					EvictNode(CIndexTreeNodeFile* pcCurrent);
	bool					EvictNodeWithoutData(CIndexTreeNodeFile* pcNode);
	void					EvictPathWithoutData(uint8* puiKey, size iKeySize);
	void					EvictNodesWithoutData(void);
	void					RecurseEvictWithoutData(CIndexTreeNodeFile* pcNode);
	bool					Flush(CIndexTreeNodeFile** ppcCurrent);
	bool					CanEvict(CIndexTreeNodeFile* pcNode);

	void					ClearNodesFlags(CArrayVoidPtr* papNodes, uint8 uiFlags);
	//noinspection DataClump: which marks to go on through and which to list, for one search; nothing keeps them.
	bool					FindWithFlags(CArrayVoidPtr* papNodes, uint8 uiFollowFlags, uint8 uiAddFlags);
	uint32					RecurseNumElements(CIndexTreeNodeFile* pcNode);
	lsize					RecurseNumMemoryElements(CIndexTreeNodeFile* pcNode);
	lsize					CountListSize(void);
	lsize					RecurseCountListSize(CIndexTreeNodeFile* pcNode);
	lsize					RecurseByteSize(CIndexTreeNodeFile* pcNode);
	bool					RecurseFindWithFlags(CIndexTreeNodeFile* pcNode, uint8 uiFollowFlags, uint8 uiAddFlags, CArrayVoidPtr* papNodes);
	uint32					RecurseNumNodes(CIndexTreeNodeFile* pcNode);
	lsize					RecurseNumMemoryNodes(CIndexTreeNodeFile* pcNode);

	bool					ValidateLimits(bool bReadNodes);
	bool					RecurseValidateLimits(CIndexTreeRecursor* pcCursor, bool bReadNodes);
	bool					ValidateParentIndex(bool bReadNodes);
	bool					RecurseValidateParentIndex(CIndexTreeRecursor* pcCursor, bool bReadNodes);
	bool					ValidateTransientFlags(bool bReadNodes);
	bool					RecurseValidateTransientFlags(CIndexTreeRecursor* pcCursor, bool bReadNodes);
	bool					ValidateMagic(bool bReadNodes);
	bool					RecurseValidateMagic(CIndexTreeRecursor* pcCursor, bool bReadNodes);
	bool					ValidateFileIndexes(bool bReadNodes);
	bool					RecurseValidateFileIndexes(CIndexTreeRecursor* pcCursor, bool bReadNodes);
	bool					ValidateNodeOnDisk(CIndexTreeNodeFile* pcNode);
	bool					ValidateKeys(bool bReadNodes);
	bool					RecurseValidateKeys(CIndexTreeRecursor* pcCursor, bool bReadNodes);

	CIndexTreeNodeFile*		GetIteratorNode(uint8* puiKey, size iKeySize, size* piIndex);
	CIndexTreeNodeFile*		StepNext(SIndexTreeFileIterator* psIterator);
	void					SetIteratorKey(SIndexTreeFileIterator* psIterator, CIndexTreeNodeFile* pcNode);
	bool					StepNext(SIndexTreeFileUnsafeIterator* psIterator);
	bool					IsUnread(CIndexTreeNodeFile* pcParent, size uiIndexInParent);

	bool					FlushDeleted(void);
	bool					FlushDirty(void);
	bool					RecurseFlushDirty(CIndexTreeNodeFile* pcNode);
	bool					WriteBackPath(CIndexTreeNodeFile* pcNode);
	bool					SetDirtyPath(CIndexTreeNodeFile* pcCurrent);
	bool					SetDeletedPath(CIndexTreeNodeFile* pcCurrent);
	bool					ClearDeletedPath(CIndexTreeNodeFile* pcNode);
	bool					ClearDirtyPath(CIndexTreeNodeFile* pcNode);
	bool					RemoveSetPaths(CIndexTreeNodeFile* pcCurrent);
	bool					DirtySetPaths(CIndexTreeNodeFile* pcCurrent);
	bool					RecurseIsFlushed(CIndexTreeNodeFile* pcNode);

	CFileDataIndex			ReadRootFileIndex(void);
	bool					WriteRootFileIndex(CFileDataIndex* pcRootIndex);

	CIndexTreeNodeFile*		DebugNode(CChars* pszDest, CIndexTreeNodeFile* pcParent, size uiIndexInParent, bool bShowFlags, bool bShowSize);
	void					DebugNode(CChars* pszDest, uint32 uiFile, uint32 uiIndex, size uiIndexFromParent, bool bShowFlags, bool bShowSize);
	void					DebugNodeChildren(CChars* pszDest, CIndexTreeNodeFile* pcCurrent, size uiIndexFromParent, bool bShowFlags, bool bShowSize);
	void					ReadDebugNode(SIndexTreeDebugNode* psDebugNode, uint32 uiFile, uint32 uiIndex);
	void					PrintChildFileIndexes(CIndexTreeNodeFile* pcCurrent, CChars* psz);
	void					PrintNodeFileIndexes(CIndexTreeNodeFile* pcCurrent, CChars* psz);

	void					RecurseDump(CChars* pszDest, CIndexTreeNodeFile* pcNode, bool bShowFlags, bool bShowSize);

	void					DiagnosticFlushCallback(CIndexTreeNodeFile* pcNode);
	void					DiagnosticEvictCallback(CIndexTreeNodeFile* pcNode);
};


#endif // __INDEX_TREE_FILE_H__

