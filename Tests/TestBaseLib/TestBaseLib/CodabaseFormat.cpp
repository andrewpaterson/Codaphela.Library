#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/CodabaseFactory.h"
#include "CodabaseFormat.h"


#define CODABASE_FORMAT_CACHE			(64 KB)
#define CODABASE_FORMAT_MAX_DATA		128
#define CODABASE_FORMAT_ADDED			40
#define CODABASE_FORMAT_FIRST_ADDED		0x100LL

#define CHECK(b)	if (!(b)) { return __LINE__; }


//A record of the store: its name is NULL if it has none.
struct SCodabaseFormatRecord
{
	OIndex		oi;
	const char*	szName;
	const char*	szData;
};


//What the store holds.  Three records are of one size and so in one file, some keys and names start as others do, and
//one index is wider than 32 bits.
static const SCodabaseFormatRecord gasFormatRecords[] =
{
	{1LL,				NULL,		"The first record"},
	{2LL,				"Ox",		"An ox"},
	{3LL,				"Oxen",		"Oxen, more of them than one"},
	{0x103LL,			NULL,		"The third record"},
	{0x10003LL,			NULL,		"The other record"},
	{0x4902385234347LL,	"Pelican",	"A pelican, whose index needs more than 32 bits"},
	{0x4902385234348LL,	NULL,		"Longer than it was when it was added"},
};
#define CODABASE_FORMAT_RECORDS	(sizeof(gasFormatRecords) / sizeof(SCodabaseFormatRecord))


