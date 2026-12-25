#include <stdio.h>
#include <string.h>
#include <time.h>
#include "BaseLib/TypeConverter.h"
#include "BaseLib/Fat32.h"
#include "BaseLib/FatClusterCache.h"
#include "BaseLib/FatDebug.h"
#include "BaseLib/FatFilenameHelper.h"
#include "BaseLib/FatTime.h"
#include "TestLib/Assert.h"
#include "TestFat32Common.h"


//A test for each bug the FAT32 stress test (TestFatStress.cpp) found, the smallest way it shows.


//////////////////////////////////////////////////////////////////////////
//
// A FAT32 volume (formatted and mounted) on a drive with 65600 clusters of uiSectorsPerCluster sectors.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugVolume(CFatTestDrive* pcDrive, CFatVolume* pcVolume, uint8 uiSectorsPerCluster)
{
	pcDrive->Init((uint64)65600 * uiSectorsPerCluster + 4096);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT32, "Bugs", uiSectorsPerCluster, pcDrive));
	AssertInt(FAT_SUCCESS, pcVolume->Mount(pcDrive));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FatBugKill(CFatTestDrive* pcDrive, CFatVolume* pcVolume)
{
	AssertInt(FAT_SUCCESS, pcVolume->Unmount());
	pcDrive->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FatBugFill(uint8* puiData, uint32 uiSize, uint8 uiSeed)
{
	uint32	i;

	for (i = 0; i < uiSize; i++)
	{
		puiData[i] = (uint8)(i * 7 + uiSeed + (i >> 8));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FatBugCreate(CFatVolume* pcVolume, const char* szPath, uint8* puiData, uint32 uiSize)
{
	CFatFile	cFile;

	cFile.Init(pcVolume);
	AssertInt(FAT_SUCCESS, cFile.Open(szPath, FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	if (uiSize > 0)
	{
		AssertInt(FAT_SUCCESS, cFile.Write(puiData, uiSize));
	}
	AssertInt(FAT_SUCCESS, cFile.Close());
}


//////////////////////////////////////////////////////////////////////////
//
// The file holds exactly uiSize bytes of puiData.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugCheckFile(CFatVolume* pcVolume, const char* szPath, uint8* puiData, uint32 uiSize)
{
	CFatFile	cFile;
	uint8		auiRead[4096];
	lsize		uiBytesRead;

	cFile.Init(pcVolume);
	AssertInt(FAT_SUCCESS, cFile.Open(szPath, FAT_FILE_ACCESS_READ));
	AssertInt(uiSize, cFile.Size());
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, uiSize, &uiBytesRead));
	AssertLSize(uiSize, uiBytesRead);
	AssertMemory(puiData, auiRead, uiSize);
	AssertInt(FAT_SUCCESS, cFile.Close());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szDirectory's listing has szName (and its size in *puiSize).  Returns how many entries the listing has
// (but . and ..) in *puiCount.
//
//////////////////////////////////////////////////////////////////////////
static bool FatBugListed(CFatVolume* pcVolume, const char* szDirectory, const char* szName, uint32* puiSize, uint32* puiCount)
{
	SFatDirectoryEntry*		psEntry;
	SFatFileSystemQuery		sQuery;
	EFatCode				eResult;
	bool					bFound;

	bFound = false;
	*puiCount = 0;
	sQuery.Init();
	eResult = pcVolume->FindFirstFATEntry(szDirectory, 0, &psEntry, &sQuery);
	while ((eResult == FAT_SUCCESS) && (psEntry->szName[0] != '\0'))
	{
		if ((strcmp((char*)psEntry->szName, ".") != 0) && (strcmp((char*)psEntry->szName, "..") != 0))
		{
			(*puiCount)++;
		}
		if (strcmp((char*)psEntry->szName, szName) == 0)
		{
			bFound = true;
			*puiSize = psEntry->uiSize;
		}
		eResult = pcVolume->FindNextFATEntry(&psEntry, &sQuery);
	}
	sQuery.Kill(pcVolume->GetSectorCache());
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The long name checksum of a short name (as FAT stores it, 11 characters).
//
//////////////////////////////////////////////////////////////////////////
static uint8 FatBugChecksum(const char* szShortName)
{
	uint8	uiSum;
	int		i;

	uiSum = 0;
	for (i = 0; i < 11; i++)
	{
		uiSum = (uint8)(((uiSum & 1) << 7) + (uiSum >> 1) + (uint8)szShortName[i]);
	}
	return uiSum;
}


//////////////////////////////////////////////////////////////////////////
//
// The checksum of the short name of the file at szPath.
//
//////////////////////////////////////////////////////////////////////////
static uint8 FatBugFileChecksum(CFatVolume* pcVolume, const char* szPath)
{
	SFatDirectoryEntry	sEntry;

	AssertInt(FAT_SUCCESS, pcVolume->GetFileEntry(szPath, &sEntry));
	return FatBugChecksum((char*)sEntry.sRaw.uEntry.sFatRawCommon.szShortName);
}


//////////////////////////////////////////////////////////////////////////
//
// The number of clusters in the chain from uiCluster.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FatBugChainLength(CFatVolume* pcVolume, uint32 uiCluster)
{
	fatEntry	uiNext;
	uint32		uiCount;

	uiCount = 0;
	while ((uiCluster != 0) && !pcVolume->FatIsEOFEntry(uiCluster) && (uiCount < 100000))
	{
		uiCount++;
		AssertInt(FAT_SUCCESS, pcVolume->GetNextClusterEntry(uiCluster, &uiNext));
		uiCluster = uiNext;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A read that ended at the end of a cluster left the file on that cluster, so the next read read it again.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugReadEndsOnClusterBoundary(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[2048];
	uint8			auiRead[512];
	lsize			uiBytesRead;
	uint32			i;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 2048, 1);
	FatBugCreate(&cVolume, "\\Four clusters.bin", auiData, 2048);

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Four clusters.bin", FAT_FILE_ACCESS_READ));
	for (i = 0; i < 4; i++)
	{
		AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 512, &uiBytesRead));
		AssertLSize(512, uiBytesRead);
		AssertMemory(&auiData[i * 512], auiRead, 512);
	}
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A write inside the file that ended at the end of a cluster left the file on that cluster, so the next write wrote
// over it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugWriteEndsOnClusterBoundary(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[2048];

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 2048, 2);
	FatBugCreate(&cVolume, "\\Rewritten.bin", auiData, 2048);

	FatBugFill(auiData, 1024, 3);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Rewritten.bin", FAT_FILE_ACCESS_READ | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 512));
	AssertInt(FAT_SUCCESS, cFile.Write(&auiData[512], 512));
	AssertInt(FAT_SUCCESS, cFile.Close());

	FatBugCheckFile(&cVolume, "\\Rewritten.bin", auiData, 2048);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A write of part of a sector read the sector's old bytes into the wrong place in the cluster cache (and not at all
// when the write started at the sector's start), so the rest of the sector was written as zeros.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugPartialSectorWrite(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[3000];

	FatBugVolume(&cDrive, &cVolume, 8);
	FatBugFill(auiData, 3000, 4);
	FatBugCreate(&cVolume, "\\Patched.bin", auiData, 3000);

	//In the cluster's third sector, and at the start of its first.
	memset(&auiData[1100], 0xAA, 10);
	memset(&auiData[0], 0xBB, 10);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Patched.bin", FAT_FILE_ACCESS_READ | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Seek(1100, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Write(&auiData[1100], 10));
	AssertInt(FAT_SUCCESS, cFile.Seek(0, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Write(&auiData[0], 10));
	AssertInt(FAT_SUCCESS, cFile.Close());

	FatBugCheckFile(&cVolume, "\\Patched.bin", auiData, 3000);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A query that came to the end of a directory (its last cluster full) zeroed
// the directory's last entry in the sector cache to say so: the next file
// made in the directory took that entry, and the file there was lost.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugQueryEndErasesLastEntry(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[100];
	char			szPath[64];
	uint32			uiSize;
	uint32			uiCount;
	int				i;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 5);

	//. and .. (2 entries), Source (2) and four files (3 each) fill the 16 entries of the directory's cluster.
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dir"));
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dir\\Source"));
	for (i = 0; i < 4; i++)
	{
		sprintf(szPath, "\\Dir\\File Number %d.txt", i);
		FatBugCreate(&cVolume, szPath, auiData, 100);
	}

	//The listing comes to the end of the directory, then another file is made.
	AssertTrue(FatBugListed(&cVolume, "\\Dir", "File Number 3.txt", &uiSize, &uiCount));
	AssertInt((uint32)5, uiCount);
	FatBugCreate(&cVolume, "\\Dir\\File Number 4.txt", auiData, 100);

	AssertTrue(FatBugListed(&cVolume, "\\Dir", "File Number 3.txt", &uiSize, &uiCount));
	AssertInt((uint32)6, uiCount);
	for (i = 0; i < 5; i++)
	{
		sprintf(szPath, "\\Dir\\File Number %d.txt", i);
		FatBugCheckFile(&cVolume, szPath, auiData, 100);
	}
	FatBugKill(&cDrive, &cVolume);
}




//////////////////////////////////////////////////////////////////////////
//
// The entries for a long name that went into deleted entries over the end of
// a cluster were written from the wrong place: the sector where the free
// entries ended (not where they started), and a sector past the earlier
// cluster's last.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLongNameOverClusters(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[100];
	char			szName[256];
	char			szPath[300];
	uint32			uiSize;
	uint32			uiCount;
	int				i;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 6);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dir"));
	FatBugCreate(&cVolume, "\\Dir\\First.txt", auiData, 10);

	//250 characters: 20 long name entries and the short one, from the first cluster into the second, then deleted.
	for (i = 0; i < 250; i++)
	{
		szName[i] = (char)('a' + (i % 26));
	}
	szName[250] = '\0';
	sprintf(szPath, "\\Dir\\%s", szName);
	FatBugCreate(&cVolume, szPath, auiData, 20);
	FatBugCreate(&cVolume, "\\Dir\\Last.txt", auiData, 30);
	AssertInt(FAT_SUCCESS, cVolume.Delete(szPath));

	//A name of 18 entries goes in the deleted ones, over the end of the first cluster.
	szName[220] = '\0';
	szName[0] = 'X';
	sprintf(szPath, "\\Dir\\%s", szName);
	FatBugCreate(&cVolume, szPath, auiData, 100);

	AssertTrue(FatBugListed(&cVolume, "\\Dir", szName, &uiSize, &uiCount));
	AssertInt((uint32)100, uiSize);
	AssertInt((uint32)3, uiCount);
	FatBugCheckFile(&cVolume, szPath, auiData, 100);
	FatBugCheckFile(&cVolume, "\\Dir\\First.txt", auiData, 10);
	FatBugCheckFile(&cVolume, "\\Dir\\Last.txt", auiData, 30);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Names of every length that fills a long name entry exactly and one
// either side, up to 255 (all 20 entries, the 20th holding 9 characters),
// come back from a query as they were made (SetQueryLongFilenamePart copies
// each entry's 13 characters at once).  In the root: a path is at most 260.
//
//////////////////////////////////////////////////////////////////////////
void TestFatLongNameLengths(void)
{
	static const int	aiLengths[] = { 1, 12, 13, 14, 25, 26, 27, 38, 39, 40, 246, 247, 248, 254, 255 };
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	uint8				auiData[16];
	static char			aszNames[15][256];
	char				szPath[300];
	uint32				uiSize;
	uint32				uiCount;
	int					i;
	int					j;
	int					iFiles;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 16, 9);
	iFiles = (int)(sizeof(aiLengths) / sizeof(int));
	for (i = 0; i < iFiles; i++)
	{
		for (j = 0; j < aiLengths[i]; j++)
		{
			aszNames[i][j] = (char)(((j % 3) == 2) ? ('0' + (j % 10)) : ('a' + ((j + i) % 26)));
		}
		aszNames[i][aiLengths[i]] = '\0';
		sprintf(szPath, "\\%.255s", aszNames[i]);
		FatBugCreate(&cVolume, szPath, auiData, (uint32)i);
	}
	for (i = 0; i < iFiles; i++)
	{
		AssertTrue(FatBugListed(&cVolume, "\\", aszNames[i], &uiSize, &uiCount));
		AssertInt((uint32)i, uiSize);
		AssertInt((uint32)iFiles, uiCount);
		sprintf(szPath, "\\%.255s", aszNames[i]);
		FatBugCheckFile(&cVolume, szPath, auiData, (uint32)i);
	}
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A directory entry's times are decoded from its raw date and time when
// asked for: 2024-02-29 13:45:58 is that local time, 1980-01-01 00:00:00
// (the earliest FAT date) is too, and a new file's create time is the one
// its raw entry holds.
//
//////////////////////////////////////////////////////////////////////////
void TestFatDirectoryEntryTimes(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[16];
	time_t				tTime;
	struct tm*			psTime;

	memset(&sEntry, 0, sizeof(SFatDirectoryEntry));
	sEntry.sRaw.uEntry.sFatRawCommon.uiModifyDate = (uint16)(((2024 - 1980) << 9) | (2 << 5) | 29);
	sEntry.sRaw.uEntry.sFatRawCommon.uiModifyTime = (uint16)((13 << 11) | (45 << 5) | (58 >> 1));
	tTime = sEntry.GetModifyTime();
	psTime = localtime(&tTime);
	AssertInt(124, psTime->tm_year);
	AssertInt(1, psTime->tm_mon);
	AssertInt(29, psTime->tm_mday);
	AssertInt(13, psTime->tm_hour);
	AssertInt(45, psTime->tm_min);
	AssertInt(58, psTime->tm_sec);

	sEntry.sRaw.uEntry.sFatRawCommon.uiAccessDate = (uint16)((0 << 9) | (1 << 5) | 1);
	tTime = sEntry.GetAccessTime();
	psTime = localtime(&tTime);
	AssertInt(80, psTime->tm_year);
	AssertInt(0, psTime->tm_mon);
	AssertInt(1, psTime->tm_mday);
	AssertInt(0, psTime->tm_hour);

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 16, 4);
	FatBugCreate(&cVolume, "\\Timed.txt", auiData, 16);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Timed.txt", &sEntry));
	AssertTrue(sEntry.GetCreateTime() == (time_t)FatDecodeDateTime(sEntry.sRaw.uEntry.sFatRawCommon.uiCreateDate, sEntry.sRaw.uEntry.sFatRawCommon.uiCreateTime));
	AssertTrue(sEntry.GetModifyTime() == (time_t)FatDecodeDateTime(sEntry.sRaw.uEntry.sFatRawCommon.uiModifyDate, sEntry.sRaw.uEntry.sFatRawCommon.uiModifyTime));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// The time of a local date and time.
//
//////////////////////////////////////////////////////////////////////////
static time_t FatBugLocalTime(int iYear, int iMonth, int iDay, int iHour, int iMinute, int iSecond)
{
	struct tm	sTime;

	memset(&sTime, 0, sizeof(struct tm));
	sTime.tm_year = iYear - 1900;
	sTime.tm_mon = iMonth - 1;
	sTime.tm_mday = iDay;
	sTime.tm_hour = iHour;
	sTime.tm_min = iMinute;
	sTime.tm_sec = iSecond;
	sTime.tm_isdst = -1;
	return mktime(&sTime);
}


//////////////////////////////////////////////////////////////////////////
//
// FAT's date and time fields, worked out in unsigned (16 bits on the
// W65C816, where a time's hours shifted up overflow an int).
//
//////////////////////////////////////////////////////////////////////////
static uint16 FatBugDate(unsigned uiYear, unsigned uiMonth, unsigned uiDay)
{
	return (uint16)(((uiYear - 1980) << 9) | (uiMonth << 5) | uiDay);
}


static uint16 FatBugTime(unsigned uiHour, unsigned uiMinute, unsigned uiSecond)
{
	return (uint16)((uiHour << 11) | (uiMinute << 5) | (uiSecond >> 1));
}


//////////////////////////////////////////////////////////////////////////
//
// FatEncodeDateTime gives a time's local date and time in FAT's fields
// (seconds halved), and FAT's first or last date for a time outside 1980
// to 2107, not a date wrapped round: a machine with no clock has 1970.
//
//////////////////////////////////////////////////////////////////////////
void TestFatEncodeDateTime(void)
{
	uint16	uiDate;
	uint16	uiTime;

	FatEncodeDateTime(FatBugLocalTime(2026, 12, 11, 14, 35, 3), &uiDate, &uiTime);
	AssertShortHex(FatBugDate(2026, 12, 11), uiDate);
	AssertShortHex(FatBugTime(14, 35, 3), uiTime);

	FatEncodeDateTime(FatBugLocalTime(1980, 1, 1, 0, 0, 0), &uiDate, &uiTime);
	AssertShortHex(FatBugDate(1980, 1, 1), uiDate);
	AssertShortHex(FatBugTime(0, 0, 0), uiTime);

	FatEncodeDateTime(FatBugLocalTime(1975, 6, 1, 12, 0, 0), &uiDate, &uiTime);
	AssertShortHex(FatBugDate(1980, 1, 1), uiDate);
	AssertShortHex(FatBugTime(0, 0, 0), uiTime);

	FatEncodeDateTime(0, &uiDate, &uiTime);
	AssertShortHex(FatBugDate(1980, 1, 1), uiDate);
	AssertShortHex(FatBugTime(0, 0, 0), uiTime);

	//A 32 bit time_t (32 bit Linux's) ends in 2038.
	if (sizeof(time_t) >= 8)
	{
		FatEncodeDateTime(FatBugLocalTime(2040, 2, 29, 23, 59, 59), &uiDate, &uiTime);
		AssertShortHex(FatBugDate(2040, 2, 29), uiDate);
		AssertShortHex(FatBugTime(23, 59, 59), uiTime);

		FatEncodeDateTime(FatBugLocalTime(2107, 12, 31, 23, 59, 59), &uiDate, &uiTime);
		AssertShortHex(FatBugDate(2107, 12, 31), uiDate);
		AssertShortHex(FatBugTime(23, 59, 59), uiTime);

		FatEncodeDateTime(FatBugLocalTime(2108, 1, 1, 0, 0, 0), &uiDate, &uiTime);
		AssertShortHex(FatBugDate(2107, 12, 31), uiDate);
		AssertShortHex(FatBugTime(23, 59, 58), uiTime);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A boot sector whose bytes per sector isn't a power of two isn't mounted
// (sector offsets are shifted and masked); put back to 512 it is.
//
//////////////////////////////////////////////////////////////////////////
void TestFatMountSectorSizePowerOfTwo(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiSector[512];

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugKill(&cDrive, &cVolume);

	cDrive.Init((uint64)65600 + 4096);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT32, "Odd", 1, &cDrive));
	AssertTrue(cDrive.Read(0, auiSector));
	AssertInt(512, auiSector[11] | (auiSector[12] << 8));
	auiSector[11] = 0x00;
	auiSector[12] = 0x03;
	AssertTrue(cDrive.Write(0, auiSector));
	AssertFalse(cVolume.Mount(&cDrive) == FAT_SUCCESS);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	auiSector[11] = 0x00;
	auiSector[12] = 0x02;
	AssertTrue(cDrive.Write(0, auiSector));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A broken long name entry with a sequence past the 20th (30), or of 0, is
// not a long name: its characters went past the end of the query's name, or
// before its start (and over the query).  The file is listed by its short
// name and still reads.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugLongNameSequence(uint8 uiSequence)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[40];
	uint8				auiSector[512];
	char				szShortName[13];
	uint32				uiSector;
	uint32				uiSize;
	uint32				uiCount;
	uint16				uiOffset;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 40, 2);
	FatBugCreate(&cVolume, "\\Long nm.text", auiData, 40);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Long nm.text", &sEntry));
	uiSector = sEntry.uiSectorAddress;
	uiOffset = sEntry.uiSectorOffset;
	strcpy(szShortName, (char*)sEntry.szName);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	//The long name's one entry is just before the short one (in the same sector: it isn't the sector's first).
	AssertTrue(uiOffset >= 32);
	AssertTrue(cDrive.Read(uiSector, auiSector));
	AssertInt(FAT_FIRST_LFN_ENTRY | 1, auiSector[uiOffset - 32]);
	auiSector[uiOffset - 32] = (uint8)(FAT_FIRST_LFN_ENTRY | uiSequence);
	AssertTrue(cDrive.Write(uiSector, auiSector));

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertFalse(FatBugListed(&cVolume, "\\", "Long nm.text", &uiSize, &uiCount));
	AssertTrue(FatBugListed(&cVolume, "\\", szShortName, &uiSize, &uiCount));
	AssertInt((uint32)40, uiSize);
	AssertInt((uint32)1, uiCount);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLongNameSequence(void)
{
	FatBugLongNameSequence(30);
	FatBugLongNameSequence(21);
	FatBugLongNameSequence(0);
}


//////////////////////////////////////////////////////////////////////////
//
// A query kept every sector it had been in locked (and making a short name
// queried the directory again for each suffix tried, locking it again): a
// directory of more than 32 sectors could not be read to its end.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugBigDirectory(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[10];
	char			szPath[64];
	uint32			uiSize;
	uint32			uiCount;
	int				i;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 10, 15);

	//200 files of 3 entries: 38 sectors.
	for (i = 0; i < 200; i++)
	{
		sprintf(szPath, "\\Many files number %d.txt", i);
		FatBugCreate(&cVolume, szPath, auiData, 10);
	}
	AssertTrue(FatBugListed(&cVolume, "\\", "Many files number 199.txt", &uiSize, &uiCount));
	AssertInt((uint32)200, uiCount);
	FatBugCheckFile(&cVolume, "\\Many files number 0.txt", auiData, 10);
	FatBugCheckFile(&cVolume, "\\Many files number 199.txt", auiData, 10);
	FatBugKill(&cDrive, &cVolume);
}




