#include <string.h>
#include "BaseLib/Fat32.h"
#include "BaseLib/MemoryDrive.h"
#include "TestLib/Assert.h"
#include "TestFat32Common.h"


#define TEST_FAT_FORMAT_FAT16_SECTORS	((uint64)4608)			//2.25MB of 512 byte clusters.
#define TEST_FAT_FORMAT_FAT32_SECTORS	((uint64)81920)			//40MB, 512 byte clusters by FatFormat's table.
#define TEST_FAT_FORMAT_LARGE_SECTORS	((uint64)0x800000)		//4GB.
#define TEST_FAT_FORMAT_SMALL_ALIGNMENT	128						//64KB.
#define TEST_FAT_FORMAT_LARGE_ALIGNMENT	8192					//4MB.


//////////////////////////////////////////////////////////////////////////
//
// Sector 0 as a master boot record with one partition, copied to psEntry:
// the rest of it is zeros.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatPartitionTable(CFatTestDrive* pcDrive, uint8 uiType, SFatPartitionEntry* psEntry)
{
	uint8	auiSector[512];
	int		iOthers;
	int		i;

	AssertTrue(pcDrive->Read(0, auiSector));
	memcpy(psEntry, &auiSector[0x1BE], sizeof(SFatPartitionEntry));
	iOthers = 0;
	for (i = 0; i < 510; i++)
	{
		if (((i < 0x1BE) || (i >= 0x1CE)) && (auiSector[i] != 0))
		{
			iOthers++;
		}
	}
	AssertInt(0, iOthers);
	AssertInt(0x55, auiSector[510]);
	AssertInt(0xAA, auiSector[511]);
	AssertInt(0, psEntry->uiStatus);
	AssertInt(uiType, psEntry->uiPartitionType);
	AssertInt(0xFE, psEntry->uiFirstCylinderHeadSectorSector[0]);
	AssertInt(0xFF, psEntry->uiFirstCylinderHeadSectorSector[1]);
	AssertInt(0xFF, psEntry->uiFirstCylinderHeadSectorSector[2]);
	AssertInt(0xFE, psEntry->uiLastCylinderHeadSectorSector[0]);
	AssertInt(0xFF, psEntry->uiLastCylinderHeadSectorSector[1]);
	AssertInt(0xFF, psEntry->uiLastCylinderHeadSectorSector[2]);
}


