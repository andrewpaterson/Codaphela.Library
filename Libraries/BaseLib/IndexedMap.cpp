#include "Logger.h"
#include "FileBasic.h"
#include "MemoryFile.h"
#include "IndexedCache.h"
#include "IndexedMap.h"
#include "IndexedDataEvictionCallback.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::Init(CDurableFileController* pcDurableFileControl, char* szSubDirectory, const char* szDataExtension, const char* szDescriptorName, const char* szDescriptorRewrite, lsize iDataCacheSize, EIndexWriteThrough eWriteThrough)
{
	return Init(pcDurableFileControl, szSubDirectory, szDataExtension, szDescriptorName, szDescriptorRewrite, iDataCacheSize, eWriteThrough, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, const char* szDataExtension, const char* szDescriptorName, const char* szDescriptorRewrite, lsize iDataCacheSize, EIndexWriteThrough eWriteThrough, CIndexedDataEvictionCallback* pcEvictionUserCallback)
{
	bool	bIndices;
	bool	bData;
	bool	bResult;

	CIndexedDataCommon::Init(pcEvictionUserCallback);

	meWriteThrough = eWriteThrough;

	pcDurableFileControl->Begin();

	//Both, whatever the first returns, so Kill has both to kill.
	bIndices = InitIndices(pcDurableFileControl);
	bData = mcData.Init(pcDurableFileControl, szSubDirectory, szDataExtension, szDescriptorName, szDescriptorRewrite, iDataCacheSize, eWriteThrough, this);

	bResult = bIndices && bData && pcDurableFileControl->End();
	if (!bResult)
	{
		pcDurableFileControl->Abort();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedMap::Kill(void)
{
	mcData.Kill();

	mcDescriptorsFile.Kill();
	mcDescriptors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::CanKill(void)
{
	if (!mcData.IsFlushed())
	{
		return false;
	}
	if (!mbDescriptorsWritten)
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::InitIndices(CDurableFileController* pcDurableFileControl)
{
	mbDescriptorsWritten = true;
	mcDescriptors.Init(true);
	mcDescriptorsFile.Init(pcDurableFileControl, "Descriptors.IDX", "_Descriptors.IDX");

	if (mcDescriptorsFile.Exists())
	{
		return ReadDescriptors();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The file holds what is kept on disk of each descriptor, the same bytes on
// every build.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::ReadDescriptors(void)
{
	CMapLongTemplate<SIndexedFileDataDescriptor>	cFileDescriptors;
	SMapIterator									sIter;
	OIndex*											poi;
	SIndexedFileDataDescriptor*						psFileDescriptor;
	CIndexedDataDescriptor							cDescriptor;
	bool											bExists;

	if (!cFileDescriptors.Read(&mcDescriptorsFile))
	{
		return gcLogger.Error2(__METHOD__, " Could not read the descriptors in [", mcDescriptorsFile.GetFilename(), "].", NULL);
	}

	bExists = cFileDescriptors.StartIteration(&sIter, (void**)&poi, NULL, (void**)&psFileDescriptor, NULL);
	while (bExists)
	{
		cDescriptor.Init(psFileDescriptor);
		mcDescriptors.Put(*poi, &cDescriptor);
		bExists = cFileDescriptors.Iterate(&sIter, (void**)&poi, NULL, (void**)&psFileDescriptor, NULL);
	}
	cFileDescriptors.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a memory file closed and killed once its bytes are used, each user between with its own.
bool CIndexedMap::WriteDescriptors(void)
{
	CMapLongTemplate<SIndexedFileDataDescriptor>	cFileDescriptors;
	SMapIterator									sIter;
	OIndex*											poi;
	CIndexedDataDescriptor*							pcDescriptor;
	SIndexedFileDataDescriptor						sFileDescriptor;
	CMemoryFile										cMemory;
	CFileBasic										cFile;
	bool											bExists;
	bool											bResult;

	cFileDescriptors.Init(true);
	bExists = mcDescriptors.StartIteration(&sIter, (void**)&poi, NULL, (void**)&pcDescriptor, NULL);
	while (bExists)
	{
		pcDescriptor->GetFileDescriptor(&sFileDescriptor);
		cFileDescriptors.Put(*poi, &sFileDescriptor);
		bExists = mcDescriptors.Iterate(&sIter, (void**)&poi, NULL, (void**)&pcDescriptor, NULL);
	}

	//Through memory, to write from the file's start: an earlier Flush in the same bracket left it at the end.
	cMemory.Init();
	cFile.Init(&cMemory);
	bResult = cFile.Open(EFM_Write_Create);
	bResult = bResult && cFileDescriptors.Write(&cFile);
	bResult = bResult && (mcDescriptorsFile.Write(0, cMemory.GetBufferPointer(), cMemory.GetBufferSize(), 1) == 1);
	cFile.Close();
	cFile.Kill();
	cMemory.Kill();
	cFileDescriptors.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::DescriptorEvicted(OIndex oi, void* pvCache, lsize uiDataSize)
{
	if (mpcIndexedDataEvictionCallback)
	{
		return mpcIndexedDataEvictionCallback->IndexEvicted(oi, pvCache, uiDataSize);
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
bool CIndexedMap::GetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor, bool bNoEviction)
{
	CIndexedDataDescriptor* pcResult;

	pcResult = mcDescriptors.Get(oi);
	if (pcResult)
	{
		if (pcDescriptor)
		{
			memcpy(pcDescriptor, pcResult, sizeof(CIndexedDataDescriptor));
		}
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
bool CIndexedMap::SetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor, bool bNoEviction)
{
	CIndexedDataDescriptor*	pcExistingDescriptor;
	bool					bUpdated;

	pcExistingDescriptor = mcDescriptors.Get(oi);
	if (!pcExistingDescriptor)
	{
		mbDescriptorsWritten = false;
		return mcDescriptors.Put(oi, pcDescriptor);
	}
	else
	{
		bUpdated = pcExistingDescriptor->Update(pcDescriptor);
		if (bUpdated)
		{
			mbDescriptorsWritten = false;
		}
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::UpdateDescriptorCache(OIndex oi, void* pvCache, lsize uiDataSize)
{
	CIndexedDataDescriptor* pcDescriptor;

	pcDescriptor = mcDescriptors.Get(oi);
	if (pcDescriptor)
	{
		pcDescriptor->Cache(pvCache, uiDataSize);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::RemoveDescriptor(OIndex oi)
{
	mbDescriptorsWritten = false;
	return mcDescriptors.Remove(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::Flush(bool bClearCache)
{
	bool		bResult;

	bResult = mcData.Flush(bClearCache);
	if (!mbDescriptorsWritten)
	{
		mbDescriptorsWritten = WriteDescriptors();
		bResult &= mbDescriptorsWritten;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedMap::NumIndices(void)
{
	return mcDescriptors.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedMap::NumIndicesCached(void)
{
	return mcDescriptors.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::IsDirty(OIndex oi)
{
	CIndexedDataDescriptor*		pcKeyDescriptor;
	SIndexedCacheDescriptor*	psDataDescriptor;

	pcKeyDescriptor = mcDescriptors.Get(oi);
	if (pcKeyDescriptor)
	{
		if (pcKeyDescriptor->GetCache())
		{
			psDataDescriptor = (SIndexedCacheDescriptor*)RemapSinglePointer(pcKeyDescriptor->GetCache(), -(ptrdiff_t)sizeof(SIndexedCacheDescriptor));
			if (psDataDescriptor->iFlags & CACHE_DESCRIPTOR_FLAG_DIRTY)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::EvictData(OIndex oi, CIndexedDataDescriptor* pcDescriptor)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedMap::TestGetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor)
{
	return GetDescriptor(oi, pcDescriptor);
}

