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
#include "Logger.h"
#include "NamedIndexes.h"
#include "IndexedGeneral.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Init(CDurableFileController* pcController, CLifeInit<CNamedIndexesConfig> cConfig)
{
	mpcConfig = NULL;
	cConfig.ConfigureLife(&mcConfig, &mpcConfig);
	return mcIndexTree.Init(pcController, mpcConfig->GetSubDirectory(), mpcConfig->GetIndexCacheSize(), mpcConfig->GetIndexTreeEvictionCallback(), mpcConfig->GetEvictionStrategy(), this, IKR_No, mpcConfig->GetIndexTreeDataOrderer());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNamedIndexes::Kill(void)
{
	mcIndexTree.Kill();
	mcConfig.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::IndexTreeNodeEvicted(void* pvKey, size iKeySize, void* pvData, size iDataSize)
{
	if (iDataSize != sizeof(OIndex))
	{
		return gcLogger.Error2(__METHOD__, "Data evicted was not an OIndex.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Add(const char* szName, OIndex oi)
{
	size		iKeySize;

	if (szName != NULL)
	{
		iKeySize = StrLen(szName);
		return Add(szName, iKeySize, oi);
	}
	else
	{
		return Add(NULL, 0, oi);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Add(CChars* pszName, OIndex oi)
{
	if (pszName != NULL)
	{
		return Add(pszName->Text(), pszName->Length(), oi);
	}
	else
	{
		return Add(NULL, 0, oi);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Add(const char* szName, size iNameLength, OIndex oi)
{
	bool	bExists;

	if ((iNameLength != 0) && (szName != NULL))
	{
		if (!IsValidIndex(oi))
		{
			return AddError(szName, iNameLength, oi, "The index is invalid.");
		}

		bExists = mcIndexTree.HasKey((uint8*)szName, iNameLength);
		if (bExists)
		{
			return AddError(szName, iNameLength, oi, "It already exists.");
		}
		return mcIndexTree.Put((uint8*)szName, iNameLength, &oi, sizeof(OIndex));
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot Add index [", IndexToString(oi), "] with empty name.", NULL);;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::AddError(const char* szName, size iNameLength, OIndex oi, const char* szReason)
{
	CChars	sz;

	//The name needn't end with a zero.
	sz.Init();
	sz.AppendData2(szName, iNameLength);
	gcLogger.Error2(__METHOD__, " Cannot Add Name [", sz.Text(), "] with index [", IndexToString(oi), "].  ", szReason, NULL);
	sz.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Set(const char* szName, OIndex oi)
{
	size	iKeySize;
	bool	bExists;

	if (!StrEmpty(szName))
	{
		iKeySize = StrLen(szName);
		bExists = mcIndexTree.HasKey((uint8*)szName, iKeySize);
		if (!bExists)
		{
			return gcLogger.Error2(__METHOD__, " Cannot Set Name [", szName, "] and index [", IndexToString(oi), "].  The Name does not exist.", NULL);
		}
		return mcIndexTree.Put((uint8*)szName, iKeySize, &oi, sizeof(OIndex));
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot Set index [", IndexToString(oi), "] with empty name.", NULL);;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Set(CChars* pszName, OIndex oi)
{
	bool	bExists;

	if ((pszName != NULL) && (!pszName->Empty()))
	{
		bExists = mcIndexTree.HasKey((uint8*)pszName->Text(), pszName->Length());
		if (!bExists)
		{
			return gcLogger.Error2(__METHOD__, " Cannot Set Name [", pszName->Text(), "] and index [", IndexToString(oi), "].  The Name does not exist.", NULL);
		}
		return mcIndexTree.Put((uint8*)pszName->Text(), pszName->Length(), &oi, sizeof(OIndex));
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot Set index [", IndexToString(oi), "] with empty name.", NULL);;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Put(const char* szName, OIndex oi)
{
	size		iKeySize;

	if (!StrEmpty(szName))
	{
		iKeySize = StrLen(szName);
		return mcIndexTree.Put((uint8*)szName, iKeySize, &oi, sizeof(OIndex));
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put index [", IndexToString(oi), "] with empty name.", NULL);;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Put(CChars* pszName, OIndex oi)
{
	if ((pszName != NULL) && (!pszName->Empty()))
	{
		return mcIndexTree.Put((uint8*)pszName->Text(), pszName->Length(), &oi, sizeof(OIndex));
	}
	else
	{
		return gcLogger.Error2(__METHOD__, " Cannot Put index [", IndexToString(oi), "] with empty name.", NULL);;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CNamedIndexes::Get(const char* szName)
{
	size	iKeySize;
	OIndex	iResult;
	bool	bExists;

	if (!StrEmpty(szName))
	{
		iKeySize = StrLen(szName);
		bExists = mcIndexTree.Get((uint8*)szName, iKeySize, &iResult, NULL, sizeof(OIndex));
		if (bExists)
		{
			return iResult;
		}
	}
	return INVALID_O_INDEX;

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
OIndex CNamedIndexes::Get(CChars* pszName)
{
	OIndex	iResult;
	bool	bExists;

	if ((pszName != NULL) && !pszName->Empty())
	{
		bExists = mcIndexTree.Get((uint8*)pszName->Text(), pszName->Length(), &iResult, NULL, sizeof(OIndex));
		if (bExists)
		{
			return iResult;
		}
	}
	return INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Remove(const char* szName)
{
	size iKeySize;

	if (szName)
	{
		iKeySize = StrLen(szName);
		return mcIndexTree.Remove((uint8*)szName, iKeySize);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Remove(CChars* pszName)
{
	return pszName ? mcIndexTree.Remove((uint8*)pszName->Text(), pszName->Length()) : false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexes::NumElements(void)
{
	return mcIndexTree.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CNamedIndexes::NumUnread(void) const
{
	return mcIndexTree.NumUnread();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 CNamedIndexes::NumElementsCached(void)
{
	return mcIndexTree.NumMemoryElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Flush(void)
{
	return mcIndexTree.Flush();
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the name a walk has come to with a zero; no name and no index when it
// has ended.
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::FinishIterated(bool bExists, char* szKey, size iKeySize, OIndex* poi)
{
	if (bExists)
	{
		if (szKey)
		{
			szKey[iKeySize] = '\0';
		}
	}
	else
	{
		SafeAssign(poi, INVALID_O_INDEX);
		if (szKey)
		{
			szKey[0] = '\0';
		}
	}
	return bExists;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::StartIteration(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	size	iKeySize;
	bool	bExists;
	size	iDataSize;

	bExists = mcIndexTree.StartIteration(psIterator, (uint8*)szKey, &iKeySize, MAX_KEY_SIZE, poi, &iDataSize, sizeof(OIndex));
	return FinishIterated(bExists, szKey, iKeySize, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::Iterate(SIndexTreeFileIterator* psIterator, char* szKey, OIndex* poi)
{
	size	iKeySize;
	bool	bExists;
	size	iDataSize;

	bExists = mcIndexTree.Iterate(psIterator, (uint8*)szKey, &iKeySize, MAX_KEY_SIZE, poi, &iDataSize, sizeof(OIndex));
	return FinishIterated(bExists, szKey, iKeySize, poi);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNamedIndexes::IndexTreeDataSize(size uiSourceSize)
{
	if (uiSourceSize != 0)
	{
		return sizeof(OIndex);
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
bool CNamedIndexes::IndexTreeWriteData(void* pvDataBuffer, void* pvSource, size iFileDataSize, size uiSourceDataSize)
{
	memcpy(pvDataBuffer, pvSource, iFileDataSize);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::IndexTreeReadData(void* pvDest, void* pvDataBuffer, size uiDestDataSize, size iFileDataSize)
{
	if (iFileDataSize > uiDestDataSize)
	{
		return gcLogger.Error2(__METHOD__, " Data size [", SizeToString(iFileDataSize), "] in the file is more than [", SizeToString(uiDestDataSize), "].", NULL);
	}

	memset(pvDest, 0, uiDestDataSize);
	memcpy(pvDest, pvDataBuffer, iFileDataSize);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNamedIndexes::DumpIndex(void)
{
	mcIndexTree.Dump();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNamedIndexes::ValidateIndex(void)
{
	return mcIndexTree.ValidateIndexTree();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CIndexedData's, on a configuration of another type: the two classes share no base that holds it.
bool CNamedIndexes::ValidateConfigInitialised(void)
{
	if (!mcConfig.IsInitialised())
	{
		return gcLogger.Error2(__METHOD__, " NamedIndexes config is not initialised.", NULL);
	}
	if (!mcConfig.HasLifeCycleObject())
	{
		return gcLogger.Error2(__METHOD__, " NamedIndexes config has [NULL] life cycle object.", NULL);
	}
	if (mpcConfig == NULL)
	{
		return gcLogger.Error2(__METHOD__, " NamedIndexes config is [NULL].", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CIndexedData's, on a configuration of another type: the two classes share no base that holds it.
bool CNamedIndexes::ValidateConfigKilled(void)
{
	if (!mcConfig.IsKilled())
	{
		return gcLogger.Error2(__METHOD__, " NamedIndexes config is not killed", NULL);
	}
	if (mcConfig.HasLifeCycleObject())
	{
		return gcLogger.Error2(__METHOD__, " NamedIndexes config has [!NULL] life cycle object.", NULL);
	}
	if (mpcConfig != NULL)
	{
		return gcLogger.Error2(__METHOD__, " NamedIndexes config is [!NULL].", NULL);
	}
	return true;
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CNamedIndexes::GetSystemMemorySize(void)
{
	return mcIndexTree.GetSystemMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CNamedIndexes::GetUserMemorySize(void)
{
	return mcIndexTree.GetUserMemorySize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNamedIndexes::GetRootFlags(void) const
{
	return mcIndexTree.GetRoot()->GetFlags();
}

