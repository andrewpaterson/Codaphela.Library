#include "Logger.h"
#include "LogString.h"
#include "MemoryCacheAllocation.h"
#include "StackMemory.h"
#include "IndexTree.h"
#include "IndexedFilesEvictionCallback.h"
#include "IndexedFilesEvicting.h"
#include "MapHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::Init(CDurableFileController* pcDurableFileControl, const char* szSubDirectory, const char* szDataExtension, const char* szDescriptorName, const char* szDescriptorRewrite, lsize iCacheSize, EIndexWriteThrough eWriteThrough, CIndexedFilesEvictionCallback* pcEvictionCallback)
{
	bool	bResult;

	meWriteThrough = eWriteThrough;
	mpcEvictionCallback = pcEvictionCallback;

	mcDataFiles.Init(pcDurableFileControl, szSubDirectory, szDataExtension, szDescriptorName, szDescriptorRewrite);
	bResult = mcDataFiles.ReadIndexedFileDescriptors();

	if (iCacheSize != 0)
	{
		mcDataCache.Init(iCacheSize, this);
		mbCaching = true;
	}
	else
	{
		mcDataCache.Zero();
		mbCaching = false;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFilesEvicting::Kill(void)
{
	if (mbCaching)
	{
		if (!IsFlushed())
		{
			gcLogger.Error2(__METHOD__, " Flush must called before Kill.", NULL);
			return;
		}
		mcDataCache.Kill();
	}
	mcDataFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::GetData(OIndex oi, CIndexedDataDescriptor* pcExistingDescriptor, void* pvData, lsize uiMaxDataSize)
{
	bool					bResult;
	void*					pvCache;
	CIndexedCacheResult		cResult;
	lsize					uiDataSize;
	CFileDataIndex			cDataIndex;

	//The descriptor has always been set prior to calling this.

	pvCache = pcExistingDescriptor->GetCache();
	if (pvCache != NULL)
	{
		//Data already in cache so just copy it into pvData.  Assume pvData is large enough.
		uiDataSize = pcExistingDescriptor->GetCacheDataSize();
		memcpy(pvData, pvCache, MinDataSize(uiDataSize, uiMaxDataSize));
		return true;
	}
	else
	{
		//Data not in cache.
		uiDataSize = pcExistingDescriptor->GetFileDataSize();
		cDataIndex = pcExistingDescriptor->GetFileDataIndex();
		cResult.Fail();
		if (mbCaching && mcDataCache.CanCache(uiDataSize))
		{
			cResult = CacheAllocate(oi, uiDataSize);
		}
		if (cResult.IsCached())
		{
			pvCache = cResult.GetCache();
			bResult = mcDataFiles.Read(&cDataIndex, pvCache);
			if (!bResult)
			{
				mcDataCache.Invalidate(pvCache);
				return false;
			}
			memcpy(pvData, pvCache, MinDataSize(uiDataSize, uiMaxDataSize));
			mpcEvictionCallback->UpdateDescriptorCache(oi, pvCache, uiDataSize);
			return true;
		}

		//Not caching, too large to cache, or the cache can't make room: read only what the caller has room for.
		if (MinDataSize(uiDataSize, uiMaxDataSize) == uiDataSize)
		{
			return mcDataFiles.Read(&cDataIndex, pvData);
		}
		else
		{
			return mcDataFiles.ReadPart(&cDataIndex, pvData, uiMaxDataSize);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::Flush(bool bClearCache)
{
	bool						bResult;
	void*						pvData;
	SIndexedCacheDescriptor*	psDescriptor;

	if (mbCaching)
	{
		bResult = true;
		pvData = mcDataCache.StartIteration();
		while (pvData)
		{
			psDescriptor = mcDataCache.GetDescriptor(pvData);
			bResult &= WriteEvictedData1b(psDescriptor, pvData, CC_No, true);
			pvData = mcDataCache.Iterate(pvData);
		}

		//Only once every record is written: a block no descriptor points at would hide later changes to its record.
		if (bClearCache && bResult)
		{
			pvData = mcDataCache.StartIteration();
			while (pvData)
			{
				psDescriptor = mcDataCache.GetDescriptor(pvData);
				bResult &= mpcEvictionCallback->UpdateDescriptorCache(psDescriptor->oi, NULL, 0);
				mpcEvictionCallback->DescriptorEvicted(psDescriptor->oi, pvData, psDescriptor->GetSize());
				pvData = mcDataCache.Iterate(pvData);
			}
			mcDataCache.Clear();
		}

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
bool CIndexedFilesEvicting::IsFlushed(void)
{
	void*						pvData;
	SIndexedCacheDescriptor*	psDescriptor;

	if (mbCaching)
	{
		pvData = mcDataCache.StartIteration();
		while (pvData)
		{
			psDescriptor = mcDataCache.GetDescriptor(pvData);
			if (psDescriptor->iFlags & CACHE_DESCRIPTOR_FLAG_DIRTY)
			{
				return false;
			}
			pvData = mcDataCache.Iterate(pvData);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedFilesEvicting::NumCached(void)
{
	if (mbCaching)
	{
		return mcDataCache.NumCached();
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
lsize CIndexedFilesEvicting::NumCached(lsize iSize)
{
	if (mbCaching)
	{
		return mcDataCache.NumCached(iSize);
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
size CIndexedFilesEvicting::NumFiles(void) const
{
	return mcDataFiles.NumFiles();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedFilesEvicting::NumDatas(void)
{
	return mcDataFiles.NumDatas();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedFilesEvicting::NumDatas(lsize iDataSize)
{
	return mcDataFiles.NumDatas(iDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedFilesEvicting::InvalidateData(CIndexedDataDescriptor* pcDescriptor)
{
	CFileDataIndex	cDataIndex;
	void*			pvCache;

	cDataIndex = pcDescriptor->GetFileDataIndex();
	if (mbCaching)
	{
		if (meWriteThrough == IWT_Yes)
		{
			mcDataCache.Invalidate(pcDescriptor->GetCache());
			mcDataFiles.Delete(&cDataIndex);
		}
		else if (meWriteThrough == IWT_No)
		{
			pvCache = pcDescriptor->GetCache();
			if (pvCache)
			{
				mcDataCache.Invalidate(pcDescriptor->GetCache());
				mcDataFiles.Delete(&cDataIndex);
			}
			else
			{
				mcDataFiles.Delete(&cDataIndex);
			}
		}
		else
		{
			gcLogger.Error2(__METHOD__, " Don't know how to flush data with Write Through [IWT_Unknown].", NULL);
			return;
		}
	}
	else
	{
		mcDataFiles.Delete(&cDataIndex);
	}
}


// X. No cache, no file
// X. Cache same size, no file
// X. Cache diff size, no file
// X. No cache, file same size
// X. No cache, file diff size
// X. Cache same size, file
// X. Cache diff size, file
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::SetData(OIndex oi, CIndexedDataDescriptor* pcDescriptor, const void* pvData, lsize uiDataSize)
{
	bool					bResult;
	void*					pvNewCache;
	CIndexedDataDescriptor	cResultDescriptor;
	CFilePosIndex			cPosIndex;
	lsize					uiFileDataSize;

	pvNewCache = NULL;
	if (mbCaching && mcDataCache.CanCache(uiDataSize))
	{
		pvNewCache = SetCacheData(oi, pcDescriptor, pvData, uiDataSize);
	}

	if (pvNewCache != NULL)
	{
		bResult = true;
		if (meWriteThrough == IWT_Yes)
		{
			bResult = WriteThroughData(pcDescriptor, pvData, uiDataSize, &cPosIndex);
			if (bResult)
			{
				uiFileDataSize = uiDataSize;
			}
			else
			{
				//The file keeps the old bytes.  The cache has the new ones, which the next flush tries to write again.
				uiFileDataSize = (pcDescriptor != NULL) ? pcDescriptor->GetFileDataSize() : 0;
				mcDataCache.SetDirty(pvNewCache);
			}
		}
		else if (meWriteThrough == IWT_No)
		{
			mcDataCache.SetDirty(pvNewCache);
			if (pcDescriptor != NULL)
			{
				cPosIndex = *pcDescriptor->GetFilePosIndex();
				uiFileDataSize = pcDescriptor->GetFileDataSize();
			}
			else
			{
				cPosIndex.Init();
				uiFileDataSize = 0;
			}
		}
		else
		{
			gcLogger.Error2(__METHOD__, " Don't know how to set data with Write Through [IWT_Unknown].", NULL);
			return false;
		}
	}
	else
	{
		//Not caching, too large to cache, or the cache can't make room: straight to its file.
		if (!WriteThroughData(pcDescriptor, pvData, uiDataSize, &cPosIndex))
		{
			//The record stays as it was, in its file and in the cache.
			return false;
		}
		if (pcDescriptor != NULL)
		{
			mcDataCache.Invalidate(pcDescriptor->GetCache());
		}
		uiFileDataSize = uiDataSize;
		bResult = true;
	}

	cResultDescriptor.Init(uiFileDataSize, &cPosIndex, uiDataSize, pvNewCache);
	bResult &= mpcEvictionCallback->SetDescriptor(oi, &cResultDescriptor);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexedFilesEvicting::SetCacheData(OIndex oi, CIndexedDataDescriptor* pcDescriptor, const void* pvData, lsize uiDataSize)
{
	void*					pvExistingCache;
	void*					pvNewCache;
	CIndexedCacheResult		cCacheResult;

	if (pcDescriptor != NULL)
	{
		pvExistingCache = pcDescriptor->GetCache();
	}
	else
	{
		pvExistingCache = NULL;
	}

	//Data not cached.
	if (pvExistingCache == NULL)
	{
		//Data not cached.  File not written.  (New Data).
		cCacheResult = CacheAllocate(oi, uiDataSize);
		if (!cCacheResult.IsCached())
		{
			return NULL;
		}
		pvNewCache = cCacheResult.GetCache();
		memcpy(pvNewCache, pvData, uiDataSize);
		return pvNewCache;
	}
	else
	{
		if (uiDataSize == pcDescriptor->GetCacheDataSize())
		{
			//Descriptor size same as Set size.  Cached data.  File exists.
			memcpy(pvExistingCache, pvData, uiDataSize);
			return pvExistingCache;
		}
		else
		{
			//Making room can evict the record's own old bytes, which moves them to its file.
			cCacheResult = CacheAllocate(oi, uiDataSize);
			mpcEvictionCallback->GetDescriptor(oi, pcDescriptor, true);
			if (!cCacheResult.IsCached())
			{
				return NULL;
			}

			pvNewCache = cCacheResult.GetCache();
			memcpy(pvNewCache, pvData, uiDataSize);
			mcDataCache.Invalidate(pcDescriptor->GetCache());
			return pvNewCache;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the record to its slot, or to a new one if it has none or its size
// changed.  pcPosIndex is where the record's bytes are after that: where
// they were, if false is returned as the write failed.
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::WriteThroughData(CIndexedDataDescriptor* pcDescriptor, const void* pvData, lsize uiDataSize, CFilePosIndex* pcPosIndex)
{
	CFileDataIndex			cDataIndex;
	CFileDataIndex			cNewDataIndex;

	if ((pcDescriptor == NULL) || (!pcDescriptor->HasFile()))
	{
		//File not written.
		cNewDataIndex = mcDataFiles.WriteNew(pvData, uiDataSize);
		*pcPosIndex = cNewDataIndex.ToFilePosIndex(uiDataSize);
		return cNewDataIndex.HasFile();
	}

	//File exists.
	*pcPosIndex = *pcDescriptor->GetFilePosIndex();
	cDataIndex = pcDescriptor->GetFileDataIndex();
	if (uiDataSize == pcDescriptor->GetFileDataSize())
	{
		//Descriptor size same as Set size.
		return mcDataFiles.WriteExisting(&cDataIndex, pvData, uiDataSize);
	}

	//Descriptor size different to Set size.  The old slot is emptied only once the new one is written.
	cNewDataIndex = mcDataFiles.WriteNew(pvData, uiDataSize);
	if (!cNewDataIndex.HasFile())
	{
		return false;
	}
	*pcPosIndex = cNewDataIndex.ToFilePosIndex(uiDataSize);
	mcDataFiles.Delete(&cDataIndex);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::CacheDataEvicted(void* pvData, SMemoryCacheDescriptor* psDescriptor)
{
	bool						bResult;
	SIndexedCacheDescriptor*	psIndexedDescriptor;

	psIndexedDescriptor = (SIndexedCacheDescriptor*)psDescriptor;
	bResult = WriteEvictedData1b(psIndexedDescriptor, pvData, CC_YesDontInvalidate, false);
	if (!bResult)
	{
		//It stays in the cache, to be written by the next flush.
		return gcLogger.Error2(__METHOD__, " Could not write evicted data with index [", IndexToString(psIndexedDescriptor->oi), "].", NULL);
	}

	//The record is in its file, whatever the callback makes of it.
	mpcEvictionCallback->DescriptorEvicted(psIndexedDescriptor->oi, pvData, psIndexedDescriptor->GetSize());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIndexedCacheResult CIndexedFilesEvicting::CacheAllocate(OIndex oi, lsize uiDataSize)
{
	CIndexedCacheResult		cResult;

	cResult = mcDataCache.Allocate(oi, uiDataSize);
	return cResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::Evict(OIndex oi, CIndexedDataDescriptor* pcDescriptor)
{
	void*			pvData;
	bool			bResult;
	lsize			uiDataSize;

	pvData = pcDescriptor->GetCache();
	if (pvData)
	{
		uiDataSize = pcDescriptor->GetDataSize();
		if (uiDataSize == 0)
		{
			return gcLogger.Error2(__METHOD__, " Descriptor cache memory is set but data size is [0].", NULL);
		}

		bResult = EvictWriteData(pcDescriptor, CC_Yes);
		if (bResult)
		{
			bResult &= mpcEvictionCallback->DescriptorEvicted(oi, pvData, uiDataSize);
		}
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
bool CIndexedFilesEvicting::EvictWriteData(CIndexedDataDescriptor* pcDescriptor, EClearCache eClearCache)
{
	void*						pvData;
	SIndexedCacheDescriptor*	psCached;
	bool						bResult;

	pvData = pcDescriptor->GetCache();
	psCached = mcDataCache.GetDescriptor(pvData);
	if (psCached->iFlags & CACHE_DESCRIPTOR_FLAG_DIRTY)
	{
		return WriteEvictedData2(pcDescriptor, psCached->oi, pvData, eClearCache, true);
	}
	else
	{
		if (eClearCache == CC_Yes)
		{
			bResult = mpcEvictionCallback->UpdateDescriptorCache(psCached->oi, NULL, 0);
			mcDataCache.Invalidate(pvData);
			return bResult;
		}
		else if (eClearCache == CC_YesDontInvalidate)
		{
			return mpcEvictionCallback->UpdateDescriptorCache(psCached->oi, NULL, 0);
		}
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::WriteEvictedData1b(SIndexedCacheDescriptor* psCached, void* pvData, EClearCache eClearCache, bool bNoEviction)
{
	CIndexedDataDescriptor	cDescriptor;
	bool					bResult;

	if (psCached->iFlags & CACHE_DESCRIPTOR_FLAG_DIRTY)
	{
		bResult = mpcEvictionCallback->GetDescriptor(psCached->oi, &cDescriptor, bNoEviction);
		if (!bResult)
		{
			return false;
		}

		return WriteEvictedData2(&cDescriptor, psCached->oi, pvData, eClearCache, bNoEviction);
	}
	else
	{
		if ((eClearCache == CC_Yes) || eClearCache == CC_YesDontInvalidate)
		{
			return mpcEvictionCallback->UpdateDescriptorCache(psCached->oi, NULL, 0);
		}
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::WriteEvictedData2(CIndexedDataDescriptor* pcDescriptor, OIndex oi, void* pvData, EClearCache eClearCache, bool bNoEviction)
{
	CFilePosIndex			cFilePosIndex;
	CIndexedDataDescriptor	cResultDescriptor;
	lsize					uiDataSize;

	uiDataSize = pcDescriptor->GetCacheDataSize();
	if (uiDataSize == 0)
	{
		return gcLogger.Error2(__METHOD__, " Cannot write evicted data with index [", IndexToString(oi), "] with [0] size.", NULL);
	}

	if (!WriteThroughData(pcDescriptor, pvData, uiDataSize, &cFilePosIndex))
	{
		//It stays in the cache, dirty, to be written again.
		return false;
	}
	mcDataCache.GetDescriptor(pvData)->iFlags &= ~CACHE_DESCRIPTOR_FLAG_DIRTY;

	if (eClearCache == CC_Yes)
	{
		mcDataCache.Invalidate(pcDescriptor->GetCache());
		pcDescriptor->ClearCache();
	}
	else if (eClearCache == CC_YesDontInvalidate)
	{
		pcDescriptor->ClearCache();
	}

	cResultDescriptor.Init(uiDataSize, &cFilePosIndex, pcDescriptor->GetCacheDataSize(), pcDescriptor->GetCache());
	return mpcEvictionCallback->SetDescriptor(oi, &cResultDescriptor, bNoEviction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedFilesEvicting::TestGetCachedObjectSize(OIndex oi)
{
	SIndexedCacheDescriptor*	psDescriptor;
	void*						pvData;

	pvData = mcDataCache.TestGetDescriptor(oi);
	if (pvData)
	{
		psDescriptor = mcDataCache.GetDescriptor(pvData);
		return sizeof(SIndexedCacheDescriptor) + psDescriptor->GetSize();
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedFilesEvicting::GetSystemMemorySize(void)
{
	return mcDataCache.GetAllocatedSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::ValidateCache(void)
{
	if (!mbCaching)
	{
		return true;
	}
	return mcDataCache.ValidateCache();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedFilesEvicting::IsCaching(void) const { return mbCaching; }
bool CIndexedFilesEvicting::IsWriteThrough(void) const { return meWriteThrough == IWT_Yes; }

