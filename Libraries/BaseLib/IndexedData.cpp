/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "PointerRemapper.h"
#include "Logger.h"
#include "IndexedData.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::Init(CDurableFileController* pcController, CLifeInit<CIndexedDataConfig> cConfig)
{
	bool	bIndices;
	bool	bData;

	mpcConfig = NULL;
	cConfig.ConfigureLife(&mcConfig, &mpcConfig);
	CIndexedDataCommon::Init(mpcConfig->GetIndexedDataEvictionUserCallback());

	mpcDurableFileControl = pcController;

	//Both, whatever the first returns, so Kill has both to kill.
	bIndices = mcIndices.Init(this, mpcDurableFileControl, mpcConfig->GetSubdirectory(), mpcConfig->GetIndexCacheSize(), mpcConfig->GetEvictionStrategy(), mpcConfig->GetIndexTreeEvictionUserCallback(), mpcConfig->GetIndexTreeDataOrderer());
	bData = mcData.Init(mpcDurableFileControl, mpcConfig->GetSubdirectory(), "DAT", "Files.IDX", "_Files.IDX", mpcConfig->GetDataCacheSize(), this);
	return bIndices && bData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedData::Kill(void)
{
	mpcDurableFileControl = NULL;

	mcData.Kill();
	mcIndices.Kill();
	mcConfig.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::CanKill(void)
{
	if (!mcData.IsFlushed())
	{
		return false;
	}
	if (!mcIndices.IsFlushed())
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::GetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor, bool bNoEviction)
{
	return mcIndices.Get(pcDescriptor, oi, bNoEviction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::TestGetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor)
{
	return GetDescriptor(oi, pcDescriptor, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::SetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor, bool bNoEviction)
{
	return mcIndices.Set(pcDescriptor, oi, bNoEviction);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::UpdateDescriptorCache(OIndex oi, void* pvCache, lsize uiDataSize)
{
	return mcIndices.SetCache(pvCache, uiDataSize, oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::RemoveDescriptor(OIndex oi)
{
	return mcIndices.Remove(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::Flush(void)
{
	return Flush(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::Flush(bool bClearDataCache)
{
	bool	bResult;

	bResult = mcData.Flush(bClearDataCache);
	bResult &= mcIndices.Flush();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::IsFlushed(void)
{
	bool	bIndicesFlushed;
	bool	bDataFlushed;

	bIndicesFlushed = mcIndices.IsFlushed();
	bDataFlushed = mcData.IsFlushed();

	return bIndicesFlushed && bDataFlushed;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CIndexedData::NumIndices(void)
{
	return mcIndices.NumIndices();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CIndexedData::NumUnread(void) const
{
	return mcIndices.NumUnread();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::IsDirty(OIndex oi)
{
	CIndexedDataDescriptor		cKeyDescriptor;
	SIndexedCacheDescriptor*	psDataDescriptor;
	bool						bInMemory;

	bInMemory = mcIndices.GetIfInMemory(&cKeyDescriptor, oi);
	if (bInMemory)
	{
		if (cKeyDescriptor.GetCache())
		{
			psDataDescriptor = (SIndexedCacheDescriptor*)RemapSinglePointer(cKeyDescriptor.GetCache(), -(ptrdiff_t)sizeof(SIndexedCacheDescriptor));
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
bool CIndexedData::DescriptorEvicted(OIndex oi, void* pvCache, lsize uiDataSize)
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
bool CIndexedData::EvictKey(OIndex oi)
{
	return mcIndices.Evict(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::EvictData(OIndex oi, CIndexedDataDescriptor* pcDescriptor)
{
	return mcData.Evict(oi, pcDescriptor);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::FlushKey(OIndex oi)
{
	CIndexedDataDescriptor	cDescriptor;

	//The record first: writing it gives its descriptor the slot it was written to.
	if (mcIndices.GetIfInMemory(&cDescriptor, oi) && !mcData.FlushData(&cDescriptor))
	{
		return false;
	}
	return mcIndices.Flush(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedData::DumpIndex(void)
{
	mcIndices.Dump();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::ValidateIndex(void)
{
	return mcIndices.ValidateIndex();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::ValidateCache(void)
{
	return mcData.ValidateCache();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::ValidateConfigInitialised(void)
{
	if (!mcConfig.IsInitialised())
	{
		return gcLogger.Error2(__METHOD__, " IndexedData config is not initialised.", NULL);
	}
	if (!mcConfig.HasLifeCycleObject())
	{
		return gcLogger.Error2(__METHOD__, " IndexedData config has [NULL] life cycle object.", NULL);
	}
	if (mpcConfig == NULL)
	{
		return gcLogger.Error2(__METHOD__, " IndexedData config is [NULL].", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedData::ValidateConfigKilled(void)
{
	if (!mcConfig.IsKilled())
	{
		return gcLogger.Error2(__METHOD__, " IndexedData config is not killed", NULL);
	}
	if (mcConfig.HasLifeCycleObject())
	{
		return gcLogger.Error2(__METHOD__, " IndexedData config has [!NULL] life cycle object.", NULL);
	}
	if (mpcConfig != NULL)
	{
		return gcLogger.Error2(__METHOD__, " IndexedData config is [!NULL].", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The data of the record a walk has come to, and its index; no index, which
// ends the walk, if the data can't be read.
//
//////////////////////////////////////////////////////////////////////////
OIndex CIndexedData::GetIterated(OIndex oi, CIndexedDataDescriptor* pcDescriptor, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	if (oi == INVALID_O_INDEX)
	{
		return INVALID_O_INDEX;
	}
	if (!GetData(oi, pcDescriptor, piDataSize, pvData, iMaxDataSize))
	{
		gcLogger.Error2(__METHOD__, " Could not read the record with index [", IndexToString(oi), "]: the walk ends at it.", NULL);
		return INVALID_O_INDEX;
	}
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
// The next index in the tree's order, from the first for an iterator that has
// only been initialised.  No record is read.
//
//////////////////////////////////////////////////////////////////////////
OIndex CIndexedData::NextIndex(SIndexTreeFileIterator* psIterator)
{
	return mcIndices.Iterate(psIterator, NULL, NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CIndexedData::StartIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CIndexedDataDescriptor	cDescriptor;
	OIndex					oi;
	size					iDescriptorSize;

	oi = mcIndices.StartIteration(psIterator, &cDescriptor, &iDescriptorSize, sizeof(CIndexedDataDescriptor));
	return GetIterated(oi, &cDescriptor, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CIndexedData::Iterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CIndexedDataDescriptor	cDescriptor;
	OIndex					oi;
	size					iDescriptorSize;

	oi = mcIndices.Iterate(psIterator, &cDescriptor, &iDescriptorSize, sizeof(CIndexedDataDescriptor));
	return GetIterated(oi, &cDescriptor, pvData, piDataSize, iMaxDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedData::NumIndicesCached(void) { return mcIndices.NumIndicesCached(); }
bool CIndexedData::IsDurable(void) const { return mpcDurableFileControl->IsDurable(); }
lsize CIndexedData::GetIndiciesSystemMemorySize(void) { return mcIndices.GetSystemMemorySize(); }
lsize CIndexedData::GetDataSystemMemorySize(void) { return mcData.GetSystemMemorySize(); }
size CIndexedData::GetRootFlags(void) const { return mcIndices.GetRootFlags();  }

