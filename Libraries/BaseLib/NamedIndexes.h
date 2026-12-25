/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __NAMED_INDEXES_H__
#define __NAMED_INDEXES_H__
#include "MemoryCache.h"
#include "LifeCycle.h"
#include "DurableFileController.h"
#include "IndexTreeEvicting.h"
#include "NamedIndexesConfig.h"
#include "IndexedGeneral.h"




//A tree on disk from a name to its OIndex: the Codabase's names.
class CNamedIndexes : public CIndexTreeEvictionCallback, public CIndexTreeFileDataCallback
{
protected:
	CIndexTreeEvicting			mcIndexTree;
	CLife<CNamedIndexesConfig>	mcConfig;
	CNamedIndexesConfig*		mpcConfig;

public:
	bool	Init(CDurableFileController* pcController, CLifeInit<CNamedIndexesConfig> cConfig);
	void	Kill(void);

	bool	Add(const char* szName, OIndex oi);
	bool	Add(CChars* pszName, OIndex oi);
	bool	Add(const char* szName, size iNameLength, OIndex oi);

	bool	Set(const char* szName, OIndex oi);
	bool	Set(CChars* pszName, OIndex oi);

	bool	Put(const char* szName, OIndex oi);
	bool	Put(CChars* pszName, OIndex oi);

	OIndex	Get(const char* szName);
	OIndex	Get(CChars* pszName);

	bool	Remove(const char* szName);
	bool	Remove(CChars* pszName);

	int64	NumElements(void);
	uint32	NumUnread(void) const;
	int64	NumElementsCached(void);
	bool	Flush(void);

	bool	StartIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi);
	bool	Iterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi);

	bool	IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize) override;

	size	IndexTreeDataSize(size uiSourceSize) override;
	bool	IndexTreeWriteData(void* pvDataBuffer, void* pvSource, size iFileDataSize, size uiSourceDataSize) override;
	bool	IndexTreeReadData(void* pvDest, void* pvDataBuffer, size uiDestDataSize, size iFileDataSize) override;

	lsize	GetSystemMemorySize(void);
	lsize	GetUserMemorySize(void);
	size	GetRootFlags(void) const;


	void	DumpIndex(void);
	bool	ValidateIndex(void);
	bool	ValidateConfigInitialised(void);
	bool	ValidateConfigKilled(void);

protected:
	bool	FinishIterated(bool bExists, char* szKey, size iKeySize, OIndex* poi);
	bool	AddError(const char* szName, size iNameLength, OIndex oi, const char* szReason);
};


#endif // __NAMED_INDEXES_H__