//////////////////////////////////////////////////////////////////////////
//
// Writing a name's entries over the end of a cluster of more than one sector kept the old cluster's first sector,
// so the entries after it went sectors and clusters astray.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLongNamesInClustersOfSectors(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[100];
	char			szName[128];
	char			szPath[140];
	uint32			uiSize;
	uint32			uiCount;
	int				i;
	int				j;

	uiCount = 0;
	FatBugVolume(&cDrive, &cVolume, 2);
	FatBugFill(auiData, 100, 7);
	for (i = 0; i < 12; i++)
	{
		for (j = 0; j < 100; j++)
		{
			szName[j] = (char)('a' + ((i + j) % 26));
		}
		sprintf(&szName[100], "%d", i);
		sprintf(szPath, "\\%s", szName);
		FatBugCreate(&cVolume, szPath, auiData, 100);
	}
	for (i = 0; i < 12; i++)
	{
		for (j = 0; j < 100; j++)
		{
			szName[j] = (char)('a' + ((i + j) % 26));
		}
		sprintf(&szName[100], "%d", i);
		sprintf(szPath, "\\%s", szName);
		AssertTrue(FatBugListed(&cVolume, "\\", szName, &uiSize, &uiCount));
		FatBugCheckFile(&cVolume, szPath, auiData, 100);
	}
	AssertInt((uint32)12, uiCount);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A name that needs no long name (upper case 8.3) had no entries written (and its sector buffer was used before it
// was read).
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugShortNameOnly(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[100];
	uint32			uiSize;
	uint32			uiCount;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 8);
	FatBugCreate(&cVolume, "\\ABC.TXT", auiData, 100);
	AssertTrue(FatBugListed(&cVolume, "\\", "ABC.TXT", &uiSize, &uiCount));
	AssertInt((uint32)100, uiSize);
	FatBugCheckFile(&cVolume, "\\ABC.TXT", auiData, 100);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A long name (no short name could be made from it) was also compared as a short name: with the short name that
// was never written, whatever was in its buffer.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLongNameComparedAsShort(void)
{
	char		szShortName[13];
	uint16		auiLongName[FAT_MAX_PATH + 1];
	uint16		auiEntryLongName[FAT_MAX_FILENAME + 1];
	char		szPath[] = "A name much too long to be a short name.txt";
	uint8		auiEntryShortName[] = "DOCUMENTTXT";
	bool		bMatch;
	bool		bLongName;

	//The buffer holds the short name of what was looked for before.
	memcpy(szShortName, "DOCUMENTTXT", 12);
	auiEntryLongName[0] = 0;
	AssertInt(FAT_SUCCESS, MatchesFatFileName(&bMatch, &bLongName, szShortName, auiLongName, szPath, auiEntryLongName, auiEntryShortName));
	AssertTrue(bLongName);
	AssertFalse(bMatch);
}


//////////////////////////////////////////////////////////////////////////
//
// SetTotalFreeClusters assigned its parameter to itself: the free cluster count never changed.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFreeClusterCount(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[4096];
	uint32			uiFree;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 4096, 9);
	uiFree = cVolume.GetTotalFreeClusters();
	FatBugCreate(&cVolume, "\\Eight clusters.bin", auiData, 4096);
	AssertInt(uiFree - 8, cVolume.GetTotalFreeClusters());
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Eight clusters.bin"));
	AssertInt(uiFree, cVolume.GetTotalFreeClusters());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Creates files (numbered from *piNext on) until one's short name has the
