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
#include "IndexedDataDescriptor.h"
#include "IntegerHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDataDescriptor::Init(lsize uiDataSize, CFilePosIndex* pcFilePosIndex)
{
	//The descriptor tree copies descriptors as blocks of bytes: their padding must not differ.
	memset(this, 0, sizeof(CIndexedDataDescriptor));
	muiFileDataSize = (uint32)uiDataSize;
	mcFileIndex.Init(pcFilePosIndex->muiFile, pcFilePosIndex->mulliFilePos);

	mpvCache = NULL;
	muiCacheDataSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDataDescriptor::Init(lsize uiDataSize, void* pvCache)
{
	memset(this, 0, sizeof(CIndexedDataDescriptor));
	muiFileDataSize = 0;
	mcFileIndex.Init();

	mpvCache = pvCache;
	muiCacheDataSize = uiDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDataDescriptor::Init(lsize uiFileDataSize, CFilePosIndex* pcFilePosIndex, lsize uiCacheDataSize, void* pvCache)
{
	memset(this, 0, sizeof(CIndexedDataDescriptor));
	if (pcFilePosIndex->HasFile())
	{
		muiFileDataSize = (uint32)uiFileDataSize;
	}
	else
	{
		muiFileDataSize = 0;
	}
	mcFileIndex.Init(pcFilePosIndex->muiFile, pcFilePosIndex->mulliFilePos);

	if (pvCache != NULL)
	{
		muiCacheDataSize = uiCacheDataSize;
	}
	else
	{
		muiCacheDataSize = 0;
	}
	mpvCache = pvCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDataDescriptor::Init(const SIndexedFileDataDescriptor* psFileDescriptor)
{
	memset(this, 0, sizeof(CIndexedDataDescriptor));
	muiFileDataSize = psFileDescriptor->uiDataSize;
	mcFileIndex.Init(psFileDescriptor->uiFile, psFileDescriptor->ulliFilePos);

	mpvCache = NULL;
	muiCacheDataSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDataDescriptor::GetFileDescriptor(SIndexedFileDataDescriptor* psFileDescriptor) const
{
	psFileDescriptor->uiDataSize = muiFileDataSize;
	psFileDescriptor->uiPadding1 = 0;
	psFileDescriptor->ulliFilePos = mcFileIndex.mulliFilePos;
	psFileDescriptor->uiFile = mcFileIndex.muiFile;
	psFileDescriptor->uiPadding2 = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedDataDescriptor::GetFileDataSize(void) const
{
	return muiFileDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedDataDescriptor::GetCacheDataSize(void) const
{
	return muiCacheDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CIndexedDataDescriptor::GetDataSize(void) const
{
	if (mpvCache != NULL)
	{
		return muiCacheDataSize;
	}
	else if (HasFile())
	{
		return muiFileDataSize;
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
void CIndexedDataDescriptor::Cache(void* pvCache, lsize uiDataSize)
{
	mpvCache = pvCache;
	muiCacheDataSize = uiDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIndexedDataDescriptor::ClearCache(void)
{
	mpvCache = NULL;
	muiCacheDataSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDataDescriptor::HasFile(void) const
{
	return mcFileIndex.HasFile();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDataDescriptor::IsCached(void) const
{
	return FixBool(mpvCache);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CIndexedDataDescriptor::GetCache(void) const
{
	return mpvCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIndexedDataDescriptor::Update(CIndexedDataDescriptor* pcNew)
{
	bool	bUpdated;

	bUpdated = false;
	if (pcNew->mcFileIndex.muiFile != mcFileIndex.muiFile)
	{
		mcFileIndex.muiFile = pcNew->mcFileIndex.muiFile;
		bUpdated = true;
	}
	if (pcNew->mcFileIndex.mulliFilePos != mcFileIndex.mulliFilePos)
	{
		mcFileIndex.mulliFilePos = pcNew->mcFileIndex.mulliFilePos;
		bUpdated = true;
	}
	if (pcNew->muiFileDataSize != muiFileDataSize)
	{
		muiFileDataSize = pcNew->muiFileDataSize;
		bUpdated = true;
	}

	mpvCache = pcNew->GetCache();
	muiCacheDataSize = pcNew->muiCacheDataSize;
	return bUpdated;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CFileDataIndex CIndexedDataDescriptor::GetFileDataIndex(void)
{
	CFileDataIndex	cDataIndex;

	cDataIndex = mcFileIndex.ToFileDataIndex(muiFileDataSize);
	return cDataIndex;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CIndexedDataDescriptor::GetFileIndex(void) const { return mcFileIndex.muiFile; }
const CFilePosIndex* CIndexedDataDescriptor::GetFilePosIndex(void) const { return &mcFileIndex; }