//////////////////////////////////////////////////////////////////////////
//
// A drive of uiSectors formatted with a partition table: the table's
// bytes, the volume's boot sector where it says and its clusters on a
// multiple of uiAlignment sectors; then mounted, written, and read once
// mounted again.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatPartition(uint64 uiSectors, EFatFileSystemType eType, uint32 uiSectorsPerCluster, uint8 uiPartitionType, uint32 uiAlignment)
{
	CFatTestDrive				cDrive;
	CFatVolume					cVolume;
	CFatFile					cFile;
	SFatPartitionEntry			sEntry;
	SFatPartitionEntry			sAfter;
	SFatBIOSParameterBlock		sBPB;
	uint8						auiSector[512];
	uint8						auiRead[512];
	uint32						uiFatSectors;
	uint32						uiFirstCluster;
	uint32						uiFreeClusters;
	lsize						uiRead;

	cDrive.Init(uiSectors);
	memset(auiSector, 0xA5, 512);
	AssertTrue(cDrive.Write(0, auiSector));		//What was in sector 0 goes.
	AssertInt(FAT_SUCCESS, FatFormatPartitioned(eType, "Parted", uiSectorsPerCluster, &cDrive));
	TestFatFormatPartitionTable(&cDrive, uiPartitionType, &sEntry);
	AssertTrue(sEntry.uiLBAFirstSector >= uiAlignment);
	AssertTrue((uint64)sEntry.uiLBAFirstSector + sEntry.uiTotalSectors <= uiSectors);

	AssertTrue(cDrive.Read(sEntry.uiLBAFirstSector, auiSector));
	AssertInt(0x55, auiSector[510]);
	AssertInt(0xAA, auiSector[511]);
	memcpy(&sBPB, auiSector, sizeof(sBPB));
	AssertInt(sEntry.uiLBAFirstSector, sBPB.uiNumHiddenSectors);
	AssertInt(sEntry.uiTotalSectors, sBPB.uiTotalSectorsFat16 ? sBPB.uiTotalSectorsFat16 : sBPB.uiTotalSectorsFat32);
	uiFatSectors = sBPB.uiFATSzFat16 ? sBPB.uiFATSzFat16 : sBPB.uFatEx.sFat32.uiFATSzFat32;
	uiFirstCluster = sEntry.uiLBAFirstSector + sBPB.uiReservedSectorCount + (sBPB.uiNumFileAllocationTables * uiFatSectors) + ((uint32)sBPB.uiRootEntryCount * 32) / 512;
	AssertInt((uint32)0, uiFirstCluster % uiAlignment);
	if (eType == FAT_FS_TYPE_FAT32)
	{
		AssertInt(uiAlignment, sEntry.uiLBAFirstSector);
		AssertTrue(sBPB.uiReservedSectorCount >= 32);
		AssertTrue(cDrive.Read((uint64)sEntry.uiLBAFirstSector + 6, auiRead));		//The boot sector's copy.
		AssertMemory(auiSector, auiRead, 512);
	}
	else
	{
		AssertInt(1, sBPB.uiReservedSectorCount);
	}

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt((int)eType, (int)cVolume.GetFileSystemType());
	AssertString("PARTED", cVolume.GetLabel());
	AssertInt((sEntry.uiLBAFirstSector + sEntry.uiTotalSectors - uiFirstCluster) / sBPB.uiSectorsPerCluster, cVolume.GetNumClusters());
	uiFreeClusters = cVolume.GetTotalFreeClusters();
	memset(auiSector, 0x3C, 512);
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\FILE.TXT", FAT_FILE_ACCESS_WRITE | FAT_FILE_ACCESS_CREATE_OR_OVERWRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiSector, 512));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	//The volume's writes were all in the partition: the table is as it was, and FAT32's free count is the volume's.
	TestFatFormatPartitionTable(&cDrive, uiPartitionType, &sAfter);
	AssertMemory(&sEntry, &sAfter, sizeof(SFatPartitionEntry));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	if (eType == FAT_FS_TYPE_FAT32)
	{
		AssertInt(uiFreeClusters - 1, cVolume.GetTotalFreeClusters());
	}
	memset(auiRead, 0, 512);
	uiRead = 0;
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\FILE.TXT", FAT_FILE_ACCESS_READ));
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, 512, &uiRead));
	AssertInt(512, (int)uiRead);
	AssertMemory(auiSector, auiRead, 512);
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A drive formatted whole, then with a partition table, then whole again:
// each time it is the new volume that is mounted.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatPartitionedAndWhole(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatPartitionEntry	sEntry;

	cDrive.Init(TEST_FAT_FORMAT_FAT16_SECTORS);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Whole", 1, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("WHOLE", cVolume.GetLabel());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	AssertInt(FAT_SUCCESS, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Parted", 1, &cDrive));
	TestFatFormatPartitionTable(&cDrive, FAT_PARTITION_TYPE_FAT16_LBA, &sEntry);
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("PARTED", cVolume.GetLabel());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Again", 1, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("AGAIN", cVolume.GetLabel());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A partition that ends on the drive's last sector is mounted, and one
// that ends a sector past it isn't.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatPartitionToLastSector(void)
{
	CFatTestDrive		cDrive;
	CFatVolume			cVolume;
	SFatPartitionEntry	sEntry;
	uint64				uiEnd;

	cDrive.Init(TEST_FAT_FORMAT_FAT16_SECTORS);
	AssertInt(FAT_SUCCESS, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Parted", 1, &cDrive));
	TestFatFormatPartitionTable(&cDrive, FAT_PARTITION_TYPE_FAT16_LBA, &sEntry);
	uiEnd = (uint64)sEntry.uiLBAFirstSector + sEntry.uiTotalSectors;

	cDrive.SetMaxSectorForTesting(uiEnd);
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertString("PARTED", cVolume.GetLabel());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());

	cDrive.SetMaxSectorForTesting(uiEnd - 1);
	AssertInt(FAT_INVALID_FAT_VOLUME, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A drive too small for the volume asked for, with a partition table
// before it, isn't written to.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatPartitionTooSmall(void)
{
	CFatTestDrive	cDrive;

	cDrive.Init((uint64)TEST_FAT_FORMAT_SMALL_ALIGNMENT);
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Small", 1, &cDrive));
	AssertInt((uint32)0, cDrive.NumWrites());
	cDrive.Kill();

	cDrive.Init((uint64)2048);
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Small", 0, &cDrive));
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Small", 1, &cDrive));
	AssertInt((uint32)0, cDrive.NumWrites());
	cDrive.Kill();

	cDrive.Init((uint64)66600);		//Enough clusters for FAT32, but not once the partition table and its gap are taken off.
	AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormatPartitioned(FAT_FS_TYPE_FAT32, "Small", 1, &cDrive));
	AssertInt((uint32)0, cDrive.NumWrites());
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT32, "Whole", 1, &cDrive));
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A cluster of sectors a volume can't have, 1 to 128 and a power of two, is
// refused, and nothing is written.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatClusterSizes(void)
{
	static uint32	auiBad[] = { 3, 12, 129, 256, 258 };
	CFatTestDrive	cDrive;
	CFatVolume		cVolume;
	size			i;

	for (i = 0; i < sizeof(auiBad) / sizeof(uint32); i++)
	{
		cDrive.Init((uint64)5000 * auiBad[i]);
		AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormat(FAT_FS_TYPE_FAT16, "Bad", auiBad[i], &cDrive));
		AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Bad", auiBad[i], &cDrive));
		AssertInt((uint32)0, cDrive.NumWrites());
		cDrive.Kill();
	}

	cDrive.Init((uint64)5000 * 128);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Good", 128, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The clusters of a whole drive are the ones its boot sector's sizes give:
