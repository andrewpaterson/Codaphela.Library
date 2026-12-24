#include <string.h>
#include <stdlib.h>
#include "BaseLib/MemoryDrive.h"
#include "BaseLib/Fat32.h"
#include "BaseLib/FatDebug.h"
#include "TestLib/Assert.h"


//A drive formatted FAT16, with a fixed 512 entry root directory.  FAT12 isn't supported, so it has at least 4085
//clusters.  On the hosts and the 65C64 an 8MB drive (16384 sectors of 512 bytes) with 1KB clusters, about 8K of them.
//On the W65C816 a 2.25MB drive (4608 sectors) with 512 byte clusters, about 4.5K of them: a whole TestBaseLib run on
//the HCP65 has about 4.3MB of heap.
#if defined(__W65C816__)
#define TEST_FAT16_SECTORS				4608
#define TEST_FAT16_SECTORS_PER_CLUSTER	1
#else
#define TEST_FAT16_SECTORS				16384
#define TEST_FAT16_SECTORS_PER_CLUSTER	2
#endif
#define TEST_FAT16_BIG					70000			//Bytes: 69 clusters of 1KB, 137 of 512 bytes.
#define TEST_FAT16_ROOT_ENTRIES			512


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestFat16Fill(uint8* puiData, uint32 uiLength, uint32 uiSeed)
{
	uint32	i;

	for (i = 0; i < uiLength; i++)
	{
		puiData[i] = (uint8)((i * 7 + uiSeed + (i >> 9)) & 0xFF);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes uiLength bytes of the seed's pattern as szName (created).
//
//////////////////////////////////////////////////////////////////////////
static void TestFat16Write(CFatVolume* pcVolume, const char* szName, uint32 uiLength, uint32 uiSeed)
{
	CFatFile	cFile;
	uint8*		puiData;

	puiData = (uint8*)malloc(uiLength);
	TestFat16Fill(puiData, uiLength, uiSeed);
	cFile.Init(pcVolume);
	AssertInt(FAT_SUCCESS, cFile.Open(szName, FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(puiData, uiLength));
	AssertInt(uiLength, cFile.Size());
	AssertInt(FAT_SUCCESS, cFile.Close());
	free(puiData);
}


//////////////////////////////////////////////////////////////////////////
//
// Reads szName and checks it is uiLength bytes of the seed's pattern.
//
//////////////////////////////////////////////////////////////////////////
static void TestFat16Read(CFatVolume* pcVolume, const char* szName, uint32 uiLength, uint32 uiSeed)
{
	CFatFile	cFile;
	uint8*		puiData;
	uint8*		puiExpected;
	lsize		uiRead;

	puiData = (uint8*)malloc(uiLength + 1);
	puiExpected = (uint8*)malloc(uiLength);
	TestFat16Fill(puiExpected, uiLength, uiSeed);
	cFile.Init(pcVolume);
	AssertInt(FAT_SUCCESS, cFile.Open(szName, FAT_FILE_ACCESS_READ));
	AssertInt(uiLength, cFile.Size());
	uiRead = 0;
	AssertInt(FAT_SUCCESS, cFile.Read(puiData, uiLength, &uiRead));
	AssertInt(uiLength, (uint32)uiRead);
	AssertInt(0, memcmp(puiData, puiExpected, uiLength));

	//Seeking into the middle (into a later cluster) and reading on.
	if (uiLength > 5000)
	{
		AssertInt(FAT_SUCCESS, cFile.Seek(5000, FAT_SEEK_START));
		AssertInt(FAT_SUCCESS, cFile.Read(puiData, 100, &uiRead));
		AssertInt(0, memcmp(puiData, &puiExpected[5000], 100));
	}
	AssertInt(FAT_SUCCESS, cFile.Close());
	free(puiExpected);
	free(puiData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestFat16Exists(CFatVolume* pcVolume, const char* szName)
{
	SFatDirectoryEntry	sEntry;

	AssertInt(FAT_SUCCESS, pcVolume->GetFileEntry(szName, &sEntry));
	return sEntry.szName[0] != '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// A FAT16 volume: formatted, mounted, files and directories written,
// listed, renamed and deleted, the root directory filled, remounted.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16Volume(void)
{
	CMemoryDrive			cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	SFatFileSystemQuery		sQuery;
	SFatDirectoryEntry*		psEntry;
	SFatDirectoryEntry*		psNewEntry;
	EFatCode				eResult;
	uint32					uiFreeClusters;
	uint32					uiCounted;
	int						iFiles;
	int						iDirectories;
	char					szName[16];
	int						i;

	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);		//The drive's memory: a machine without it fails here instead of formatting nothing.
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	memset((void*)&cVolume, 0xA5, sizeof(CFatVolume));		//What Mount doesn't set is seen (the volume is on the stack).
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt((int)FAT_FS_TYPE_FAT16, (int)cVolume.GetFileSystemType());
	AssertString("SIXTEEN", cVolume.GetLabel());		//In capitals, as FAT keeps a label.
	//A FAT16 volume has no file system info sector: no cluster to start looking from, and all but one taken as free.
	AssertInt((uint32)0xFFFFFFFF, cVolume.GetNextFreeCluster());
	AssertInt(cVolume.GetNumClusters() - 1, cVolume.GetTotalFreeClusters());
	//Counted, every cluster is free (a FAT16 root isn't in a cluster), and the volume keeps the count.
	AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiCounted));
	AssertInt(cVolume.GetNumClusters(), uiCounted);
	AssertInt(cVolume.GetNumClusters(), cVolume.GetTotalFreeClusters());
	AssertInt(TEST_FAT16_SECTORS_PER_CLUSTER, (int)cVolume.NumSectorsPerCluster());
	AssertTrue(cVolume.GetNumClusters() > FAT12_MAX_CLUSTERS);
	AssertTrue(cVolume.GetNumClusters() <= FAT16_MAX_CLUSTERS);
	AssertInt((uint32)0, cVolume.GetRootCluster());
	AssertInt((uint32)FAT16_EOC, cVolume.GetEndOfClusterMarker());
	uiFreeClusters = cVolume.GetTotalFreeClusters();

	//Files in the root and in a directory, one of many clusters with a long name.
	TestFat16Write(&cVolume, "\\Hello.txt", 3000, 1);
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Sub Directory"));
	TestFat16Write(&cVolume, "\\Sub Directory\\A Rather Long File Name.data", TEST_FAT16_BIG, 2);
	TestFat16Read(&cVolume, "\\Hello.txt", 3000, 1);
	TestFat16Read(&cVolume, "\\Sub Directory\\A Rather Long File Name.data", TEST_FAT16_BIG, 2);

	//The root lists the file and the directory.
	iFiles = 0;
	iDirectories = 0;
	sQuery.Init();
	eResult = cVolume.FindFirstFATEntry(NULL, 0, &psEntry, &sQuery);
	while ((eResult == FAT_SUCCESS) && (psEntry->szName[0] != '\0'))
	{
		if (psEntry->uiAttributes & FAT_ATTR_DIRECTORY)
		{
			AssertString("Sub Directory", (char*)psEntry->szName);
			iDirectories++;
		}
		else
		{
			AssertString("Hello.txt", (char*)psEntry->szName);
			AssertInt((uint32)3000, psEntry->uiSize);
			iFiles++;
		}
		eResult = cVolume.FindNextFATEntry(&psEntry, &sQuery);
	}
	sQuery.Kill(cVolume.GetSectorCache());
	AssertInt(FAT_SUCCESS, eResult);
	AssertInt(1, iFiles);
	AssertInt(1, iDirectories);

	//The directory starts with "." (itself) and ".." (the root: cluster 0).
	sQuery.Init();
	AssertInt(FAT_SUCCESS, cVolume.FindFirstFATEntry("\\Sub Directory", 0, &psEntry, &sQuery));
	AssertString(".", (char*)psEntry->szName);
	AssertTrue(GetFirstClusterFromFatEntry(&psEntry->sRaw, false) >= 2);
	AssertInt(FAT_SUCCESS, cVolume.FindNextFATEntry(&psEntry, &sQuery));
	AssertString("..", (char*)psEntry->szName);
	AssertInt((uint32)0, GetFirstClusterFromFatEntry(&psEntry->sRaw, false));
	AssertInt(FAT_SUCCESS, cVolume.FindNextFATEntry(&psEntry, &sQuery));
	AssertString("A Rather Long File Name.data", (char*)psEntry->szName);
	sQuery.Kill(cVolume.GetSectorCache());

	//Renamed and deleted: the clusters come back.
	AssertInt(FAT_SUCCESS, cVolume.Rename("\\Hello.txt", "\\Goodbye.txt"));
	AssertFalse(TestFat16Exists(&cVolume, "\\Hello.txt"));
	AssertTrue(TestFat16Exists(&cVolume, "\\Goodbye.txt"));
	TestFat16Read(&cVolume, "\\Goodbye.txt", 3000, 1);
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Sub Directory\\A Rather Long File Name.data"));
	AssertFalse(TestFat16Exists(&cVolume, "\\Sub Directory\\A Rather Long File Name.data"));
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Goodbye.txt"));
	AssertInt(uiFreeClusters - 1, cVolume.GetTotalFreeClusters());
	AssertInt(FAT_SUCCESS, cVolume.CountFreeClusters(&uiCounted));
	AssertInt(uiFreeClusters - 1, uiCounted);

	//The root directory is a fixed run of sectors: it fills up (the directory and the volume label take two entries).
	psNewEntry = (SFatDirectoryEntry*)malloc(sizeof(SFatDirectoryEntry));
	for (i = 0; i < TEST_FAT16_ROOT_ENTRIES; i++)
	{
		strcpy(szName, "\\F");
		szName[2] = (char)('A' + (i / 26 / 26) % 26);
		szName[3] = (char)('A' + (i / 26) % 26);
		szName[4] = (char)('A' + i % 26);
		szName[5] = '\0';
		eResult = cVolume.CreateFATEntry(NULL, &szName[1], FAT_ATTR_ARCHIVE, 0, psNewEntry);
		if (eResult != FAT_SUCCESS)
		{
			break;
		}
	}
	free(psNewEntry);
	AssertInt(FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED, eResult);
	AssertTrue(i > TEST_FAT16_ROOT_ENTRIES - 4);
	AssertTrue(TestFat16Exists(&cVolume, "\\FAAA"));

	//It all stays after an unmount.
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt((int)FAT_FS_TYPE_FAT16, (int)cVolume.GetFileSystemType());
	AssertTrue(TestFat16Exists(&cVolume, "\\Sub Directory"));
	AssertTrue(TestFat16Exists(&cVolume, "\\FAAB"));
	AssertFalse(TestFat16Exists(&cVolume, "\\Goodbye.txt"));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// FAT12 isn't supported: it isn't formatted (asked for, or for a drive too
// small for FAT16), and a FAT12 sized volume isn't mounted.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16NoFat12(void)
{
	CMemoryDrive	cDrive;
	bool			bDrive;
	CFatVolume		cVolume;

	bDrive = cDrive.Init((uint64)4096 * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_INVALID_VOLUME_LABEL, FatFormat(FAT_FS_TYPE_FAT16, "TWELVE CHARS", 1, &cDrive));
	AssertInt(FAT_INVALID_VOLUME_LABEL, FatFormat(FAT_FS_TYPE_FAT16, "A.B", 1, &cDrive));
	AssertInt(FAT_INVALID_VOLUME_LABEL, FatFormat(FAT_FS_TYPE_FAT16, "A*B", 1, &cDrive));
	AssertInt(FAT_INVALID_VOLUME_LABEL, FatFormat(FAT_FS_TYPE_FAT16, "A\\B", 1, &cDrive));
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormat(FAT_FS_TYPE_FAT12, "Twelve", 1, &cDrive));
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormat(FAT_FS_TYPE_UNSPECIFIED, "Twelve", 0, &cDrive));
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormat(FAT_FS_TYPE_FAT16, "Twelve", 1, &cDrive));
	AssertInt(FAT_INVALID_FAT_VOLUME, cVolume.Mount(&cDrive));
	cVolume.Unmount();
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file given its cluster's buffer (CFatFile::SetCache) caches in it and
// leaves it to its owner, and RemoveDirectory removes only an empty
// directory, giving its clusters back; writing nothing to an empty file
// changes nothing.  Here (not only in TestFat32) so the
// W65C816's FAT assembly runs them in the 65 suites.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16GivenCacheAndRemoveDirectory(void)
{
	CMemoryDrive	cDrive;
	bool			bDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8*			puiCache;
	uint8*			puiData;
	uint8*			puiExpected;
	lsize			uiRead;
	uint32			uiFreeClusters;
	uint32			uiClusterSize;
	uint32			uiLastCluster;

	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	uiFreeClusters = cVolume.GetTotalFreeClusters();
	uiClusterSize = cVolume.GetClusterSize();
	AssertInt((uint32)(TEST_FAT16_SECTORS_PER_CLUSTER * 512), uiClusterSize);
	uiLastCluster = (3000 / uiClusterSize) * uiClusterSize;

	puiCache = (uint8*)malloc(uiClusterSize);
	puiData = (uint8*)malloc(3000);
	puiExpected = (uint8*)malloc(3000);
	TestFat16Fill(puiExpected, 3000, 4);

	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Given"));
	cFile.Init(&cVolume);
	cFile.SetCache(puiCache);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Given\\Cached.bin", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(puiExpected, 3000));
	AssertInt(FAT_SUCCESS, cFile.Close());

	//The last cluster (bytes 2048 to 2999 of 1KB clusters, 2560 to 2999 of 512 byte ones) went through the buffer,
	//which is still the caller's.
	AssertInt(0, memcmp(puiCache, &puiExpected[uiLastCluster], 3000 - uiLastCluster));

	memset(puiCache, 0xAA, uiClusterSize);
	cFile.Init(&cVolume);
	cFile.SetCache(puiCache);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Given\\Cached.bin", FAT_FILE_ACCESS_READ));
	uiRead = 0;
	AssertInt(FAT_SUCCESS, cFile.Read(puiData, 3000, &uiRead));
	AssertInt(3000, (uint32)uiRead);
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(0, memcmp(puiData, puiExpected, 3000));
	TestFat16Read(&cVolume, "\\Given\\Cached.bin", 3000, 4);

	AssertInt(FAT_DIRECTORY_NOT_EMPTY, cVolume.RemoveDirectory("\\Given"));
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.RemoveDirectory("\\Given\\Cached.bin"));
	AssertInt(FAT_DIRECTORY_DOES_NOT_EXIST, cVolume.RemoveDirectory("\\Missing"));
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Given\\Cached.bin"));

	//Writing nothing to an empty file leaves it empty and the volume as it was: it has no cluster to write into.
	TestFat16Write(&cVolume, "\\Given\\Other.bin", 1500, 9);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Given\\Empty.bin", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(puiExpected, 0));
	AssertInt(0, (uint32)cFile.Size());
	AssertInt(FAT_SUCCESS, cFile.Close());
	TestFat16Read(&cVolume, "\\Given\\Other.bin", 1500, 9);
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Given\\Empty.bin"));
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Given\\Other.bin"));
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\Given"));
	AssertFalse(TestFat16Exists(&cVolume, "\\Given"));
	AssertInt(uiFreeClusters, cVolume.GetTotalFreeClusters());

	free(puiExpected);
	free(puiData);
	free(puiCache);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Names starting with a dot (".gitignore", Linux's hidden files) are
// files and directories like any other, with long names; a name ending
// with one isn't allowed ("." and ".." are a directory's own entries).
//
//////////////////////////////////////////////////////////////////////////
void TestFat16DotNames(void)
{
	CMemoryDrive			cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	SFatFileSystemQuery		sQuery;
	SFatDirectoryEntry*		psEntry;
	EFatCode				eResult;
	uint32					uiFreeClusters;
	int						iFound;

	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	uiFreeClusters = cVolume.GetTotalFreeClusters();

	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dots"));
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dots\\.Folder"));
	TestFat16Write(&cVolume, "\\Dots\\.Hidden.txt", 1500, 5);
	TestFat16Write(&cVolume, "\\Dots\\.Folder\\.profile", 10, 6);
	TestFat16Read(&cVolume, "\\Dots\\.Hidden.txt", 1500, 5);
	TestFat16Read(&cVolume, "\\Dots\\.Folder\\.profile", 10, 6);

	iFound = 0;
	sQuery.Init();
	eResult = cVolume.FindFirstFATEntry("\\Dots", 0, &psEntry, &sQuery);
	while ((eResult == FAT_SUCCESS) && (psEntry->szName[0] != '\0'))
	{
		if ((strcmp((char*)psEntry->szName, ".Folder") == 0) && (psEntry->uiAttributes & FAT_ATTR_DIRECTORY))
		{
			iFound |= 1;
		}
		else if ((strcmp((char*)psEntry->szName, ".Hidden.txt") == 0) && (psEntry->uiSize == 1500))
		{
			iFound |= 2;
		}
		eResult = cVolume.FindNextFATEntry(&psEntry, &sQuery);
	}
	sQuery.Kill(cVolume.GetSectorCache());
	AssertInt(FAT_SUCCESS, eResult);
	AssertInt(3, iFound);

	cFile.Init(&cVolume);
	AssertInt(FAT_INVALID_FILENAME, cFile.Open("\\Dots\\Ends.", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	cFile.Close();
	AssertInt(FAT_INVALID_FILENAME, cVolume.CreateDirectory("\\Dots\\Ends."));
	AssertFalse(TestFat16Exists(&cVolume, "\\Dots\\Ends."));

	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Dots\\.Hidden.txt"));
	AssertFalse(TestFat16Exists(&cVolume, "\\Dots\\.Hidden.txt"));
	AssertInt(FAT_DIRECTORY_NOT_EMPTY, cVolume.RemoveDirectory("\\Dots\\.Folder"));
	AssertInt(FAT_SUCCESS, cVolume.Delete("\\Dots\\.Folder\\.profile"));
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\Dots\\.Folder"));
	AssertInt(FAT_SUCCESS, cVolume.RemoveDirectory("\\Dots"));
	AssertInt(uiFreeClusters, cVolume.GetTotalFreeClusters());

	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Listing a folder that isn't there, or a file, is refused: an entry with
// no first cluster isn't the root directory.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16FindNotADirectory(void)
{
	CMemoryDrive			cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	SFatFileSystemQuery		sQuery;
	SFatDirectoryEntry*		psEntry;
	EFatCode				eResult;

	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));

	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Folder"));
	TestFat16Write(&cVolume, "\\Folder\\Full.txt", 700, 7);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Folder\\Empty.txt", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	cFile.Close();

	sQuery.Init();
	AssertInt(FAT_DIRECTORY_DOES_NOT_EXIST, cVolume.FindFirstFATEntry("\\Missing", 0, &psEntry, &sQuery));
	sQuery.Kill(cVolume.GetSectorCache());
	sQuery.Init();
	AssertInt(FAT_DIRECTORY_DOES_NOT_EXIST, cVolume.FindFirstFATEntry("\\Folder\\Missing", 0, &psEntry, &sQuery));
	sQuery.Kill(cVolume.GetSectorCache());
	sQuery.Init();
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.FindFirstFATEntry("\\Folder\\Full.txt", 0, &psEntry, &sQuery));
	sQuery.Kill(cVolume.GetSectorCache());
	sQuery.Init();
	AssertInt(FAT_NOT_A_DIRECTORY, cVolume.FindFirstFATEntry("\\Folder\\Empty.txt", 0, &psEntry, &sQuery));
	sQuery.Kill(cVolume.GetSectorCache());
	sQuery.Init();
	eResult = cVolume.FindFirstFATEntry("\\", 0, &psEntry, &sQuery);
	sQuery.Kill(cVolume.GetSectorCache());
	AssertInt(FAT_SUCCESS, eResult);
	AssertInt(FAT_DIRECTORY_DOES_NOT_EXIST, cVolume.RemoveDirectory("\\Missing"));
	AssertTrue(TestFat16Exists(&cVolume, "\\Folder\\Full.txt"));
	TestFat16Read(&cVolume, "\\Folder\\Full.txt", 700, 7);

	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A full root directory ends at its last sector.  The sector after it is
// the first of the data (cluster 2's): a file of zeros there looks like
// free directory entries, and isn't written to as if it were more of the
// root.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16RootDirectoryEnd(void)
{
	CMemoryDrive			cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	SFatDirectoryEntry		sEntry;
	SFatDirectoryEntry*		psNewEntry;
	EFatCode				eResult;
	uint8					auiZeros[512];
	uint8					auiRead[512];
	lsize					uiRead;
	char					szName[16];
	int						i;

	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));

	//The volume's first file has its first cluster: the sector after the root directory's last.
	memset(auiZeros, 0, sizeof(auiZeros));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\ZEROS.DAT", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiZeros, sizeof(auiZeros)));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\ZEROS.DAT", &sEntry));
	AssertInt((uint32)2, GetFirstClusterFromFatEntry(&sEntry.sRaw, false));

	//The root takes its entries less the volume label's and the file's, and no more.
	psNewEntry = (SFatDirectoryEntry*)malloc(sizeof(SFatDirectoryEntry));
	eResult = FAT_SUCCESS;
	for (i = 0; i < TEST_FAT16_ROOT_ENTRIES + 32; i++)
	{
		strcpy(szName, "F");
		szName[1] = (char)('A' + (i / 26 / 26) % 26);
		szName[2] = (char)('A' + (i / 26) % 26);
		szName[3] = (char)('A' + i % 26);
		szName[4] = '\0';
		eResult = cVolume.CreateFATEntry(NULL, szName, FAT_ATTR_ARCHIVE, 0, psNewEntry);
		if (eResult != FAT_SUCCESS)
		{
			break;
		}
	}
	free(psNewEntry);
	AssertInt(FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED, eResult);
	AssertInt(TEST_FAT16_ROOT_ENTRIES - 2, i);

	//The file is as it was written.
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\ZEROS.DAT", FAT_FILE_ACCESS_READ));
	uiRead = 0;
	memset(auiRead, 0xFF, sizeof(auiRead));
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, sizeof(auiRead), &uiRead));
	AssertInt((uint32)sizeof(auiRead), (uint32)uiRead);
	AssertInt(0, memcmp(auiRead, auiZeros, sizeof(auiRead)));
	AssertInt(FAT_SUCCESS, cFile.Close());

	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// GetFileEntry leaves no sector of the cache locked on any way out: a