// checksum of another's still there.  Returns the new one's number, and the
// other's in *piOther.
//
//////////////////////////////////////////////////////////////////////////
static int FatBugCreateTwins(CFatVolume* pcVolume, uint8* auiChecksums, bool* abExists, int* piNext, int* piOther)
{
	uint8	auiData[10];
	char	szPath[64];
	int		i;
	int		j;

	memset(auiData, 1, 10);
	for (i = *piNext; i < 128; i++)
	{
		sprintf(szPath, "\\Checksum twin number %d.txt", i);
		FatBugCreate(pcVolume, szPath, auiData, 10);
		auiChecksums[i] = FatBugFileChecksum(pcVolume, szPath);
		abExists[i] = true;
		for (j = 0; j < i; j++)
		{
			if (abExists[j] && (auiChecksums[j] == auiChecksums[i]))
			{
				*piNext = i + 1;
				*piOther = j;
				return i;
			}
		}
	}
	*piNext = i;
	*piOther = -1;
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Delete and Rename deleted every long name entry in the directory with the
// file's checksum: other files' long names too.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugChecksumTwins(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiChecksums[128];
	bool			abExists[128];
	char			szTwin[64];
	char			szOther[64];
	uint32			uiSize;
	uint32			uiCount;
	int				iNext;
	int				iTwin;
	int				iOther;

	FatBugVolume(&cDrive, &cVolume, 1);
	memset(abExists, 0, sizeof(abExists));
	iNext = 0;

	iTwin = FatBugCreateTwins(&cVolume, auiChecksums, abExists, &iNext, &iOther);
	AssertTrue(iTwin != -1);
	sprintf(szTwin, "\\Checksum twin number %d.txt", iTwin);
	sprintf(szOther, "Checksum twin number %d.txt", iOther);
	AssertInt(FAT_SUCCESS, cVolume.Delete(szTwin));
	abExists[iTwin] = false;
	AssertTrue(FatBugListed(&cVolume, "\\", szOther, &uiSize, &uiCount));
	AssertInt((uint32)(iNext - 1), uiCount);

	iTwin = FatBugCreateTwins(&cVolume, auiChecksums, abExists, &iNext, &iOther);
	AssertTrue(iTwin != -1);
	sprintf(szTwin, "\\Checksum twin number %d.txt", iTwin);
	sprintf(szOther, "Checksum twin number %d.txt", iOther);
	AssertInt(FAT_SUCCESS, cVolume.Rename(szTwin, "\\Renamed twin.txt"));
	AssertTrue(FatBugListed(&cVolume, "\\", szOther, &uiSize, &uiCount));
	AssertTrue(FatBugListed(&cVolume, "\\", "Renamed twin.txt", &uiSize, &uiCount));
	AssertInt((uint32)(iNext - 1), uiCount);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Truncating at the end of a cluster kept the cluster after it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugTruncateOnClusterBoundary(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	CFatFile			cFile;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[2048];
	uint32				uiFree;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 2048, 11);
	FatBugCreate(&cVolume, "\\Truncated.bin", auiData, 2048);
	uiFree = cVolume.GetTotalFreeClusters();

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Truncated.bin", FAT_FILE_ACCESS_READ | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Seek(1024, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Truncate());
	AssertInt(FAT_SUCCESS, cFile.Close());

	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Truncated.bin", &sEntry));
	AssertInt((uint32)1024, sEntry.uiSize);
	AssertInt((uint32)2, FatBugChainLength(&cVolume, GetFirstClusterFromFatEntry(&sEntry.sRaw, true)));
	AssertInt(uiFree + 2, cVolume.GetTotalFreeClusters());
	FatBugCheckFile(&cVolume, "\\Truncated.bin", auiData, 1024);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A read at the end of a file that fills its last cluster read a whole cluster past the end.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugReadPastEndOfFullCluster(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[1024];
	uint8			auiRead[1024];
	lsize			uiBytesRead;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 1024, 12);
	FatBugCreate(&cVolume, "\\Two clusters.bin", auiData, 1024);

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Two clusters.bin", FAT_FILE_ACCESS_READ));
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 1024, &uiBytesRead));
	AssertLSize(1024, uiBytesRead);
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 1, &uiBytesRead));
	AssertLSize(0, uiBytesRead);
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A query kept a long name after the short name entry it belonged to: a short name only entry after it with the
// same checksum was listed (and found) by the other file's long name.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLongNameKeptForNextEntry(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiData[100];
	char			szShortName[12];
	char			szPath[32];
	uint8			uiChecksum;
	uint32			uiSize;
	uint32			uiCount;
	int32			i;  //Counts past 32767.

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 13);
	FatBugCreate(&cVolume, "\\A long named file.txt", auiData, 50);
	uiChecksum = FatBugFileChecksum(&cVolume, "\\A long named file.txt");

	//An upper case 8.3 name with the same checksum.
	for (i = 0; i < 100000; i++)
	{
		sprintf(szShortName, "X%07d", i);
		memcpy(&szShortName[8], "TXT", 3);
		if (FatBugChecksum(szShortName) == uiChecksum)
		{
			break;
		}
	}
	AssertTrue(i < 100000);
	sprintf(szPath, "\\X%07d.TXT", i);
	FatBugCreate(&cVolume, szPath, auiData, 100);

	AssertTrue(FatBugListed(&cVolume, "\\", &szPath[1], &uiSize, &uiCount));
	AssertInt((uint32)100, uiSize);
	AssertTrue(FatBugListed(&cVolume, "\\", "A long named file.txt", &uiSize, &uiCount));
	AssertInt((uint32)50, uiSize);
	AssertInt((uint32)2, uiCount);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Opening to append to a file that fills its last cluster (a seek to its end) failed: the seek looked for the
// cluster after the last.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugAppendToFullCluster(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[1124];

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 1124, 14);
	FatBugCreate(&cVolume, "\\Appended.bin", auiData, 1024);

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Appended.bin", FAT_FILE_ACCESS_APPEND));
	AssertInt(FAT_SUCCESS, cFile.Write(&auiData[1024], 100));
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, "\\Appended.bin", auiData, 1124);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A path of uiLength characters into szPath: one name of the letter A after the backslash.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugLongPath(char* szPath, size uiLength)
{
	szPath[0] = '\\';
	memset(&szPath[1], 'A', uiLength - 1);
	szPath[uiLength] = '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// CFatFile with the room it has for a name seen.
//
//////////////////////////////////////////////////////////////////////////
class CFatBugFile : public CFatFile
{
public:
	size			NameSize(void) { return sizeof(mszName); }
	const char*		Name(void) { return mszName; }
};


//////////////////////////////////////////////////////////////////////////
//
// Paths longer than FAT_MAX_PATH are refused and nothing is changed; one as long as it can be is taken.
//
//////////////////////////////////////////////////////////////////////////
void TestFatPathLengths(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatDirectoryEntry	sEntry;
	char				szPath[402];
	char				szLongest[FAT_MAX_PATH + 1];
	uint8				auiData[100];
	size				uiLength;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 15);
	FatBugCreate(&cVolume, "\\Short.txt", auiData, 100);

	for (uiLength = FAT_MAX_PATH + 1; uiLength <= 401; uiLength += 20)
	{
		FatBugLongPath(szPath, uiLength);
		AssertInt(FAT_INVALID_FILENAME, cVolume.Rename("\\Short.txt", szPath));
		AssertInt(FAT_INVALID_FILENAME, cVolume.Rename(szPath, "\\Other.txt"));
		AssertInt(FAT_INVALID_FILENAME, cVolume.Delete(szPath));

		//A long directory part, which is what is copied.
		szPath[uiLength - 2] = '\\';
		AssertInt(FAT_INVALID_FILENAME, cVolume.Rename("\\Short.txt", szPath));
		AssertInt(FAT_INVALID_FILENAME, cVolume.Rename(szPath, "\\Other.txt"));
		AssertInt(FAT_INVALID_FILENAME, cVolume.Delete(szPath));
	}
	FatBugCheckFile(&cVolume, "\\Short.txt", auiData, 100);

	//A directory with a name of 240 characters and a file in it: a path of FAT_MAX_PATH.
	FatBugLongPath(szLongest, 241);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory(szLongest));
	szLongest[241] = '\\';
	memset(&szLongest[242], 'B', FAT_MAX_PATH - 242);
	szLongest[FAT_MAX_PATH] = '\0';
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\Short.txt", szLongest));
	FatBugCheckFile(&cVolume, szLongest, auiData, 100);
	AssertInt(FAT_SUCCESS, cVolume.Rename(szLongest, "\\Short.txt"));
	FatBugCheckFile(&cVolume, "\\Short.txt", auiData, 100);
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\Short.txt", szLongest));
	AssertInt(FAT_SUCCESS, cVolume.Delete(szLongest));
	AssertInt(FAT_FILE_NOT_FOUND, cVolume.Delete(szLongest));

	//Renaming a directory can make what is in it too long to name: it is refused and stays a directory.
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Outer"));
	memcpy(szPath, "\\Outer\\", 7);
	memset(&szPath[7], 'C', 100);
	szPath[107] = '\0';
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory(szPath));
	FatBugLongPath(szLongest, 200);
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\Outer", szLongest));
	FatBugLongPath(szPath, 200);
	szPath[200] = '\\';
	memset(&szPath[201], 'C', 100);
	szPath[301] = '\0';
	AssertInt(FAT_INVALID_FILENAME, cVolume.RemoveDirectory(szPath));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry(szPath, &sEntry));
	AssertTrue((sEntry.uiAttributes & FAT_ATTR_DIRECTORY) != 0);

	//A part of a path is copied with its end into FAT_MAX_PATH + 1 characters.
	FatBugLongPath(szPath, FAT_MAX_PATH + 1);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry(szPath, &sEntry));
	AssertInt('\0', sEntry.szName[0]);
	FatBugLongPath(szPath, FAT_MAX_PATH + 2);
	AssertInt(FAT_INVALID_FILENAME, cVolume.GetFileEntry(szPath, &sEntry));
	FatBugLongPath(szPath, FAT_MAX_PATH + 3);
	AssertInt(FAT_INVALID_FILENAME, cVolume.GetFileEntry(szPath, &sEntry));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A path with no backslash in it names something in the root directory, whatever is in memory before it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatPathWithoutBackslash(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatDirectoryEntry	sEntry;
	char				szMemory[20];
	char				szPart[20];
	const char*			szName;
	uint8				auiData[100];

	ParsePathAndFilename("Name.txt", szPart, &szName);
	AssertString("", szPart);
	AssertString("Name.txt", szName);
	ParsePathAndFilename("\\Name.txt", szPart, &szName);
	AssertString("", szPart);
	AssertString("Name.txt", szName);
	ParsePathAndFilename("\\Dir\\Sub\\Name.txt", szPart, &szName);
	AssertString("\\Dir\\Sub", szPart);
	AssertString("Name.txt", szName);
	ParsePathAndFilename("Dir\\N", szPart, &szName);
	AssertString("Dir", szPart);
	AssertString("N", szName);
	ParsePathAndFilename("Dir\\", szPart, &szName);
	AssertString("Dir", szPart);
	AssertString("", szName);
	strcpy(szMemory, "\\X");
	ParsePathAndFilename(&szMemory[2], szPart, &szName);
	AssertString("", szPart);
	AssertPointer(&szMemory[2], (void*)szName);

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 17);
	FatBugCreate(&cVolume, "\\Short.txt", auiData, 100);

	AssertInt(FAT_SUCCESS, cVolume.Rename("Short.txt", "Renamed longer.txt"));
	FatBugCheckFile(&cVolume, "\\Renamed longer.txt", auiData, 100);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Short.txt", &sEntry));
	AssertInt('\0', sEntry.szName[0]);
	AssertInt(FAT_SUCCESS, cVolume.Delete("Renamed longer.txt"));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Renamed longer.txt", &sEntry));
	AssertInt('\0', sEntry.szName[0]);

	strcpy(szMemory, "\\XPlain Folder");
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory(&szMemory[2]));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Plain Folder", &sEntry));
	AssertTrue(sEntry.szName[0] != '\0');
	AssertTrue((sEntry.uiAttributes & FAT_ATTR_DIRECTORY) != 0);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("Plain Folder\\Inner"));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Plain Folder\\Inner", &sEntry));
	AssertTrue((sEntry.uiAttributes & FAT_ATTR_DIRECTORY) != 0);
	AssertInt(FAT_INVALID_FILENAME, cVolume.CreateDirectory("Ends\\"));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A file made with the longest name, which the file keeps with its end.
//
//////////////////////////////////////////////////////////////////////////
void TestFatLongestNameKept(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatBugFile		cFile;
	char			szPath[FAT_MAX_FILENAME + 2];
	uint8			auiData[10];

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 10, 16);
	FatBugLongPath(szPath, FAT_MAX_FILENAME + 1);

	cFile.Init(&cVolume);
	AssertTrue(cFile.NameSize() >= FAT_MAX_FILENAME + 1);
	AssertInt(FAT_SUCCESS, cFile.Open(szPath, FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertString(&szPath[1], cFile.Name());
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 10));
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, szPath, auiData, 10);
	FatBugKill(&cDrive, &cVolume);
}


//A test drive whose reads fail while mbFailReads is set, and writes while mbFailWrites is.
class CFatBugFailingDrive : public CFatTestDrive
{
public:
	bool	mbFailReads;
	bool	mbFailWrites;

	bool	Read(uint64 uiSector, void* pvData) override
	{
		return !mbFailReads && CFatTestDrive::Read(uiSector, pvData);
	}

	bool	Read(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		return !mbFailReads && CFatTestDrive::Read(uiSector, uiNumSectors, pvData);
	}

	bool	Write(uint64 uiSector, void* pvData) override
	{
		return !mbFailWrites && CFatTestDrive::Write(uiSector, pvData);
	}

