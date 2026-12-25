#ifndef __INDEX_TREE_EVICTING_H__
#define __INDEX_TREE_EVICTING_H__
#include "FunctionCaller.h"
#include "IndexTreeEvictionCallback.h"
#include "IndexTreeEvictionStrategy.h"
#include "IndexTreeFile.h"


class CIndexTreeEvicting;
typedef void(CIndexTreeEvicting::*NodeEvicted)(CIndexTreeNodeFile* pcNode);


//An index tree on disk that keeps at most a set amount of its nodes in memory.
class CIndexTreeEvicting
{
friend class CIndexedDescriptorsFile;
friend class CIndexTreeEvictionStrategy;
friend class CIndexTreeEvictingAccess;
friend class CNamedIndexes;
private:
	CIndexTreeFile						mcIndexTree;
	lsize								muiCutoff;

	CIndexTreeEvictionCallback*			mpcIndexTreeEvictionCallback;
	CLife<CIndexTreeEvictionStrategy>	mcEvictionStrategy;
	CIndexTreeEvictionStrategy*			mpcEvictionStrategy;

public:
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, EIndexKeyReverse eKeyReverse);
	//noinspection LongParameterList: the tree's Init with the cutoff, the strategy and its callback, each given once, by the store's Init.
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);
	//noinspection LongParameterList: the tree's Init with the cutoff, the strategy and its callback, each given once, by the store's Init.
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse);
	//noinspection LongParameterList: the tree's Init with the cutoff, the strategy and its callback, each given once, by the store's Init.
	bool					Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer);

	void					Kill(void);
	void					Discard(void);

	bool					Get(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize);
	bool					Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize);
	bool					Remove(uint8* puiKey, size iKeySize);
	bool					HasKey(uint8* puiKey, size iKeySize);
	size					GetDataSize(uint8* puiKey, size iKeySize);

	bool					Evict(uint8* puiKey, size iKeySize);
	bool					Flush(uint8* puiKey, size iKeySize);

	bool					Flush(void);

	void					SetDiagnosticCallback(CIndexTreeFileDiagnosticCallback* pcCallback);

	bool					IsFlushed(void);
	bool					ValidateIndexTree(void);
	bool					ValidateIndexTree(bool bReadNodes);
	bool					HasDiagnosticCallback(void) const;
	CIndexTreeDataOrderer*	GetDataOrderer(void) const;

	int64					NumElements(void);

	bool					StartIteration(SIndexTreeFileIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize);
	bool					Iterate(SIndexTreeFileIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize);

	void					Print(CChars* pszDest, bool bShowFlags, bool bShowSize);
	void					Dump(void);

protected:
	void					KillStrategy(void);

	CIndexedFiles*			GetIndexFiles(void);
	CIndexTreeFile*			GetIndexTree(void);

	uint32					NumNodes(void);
	lsize					NumMemoryNodes(void);
	lsize					NumMemoryElements(void);
	lsize					NumMemoryElements(size iSize);

	void					DebugKey(CChars* pszDest, uint8* puiKey, size iKeySize, bool bSkipRoot, bool bShowFlags, bool bShowSize, bool bKeyAlreadyReversed);

	bool					EvictNodeWithObject(CIndexTreeNodeFile* pcNode);
	CIndexTreeNodeFile*		GetRoot(void) const;
	CIndexTreeNodeFile*		GetMemoryNode(uint8* puiKey, size iKeySize);
	bool					EvictNode(CIndexTreeNodeFile* pcNode);
	size					GetNodeKey(CIndexTreeNodeFile* pcNode, uint8* puiDestKey, size iDestKeySize);
	size					GetNodeKeySize(CIndexTreeNodeFile* pcNode);

	lsize					GetSystemMemorySize(void);
	lsize					GetUserMemorySize(void);
	size					GetRootFlags(void) const;

	void					EvictAfterLookUp(uint8* puiKey, size iKeySize, bool bFound);
	size					PotentiallyEvict(uint8* puiKey, size iKeySize);
	bool					GetWithoutEviction(uint8* puiKey, size iKeySize, void* pvObject, size* piDataSize, size uiMaxDataSize);
	bool					PutWithoutEviction(uint8* puiKey, size iKeySize, void* pvObject, size iDataSize);
};


#endif // __INDEX_TREE_EVICTING_H__