// file found in the root and in a directory, one not found in either, a
// name too long, and a path through a file.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16GetFileEntryUnlocks(void)
{
	CMemoryDrive			cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;
	SFatDirectoryEntry		sEntry;
	uint8					auiZeros[16];
	uint16					uiLocked;

	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cVolume.CreateDirectory("\\Dir"));
	memset(auiZeros, 0, sizeof(auiZeros));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Dir\\IN.DAT", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiZeros, sizeof(auiZeros)));
	AssertInt(FAT_SUCCESS, cFile.Close());
	uiLocked = cVolume.GetSectorCache()->GetLockedCachedSectors();

	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Dir", &sEntry));
	AssertTrue(FixBool(sEntry.uiAttributes & FAT_ATTR_DIRECTORY));
	AssertInt(uiLocked, cVolume.GetSectorCache()->GetLockedCachedSectors());

	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Dir\\IN.DAT", &sEntry));
	AssertString("IN.DAT", sEntry.szName);
	AssertInt(uiLocked, cVolume.GetSectorCache()->GetLockedCachedSectors());

	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\NONE.DAT", &sEntry));
	AssertString("", sEntry.szName);
	AssertInt(uiLocked, cVolume.GetSectorCache()->GetLockedCachedSectors());

	AssertInt(FAT_SUCCESS, cVolume.GetFileEntry("\\Dir\\NONE.DAT", &sEntry));
	AssertString("", sEntry.szName);
	AssertInt(uiLocked, cVolume.GetSectorCache()->GetLockedCachedSectors());

	cVolume.GetFileEntry("\\Dir\\IN.DAT\\X", &sEntry);
	AssertInt(uiLocked, cVolume.GetSectorCache()->GetLockedCachedSectors());

	cVolume.GetFileEntry("\\ThisNameIsFarTooLongForAnyFatEntryOrLongNameThatTheVolumeKeepsAtAllEverAndSoItFailsFirst\\X", &sEntry);
	AssertInt(uiLocked, cVolume.GetSectorCache()->GetLockedCachedSectors());

	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//A memory drive whose reads fail while mbFailReads is set, and writes while mbFailWrites is.
