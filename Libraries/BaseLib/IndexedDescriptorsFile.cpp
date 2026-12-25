#include "Logger.h"
#include "IndexedDataCommon.h"
#include "IndexedDescriptorsFile.h"


//What each node with a record's descriptor says its data's size in memory is, on every build: what it is on the 64 bit
//one, sizeof(CIndexedDataDescriptor) being smaller on the others.
#define INDEXED_DESCRIPTOR_WRITTEN_SIZE		40


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Init(CIndexedDataCommon* pcIndexedData, CDurableFileController* pcDurableFileController, const char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy)
{
	return Init(pcIndexedData, pcDurableFileController, szSubDirectory, uiIndexCacheSize, cEvictionStrategy, NULL, LifeNull<CIndexTreeDataOrderer>());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Init(CIndexedDataCommon* pcIndexedData, CDurableFileController* pcDurableFileController, const char* szSubDirectory, lsize uiIndexCacheSize, CLifeInit<CIndexTreeEvictionStrategy> cEvictionStrategy, CIndexTreeEvictionCallback* pcEvictionCallback, CLifeInit<CIndexTreeDataOrderer> cDataOrderer)
{
	CIndexTreeEvictionCallback*	pcCallback;

	mpcIndexedData = pcIndexedData;
	if (pcEvictionCallback)
	{
		mcEvictionCallbackWrapper.Init(pcEvictionCallback, this);
		pcCallback = &mcEvictionCallbackWrapper;
	}
	else
	{
		mcEvictionCallbackWrapper.Init(NULL, NULL);
		pcCallback = this;
	}
	return mcIndexTree.Init(pcDurableFileController, szSubDirectory, uiIndexCacheSize, pcCallback, cEvictionStrategy, this, IKR_Yes, cDataOrderer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDescriptorsFile::Kill(void)
{
	mcIndexTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Remove(OIndex oi)
{
	return mcIndexTree.Remove((uint8*)&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Get(CIndexedDataDescriptor* pcDescriptor, OIndex oi)
{
	return mcIndexTree.Get((uint8*)&oi, sizeof(OIndex), pcDescriptor, NULL, sizeof(CIndexedDataDescriptor));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Get(CIndexedDataDescriptor* pcDescriptor, OIndex oi, bool bNoEviction)
{
	if (!bNoEviction)
	{
		return mcIndexTree.Get((uint8*)&oi, sizeof(OIndex), pcDescriptor, NULL, sizeof(CIndexedDataDescriptor));
	}
	else
	{
		return mcIndexTree.GetWithoutEviction((uint8*)&oi, sizeof(OIndex), pcDescriptor, NULL, sizeof(CIndexedDataDescriptor));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Set(CIndexedDataDescriptor* pcDescriptor, OIndex oi)
{
	return mcIndexTree.Put((uint8*)&oi, sizeof(OIndex), pcDescriptor, sizeof(CIndexedDataDescriptor));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Set(CIndexedDataDescriptor* pcDescriptor, OIndex oi, bool bNoEviction)
{
	if (!bNoEviction)
	{
		return mcIndexTree.Put((uint8*)&oi, sizeof(OIndex), pcDescriptor, sizeof(CIndexedDataDescriptor));
	}
	else
	{
		return mcIndexTree.PutWithoutEviction((uint8*)&oi, sizeof(OIndex), pcDescriptor, sizeof(CIndexedDataDescriptor));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::SetCache(void* pvCache, lsize uiDataSize, OIndex oi)
{
	CIndexTreeNode*			pcNode;
	CIndexedDataDescriptor*	pcDescriptor;

	pcNode = mcIndexTree.GetMemoryNode((uint8*)&oi, sizeof(OIndex));
	if (pcNode)
	{
		pcDescriptor = (CIndexedDataDescriptor*)pcNode->GetDataPtr();
		pcDescriptor->Cache(pvCache, uiDataSize);
		return true;
	}
	return false;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedDescriptorsFile::NumElements(void)
{
	return NumIndices();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CIndexedDescriptorsFile::NumUnread(void) const
{
	return mcIndexTree.NumUnread();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedDescriptorsFile::NumIndices(void)
{
	return mcIndexTree.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedDescriptorsFile::NumIndicesCached(void)
{
	return mcIndexTree.NumMemoryElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedDescriptorsFile::NumDatas(void) const
{
	return mpcIndexedData->NumDatas();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Flush(void)
{
	return mcIndexTree.Flush();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::IsFlushed(void)
{
	return mcIndexTree.IsFlushed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::GetIfInMemory(CIndexedDataDescriptor* pcDescriptor, OIndex oi)
{
	CIndexTreeNodeFile*		pcNode;
	CIndexedDataDescriptor*	pcReturn;

	pcNode = mcIndexTree.GetMemoryNode((uint8*)&oi, sizeof(OIndex));
	if (pcNode && pcNode->HasData() && !pcNode->IsDeleted())
	{
		//A key removed but not yet flushed still has its descriptor in the node, naming a block given back.
		pcReturn = (CIndexedDataDescriptor*)pcNode->GetDataPtr();
		if (pcDescriptor)
		{
			memcpy(pcDescriptor, pcReturn, sizeof(CIndexedDataDescriptor));
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Evict(OIndex oi)
{
	return mcIndexTree.Evict((uint8*)&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::Flush(OIndex oi)
{
	return mcIndexTree.Flush((uint8*)&oi, sizeof(OIndex));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize)
{
	OIndex	oi;

#ifdef _DEBUG
	if (iKeySize != sizeof(OIndex))
	{
		return gcLogger.Error2(__METHOD__, " Key evicted was not an OIndex.", NULL);
	}

	if (iDataSize != sizeof(CIndexedDataDescriptor))
	{
		return gcLogger.Error2(__METHOD__, " Data evicted was not an CIndexedDataDescriptor.", NULL);
	}
#endif // _DEBUG

	oi = *((OIndex*)pvKey);
	return mpcIndexedData->EvictData(oi, (CIndexedDataDescriptor*)pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedDescriptorsFile::GetSystemMemorySize(void)
{
	return mcIndexTree.GetSystemMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexedDescriptorsFile::GetRootFlags(void) const
{
	return mcIndexTree.GetRootFlags();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDescriptorsFile::Dump(void)
{
	mcIndexTree.Dump();
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::ValidateIndex(void)
{
	return mcIndexTree.ValidateIndexTree();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexedDescriptorsFile::IndexTreeDataSize(size uiSourceSize)
{
	if (uiSourceSize != 0)
	{
		return sizeof(SIndexedFileDataDescriptor);
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::IndexTreeWriteData(void* pvDataBuffer, void* pvSource, size iFileDataSize, size uiSourceDataSize)
{
	SIndexedFileDataDescriptor	sFileDescriptor;

	//The buffer may not be aligned for the descriptor.
	((CIndexedDataDescriptor*)pvSource)->GetFileDescriptor(&sFileDescriptor);
	memcpy(pvDataBuffer, &sFileDescriptor, sizeof(SIndexedFileDataDescriptor));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDescriptorsFile::IndexTreeReadData(void* pvDest, void* pvDataBuffer, size uiDestDataSize, size iFileDataSize)
{
	SIndexedFileDataDescriptor	sFileDescriptor;

	if ((uiDestDataSize != sizeof(CIndexedDataDescriptor)) || (iFileDataSize != sizeof(SIndexedFileDataDescriptor)))
	{
		return gcLogger.Error2(__METHOD__, " Descriptor size [", SizeToString(iFileDataSize), "] in the file should be [", SizeToString(sizeof(SIndexedFileDataDescriptor)), "].", NULL);
	}

	memcpy(&sFileDescriptor, pvDataBuffer, sizeof(SIndexedFileDataDescriptor));
	((CIndexedDataDescriptor*)pvDest)->Init(&sFileDescriptor);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIndexedDescriptorsFile::IndexTreeSourceSizeToFile(size uiSourceSize)
{
	return (uiSourceSize != 0) ? INDEXED_DESCRIPTOR_WRITTEN_SIZE : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// This build's size, whichever build wrote the node.
//
//////////////////////////////////////////////////////////////////////////
size CIndexedDescriptorsFile::IndexTreeSourceSizeFromFile(size uiWrittenSize)
{
	return (uiWrittenSize != 0) ? sizeof(CIndexedDataDescriptor) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CIndexedDescriptorsFile::StartIteration(SIndexTreeFileIterator* psIterator, void* pvData, size* piDataSize, size iMaxDataSize)
{
	OIndex	oi;
	size	iKeySize;
	bool	bExists;

	bExists = mcIndexTree.StartIteration(psIterator, (uint8*)&oi, &iKeySize, sizeof(OIndex), pvData, piDataSize, iMaxDataSize);
	if (bExists)
	{
		return oi;
	}
	else
	{
		return INVALID_O_INDEX;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CIndexedDescriptorsFile::Iterate(SIndexTreeFileIterator* psIterator, void* pvData, size* piDataSize, size iMaxDataSize)
{
	OIndex	oi;
	size	iKeySize;
	bool	bExists;

	bExists = mcIndexTree.Iterate(psIterator, (uint8*)&oi, &iKeySize, sizeof(OIndex), pvData, piDataSize, iMaxDataSize);
	if (bExists)
	{
		return oi;
	}
	else
	{
		return INVALID_O_INDEX;
	}
}