	bool	Write(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		return !mbFailWrites && CFatTestDrive::Write(uiSector, uiNumSectors, pvData);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A FAT16 volume (formatted and mounted) of a little over 4,200 clusters of
// a sector: few enough to fill.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugSmallVolume(CFatBugFailingDrive* pcDrive, CFatVolume* pcVolume)
{
	pcDrive->mbFailReads = false;
	pcDrive->mbFailWrites = false;
	pcDrive->Init((uint64)4300);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Small", 1, pcDrive));
	AssertInt(FAT_SUCCESS, pcVolume->Mount(pcDrive));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each of the volume's FATs is the same as the first, on the drive.
//
//////////////////////////////////////////////////////////////////////////
static bool FatBugSameTables(CFatTestDrive* pcDrive, CFatVolume* pcVolume)
{
	uint8	auiFirst[512];
	uint8	auiOther[512];
	uint32	uiSector;
	uint32	uiTable;

	AssertTrue(pcVolume->GetNoOfFatTables() > 1);
	for (uiSector = 0; uiSector < pcVolume->GetFatSize(); uiSector++)
	{
		pcDrive->Read(pcVolume->GetNoOfReservedSectors() + uiSector, auiFirst);
		for (uiTable = 1; uiTable < pcVolume->GetNoOfFatTables(); uiTable++)
		{
			pcDrive->Read(pcVolume->GetNoOfReservedSectors() + (uint64)uiTable * pcVolume->GetFatSize() + uiSector, auiOther);
			if (memcmp(auiFirst, auiOther, 512) != 0)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the first FAT was written: another computer that used the second saw
// the files' clusters free.  A FAT32 volume that says its FATs aren't kept the
// same has only the first written.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugBothTables(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	uint8					auiData[3000];
	uint8					auiBoot[512];

	FatBugFill(auiData, 3000, 20);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\First.bin", auiData, 3000);
	FatBugCreate(&cVolume, "\\Second.bin", auiData, 3000);
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\First.bin"));
	AssertInt(FAT_SUCCESS, cVolume.Flush());
	AssertTrue(FatBugSameTables(&cDrive, &cVolume));
	FatBugKill(&cDrive, &cVolume);

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugCreate(&cVolume, "\\First.bin", auiData, 3000);
	AssertInt(FAT_SUCCESS, cVolume.Flush());
	AssertTrue(FatBugSameTables(&cDrive, &cVolume));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	AssertTrue(cDrive.Read(0, auiBoot));
	((SFatBIOSParameterBlock*)auiBoot)->uFatEx.sFat32.uiExtendedFlags = 0x80;
	AssertTrue(cDrive.Write(0, auiBoot));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertTrue(FatBugSameTables(&cDrive, &cVolume));
	FatBugCreate(&cVolume, "\\Second.bin", auiData, 3000);
	AssertInt(FAT_SUCCESS, cVolume.Flush());
	AssertFalse(FatBugSameTables(&cDrive, &cVolume));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A walk of more than 65,535 clusters was cut to 16 bits: a file that long
// was written over its own start.  Three clusters in a ring make the walk.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugSeekManyClusters(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint32			uiCluster;
	uint32			uiCount;

	FatBugVolume(&cDrive, &cVolume, 1);
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(5, 6));
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(6, 7));
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(7, 5));
	AssertInt(FAT_SUCCESS, cVolume.SeekByClusterCount(5, 1, &uiCluster));
	AssertInt((uint32)6, uiCluster);
	uiCount = 65536 + 1;
	AssertInt(FAT_SUCCESS, cVolume.SeekByClusterCount(5, uiCount, &uiCluster));
	AssertInt((uint32)7, uiCluster);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// One write of 32MB or more to the cluster cache kept its last sector in 16
// bits: it took the first sector's bytes only and said it had done them all.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugWriteManySectors(void)
{
	CFatTestDrive		cDrive;
	CFatClusterCache	cCache;
	uint8				auiData[2048];
	uint8				auiRead[2048];
	uint32				uiLength;

	FatBugFill(auiData, 2048, 21);
	cDrive.Init((uint64)64);
	cCache.Init(&cDrive, 2048, 512);
	uiLength = 0x02000000 + 512;
	AssertTrue(cCache.Write(auiData, 3, 8, 0, &uiLength, 0));
	AssertInt((uint32)(0x02000000 + 512 - 2048), uiLength);
	AssertTrue(cCache.Flush());
	AssertTrue(cDrive.Read(8, 4, auiRead));
	AssertMemory(auiData, auiRead, 2048);

	uiLength = 0xffffffff;
	AssertTrue(cCache.Write(&auiData[100], 4, 12, 100, &uiLength, 100));
	AssertInt((uint32)(0xffffffff - 1948), uiLength);
	cCache.Kill();
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A read of the most bytes there can be, from past a cluster's start, was
// taken as a short one and copied 4GB over its caller's memory.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugReadTheRest(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[1000];
	uint8			auiRead[1000];
	lsize			uiBytesRead;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 1000, 19);
	FatBugCreate(&cVolume, "\\Rest.bin", auiData, 1000);

	memset(auiRead, 0, 1000);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Rest.bin", FAT_FILE_ACCESS_READ));
	AssertInt(FAT_SUCCESS, cFile.Seek(100, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, MAX_UINT32, &uiBytesRead));
	AssertLSize(900, uiBytesRead);
	AssertMemory(&auiData[100], auiRead, 900);
	AssertInt(0, auiRead[900]);
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// The cluster the directory szPath's .. names.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FatBugParentCluster(CFatVolume* pcVolume, const char* szPath)
{
	SFatDirectoryEntry		sEntry;
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psDotDot;

	AssertInt(FAT_SUCCESS, pcVolume->GetFileEntry(szPath, &sEntry));
	sBuffer = pcVolume->ReadSector(pcVolume->CalculateFirstSectorOfCluster(pcVolume->GetEntryCluster(&sEntry.sRaw)));
	AssertTrue(sBuffer.IsValid());
	psDotDot = (SFatRawDirectoryEntry*)sBuffer.Get() + 1;
	AssertInt(0, memcmp(psDotDot->uEntry.sFatRawCommon.szShortName, "..         ", 11));
	return pcVolume->GetEntryCluster(psDotDot);
}


//////////////////////////////////////////////////////////////////////////
//
// A directory moved to another one kept the .. of the one it left, and one
// could be moved into itself, where nothing could reach it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugMoveDirectory(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[100];

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 100, 22);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\First"));
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Second"));
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\First\\Moved"));
	FatBugCreate(&cVolume, "\\First\\Moved\\File.bin", auiData, 100);

	AssertInt(FAT_SUCCESS, cVolume.Rename("\\First\\Moved", "\\Second\\Moved"));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Second", &sEntry));
	AssertInt(cVolume.GetEntryCluster(&sEntry.sRaw), FatBugParentCluster(&cVolume, "\\Second\\Moved"));
	FatBugCheckFile(&cVolume, "\\Second\\Moved\\File.bin", auiData, 100);

	AssertInt(FAT_SUCCESS, cVolume.Rename("\\Second\\Moved", "\\Moved"));
	AssertInt((uint32)0, FatBugParentCluster(&cVolume, "\\Moved"));
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\Moved", "\\First\\Moved"));
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\First\\Moved", "\\First\\Renamed"));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\First", &sEntry));
	AssertInt(cVolume.GetEntryCluster(&sEntry.sRaw), FatBugParentCluster(&cVolume, "\\First\\Renamed"));

	AssertInt(FAT_DIRECTORY_DOES_NOT_EXIST, cVolume.Rename("\\First\\Renamed", "\\Missing\\Renamed"));
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.Rename("\\Second", "\\First\\Renamed\\File.bin\\Second"));
	AssertInt(FAT_INVALID_PATH, cVolume.Rename("\\First", "\\First\\Inside"));
	AssertInt(FAT_INVALID_PATH, cVolume.Rename("\\First", "\\First\\Renamed\\Inside"));
	FatBugCheckFile(&cVolume, "\\First\\Renamed\\File.bin", auiData, 100);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Gives the file or directory szPath attributes too.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugAddAttributes(CFatVolume* pcVolume, const char* szPath, uint8 uiAttributes)
{
	SFatDirectoryEntry		sEntry;
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psRaw;

	AssertInt(FAT_SUCCESS, pcVolume->GetFileEntry(szPath, &sEntry));
	AssertTrue(sEntry.szName[0] != '\0');
	sBuffer = pcVolume->ReadSector(sEntry.uiSectorAddress);
	AssertTrue(sBuffer.IsValid());
	psRaw = (SFatRawDirectoryEntry*)(sBuffer.Get() + sEntry.uiSectorOffset);
	psRaw->uEntry.sFatRawCommon.uiAttributes |= uiAttributes;
	pcVolume->DirtySector(sBuffer);
}


//////////////////////////////////////////////////////////////////////////
//
// Read-only, hidden and system files weren't found by their paths: they
// couldn't be opened, another of the same name was made beside them, and a
// directory of them was removed as empty.  A read-only file is read, and not
// written or deleted.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugAttributes(void)
{
	static const uint8	auiAttributes[] = { FAT_ATTR_READ_ONLY, FAT_ATTR_HIDDEN, FAT_ATTR_SYSTEM };
	static const char*	aszPaths[] = { "\\Folder\\Read only.bin", "\\Folder\\HIDDEN.BIN", "\\Folder\\System.bin" };

	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	CFatFile			cFile;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[600];
	uint32				uiSize;
	uint32				uiCount;
	int					i;

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 600, 23);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Folder"));
	for (i = 0; i < 3; i++)
	{
		FatBugCreate(&cVolume, aszPaths[i], auiData, 600);
		FatBugAddAttributes(&cVolume, aszPaths[i], auiAttributes[i]);
		FatBugCheckFile(&cVolume, aszPaths[i], auiData, 600);
		AssertInt(FAT_DIRECTORY_NOT_EMPTY, cVolume.RemoveDirectory("\\Folder"));
		if (i != 0)
		{
			FatBugCreate(&cVolume, aszPaths[i], auiData, 300);
			FatBugCheckFile(&cVolume, aszPaths[i], auiData, 600);
			AssertInt(FAT_SUCCESS, cVolume.Delete(aszPaths[i]));
			AssertInt(FAT_SUCCESS, cVolume.GetFileEntry(aszPaths[i], &sEntry));
			AssertTrue(sEntry.szName[0] == '\0');
			AssertInt(FAT_DIRECTORY_NOT_EMPTY, cVolume.RemoveDirectory("\\Folder"));
		}
	}

	//Listed: the read-only one, not the hidden.
	FatBugCreate(&cVolume, aszPaths[1], auiData, 600);
	FatBugAddAttributes(&cVolume, aszPaths[1], FAT_ATTR_HIDDEN);
	AssertTrue(FatBugListed(&cVolume, "\\Folder", "Read only.bin", &uiSize, &uiCount));
	AssertInt((uint32)1, uiCount);

	cFile.Init(&cVolume);
	AssertInt(FAT_FILE_IS_READ_ONLY, cFile.Open(aszPaths[0], FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_INVALID_HANDLE, cFile.Close());
	AssertInt(FAT_FILE_IS_READ_ONLY, cFile.Open(aszPaths[0], FAT_FILE_ACCESS_CREATE_OR_OVERWRITE));
	AssertInt(FAT_INVALID_HANDLE, cFile.Close());
	AssertInt(FAT_FILE_IS_READ_ONLY, cVolume.Delete(aszPaths[0]));
	FatBugCheckFile(&cVolume, aszPaths[0], auiData, 600);
	AssertInt(FAT_SUCCESS, cVolume.Rename(aszPaths[0], "\\Moved.bin"));
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Moved.bin", &sEntry));
	AssertTrue((sEntry.uiAttributes & FAT_ATTR_READ_ONLY) != 0);
	AssertInt(FAT_SUCCESS, cVolume.Delete(aszPaths[1]));
	FatBugAddAttributes(&cVolume, "\\Folder", FAT_ATTR_READ_ONLY);
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\Folder"));

	//An empty file keeps its attributes when it is written.
	FatBugCreate(&cVolume, "\\Empty.bin", NULL, 0);
	FatBugAddAttributes(&cVolume, "\\Empty.bin", FAT_ATTR_HIDDEN);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Empty.bin", FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 10));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Empty.bin", &sEntry));
	AssertTrue((sEntry.uiAttributes & FAT_ATTR_HIDDEN) != 0);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A volume that ran out kept every cluster that the write which failed had
// taken, or lost the file's own last one.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFullVolume(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	SFatDirectoryEntry		sEntry;
	uint8					auiData[1024];
	uint32					uiFree;
	uint32					uiNow;
	uint32					uiPass;

	FatBugFill(auiData, 1024, 24);
	FatBugSmallVolume(&cDrive, &cVolume);
	AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiFree));

	//From cluster 2, then from the cluster after the last taken, with a file that has clusters and one that has none.
	for (uiPass = 0; uiPass < 3; uiPass++)
	{
		cFile.Init(&cVolume);
		AssertInt(FAT_SUCCESS, cFile.Open("\\Big.bin", FAT_FILE_ACCESS_WRITE | FAT_FILE_ACCESS_CREATE));
		if (uiPass == 1)
		{
			AssertInt(FAT_SUCCESS, cFile.Write(auiData, 1024));
		}
		AssertInt(FAT_INSUFFICIENT_DISK_SPACE, cFile.AllocateClusters((uiFree + 1) * 512));
		AssertFalse(cFile.IsBusy());
		AssertInt(FAT_SUCCESS, cFile.Close());
		AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiNow));
		AssertInt((uiPass == 0) ? uiFree : uiFree - 2, uiNow);
	}
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Big.bin", &sEntry));
	AssertInt((uint32)2, FatBugChainLength(&cVolume, cVolume.GetEntryCluster(&sEntry.sRaw)));
	FatBugCheckFile(&cVolume, "\\Big.bin", auiData, 1024);

	//All of them can still be had.
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Big.bin", FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.AllocateClusters(uiFree * 512));
	AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiNow));
	AssertInt((uint32)0, uiNow);
	AssertInt(FAT_INSUFFICIENT_DISK_SPACE, cVolume.CreateDirectory("\\None"));
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, "\\Big.bin", auiData, 1024);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Truncate left the cluster it freed in the file's cache: closing the file
// wrote it over whatever file had the cluster by then.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugTruncateCachedCluster(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[1024];
	uint8			auiOther[512];

	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugFill(auiData, 1024, 25);
	FatBugFill(auiOther, 512, 26);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Truncated.bin", FAT_FILE_ACCESS_WRITE | FAT_FILE_ACCESS_CREATE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 1024));
	AssertInt(FAT_SUCCESS, cFile.Seek(100, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Truncate());

	//The cluster freed is the first one free.
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cVolume.Mount(&cDrive);
	FatBugCreate(&cVolume, "\\Other.bin", auiOther, 512);
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, "\\Other.bin", auiOther, 512);
	FatBugCheckFile(&cVolume, "\\Truncated.bin", auiData, 100);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Unmount wrote the free cluster count to sector 0 of a FAT32 volume that has