// Mount counts them so.  Its FATs have room for them all, and it isn't taken
// for FAT12.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatWholeDriveClusters(uint32 uiFirst, uint32 uiLast, uint32 uiSectorsPerCluster)
{
	CFatTestDrive			cDrive;
	CFatVolume				cVolume;
	SFatBIOSParameterBlock	sBPB;
	uint8					auiSector[512];
	uint32					uiSectors;
	uint32					uiClusters;
	EFatCode				eResult;
	int						iFormatted;
	int						iFilled;

	iFormatted = 0;
	iFilled = 0;
	for (uiSectors = uiFirst; uiSectors <= uiLast; uiSectors++)
	{
		cDrive.Init((uint64)uiSectors);
		eResult = FatFormat(FAT_FS_TYPE_FAT16, "Whole", uiSectorsPerCluster, &cDrive);
		if (eResult == FAT_SUCCESS)
		{
			iFormatted++;
			AssertTrue(cDrive.Read(0, auiSector));
			memcpy(&sBPB, auiSector, sizeof(sBPB));
			AssertTrue(sBPB.uiTotalSectorsFat16 <= uiSectors);
			iFilled += (sBPB.uiTotalSectorsFat16 == uiSectors) ? 1 : 0;
			uiClusters = ((uint32)sBPB.uiTotalSectorsFat16 - 1 - (2 * (uint32)sBPB.uiFATSzFat16) - 32) / uiSectorsPerCluster;
			AssertTrue(uiClusters + 2 <= (uint32)sBPB.uiFATSzFat16 * 256);
			AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
			AssertInt((int)FAT_FS_TYPE_FAT16, (int)cVolume.GetFileSystemType());
			AssertInt(uiClusters, cVolume.GetNumClusters());
			AssertInt(FAT_SUCCESS, cVolume.Unmount());
		}
		else
		{
			AssertInt(FAT_INVALID_FORMAT_PARAMETERS, eResult);
			AssertInt(0, iFormatted);		//Only those too small.
		}
		cDrive.Kill();
	}
	AssertTrue(iFormatted > 0);
	AssertTrue(iFilled > 0);		//To the drive's last sector.
}


