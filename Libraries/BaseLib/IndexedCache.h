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
#ifndef __INDEXED_CACHE_H__
#define __INDEXED_CACHE_H__
#include "MemoryCache.h"
#include "IndexedCacheResult.h"
#include "IndexedGeneral.h"


#define CACHE_DESCRIPTOR_FLAG_DIRTY		0x02


//The header before each record in the data cache: its OIndex and dirty flag.
struct SIndexedCacheDescriptor : public SMemoryCacheDescriptor
{
	lsize	iFlags;
	OIndex	oi;
};


//The cache of records' bytes in memory, each with its OIndex and a dirty flag.
class CIndexedCache
{
protected:
	CMemoryCache				mcCache;

public:
	void						Init(lsize iCacheSize, CMemoryCacheEvictionCallback* pcEvictionCallback);
	void						Zero(void);
	void						Kill(void);

	CIndexedCacheResult			Allocate(OIndex oi, lsize uiDataSize);
	void						Clear(void);
	void						Invalidate(void* pvCache);
	void						SetDirty(void* pvCache);
	void*						GetCache(SIndexedCacheDescriptor* psDescriptor);

	SIndexedCacheDescriptor*	GetDescriptor(void* pvData);
	void*						StartIteration(void);
	void*						Iterate(void* pvCurrent);
	lsize						NumCached(void);
	lsize						NumCached(lsize iSize);

	lsize						GetIndexCacheDescritorSize(void) const;
	lsize						GetCacheSize(void) const;
	lsize						GetAllocatedSize(void);
	bool						CanCache(lsize uiDataSize);

	bool						ValidateCache(void);

	void*						TestGetDescriptor(OIndex oi);
	void						Dump(void);
};


#endif // __INDEXED_CACHE_H__