// no information sector, and to a drive whose mount had failed.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugNoInformationSector(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	uint8			auiBoot[512];
	uint8			auiNow[512];
	uint8			auiInformation[512];

	FatBugVolume(&cDrive, &cVolume, 1);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertTrue(cDrive.Read(0, auiBoot));
	((SFatBIOSParameterBlock*)auiBoot)->uFatEx.sFat32.uiFileSystemInformation = 0;
	AssertTrue(cDrive.Write(0, auiBoot));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertTrue(cDrive.Read(0, auiNow));
	AssertMemory(auiBoot, auiNow, 512);

	//Not a volume: its media byte isn't the FAT's.
	((SFatBIOSParameterBlock*)auiBoot)->uFatEx.sFat32.uiFileSystemInformation = 1;
	((SFatBIOSParameterBlock*)auiBoot)->uiMediaType ^= 0x55;
	AssertTrue(cDrive.Write(0, auiBoot));
	memset(auiInformation, 0x77, 512);
	AssertTrue(cDrive.Write(1, auiInformation));
	AssertFalse(FAT_SUCCESS == cVolume.Mount(&cDrive));
	cVolume.Unmount();
	AssertTrue(cDrive.Read(1, auiNow));
	AssertMemory(auiInformation, auiNow, 512);
	AssertTrue(cDrive.Read(0, auiNow));
	AssertMemory(auiBoot, auiNow, 512);
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads sectors after the volume's own until its sector cache holds none of
// its FAT or directories.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugForgetSectors(CFatVolume* pcVolume)
{
	uint32	i;

	AssertInt(FAT_SUCCESS, pcVolume->Flush());
	for (i = 0; i < 8; i++)
	{
		AssertTrue(pcVolume->ReadSector(pcVolume->GetFirstDataSector() + 1000 + i).IsValid());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A drive that fails: a read that couldn't be done said it had been, a file
// whose Close failed was still open with its cache freed, and one whose
// Truncate or AllocateClusters failed was in use for ever.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFailingDrive(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	uint8					auiData[1024];
	uint8					auiRead[1024];
	lsize					uiBytesRead;

	FatBugFill(auiData, 1024, 27);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\File.bin", auiData, 1024);

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\File.bin", FAT_FILE_ACCESS_READ));
	cDrive.mbFailReads = true;
	uiBytesRead = 7;
	AssertInt(FAT_CANNOT_READ_MEDIA, cFile.Read(auiRead, 1024, &uiBytesRead));
	AssertLSize(0, uiBytesRead);
	AssertInt((uint32)0, cFile.Tell());
	AssertFalse(cFile.IsBusy());
	cDrive.mbFailReads = false;
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 1024, &uiBytesRead));
	AssertLSize(1024, uiBytesRead);
	AssertMemory(auiData, auiRead, 1024);
	AssertInt(FAT_SUCCESS, cFile.Close());

	//Truncate has to write the cluster it has cached first.
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\File.bin", FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 10));
	cDrive.mbFailWrites = true;
	AssertInt(FAT_CANNOT_WRITE_MEDIA, cFile.Truncate());
	AssertFalse(cFile.IsBusy());

	AssertInt(FAT_CANNOT_WRITE_MEDIA, cFile.Close());
	cDrive.mbFailWrites = false;
	AssertInt(FAT_INVALID_HANDLE, cFile.Read(auiRead, 1, &uiBytesRead));
	AssertInt(FAT_INVALID_HANDLE, cFile.Write(auiData, 1));
	AssertInt(FAT_INVALID_HANDLE, cFile.Truncate());
	AssertInt(FAT_INVALID_HANDLE, cFile.Close());
	FatBugCheckFile(&cVolume, "\\File.bin", auiData, 1024);

	//The chain can't be read: nothing of it is cached in a volume just mounted but its first sectors.
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cFile.Open("\\File.bin", FAT_FILE_ACCESS_WRITE));
	FatBugForgetSectors(&cVolume);
	cDrive.mbFailReads = true;
	AssertInt(FAT_CANNOT_READ_MEDIA, cFile.AllocateClusters(4096));
	AssertFalse(cFile.IsBusy());
	cDrive.mbFailReads = false;
	AssertInt(FAT_SUCCESS, cFile.AllocateClusters(4096));
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Printing a volume: its BIOS parameter block, which printed nothing, and its
// FAT's last sector, which was left out.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugPrinting(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CChars					sz;
	char					szSector[64];

	FatBugSmallVolume(&cDrive, &cVolume);
	sz.Init("Before");
	PrintBiosParameterBlock(&sz, &cVolume);
	AssertTrue(sz.StartsWith("Before"));
	AssertNotNull(strstr(sz.Text(), "Sectors per cluster:  1\n"));
	AssertNotNull(strstr(sz.Text(), "Bytes per sector:     512\n"));
	AssertNotNull(strstr(sz.Text(), "FATs:                 2\n"));
	sz.Kill();

	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(cVolume.GetNumClusters() + 1, cVolume.GetEndOfClusterMarker()));
	sz.Init();
	AssertInt(FAT_SUCCESS, PrintInterestingFATClusters(&sz, &cVolume));
	sprintf(szSector, "Sector (%u)", (unsigned)(cVolume.GetNoOfReservedSectors() + (cVolume.GetNumClusters() + 1) / 256));
	AssertNotNull(strstr(sz.Text(), szSector));
	sz.Kill();
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A directory that had no room for its entry in a full root directory kept its
// own cluster.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFullRoot(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	SFatCache				sBuffer;
	uint32					uiFree;
	uint32					uiNow;
	uint32					i;

	FatBugSmallVolume(&cDrive, &cVolume);
	for (i = 0; i < cVolume.GetRootDirectorySectors(); i++)
	{
		sBuffer = cVolume.ReadSector(cVolume.GetRootSector() + i);
		AssertTrue(sBuffer.IsValid());
		memset(sBuffer.Get(), FAT_ATTR_ARCHIVE, 512);
		cVolume.DirtySector(sBuffer);
	}
	AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiFree));
	AssertInt(FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED, cVolume.CreateDirectory("\\NONE"));
	AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiNow));
	AssertInt(uiFree, uiNow);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// An empty file in the middle of a path was taken as the root directory, a
// label lost its eleventh character, and an error was named as the one after
// it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugNames(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[10];

	cDrive.Init((uint64)4300);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "ELEVENCHARS", 1, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("ELEVENCHARS", cVolume.GetLabel());

	FatBugFill(auiData, 10, 28);
	FatBugCreate(&cVolume, "\\File.bin", auiData, 10);
	FatBugCreate(&cVolume, "\\Empty.bin", NULL, 0);
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.GetFileEntry("\\Empty.bin\\File.bin", &sEntry));
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.CreateDirectory("\\Empty.bin\\Folder"));
	FatBugKill(&cDrive, &cVolume);

	AssertString("SUCCESS", FatCodeToString(FAT_SUCCESS));
	AssertString("UNKNOWN_ERROR", FatCodeToString(FAT_UNKNOWN_ERROR));
	AssertString("INSUFFICIENT_DISK_SPACE", FatCodeToString(FAT_INSUFFICIENT_DISK_SPACE));
	AssertString("SHORT_NAME_FOUND", FatCodeToString(FAT_SHORT_NAME_FOUND));
	AssertString("FILE_IS_READ_ONLY", FatCodeToString(FAT_FILE_IS_READ_ONLY));
	AssertString("BAD_FAT_CODE", FatCodeToString((EFatCode)(FAT_LAST_ERROR_ENUM + 1)));
}