class CTestFat16FailingDrive : public CMemoryDrive
{
public:
	bool	mbFailReads;
	bool	mbFailWrites;

	bool	Read(uint64 uiSector, void* pvData) override
	{
		return !mbFailReads && CMemoryDrive::Read(uiSector, pvData);
	}

	bool	Read(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		return !mbFailReads && CMemoryDrive::Read(uiSector, uiNumSectors, pvData);
	}

	bool	Write(uint64 uiSector, void* pvData) override
	{
		return !mbFailWrites && CMemoryDrive::Write(uiSector, pvData);
	}

	bool	Write(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		return !mbFailWrites && CMemoryDrive::Write(uiSector, uiNumSectors, pvData);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The FAT's debug printing: clusters printed, appended to the string it
// is given, every sector's kept; a FAT sector that can't be read fails
// it (and frees what it made on the way).
//
//////////////////////////////////////////////////////////////////////////
void TestFat16PrintClusters(void)
{
	CTestFat16FailingDrive	cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	CChars					sz;
	uint32					uiClusters;
	char*					szHeader;

	cDrive.mbFailReads = false;
	cDrive.mbFailWrites = false;
	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	uiClusters = cVolume.GetNumClusters();

	sz.Init("Before");
	AssertInt(FAT_SUCCESS, PrintFATClusters(&sz, &cVolume, 0, 8));
	AssertTrue(sz.StartsWith("Before"));
	AssertTrue(sz.Length() > 6);
	sz.Kill();

	sz.Init("Before");
	AssertInt(FAT_SUCCESS, PrintInterestingFATClusters(&sz, &cVolume));
	AssertTrue(sz.StartsWith("Before"));
	sz.Kill();

	//Each sector printed is kept: a sector's header for each.
	sz.Init();
	AssertInt(FAT_SUCCESS, PrintFATClusters(&sz, &cVolume, 0, 512));
	szHeader = strstr(sz.Text(), "Sector (");
	AssertNotNull(szHeader);
	AssertNotNull(strstr(szHeader + 1, "Sector ("));
	sz.Kill();

	cDrive.mbFailReads = true;
	sz.Init();
	AssertFalse(FAT_SUCCESS == PrintFATClusters(&sz, &cVolume, uiClusters / 2, uiClusters / 2 + 4));
	sz.Kill();
	cDrive.mbFailReads = false;

	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A drive that can't be written: a file's data that is still cached when
// it is flushed or closed fails the Flush or Close, and leaves the file's
// directory entry as it was.  Unmount fails when it can't write what is
// cached, and frees its caches all the same.
//
//////////////////////////////////////////////////////////////////////////
void TestFat16FailedWrites(void)
{
	CTestFat16FailingDrive	cDrive;
	bool					bDrive;
	CFatVolume				cVolume;
	CFatFile				cFile;

	cDrive.mbFailReads = false;
	cDrive.mbFailWrites = false;
	bDrive = cDrive.Init((uint64)TEST_FAT16_SECTORS * 512, 512);
	AssertTrue(bDrive);
	if (!bDrive)
	{
		cDrive.Kill();
		return;
	}
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Sixteen", TEST_FAT16_SECTORS_PER_CLUSTER, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	TestFat16Write(&cVolume, "\\Kept.txt", 100, 1);
	AssertInt(FAT_SUCCESS, cVolume.Flush());

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\Lost.txt", FAT_FILE_ACCESS_WRITE | FAT_FILE_ACCESS_CREATE_OR_OVERWRITE));
	AssertInt(FAT_SUCCESS, cFile.Write((uint8*)"Not on the drive", 16));
	cDrive.mbFailWrites = true;
	AssertInt(FAT_CANNOT_WRITE_MEDIA, cFile.Flush());
	AssertInt(FAT_CANNOT_WRITE_MEDIA, cFile.Close());

	//What changed is still cached, so the volume isn't written either.
	AssertInt(FAT_CANNOT_WRITE_MEDIA, cVolume.Unmount());
	AssertInt(0, cVolume.GetSectorCache()->GetNumAllocatedSectors());
	cDrive.mbFailWrites = false;

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	TestFat16Read(&cVolume, "\\Kept.txt", 100, 1);
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(0, cVolume.GetSectorCache()->GetNumAllocatedSectors());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFat16(void)
{
	BeginTests();

	TestFat16Volume();
	TestFat16NoFat12();
	TestFat16GivenCacheAndRemoveDirectory();
	TestFat16DotNames();
	TestFat16FindNotADirectory();
	TestFat16RootDirectoryEnd();
	TestFat16GetFileEntryUnlocks();
	TestFat16PrintClusters();
	TestFat16FailedWrites();

	TestStatistics();
}
