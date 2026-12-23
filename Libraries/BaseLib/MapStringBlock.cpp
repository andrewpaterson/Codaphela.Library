#ifdef LINUX_GNU
#include <strings.h>
#endif // LINUX_GNU
#include "MapStringBlock.h"
#include "Chars.h"
#include "MapHelper.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMapStringBlock::Init(bool bCaseSensitive, bool bOverwrite)
{
	Init(&gcSystemAllocator, bCaseSensitive, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMapStringBlock::Init(CMallocator* pcMalloc, bool bCaseSensitive, bool bOverwrite)
{
	DataCompare	fCaseFunc;

	fCaseFunc = CalculateCompareFunc(bCaseSensitive);
	CMapBlock::Init(pcMalloc, fCaseFunc, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMapStringBlock::Kill(void)
{
	CMapBlock::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CMapStringBlock::Get(const char* szKey)
{
	void*	pvData;
	size	iStrLen;

	if (!szKey)
	{
		return NULL;
	}

	iStrLen = StrLen(szKey) + 1;
	pvData = CMapBlock::Get((void*)szKey, iStrLen);
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CMapStringBlock::Get(const char* szKey, size* puiDataSize)
{
	void*	pvData;
	bool	bFound;
	size	iStrLen;

	if (!szKey)
	{
		return NULL;
	}

	iStrLen = StrLen(szKey) + 1;
	bFound = CMapBlock::Get((void*)szKey, iStrLen, &pvData, puiDataSize);
	if (bFound)
	{
		return pvData;
	}
	else
	{
		return NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CMapStringBlock::Put(const char* szKey, size uiDataSize)
{
	void*	pvData;
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return NULL;
	}

	iStrLen = StrLen(szKey) + 1;
	pvData = CMapBlock::Put(szKey, iStrLen, uiDataSize);
	return (void*)pvData;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::Put(const char* szKey, const void* pvData, size uiDataSize)
{
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return false;
	}

	iStrLen = StrLen(szKey) + 1;
	return CMapBlock::Put(szKey, iStrLen, pvData, uiDataSize);
}
//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::Remove(const char* szKey)
{
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return false;
	}

	iStrLen = StrLen(szKey) + 1;
	return CMapBlock::Remove(szKey, iStrLen);
}
//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::HasKey(const char* szKey)
{
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return false;
	}

	iStrLen = StrLen(szKey) + 1;
	return CMapBlock::HasKey(szKey, iStrLen);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::WriteCaseSensitivity(CFileWriter* pcFileWriter)
{
	bool	bCaseSensitive;

	bCaseSensitive = IsCaseSensitive();
	return pcFileWriter->WriteBool(bCaseSensitive);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteCaseSensitivity(pcFileWriter);
	bResult &= CMapBlock::Write(pcFileWriter);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
DataCompare CMapStringBlock::ReadCaseSensitivity(CFileReader* pcFileReader)
{
	bool			bCaseSensitive;
	DataCompare		fCaseFunc;

	if (!pcFileReader->ReadBool(&bCaseSensitive))
	{
		return NULL;
	}

	fCaseFunc = CalculateCompareFunc(bCaseSensitive);
	return fCaseFunc;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::Read(CFileReader* pcFileReader)
{
	return Read(pcFileReader, this, NULL);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::Read(CFileReader* pcFileReader, CDataIO* pcDataIO, CDataFree* pcDataFree)
{
	return Read(pcFileReader, pcDataIO, pcDataFree, MAP_ANY_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// Read, each value refused if the file has it another size than given.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: CSetString::Read walks a set's elements with the set's own iterator; only the check of a text is shared.
bool CMapStringBlock::Read(CFileReader* pcFileReader, CDataIO* pcDataIO, CDataFree* pcDataFree, size uiValueSize)
{
	//Do not call .Init() before Read().

	DataCompare		fCaseFunc;
	SMapIterator	sIter;
	void*			pvKey;
	size			uiKeySize;
	bool			bExists;

	fCaseFunc = ReadCaseSensitivity(pcFileReader);
	if (fCaseFunc == NULL)
	{
		return false;
	}
	if (!CMapBlock::Read(pcFileReader, fCaseFunc, pcDataIO, pcDataFree, MAP_ANY_SIZE, uiValueSize))
	{
		return false;
	}

	//The compares read a key to its zero, so each must have one.
	bExists = StartIteration(&sIter, &pvKey, &uiKeySize, NULL, NULL);
	while (bExists)
	{
		if (!StrFills((char*)pvKey, uiKeySize))
		{
			Kill();
			return false;
		}
		bExists = Iterate(&sIter, &pvKey, &uiKeySize, NULL, NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: GetWithValue compares a value, this an entry's address; only the iteration is shared.
char* CMapStringBlock::GetKeyForData(void* pvData)
{
	SMapIterator	sIter;
	void*			pvEntry;
	void*			pvKey;
	bool			bResult;

	if (pvData == NULL)
	{
		return NULL;
	}

	bResult = StartIteration(&sIter, &pvKey, NULL, &pvEntry, NULL);
	while (bResult)
	{
		if (pvEntry == pvData)
		{
			return (char*)pvKey;
		}
		bResult = Iterate(&sIter, &pvKey, NULL, &pvEntry, NULL);
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CMapStringBlock::IsCaseSensitive(void) const
{
	return mfKeyCompare == (DataCompare)&StringCompare;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMapStringBlock::SetCaseSensitive(bool bCaseSensitive)
{
	mfKeyCompare = CalculateCompareFunc(bCaseSensitive);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
DataCompare CMapStringBlock::CalculateCompareFunc(bool bCaseSensitive)
{
	if (bCaseSensitive)
	{
		return (DataCompare)&StringCompare;
	}
	else
	{
		return (DataCompare)&StringInsensitiveCompare;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CMapStringBlock::GetKeysAsString(CChars* pszDest, char* szSeparator)
{
	SMapIterator	sIter;
	char*			szKey;
	size			iStrLen;
	bool			bHasNext;
	bool			bFirst;

	bFirst = true;
	bHasNext = StartIteration(&sIter, (void**)&szKey, &iStrLen, NULL, NULL);
	while (bHasNext)
	{
		if (bFirst)
		{
			bFirst = false;
		}
		else
		{
			pszDest->Append(szSeparator);
		}

		pszDest->Append(szKey, iStrLen - 1);

		bHasNext = Iterate(&sIter, (void**)&szKey, &iStrLen, NULL, NULL);
	}
}

