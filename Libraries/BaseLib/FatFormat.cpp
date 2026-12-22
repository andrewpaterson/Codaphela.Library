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
#include <string.h>
#include "FileDrive.h"
#include "FatFile.h"
#include "FatTime.h"
#include "FatFilenameHelper.h"
#include "StringHelper.h"
#include "FatFormat.h"


//Where a partitioned drive's volume is put, as SdFat's SD card formatter (BU16 and BU32) does: its clusters start on a multiple of
//64KB on a drive smaller than 2GB, or of 4MB on a bigger one, so a cluster isn't split between two of a card's erase
//blocks.
#define FAT_PARTITION_SMALL_ALIGNMENT	((uint32)0x10000)		//Bytes.
#define FAT_PARTITION_LARGE_ALIGNMENT	((uint32)0x400000)
#define FAT_PARTITION_LARGE_SECTORS		((uint32)0x400000)		//2GB of 512 byte sectors.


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
uint8 FatCalculateClusterSize(uint8 ui_type, uint32 uiTotalSectors, char c_fs_type)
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
// most, none a control character or one a short name can't have (nor a
// full stop: a label has no extension).
//
//////////////////////////////////////////////////////////////////////////
static bool IsValidFatVolumeLabel(const char* szVolumeLabel)
{
	size	i;

	for (i = 0; szVolumeLabel[i] != '\0'; i++)
	{
		if ((i == 11) || (szVolumeLabel[i] == '.') || IsIllegalFilenameCharacter(szVolumeLabel[i]))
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
void SetFatVolumeLabel(char* szDestination, const char* szVolumeLabel)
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
//
//////////////////////////////////////////////////////////////////////////
void CalcuateFatTableSizeInSectorsAndNumberOfClusters(uint32* puiNoOfClusters, uint32* puiFatTableSizeInSectors, EFatFileSystemType e_type, uint32 uiBytesPerSector, uint32 uiNoOfReservedSectors, uint32 uiNoOfFatTables, uint32 uiTotalSectors, uint32 uiSectorsPerCluster)
{
	// calculate the FAT table size (ignoring the fact that it won't fit
	// since we're allocating all disk space to clusters
	for (;;)
	{
		switch (e_type)
		{
		case FAT_FS_TYPE_FAT16:
			{
				*puiFatTableSizeInSectors = (((*puiNoOfClusters + 2) * 2) + uiBytesPerSector - 1) / uiBytesPerSector;
				break;
			}
		case FAT_FS_TYPE_FAT32:
			{
				*puiFatTableSizeInSectors = (((*puiNoOfClusters + 2) * 4) + uiBytesPerSector - 1) / uiBytesPerSector;
				break;
			}
		default:
			break;
		}

		// if the FAT table fits then we're done
		if (uiNoOfReservedSectors + (*puiFatTableSizeInSectors * uiNoOfFatTables) + (*puiNoOfClusters * uiSectorsPerCluster) <= uiTotalSectors)
		{
			break;
		}

		(*puiNoOfClusters)--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a volume goes on a partitioned drive of uiTotalSectors: its first
// sector, its reserved sectors (given the fewest it can have), its FATs'
// size and its clusters.  The clusters start on a multiple of uiAlignment
// sectors: what is left before them goes to FAT32's reserved sectors, or
// before a FAT16 volume, which has one reserved sector.  False if it
// doesn't fit.
//
//////////////////////////////////////////////////////////////////////////
static bool CalculateFatPartitionLayout(uint32* puiFirstSector, uint32* puiNoOfReservedSectors, uint32* puiFatTableSizeInSectors, uint32* puiNoOfClusters, EFatFileSystemType e_type, uint32 uiBytesPerSector, uint32 uiNoOfFatTables, uint32 uiRootDirectorySectors, uint32 uiTotalSectors, uint32 uiSectorsPerCluster, uint32 uiAlignment)
{
	uint32	uiFirstClusterSector;
	uint32	uiEntrySize;
	uint32	uiNeeded;
	uint32	uiSpare;

	uiEntrySize = (e_type == FAT_FS_TYPE_FAT32) ? 4 : 2;
	for (uiFirstClusterSector = 2 * uiAlignment; uiFirstClusterSector < uiTotalSectors; uiFirstClusterSector += uiAlignment)
	{
		*puiNoOfClusters = (uiTotalSectors - uiFirstClusterSector) / uiSectorsPerCluster;
		*puiFatTableSizeInSectors = (((*puiNoOfClusters + 2) * uiEntrySize) + uiBytesPerSector - 1) / uiBytesPerSector;
		uiNeeded = *puiNoOfReservedSectors + (*puiFatTableSizeInSectors * uiNoOfFatTables) + uiRootDirectorySectors;
		if (uiFirstClusterSector - uiAlignment >= uiNeeded)
		{
			uiSpare = uiFirstClusterSector - uiAlignment - uiNeeded;
			*puiFirstSector = uiAlignment;
			if (e_type == FAT_FS_TYPE_FAT32)
			{
				*puiNoOfReservedSectors += uiSpare;
			}
			else
			{
				*puiFirstSector += uiSpare;
			}
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes sector 0 as a master boot record with one partition, the volume
// of uiTotalSectors at uiFirstSector.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFatPartitionTable(CFileDrive* device, EFatFileSystemType e_type, uint32 uiFirstSector, uint32 uiTotalSectors, uint8* puiBuffer)
{
	SFatPartitionEntry*		psPartitionEntry;

	memset(puiBuffer, 0, MAX_SECTOR_LENGTH);
	psPartitionEntry = (SFatPartitionEntry*)&puiBuffer[FAT_PARTITION_TABLE_OFFSET];
	psPartitionEntry->uiPartitionType = (e_type == FAT_FS_TYPE_FAT32) ? FAT_PARTITION_TYPE_FAT32_LBA : FAT_PARTITION_TYPE_FAT16_LBA;
	psPartitionEntry->uiFirstCylinderHeadSectorSector[0] = 0xFE;		//Not given: these types go by their LBAs.
	psPartitionEntry->uiFirstCylinderHeadSectorSector[1] = 0xFF;
	psPartitionEntry->uiFirstCylinderHeadSectorSector[2] = 0xFF;
	psPartitionEntry->uiLastCylinderHeadSectorSector[0] = 0xFE;
	psPartitionEntry->uiLastCylinderHeadSectorSector[1] = 0xFF;
	psPartitionEntry->uiLastCylinderHeadSectorSector[2] = 0xFF;
	psPartitionEntry->uiLBAFirstSector = uiFirstSector;
	psPartitionEntry->uiTotalSectors = uiTotalSectors;
	puiBuffer[510] = 0x55;
	puiBuffer[511] = 0xAA;
	return device->Write(0, puiBuffer);
}


//////////////////////////////////////////////////////////////////////////
//
// FatFormat, or (bPartition) FatFormatPartitioned.
//
//////////////////////////////////////////////////////////////////////////
static EFatCode FatFormatDrive(EFatFileSystemType e_type, const char* const sz_label, uint32 uiSectorsPerCluster, CFileDrive* device, bool bPartition)
{
	bool						bSuccess;
	uint32						i;
	uint32						c;
	uint32						uiTotalSectors;			//The drive's, then the volume's.
	uint32						uiAlignment;
	uint32						uiFirstSector;			//The volume's.
	uint32						uiFirstFatSector;
	uint32						uiFirstDataSector;		//FAT16's root directory, or cluster 2.
	uint32						root_dir_sectors;
	uint32						uiFatTableSizeInSectors = 0;

	uint32						backup_boot_sector;
	uint32						uiFileSystemInfoSector;
	uint32						no_of_root_entries;
	uint32						uiBytesPerSector;
	uint32						uiNoOfReservedSectors;
	uint32						root_cluster;
	uint32						uiNoOfClusters;
	uint32						uiNoOfFatTables;
	uint8						media_type;
	uint32						root_entry_sector;
	uint32						root_entry_offset = 0;

	SFatBIOSParameterBlock*		bpb;
	SFatFileSystemInfo*			psFileSystemInfo;
	SFatRawDirectoryEntry*		psEntry;

	uint8						uiBuffer[MAX_SECTOR_LENGTH];

	if (!IsValidFatVolumeLabel(sz_label))
	{
		return FAT_INVALID_VOLUME_LABEL;
	}

	memset(uiBuffer, 0, MAX_SECTOR_LENGTH);

	// get the total capacity of the storage device in bytes.
	media_type = 0xF8;
	uiFileSystemInfoSector = 1;
	uiNoOfFatTables = 2;
	backup_boot_sector = 6;
	root_cluster = 2;
	uiTotalSectors = (uint32)device->GetTotalSectors();
	uiBytesPerSector = device->GetSectorSize();
	uiFirstSector = 0;
	uiAlignment = 0;
	if (bPartition)
	{
		uiAlignment = ((uiTotalSectors < FAT_PARTITION_LARGE_SECTORS) ? FAT_PARTITION_SMALL_ALIGNMENT : FAT_PARTITION_LARGE_ALIGNMENT) / uiBytesPerSector;
		if (uiTotalSectors <= uiAlignment)
		{
			return FAT_INVALID_FORMAT_PARAMETERS;
		}
	}

	// if the user didn't specify a file system type find the most appropriate one.
	if (e_type == FAT_FS_TYPE_UNSPECIFIED)
	{
		// if the user specifies a cluster size he/she must also
		// specify a file system type. Also we can only calculate cluster
		// size for drives with a 512 bytes sector
		if (uiSectorsPerCluster || uiBytesPerSector != 0x200)
		{
			return FAT_INVALID_FORMAT_PARAMETERS;
		}

		// FAT16 (FAT12 isn't supported), else FAT32.
		uiSectorsPerCluster = FatCalculateClusterSize(FAT_FS_TYPE_FAT16, uiTotalSectors - uiAlignment, 0);

		if (uiSectorsPerCluster)
		{
			e_type = FAT_FS_TYPE_FAT16;
		}
		else
		{
			uiSectorsPerCluster = FatCalculateClusterSize(FAT_FS_TYPE_FAT32, uiTotalSectors - uiAlignment, 0);

			if (uiSectorsPerCluster)
			{
				e_type = FAT_FS_TYPE_FAT32;
			}
		}
	}

	// if we don't have a valid fs type return error (FAT12 isn't supported)
	if (e_type < FAT_FS_TYPE_FAT16 || e_type > FAT_FS_TYPE_FAT32)
	{
		return FAT_INVALID_FORMAT_PARAMETERS;
	}

	// if we don't have a cluster size try to get one
	if (!uiSectorsPerCluster)
	{
		// if sector size is not 512 bytes user must specify cluster size
		if (uiSectorsPerCluster || uiBytesPerSector != 0x200)
		{
			return FAT_INVALID_FORMAT_PARAMETERS;
		}
		uiSectorsPerCluster = FatCalculateClusterSize(e_type, uiTotalSectors - uiAlignment, 1);
	}

	// if we still don't have it return error
	if (!uiSectorsPerCluster)
	{
		return FAT_INVALID_FORMAT_PARAMETERS;
	}

	// calculate no of root entries and reserved sectors
	no_of_root_entries = (e_type == FAT_FS_TYPE_FAT32) ? 0 : 512;
	uiNoOfReservedSectors = (e_type == FAT_FS_TYPE_FAT32) ? 32 : 1;

	// calculate the count of clusters on the volume without accounting
	// for the space that will be used by the FAT tables
	root_dir_sectors = ((no_of_root_entries * 32) + (uiBytesPerSector - 1)) / uiBytesPerSector;
	if (bPartition)
	{
		if (!CalculateFatPartitionLayout(&uiFirstSector, &uiNoOfReservedSectors, &uiFatTableSizeInSectors, &uiNoOfClusters, e_type, uiBytesPerSector, uiNoOfFatTables, root_dir_sectors, uiTotalSectors, uiSectorsPerCluster, uiAlignment))
		{
			return FAT_INVALID_FORMAT_PARAMETERS;
		}
		uiTotalSectors -= uiFirstSector;
	}
	else
	{
		uiNoOfClusters = (uiTotalSectors - uiNoOfReservedSectors - root_dir_sectors) / uiSectorsPerCluster;

		CalcuateFatTableSizeInSectorsAndNumberOfClusters(&uiNoOfClusters, &uiFatTableSizeInSectors, e_type, uiBytesPerSector, uiNoOfReservedSectors, uiNoOfFatTables, uiTotalSectors, uiSectorsPerCluster);
	}
	uiFirstFatSector = uiFirstSector + uiNoOfReservedSectors;
	uiFirstDataSector = uiFirstFatSector + (uiNoOfFatTables * uiFatTableSizeInSectors);

	// check that the filesystem type/cluster size supplied is correct.
	switch (e_type)
	{
	case FAT_FS_TYPE_FAT16:
		{
			if (uiNoOfClusters > FAT16_MAX_CLUSTERS || uiNoOfClusters < (FAT12_MAX_CLUSTERS + 1))
			{
				return FAT_INVALID_FORMAT_PARAMETERS;
			}
			break;
		}
	case FAT_FS_TYPE_FAT32:
		{
			if (uiNoOfClusters < (FAT16_MAX_CLUSTERS + 1))
			{
				return FAT_INVALID_FORMAT_PARAMETERS;
			}
			break;
		}
	default:
		break;
	}

	root_cluster = 3;

	// calculate the offset of the cluster's FAT entry within it's sector
	// note: when we hit get past the end of the current sector entry_offset
	// will roll back to zero
	switch (e_type)
	{
	case FAT_FS_TYPE_FAT16:
		root_entry_offset = root_cluster * ((uint32)2);
		break;

	case FAT_FS_TYPE_FAT32:
		root_entry_offset = root_cluster * ((uint32)4);
		break;
	default:
		break;
	}

	root_entry_sector = (root_entry_offset / uiBytesPerSector);
	root_entry_offset = (root_entry_offset % uiBytesPerSector) / 4;

	if (bPartition)
	{
		bSuccess = WriteFatPartitionTable(device, e_type, uiFirstSector, uiTotalSectors, uiBuffer);
		if (!bSuccess)
		{
			return FAT_CANNOT_WRITE_MEDIA;
		}
		memset(uiBuffer, 0, MAX_SECTOR_LENGTH);
	}

	// set common Bios Parameter Block (BPB) fields.
	bpb = (SFatBIOSParameterBlock*)uiBuffer;

	memcpy(bpb->szOEMName, "FAT32LIB", 8);
	bpb->uiJumpInstrustion[0] = 0xEB;
	bpb->uiJumpInstrustion[1] = 0x00;
	bpb->uiJumpInstrustion[2] = 0x90;
	bpb->uiNumHeads = 0x1;
	bpb->uiNumHiddenSectors = uiFirstSector;
	bpb->uiSectorsPerTrack = 0;
	bpb->uiMediaType = media_type;
	bpb->uiNumFileAllocationTables = uiNoOfFatTables;
	bpb->uiBytsPerSector = uiBytesPerSector;
	bpb->uiRootEntryCount = no_of_root_entries;
	bpb->uiReservedSectorCount = uiNoOfReservedSectors;
	bpb->uiSectorsPerCluster = uiSectorsPerCluster;
	bpb->uiTotalSectorsFat16 = (e_type == FAT_FS_TYPE_FAT32 || uiTotalSectors > 0xFFFF) ? 0 : uiTotalSectors;
	bpb->uiTotalSectorsFat32 = (e_type == FAT_FS_TYPE_FAT32 || uiTotalSectors > 0xFFFF) ? uiTotalSectors : 0;
	bpb->uiFATSzFat16 = (e_type == FAT_FS_TYPE_FAT32) ? 0 : uiFatTableSizeInSectors;

	if (e_type == FAT_FS_TYPE_FAT32)
	{
		// set FAT32 specific fields
		bpb->uFatEx.sFat32.uiDriverNumber = 0;
		bpb->uFatEx.sFat32.uiReserved1 = 0;
		bpb->uFatEx.sFat32.uiBootSignature = 0x29;
		bpb->uFatEx.sFat32.uiFATSzFat32 = uiFatTableSizeInSectors;
		bpb->uFatEx.sFat32.uiExtendedFlags = 0;
		bpb->uFatEx.sFat32.uiFileSystemVersion = 0;
		bpb->uFatEx.sFat32.uiRootCluster = root_cluster;
		bpb->uFatEx.sFat32.uiFileSystemInformation = uiFileSystemInfoSector;
		bpb->uFatEx.sFat32.uiBackupBootSector = backup_boot_sector;
		bpb->uFatEx.sFat32.uiVolumeID = (uint32)time(NULL);
		memset(bpb->uFatEx.sFat32.auiReserved, 0, 12);
		memcpy(bpb->uFatEx.sFat32.szVolumeLabel, "NO NAME    ", 11);
		memcpy(bpb->uFatEx.sFat32.szFileSystemType, "FAT32   ", 8);

		SetFatVolumeLabel(bpb->uFatEx.sFat32.szVolumeLabel, sz_label);
	}
	else
	{
		// set FAT16 specific fields
		bpb->uFatEx.sFat16.uiDriverNumber = 0;
		bpb->uFatEx.sFat16.uiReserved1 = 0;
		bpb->uFatEx.sFat16.uiBootSignature = 0x29;
		bpb->uFatEx.sFat16.uiVolumeID = (uint32)time(NULL);
		memcpy(bpb->uFatEx.sFat16.szVolumeLabel, "NO NAME    ", 11);
		memcpy(bpb->uFatEx.sFat16.szFileSystemType, "FAT     ", 8);

		// set the volume label
		SetFatVolumeLabel(bpb->uFatEx.sFat16.szVolumeLabel, sz_label);
	}

	// set the boot sector signature
	uiBuffer[510] = 0x55;
	uiBuffer[511] = 0xAA;
	bpb = 0;

	// write boot sector to the volume's first sector
	bSuccess = device->Write(uiFirstSector, uiBuffer);
	if (!bSuccess)
	{
		return FAT_CANNOT_WRITE_MEDIA;
	}

	// if this is a FAT32 volume write a backup of boot sector
	// and FSInfo structure
	if (e_type == FAT_FS_TYPE_FAT32)
	{
		// write a copy of the boot sector to sector # uiBackupBootSector
		bSuccess = device->Write(uiFirstSector + backup_boot_sector, uiBuffer);
		if (!bSuccess)
		{
			return FAT_CANNOT_WRITE_MEDIA;
		}

		// initialize the FSInfo structure
		psFileSystemInfo = (SFatFileSystemInfo*)uiBuffer;
		memset(uiBuffer, 0, MAX_SECTOR_LENGTH);
		psFileSystemInfo->uiLeadSignature = FAT_FILE_SYSTEM_INFO_LEAD;
		psFileSystemInfo->uiStructSignature = FAT_FILE_SYSTEM_INFO_STRUCT;
		psFileSystemInfo->uiNumFreeClusters = uiNoOfClusters - 1;
		psFileSystemInfo->uiNextFreeCluster = 3;
		psFileSystemInfo->uiTrailSignature = FAT_FILE_SYSTEM_INFO_TRAIL;
		psFileSystemInfo = 0;

		// write the FSInfo structor to sector # uiFileSystemInformation
		bSuccess = device->Write(uiFirstSector + uiFileSystemInfoSector, uiBuffer);
		if (!bSuccess)
		{
			return FAT_CANNOT_READ_MEDIA;
		}
	}

	for (c = 0; c < uiNoOfFatTables; c++)
	{
		// zero out the FAT table and set the entries for clusters 0 and 1
		// start by zeroing the whole uiBuffer
		memset(uiBuffer, 0, MAX_SECTOR_LENGTH);

		// loop through each sector on the fat
		for (i = 0; i < uiFatTableSizeInSectors; i++)
		{
			if (!i)
			{
				// if this is the 1st sector of the FAT set the values for
				// clusters 0 and 1
				if (e_type == FAT_FS_TYPE_FAT16)
				{
					((uint16*)uiBuffer)[0] = (FAT16_EOC & 0xFF00) | media_type;
					((uint16*)uiBuffer)[1] = FAT16_EOC;
				}
				else
				{
					((uint32*)uiBuffer)[0] = (FAT32_EOC & 0x0FFFFF00) | media_type;
					((uint32*)uiBuffer)[1] = FAT32_EOC;
				}
			}
			if (i == root_entry_sector && e_type == FAT_FS_TYPE_FAT32)
			{
				((uint32*)uiBuffer)[root_entry_offset] = FAT32_EOC;
			}

			// write the sector to all the FAT tables
			bSuccess = device->Write(uiFirstFatSector + i + ((uint64)c * uiFatTableSizeInSectors), uiBuffer);
			if (!bSuccess)
			{
				return FAT_CANNOT_WRITE_MEDIA;
			}

			if (i == 0 || i == root_entry_sector)
			{
				memset(uiBuffer, 0, MAX_SECTOR_LENGTH);
			}
		}
	}

	// zero the root directory (or it's 1st cluster in the case of FAT32
	// note: since cluster #2 is located where the root directory would be on
	// a FAT16 volume we can use the same code for both, only far
	// FAT32 we only initialize 1 cluster
	//
	// this is the formula to get the 1st sector of a cluster:
	//
	// ((root_cluster - 2) * uiSectorsPerCluster) + uiNoOfReservedSectors + (uiNoOfFatTables * fatsz) + root_dir_sectors;
	//
	// since we're using cluster 2 as the root cluster and root_dir_sectors == 0 for FAT32 this is equal to:
	//
	// uiNoOfReservedSectors + (uiNoOfFatTables * fatsz)
	//
	// so the address for the root directory is the same on FAT32 and on FAT16 as long as we're
	// using cluster #2
	memset(uiBuffer, 0, MAX_SECTOR_LENGTH);
	c = (e_type == FAT_FS_TYPE_FAT32) ? uiSectorsPerCluster : root_dir_sectors;
	for (i = 1; i < c; i++)
	{
		if (e_type == FAT_FS_TYPE_FAT32)
		{
			//The root cluster's sector i: its first is the volume label's, written below.
			uint32 root_sector = ((root_cluster - 2) * uiSectorsPerCluster) + uiFirstDataSector;
			bSuccess = device->Write(root_sector + i, uiBuffer);
			if (!bSuccess)
			{
				return FAT_CANNOT_WRITE_MEDIA;
			}
		}
		else
		{
			bSuccess = device->Write(uiFirstDataSector + i, uiBuffer);
			if (!bSuccess)
			{
				return FAT_CANNOT_WRITE_MEDIA;
			}

		}
	}

	// initialize the volume label entry
	psEntry = (SFatRawDirectoryEntry*)uiBuffer;
	psEntry->uEntry.sFatRawCommon.uiAttributes = FAT_ATTR_VOLUME_ID;
	psEntry->uEntry.sFatRawCommon.uiFirstClusterHighWord = 0;
	psEntry->uEntry.sFatRawCommon.uiFirstClusterLowWord = 0;
	psEntry->uEntry.sFatRawCommon.uiReserved = 0;
	psEntry->uEntry.sFatRawCommon.uiSize = 0;
	FatSetCreateDateTime(psEntry);
	psEntry->uEntry.sFatRawCommon.uiModifyDate = psEntry->uEntry.sFatRawCommon.uiCreateDate;
	psEntry->uEntry.sFatRawCommon.uiModifyTime = psEntry->uEntry.sFatRawCommon.uiCreateTime;
	psEntry->uEntry.sFatRawCommon.uiAccessDate = psEntry->uEntry.sFatRawCommon.uiCreateDate;
	psEntry->uEntry.sFatRawCommon.uiCreateTimeTenths = 0;

	SetFatVolumeLabel((char*)psEntry->uEntry.sFatRawCommon.szShortName, sz_label);		//In capitals, as the boot sector's.

	// write the volume label entry to the root dir
	if (e_type == FAT_FS_TYPE_FAT32)
	{
		bSuccess = device->Write(((uint64)(root_cluster - 2) * uiSectorsPerCluster) + uiFirstDataSector, uiBuffer);
		if (!bSuccess)
		{
			return FAT_CANNOT_WRITE_MEDIA;
		}
	}
	else
	{
		bSuccess = device->Write(uiFirstDataSector, uiBuffer);
		if (!bSuccess)
		{
			return FAT_CANNOT_WRITE_MEDIA;
		}
	}
	return FAT_SUCCESS;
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

