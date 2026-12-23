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
#include "StringHelper.h"
#include "Logger.h"
#include "StackMemory.h"
#include "NamedIndexedHeader.h"
#include "NamedIndexedData.h"
#include "MapHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNamedIndexedData::Init(CDurableFileController* pcController, CLifeInit<CIndexedDataConfig> cIndexConfig, CLifeInit<CNamedIndexesConfig> cNamedConfig)
{
	mcData.Init(pcController, cIndexConfig);
	mcNames.Init(pcController, cNamedConfig);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNamedIndexedData::Kill(void)
{
	mcNames.Kill();
	mcData.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Add(OIndex oi, void* pvData, lsize uiDataSize)
{
	return Add(oi, NULL, 0, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Add(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	int	iNameLength;

	if (szName != NULL)
	{
		iNameLength = (int)strlen(szName);
		return Add(oi, szName, iNameLength, pvData, uiDataSize);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot add Index [", IndexToString(oi), "] with [NULL] Name.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Add(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	if (pszName != NULL)
	{
		return Add(oi, pszName->Text(), (int)pszName->Length(), pvData, uiDataSize);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot add Index [", IndexToString(oi), "] with [NULL] Name.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Add(OIndex oi, const char* szName, int iNameLength, void* pvData, lsize uiDataSize)
{
	CStackMemory<2 KB>		cStack;
	CNamedIndexedHeader*	pcHeader;
	lsize					sSize;
	bool					bResult;

	if (szName != NULL)
	{
		if ((pvData == NULL) || (uiDataSize == 0))
		{
			return gcLogger.Error2(__METHOD__, " Cannot add Name [", szName, "] with Index [", IndexToString(oi), "] with empty data.", NULL);
		}

		bResult = mcNames.Add(szName, iNameLength, oi);
		if (!bResult)
		{
			return false;
		}

		sSize = NamedIndexedHeaderSize(iNameLength, uiDataSize);
		pcHeader = (CNamedIndexedHeader*)cStack.Init(sSize);
		pcHeader->Init(szName, iNameLength, pvData, uiDataSize);

		bResult = mcData.Add(oi, pcHeader, sSize);
		if (!bResult)
		{
			mcNames.Remove(szName);
		}

		cStack.Kill();
		return bResult;
	}
	else
	{
		if ((pvData == NULL) || (uiDataSize == 0))
		{
			return gcLogger.Error2(__METHOD__, " Cannot add Index [", IndexToString(oi), "] with empty data.", NULL);
		}

		sSize = NamedIndexedHeaderSize(uiDataSize);
		pcHeader = (CNamedIndexedHeader*)cStack.Init(sSize);
		pcHeader->Init(pvData, uiDataSize);

		bResult = mcData.Add(oi, pcHeader, sSize);

		cStack.Kill();
		return bResult;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The header and whole name of the record at oi, read into pcStack, with
// as much of the record's data as fits after them; puiRecordSize is the
// whole record's size.  NULL if there is no such record or it can't be
// read.  pcStack is Init here, and for the caller to Kill either way.
//
//////////////////////////////////////////////////////////////////////////
CNamedIndexedHeader* CNamedIndexedData::ReadHeader(OIndex oi, CStackMemory<2 KB>* pcStack, lsize* puiRecordSize)
{
	CNamedIndexedHeader*	pcHeader;
	lsize					uiHeaderSize;

	pcHeader = (CNamedIndexedHeader*)pcStack->Init();
	if (!mcData.Get(oi, puiRecordSize, pcHeader, pcStack->GetStackSize()))
	{
		return NULL;
	}

	//A longer name than the stack's memory holds is read again, into memory with room for it.
	uiHeaderSize = pcHeader->GetHeaderSize();
	if (uiHeaderSize > pcStack->GetStackSize())
	{
		pcStack->Kill();
		pcHeader = (CNamedIndexedHeader*)pcStack->Init(uiHeaderSize);
		if ((pcHeader == NULL) || !mcData.Get(oi, puiRecordSize, pcHeader, uiHeaderSize))
		{
			return NULL;
		}
	}
	return pcHeader;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(OIndex oi, void* pvData)
{
	return Set(oi, pvData, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(OIndex oi, void* pvData, lsize uiDataSize)
{
	return Set(oi, NULL, 0, pvData, uiDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(CChars* pszName, void* pvData)
{
	OIndex		oi;

	if ((pszName != NULL) && !pszName->Empty())
	{
		oi = mcNames.Get(pszName);
		return Set(oi, pszName->Text(), (int)pszName->Length(), pvData, 0);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot set with [NULL] Name.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(CChars* pszName, void* pvData, lsize uiDataSize)
{
	OIndex		oi;

	if ((pszName != NULL) && !pszName->Empty())
	{
		oi = mcNames.Get(pszName);
		return Set(oi, pszName->Text(), (int)pszName->Length(), pvData, uiDataSize);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot set with [NULL] Name.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(const char* szName, void* pvData)
{
	int			iNameLength;
	OIndex		oi;

	if (!StrEmpty(szName))
	{
		oi = mcNames.Get(szName);
		iNameLength = (int)strlen(szName);
		return Set(oi, szName, iNameLength, pvData, 0);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot set with [NULL] Name.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(const char* szName, void* pvData, lsize uiDataSize)
{
	int			iNameLength;
	OIndex		oi;

	if (!StrEmpty(szName))
	{
		oi = mcNames.Get(szName);
		iNameLength = (int)strlen(szName);
		return Set(oi, szName, iNameLength, pvData, uiDataSize);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot set with [NULL] Name.", NULL);
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Set(OIndex oi, const char* szName, int iNameLength, void* pvData, lsize uiDataSize)
{
	bool					bResult;
	CStackMemory<2 KB>		cStackSet;
	CStackMemory<2 KB>		cStackGet;
	CNamedIndexedHeader*	pcHeaderSet;
	lsize					sSize;
	CNamedIndexedHeader*	pcHeaderGet;
	lsize					uiOldDataSize;
	int						iOldNameLength;

	if (oi != INVALID_O_INDEX)
	{
		pcHeaderGet = ReadHeader(oi, &cStackGet, &uiOldDataSize);
		if (pcHeaderGet != NULL)
		{
			if (uiDataSize == 0)
			{
				uiDataSize = uiOldDataSize - pcHeaderGet->GetHeaderSize();
			}
			iOldNameLength = pcHeaderGet->GetNameLength();
			if (iNameLength == 0)
			{
				iNameLength = iOldNameLength;
				szName = pcHeaderGet->GetName();
			}
			else
			{
				if (iNameLength != iOldNameLength)
				{
					gcLogger.Error2(__METHOD__, " Old Name [", pcHeaderGet->GetName() , "] may not be different to set Name [", szName, "].", NULL);
					cStackGet.Kill();
					return false;
				}
			}
			sSize = NamedIndexedHeaderSize(iNameLength, uiDataSize);
			pcHeaderSet = (CNamedIndexedHeader*)cStackSet.Init(sSize);
			pcHeaderSet->Init(szName, iNameLength, pvData, uiDataSize);

			bResult = mcData.Set(oi, pcHeaderSet, sSize);

			cStackGet.Kill();
			cStackSet.Kill();
			return bResult;
		}
		else
		{
			cStackGet.Kill();
			return false;
		}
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
bool CNamedIndexedData::Put(OIndex oi, void* pvData, lsize uiDataSize)
{
	if (mcData.Contains(oi))
	{
		return Set(oi, pvData, uiDataSize);
	}
	else
	{
		return Add(oi, pvData, uiDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Put(OIndex oi, CChars* pszName, void* pvData, lsize uiDataSize)
{
	if (pszName != NULL)
	{
		return Put(oi, pszName->Text(), (int)pszName->Length(), pvData, uiDataSize);
	}
	else
	{
		return Put(oi, NULL, 0, pvData, uiDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Put(OIndex oi, const char* szName, void* pvData, lsize uiDataSize)
{
	int		iNameLength;

	if (szName != NULL)
	{
		iNameLength = (int)strlen(szName);
		return Put(oi, szName, iNameLength, pvData, uiDataSize);
	}
	else
	{
		return Put(oi, NULL, 0, pvData, uiDataSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Put(OIndex oi, const char* szName, int iNameLength, void* pvData, lsize uiDataSize)
{
	OIndex	oiExisting;
	bool	bExists;

	oiExisting = mcNames.Get(szName);
	bExists = mcData.Contains(oi);
	if (bExists && oiExisting != INVALID_O_INDEX)
	{
		if (oiExisting != oi)
		{
			return gcLogger.Error2(__METHOD__, " Put Index [", IndexToString(oi), "] not equal to existing index [", IndexToString(oiExisting), "] for name [", szName, "].", NULL);
		}
		return Set(oi, pvData, uiDataSize);
	}
	else if (!bExists && oiExisting == INVALID_O_INDEX)
	{
		return Add(oi, szName, iNameLength, pvData, uiDataSize);
	}
	else if (oiExisting != INVALID_O_INDEX)
	{
		return gcLogger.Error2(__METHOD__, " Index [", IndexToString(oi), "] does not have an existing name [", szName, "].", NULL);
	}
	else if (StrEmpty(szName))
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put existing Index [", IndexToString(oi), "] with an empty name.", NULL);
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Name [", szName, "] does not have an existing index.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CNamedIndexedData::Size(OIndex oi)
{
	lsize					uiDataSize;
	bool					bResult;
	CNamedIndexedHeader		cNamedIndexedHeader;

	bResult = mcData.Get(oi, &uiDataSize, &cNamedIndexedHeader, sizeof(CNamedIndexedHeader));
	if (bResult)
	{
		return uiDataSize - cNamedIndexedHeader.GetHeaderSize();
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Get(OIndex oi, void* pvData)
{
	return Get(oi, NULL, pvData, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::GetWithName(OIndex oi, CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	CStackMemory<2 KB>		cStack;
	lsize					uiDataSize;
	bool					bResult;
	CNamedIndexedHeader*	pcHeader;

	//The name and the data from one read of the stored record.
	pcHeader = (CNamedIndexedHeader*)cStack.Init();
	bResult = mcData.Get(oi, &uiDataSize, pcHeader, cStack.GetStackSize());
	if (bResult && (uiDataSize > (size)cStack.GetStackSize()))
	{
		cStack.Kill();
		pcHeader = (CNamedIndexedHeader*)cStack.Init(uiDataSize);
		bResult = mcData.Get(oi, &uiDataSize, pcHeader, uiDataSize);
	}

	if (bResult)
	{
		pszName->Append(pcHeader->GetName(), pcHeader->GetNameLength());
		uiDataSize = uiDataSize - pcHeader->GetHeaderSize();
		SafeAssign(puiDataSize, uiDataSize);
		if (pvData)
		{
			memcpy(pvData, pcHeader->GetData(), MinDataSize(uiDataSize, uiMaxDataSize));
		}
	}
	cStack.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Get(const char* szName, void* pvData)
{
	OIndex	oi;
	bool	bResult;

	oi = mcNames.Get(szName);
	if (oi != INVALID_O_INDEX)
	{
		bResult = Get(oi, NULL, pvData, 0);
		return bResult;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Get(const char* szName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	OIndex		oi;
	bool		bResult;

	oi = mcNames.Get(szName);
	if (oi != INVALID_O_INDEX)
	{
		bResult = Get(oi, puiDataSize, pvData, uiMaxDataSize);
		return bResult;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Get(CChars* pszName, void* pvData)
{
	OIndex	oi;
	bool	bResult;

	oi = mcNames.Get(pszName);
	if (oi != INVALID_O_INDEX)
	{
		bResult = Get(oi, NULL, pvData, 0);
		return bResult;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Get(CChars* pszName, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	OIndex		oi;
	bool		bResult;

	oi = mcNames.Get(pszName);
	if (oi != INVALID_O_INDEX)
	{
		bResult = Get(oi, puiDataSize, pvData, uiMaxDataSize);
		return bResult;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Get(OIndex oi, lsize* puiDataSize, void* pvData, lsize uiMaxDataSize)
{
	CStackMemory<2 KB>		cStack;
	lsize					uiDataSize;
	bool					bResult;
	CNamedIndexedHeader*	pcHeader;
	void*					pvHeaderData;

	pcHeader = (CNamedIndexedHeader*)cStack.Init();
	bResult = mcData.Get(oi, &uiDataSize, pcHeader, cStack.GetStackSize());
	if (bResult)
	{
		if (uiDataSize > (size)cStack.GetStackSize())
		{
			cStack.Kill();
			pcHeader = (CNamedIndexedHeader*)cStack.Init(uiDataSize);
			bResult = mcData.Get(oi, &uiDataSize, pcHeader, uiDataSize);
			if (!bResult)
			{
				cStack.Kill();
				return false;
			}
		}

		uiDataSize = uiDataSize - pcHeader->GetHeaderSize();
		SafeAssign(puiDataSize, uiDataSize);
		if (pvData)
		{
			pvHeaderData = pcHeader->GetData();

			memcpy(pvData, pvHeaderData, MinDataSize(uiDataSize, uiMaxDataSize));
		}
		cStack.Kill();
		return true;
	}
	else
	{
		cStack.Kill();
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::GetName(OIndex oi, CChars* pszName)
{
	CStackMemory<2 KB>		cStack;
	lsize					uiDataSize;
	CNamedIndexedHeader*	pcHeader;

	pcHeader = ReadHeader(oi, &cStack, &uiDataSize);
	if (pcHeader != NULL)
	{
		pszName->Append(pcHeader->GetName(), pcHeader->GetNameLength());
		cStack.Kill();
		return true;
	}
	else
	{
		cStack.Kill();
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::GetName(OIndex oi, char* szName, size* puiNameLength, size uiMaxNameLength)
{
	CStackMemory<2 KB>		cStack;
	lsize					uiDataSize;
	CNamedIndexedHeader*	pcHeader;
	int						iNameLength;
	char*					szSourceName;

	pcHeader = ReadHeader(oi, &cStack, &uiDataSize);
	if (pcHeader != NULL)
	{
		szSourceName = pcHeader->GetName();
		iNameLength = pcHeader->GetNameLength();
		StrCpySafe(szName, szSourceName, uiMaxNameLength);
		SafeAssign(puiNameLength, iNameLength);
		cStack.Kill();
		return true;
	}
	else
	{
		SafeAssign(puiNameLength, 0);
		szName[0] = '\0';
		cStack.Kill();
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNamedIndexedData::MinNameSize(size uiNameSize, size uiMaxNameSize)
{
	return (size)MinDataSize(uiNameSize, uiMaxNameSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CNamedIndexedData::GetIndex(const char* szName)
{
	OIndex	oi;

	oi = mcNames.Get(szName);
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CNamedIndexedData::GetIndex(CChars* pszName)
{
	OIndex	oi;

	oi = mcNames.Get(pszName);
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Contains(OIndex oi)
{
	return mcData.Contains(oi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Contains(const char* szName)
{
	OIndex	oi;

	oi = mcNames.Get(szName);
	if (oi != INVALID_O_INDEX)
	{
		//You might need to get the descriptor and make sure its not NULL.
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Contains(CChars* pszName)
{
	OIndex	oi;

	oi = mcNames.Get(pszName);
	if (oi != INVALID_O_INDEX)
	{
		//You might need to get the descriptor and make sure its not NULL.
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Remove(CChars* pszName)
{
	OIndex oi;

	oi = mcNames.Get(pszName);
	if (IsValidIndex(oi))
	{
		if (!mcNames.Remove(pszName))
		{
			return false;
		}
		return mcData.Remove(oi);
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
bool CNamedIndexedData::Remove(const char* szName)
{
	OIndex oi;

	oi = mcNames.Get(szName);
	if (IsValidIndex(oi))
	{
		if (!mcNames.Remove(szName))
		{
			return false;
		}
		return mcData.Remove(oi);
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
bool CNamedIndexedData::Remove(OIndex oi)
{
	CStackMemory<2 KB>		cStack;
	lsize					uiDataSize;
	CNamedIndexedHeader*	pcHeader;
	int						iNameLength;
	char*					szName;

	pcHeader = ReadHeader(oi, &cStack, &uiDataSize);
	if (pcHeader != NULL)
	{
		szName = pcHeader->GetName();
		iNameLength = pcHeader->GetNameLength();
		if (iNameLength != 0)
		{
			if (!mcNames.Remove(szName))
			{
				cStack.Kill();
				return false;
			}
		}
		cStack.Kill();
		return mcData.Remove(oi);
	}
	else
	{
		cStack.Kill();
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Flush(void)
{
	return Flush(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::Flush(bool bClearCache)
{
	bool	bResult;

	if (!IsWriteThrough())
	{
		bResult = mcNames.Flush();
		bResult &= mcData.Flush(bClearCache);
		return bResult;
	}
	else
	{
		//mcData.ClearCache();  //Seriously, what even is the point of "clear cache"?
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumIndices(void)
{
	return mcData.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumIndicesCached(void)
{
	return mcData.NumIndicesCached();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumIndicesCached(size iSize)
{
	return mcData.NumIndicesCached(iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumDataCached(void)
{
	return mcData.NumDataCached();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumDataCached(lsize iSize)
{
	return mcData.NumDataCached(iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumNames(void)
{
	return mcNames.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexedData::NumNamesCached(void)
{
	return mcNames.NumElementsCached();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::IsCaching(void) const
{
	return mcData.IsCaching();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::IsWriteThrough(void) const
{
	return mcData.IsWriteThrough();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::ValidateIdentifiers(void)
{
	bool bResult;

	bResult = ValidateNameToOidToName();
	bResult &= ValidateOidToNameToOid();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::ValidateOidToNameToOid(void)
{
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	CStackMemory<2 KB>		cStackMemory;
	lsize					uiDataSize;
	lsize					uiMaxDataSize;
	void*					pvData;
	bool					bResult;
	CNamedIndexedHeader*	pcHeader;
	char*					szName;
	OIndex					oiFromData;

	pvData = cStackMemory.Init();
	uiMaxDataSize = cStackMemory.GetStackSize();

	oi = StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		bResult = mcData.Get(oi, &uiDataSize, pvData, uiMaxDataSize);
		if (!bResult)
		{
			cStackMemory.Kill();
			sIter.Kill();
			return gcLogger.Error2(__METHOD__, " NamedIndexedData corrupt.  Iterated index [0x", LongToString(oi, 16), "] but it doesn not exist.", NULL);
		}
		if (uiDataSize > uiMaxDataSize)
		{
			cStackMemory.Kill();
			pvData = cStackMemory.Init(uiDataSize);
			uiMaxDataSize = uiDataSize;

			bResult = mcData.Get(oi, &uiDataSize, pvData, uiMaxDataSize);
			if (!bResult)
			{
				cStackMemory.Kill();
				sIter.Kill();
				return gcLogger.Error2(__METHOD__, " NamedIndexedData corrupt.  Iterated index [0x", LongToString(oi, 16), "] but it doesn not exist.", NULL);
			}
		}

		pcHeader = (CNamedIndexedHeader*)pvData;
		if (pcHeader->HasName())
		{
			szName = pcHeader->GetName();
			oiFromData = GetIndex(szName);
			if (oi != oiFromData)
			{
				cStackMemory.Kill();
				sIter.Kill();
				return gcLogger.Error2(__METHOD__, " NamedIndexedData corrupt.  Index [0x", LongToString(oi, 16), "] maps to name [", szName, "] but the name maps to index [0x", LongToString(oiFromData, 16), "].", NULL);
			}
		}

		oi = IndexIterate(&sIter, NULL, NULL, 0);
	}
	cStackMemory.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::ValidateNameToOidToName(void)
{
	SIndexTreeFileIterator	sIter;
	char					szName[MAX_KEY_SIZE + 1];
	OIndex					oi;
	bool					bExists;
	CStackMemory<2 KB>		cStackMemory;
	lsize					uiDataSize;
	lsize					uiMaxDataSize;
	void*					pvData;
	CNamedIndexedHeader*	pcHeader;
	bool					bResult;
	char*					szNameFromData;
	int						iResult;

	pvData = cStackMemory.Init();
	uiMaxDataSize = cStackMemory.GetStackSize();

	memset(szName, 0, MAX_KEY_SIZE + 1);
	bExists = StartNameIteration(&sIter, szName, &oi);
	while (bExists)
	{
		bResult = mcData.Get(oi, &uiDataSize, pvData, uiMaxDataSize);
		if (!bResult)
		{
			cStackMemory.Kill();
			sIter.Kill();
			return gcLogger.Error2(__METHOD__, " NamedIndexedData corrupt.  Iterated oid [0x", LongToString(oi, 16), "] but it doesn not exist.", NULL);
		}
		if (uiDataSize > uiMaxDataSize)
		{
			cStackMemory.Kill();
			pvData = cStackMemory.Init(uiDataSize);
			uiMaxDataSize = uiDataSize;

			bResult = mcData.Get(oi, &uiDataSize, pvData, uiMaxDataSize);
			if (!bResult)
			{
				cStackMemory.Kill();
				sIter.Kill();
				return gcLogger.Error2(__METHOD__, " NamedIndexedData corrupt.  Iterated oid [0x", LongToString(oi, 16), "] but it doesn not exist.", NULL);
			}
		}

		pcHeader = (CNamedIndexedHeader*)pvData;
		szNameFromData = pcHeader->GetName();
		iResult = StringCompare(szName, szNameFromData);
		if (iResult != 0)
		{
			cStackMemory.Kill();
			sIter.Kill();
			return gcLogger.Error2(__METHOD__, " NamedIndexedData corrupt.  Name [", szName, "] maps to index [0x", LongToString(oi, 16), "] but the index maps to name [", szNameFromData, "].", NULL);
		}

		bExists = NameIterate(&sIter, szName, &oi);
	}
	cStackMemory.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::ValidateConfigInitialised(void)
{
	bool	bResult;

	bResult = mcData.ValidateConfigInitialised();
	bResult |= mcNames.ValidateConfigInitialised();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::ValidateConfigKilled(void)
{
	bool	bResult;

	bResult = mcData.ValidateConfigKilled();
	bResult |= mcNames.ValidateConfigKilled();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::ValidateCache(void)
{
	return mcData.ValidateCache();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CNamedIndexedData::GetIndiciesSystemMemorySize(void)
{
	return mcData.GetIndiciesSystemMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CNamedIndexedData::GetDataSystemMemorySize(void)
{
	return mcData.GetDataSystemMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CNamedIndexedData::GetNamesSystemMemorySize(void)
{
	return mcNames.GetSystemMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNamedIndexedData::Dump(void)
{
	CChars	sz;

	sz.Init("---- Names -----")->AppendNewLine()->DumpKill();
	mcNames.DumpIndex();
	sz.Init()->AppendNewLine()->Append("--- Indicies ---")->AppendNewLine()->DumpKill();
	mcData.DumpIndex();
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CNamedIndexedData::StartIndexIteration(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CStackMemory<8 KB>		cStack;
	CNamedIndexedHeader*	pcHeader;
	void*					pvHeaderData;
	lsize					iMaxDataAndHeaderSize;
	OIndex					oi;
	lsize					iDataSize;

	iMaxDataAndHeaderSize = iMaxDataSize + sizeof(CNamedIndexedHeader) + MAX_KEY_SIZE;
	pcHeader = (CNamedIndexedHeader*)cStack.Init(iMaxDataAndHeaderSize);

	oi = mcData.StartIteration(psIterator, pcHeader, &iDataSize, iMaxDataAndHeaderSize);
	if (oi != INVALID_O_INDEX)
	{
		pvHeaderData = pcHeader->GetData();
		iDataSize = iDataSize - pcHeader->GetHeaderSize();
		SafeAssign(piDataSize, iDataSize);
		if (iMaxDataSize > 0)
		{
			memcpy(pvData, pvHeaderData, MinDataSize(iDataSize, iMaxDataSize));
		}
	}

	cStack.Kill();
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CNamedIndexedData::IndexIterate(SIndexTreeFileIterator* psIterator, void* pvData, lsize* piDataSize, lsize iMaxDataSize)
{
	CStackMemory<8 KB>		cStack;
	CNamedIndexedHeader*	pcHeader;
	void*					pvHeaderData;
	lsize					iMaxDataAndHeaderSize;
	OIndex					oi;
	lsize					iDataSize;

	iMaxDataAndHeaderSize = iMaxDataSize + sizeof(CNamedIndexedHeader) + MAX_KEY_SIZE;
	pcHeader = (CNamedIndexedHeader*)cStack.Init(iMaxDataAndHeaderSize);

	oi = mcData.Iterate(psIterator, pcHeader, &iDataSize, iMaxDataAndHeaderSize);
	if (oi != INVALID_O_INDEX)
	{
		pvHeaderData = pcHeader->GetData();
		iDataSize = iDataSize - pcHeader->GetHeaderSize();
		SafeAssign(piDataSize, iDataSize);
		if (iMaxDataSize > 0)
		{
			memcpy(pvData, pvHeaderData, MinDataSize(iDataSize, iMaxDataSize));
		}
	}

	cStack.Kill();
	return oi;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::StartNameIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	return mcNames.StartIteration(psIterator, szKey, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexedData::NameIterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	return mcNames.Iterate(psIterator, szKey, poi);
}

