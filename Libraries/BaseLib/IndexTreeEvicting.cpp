#include "Logger.h"
#include "StackMemory.h"
#include "IndexTreeFileDefaultDataCallback.h"
#include "IndexTreeEvicting.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Init(CDurableFileController* pcDurableFileControl, char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, EIndexKeyReverse eKeyReverse)
{
	return Init(pcDurableFileControl, szSubDirectory, uiCutoff, pcIndexTreeEvictionCallback, cEvictionStrategy, pcWriterCallback, LifeLocal<CMallocator>(&gcSystemAllocator), IWT_Yes, eKeyReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, EIndexWriteThrough eWriteThrough, EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	return Init(pcDurableFileControl, szSubDirectory, uiCutoff, pcIndexTreeEvictionCallback, cEvictionStrategy, pcWriterCallback, LifeLocal<CMallocator>(&gcSystemAllocator), eWriteThrough, eKeyReverse, cDataOrderer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, EIndexWriteThrough eWriteThrough, EIndexKeyReverse eKeyReverse)
{
	return Init(pcDurableFileControl, szSubDirectory, uiCutoff, pcIndexTreeEvictionCallback, cEvictionStrategy, pcWriterCallback, LifeLocal<CMallocator>(&gcSystemAllocator), eWriteThrough, eKeyReverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexWriteThrough eWriteThrough, EIndexKeyReverse eKeyReverse)
{
	return Init(pcDurableFileControl, szSubDirectory, uiCutoff, pcIndexTreeEvictionCallback, cEvictionStrategy, pcWriterCallback, cMalloc, eWriteThrough, eKeyReverse, LifeNull<CIndexTreeDataOrderer>());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, lsize uiCutoff, CIndexTreeEvictionCallback* pcIndexTreeEvictionCallback, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeFileDataCallback* pcWriterCallback, CLifeInit<CMallocator> cMalloc, EIndexWriteThrough eWriteThrough, EIndexKeyReverse eKeyReverse, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	bool	bResult;

	cEvictionStrategy.ConfigureLife(&mcEvictionStrategy, &mpcEvictionStrategy);
	mpcIndexTreeEvictionCallback = pcIndexTreeEvictionCallback;

	if (pcWriterCallback == NULL)
	{
		pcWriterCallback = &gcIndexTreeFileDefaultCallback;
	}

	muiCutoff = uiCutoff;

	bResult = mcIndexTree.Init(pcDurableFileControl, szSubDirectory, pcWriterCallback, cMalloc, eWriteThrough, eKeyReverse, cDataOrderer);

	if (mpcEvictionStrategy)
	{
		mpcEvictionStrategy->SetIndexTree(this);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvicting::Kill(void)
{
	mcEvictionStrategy.Kill();
	mcIndexTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Kill without flushing (see CIndexTreeFile::Discard).
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvicting::Discard(void)
{
	mcEvictionStrategy.Kill();
	mcIndexTree.Discard();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Get(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize)
{
	bool	bFound;

	bFound = mcIndexTree.Get(puiKey, iKeySize, pvData, piDataSize, uiMaxDataSize);
	if (bFound)
	{
		PotentiallyEvict(puiKey, iKeySize);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::GetWithoutEviction(uint8* puiKey, size iKeySize, void* pvData, size* piDataSize, size uiMaxDataSize)
{
	bool	bResult;

	bResult = mcIndexTree.Get(puiKey, iKeySize, pvData, piDataSize, uiMaxDataSize);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Put(uint8* puiKey, size iKeySize, const void* pvData, size iDataSize)
{
	bool	bResult;

	bResult = mcIndexTree.Put(puiKey, iKeySize, pvData, iDataSize);
	PotentiallyEvict(puiKey, iKeySize);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::PutWithoutEviction(uint8* puiKey, size iKeySize, void* pvData, size iDataSize)
{
	bool	bResult;

	bResult = mcIndexTree.Put(puiKey, iKeySize, pvData, iDataSize);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Remove(uint8* puiKey, size iKeySize)
{
	bool	bFound;

	bFound = mcIndexTree.Remove(puiKey, iKeySize);
	if (bFound)
	{
		PotentiallyEvict(puiKey, iKeySize);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::HasKey(uint8* puiKey, size iKeySize)
{
	bool	bFound;

	bFound = mcIndexTree.HasKey(puiKey, iKeySize);
	if (bFound)
	{
		PotentiallyEvict(puiKey, iKeySize);
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeEvicting::GetDataSize(uint8* puiKey, size iKeySize)
{
	size	uiSize;

	uiSize = mcIndexTree.GetDataSize(puiKey, iKeySize);
	PotentiallyEvict(puiKey, iKeySize);
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeEvicting::PotentiallyEvict(uint8* puiKey, size iKeySize)
{
	lsize					uiLastSize;
	lsize					uiSize;
	CIndexTreeNodeFile*		pcDontEvict;
	bool					bResult;
	CChars					sz;
	size					iEvicted;
	bool					bFlushedDeleted;

	uiLastSize = 0;
	pcDontEvict = mcIndexTree.GetMemoryNode(puiKey, iKeySize);
	iEvicted = 0;
	bFlushedDeleted = false;

	if (mpcEvictionStrategy)
	{
		for (;;)
		{
			uiSize = mcIndexTree.GetSystemMemorySize();
			if ((uiSize <= muiCutoff) || (uiSize == uiLastSize))
			{
				return iEvicted;
			}

			bResult = mpcEvictionStrategy->Run(pcDontEvict);
			uiLastSize = uiSize;
			if (!bResult && !bFlushedDeleted && (mcIndexTree.meWriteThrough == IWT_No))
			{
				//Removed keys (written back) keep their memory until their removal is written, and the strategy only
				//evicts keys that have data: write the removals and try again.  The touched key's node may be gone.
				bFlushedDeleted = true;
				mcIndexTree.FlushDeleted();
				pcDontEvict = mcIndexTree.GetMemoryNode(puiKey, iKeySize);
				uiLastSize = 0;
				continue;
			}
			if (!bResult)
			{
				sz.Init();
				sz.AppendData2((const char*)puiKey, iKeySize);
				gcLogger.Error2(__METHOD__, " Could not evict anything while touching key [", sz.Text(), "].  Tree size [", LongToString((uint64)uiSize), "] could not be reduced below cache size [", LongToString((uint64)muiCutoff), "].", NULL);
				sz.Kill();
				return iEvicted;
			}

			iEvicted++;
		}
	}
	else
	{
		uiSize = mcIndexTree.GetSystemMemorySize();
		if (uiSize <= muiCutoff)
		{
			return 0;
		}
		else
		{
			sz.Init();
			sz.AppendData2((const char*)puiKey, iKeySize);
			gcLogger.Error2(__METHOD__, " Could not anything while touching evict key [", sz.Text(), "].  Tree size [", LongToString((uint64)uiSize), "] could not be reduced below cache size [", LongToString((uint64)muiCutoff), "].", NULL);
			sz.Kill();
			return 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Evict(uint8* puiKey, size iKeySize)
{
	CIndexTreeNodeFile* pcNode;

	pcNode = mcIndexTree.GetMemoryNode(puiKey, iKeySize);
	if (pcNode)
	{
		return EvictNode(pcNode);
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
bool CIndexTreeEvicting::EvictNodeWithObject(CIndexTreeNodeFile* pcNode)
{
	CStackMemory<32>	cStack;
	uint8*				pvMem;
	size				iKeySize;
	bool				bResult;
	void*				pvData;
	size				uiDataSize;

	if (mpcIndexTreeEvictionCallback)
	{
		iKeySize = mcIndexTree.GetNodeKeySize(pcNode);
		pvMem = (uint8*)cStack.Init(iKeySize + 1);
		mcIndexTree.GetNodeKey(pcNode, pvMem, iKeySize + 1);
		pvMem[iKeySize] = 0;
		pvData = pcNode->GetDataPtr();
		uiDataSize = pcNode->GetDataSize();

		// mpcIndexTreeEvictionCallback->IndexTreeNodeEvicted calls
		//   CIndexedDescriptorsFile::IndexTreeNodeEvicted
		//   CIndexedData::EvictData
		//   CIndexedFilesEvicting::Evict
		//     mpcEvictionCallback->DescriptorEvicted
		//       CIndexedData::DescriptorEvicted (which tries to evict the node again)
		//         mpcIndexedDataEvictionCallback->IndexEvicted
		//

		bResult = mpcIndexTreeEvictionCallback->IndexTreeNodeEvicted(pvMem, iKeySize, pvData, uiDataSize);

		cStack.Kill();
		return bResult;
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Flush(uint8* puiKey, size iKeySize)
{
	return mcIndexTree.Flush(puiKey, iKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::IsWriteThrough(void) const
{
	return mcIndexTree.IsWriteThrough();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvicting::SetDiagnosticCallback(CIndexTreeFileDiagnosticCallback* pcCallback)
{
	return mcIndexTree.SetDiagnosticCallback(pcCallback);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Flush(void)
{
	return mcIndexTree.Flush();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::IsFlushed(void)
{
	return mcIndexTree.IsFlushed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::ValidateIndexTree(void)
{
	return mcIndexTree.ValidateIndexTree();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::ValidateIndexTree(bool bReadNodes)
{
	return mcIndexTree.ValidateIndexTree(bReadNodes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::HasDiagnosticCallback(void) const
{
	return mcIndexTree.HasDiagnosticCallback();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeDataOrderer* CIndexTreeEvicting::GetDataOrderer(void) const
{
	return mcIndexTree.GetDataOrderer();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexedFiles* CIndexTreeEvicting::GetIndexFiles(void)
{
	return mcIndexTree.GetIndexFiles();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeFile* CIndexTreeEvicting::GetIndexTree(void)
{
	return &mcIndexTree;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CIndexTreeEvicting::NumNodes(void)
{
	return mcIndexTree.NumNodes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeEvicting::NumMemoryNodes(void)
{
	return mcIndexTree.NumMemoryNodes();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexTreeEvicting::NumElements(void)
{
	SIndexTreeFileIterator	sIter;
	int64					iCount;
	bool					bExists;

	iCount = 0;
	bExists = StartIteration(&sIter, NULL, NULL, 0, NULL, NULL, 0);
	while (bExists)
	{
		iCount++;
		bExists = Iterate(&sIter, NULL, NULL, 0, NULL, NULL, 0);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeEvicting::NumMemoryElements(void)
{
	return mcIndexTree.NumMemoryElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeEvicting::NumMemoryElements(size iSize)
{
	return mcIndexTree.NumMemoryElements(iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvicting::DebugKey(CChars* pszDest, uint8* puiKey, size iKeySize, bool bSkipRoot, bool bShowFlags, bool bShowSize, bool bKeyAlreadyReversed)
{
	return mcIndexTree.DebugKey(pszDest, puiKey, iKeySize, bSkipRoot, bShowFlags, bShowSize, bKeyAlreadyReversed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvicting::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz, true, true);
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexTreeEvicting::Print(CChars* pszDest, bool bShowFlags, bool bShowSize)
{
	CChars	sz;

	sz.Init();
	sz.Append("= [IndexTreeEvicting]  ");
	if (bShowSize)
	{
		sz.Append("[");
		sz.Append((uint64)mcIndexTree.GetUserMemorySize());
		sz.Append(" / ");
		sz.Append((uint64)muiCutoff);
		sz.Append("] ");
	}

	sz.Append('=', mcIndexTree.GetRoot()->NumIndexes() * 2 - sz.Length() + 20);
	pszDest->AppendNewLine(sz);
	sz.Kill();

	mcIndexTree.PrintChildren(pszDest, bShowFlags, bShowSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeFile* CIndexTreeEvicting::GetRoot(void) const
{
	return mcIndexTree.GetRoot();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexTreeNodeFile* CIndexTreeEvicting::GetMemoryNode(uint8* puiKey, size iKeySize)
{
	return mcIndexTree.GetMemoryNode(puiKey, iKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::EvictNode(CIndexTreeNodeFile* pcNode)
{
	bool bEvict;

	//The tree's answer, not the node's: a key removed but not yet flushed still has its bytes in the node.
	if (mcIndexTree.HasData(pcNode))
	{
		bEvict = EvictNodeWithObject(pcNode);
	}
	else
	{
		bEvict = true;
	}

	if (bEvict)
	{
		return mcIndexTree.Evict(pcNode);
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
size CIndexTreeEvicting::GetNodeKey(CIndexTreeNodeFile* pcNode, uint8* puiDestKey, size iDestKeySize)
{
	return mcIndexTree.GetNodeKey(pcNode, puiDestKey, iDestKeySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeEvicting::GetNodeKeySize(CIndexTreeNodeFile* pcNode)
{
	return mcIndexTree.GetNodeKeySize(pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeEvicting::GetSystemMemorySize(void)
{
	return mcIndexTree.GetSystemMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexTreeEvicting::GetUserMemorySize(void)
{
	return mcIndexTree.GetUserMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexTreeEvicting::GetRootFlags(void) const
{
	return mcIndexTree.GetRoot()->GetFlags();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::StartIteration(SIndexTreeFileIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize)
{
	bool	bResult;

	bResult = mcIndexTree.StartIteration(psIterator, puiKey, piKeySize, iMaxKeySize, pvData, piDataSize, iMaxDataSize);
	if (bResult)
	{
		PotentiallyEvict(psIterator->acKey.GetData(), psIterator->iKeyLength);
	}
	else
	{
		PotentiallyEvict(NULL, 0);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexTreeEvicting::Iterate(SIndexTreeFileIterator* psIterator, uint8* puiKey, size* piKeySize, size iMaxKeySize, void* pvData, size* piDataSize, size iMaxDataSize)
{

	bool	bResult;

	bResult = mcIndexTree.Iterate(psIterator, puiKey, piKeySize, iMaxKeySize, pvData, piDataSize, iMaxDataSize);
	if (bResult)
	{
		PotentiallyEvict(psIterator->acKey.GetData(), psIterator->iKeyLength);
	}
	else
	{
		PotentiallyEvict(NULL, 0);
	}
	return bResult;
}