//////////////////////////////////////////////////////////////////////////
//
// A volume with clusters of 64KB mounted, and nothing could be read from its files or written to them.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBug64KClusters(void)
{
#ifndef SIZE_16
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8*			puiData;
	uint8*			puiRead;
	lsize			uiBytesRead;
	uint32			uiSize;

	uiSize = 3 * 0x10000 + 1234;
	puiData = (uint8*)malloc(uiSize);
	puiRead = (uint8*)malloc(uiSize + 1);
	FatBugFill(puiData, uiSize, 5);
	FatBugVolume(&cDrive, &cVolume, 128);
	AssertInt(0x10000, cVolume.GetClusterSize());

	//In one piece, over a cluster's end, and at a cluster's last byte.
	FatBugCreate(&cVolume, "\\Big.bin", puiData, uiSize);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Big.bin", FAT_FILE_ACCESS_READ | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Read(puiRead, uiSize + 1, &uiBytesRead));
	AssertLSize(uiSize, uiBytesRead);
	AssertInt(0, memcmp(puiData, puiRead, uiSize));

	puiData[0xFFFF] ^= 0xFF;
	AssertInt(FAT_SUCCESS, cFile.Seek(0xFFFF, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Write(&puiData[0xFFFF], 1));
	memset(&puiData[0x1FF00], 0xAA, 0x300);
	AssertInt(FAT_SUCCESS, cFile.Seek(0x1FF00, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Write(&puiData[0x1FF00], 0x300));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Big.bin", FAT_FILE_ACCESS_READ));
	AssertInt(FAT_SUCCESS, cFile.Read(puiRead, uiSize, &uiBytesRead));
	AssertLSize(uiSize, uiBytesRead);
	AssertInt(0, memcmp(puiData, puiRead, uiSize));
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugKill(&cDrive, &cVolume);
	free(puiRead);
	free(puiData);
#endif // SIZE_16
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFat32Bugs(void)
{
	TypeConverterInit();
	BeginTests();

	TestFatBugReadEndsOnClusterBoundary();
	TestFatBugWriteEndsOnClusterBoundary();
	TestFatBugPartialSectorWrite();
	TestFatBugQueryEndErasesLastEntry();
	TestFatBugLongNameOverClusters();
	TestFatBugLongNamesInClustersOfSectors();
	TestFatBugShortNameOnly();
	TestFatBugLongNameComparedAsShort();
	TestFatBugFreeClusterCount();
	TestFatBugChecksumTwins();
	TestFatBugTruncateOnClusterBoundary();
	TestFatBugReadPastEndOfFullCluster();
	TestFatBugLongNameKeptForNextEntry();
	TestFatBugAppendToFullCluster();
	TestFatBugBigDirectory();
	TestFatLongNameLengths();
	TestFatDirectoryEntryTimes();
	TestFatEncodeDateTime();
	TestFatMountSectorSizePowerOfTwo();
	TestFatBugLongNameSequence();
	TestFatPathLengths();
	TestFatPathWithoutBackslash();
	TestFatLongestNameKept();
	TestFatBug64KClusters();

	TestStatistics();
	TypeConverterKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A FAT32 volume that says its FATs aren't kept the same says which one is.  The first was taken to be it, so files
// were read through a FAT that was out of date.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFatInUse(void)
{
	CFatTestDrive			cDrive;
	CFatVolume				cVolume;
	uint8					auiData[3000];
	uint8					auiSector[512];
	uint32					uiFat;
	uint32					uiFatSize;
	uint32					uiSector;

	FatBugFill(auiData, 3000, 21);
	FatBugVolume(&cDrive, &cVolume, 1);
	FatBugCreate(&cVolume, "\\First.bin", auiData, 3000);
	uiFat = cVolume.GetNoOfReservedSectors();
	uiFatSize = cVolume.GetFatSize();
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	//The first FAT is spoilt, all but the entries the volume is known by, and the second named.
	memset(auiSector, 0, 512);
	for (uiSector = 1; uiSector < 4; uiSector++)
	{
		AssertTrue(cDrive.Write(uiFat + uiSector, auiSector));
	}
	AssertTrue(cDrive.Read(uiFat, auiSector));
	memset(&auiSector[16], 0, 512 - 16);
	AssertTrue(cDrive.Write(uiFat, auiSector));
	AssertTrue(cDrive.Read(0, auiSector));
	((SFatBIOSParameterBlock*)auiSector)->uFatEx.sFat32.uiExtendedFlags = FAT32_ONE_FAT_WRITTEN | 1;
	AssertTrue(cDrive.Write(0, auiSector));

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt(uiFat + uiFatSize, cVolume.GetNoOfReservedSectors());
	FatBugCheckFile(&cVolume, "\\First.bin", auiData, 3000);
	FatBugCreate(&cVolume, "\\Second.bin", auiData, 3000);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertTrue(cDrive.Read(uiFat, auiSector));
	AssertInt(0, auiSector[16]);
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	FatBugCheckFile(&cVolume, "\\Second.bin", auiData, 3000);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	//One it doesn't have is taken as the first.
	AssertTrue(cDrive.Read(0, auiSector));
	((SFatBIOSParameterBlock*)auiSector)->uFatEx.sFat32.uiExtendedFlags = FAT32_ONE_FAT_WRITTEN | 2;
	AssertTrue(cDrive.Write(0, auiSector));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt(uiFat, cVolume.GetNoOfReservedSectors());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A name with an accented letter was refused.  Its characters are Latin-1: a letter's case makes no difference, the
// long name on the volume is Unicode, and the short name made for it has '_' for each.  What Latin-1 has as control
// characters, 0x80 to 0x9F, is refused still, and so is any of them in a volume's label.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLatin1Names(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	CFatFile			cFile;
	SFatDirectoryEntry	sEntry;
	uint8				auiData[20];
	uint8				auiSector[512];
	uint32				uiSize;
	uint32				uiCount;

	cDrive.Init((uint64)4300);
	AssertInt(FAT_INVALID_VOLUME_LABEL, FatFormat(FAT_FS_TYPE_FAT16, "CAF\xC9", 1, &cDrive));
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Names", 1, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	FatBugFill(auiData, 20, 3);

	//Found and listed as it was made, and by the other case.
	FatBugCreate(&cVolume, "\\Caf\xE9.txt", auiData, 11);
	FatBugCheckFile(&cVolume, "\\Caf\xE9.txt", auiData, 11);
	FatBugCheckFile(&cVolume, "\\CAF\xC9.TXT", auiData, 11);
	AssertTrue(FatBugListed(&cVolume, "\\", "Caf\xE9.txt", &uiSize, &uiCount));
	AssertInt((uint32)11, uiSize);

	//Its short name, and the Unicode of its long name in the entry before that one.
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Caf\xE9.txt", &sEntry));
	AssertMemory("CAF_~0  TXT", sEntry.sRaw.uEntry.sFatRawCommon.szShortName, 11);
	AssertInt(FAT_SUCCESS, cVolume.Flush());
	AssertTrue(cDrive.Read(cVolume.GetRootSector(), auiSector));
	AssertMemory("C\0a\0f\0\xE9\0.\0", ((SFatRawDirectoryEntry*)auiSector)[1].uEntry.sFatRawLongFileName.auiChars1, 10);

	//The short name made for it isn't a name it is found by, nor is it another file's.
	FatBugCreate(&cVolume, "\\CAF_.TXT", auiData, 12);
	FatBugCheckFile(&cVolume, "\\CAF_.TXT", auiData, 12);
	FatBugCheckFile(&cVolume, "\\Caf\xE9.txt", auiData, 11);
	FatBugCreate(&cVolume, "\\\xC9T\xC9", auiData, 13);
	FatBugCheckFile(&cVolume, "\\\xE9t\xE9", auiData, 13);

	//0xE5 first in a short name marks a deleted entry.
	FatBugCreate(&cVolume, "\\\xE5ngstr\xF6m", auiData, 14);
	FatBugCheckFile(&cVolume, "\\\xC5NGSTR\xD6M", auiData, 14);

	//Neither 0xD7 and 0xF7, times and divided by, nor 0xDF and 0xFF are the two cases of a letter.
	FatBugCreate(&cVolume, "\\\xD7", auiData, 15);
	FatBugCreate(&cVolume, "\\\xF7", auiData, 16);
	FatBugCreate(&cVolume, "\\\xDF", auiData, 17);
	FatBugCreate(&cVolume, "\\\xFF", auiData, 18);
	FatBugCheckFile(&cVolume, "\\\xD7", auiData, 15);
	FatBugCheckFile(&cVolume, "\\\xF7", auiData, 16);
	FatBugCheckFile(&cVolume, "\\\xDF", auiData, 17);
	FatBugCheckFile(&cVolume, "\\\xFF", auiData, 18);

	//A folder, a rename and a delete.  A long name with letters in each of its entries.
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\\xC0 faire"));
	AssertInt(FAT_FILENAME_ALREADY_EXISTS, cVolume.CreateDirectory("\\\xE0 FAIRE"));
	FatBugCreate(&cVolume, "\\\xE0 Faire\\R\xE9sum\xE9 of the na\xEFve \xFC" "ber-gar\xE7on.document", auiData, 19);
	FatBugCheckFile(&cVolume, "\\\xC0 faire\\R\xC9SUM\xC9 of the na\xEFve \xFC" "ber-gar\xE7on.document", auiData, 19);
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\\xC9t\xE9", "\\No\xEBl.txt"));
	FatBugCheckFile(&cVolume, "\\NO\xCBL.TXT", auiData, 13);
	AssertFalse(FatBugListed(&cVolume, "\\", "\xC9T\xC9", &uiSize, &uiCount));
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\No\xCBl.txt"));
	AssertFalse(FatBugListed(&cVolume, "\\", "No\xEBl.txt", &uiSize, &uiCount));

	cFile.Init(&cVolume);
	AssertInt(FAT_INVALID_FILENAME, cFile.Open("\\a\x80.txt", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	cFile.Close();
	cFile.Init(&cVolume);
	AssertInt(FAT_INVALID_FILENAME, cFile.Open("\\a\x9F.txt", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	cFile.Close();
	FatBugCreate(&cVolume, "\\a\xA0.txt", auiData, 10);

	//Read from the drive again, not from the cache.
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	FatBugCheckFile(&cVolume, "\\CAF\xC9.TXT", auiData, 11);
	FatBugCheckFile(&cVolume, "\\a\xA0.txt", auiData, 10);
	FatBugKill(&cDrive, &cVolume);
}


//A test drive for a volume that isn't at the drive's start and for sectors that can't be read: muiOffset is added to
//every sector's number, muiBadSector can't be read, and erasing leaves the sectors as they are, as an SD card's may.
class CFatBugOffsetDrive : public CFatTestDrive
{
public:
	uint64	muiOffset;
	uint64	muiBadSector;

	bool	Read(uint64 uiSector, void* pvData) override
	{
		return Read(uiSector, 1, pvData);
	}

	bool	Read(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		uiSector += muiOffset;
		return !((muiBadSector >= uiSector) && (muiBadSector < uiSector + uiNumSectors)) && CFatTestDrive::Read(uiSector, uiNumSectors, pvData);
	}

	bool	Write(uint64 uiSector, void* pvData) override
	{
		return Write(uiSector, 1, pvData);
	}

	bool	Write(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		return CFatTestDrive::Write(uiSector + muiOffset, uiNumSectors, pvData);
	}

	bool	Erase(uint64 uiStartSector, uint64 uiStopSectorInclusive) override
	{
		return true;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// RemoveDirectory took a name whose first character has a low byte of 0 as
// the end of the directory: a folder with files in it was removed.  A name
// cut short by such a character was taken for the part before it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugWideNames(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	SFatDirectoryEntry		sEntry;
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psEntries;
	uint8					auiData[20];
	uint32					uiSize;
	uint32					uiCount;

	FatBugFill(auiData, 20, 30);
	FatBugSmallVolume(&cDrive, &cVolume);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dir"));
	FatBugCreate(&cVolume, "\\Dir\\Long.name", auiData, 20);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Dir", &sEntry));

	//The long name's entry is the third, after "." and "..".
	sBuffer = cVolume.ReadSector(cVolume.CalculateFirstSectorOfCluster(cVolume.GetEntryCluster(&sEntry.sRaw)));
	AssertTrue(sBuffer.IsValid());
	psEntries = (SFatRawDirectoryEntry*)sBuffer.Get();
	psEntries[2].uEntry.sFatRawLongFileName.auiChars1[0] = 0x00;
	psEntries[2].uEntry.sFatRawLongFileName.auiChars1[1] = 0x4E;
	cVolume.DirtySector(sBuffer);

	AssertTrue(FatBugListed(&cVolume, "\\Dir", "_ong.name", &uiSize, &uiCount));
	AssertInt((uint32)1, uiCount);
	FatBugCheckFile(&cVolume, "\\Dir\\_ong.name", auiData, 20);
	AssertInt(FAT_DIRECTORY_NOT_EMPTY, cVolume.RemoveDirectory("\\Dir"));

	sBuffer = cVolume.ReadSector(cVolume.CalculateFirstSectorOfCluster(cVolume.GetEntryCluster(&sEntry.sRaw)));
	AssertTrue(sBuffer.IsValid());
	psEntries = (SFatRawDirectoryEntry*)sBuffer.Get();
	psEntries[2].uEntry.sFatRawLongFileName.auiChars1[0] = 'L';
	psEntries[2].uEntry.sFatRawLongFileName.auiChars1[1] = 0;
	psEntries[2].uEntry.sFatRawLongFileName.auiChars1[2] = 0;
	psEntries[2].uEntry.sFatRawLongFileName.auiChars1[3] = 1;
	cVolume.DirtySector(sBuffer);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Dir\\L", &sEntry));
	AssertString("", (char*)sEntry.szName);
	FatBugCheckFile(&cVolume, "\\Dir\\L_ng.name", auiData, 20);
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Dir\\l_NG.name"));
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\Dir"));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Renaming the root wrote over the drive's sector 0.  A path that ends in a
// backslash names the "." entry of the directory: removing or renaming by it
// changed that entry, and freed the directory's clusters with it still there.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugRenameRoot(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	uint8					auiBefore[512];
	uint8					auiAfter[512];
	uint8					auiData[20];

	FatBugFill(auiData, 20, 31);
	FatBugSmallVolume(&cDrive, &cVolume);
	AssertTrue(cDrive.Read(0, auiBefore));
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\A"));
	AssertInt(FAT_INVALID_PATH, cVolume.Rename("\\", "A\\B"));
	AssertInt(FAT_INVALID_PATH, cVolume.Rename("\\", "\\A\\B"));
	AssertInt(FAT_INVALID_PATH, cVolume.Rename("\\\\", "A\\B"));

	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\A\\Sub"));
	AssertInt(FAT_INVALID_PATH, cVolume.Rename("\\A\\Sub\\", "\\Other"));
	AssertInt(FAT_INVALID_PATH, cVolume.RemoveDirectory("\\A\\Sub\\"));
	AssertInt(FAT_NOT_A_FILE, cVolume.Delete("\\A\\Sub\\"));
	FatBugCreate(&cVolume, "\\A\\Sub\\File.bin", auiData, 20);
	AssertInt(FAT_SUCCESS, cVolume.Flush());
	AssertTrue(cDrive.Read(0, auiAfter));
	AssertMemory(auiBefore, auiAfter, 512);

	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	FatBugCheckFile(&cVolume, "\\A\\Sub\\File.bin", auiData, 20);
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\A\\Sub\\File.bin"));
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\A\\Sub"));
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\A"));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A part of a path with nothing in it was the first entry with no long name:
// deleting two backslashes deleted the root's first file.  Backslashes together
// are one, and a path that ends in one is the directory.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugEmptyPathParts(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	SFatDirectoryEntry		sEntry;
	uint8					auiData[20];
	uint32					uiSize;
	uint32					uiCount;

	FatBugFill(auiData, 20, 32);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\BOOT.EXE", auiData, 20);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\GAMES"));
	FatBugCreate(&cVolume, "\\GAMES\\MOD.BIN", auiData, 19);

	AssertInt(FAT_NOT_A_FILE, cVolume.Delete("\\\\"));
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.RemoveDirectory("\\\\"));
	cFile.Init(&cVolume);
	AssertInt(FAT_NOT_A_FILE, cFile.Open("\\\\", FAT_FILE_ACCESS_OVERWRITE));
	cFile.Close();
	FatBugCheckFile(&cVolume, "\\\\BOOT.EXE", auiData, 20);
	FatBugCheckFile(&cVolume, "\\\\GAMES\\\\\\MOD.BIN", auiData, 19);

	//Found, so not made again beside the one there.
	FatBugCreate(&cVolume, "\\\\BOOT.EXE", auiData, 20);
	AssertTrue(FatBugListed(&cVolume, "\\", "BOOT.EXE", &uiSize, &uiCount));
	AssertInt((uint32)2, uiCount);
	AssertTrue(FatBugListed(&cVolume, "\\GAMES\\", "MOD.BIN", &uiSize, &uiCount));
	AssertInt((uint32)1, uiCount);
	AssertInt((uint32)19, uiSize);

	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.GetFileEntry("\\BOOT.EXE\\", &sEntry));
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.Delete("\\BOOT.EXE\\"));
	FatBugCheckFile(&cVolume, "\\BOOT.EXE", auiData, 20);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A file opened to append with a CFatFile used before had its position's
// cluster worked out from where that file was left: the bytes went over the
// new file's middle.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugAppendAfterAnotherFile(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	uint8					auiData[3004];
	uint8					auiRead[3000];
	lsize					uiBytesRead;

	FatBugFill(auiData, 3004, 33);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\First.bin", auiData, 3000);
	FatBugCreate(&cVolume, "\\Second.bin", auiData, 3000);

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\First.bin", FAT_FILE_ACCESS_READ));
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 2000, &uiBytesRead));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cFile.Open("\\Second.bin", FAT_FILE_ACCESS_APPEND));
	AssertInt((uint32)3000, cFile.Tell());
	AssertInt(FAT_SUCCESS, cFile.Write(&auiData[3000], 4));
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, "\\First.bin", auiData, 3000);
	FatBugCheckFile(&cVolume, "\\Second.bin", auiData, 3004);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// The cluster a file moved off was emptied though the drive refused it: its
// bytes were lost, and Close said the file was written.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugRefusedCluster(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	uint8					auiData[1024];
	uint8					auiRead[512];
	lsize					uiBytesRead;

	FatBugFill(auiData, 1024, 34);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\Kept.bin", auiData, 1024);

	//Nothing is changed but the first cluster, which the read of the second has written.
	FatBugFill(auiData, 512, 35);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Kept.bin", FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 512));
	cDrive.mbFailWrites = true;
	AssertInt(FAT_CANNOT_READ_MEDIA, cFile.Read(auiRead, 512, &uiBytesRead));
	AssertInt(FAT_CANNOT_WRITE_MEDIA, cFile.Write(&auiData[512], 512));
	AssertInt(FAT_CANNOT_WRITE_MEDIA, cFile.Flush());
	cDrive.mbFailWrites = false;
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 512, &uiBytesRead));
	AssertMemory(&auiData[512], auiRead, 512);
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, "\\Kept.bin", auiData, 1024);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A directory's new sectors were erased and taken to be zeros, but an SD card's
// erase needn't leave zeros: what was there before was listed as entries.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugEraseLeavesBytes(void)
{
	CFatBugOffsetDrive		cDrive;
	CFatVolume				cVolume;
	SFatDirectoryEntry		sEntry;
	char					szPath[20];
	uint8					auiOld[512];
	uint32					uiSize;
	uint32					uiCount;
	uint32					i;

	cDrive.muiOffset = 0;
	cDrive.muiBadSector = 0xFFFFFFFF;
	cDrive.Init((uint64)4300 * 2);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Old", 2, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	memset(auiOld, 'A', 512);
	for (i = 0; i < 128; i++)
	{
		AssertTrue(cDrive.Write(cVolume.GetFirstDataSector() + i, auiOld));
	}

	//A cluster has 32 entries, a sector 16: the directory's first cluster, then one added to it.
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\DIR"));
	AssertFalse(FatBugListed(&cVolume, "\\DIR", "x", &uiSize, &uiCount));
	AssertInt((uint32)0, uiCount);
	strcpy(szPath, "\\DIR\\FILE00");
	for (i = 0; i < 40; i++)
	{
		szPath[9] = (char)('0' + i / 10);
		szPath[10] = (char)('0' + i % 10);
		FatBugCreate(&cVolume, szPath, auiOld, 0);
		AssertFalse(FatBugListed(&cVolume, "\\DIR", "x", &uiSize, &uiCount));
		AssertInt(i + 1, uiCount);
	}
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\DIR\\AAAAAAAA.AAA", &sEntry));
	AssertString("", (char*)sEntry.szName);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertTrue(FatBugListed(&cVolume, "\\DIR", "FILE39", &uiSize, &uiCount));
	AssertInt((uint32)40, uiCount);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Unmounting after a mount that couldn't read the root directory, or the
// information sector, wrote into sector 1 of the drive, outside the volume.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugUnmountAfterFailedMount(void)
{
	CFatBugOffsetDrive		cDrive;
	CFatVolume				cVolume;
	SFatPartitionEntry*		psPartition;
	uint8					auiSector[512];
	uint8					auiOutside[512];
	uint32					uiRootSector;

	cDrive.muiOffset = 2048;
	cDrive.muiBadSector = 0xFFFFFFFF;
	cDrive.Init((uint64)65600 + 4096 + 2048);
	cDrive.SetMaxSectorForTesting(65600 + 4096);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT32, "Late", 1, &cDrive));
	cDrive.SetMaxSectorForTesting(65600 + 4096 + 2048);

	cDrive.muiOffset = 0;
	memset(auiSector, 0, 512);
	psPartition = (SFatPartitionEntry*)&auiSector[446];
	psPartition->uiPartitionType = 0x0C;
	psPartition->uiLBAFirstSector = 2048;
	psPartition->uiTotalSectors = 65600 + 4096;
	auiSector[510] = 0x55;
	auiSector[511] = 0xAA;
	AssertTrue(cDrive.Write(0, auiSector));
	memset(auiOutside, 0x11, 512);
	AssertTrue(cDrive.Write(1, auiOutside));

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	uiRootSector = cVolume.CalculateFirstSectorOfCluster(cVolume.GetRootCluster());
	AssertInt((uint32)2049, cVolume.GetFileSystemInfoSector());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	cDrive.muiBadSector = uiRootSector;
	AssertInt(FAT_CANNOT_READ_MEDIA, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertTrue(cDrive.Read(1, auiSector));
	AssertMemory(auiOutside, auiSector, 512);

	cDrive.muiBadSector = 2049;
	AssertInt(FAT_CANNOT_READ_MEDIA, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertTrue(cDrive.Read(1, auiSector));
	AssertMemory(auiOutside, auiSector, 512);

	cDrive.muiBadSector = 0xFFFFFFFF;
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Freeing a damaged chain that leads past the volume's last cluster wrote where
// that cluster's entry would be: in a directory or a file.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFreePastLastCluster(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	SFatDirectoryEntry		sEntry;
	uint8					auiData[512];
	uint8					auiSector[512];
	uint32					uiSector;

	memset(auiData, 0x22, 512);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\Chain.bin", auiData, 512);
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Chain.bin", &sEntry));

	//FAT16's mark for a bad cluster, whose entry would be in the FAT's 256th sector.
	uiSector = cVolume.GetNoOfReservedSectors() + 255;
	AssertTrue(cVolume.GetFatSize() < 128);
	AssertTrue(cDrive.Write(uiSector, auiData));
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(cVolume.GetEntryCluster(&sEntry.sRaw), 0xFFF7));
	AssertInt(FAT_INVALID_CLUSTER, cVolume.Delete("\\Chain.bin"));
	AssertInt(FAT_INVALID_CLUSTER, cVolume.FreeChain(cVolume.GetNumClusters() + 2));
	AssertInt(FAT_SUCCESS, cVolume.Flush());
	AssertTrue(cDrive.Read(uiSector, auiSector));
	AssertMemory(auiData, auiSector, 512);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// The top four bits of a FAT32 entry, which aren't the cluster's, were cleared
// when the cluster was taken and when its entry was set.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFat32TopBits(void)
{
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	SFatCache		sBuffer;
	uint32			uiCluster;
	uint32			uiNew;

	FatBugVolume(&cDrive, &cVolume, 1);
	uiCluster = cVolume.GetNextFreeCluster();
	AssertTrue((uiCluster > 2) && (uiCluster < 120));
	sBuffer = cVolume.ReadSector(cVolume.GetNoOfReservedSectors());
	((uint32*)sBuffer.Get())[uiCluster] = 0xA0000000;
	cVolume.DirtySector(sBuffer);

	AssertInt(FAT_SUCCESS, cVolume.AllocateClusters(1, 0, &uiNew, cVolume.GetEndOfClusterMarker()));
	AssertInt(uiCluster, uiNew);
	sBuffer = cVolume.ReadSector(cVolume.GetNoOfReservedSectors());
	AssertIntHex(0xAFFFFFFF, ((uint32*)sBuffer.Get())[uiCluster]);
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(uiCluster, 0x50001234));
	sBuffer = cVolume.ReadSector(cVolume.GetNoOfReservedSectors());
	AssertIntHex(0xA0001234, ((uint32*)sBuffer.Get())[uiCluster]);
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(uiCluster, cVolume.GetEndOfClusterMarker()));
	AssertInt(FAT_SUCCESS, cVolume.FreeChain(uiCluster));
	sBuffer = cVolume.ReadSector(cVolume.GetNoOfReservedSectors());
	AssertIntHex(0xA0000000, ((uint32*)sBuffer.Get())[uiCluster]);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A write that would make a file more than 4 GB added no clusters, as its end
