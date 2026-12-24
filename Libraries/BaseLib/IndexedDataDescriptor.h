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
#ifndef __INDEXED_DATA_DESCRIPTOR_H__
#define __INDEXED_DATA_DESCRIPTOR_H__
#include "ArrayTemplate.h"
#include "FileIndex.h"


//The part of a record's descriptor kept on disk: its size and where it is.  Every build writes the same bytes, so the
//fields are of fixed width and what a 64 bit build pads them with is named.
struct SIndexedFileDataDescriptor
{
	uint32	uiDataSize;
	uint32	uiPadding1;		//Written as 0 and not looked at when read, as uiPadding2 is.
	filePos	ulliFilePos;
	uint32	uiFile;
	uint32	uiPadding2;
};

static_assert(sizeof(SIndexedFileDataDescriptor) == 24, "SIndexedFileDataDescriptor is written to the index files: every build's must be the same.");


//A record's size, its slot in a data file and where it is in the data cache.
class CIndexedDataDescriptor
{
private:
	uint32			muiFileDataSize;
	CFilePosIndex	mcFileIndex;

	void*			mpvCache;  //NULL if object is not cached.
	lsize			muiCacheDataSize;

public:
	void					Init(lsize uiDataSize, CFilePosIndex* pcFilePosIndex);
	void					Init(lsize uiDataSize, void* pvCache);
	void					Init(lsize uiFileDataSize, CFilePosIndex* pcFilePosIndex, lsize uiCacheDataSize, void* pvCache);
	void					Init(const SIndexedFileDataDescriptor* psFileDescriptor);

	lsize					GetFileDataSize(void) const;
	lsize					GetCacheDataSize(void) const;
	lsize					GetDataSize(void) const;
	void					Cache(void* pvCache, lsize uiDataSize);
	void					ClearCache(void);
	bool					HasFile(void) const;
	bool					IsCached(void) const;
	void*					GetCache(void) const;
	int						GetFileIndex(void) const;

	CFileDataIndex			GetFileDataIndex(void);
	const CFilePosIndex*	GetFilePosIndex(void) const;
	void					GetFileDescriptor(SIndexedFileDataDescriptor* psFileDescriptor) const;
	bool					Update(CIndexedDataDescriptor* pcNew);
};

typedef CArrayTemplate<CIndexedDataDescriptor> CArrayIndexDescriptor;


#endif // __INDEXED_DATA_DESCRIPTOR_H__