//////////////////////////////////////////////////////////////////////////
//
// The store in szDirectory, made if there is none, or NULL if it doesn't
// start.  Small caches can't hold what is changed; the others hold it all.
//
//////////////////////////////////////////////////////////////////////////
CCodabase* OpenCodabaseFormat(const char* szDirectory, bool bSmallCaches, EIndexWriteThrough eWriteThrough)
{
	if (bSmallCaches)
	{
		return CCodabaseFactory::Create(szDirectory, eWriteThrough, DS_No, CODABASE_FORMAT_DATA_CACHE, CODABASE_FORMAT_INDEX_CACHE, CODABASE_FORMAT_NAMES_CACHE);
	}
	else
	{
		return CCodabaseFactory::Create(szDirectory, eWriteThrough, DS_No, CODABASE_FORMAT_CACHE, CODABASE_FORMAT_CACHE, CODABASE_FORMAT_CACHE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the store into szDirectory, which has none: the records as they
// are added, then in a second commit one changed to another size, which
// leaves a hole in a file, and two removed.
//
//////////////////////////////////////////////////////////////////////////
int WriteCodabaseFormat(const char* szDirectory)
{
	CCodabase*						pcCodabase;
	const SCodabaseFormatRecord*	psRecord;
	size							i;
	char							szShort[] = "Shorter";
	char							szGone[] = "Gone by the end";

	pcCodabase = OpenCodabaseFormat(szDirectory, false, IWT_No);
	CHECK(pcCodabase != NULL);

	CHECK(pcCodabase->Open());
	for (i = 0; i < CODABASE_FORMAT_RECORDS; i++)
	{
		psRecord = &gasFormatRecords[i];
		if (i == CODABASE_FORMAT_RECORDS - 1)
		{
			CHECK(pcCodabase->Add(psRecord->oi, szShort, StrLen(szShort) + 1));
		}
		else if (psRecord->szName != NULL)
		{
			CHECK(pcCodabase->Add(psRecord->oi, psRecord->szName, (void*)psRecord->szData, StrLen(psRecord->szData) + 1));
		}
		else
		{
			CHECK(pcCodabase->Add(psRecord->oi, (void*)psRecord->szData, StrLen(psRecord->szData) + 1));
		}
	}
	CHECK(pcCodabase->Add(4LL, szGone, sizeof(szGone)));
	CHECK(pcCodabase->Add(0x20000LL, "Oxbow", szGone, sizeof(szGone)));
	CHECK(pcCodabase->Close());

	psRecord = &gasFormatRecords[CODABASE_FORMAT_RECORDS - 1];
	CHECK(pcCodabase->Open());
	CHECK(pcCodabase->Set(psRecord->oi, (void*)psRecord->szData, StrLen(psRecord->szData) + 1));
	CHECK(pcCodabase->Remove(4LL));
	CHECK(pcCodabase->Remove("Oxbow"));
	CHECK(pcCodabase->Close());
	SafeKill(pcCodabase);
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCodabaseFormatRecord(CCodabase* pcCodabase, OIndex oi, const char* szName, const char* szData)
{
	char	szRead[CODABASE_FORMAT_MAX_DATA];
	lsize	uiSize;

	memset(szRead, 0, CODABASE_FORMAT_MAX_DATA);
	if (!pcCodabase->Get(oi, &uiSize, szRead, CODABASE_FORMAT_MAX_DATA))
	{
		return false;
	}
	if ((uiSize != StrLen(szData) + 1) || (StringCompare(szRead, szData) != 0))
	{
		return false;
	}
	if (szName != NULL)
	{
		memset(szRead, 0, CODABASE_FORMAT_MAX_DATA);
		if ((pcCodabase->GetIndex(szName) != oi) || !pcCodabase->Get(szName, &uiSize, szRead, CODABASE_FORMAT_MAX_DATA))
		{
			return false;
		}
		return (uiSize == StrLen(szData) + 1) && (StringCompare(szRead, szData) == 0);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How many records an iteration over the indices finds.
//
//////////////////////////////////////////////////////////////////////////
static int64 CountCodabaseFormat(CCodabase* pcCodabase)
{
	SIndexTreeFileIterator	sIterator;
	char					szRead[CODABASE_FORMAT_MAX_DATA];
	lsize					uiSize;
	OIndex					oi;
	int64					iCount;

	iCount = 0;
	oi = pcCodabase->StartIndexIteration(&sIterator, szRead, &uiSize, CODABASE_FORMAT_MAX_DATA);
	while (oi != INVALID_O_INDEX)
	{
		iCount++;
		oi = pcCodabase->IndexIterate(&sIterator, szRead, &uiSize, CODABASE_FORMAT_MAX_DATA);
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// That the store holds what WriteCodabaseFormat leaves, and nothing else.
//
//////////////////////////////////////////////////////////////////////////
int CheckCodabaseFormat(CCodabase* pcCodabase)
{
	const SCodabaseFormatRecord*	psRecord;
	size							i;

	CHECK(pcCodabase->NumIndices() == (int64)CODABASE_FORMAT_RECORDS);
	CHECK(pcCodabase->NumNames() == 3);
	CHECK(CountCodabaseFormat(pcCodabase) == (int64)CODABASE_FORMAT_RECORDS);
	for (i = 0; i < CODABASE_FORMAT_RECORDS; i++)
	{
		psRecord = &gasFormatRecords[i];
		CHECK(IsCodabaseFormatRecord(pcCodabase, psRecord->oi, psRecord->szName, psRecord->szData));
	}
	CHECK(!pcCodabase->Contains(4LL));
	CHECK(!pcCodabase->Contains("Oxbow"));
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The data of the record ChangeCodabaseFormat adds i-th, of five sizes,
// as it is added or once it is changed.
//
//////////////////////////////////////////////////////////////////////////
static void AddedCodabaseFormatData(char* szData, int i, bool bChanged)
{
	int		iLength;
	int		c;

	iLength = 20 + ((bChanged ? i + 1 : i) % 5) * 12;
	for (c = 0; c < iLength; c++)
	{
		szData[c] = (char)((bChanged ? 'A' : 'a') + (i + c) % 26);
	}
	szData[iLength] = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddedCodabaseFormatName(char* szName, int i)
{
	szName[0] = 'N';
	szName[1] = (char)('a' + i / 8);
	szName[2] = (char)('a' + i % 8);
	szName[3] = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The bool ones say which of the added records are changed and removed.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAddedCodabaseFormatChanged(int i) { return (i % 3) == 0; }
static bool IsAddedCodabaseFormatRemoved(int i) { return (i % 7) == 1; }


//////////////////////////////////////////////////////////////////////////
//
// Opens the store WriteCodabaseFormat wrote and changes it: a record to
// data of its own size, one to a larger size, one removed by its name,
// and many added.  Then some of those are changed and some removed, in a
// second opening.
//
//////////////////////////////////////////////////////////////////////////
int ChangeCodabaseFormat(const char* szDirectory, bool bSmallCaches, EIndexWriteThrough eWriteThrough)
{
	CCodabase*	pcCodabase;
	char		szData[CODABASE_FORMAT_MAX_DATA];
	char		szName[4];
	int			i;
	char		szSame[] = "Same size record";
	char		szLarger[] = "An ox that has grown a good deal larger than it was";

	pcCodabase = OpenCodabaseFormat(szDirectory, bSmallCaches, eWriteThrough);
	CHECK(pcCodabase != NULL);
	CHECK(CheckCodabaseFormat(pcCodabase) == 0);
	CHECK(pcCodabase->Open());
	CHECK(pcCodabase->Set(1LL, szSame, sizeof(szSame)));
	CHECK(pcCodabase->Set("Ox", szLarger, sizeof(szLarger)));
	CHECK(pcCodabase->Remove("Pelican"));
	CHECK(pcCodabase->Close());

	CHECK(pcCodabase->Open());
	for (i = 0; i < CODABASE_FORMAT_ADDED; i++)
	{
		AddedCodabaseFormatData(szData, i, false);
		if ((i % 2) == 0)
		{
			AddedCodabaseFormatName(szName, i);
			CHECK(pcCodabase->Add(CODABASE_FORMAT_FIRST_ADDED * (i + 2), szName, szData, StrLen(szData) + 1));
		}
		else
		{
			CHECK(pcCodabase->Add(CODABASE_FORMAT_FIRST_ADDED * (i + 2), szData, StrLen(szData) + 1));
		}
	}
	CHECK(pcCodabase->Close());
	if (bSmallCaches)
	{
		CHECK(pcCodabase->NumIndicesCached() < pcCodabase->NumIndices());
		CHECK(pcCodabase->NumDataCached() < pcCodabase->NumIndices());
	}
	SafeKill(pcCodabase);

	pcCodabase = OpenCodabaseFormat(szDirectory, bSmallCaches, eWriteThrough);
	CHECK(pcCodabase != NULL);
	CHECK(pcCodabase->Open());
	for (i = 0; i < CODABASE_FORMAT_ADDED; i++)
	{
		if (IsAddedCodabaseFormatChanged(i))
		{
			AddedCodabaseFormatData(szData, i, true);
			CHECK(pcCodabase->Set(CODABASE_FORMAT_FIRST_ADDED * (i + 2), szData, StrLen(szData) + 1));
		}
		if (IsAddedCodabaseFormatRemoved(i))
		{
			CHECK(pcCodabase->Remove(CODABASE_FORMAT_FIRST_ADDED * (i + 2)));
		}
	}
	CHECK(pcCodabase->Close());
	SafeKill(pcCodabase);
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// That the store holds what ChangeCodabaseFormat leaves, and nothing else.
//
//////////////////////////////////////////////////////////////////////////
int CheckCodabaseFormatChanged(CCodabase* pcCodabase)
{
	const SCodabaseFormatRecord*	psRecord;
	char							szData[CODABASE_FORMAT_MAX_DATA];
	char							szName[4];
	size							i;
	int								iAdded;
	int64							iExpected;

	CHECK(IsCodabaseFormatRecord(pcCodabase, 1LL, NULL, "Same size record"));
	CHECK(IsCodabaseFormatRecord(pcCodabase, 2LL, "Ox", "An ox that has grown a good deal larger than it was"));
	CHECK(!pcCodabase->Contains("Pelican"));
	CHECK(!pcCodabase->Contains(0x4902385234347LL));
	for (i = 2; i < CODABASE_FORMAT_RECORDS; i++)
	{
		psRecord = &gasFormatRecords[i];
		if (psRecord->oi != 0x4902385234347LL)
		{
			CHECK(IsCodabaseFormatRecord(pcCodabase, psRecord->oi, psRecord->szName, psRecord->szData));
		}
	}

	iExpected = (int64)CODABASE_FORMAT_RECORDS - 1;
	for (iAdded = 0; iAdded < CODABASE_FORMAT_ADDED; iAdded++)
	{
		if (IsAddedCodabaseFormatRemoved(iAdded))
		{
			CHECK(!pcCodabase->Contains(CODABASE_FORMAT_FIRST_ADDED * (iAdded + 2)));
		}
		else
		{
			AddedCodabaseFormatData(szData, iAdded, IsAddedCodabaseFormatChanged(iAdded));
			AddedCodabaseFormatName(szName, iAdded);
			CHECK(IsCodabaseFormatRecord(pcCodabase, CODABASE_FORMAT_FIRST_ADDED * (iAdded + 2), ((iAdded % 2) == 0) ? szName : NULL, szData));
			iExpected++;
		}
	}
	CHECK(pcCodabase->NumIndices() == iExpected);
	CHECK(CountCodabaseFormat(pcCodabase) == iExpected);
	return 0;
}

