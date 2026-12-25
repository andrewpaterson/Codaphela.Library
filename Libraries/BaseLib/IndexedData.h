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
#ifndef __INDEXED_DATA_H__
#define __INDEXED_DATA_H__
#include "TemporaryMemory.h"
#include "DurableFileController.h"
#include "IndexedFilesEvictionCallback.h"
#include "IndexedDataCommon.h"
#include "IndexedDescriptorsFile.h"
#include "IndexedDataConfig.h"




//Records of any size kept by OIndex, in files on disk with caches in memory.
class CIndexedData : public CIndexedDataCommon, public CIndexedFilesEvictionCallback
{
	//The following are in CIndexedDataCommon.
	//	CIndexedFilesEvicting			mcData;
	//	CIndexedDataEvictionCallback*	mpcIndexedDataEvictionCallback;

protected:
	//The following are in CIndexedDescriptorsFile:
	//	CIndexTreeEvicting					mcIndexTree;  <---
	//	CIndexedDataCommon*					mpcIndexedData;
	//	CIndexTreeEvictionCallbackWrapper	mcEvictionCallbackWrapper;

	CIndexedDescriptorsFile		mcIndices;
	CDurableFileController*		mpcDurableFileControl;
	CLife<CIndexedDataConfig>	mcConfig;
	CIndexedDataConfig*			mpcConfig;

public:
	bool			Init(CDurableFileController* pcController, CLifeInit<CIndexedDataConfig> cConfig);
	void			Kill(void) override;

	bool			CanKill(void);

	bool			Flush(void);
	bool			Flush(bool bClearDataCache) override;

	bool			IsDurable(void) const;
	bool			IsFlushed(void);

	int64			NumIndices(void) override;
	uint32			NumUnread(void) const;
	lsize			NumIndicesCached(void) override;

	bool			IsDirty(OIndex oi) override;
	bool			EvictKey(OIndex oi);
	bool			EvictData(OIndex oi, CIndexedDataDescriptor* pcDescriptor) override;

	bool			FlushKey(OIndex oi);

	lsize			GetIndiciesSystemMemorySize(void);
	lsize			GetDataSystemMemorySize(void);
	size			GetRootFlags(void) const;

	void			DumpIndex(void);

	bool			ValidateIndex(void);
	bool			ValidateCache(void);

	bool			ValidateConfigInitialised(void);
	bool			ValidateConfigKilled(void);

	bool			TestGetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor);

	OIndex			StartIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
	OIndex			Iterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
	OIndex			NextIndex(SIndexTreeFileIterator* psIterator);

protected:
	OIndex			GetIterated(OIndex oi, CIndexedDataDescriptor* pcDescriptor, void* pvData, lsize* piDataSize, lsize iMaxDataSize);

	bool			GetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor, bool bNoEviction = false) override;
	bool			SetDescriptor(OIndex oi, CIndexedDataDescriptor* pcDescriptor, bool bNoEviction = false) override;
	bool			UpdateDescriptorCache(OIndex oi, void* pvCache, lsize uiDataSize) override;
	bool			RemoveDescriptor(OIndex oi) override;

	bool			DescriptorEvicted(OIndex oi, void* pvCache, lsize uiDataSize) override;
};


#endif // __INDEXED_DATA_H__

