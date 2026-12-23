#include <string.h>
#include "StringHelper.h"
#include "MapHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize MinDataSize(lsize uiDataSize, lsize uiMaxDataSize)
{
	if (uiMaxDataSize == 0)
	{
		return uiDataSize;
	}
	else if (uiMaxDataSize > uiDataSize)
	{
		return uiDataSize;
	}
	else
	{
		return uiMaxDataSize;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CopyString(char* szDest, char* szSource, size iSourceLength, size iMaxDestLength)
{
	if (szDest)
	{
		memcpy(szDest, szSource, MinDataSize(iSourceLength, iMaxDestLength));
		if ((iSourceLength < iMaxDestLength) || (iMaxDestLength == 0))
		{
			szDest[iSourceLength] = '\0';
			return true;
		}
		else
		{
			szDest[iMaxDestLength - 1] = '\0';
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CopyData(void* pvDest, void* pvSource, size iSourceLength, size iMaxDestLength)
{
	if (pvDest)
	{
		memcpy(pvDest, pvSource, MinDataSize(iSourceLength, iMaxDestLength));
		if ((iSourceLength < iMaxDestLength) || (iMaxDestLength == 0))
		{
			((char*)pvDest)[iSourceLength] = '\0';
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size StrDataSize(const char* pszData)
{
	size uiDataSize;

	if (StrEmpty(pszData))
	{
		return 0;
	}
	uiDataSize = StrLen(pszData) + 1;
	return uiDataSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size StrKeySize(const char* pszKey)
{
	size		iKeySize;

	if (StrEmpty(pszKey))
	{
		return 0;
	}

	iKeySize = StrLen(pszKey);
	return iKeySize;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes a node's size, as read from a file, and leaves the size the node is
// to have.  False if it isn't the size it must be: what uses the node takes
// it to have as many bytes as its type.
//
//////////////////////////////////////////////////////////////////////////
bool MapSizeFromFile(size* puiSize, size uiExpected)
{
	if (uiExpected == MAP_ANY_SIZE)
	{
		return true;
	}
	if (uiExpected == MAP_POINTER_SIZE)
	{
		if ((*puiSize != 4) && (*puiSize != 8))
		{
			return false;
		}
		*puiSize = sizeof(void*);
		return true;
	}
	return *puiSize == uiExpected;
}

