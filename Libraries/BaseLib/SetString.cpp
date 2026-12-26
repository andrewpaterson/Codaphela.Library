#ifdef LINUX_GNU
#include <strings.h>
#endif // LINUX_GNU
#include "SetString.h"
#include "Chars.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSetString::Init(bool bCaseSensitive, bool bOverwrite)
{
	Init(&gcSystemAllocator, bCaseSensitive, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSetString::Init(CMallocator* pcMalloc, bool bCaseSensitive, bool bOverwrite)
{
	DataCompare	fCaseFunc;

	fCaseFunc = CalculateCompareFunc(bCaseSensitive);
	CSetBlock::Init(pcMalloc, fCaseFunc, bOverwrite);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CSetString::Kill(void)
{
	CSetBlock::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char* CSetString::Get(const char* szKey)
{
	size	iStrLen;
	char*	sz;

	if (!szKey)
	{
		return NULL;
	}

	iStrLen = StrLen(szKey) + 1;
	sz = (char*)CSetBlock::Get((void*)szKey, iStrLen);
	return sz;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
const char* CSetString::Put(const char* szKey)
{
	char*	sz;
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return NULL;
	}

	iStrLen = StrLen(szKey) + 1;
	sz = (char*)CSetBlock::Put(szKey, iStrLen);
	return sz;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSetString::Remove(const char* szKey)
{
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return false;
	}

	iStrLen = StrLen(szKey) + 1;
	return CSetBlock::Remove(szKey, iStrLen);
}
//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSetString::Has(const char* szKey)
{
	size	iStrLen;

	if (StrEmpty(szKey))
	{
		return false;
	}

	iStrLen = StrLen(szKey) + 1;
	return CSetBlock::Has(szKey, iStrLen);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSetString::WriteCaseSensitivity(CFileWriter* pcFileWriter)
{
	bool	bCaseSensitive;

	bCaseSensitive = IsCaseSensitive();
	return pcFileWriter->WriteBool(bCaseSensitive);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSetString::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteCaseSensitivity(pcFileWriter);
	bResult &= CSetBlock::Write(pcFileWriter);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
DataCompare CSetString::ReadCaseSensitivity(CFileReader* pcFileReader)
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
bool CSetString::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	return Read(pcFileReader, this, NULL, pcMallocLife);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSetString::Read(CFileReader* pcFileReader, CDataIO* pcDataIO, CDataFree* pcDataFree, CLifeInit<CMallocator>* pcMallocLife)
{
	//Do not call .Init() before Read().

	DataCompare			fCaseFunc;
	SSetBlockIterator	sIter;
	void*				pvText;
	size				uiSize;
	bool				bExists;

	MallocLifeNull(pcMallocLife);
	fCaseFunc = ReadCaseSensitivity(pcFileReader);
	if (fCaseFunc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}
	if (!CSetBlock::Read(pcFileReader, fCaseFunc, pcDataIO, pcDataFree, pcMallocLife))
	{
		return MallocLifeFailed(pcMallocLife);
	}

	//The compares read a string to its zero, so each must have one.
	bExists = StartIteration(&sIter, &pvText, &uiSize);
	while (bExists)
	{
		if (!StrFills((char*)pvText, uiSize))
		{
			Kill();
			return MallocLifeFailed(pcMallocLife);
		}
		bExists = Iterate(&sIter, &pvText, &uiSize);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CSetString::IsCaseSensitive(void) const
{
	return mfCompare == (DataCompare)&StringCompare;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
DataCompare CSetString::CalculateCompareFunc(bool bCaseSensitive)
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
void CSetString::GetKeysAsString(CChars* pszDest, char* szSeparator)
{
	SSetBlockIterator	sIter;
	char*			szKey;
	size			iStrLen;
	bool			bHasNext;
	bool			bFirst;

	bFirst = true;
	bHasNext = StartIteration(&sIter, (void**)&szKey, &iStrLen);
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

		bHasNext = Iterate(&sIter, (void**)&szKey, &iStrLen);
	}
}