// went round to 0, and wrote past the end of the file's chain.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugWritePast4GB(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	uint8					auiData[512];

	FatBugFill(auiData, 512, 36);
	FatBugSmallVolume(&cDrive, &cVolume);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Big.bin", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, 512));
	AssertInt(FAT_INVALID_PARAMETERS, cFile.Write(auiData, (lsize)MAX_UINT32 - 511));
	AssertInt(FAT_INSUFFICIENT_DISK_SPACE, cFile.AllocateClusters(MAX_UINT32));
	AssertInt((uint32)512, cFile.Tell());
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugCheckFile(&cVolume, "\\Big.bin", auiData, 512);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes a sector 0 to pcDrive whose four partitions of 100 sectors have
// nothing in them but the uiPartition'th, a FAT16 volume.  Sector 0's bytes 11
// and 12, a boot sector's sector size, are uiBootCode.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugPartitionedDrive(CFatBugOffsetDrive* pcDrive, int uiPartition, uint16 uiBootCode)
{
	SFatPartitionEntry*		psPartitions;
	uint8					auiSector[512];
	int						i;

	pcDrive->muiOffset = 1000;
	pcDrive->muiBadSector = 0xFFFFFFFF;
	pcDrive->Init((uint64)1000 + 4300);
	pcDrive->SetMaxSectorForTesting(4300);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Parted", 1, pcDrive));
	pcDrive->SetMaxSectorForTesting(1000 + 4300);

	pcDrive->muiOffset = 0;
	memset(auiSector, 0, 512);
	auiSector[11] = (uint8)uiBootCode;
	auiSector[12] = (uint8)(uiBootCode >> 8);
	auiSector[13] = 1;
	psPartitions = (SFatPartitionEntry*)&auiSector[FAT_PARTITION_TABLE_OFFSET];
	for (i = 0; i < 4; i++)
	{
		psPartitions[i].uiLBAFirstSector = (uint32)(i + 1) * 100;
		psPartitions[i].uiTotalSectors = 100;
	}
	if (uiPartition < 4)
	{
		psPartitions[uiPartition].uiLBAFirstSector = 1000;
		psPartitions[uiPartition].uiTotalSectors = 4299;
	}
	auiSector[510] = 0x55;
	auiSector[511] = 0xAA;
	AssertTrue(pcDrive->Write(0, auiSector));
}