//////////////////////////////////////////////////////////////////////////
//
// A drive smaller than what goes before the clusters is refused, and nothing
// is written to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatWholeDriveTooSmall(void)
{
	CFatTestDrive	cDrive;
	int				i;

	for (i = 2; i < 60; i++)
	{
		cDrive.Init((uint64)i);
		AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormat(FAT_FS_TYPE_FAT16, "Tiny", 1, &cDrive));
		AssertInt(FAT_INVALID_FORMAT_PARAMETERS, FatFormat(FAT_FS_TYPE_FAT32, "Tiny", 1, &cDrive));
		AssertInt((uint32)0, cDrive.NumWrites());
		cDrive.Kill();
	}
}


#ifndef NO_65X	//Its drive is 4.5MB of memory.
//////////////////////////////////////////////////////////////////////////
//
// A drive whose sectors aren't the size a volume can have is refused, as
// Mount refuses the volume, and nothing is written to it.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatFormatSectorSize(uint32 uiSectorSize)
{
	CMemoryDrive	cDrive;
	size			uiBytes;
	uint8*			puiMemory;
	size			i;
	bool			bUntouched;

	uiBytes = (size)4500 * 1024;
	cDrive.Init(uiBytes, uiSectorSize);
	puiMemory = (uint8*)cDrive.GetMemory();
	memset(puiMemory, 0xA5, uiBytes);

	AssertInt(FAT_SECTOR_SIZE_NOT_SUPPORTED, FatFormat(FAT_FS_TYPE_FAT16, "Sectors", 1, &cDrive));
	AssertInt(FAT_SECTOR_SIZE_NOT_SUPPORTED, FatFormatPartitioned(FAT_FS_TYPE_FAT16, "Sectors", 1, &cDrive));

	bUntouched = true;
	for (i = 0; i < uiBytes; i++)
	{
		bUntouched = bUntouched && (puiMemory[i] == 0xA5);
	}
	AssertTrue(bUntouched);
	cDrive.Kill();
}
#endif


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFatFormat(void)
{
	BeginTests();

	TestFatFormatPartition(TEST_FAT_FORMAT_FAT16_SECTORS, FAT_FS_TYPE_FAT16, 1, FAT_PARTITION_TYPE_FAT16_LBA, TEST_FAT_FORMAT_SMALL_ALIGNMENT);
	TestFatFormatPartition(TEST_FAT_FORMAT_FAT32_SECTORS, FAT_FS_TYPE_FAT32, 0, FAT_PARTITION_TYPE_FAT32_LBA, TEST_FAT_FORMAT_SMALL_ALIGNMENT);
#ifndef NO_65X	//Its FATs are 8MB.
	TestFatFormatPartition(TEST_FAT_FORMAT_LARGE_SECTORS, FAT_FS_TYPE_FAT32, 0, FAT_PARTITION_TYPE_FAT32_LBA, TEST_FAT_FORMAT_LARGE_ALIGNMENT);
#endif
	TestFatFormatPartitionedAndWhole();
	TestFatFormatPartitionToLastSector();
	TestFatFormatPartitionTooSmall();
	TestFatFormatClusterSizes();
	TestFatFormatWholeDriveClusters(8200, 8260, 2);		//The smallest a FAT16 volume is.
	TestFatFormatWholeDriveClusters(4410, 4425, 1);		//A cluster more needs another sector of FAT.
	TestFatFormatWholeDriveTooSmall();
#ifndef NO_65X
	TestFatFormatSectorSize(1024);
	TestFatFormatSectorSize(256);
#endif

	TestStatistics();
}

