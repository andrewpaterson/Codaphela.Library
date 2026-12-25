/*
 * fat32lib - Portable FAT12/16/32 Filesystem Library
 * Copyright (C) 2013 Fernando Rodriguez (frodriguez.developer@outlook.com)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License Version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "FileDrive.h"
#include "FatFile.h"
#include "FatTime.h"
#include "FatFilenameHelper.h"
#include "StringHelper.h"
#include "FatFormat.h"


//Where a partitioned drive's volume is put, as SdFat's SD card formatter (BU16 and BU32) does: its clusters start on a
//multiple of 64KB on a drive smaller than 2GB, or of 4MB on a bigger one, so a cluster isn't split between two of a
//card's erase blocks.
#define FAT_PARTITION_SMALL_ALIGNMENT	((uint32)0x10000)		//Bytes.
#define FAT_PARTITION_LARGE_ALIGNMENT	((uint32)0x400000)
#define FAT_PARTITION_LARGE_SECTORS		((uint32)0x400000)		//2GB of 512 byte sectors.

#define FAT_FORMAT_MEDIA_TYPE			0xF8
#define FAT_FORMAT_FAT_TABLES			2
#define FAT_FORMAT_FAT16_ROOT_ENTRIES	512
#define FAT_FORMAT_INFO_SECTOR			1			//FAT32's file system information, and its boot sector's copy: the
#define FAT_FORMAT_BACKUP_BOOT_SECTOR	6			//volume's sectors.
#define FAT_FORMAT_ROOT_CLUSTER			3			//FAT32's.
#define FAT_FORMAT_MAX_CLUSTER_SECTORS	128			//The biggest power of two in the boot sector's byte.
#define FAT_FORMAT_ZERO_SECTORS			8			//Zeros are written so many sectors at a time: an SD card takes a run faster.


//What FatFormat was asked for, and the volume it makes of it.
struct SFatFormat
{
	CFileDrive*			pcDrive;
	const char*			szLabel;
	EFatFileSystemType	eType;
	uint32				uiBytesPerSector;
	uint32				uiSectorsPerCluster;
	uint32				uiAlignment;				//The sectors a partitioned drive's clusters start on a multiple of, else 0.
	uint32				uiFirstSector;				//The volume's, of the drive.
	uint32				uiTotalSectors;				//The drive's until the volume is laid out, then the volume's.
	uint32				uiReservedSectors;
	uint32				uiFatSectors;				//Of each FAT.
	uint32				uiRootDirectorySectors;		//FAT16's: FAT32's is a cluster.
	uint32				uiClusters;
	uint8*				puiZeros;					//FAT_FORMAT_ZERO_SECTORS of zeros, or NULL (no memory): auiSector is used, one at a time.
	uint8				auiSector[MAX_SECTOR_LENGTH];
};


// structure of the disk size to sectors per
// cluster lookup table
struct SDiskSizeToSectorsPerCluster
{
	uint32	DiskSize;
	uint8	SecPerClusVal;
};


//* This is the table for FAT16 drives. NOTE that this table includes
//* entries for disk sizes larger than 512 MB even though typically
//* only the entries for disks < 512 MB in size are used.
//* The way this table is accessed is to look for the first entry
//* in the table for which the disk size is less than or equal
//* to the DiskSize field in that table entry.  For this table to
//* work properly uiReservedSectorCount must be 1, uiNumFileAllocationTables
//* must be 2, and uiRootEntryCount must be 512. Any of these values
//* being different may require the first table entries DiskSize value
//* to be changed otherwise the cluster count may be to low for FAT16.
static const SDiskSizeToSectorsPerCluster gasFatDiskSizeTableFat16[] =
{
	{ 8400, 0 }, 		/* disks up to 4.1 MB, the 0 value for SecPerClusVal trips an error */
	{ 32680, 2 },  		/* disks up to 16 MB, 1k cluster */
	{ 262144, 4 },		/* disks up to 128 MB, 2k cluster */
	{ 524288, 8 },		/* disks up to 256 MB, 4k cluster */
	{ 1048576, 16 },		/* disks up to 512 MB, 8k cluster */
	/* The entries after this point are not used unless FAT16 is forced */
	{ 2097152, 32 },		/* disks up to 1 GB, 16k cluster */
	{ 4194304, 64 },		/* disks up to 2 GB, 32k cluster */
	{ 0xFFFFFFFF, 0 }	/* any disk greater than 2GB, 0 value for SecPerClusVal trips an error */
};