//////////////////////////////////////////////////////////////////////////
//
// A volume in a drive's fourth partition couldn't be mounted: the first three
// had taken the cached partition table's place.  Boot code in the partition
// table's sector was taken for a sector size that isn't supported.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugPartitions(void)
{
	CFatBugOffsetDrive		cDrive;
	CFatVolume				cVolume;
	int						i;

	for (i = 0; i < 4; i++)
	{
		FatBugPartitionedDrive(&cDrive, i, (i & 1) ? 0x8E00 : 0x1000);
		AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
		AssertString("PARTED", cVolume.GetLabel());
		AssertInt((uint32)1001, cVolume.GetNoOfReservedSectors());
		FatBugKill(&cDrive, &cVolume);
	}

	//No partition is a volume: the drive's own sector size is what is wrong only if it is one.
	FatBugPartitionedDrive(&cDrive, 4, 0x8E00);
	AssertInt(FAT_INVALID_FAT_VOLUME, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);
	FatBugPartitionedDrive(&cDrive, 4, 0x1000);
	AssertInt(FAT_SECTOR_SIZE_NOT_SUPPORTED, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A partition that couldn't be read stopped those after it being tried.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugUnreadPartition(void)
{
	CFatBugOffsetDrive		cDrive;
	CFatVolume				cVolume;

	//The first partition's boot sector, and no other's.
	FatBugPartitionedDrive(&cDrive, 2, 0x1000);
	cDrive.muiBadSector = 100;
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("PARTED", cVolume.GetLabel());
	FatBugKill(&cDrive, &cVolume);

	//The volume's own FAT can't be read: none can be mounted, and that is why.
	FatBugPartitionedDrive(&cDrive, 3, 0x8E00);
	cDrive.muiBadSector = 1001;
	AssertInt(FAT_CANNOT_READ_MEDIA, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);

	FatBugPartitionedDrive(&cDrive, 0, 0x8E00);
	cDrive.muiBadSector = 0;
	AssertInt(FAT_CANNOT_READ_MEDIA, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A partition whose end passes 2^32 sectors was taken to be on the drive.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugPartitionPastEnd(void)
{
	CFatBugOffsetDrive		cDrive;
	CFatVolume				cVolume;
	SFatPartitionEntry*		psPartitions;
	uint8					auiSector[512];

	FatBugPartitionedDrive(&cDrive, 2, 0x8E00);
	AssertTrue(cDrive.Read(0, auiSector));
	psPartitions = (SFatPartitionEntry*)&auiSector[FAT_PARTITION_TABLE_OFFSET];
	//1000 and this come to 2^32 + 8.
	psPartitions[2].uiTotalSectors = (uint32)0 - 992;
	AssertTrue(cDrive.Write(0, auiSector));
	AssertInt(FAT_INVALID_FAT_VOLUME, cVolume.Mount(&cDrive));
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A volume that said its sectors were smaller than 512 bytes was mounted, and
// reading a directory went past the end of a sector smaller than an entry.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugSmallSectors(void)
{
	CFatTestDrive				cDrive;
	CFatVolume					cVolume;
	SFatBIOSParameterBlock*		psBPB;
	uint8						auiSector[512];
	uint16						uiBytes;

	//All else about the volume is right for its sector size: the FAT is big enough, and its clusters are FAT16's.
	for (uiBytes = 1; uiBytes < 512; uiBytes *= 2)
	{
		cDrive.Init((uint64)30000);
		AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Small", 1, &cDrive));
		AssertTrue(cDrive.Read(0, auiSector));
		psBPB = (SFatBIOSParameterBlock*)auiSector;
		psBPB->uiBytsPerSector = uiBytes;
		psBPB->uiNumFileAllocationTables = 1;
		psBPB->uiRootEntryCount = 16;
		psBPB->uiTotalSectorsFat16 = 30000;
		psBPB->uiFATSzFat16 = 20001;
		AssertTrue(cDrive.Write(0, auiSector));
		AssertInt(FAT_SECTOR_SIZE_NOT_SUPPORTED, cVolume.Mount(&cDrive));
		FatBugKill(&cDrive, &cVolume);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A path of more than 32 directories couldn't be followed, and left the last
// one's sector locked: a query kept each directory's on the way.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugDeepPath(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	char					szPath[100];
	uint8					auiData[20];
	size					i;

	FatBugFill(auiData, 20, 37);
	FatBugSmallVolume(&cDrive, &cVolume);
	for (i = 0; i < 40; i++)
	{
		strcpy(&szPath[i * 2], "\\D");
		AssertInt(FAT_SUCCESS, cVolume.CreateDirectory(szPath));
	}
	strcpy(&szPath[i * 2], "\\F.BIN");
	FatBugCreate(&cVolume, szPath, auiData, 20);
	FatBugCheckFile(&cVolume, szPath, auiData, 20);
	AssertInt((uint16)0, cVolume.GetSectorCache()->GetLockedCachedSectors());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// The number of a short name of fewer than six characters was put after the
// ones tried before it, SONG~0~2, and every other number was left out.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugShortNameNumbers(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	SFatDirectoryEntry		sEntry;
	char					szPath[32];
	char					szShortName[16];
	int						i;

	FatBugSmallVolume(&cDrive, &cVolume);
	for (i = 0; i < 12; i++)
	{
		sprintf(szPath, "\\song.mod%c", 'a' + i);
		FatBugCreate(&cVolume, szPath, NULL, 0);
		AssertInt(FAT_SUCCESS, cVolume.GetFileEntry(szPath, &sEntry));
		sprintf(szShortName, "SONG~%d.MOD", i);
		AssertString(szShortName, (char*)sEntry.szName);

		sprintf(szPath, "\\Long name %c.txt", 'a' + i);
		FatBugCreate(&cVolume, szPath, NULL, 0);
		AssertInt(FAT_SUCCESS, cVolume.GetFileEntry(szPath, &sEntry));
		sprintf(szShortName, (i < 10) ? "LONGNA~%d.TXT" : "LONGN~%d.TXT", i);
		AssertString(szShortName, (char*)sEntry.szName);
	}
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// The root directory's entry uiEntry, of a FAT16 volume, in the sector cache:
// changed with DirtySector(*psBuffer).
//
//////////////////////////////////////////////////////////////////////////
static SFatRawDirectoryEntry* FatBugRootEntry(CFatVolume* pcVolume, uint16 uiEntry, SFatCache* psBuffer)
{
	*psBuffer = pcVolume->ReadSector(pcVolume->GetRootSector() + uiEntry / 16);
	AssertTrue(psBuffer->IsValid());
	return &((SFatRawDirectoryEntry*)psBuffer->Get())[uiEntry % 16];
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the root directory's entry uiEntry szShortName's (11 characters).
//
//////////////////////////////////////////////////////////////////////////
static void FatBugSetRootEntry(CFatVolume* pcVolume, uint16 uiEntry, const char* szShortName, uint8 uiAttributes)
{
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psEntry;

	psEntry = FatBugRootEntry(pcVolume, uiEntry, &sBuffer);
	memcpy(psEntry->uEntry.sFatRawCommon.szShortName, szShortName, 11);
	psEntry->uEntry.sFatRawCommon.uiAttributes = uiAttributes;
	pcVolume->DirtySector(sBuffer);
}


//////////////////////////////////////////////////////////////////////////
//
// Printing a FAT16 volume's root directory stopped after a cluster's sectors
// of it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugPrintFat16Root(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CChars					sz;
	char					szPath[16];
	int						i;

	FatBugSmallVolume(&cDrive, &cVolume);
	for (i = 0; i < 40; i++)
	{
		sprintf(szPath, "\\FILE%d", i);
		FatBugCreate(&cVolume, szPath, NULL, 0);
	}
	sz.Init();
	AssertInt(FAT_SUCCESS, PrintRootDirectoryEntries(&sz, &cVolume, false));
	AssertInt(41, (int)sz.Occurrences("Short name: "));		//The label's too.
	AssertNotNull(strstr(sz.Text(), "Short name: FILE39"));

	//The last of its entries.
	FatBugSetRootEntry(&cVolume, 511, "LAST       ", FAT_ATTR_ARCHIVE);
	sz.Kill();
	sz.Init();
	AssertInt(FAT_SUCCESS, PrintRootDirectoryEntries(&sz, &cVolume, false));
	AssertInt(42, (int)sz.Occurrences("Short name: "));
	AssertNotNull(strstr(sz.Text(), "Short name: LAST"));
	sz.Kill();
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// Fills the root directory's one cluster with entries whose names start with cFirst, points the cluster's FAT entry
// at itself, and mounts the volume again.  A walk of the root goes round until it has seen all a directory can have.
//
//////////////////////////////////////////////////////////////////////////
static void FatBugLoopedRoot(char cFirst, uint32 uiExpectedCount)
{
	CFatTestDrive			cDrive;
	CFatVolume				cVolume;
	char					szShortName[16];
	uint32					uiSize;
	uint32					uiCount;
	uint16					i;

	FatBugVolume(&cDrive, &cVolume, 2);
	for (i = 0; i < 32; i++)
	{
		sprintf(szShortName, "%cFILE%03d   ", cFirst, (int)i);
		FatBugSetRootEntry(&cVolume, i, szShortName, FAT_ATTR_ARCHIVE);
	}
	AssertInt(FAT_SUCCESS, cVolume.SetClusterEntry(cVolume.GetRootCluster(), cVolume.GetRootCluster()));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("BUGS", cVolume.GetLabel());		//The boot sector's.
	AssertFalse(FatBugListed(&cVolume, "\\", "MISSING", &uiSize, &uiCount));
	AssertInt(uiExpectedCount, uiCount);
	AssertInt((uint16)0, cVolume.GetSectorCache()->GetLockedCachedSectors());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A root directory whose chain of clusters goes round, and has no entry
// that ends it, was walked for ever: by Mount, looking for the label.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLoopedRoot(void)
{
	FatBugLoopedRoot('\xE5', 0);
	FatBugLoopedRoot('A', 65536);
}


//////////////////////////////////////////////////////////////////////////
//
// A label made after the root directory's first file wasn't found, and the
// boot sector's was given.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugLaterLabel(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	char					szPath[16];
	int						i;

	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugSetRootEntry(&cVolume, 0, "\xE5MALL      ", FAT_ATTR_VOLUME_ID);
	for (i = 0; i < 20; i++)
	{
		sprintf(szPath, "\\File%d", i);
		FatBugCreate(&cVolume, szPath, NULL, 0);
	}
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("SMALL", cVolume.GetLabel());		//The boot sector's.

	//Each file has a long name's entry and its own, from the first, which was deleted.
	FatBugSetRootEntry(&cVolume, 40, "LATER      ", FAT_ATTR_VOLUME_ID);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("LATER", cVolume.GetLabel());
	AssertInt((uint16)0, cVolume.GetSectorCache()->GetLockedCachedSectors());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A directory's end that had an attribute the listing leaves out wasn't the
// end: what was after it was listed.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugEndWithAttributes(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	SFatDirectoryEntry		sEntry;
	uint8					auiAttributes[3] = { FAT_ATTR_VOLUME_ID, FAT_ATTR_HIDDEN, FAT_ATTR_SYSTEM };
	uint32					uiSize;
	uint32					uiCount;
	int						i;

	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\A.TXT", NULL, 0);
	FatBugCreate(&cVolume, "\\B.TXT", NULL, 0);
	FatBugSetRootEntry(&cVolume, 4, "C       TXT", FAT_ATTR_ARCHIVE);		//The label is entry 0.
	for (i = 0; i < 3; i++)
	{
		FatBugSetRootEntry(&cVolume, 3, "\0          ", auiAttributes[i]);
		AssertFalse(FatBugListed(&cVolume, "\\", "C.TXT", &uiSize, &uiCount));
		AssertInt((uint32)2, uiCount);
		AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\C.TXT", &sEntry));
		AssertString("", (char*)sEntry.szName);
	}
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A file another computer had said is in lower case was still after it was
// given a name in capitals.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugRenameLowerCase(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	SFatCache				sBuffer;
	uint8					auiData[20];
	uint32					uiSize;
	uint32					uiCount;

	FatBugFill(auiData, 20, 38);
	FatBugSmallVolume(&cDrive, &cVolume);
	FatBugCreate(&cVolume, "\\README.TXT", auiData, 20);
	FatBugRootEntry(&cVolume, 1, &sBuffer)->uEntry.sFatRawCommon.uiReserved = FAT_LOWERCASE_BASENAME | FAT_LOWERCASE_EXTENSION;
	cVolume.DirtySector(sBuffer);
	AssertTrue(FatBugListed(&cVolume, "\\", "readme.txt", &uiSize, &uiCount));

	AssertInt(FAT_SUCCESS, cVolume.Rename("\\readme.txt", "\\NEW.TXT"));
	AssertTrue(FatBugListed(&cVolume, "\\", "NEW.TXT", &uiSize, &uiCount));
	AssertInt((uint32)20, uiSize);
	AssertInt((uint32)1, uiCount);
	FatBugCheckFile(&cVolume, "\\NEW.TXT", auiData, 20);
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A seek that couldn't read the FAT left the file at its old position in its
// first cluster.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFailedSeek(void)
{
	CFatBugFailingDrive		cDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	uint8					auiData[512];
	uint8					auiRead[512];
	lsize					uiBytesRead;
	int						i;

	FatBugSmallVolume(&cDrive, &cVolume);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Seek.bin", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	for (i = 0; i < 20; i++)
	{
		memset(auiData, i, 512);
		AssertInt(FAT_SUCCESS, cFile.Write(auiData, 512));
	}
	AssertInt(FAT_SUCCESS, cFile.Seek(15 * 512, FAT_SEEK_START));
	FatBugForgetSectors(&cVolume);
	cDrive.mbFailReads = true;
	AssertInt(FAT_CORRUPTED_FILE, cFile.Seek(10 * 512, FAT_SEEK_START));
	cDrive.mbFailReads = false;
	AssertInt((uint32)(15 * 512), cFile.Tell());
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 512, &uiBytesRead));
	memset(auiData, 15, 512);
	AssertMemory(auiData, auiRead, 512);
	AssertInt(FAT_SUCCESS, cFile.Seek(10 * 512, FAT_SEEK_START));
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 512, &uiBytesRead));
	memset(auiData, 10, 512);
	AssertMemory(auiData, auiRead, 512);
	AssertInt(FAT_SUCCESS, cFile.Close());
	FatBugKill(&cDrive, &cVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// A volume's last one or two clusters, which its FAT had no room for past the
// two entries before the first cluster's, had their entries in the sector after
// the FAT.
//
//////////////////////////////////////////////////////////////////////////
void TestFatBugFatTooSmall(void)
{
	CFatBugOffsetDrive		cDrive;
	CFatVolume				cVolume;
	uint8					auiSector[512];
	SFatBIOSParameterBlock*	psBPB;
	uint16					uiSectors;
	uint32					uiEntries;
	int						i;

	cDrive.muiOffset = 0;
	cDrive.muiBadSector = 0xFFFFFFFF;
	cDrive.Init((uint64)4500);
	cDrive.SetMaxSectorForTesting(4300);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Full", 1, &cDrive));
	cDrive.SetMaxSectorForTesting(4500);
	AssertTrue(cDrive.Read(0, auiSector));
	psBPB = (SFatBIOSParameterBlock*)auiSector;
	uiEntries = (uint32)psBPB->uiFATSzFat16 * 256;

	//From two clusters fewer than the FAT's entries, which are all it has room for, to one more than them.
	uiSectors = (uint16)(psBPB->uiReservedSectorCount + 2 * psBPB->uiFATSzFat16 + 32 + uiEntries - 2);
	for (i = 0; i < 4; i++)
	{
		psBPB->uiTotalSectorsFat16 = uiSectors + (uint16)i;
		AssertTrue(cDrive.Write(0, auiSector));
		if (i < 3)
		{
			AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
			AssertInt(uiEntries - 2, cVolume.GetNumClusters());
			AssertInt(uiEntries - 3, cVolume.GetTotalFreeClusters());
		}
		else
		{
			AssertInt(FAT_INVALID_FAT_VOLUME, cVolume.Mount(&cDrive));
		}
		AssertInt(FAT_SUCCESS, cVolume.Unmount());
	}
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The bugs found on writing BaseLib's pages: few enough clusters to simulate.
//
//////////////////////////////////////////////////////////////////////////
void TestFatFaults(void)
{
	BeginTests();

	TestFatBugBothTables();
	TestFatBugSeekManyClusters();
	TestFatBugWriteManySectors();
	TestFatBugMoveDirectory();
	TestFatBugAttributes();
	TestFatBugFullVolume();
	TestFatBugTruncateCachedCluster();
	TestFatBugNoInformationSector();
	TestFatBugFailingDrive();
	TestFatBugPrinting();
	TestFatBugReadTheRest();
	TestFatBugFullRoot();
	TestFatBugNames();
	TestFatBugFatInUse();
	TestFatBugLatin1Names();
	TestFatBugWideNames();
	TestFatBugRenameRoot();
	TestFatBugEmptyPathParts();
	TestFatBugAppendAfterAnotherFile();
	TestFatBugRefusedCluster();
	TestFatBugEraseLeavesBytes();
	TestFatBugUnmountAfterFailedMount();
	TestFatBugFreePastLastCluster();
	TestFatBugFat32TopBits();
	TestFatBugWritePast4GB();
	TestFatBugPartitions();
	TestFatBugSmallSectors();
	TestFatBugDeepPath();
	TestFatBugShortNameNumbers();
	TestFatBugPrintFat16Root();
	TestFatBugLoopedRoot();
	TestFatBugLaterLabel();
	TestFatBugEndWithAttributes();
	TestFatBugRenameLowerCase();
	TestFatBugFailedSeek();
	TestFatBugFatTooSmall();
	TestFatBugUnreadPartition();
	TestFatBugPartitionPastEnd();

	TestStatistics();
}

