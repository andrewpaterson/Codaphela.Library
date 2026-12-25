#include "Logger.h"
#include "LogString.h"
#include "ArrayChars.h"
#include "MapBlock.h"
#include "IndexedGeneral.h"


char	gszInvalidIndex[] = "-1 (INVALID)";
char	gszNullIndex[] = "0 (NULL)";


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IndexToString(OIndex oi)
{
	if (oi == INVALID_O_INDEX)
	{
		return gszInvalidIndex;
	}
	else if (oi == NULL_O_INDEX)
	{
		return gszNullIndex;
	}
	else
	{
		return LongToString(oi);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsValidIndex(OIndex oi)
{
	return oi != INVALID_O_INDEX && oi != NULL_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the keys of a map whose keys are indices.  False if there wasn't the memory
// for them all.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: AddMapNames's walk, of keys of another type into another type of array.
bool AddMapIndices(CMapBlock* pcMap, CArrayOIndex* paoi)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;
	bool			bAll;

	bAll = true;
	bExists = pcMap->StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		bAll = paoi->Add(*((OIndex*)pvKey)) && bAll;
		bExists = pcMap->Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the keys of a map whose keys are text, which keep their terminating zero.
// False if there wasn't the memory for them all.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: AddMapIndices's walk, of keys of another type into another type of array.
bool AddMapNames(CMapBlock* pcMap, CArrayChars* paszNames)
{
	SMapIterator	sIter;
	void*			pvKey;
	void*			pvData;
	size			iKeySize;
	size			iDataSize;
	bool			bExists;
	bool			bAll;

	bAll = true;
	bExists = pcMap->StartIteration(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	while (bExists)
	{
		bAll = (paszNames->Add((char*)pvKey) != NULL) && bAll;
		bExists = pcMap->Iterate(&sIter, &pvKey, &iKeySize, &pvData, &iDataSize);
	}
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends a record's name whole.  Without the memory for it pszDest is left as it
// was and the answer is false: a record isn't to be taken for one with no name.
//
//////////////////////////////////////////////////////////////////////////
bool AppendName(CChars* pszDest, const char* szName, size uiLength)
{
	size	uiOldLength;

	uiOldLength = pszDest->Length();
	pszDest->Append(szName, uiLength);
	if (pszDest->Length() != uiOldLength + uiLength)
	{
		return gcLogger.Error2(__METHOD__, " There is no memory for a record's name.", NULL);
	}
	return true;
}