// This is the table for FAT32 drives. NOTE that this table includes
// entries for disk sizes smaller than 512 MB even though typically
// only the entries for disks >= 512 MB in size are used.
// The way this table is accessed is to look for the first entry
// in the table for which the disk size is less than or equal
// to the DiskSize field in that table entry. For this table to
// work properly uiReservedSectorCount must be 32, and uiNumFileAllocationTables
// must be 2. Any of these values being different may require the first
// table entries DiskSize value to be changed otherwise the cluster count
// may be to low for FAT32.


static const SDiskSizeToSectorsPerCluster gasFatDiskSizeTableFat32[] =
{
	{ 66600, 0 },		/* disks up to 32.5 MB, the 0 value for SecPerClusVal trips an error */
	{ 532480, 1 },		/* disks up to 260 MB, .5k cluster */
	{ 16777216, 8 },	/* disks up to 8 GB, 4k cluster */
	{ 33554432, 16 },	/* disks up to 16 GB, 8k cluster */
	{ 67108864, 32 },	/* disks up to 32 GB, 16k cluster */
	{ 0xFFFFFFFF, 64 }	/* disks greater than 32GB, 32k cluster */
};


// find the best cluster size of given file system and # of 512 bytes sectors
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint8 FatCalculateClusterSize(uint8 ui_type, uint32 uiTotalSectors, char c_fs_type)
{
	uint8 i;
	switch (ui_type)
	{
	case FAT_FS_TYPE_FAT16:
		for (i = 0; i < (c_fs_type ? 8 : 5); i++)
		{
			if (gasFatDiskSizeTableFat16[i].DiskSize >= uiTotalSectors)
			{
				return gasFatDiskSizeTableFat16[i].SecPerClusVal;
			}
		}
		break;

	case FAT_FS_TYPE_FAT32:
		for (i = 0; i < 6; i++)
		{
			if (gasFatDiskSizeTableFat32[i].DiskSize >= uiTotalSectors)
			{
				return gasFatDiskSizeTableFat32[i].SecPerClusVal;
			}
		}
		break;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szVolumeLabel can be a volume's label: eleven characters at
// most, all ASCII, none a control character or one a short name can't have
// (nor a full stop: a label has no extension).
//
//////////////////////////////////////////////////////////////////////////
static bool IsValidFatVolumeLabel(const char* szVolumeLabel)
{
	size	i;

	for (i = 0; szVolumeLabel[i] != '\0'; i++)
	{
		if ((i == 11) || (szVolumeLabel[i] == '.') || ((uint8)szVolumeLabel[i] >= 0x80) || IsIllegalFilenameCharacter(szVolumeLabel[i]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The label in szVolumeLabel, in capitals and padded with spaces, to the
// eleven characters at szDestination; nothing if it is empty.
//
//////////////////////////////////////////////////////////////////////////
static void SetFatVolumeLabel(char* szDestination, const char* szVolumeLabel)
{
	size	c;
	uint8	i;

	c = StrLen(szVolumeLabel);
	if (c)
	{
		for (i = 0; i < 11; i++)
		{
			if (i < c)
			{
				szDestination[i] = toupper(szVolumeLabel[i]);
			}
			else
			{
				szDestination[i] = 0x20;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file system, if it wasn't given, and the sectors in a cluster, if
// they weren't, for the drive's size.  False if there are none: a drive
// too small or too big, FAT12, sectors that aren't 512 bytes without
// the cluster size given, or one Mount refuses: not a power of two, or too
// big for the boot sector's byte.
//
//////////////////////////////////////////////////////////////////////////
static bool ChooseFatFileSystem(SFatFormat* psFormat)
{
	uint32	uiSectors;

	uiSectors = psFormat->uiTotalSectors - psFormat->uiAlignment;
	if (psFormat->eType == FAT_FS_TYPE_UNSPECIFIED)
	{
		if (psFormat->uiSectorsPerCluster)		//A cluster size is only given with its file system.
		{
			return false;
		}
		psFormat->eType = FatCalculateClusterSize(FAT_FS_TYPE_FAT16, uiSectors, 0) ? FAT_FS_TYPE_FAT16 : FAT_FS_TYPE_FAT32;
	}
	if ((psFormat->eType != FAT_FS_TYPE_FAT16) && (psFormat->eType != FAT_FS_TYPE_FAT32))
	{
		return false;
	}

	if (!psFormat->uiSectorsPerCluster && (psFormat->uiBytesPerSector == 512))		//The tables are for 512 byte sectors.
	{
		psFormat->uiSectorsPerCluster = FatCalculateClusterSize(psFormat->eType, uiSectors, 1);
	}
	return (psFormat->uiSectorsPerCluster != 0) && (psFormat->uiSectorsPerCluster <= FAT_FORMAT_MAX_CLUSTER_SECTORS) &&
		((psFormat->uiSectorsPerCluster & (psFormat->uiSectorsPerCluster - 1)) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The sectors of a FAT with an entry for each cluster, and the two before
// the first.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FatTableSectors(SFatFormat* psFormat)
{
	uint32	uiEntrySize;

	uiEntrySize = (psFormat->eType == FAT_FS_TYPE_FAT32) ? 4 : 2;
	return (((psFormat->uiClusters + 2) * uiEntrySize) + psFormat->uiBytesPerSector - 1) / psFormat->uiBytesPerSector;
}


//////////////////////////////////////////////////////////////////////////
//
// The volume's sectors before its clusters.
//
//////////////////////////////////////////////////////////////////////////
static uint32 FatSectorsBeforeClusters(SFatFormat* psFormat)
{
	return psFormat->uiReservedSectors + (FAT_FORMAT_FAT_TABLES * psFormat->uiFatSectors) + psFormat->uiRootDirectorySectors;
}


//////////////////////////////////////////////////////////////////////////
//
// The volume as the whole drive: as many clusters as fit with their FATs.
// False if none do.
//
//////////////////////////////////////////////////////////////////////////
static bool LayOutFatWholeDrive(SFatFormat* psFormat)
{
	uint32	uiSectors;

	if (psFormat->uiTotalSectors <= psFormat->uiReservedSectors + psFormat->uiRootDirectorySectors)
	{
		return false;
	}

	psFormat->uiClusters = (psFormat->uiTotalSectors - psFormat->uiReservedSectors - psFormat->uiRootDirectorySectors) / psFormat->uiSectorsPerCluster;
	psFormat->uiFatSectors = FatTableSectors(psFormat);
	while ((psFormat->uiClusters > 0) && (FatSectorsBeforeClusters(psFormat) + (psFormat->uiClusters * psFormat->uiSectorsPerCluster) > psFormat->uiTotalSectors))
	{
		psFormat->uiClusters--;
		psFormat->uiFatSectors = FatTableSectors(psFormat);
	}

	//Mount works the clusters out from the volume's sectors: it ends before one the FATs have no room for.
	uiSectors = FatSectorsBeforeClusters(psFormat) + ((psFormat->uiClusters + 1) * psFormat->uiSectorsPerCluster) - 1;
	if (psFormat->uiTotalSectors > uiSectors)
	{
		psFormat->uiTotalSectors = uiSectors;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The volume in a partitioned drive.  Its clusters start on a multiple of
// uiAlignment sectors: what is left before them goes to FAT32's reserved
// sectors, or before a FAT16 volume, which has one reserved sector.  False
// if it doesn't fit.
//
//////////////////////////////////////////////////////////////////////////
static bool LayOutFatPartition(SFatFormat* psFormat)
{
	uint32	uiFirstClusterSector;
	uint32	uiSpare;

	for (uiFirstClusterSector = 2 * psFormat->uiAlignment; uiFirstClusterSector < psFormat->uiTotalSectors; uiFirstClusterSector += psFormat->uiAlignment)
	{
		psFormat->uiClusters = (psFormat->uiTotalSectors - uiFirstClusterSector) / psFormat->uiSectorsPerCluster;
		psFormat->uiFatSectors = FatTableSectors(psFormat);
		if (uiFirstClusterSector - psFormat->uiAlignment >= FatSectorsBeforeClusters(psFormat))
		{
			uiSpare = uiFirstClusterSector - psFormat->uiAlignment - FatSectorsBeforeClusters(psFormat);
			psFormat->uiFirstSector = psFormat->uiAlignment;
			if (psFormat->eType == FAT_FS_TYPE_FAT32)
			{
				psFormat->uiReservedSectors += uiSpare;
			}
			else
			{
				psFormat->uiFirstSector += uiSpare;
			}
			psFormat->uiTotalSectors -= psFormat->uiFirstSector;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where everything of the volume goes.  False if it doesn't fit, or its
// clusters are too many or too few for its file system: a FAT volume's is
// known by how many it has.
//
//////////////////////////////////////////////////////////////////////////
static bool LayOutFatVolume(SFatFormat* psFormat)
{
	psFormat->uiReservedSectors = (psFormat->eType == FAT_FS_TYPE_FAT32) ? 32 : 1;
	psFormat->uiRootDirectorySectors = 0;
	if (psFormat->eType == FAT_FS_TYPE_FAT16)
	{
		psFormat->uiRootDirectorySectors = ((FAT_FORMAT_FAT16_ROOT_ENTRIES * 32) + (psFormat->uiBytesPerSector - 1)) / psFormat->uiBytesPerSector;
	}

	if (!(psFormat->uiAlignment ? LayOutFatPartition(psFormat) : LayOutFatWholeDrive(psFormat)))
	{
		return false;
	}

	if (psFormat->eType == FAT_FS_TYPE_FAT32)
	{
		return psFormat->uiClusters > FAT16_MAX_CLUSTERS;
	}
	return (psFormat->uiClusters > FAT12_MAX_CLUSTERS) && (psFormat->uiClusters <= FAT16_MAX_CLUSTERS);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes auiSector to the volume's sector uiSector.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatVolumeSector(SFatFormat* psFormat, uint32 uiSector)
{
	return psFormat->pcDrive->Write((uint64)psFormat->uiFirstSector + uiSector, psFormat->auiSector);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes uiSectors sectors of zeros to the volume from its sector
// uiSector.  auiSector is left as zeros.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatZeros(SFatFormat* psFormat, uint32 uiSector, uint32 uiSectors)
{
	uint32	uiRun;

	memset(psFormat->auiSector, 0, MAX_SECTOR_LENGTH);
	while (uiSectors > 0)
	{
		if (psFormat->puiZeros)
		{
			uiRun = (uiSectors < FAT_FORMAT_ZERO_SECTORS) ? uiSectors : FAT_FORMAT_ZERO_SECTORS;
			if (!psFormat->pcDrive->Write((uint64)psFormat->uiFirstSector + uiSector, uiRun, psFormat->puiZeros))
			{
				return false;
			}
		}
		else
		{
			uiRun = 1;
			if (!WriteFatVolumeSector(psFormat, uiSector))
			{
				return false;
			}
		}
		uiSector += uiRun;
		uiSectors -= uiRun;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The boot signature a partition table's and a boot sector end with.
//
//////////////////////////////////////////////////////////////////////////
static void SetFatBootSignature(SFatFormat* psFormat)
{
	psFormat->auiSector[510] = 0x55;
	psFormat->auiSector[511] = 0xAA;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the drive's sector 0 as a master boot record with one partition,
// the volume.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatPartitionTable(SFatFormat* psFormat)
{
	SFatPartitionEntry*		psPartitionEntry;

	memset(psFormat->auiSector, 0, MAX_SECTOR_LENGTH);
	psPartitionEntry = (SFatPartitionEntry*)&psFormat->auiSector[FAT_PARTITION_TABLE_OFFSET];
	psPartitionEntry->uiPartitionType = (psFormat->eType == FAT_FS_TYPE_FAT32) ? FAT_PARTITION_TYPE_FAT32_LBA : FAT_PARTITION_TYPE_FAT16_LBA;
	psPartitionEntry->uiFirstCylinderHeadSectorSector[0] = 0xFE;		//Not given: these types go by their LBAs.
	psPartitionEntry->uiFirstCylinderHeadSectorSector[1] = 0xFF;
	psPartitionEntry->uiFirstCylinderHeadSectorSector[2] = 0xFF;
	psPartitionEntry->uiLastCylinderHeadSectorSector[0] = 0xFE;
	psPartitionEntry->uiLastCylinderHeadSectorSector[1] = 0xFF;
	psPartitionEntry->uiLastCylinderHeadSectorSector[2] = 0xFF;
	psPartitionEntry->uiLBAFirstSector = psFormat->uiFirstSector;
	psPartitionEntry->uiTotalSectors = psFormat->uiTotalSectors;
	SetFatBootSignature(psFormat);
	return psFormat->pcDrive->Write(0, psFormat->auiSector);
}


//////////////////////////////////////////////////////////////////////////
//
// The BIOS parameter block's fields that only FAT32 or only FAT16 has.
//
//////////////////////////////////////////////////////////////////////////
static void SetFat32ParameterBlock(SFatFormat* psFormat, SFatBIOSParameterBlock* psBPB)
{
	psBPB->uiTotalSectorsFat32 = psFormat->uiTotalSectors;
	psBPB->uFatEx.sFat32.uiBootSignature = 0x29;
	psBPB->uFatEx.sFat32.uiFATSzFat32 = psFormat->uiFatSectors;
	psBPB->uFatEx.sFat32.uiRootCluster = FAT_FORMAT_ROOT_CLUSTER;
	psBPB->uFatEx.sFat32.uiFileSystemInformation = FAT_FORMAT_INFO_SECTOR;
	psBPB->uFatEx.sFat32.uiBackupBootSector = FAT_FORMAT_BACKUP_BOOT_SECTOR;
	psBPB->uFatEx.sFat32.uiVolumeID = (uint32)time(NULL);
	memcpy(psBPB->uFatEx.sFat32.szVolumeLabel, "NO NAME    ", 11);
	memcpy(psBPB->uFatEx.sFat32.szFileSystemType, "FAT32   ", 8);
	SetFatVolumeLabel(psBPB->uFatEx.sFat32.szVolumeLabel, psFormat->szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SetFat16ParameterBlock(SFatFormat* psFormat, SFatBIOSParameterBlock* psBPB)
{
	if (psFormat->uiTotalSectors > 0xFFFF)
	{
		psBPB->uiTotalSectorsFat32 = psFormat->uiTotalSectors;
	}
	else
	{
		psBPB->uiTotalSectorsFat16 = psFormat->uiTotalSectors;
	}
	psBPB->uiRootEntryCount = FAT_FORMAT_FAT16_ROOT_ENTRIES;
	psBPB->uiFATSzFat16 = psFormat->uiFatSectors;
	psBPB->uFatEx.sFat16.uiBootSignature = 0x29;
	psBPB->uFatEx.sFat16.uiVolumeID = (uint32)time(NULL);
	memcpy(psBPB->uFatEx.sFat16.szVolumeLabel, "NO NAME    ", 11);
	memcpy(psBPB->uFatEx.sFat16.szFileSystemType, "FAT     ", 8);
	SetFatVolumeLabel(psBPB->uFatEx.sFat16.szVolumeLabel, psFormat->szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the volume's boot sector, and FAT32's copy of it.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatBootSector(SFatFormat* psFormat)
{
	SFatBIOSParameterBlock*		psBPB;

	memset(psFormat->auiSector, 0, MAX_SECTOR_LENGTH);
	psBPB = (SFatBIOSParameterBlock*)psFormat->auiSector;
	memcpy(psBPB->szOEMName, "FAT32LIB", 8);
	psBPB->uiJumpInstrustion[0] = 0xEB;
	psBPB->uiJumpInstrustion[2] = 0x90;
	psBPB->uiNumHeads = 1;
	psBPB->uiNumHiddenSectors = psFormat->uiFirstSector;
	psBPB->uiMediaType = FAT_FORMAT_MEDIA_TYPE;
	psBPB->uiNumFileAllocationTables = FAT_FORMAT_FAT_TABLES;
	psBPB->uiBytsPerSector = psFormat->uiBytesPerSector;
	psBPB->uiReservedSectorCount = psFormat->uiReservedSectors;
	psBPB->uiSectorsPerCluster = psFormat->uiSectorsPerCluster;
	if (psFormat->eType == FAT_FS_TYPE_FAT32)
	{
		SetFat32ParameterBlock(psFormat, psBPB);
	}
	else
	{
		SetFat16ParameterBlock(psFormat, psBPB);
	}
	SetFatBootSignature(psFormat);
	return WriteFatVolumeSector(psFormat, 0) &&
		((psFormat->eType != FAT_FS_TYPE_FAT32) || WriteFatVolumeSector(psFormat, FAT_FORMAT_BACKUP_BOOT_SECTOR));
}


//////////////////////////////////////////////////////////////////////////
//
// Writes FAT32's file system information sector: every cluster but the
// root directory's is free.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFat32InfoSector(SFatFormat* psFormat)
{
	SFatFileSystemInfo*		psFileSystemInfo;

	memset(psFormat->auiSector, 0, MAX_SECTOR_LENGTH);
	psFileSystemInfo = (SFatFileSystemInfo*)psFormat->auiSector;
	psFileSystemInfo->uiLeadSignature = FAT_FILE_SYSTEM_INFO_LEAD;
	psFileSystemInfo->uiStructSignature = FAT_FILE_SYSTEM_INFO_STRUCT;
	psFileSystemInfo->uiNumFreeClusters = psFormat->uiClusters - 1;
	psFileSystemInfo->uiNextFreeCluster = FAT_FORMAT_ROOT_CLUSTER;
	psFileSystemInfo->uiTrailSignature = FAT_FILE_SYSTEM_INFO_TRAIL;
	return WriteFatVolumeSector(psFormat, FAT_FORMAT_INFO_SECTOR);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the FATs: zeros but for the two entries before the first
// cluster's, and FAT32's root directory's.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatTables(SFatFormat* psFormat)
{
	uint32	uiTable;
	uint32	uiFirst;

	for (uiTable = 0; uiTable < FAT_FORMAT_FAT_TABLES; uiTable++)
	{
		memset(psFormat->auiSector, 0, MAX_SECTOR_LENGTH);
		if (psFormat->eType == FAT_FS_TYPE_FAT32)
		{
			((uint32*)psFormat->auiSector)[0] = (FAT32_EOC & 0x0FFFFF00) | FAT_FORMAT_MEDIA_TYPE;
			((uint32*)psFormat->auiSector)[1] = FAT32_EOC;
			((uint32*)psFormat->auiSector)[FAT_FORMAT_ROOT_CLUSTER] = FAT32_EOC;
		}
		else
		{
			((uint16*)psFormat->auiSector)[0] = (FAT16_EOC & 0xFF00) | FAT_FORMAT_MEDIA_TYPE;
			((uint16*)psFormat->auiSector)[1] = FAT16_EOC;
		}
		uiFirst = psFormat->uiReservedSectors + (uiTable * psFormat->uiFatSectors);
		if (!WriteFatVolumeSector(psFormat, uiFirst) || !WriteFatZeros(psFormat, uiFirst + 1, psFormat->uiFatSectors - 1))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the root directory, FAT16's own sectors or FAT32's cluster: zeros
// but for the volume label's entry, the first.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatRootDirectory(SFatFormat* psFormat)
{
	SFatRawDirectoryEntry*	psEntry;
	uint32					uiFirst;
	uint32					uiSectors;

	uiFirst = psFormat->uiReservedSectors + (FAT_FORMAT_FAT_TABLES * psFormat->uiFatSectors);
	uiSectors = psFormat->uiRootDirectorySectors;
	if (psFormat->eType == FAT_FS_TYPE_FAT32)
	{
		uiFirst += (FAT_FORMAT_ROOT_CLUSTER - 2) * psFormat->uiSectorsPerCluster;		//The first cluster is number 2.
		uiSectors = psFormat->uiSectorsPerCluster;
	}

	if (!WriteFatZeros(psFormat, uiFirst + 1, uiSectors - 1))
	{
		return false;
	}

	psEntry = (SFatRawDirectoryEntry*)psFormat->auiSector;
	psEntry->uEntry.sFatRawCommon.uiAttributes = FAT_ATTR_VOLUME_ID;
	FatSetCreateDateTime(psEntry);
	psEntry->uEntry.sFatRawCommon.uiModifyDate = psEntry->uEntry.sFatRawCommon.uiCreateDate;
	psEntry->uEntry.sFatRawCommon.uiModifyTime = psEntry->uEntry.sFatRawCommon.uiCreateTime;
	psEntry->uEntry.sFatRawCommon.uiAccessDate = psEntry->uEntry.sFatRawCommon.uiCreateDate;
	psEntry->uEntry.sFatRawCommon.uiCreateTimeTenths = 0;
	SetFatVolumeLabel((char*)psEntry->uEntry.sFatRawCommon.szShortName, psFormat->szLabel);		//In capitals, as the boot sector's.
	return WriteFatVolumeSector(psFormat, uiFirst);
}


//////////////////////////////////////////////////////////////////////////
//
// FatFormat, or (bPartition) FatFormatPartitioned.  Nothing is written
// unless the volume can be made.
//
//////////////////////////////////////////////////////////////////////////
static EFatCode FatFormatDrive(EFatFileSystemType e_type, const char* const sz_label, uint32 uiSectorsPerCluster, CFileDrive* device, bool bPartition)
{
	SFatFormat	sFormat;
	bool		bResult;

	if (!IsValidFatVolumeLabel(sz_label))
	{
		return FAT_INVALID_VOLUME_LABEL;
	}

	//Each sector is made in auiSector, and Mount takes no other size either.
	if ((device->GetSectorSize() < MIN_SECTOR_LENGTH) || (device->GetSectorSize() > MAX_SECTOR_LENGTH))
	{
		return FAT_SECTOR_SIZE_NOT_SUPPORTED;
	}

	sFormat.pcDrive = device;
	sFormat.szLabel = sz_label;
	sFormat.eType = e_type;
	sFormat.uiBytesPerSector = device->GetSectorSize();
	sFormat.uiSectorsPerCluster = uiSectorsPerCluster;
	//A volume counts its sectors in 32 bits.
	sFormat.uiTotalSectors = (device->GetTotalSectors() > 0xFFFFFFFF) ? 0xFFFFFFFF : (uint32)device->GetTotalSectors();
	sFormat.uiFirstSector = 0;
	sFormat.uiAlignment = 0;
	if (bPartition)
	{
		sFormat.uiAlignment = ((sFormat.uiTotalSectors < FAT_PARTITION_LARGE_SECTORS) ? FAT_PARTITION_SMALL_ALIGNMENT : FAT_PARTITION_LARGE_ALIGNMENT) / sFormat.uiBytesPerSector;
		if (sFormat.uiTotalSectors <= sFormat.uiAlignment)
		{
			return FAT_INVALID_FORMAT_PARAMETERS;
		}
	}
	if (!ChooseFatFileSystem(&sFormat) || !LayOutFatVolume(&sFormat))
	{
		return FAT_INVALID_FORMAT_PARAMETERS;
	}

	sFormat.puiZeros = (uint8*)malloc((size)(FAT_FORMAT_ZERO_SECTORS * sFormat.uiBytesPerSector));
	if (sFormat.puiZeros)
	{
		memset(sFormat.puiZeros, 0, (size)(FAT_FORMAT_ZERO_SECTORS * sFormat.uiBytesPerSector));
	}
	bResult = (!bPartition || WriteFatPartitionTable(&sFormat)) &&
		WriteFatBootSector(&sFormat) &&
		((sFormat.eType != FAT_FS_TYPE_FAT32) || WriteFat32InfoSector(&sFormat)) &&
		WriteFatTables(&sFormat) &&
		WriteFatRootDirectory(&sFormat);
	free(sFormat.puiZeros);
	return bResult ? FAT_SUCCESS : FAT_CANNOT_WRITE_MEDIA;
}


//////////////////////////////////////////////////////////////////////////
//
// Formats the whole drive as one volume, without a partition table.
//
//////////////////////////////////////////////////////////////////////////
EFatCode FatFormat(EFatFileSystemType e_type, const char* const sz_label, uint32 uiSectorsPerCluster, CFileDrive* device)
{
	return FatFormatDrive(e_type, sz_label, uiSectorsPerCluster, device, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Formats the drive with a partition table and one volume in it, its
// clusters on a multiple of FAT_PARTITION_SMALL_ALIGNMENT or _LARGE_.
//
//////////////////////////////////////////////////////////////////////////
EFatCode FatFormatPartitioned(EFatFileSystemType e_type, const char* const sz_label, uint32 uiSectorsPerCluster, CFileDrive* device)
{
	return FatFormatDrive(e_type, sz_label, uiSectorsPerCluster, device, true);
}

