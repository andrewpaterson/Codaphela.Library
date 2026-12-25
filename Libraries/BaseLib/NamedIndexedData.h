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
#ifndef __NAMED_INDEXED_DATA_H__
#define __NAMED_INDEXED_DATA_H__
#include "StackMemory.h"
#include "IndexedData.h"
#include "NamedIndexes.h"
#include "NamedIndexedHeader.h"


//Records kept by index, each with an optional name that finds its index.
class CNamedIndexedData
{
protected:
	CIndexedData	mcData;
	CNamedIndexes	mcNames;

public:
	bool			Init(CDurableFileController* pcController, CLifeInit<CIndexedDataConfig> cIndexConfig, CLifeInit<CNamedIndexesConfig> cNamedConfig);
	void			Kill(void);

	bool			Add(OIndex oi, void* pvData, lsize uiDataSize);
	bool			Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize);
	bool			Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize);

	bool			Set(OIndex oi, void* pvData);
	bool			Set(OIndex oi, void* pvData, lsize uiDataSize);
	bool			Set(const char* szName, void* pvData);
	bool			Set(const char* szName, void* pvData, lsize uiDataSize);
	bool			Set(CChars* pszName, void* pvData);
	bool			Set(CChars* pszName, void* pvData, lsize uiDataSize);

	bool			Put(OIndex oi, void* pvData, lsize uiDataSize);
	bool			Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize);
	bool			Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize);

	bool			Get(OIndex oi, void* pvData);
	bool			Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize);
	bool			GetWithName(OIndex oi, CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize);
	bool			Get(const char* szName, void* pvData);
	bool			Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize);
	bool			Get(CChars* pszName, void* pvData);
	bool			Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize);

	bool			GetName(OIndex oi, CChars* pszName);
	bool			GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength);
	OIndex			GetIndex(const char* szName);
	OIndex			GetIndex(CChars* pszName);

	bool			Contains(OIndex oi);
	bool			Contains(const char* szName);
	bool			Contains(CChars* pszName);

	bool			Remove(OIndex oi);
	bool			Remove(const char* szName);
	bool			Remove(CChars* pszName);
	lsize			Size(OIndex oi);

	bool			Flush(void);
	bool			Flush(bool bClearCache);

	OIndex			StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
	OIndex			IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
	OIndex			NextIndex(SIndexTreeFileIterator* psIterator);
	bool			StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi);
	bool			NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi);

	int64			NumIndices(void);
	int64			NumIndicesCached(void);
	int64			NumDataCached(void);
	int64			NumDataCached(lsize iSize);
	int64			NumNames(void);
	uint32			NumUnread(void) const;
	int64			NumNamesCached(void);
	bool			IsCaching(void) const;

	bool			ValidateIdentifiers(void);
	bool			ValidateNameToIndexToName(void);
	bool			ValidateIndexToNameToIndex(void);

	bool			ValidateConfigInitialised(void);
	bool			ValidateConfigKilled(void);

	bool			ValidateCache(void);

	lsize			GetIndiciesSystemMemorySize(void);
	lsize			GetDataSystemMemorySize(void);
	lsize			GetNamesSystemMemorySize(void);

	void			Dump(void);

private:
	bool			Add(OIndex oi, const char* szName, int iNameLength, void* pvData, lsize uiDataSize);
	bool			Set(OIndex oi, const char* szName, int iNameLength, void* pvData, lsize uiDataSize);
	bool			Put(OIndex oi, const char* szName, int iNameLength, void* pvData, lsize uiDataSize);

	CNamedIndexedHeader*	ReadHeader(OIndex oi, CStackMemory<2 KB>* pcStack, lsize* puiRecordSize);
	void					CopyIterated(CNamedIndexedHeader* pcHeader, lsize iStoredSize, void* pvData, lsize* piDataSize, lsize iMaxDataSize);
};


#endif // __NAMED_INDEXED_DATA_H__

