#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "StringHelper.h"
#include "MemCompare.h"
#include "FatTime.h"
#include "FatFilenameHelper.h"
#include "FatVolume.h"
#include "PointerFunctions.h"


//The W65C816's reading is FatVolumeW65C816.asm: the functions it has are left out here (#ifndef
//__W65C816_ASSEMBLY__ round each), and the rest, the write path, is compiled.


#define READ_SECTOR(c, s) c = mcSectorCache.ReadSector(s); if (!c.IsValid()) { return FAT_CANNOT_READ_MEDIA; }



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::CheckFileAllocationTableLargeEnough(EFatFileSystemType eFileSystem, uint32 uiFatSize, uint32 uiNoOfClusters, uint16 uiBytesPerSector) noexcept
{
	switch (eFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		{
			if (uiFatSize < (((uiNoOfClusters * 2) + uiBytesPerSector - 1) / uiBytesPerSector))
			{
				return false;
			}
			break;
		}
	case FAT_FS_TYPE_FAT32:
		{
			if (uiFatSize < (((uiNoOfClusters * 4) + uiBytesPerSector - 1) / uiBytesPerSector))
			{
				return false;
			}
			break;
		}
	default:
		break;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::CheckSectorsPerClusterIsPowerOfTwo(uint8 uiSectorsPerCluster) noexcept
{
	while (uiSectorsPerCluster != 1)
	{
		if (uiSectorsPerCluster & 1)
		{
			return false;
		}
		uiSectorsPerCluster >>= 1;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The power of two uiSize is (it is one: Mount checks).
//
//////////////////////////////////////////////////////////////////////////
uint8 CFatVolume::PowerOfTwoShift(uint32 uiSize) noexcept
{
	uint8	uiShift;

	uiShift = 0;
	while (((uint32)1 << uiShift) < uiSize)
	{
		uiShift++;
	}
	return uiShift;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::InitialiseVolumeParametersFromBPB(uint8* puiPartitionsTried, SFatBIOSParameterBlock* psBPB, uint32 uiHiddenSectors) noexcept
{
	uint32	uiEntriesPerSector;

	// get all the info we need from BPB.
	muiRootDirectorySectors = ((psBPB->uiRootEntryCount * 32) + (psBPB->uiBytsPerSector - 1)) / psBPB->uiBytsPerSector;
	muiFatSize = (psBPB->uiFATSzFat16) ? psBPB->uiFATSzFat16 : psBPB->uFatEx.sFat32.uiFATSzFat32;
	muiNoOfSectors = (psBPB->uiTotalSectorsFat16) ? psBPB->uiTotalSectorsFat16 : psBPB->uiTotalSectorsFat32;
	muiNoOfDataSectors = muiNoOfSectors - (psBPB->uiReservedSectorCount + (psBPB->uiNumFileAllocationTables * muiFatSize) + muiRootDirectorySectors);
	muiNoOfClusters = muiNoOfDataSectors / psBPB->uiSectorsPerCluster;
	muiBytesPerSector = psBPB->uiBytsPerSector;
	meFileSystem = (muiNoOfClusters <= FAT16_MAX_CLUSTERS) ? FAT_FS_TYPE_FAT16 : FAT_FS_TYPE_FAT32;

	//FAT12 (fewer than 4085 clusters) isn't supported: it isn't mounted.
	if ((muiNoOfClusters <= FAT12_MAX_CLUSTERS) || !CheckFileAllocationTableLargeEnough(meFileSystem, muiFatSize, muiNoOfClusters, muiBytesPerSector))
	{
		(*puiPartitionsTried)++;
		return false;
	}

	//The FAT's first two entries aren't clusters': a cluster it has no entry for isn't used.
	uiEntriesPerSector = muiBytesPerSector / ((meFileSystem == FAT_FS_TYPE_FAT16) ? 2 : 4);
	if (muiFatSize <= (muiNoOfClusters + 1) / uiEntriesPerSector)
	{
		muiNoOfClusters = muiFatSize * uiEntriesPerSector - 2;
	}

	muiHiddenSectors = uiHiddenSectors;
	muiFirstDataSector = psBPB->uiReservedSectorCount + muiHiddenSectors + (psBPB->uiNumFileAllocationTables * muiFatSize) + muiRootDirectorySectors;
	muiNoOfReservedSectors = psBPB->uiReservedSectorCount + muiHiddenSectors;
	muiNoOfSectorsPerCluster = psBPB->uiSectorsPerCluster;
	muiNoOfFatTables = psBPB->uiNumFileAllocationTables;
	muiFileSystemInfoSector = psBPB->uFatEx.sFat32.uiFileSystemInformation;
	muiBytesPerCluster = (uint32)muiBytesPerSector * muiNoOfSectorsPerCluster;
	muiBytesPerSectorShift = PowerOfTwoShift(muiBytesPerSector);
	muiSectorsPerClusterShift = PowerOfTwoShift(muiNoOfSectorsPerCluster);
	muiBytesPerClusterShift = muiBytesPerSectorShift + muiSectorsPerClusterShift;

	// read the volume label from the boot sector.
	if (meFileSystem == FAT_FS_TYPE_FAT16)
	{
		muiID = psBPB->uFatEx.sFat16.uiVolumeID;
		mszLabel.Kill();
		mszLabel.Init(psBPB->uFatEx.sFat16.szVolumeLabel, 0, 11);
		mszLabel.StripWhitespace();
	}
	else if (meFileSystem == FAT_FS_TYPE_FAT32)
	{
		muiID = psBPB->uFatEx.sFat32.uiVolumeID;
		mszLabel.Kill();
		mszLabel.Init(psBPB->uFatEx.sFat32.szVolumeLabel, 0, 11);
		mszLabel.StripWhitespace();
	}

	// if the volume is FAT32 then copy the root entry's cluster from the uiRootCluster field on the BPB .
	if (meFileSystem == FAT_FS_TYPE_FAT32)
	{
		muiRootCluster = psBPB->uFatEx.sFat32.uiRootCluster;
	}
	else
	{
		muiRootCluster = 0;
	}

	muiRootSector = CalculateRootSector();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindBiosParameterBlock(SFatCache sMBRSector) noexcept
{
	uint32					uiHiddenSectors;
	SFatPartitionEntry*		psPartitionEntry;
	uint8					uiPartitionsTried;
	EFatCode				eResult;
	EFatCode				eRefused;
	bool					bContinue;
	SFatCache				sLBASector;
	uint32					uiFATSector;
	SFatCache				sFATSector;

	eResult = ValidateFatCache(sMBRSector);
	RETURN_ON_FAT_FAILURE(eResult);

	uiHiddenSectors = 0;
	memcpy(&msBPB, sMBRSector.Get(), sizeof(SFatBIOSParameterBlock));

	uiPartitionsTried = 0;
	eRefused = FAT_INVALID_FAT_VOLUME;

	for (;;)
	{
		// if we've already tried to mount the volume as partitionless try to mount the next partition
		if (uiPartitionsTried > 0)
		{
			// if we've already tried all 4 partitions then we're out of luck
			if (uiPartitionsTried > 4)
			{
				return eRefused;
			}

			// the sectors read for the partitions tried may have taken sector 0's (the MBR's) place in the cache
			READ_SECTOR(sMBRSector, 0);
			psPartitionEntry = (SFatPartitionEntry*)(sMBRSector.Get() + FAT_PARTITION_TABLE_OFFSET) + (uiPartitionsTried - 1);

			// remember how many sectors before this partition
			uiHiddenSectors = psPartitionEntry->uiLBAFirstSector;

			// make sure the partition doesn't exceeds the physical boundries of the device
			if (psPartitionEntry->uiLBAFirstSector + psPartitionEntry->uiTotalSectors > mpcDevice->GetTotalSectors() + 1)		//It returns the last sector's number.
			{
				uiPartitionsTried++;
				continue;
			}

			// retrieve the 1st sector of partition; another partition may be a volume if it can't be read
			sLBASector = mcSectorCache.ReadSector(psPartitionEntry->uiLBAFirstSector);
			if (!sLBASector.IsValid())
			{
				eRefused = FAT_CANNOT_READ_MEDIA;
				uiPartitionsTried++;
				continue;
			}

			// set our pointer to the BPB
			memcpy(&msBPB, sLBASector.pvCachedSector, sizeof(SFatBIOSParameterBlock));
		}

		// make sure uiBytsPerSector and uiSectorsPerCluster are valid before we divide by them.
		if (!msBPB.uiBytsPerSector || !msBPB.uiSectorsPerCluster)
		{
			uiPartitionsTried++;
			continue;
		}

		if (!CheckSectorsPerClusterIsPowerOfTwo(msBPB.uiSectorsPerCluster) || ((msBPB.uiBytsPerSector & (msBPB.uiBytsPerSector - 1)) != 0))
		{
			uiPartitionsTried++;
			continue;
		}

		// a sector size outside what this build allows isn't mounted: it may be a partition table's boot code, so the
		// partitions are tried all the same.  A walk of a directory would read past a sector smaller than an entry.
		if ((msBPB.uiBytsPerSector < MIN_SECTOR_LENGTH) || (msBPB.uiBytsPerSector > MAX_SECTOR_LENGTH))
		{
			eRefused = FAT_SECTOR_SIZE_NOT_SUPPORTED;
			uiPartitionsTried++;
			continue;
		}

		bContinue = !InitialiseVolumeParametersFromBPB(&uiPartitionsTried, &msBPB, uiHiddenSectors);
		if (bContinue)
		{
			continue;
		}

		uiFATSector = muiNoOfReservedSectors;
		sFATSector = mcSectorCache.ReadSector(uiFATSector);
		if (!sFATSector.IsValid())
		{
			eRefused = FAT_CANNOT_READ_MEDIA;
			uiPartitionsTried++;
			continue;
		}

		// if the lower byte of the 1st FAT entry is not the same as uiMediaType then this is not a valid volume
		if (sFATSector.Get()[0] != msBPB.uiMediaType)
		{
			uiPartitionsTried++;
			continue;
		}

		return FAT_SUCCESS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::InitialiseVolumeLabel(void) noexcept
{
	EFatCode			eResult;
	EFatCode			eNext;
	SFatQueryState		sQuery;

	sQuery.Init();
	eResult = QueryFirstEntry(0, FAT_ATTR_VOLUME_ID, &sQuery, 1);

	//A label made after files is anywhere in the directory.  If not all of it can be read the volume is mounted without it.
	eNext = eResult;
	while ((eNext == FAT_SUCCESS) && !IsLastDirectoryEntry(sQuery.psCurrentEntryRaw))
	{
		if (sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.uiAttributes == FAT_ATTR_VOLUME_ID)
		{
			mszLabel.Kill();
			mszLabel.Init((char*)sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName, 0, 11);
			mszLabel.StripWhitespace();
			break;
		}
		eNext = QueryNextEntry(&sQuery, true, false);
	}

	sQuery.Kill(GetSectorCache());
	return eResult;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::Mount(CFileDrive* pcDevice) noexcept
{
	SFatCache	sMBRSector;
	EFatCode	eResult;
	uint8		uiFatCopies;
	uint8		uiFatInUse;

	mcSectorCache.Init(pcDevice, 3);
	mszLabel.Init();

	//Not mounted until the BIOS parameter block is found: unmounting after a mount that fails writes nothing.
	meFileSystem = FAT_FS_TYPE_UNSPECIFIED;
	muiFileSystemInfoSector = 0xFFFFFFFF;
	mpcDevice = pcDevice;

	READ_SECTOR(sMBRSector, 0);

	eResult = FindBiosParameterBlock(sMBRSector);
	if (eResult != FAT_SUCCESS)
	{
		meFileSystem = FAT_FS_TYPE_UNSPECIFIED;		//What was refused may have set it.
		return eResult;
	}

	//Every copy of the FAT is written, unless a FAT32 volume says only one of them is, and which: that one is read too.
	uiFatCopies = muiNoOfFatTables;
	if ((meFileSystem == FAT_FS_TYPE_FAT32) && (msBPB.uFatEx.sFat32.uiExtendedFlags & FAT32_ONE_FAT_WRITTEN))
	{
		uiFatCopies = 1;
		uiFatInUse = (uint8)(msBPB.uFatEx.sFat32.uiExtendedFlags & FAT32_FAT_IN_USE);
		if (uiFatInUse < muiNoOfFatTables)
		{
			muiNoOfReservedSectors += uiFatInUse * muiFatSize;
		}
	}
	mcSectorCache.SetFats(muiNoOfReservedSectors, muiFatSize, uiFatCopies);

	eResult = InitialiseVolumeLabel();
	if (eResult != FAT_SUCCESS)
	{
		meFileSystem = FAT_FS_TYPE_UNSPECIFIED;		//Where its information sector is isn't worked out yet, nor what goes in it.
		return eResult;
	}

	//What is known of the free clusters without a FAT32 file system info sector (a FAT16 volume has none): no cluster
	//to start looking from, and all but one taken as free.  They were left as whatever the volume's memory held.
	muiNextFreeCluster = 0xFFFFFFFF;
	muiTotalFreeClusters = muiNoOfClusters - 1;

	// if we find a valid FatFileSystemInfo structure we'll use it
	if ((meFileSystem == FAT_FS_TYPE_FAT32) && (muiFileSystemInfoSector > 0) && (muiFileSystemInfoSector != 0xFFFFFFFF))
	{
		eResult = InitialiseFat32FileSystemInfo();
		if (eResult != FAT_SUCCESS)
		{
			meFileSystem = FAT_FS_TYPE_UNSPECIFIED;
			return eResult;
		}
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes what is cached to the drive (FAT32's free cluster count too)
// and lets the volume go.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::Unmount(void) noexcept
{
	SFatFileSystemInfo*		psFileSystemInfo;
	EFatCode				eResult;
	SFatCache				sBuffer;

	eResult = FAT_SUCCESS;
	if ((meFileSystem == FAT_FS_TYPE_FAT32) && (muiFileSystemInfoSector != 0) && (muiFileSystemInfoSector != 0xFFFFFFFF))
	{
		sBuffer = ReadSector(muiFileSystemInfoSector);
		if (sBuffer.IsValid())
		{
			psFileSystemInfo = (SFatFileSystemInfo*)sBuffer.Get();

			psFileSystemInfo->uiNextFreeCluster = GetNextFreeCluster();
			psFileSystemInfo->uiNumFreeClusters = GetTotalFreeClusters();
			psFileSystemInfo->uiLeadSignature = FAT_FILE_SYSTEM_INFO_LEAD;
			psFileSystemInfo->uiStructSignature = FAT_FILE_SYSTEM_INFO_STRUCT;
			psFileSystemInfo->uiTrailSignature = FAT_FILE_SYSTEM_INFO_TRAIL;

			DirtySector(sBuffer);
		}
		else
		{
			eResult = FAT_CANNOT_READ_MEDIA;
		}
	}

	//Every file system's changed sectors (a FAT16 root directory's entries among them) go to the drive.
	if (Flush() != FAT_SUCCESS)
	{
		eResult = FAT_CANNOT_WRITE_MEDIA;
	}

	//The volume is let go whether or not they did: its callers have no more use for it.
	mszLabel.Kill();
	if (!mcSectorCache.Kill() && (eResult == FAT_SUCCESS))
	{
		eResult = FAT_NO_CACHE_LOCK;
	}
	return eResult;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::InitialiseFat32FileSystemInfo(void) noexcept
{
	SFatFileSystemInfo*	psFileSystemInfo;
	SFatCache			sInfoSector;

	muiFileSystemInfoSector = muiHiddenSectors + muiFileSystemInfoSector;

	READ_SECTOR(sInfoSector, muiFileSystemInfoSector);

	psFileSystemInfo = (SFatFileSystemInfo*)sInfoSector.Get();

	if (psFileSystemInfo->uiLeadSignature == FAT_FILE_SYSTEM_INFO_LEAD && psFileSystemInfo->uiStructSignature == FAT_FILE_SYSTEM_INFO_STRUCT && psFileSystemInfo->uiTrailSignature == FAT_FILE_SYSTEM_INFO_TRAIL)
	{
		muiNextFreeCluster = psFileSystemInfo->uiNextFreeCluster;

		if (psFileSystemInfo->uiNumFreeClusters < muiNoOfClusters)
		{
			muiTotalFreeClusters = psFileSystemInfo->uiNumFreeClusters;
		}
		else
		{
			muiTotalFreeClusters = muiNoOfClusters - 1;
		}
	}
	else
	{
		muiNextFreeCluster = 0xFFFFFFFF;
		muiTotalFreeClusters = muiNoOfClusters - 1;
	}
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::Flush(void) noexcept
{
	bool	bSuccess;

	bSuccess = mcSectorCache.Flush();
	if (!bSuccess)
	{
		return FAT_CANNOT_WRITE_MEDIA;
	}
	else
	{
		return FAT_SUCCESS;
	}
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::QueryFirstEntry(SFatRawDirectoryEntry* psDirectoryEntry, uint8 attributes, SFatQueryState* psQuery, bool bBufferLocked) noexcept
{
	uint32		uiFirstSector;
	EFatCode	eResult;

	psQuery->auiLongFilename[0] = 0;

	if ((psDirectoryEntry != NULL) && !(psDirectoryEntry->uEntry.sFatRawCommon.uiAttributes & FAT_ATTR_DIRECTORY))
	{
		return FAT_NOT_A_DIRECTORY;		//An empty file has no first cluster either.
	}

	if ((psDirectoryEntry == NULL) ||
		(psDirectoryEntry->uEntry.sFatRawCommon.uiFirstClusterHighWord == 0 && psDirectoryEntry->uEntry.sFatRawCommon.uiFirstClusterLowWord == 0))
	{
		psQuery->uiCurrentCluster = GetRootCluster();
		uiFirstSector = GetRootSector();
	}
	else
	{
		psQuery->uiCurrentCluster = GetFirstClusterFromFatEntry(psDirectoryEntry, meFileSystem == FAT_FS_TYPE_FAT32);

		uiFirstSector = CalculateFirstSectorOfCluster(psQuery->uiCurrentCluster);
	}

	//The sector a walk of another directory left it in, which psDirectoryEntry may have been in, isn't kept locked.
	psQuery->Kill(GetSectorCache());

	psQuery->sBuffer = ReadSector(uiFirstSector, true);
	if (!psQuery->sBuffer.IsValid())
	{
		return FAT_CANNOT_READ_MEDIA;
	}
	if (!psQuery->Lock(uiFirstSector))
	{
		return FAT_NO_CACHE_LOCK;
	}

	psQuery->psFirstEntryRaw = (SFatRawDirectoryEntry*)psQuery->sBuffer.Get();
	psQuery->psCurrentEntryRaw = (SFatRawDirectoryEntry*)psQuery->sBuffer.Get();

	psQuery->uiAttributes = attributes;
	psQuery->uiCurrentSector = 0;

	eResult = QueryNextEntry(psQuery, bBufferLocked, true);
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The long name entry's 13 characters (its sequence's) go into the query's
// long name as they are, byte by byte: 5 then 6 then 2.  The 20th entry
// (characters 247 on) only has room for 9.
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::SetQueryLongFilenamePart(SFatQueryState* psQuery) noexcept
{
	uint8*	puiDest;

	puiDest = (uint8*)&psQuery->auiLongFilename[(psQuery->uiSequence - 1) * 13];
	memcpy(puiDest, psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.auiChars1, 10);
	if (psQuery->uiSequence < 20)
	{
		memcpy(&puiDest[10], psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.auiChars2, 12);
		memcpy(&puiDest[22], psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.auiChars3, 4);
	}
	else
	{
		memcpy(&puiDest[10], psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.auiChars2, 8);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The query is past the directory's last sector: its current entry is the
// query's own empty one (the directory's last entry, in the sector cache,
// is left alone).
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::EndQuery(SFatQueryState* psQuery) noexcept
{
	memset(&psQuery->sEndEntry, 0, sizeof(SFatRawDirectoryEntry));
	psQuery->psCurrentEntryRaw = &psQuery->sEndEntry;
	return FAT_SHORT_NAME_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindNextRawDirectoryEntrySectorInCluster(uint32* puiSector, SFatQueryState* psQuery) noexcept
{
	fatEntry	uiFat;
	EFatCode	eResult;

	eResult = GetNextClusterEntry(psQuery->uiCurrentCluster, &uiFat);
	RETURN_ON_FAT_FAILURE(eResult);

	//A chain that goes round has no end: the walk ends after as much as a directory can have.
	if (FatIsEOFEntry(uiFat) || ((((uint32)psQuery->uiCurrentSector + 1) << muiBytesPerSectorShift) >= FAT_MAX_DIRECTORY_SIZE))
	{
		return EndQuery(psQuery);
	}

	psQuery->uiCurrentCluster = uiFat;
	psQuery->uiCurrentSector++;

	*puiSector = CalculateQuerySector(psQuery);
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::IsRootDirectoryCluster(uint32 uiDirectoryCluster) noexcept
{
	return uiDirectoryCluster == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindNextRawDirectoryEntryCluster(uint32* puiSector, SFatQueryState* psQuery) noexcept
{
	psQuery->uiCurrentSector++;

	if (IsRootDirectoryCluster(psQuery->uiCurrentCluster) && (psQuery->uiCurrentSector == GetRootDirectorySectors()))
	{
		return EndQuery(psQuery);
	}

	*puiSector = CalculateQuerySector(psQuery);
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindNextRawDirectoryEntry(SFatQueryState* psQuery) noexcept
{
	uint32		uiSector;
	uint32		uiPreviousSector;
	EFatCode	eResult;

	if (psQuery->psCurrentEntryRaw == &psQuery->sEndEntry)
	{
		return FAT_SHORT_NAME_FOUND;
	}

	eResult = ValidateFatCache(psQuery->sBuffer);
	RETURN_ON_FAT_FAILURE(eResult);

	if (((uintptr_t)psQuery->psCurrentEntryRaw - (uintptr_t)psQuery->psFirstEntryRaw) == (uint32)GetSectorSize() - 0x20)
	{
		//Only the sector the query is in stays locked (the one it leaves is unlocked once the next is read).
		uiPreviousSector = CalculateQuerySector(psQuery);

		if ((psQuery->uiCurrentCluster > 0) && (((psQuery->uiCurrentSector + 1) & (NumSectorsPerCluster() - 1)) == 0))
		{
			eResult = FindNextRawDirectoryEntrySectorInCluster(&uiSector, psQuery);
			RETURN_ON_FAT_FAILURE(eResult);
		}
		else
		{
			eResult = FindNextRawDirectoryEntryCluster(&uiSector, psQuery);
			RETURN_ON_FAT_FAILURE(eResult);
		}

		eResult = ValidateFatCache(psQuery->sBuffer);
		RETURN_ON_FAT_FAILURE(eResult);

		// read the next sector into the query buffer
		psQuery->sBuffer = ReadSector(uiSector, true);
		if (!psQuery->sBuffer.IsValid())
		{
			return FAT_CANNOT_READ_MEDIA;
		}
		if (!psQuery->Lock(uiSector))
		{
			return FAT_NO_CACHE_LOCK;
		}
		psQuery->Unlock(uiPreviousSector, GetSectorCache());

		psQuery->psFirstEntryRaw = (SFatRawDirectoryEntry*)psQuery->sBuffer.Get();
		psQuery->psCurrentEntryRaw = (SFatRawDirectoryEntry*)psQuery->sBuffer.Get();
	}
	else
	{
		psQuery->psCurrentEntryRaw++;
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::IsFreeDirectoryEntry(SFatRawDirectoryEntry* psEntry) noexcept
{
	return *psEntry->uEntry.sFatRawCommon.szShortName == FAT_DELETED_ENTRY || IsLastDirectoryEntry(psEntry);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::IsLastDirectoryEntry(SFatRawDirectoryEntry* psEntry) noexcept
{
	return *psEntry->uEntry.sFatRawCommon.szShortName == '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::ProcessQueryLongFileNameEntry(SFatQueryState* psQuery) noexcept
{
	if (psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiSequence & FAT_FIRST_LFN_ENTRY)
	{
		psQuery->uiSequence = (psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiSequence ^ FAT_FIRST_LFN_ENTRY) + 1;
		psQuery->uiChecksum = psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiChecksum;

		//The entries fill the name up to their last's end (sequence * 13): the end is all that needs a 0 (the name is
		//read up to its first 0).
		if ((psQuery->uiSequence - 1) * 13 <= FAT_MAX_FILENAME)
		{
			psQuery->auiLongFilename[(psQuery->uiSequence - 1) * 13] = 0;
		}
	}

	//A sequence past the 20th entry (a broken entry) would put its characters past the end of the name, and one of 0 before
	//its start.
	if ((psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiSequence & (0xFF ^ FAT_FIRST_LFN_ENTRY)) != 0 &&
		psQuery->uiChecksum == psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiChecksum &&
		(psQuery->uiSequence == (psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiSequence & (0xFF ^ FAT_FIRST_LFN_ENTRY)) + 1) &&
		(psQuery->uiSequence <= FAT_MAX_LFN_ENTRIES + 1))
	{
		psQuery->uiSequence = psQuery->psCurrentEntryRaw->uEntry.sFatRawLongFileName.uiSequence & (0xFF ^ FAT_FIRST_LFN_ENTRY);
		SetQueryLongFilenamePart(psQuery);
	}
	else
	{
		psQuery->uiChecksum = 0;
		psQuery->uiSequence = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::ConstructQueryLongFileNameFromShortName(SFatQueryState* psQuery) noexcept
{
	::ConstructFatLongFileNameFromShortName(psQuery->auiLongFilename, (char*)psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName, psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiReserved & FAT_LOWERCASE_BASENAME, psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiReserved & FAT_LOWERCASE_EXTENSION);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::QueryNextEntry(SFatQueryState* psQuery, bool bBufferLocked, bool bFirstEntry) noexcept
{
	bool		bPass;
	EFatCode	eResult;

	do
	{
		if (!bFirstEntry)
		{
			eResult = FindNextRawDirectoryEntry(psQuery);
			if (eResult == FAT_SHORT_NAME_FOUND)
			{
				return FAT_SUCCESS;
			}
			else if (eResult != FAT_SUCCESS)
			{
				return eResult;
			}
		}
		else
		{
			bFirstEntry = false;
		}

		if (psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiAttributes == FAT_ATTR_LONG_NAME && !IsFreeDirectoryEntry(psQuery->psCurrentEntryRaw))
		{
			ProcessQueryLongFileNameEntry(psQuery);
			bPass = (psQuery->uiAttributes == FAT_ATTR_LONG_NAME);
		}
		else
		{
			if (psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName[0] == FAT_DELETED_ENTRY)
			{
				psQuery->uiSequence = 0;
			}
			bPass =
				(!(psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiAttributes & FAT_ATTR_HIDDEN) || (psQuery->uiAttributes & FAT_ATTR_HIDDEN)) &&
				(!(psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiAttributes & FAT_ATTR_SYSTEM) || (psQuery->uiAttributes & FAT_ATTR_SYSTEM)) &&
				(!(psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiAttributes & FAT_ATTR_VOLUME_ID) || (psQuery->uiAttributes & FAT_ATTR_VOLUME_ID));
		}
	}
	while (!IsLastDirectoryEntry(psQuery->psCurrentEntryRaw) && (!bPass || psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName[0] == FAT_DELETED_ENTRY));

	if (psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName[0] != '\0')
	{
		//The long name belongs to this entry if all its parts (down to sequence 1) came just before it.
		if ((psQuery->uiSequence != 1) || (psQuery->uiChecksum != FatLongEntryChecksum((char*)psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName)))
		{
			psQuery->auiLongFilename[0] = 0;
		}
	}

	if (psQuery->auiLongFilename[0] == 0 && (psQuery->psCurrentEntryRaw->uEntry.sFatRawCommon.uiReserved & (FAT_LOWERCASE_EXTENSION | FAT_LOWERCASE_BASENAME)))
	{
		ConstructQueryLongFileNameFromShortName(psQuery);
	}

	psQuery->uiSequence = 0;
	psQuery->uiChecksum = 0;
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::GetNextClusterEntry(uint32 uiCurrentCluster, fatEntry* puiNextCluster) noexcept
{
	uint32		uiFirstClusterSector;
	uint32		uiOffsetInSector;
	EFatCode	eResult;

	CalculateFATIndexAndOffset(&uiOffsetInSector, uiCurrentCluster, &uiFirstClusterSector);

	eResult = ReadFatEntry(uiOffsetInSector, uiCurrentCluster, uiFirstClusterSector, puiNextCluster);
	return eResult;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::AllocateClusters(uint32 uiClustersNeeded, uint32 uiCluster, uint32* puiNewClusterInVolume, uint32 uiPreviousCluster) noexcept
{
	uint32		uiPageSize;
	EFatCode	eResult;

	uiPageSize = GetPageSize();

	if (uiPageSize > NumSectorsPerCluster())
	{
		uint32 uiClustersPerPage = SectorsToClusters(uiPageSize);

		if (uiClustersNeeded % uiClustersPerPage > 0)
		{
			uiClustersNeeded += uiClustersPerPage - (uiClustersNeeded % uiClustersPerPage);
		}

		if ((uiClustersNeeded % uiClustersPerPage) != 0)
		{
			return FAT_UNKNOWN_ERROR;
		}

		*puiNewClusterInVolume = AllocateDataClusterEx(uiClustersNeeded, false, uiPageSize, &eResult, uiPreviousCluster);
		if (eResult != FAT_SUCCESS)
		{
			return eResult;
		}
	}
	else
	{
		*puiNewClusterInVolume = AllocateDataCluster(uiClustersNeeded, false, &eResult, uiPreviousCluster);
		if (eResult != FAT_SUCCESS)
		{
			return eResult;
		}
	}

	return FAT_SUCCESS;
}


/////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::AllocateDirectoryCluster(SFatRawDirectoryEntry* parent, EFatCode* peResult) noexcept
{
	return AllocateClusters(parent, 1, true, 1, peResult, GetEndOfClusterMarker());
}


/////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::AllocateDataCluster(uint32 uiClusterCount, bool bEraseCluster, EFatCode* peResult, uint32 uiPreviousCluster) noexcept
{
	return AllocateClusters(NULL, uiClusterCount, bEraseCluster, 1, peResult, uiPreviousCluster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::AllocateDataClusterEx(uint32 uiClusterCount, bool bEraseCluster, uint32 uiPageSize, EFatCode* peResult, uint32 uiPreviousCluster) noexcept
{
	return AllocateClusters(NULL, uiClusterCount, bEraseCluster, uiPageSize, peResult, uiPreviousCluster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::FindNextPageCluster(uint32 uiPageSize, uint32 uiCluster, uint16 uiStep) noexcept
{
	uint32	uiSector;
	uint16	uiStepCount;

	if (NumSectorsPerCluster() < uiPageSize)
	{
		uiStepCount = 0;
		uiSector = CalculateFirstSectorOfCluster(uiCluster);
		while (uiSector % uiPageSize && uiStepCount < uiStep)
		{
			uiCluster++;
			uiStepCount++;
			uiSector = CalculateFirstSectorOfCluster(uiCluster);
		}
	}
	return uiCluster;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
fatEntry CFatVolume::GetEndOfClusterMarker(void) const noexcept
{
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		return FAT16_EOC;

	case FAT_FS_TYPE_FAT32:
		return FAT32_EOC;
	default:
		break;
	}

	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
fatEntry CFatVolume::GetBadClusterMarker(void) const noexcept
{
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		return FAT16_BAD_CLUSTER;

	case FAT_FS_TYPE_FAT32:
		return FAT32_BAD_CLUSTER;
	default:
		break;
	}

	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
fatEntry CFatVolume::GetClusterEntryMask(void) const noexcept
{
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		return FAT16_CLUSTER_MASK;

	case FAT_FS_TYPE_FAT32:
		return FAT32_CLUSTER_MASK;
	default:
		break;
	}

	return 0;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::GetEntryCluster(SFatRawDirectoryEntry* psEntry) noexcept
{
	fatEntry	uiClusterEntryMask;
	fatEntry	uiEntry;

	uiClusterEntryMask = GetClusterEntryMask();

	uiEntry = psEntry->uEntry.sFatRawCommon.uiFirstClusterLowWord | (uint32)psEntry->uEntry.sFatRawCommon.uiFirstClusterHighWord << 16;
	uiEntry &= uiClusterEntryMask;

	return uiEntry;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::HasNextFreeCluser(void) const noexcept
{
	if (muiNextFreeCluster != 0xFFFFFFFF)
	{
		if (muiNextFreeCluster <= muiNoOfClusters + 1)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatVolume::CalculateClusterStepSize(uint32 uiPageSize) noexcept
{
	// find the step between clusters allocated on page boundaries
	if (NumSectorsPerCluster() < uiPageSize)
	{
		return (uint16)(SectorsToClusters(uiPageSize));
	}
	else
	{
		return 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::EraseClusterContents(uint32 uiCluster) noexcept
{
	return ZeroSectors(CalculateFirstSectorOfCluster(uiCluster), NumSectorsPerCluster());
}


//////////////////////////////////////////////////////////////////////////
//
// Zeros for a directory's sectors, written through the sector cache: a drive's
// erase needn't leave zeros (an SD card's doesn't), and the cache may hold what
// one of them had before.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::ZeroSectors(uint32 uiFirstSector, uint32 uiNumSectors) noexcept
{
	SFatCache	sBuffer;
	uint32		i;

	for (i = 0; i < uiNumSectors; i++)
	{
		READ_SECTOR(sBuffer, uiFirstSector + i);
		memset(sBuffer.Get(), 0, GetSectorSize());
		DirtySector(sBuffer);
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::InitialiseDottyDirectoryEntry(SFatRawDirectoryEntry* psEntries, const char* sz, uint32 uiCluster) noexcept
{
	psEntries->uEntry.sFatRawCommon.szShortName[0x0] = sz[0];
	psEntries->uEntry.sFatRawCommon.szShortName[0x1] = sz[1];
	psEntries->uEntry.sFatRawCommon.szShortName[0x2] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x3] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x4] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x5] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x6] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x7] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x8] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0x9] = ' ';
	psEntries->uEntry.sFatRawCommon.szShortName[0xA] = ' ';
	psEntries->uEntry.sFatRawCommon.uiAttributes = FAT_ATTR_DIRECTORY;
	psEntries->uEntry.sFatRawCommon.uiSize = 0x0;
	psEntries->uEntry.sFatRawCommon.uiReserved = 0;
	psEntries->uEntry.sFatRawCommon.uiFirstClusterLowWord = (uint16)uiCluster;
	psEntries->uEntry.sFatRawCommon.uiFirstClusterHighWord = (uint16)(uiCluster >> 16);
	FatSetCreateDateTime(psEntries);
	psEntries->uEntry.sFatRawCommon.uiModifyDate = psEntries->uEntry.sFatRawCommon.uiCreateDate;
	psEntries->uEntry.sFatRawCommon.uiModifyTime = psEntries->uEntry.sFatRawCommon.uiCreateTime;
	psEntries->uEntry.sFatRawCommon.uiAccessDate = psEntries->uEntry.sFatRawCommon.uiCreateDate;
	psEntries->uEntry.sFatRawCommon.uiCreateTimeTenths = 0xc6;
}


//////////////////////////////////////////////////////////////////////////
//
// The cluster a directory in psParent has in its ".." entry: psParent's
// first, or 0 for the root directory, on FAT32 (where it has a cluster) too.
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::GetDotDotCluster(SFatRawDirectoryEntry* psParent) noexcept
{
	uint32	uiCluster;

	uiCluster = GetEntryCluster(psParent);
	return (uiCluster == GetRootCluster()) ? 0 : uiCluster;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::InitializeDirectoryCluster(SFatRawDirectoryEntry* psDirectoryParent, uint32 uiCluster) noexcept
{
	SFatRawDirectoryEntry*	psEntries;
	SFatCache				sBuffer;
	uint32					uiSector;

	uiSector = CalculateFirstSectorOfCluster(uiCluster);

	READ_SECTOR(sBuffer, uiSector);

	psEntries = (SFatRawDirectoryEntry*)sBuffer.Get();

	memset(psEntries, 0, GetSectorSize());

	InitialiseDottyDirectoryEntry(psEntries, ". ", uiCluster);

	psEntries++;

	InitialiseDottyDirectoryEntry(psEntries, "..", GetDotDotCluster(psDirectoryParent));
	DirtySector(sBuffer);

	return ZeroSectors(uiSector + 1, NumSectorsPerCluster() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::InitialiseAllocatedFatCluster(SFatRawDirectoryEntry* psParentDirectory, uint32 uiCluster, bool bZero) noexcept
{
	EFatCode	eResult;

	// if we're allocating a cluster for a directory then initialize it properly
	if (psParentDirectory)
	{
		eResult = InitializeDirectoryCluster(psParentDirectory, uiCluster);
		RETURN_ON_FAT_FAILURE(eResult);
	}
	else
	{
		if (bZero)
		{
			eResult = EraseClusterContents(uiCluster);
			RETURN_ON_FAT_FAILURE(eResult);
		}
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// Past the last cluster: the search for free clusters goes round to cluster 2,
// once.  Started there, or round already, there are no more.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::WrapAllocate(uint32 uiStartCluster, bool* pbWrappedAround, uint32* puiClusterIndex, uint32* puiOffsetInSector, uint32* puiFirstClusterSector) noexcept
{
	if ((uiStartCluster <= 2) || *pbWrappedAround)
	{
		return FAT_INSUFFICIENT_DISK_SPACE;
	}

	*puiClusterIndex = 2;
	*pbWrappedAround = true;
	CalculateFATIndexAndOffset(puiOffsetInSector, *puiClusterIndex, puiFirstClusterSector);
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// Frees the chain of new clusters starting at uiFirstCluster (0 for none), as
// not all that was wanted could be had, and ends the chain of uiPreviousCluster
// (a file's last, or the end of chain marker) as it was.
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::AbandonClusters(uint32 uiFirstCluster, uint32 uiPreviousCluster) noexcept
{
	if (uiFirstCluster == 0)
	{
		return;
	}

	if (!FatIsEOFEntry(uiPreviousCluster))
	{
		SetClusterEntry(uiPreviousCluster, GetEndOfClusterMarker());
	}
	FreeChain(uiFirstCluster);
	SetNextFreeCluster(uiFirstCluster);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::WriteFat16Entry(uint32 uiOffsetInSector, uint32 uiPreviousOffset, uint32 uiCluster, uint32 uiSector, uint32 uiPreviousSector, fatEntry uiLastFatEntry) noexcept
{
	SFatCache	sBuffer;
	uint8*		puiBuffer;

	READ_SECTOR(sBuffer, uiSector);
	puiBuffer = sBuffer.Get();

	*((uint16*)&puiBuffer[uiOffsetInSector]) = FAT16_EOC;
	DirtySector(sBuffer);

	if (uiLastFatEntry != FAT16_EOC)
	{
		READ_SECTOR(sBuffer, uiPreviousSector);
		puiBuffer = sBuffer.Get();

		*((uint16*)&puiBuffer[uiPreviousOffset]) = (uint16)uiCluster;
		DirtySector(sBuffer);
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::WriteFat32Entry(uint32 uiOffsetInSector, uint32 uiLastEntryOffset, uint32 uiClusterIndexInTable, uint32 uiSector, uint32 uiPreviousSector, fatEntry uiLastFatEntry) noexcept
{
	SFatCache	sBuffer;
	uint8*		puiBuffer;

	READ_SECTOR(sBuffer, uiSector);
	puiBuffer = sBuffer.Get();

	//The top four bits aren't the cluster's: FAT32 has them kept.
	*((uint32*)&puiBuffer[uiOffsetInSector]) = (*((uint32*)&puiBuffer[uiOffsetInSector]) & (~FAT32_CLUSTER_MASK)) | FAT32_EOC;
	DirtySector(sBuffer);

	// if this is not the 1st cluster allocated update the last one to link to this one
	if (uiLastFatEntry != FAT32_EOC)
	{
		READ_SECTOR(sBuffer, uiPreviousSector);
		puiBuffer = sBuffer.Get();

		// update the last entry to point to this one
		*((uint32*)&puiBuffer[uiLastEntryOffset]) = (*((uint32*)&puiBuffer[uiLastEntryOffset]) & (~FAT32_CLUSTER_MASK)) | (uiClusterIndexInTable & FAT32_CLUSTER_MASK);
		DirtySector(sBuffer);
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::WriteAllocatedFatEntry(uint32 uiClusterIndexInTable, uint32 uiOffsetInSector, uint32 uiSector, fatEntry uiPreviousFatEntry, uint32 uiPreviousSector, uint32 uiPreviousEntryOffset) noexcept
{
	// maintain the count of free cluster and the next cluster that may be free.
	SetNextFreeCluster(uiClusterIndexInTable + 1);
	SetTotalFreeClusters(GetTotalFreeClusters() - 1);

	// mark the FAT as the the new 1st link of the cluster chain (or the end of the chain if we're only allocating 1 cluster)
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		{
			return WriteFat16Entry(uiOffsetInSector, uiPreviousEntryOffset, uiClusterIndexInTable, uiSector, uiPreviousSector, uiPreviousFatEntry);
		}
	case FAT_FS_TYPE_FAT32:
		{
			return WriteFat32Entry(uiOffsetInSector, uiPreviousEntryOffset, uiClusterIndexInTable, uiSector, uiPreviousSector, uiPreviousFatEntry);
		}
	default:
		break;
	}

	return FAT_UNKNOWN_ERROR;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::AllocateClusters(SFatRawDirectoryEntry* psParentDirectory, uint32 uiClusterCount, bool bEraseCluster, uint32 uiPageSize, EFatCode* peResult, uint32 uiPreviousCluster) noexcept
{
	uint32		uiFirstClusterSector;
	uint32		uiCurrentSector;
	fatEntry	uiCluster;
	uint32		uiOffsetInSector = 0;
	fatEntry	uiLastClusterIndex;
	fatEntry	uiFatEntry;
	uint32		uiFirstEmptyCluster;
	uint32		uiLastClusterSector;
	uint32		uiLastEntryOffset;
	uint32		uiStartCluster;
	bool		bWrappedAround;
	uint16		uiClusterStep;

	if ((uiClusterCount > 1) && (psParentDirectory != NULL))
	{
		*peResult = FAT_UNKNOWN_ERROR;
		return 0;
	}

	if (uiClusterCount == 0)
	{
		*peResult = FAT_UNKNOWN_ERROR;
		return 0;
	}

	uiCluster = 2;
	uiFirstEmptyCluster = 0;

	if (HasNextFreeCluser())
	{
		uiCluster = GetNextFreeCluster();
	}

	uiClusterStep = CalculateClusterStepSize(uiPageSize);
	uiCluster = FindNextPageCluster(uiPageSize, uiCluster, uiClusterStep);

	if (!FatIsEOFEntry(uiPreviousCluster))
	{
		CalculateFATIndexAndOffset(&uiLastEntryOffset, uiPreviousCluster, &uiLastClusterSector);
	}
	else
	{
		uiLastClusterSector = 0;
		uiLastEntryOffset = 0;
	}

	CalculateFATIndexAndOffset(&uiOffsetInSector, uiCluster, &uiFirstClusterSector);

	uiStartCluster = uiCluster;
	uiLastClusterIndex = uiPreviousCluster;

	//Once: wrapping round to cluster 2 twice means the volume is full (it was reset each FAT sector, so a full volume
	//wrapped round for ever).
	bWrappedAround = false;
	for (;;)
	{
		uiCurrentSector = uiFirstClusterSector;

		do
		{
			if ((uiCluster > GetNumClusters() + 1))
			{
				*peResult = WrapAllocate(uiStartCluster, &bWrappedAround, &uiCluster, &uiOffsetInSector, &uiFirstClusterSector);
				if (*peResult != FAT_SUCCESS)
				{
					AbandonClusters(uiFirstEmptyCluster, uiPreviousCluster);
					return 0;
				}
				break;
			}

			*peResult = ReadFatEntry(uiOffsetInSector, uiCluster, uiFirstClusterSector, &uiFatEntry);
			if (*peResult != FAT_SUCCESS)
			{
				AbandonClusters(uiFirstEmptyCluster, uiPreviousCluster);
				return 0;
			}

			bool bIsFatFree = IsFreeFat(uiFatEntry);
			if (bIsFatFree)
			{
				if (uiFirstEmptyCluster == 0)
				{
					uiFirstEmptyCluster = uiCluster;
				}

				*peResult = WriteAllocatedFatEntry(uiCluster, uiOffsetInSector, uiFirstClusterSector, uiLastClusterIndex, uiLastClusterSector, uiLastEntryOffset);
				if (*peResult != FAT_SUCCESS)
				{
					AbandonClusters(uiFirstEmptyCluster, uiPreviousCluster);
					return 0;
				}

				uiClusterCount--;

				if (uiClusterCount == 0)
				{
					*peResult = InitialiseAllocatedFatCluster(psParentDirectory, uiCluster, bEraseCluster);
					if (*peResult != FAT_SUCCESS)
					{
						AbandonClusters(uiFirstEmptyCluster, uiPreviousCluster);
						return 0;
					}

					return uiFirstEmptyCluster;
				}

				uiLastClusterIndex = uiCluster;
				uiLastClusterSector = uiFirstClusterSector;
				uiLastEntryOffset = uiOffsetInSector;
			}

			if (uiFirstEmptyCluster == 0)
			{
				uiCluster += uiClusterStep;
			}
			else
			{
				uiCluster++;
			}

			CalculateFATIndexAndOffset(&uiOffsetInSector, uiCluster, &uiFirstClusterSector);

		}
		while (uiCurrentSector == uiFirstClusterSector);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::UpdateDirectoryEntry(SFatDirectoryEntry* psEntry, uint32 uiFirstCluster, uint32 uiNewClusterInVolume, uint32 uiClustersInFile) noexcept
{
	SFatCache	sBuffer;

	if (IsRootDirectoryCluster(uiFirstCluster))  //Why do we only do anything with a zero cluster.  What about other directories?
	{
		psEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterLowWord = (uint16)uiNewClusterInVolume;
		psEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterHighWord = (uint16)(uiNewClusterInVolume >> 16);
		psEntry->sRaw.uEntry.sFatRawCommon.uiAttributes |= FAT_ATTR_ARCHIVE;

		READ_SECTOR(sBuffer, psEntry->uiSectorAddress);

		memcpy(sBuffer.Get() + psEntry->uiSectorOffset, &psEntry->sRaw, sizeof(SFatRawDirectoryEntry));
		DirtySector(sBuffer);
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::SetFat16ClusterEntry(fatEntry uiClusterInVolume, uint32 uiFirstClusterSector, uint16 uiOffsetInSector) noexcept
{
	uint8*		puiBuffer;
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, uiFirstClusterSector);
	puiBuffer = sBuffer.Get();

	*((uint16*)&puiBuffer[uiOffsetInSector]) = (uint16)uiClusterInVolume;
	DirtySector(sBuffer);

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::SetFat32ClusterEntry(fatEntry uiClusterInVolume, uint32 uiFirstClusterSector, uint16 uiOffsetInSector) noexcept
{
	uint8*		puiBuffer;
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, uiFirstClusterSector);
	puiBuffer = sBuffer.Get();

	*((uint32*)&puiBuffer[uiOffsetInSector]) = (*((uint32*)&puiBuffer[uiOffsetInSector]) & (~FAT32_CLUSTER_MASK)) | (uiClusterInVolume & FAT32_CLUSTER_MASK);
	DirtySector(sBuffer);

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::SetClusterEntry(uint32 uiClusterIndex, fatEntry uiClusterInVolume) noexcept
{
	uint32		uiFirstClusterSector;
	uint32		uiOffsetInSector;
	EFatCode	eResult;

	CalculateFATIndexAndOffset(&uiOffsetInSector, uiClusterIndex, &uiFirstClusterSector);

	// set the FAT entry
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		{
			eResult = SetFat16ClusterEntry(uiClusterInVolume, uiFirstClusterSector, uiOffsetInSector);
			return eResult;
		}
	case FAT_FS_TYPE_FAT32:
		{
			eResult = SetFat32ClusterEntry(uiClusterInVolume, uiFirstClusterSector, uiOffsetInSector);
			return eResult;
		}
	default:
		break;
	}

	return FAT_UNKNOWN_ERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::IncreaseFat16ClusterAddress(uint32* puiClusterIndex, uint32 uiSector, uint32 uiOffsetInSector) noexcept
{
	SFatCache	sBuffer;
	uint8*		puiBuffer;

	READ_SECTOR(sBuffer, uiSector);
	puiBuffer = sBuffer.Get();

	*puiClusterIndex = *((uint16*)&puiBuffer[uiOffsetInSector]);
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::IncreaseFat32ClusterAddress(uint32* puiClusterIndex, uint32 uiSector, uint32 uiOffsetInSector) noexcept
{
	SFatCache	sBuffer;
	uint8*		puiBuffer;

	READ_SECTOR(sBuffer, uiSector);
	puiBuffer = sBuffer.Get();

	*puiClusterIndex = *((uint32*)&puiBuffer[uiOffsetInSector]) & FAT32_CLUSTER_MASK;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// SeekByClusterCount on a FAT32 volume: the chain is followed uiClusterCount
// clusters on, each FAT sector read once while the chain stays in it (no
// other sector is read meanwhile, so its cache stays put).
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::SeekFat32ByClusterCount(uint32 uiClusterIndex, uint32 uiClusterCount, uint32* puiNewClusterIndex) noexcept
{
	SFatCache	sBuffer;
	uint8*		puiBuffer;
	uint32		uiEntry;
	uint32		uiSector;
	uint32		uiReadSector;

	puiBuffer = NULL;
	uiReadSector = 0xFFFFFFFF;
	while (uiClusterCount > 0)
	{
		if (uiClusterIndex < 2)
		{
			return FAT_INVALID_CLUSTER;
		}

		uiEntry = uiClusterIndex * 4;
		uiSector = muiNoOfReservedSectors + BytesToSectors(uiEntry);
		if (uiSector != uiReadSector)
		{
			READ_SECTOR(sBuffer, uiSector);
			puiBuffer = sBuffer.Get();
			uiReadSector = uiSector;
		}
		uiClusterIndex = *((uint32*)&puiBuffer[OffsetInSector(uiEntry)]) & FAT32_CLUSTER_MASK;
		if (FatIsEOFEntry(uiClusterIndex))
		{
			return FAT_UNKNOWN_ERROR;
		}
		uiClusterCount--;
	}
	*puiNewClusterIndex = uiClusterIndex;
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::SeekByClusterCount(uint32 uiClusterIndex, uint32 uiClusterCount, uint32* puiNewClusterIndex) noexcept
{
	uint32		uiOffsetInSector;
	uint32		uiFirstClusterSector;
	uint32		uiCurrentSector;
	EFatCode	eResult;

	if (uiClusterCount == 0)
	{
		*puiNewClusterIndex = uiClusterIndex;
		return FAT_SUCCESS;
	}
	if (meFileSystem == FAT_FS_TYPE_FAT32)
	{
		return SeekFat32ByClusterCount(uiClusterIndex, uiClusterCount, puiNewClusterIndex);
	}

	CalculateFATIndexAndOffset(&uiOffsetInSector, uiClusterIndex, &uiFirstClusterSector);

	for (;;)
	{
		uiCurrentSector = uiFirstClusterSector;

		while (uiCurrentSector == uiFirstClusterSector)
		{
			if (uiClusterIndex < 2)
			{
				return FAT_INVALID_CLUSTER;
			}

			switch (meFileSystem)
			{
			case FAT_FS_TYPE_FAT16:
				{
					eResult = IncreaseFat16ClusterAddress(&uiClusterIndex, uiFirstClusterSector, uiOffsetInSector);
					RETURN_ON_FAT_FAILURE(eResult);
					break;
				}
			case FAT_FS_TYPE_FAT32:
				{
					eResult = IncreaseFat32ClusterAddress(&uiClusterIndex, uiFirstClusterSector, uiOffsetInSector);
					RETURN_ON_FAT_FAILURE(eResult);
					break;
				}
			default:
				break;
			}

			if (FatIsEOFEntry(uiClusterIndex))
			{
				return FAT_UNKNOWN_ERROR;
			}

			uiClusterCount--;
			if (uiClusterCount == 0)
			{
				*puiNewClusterIndex = (uint32)uiClusterIndex;
				return FAT_SUCCESS;
			}

			CalculateFATIndexAndOffset(&uiOffsetInSector, uiClusterIndex, &uiFirstClusterSector);
		}
	}
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
FAT_WRITE_ENTRY EFatCode CFatVolume::FreeDirectoryEntry(SFatDirectoryEntry* psEntry) noexcept
{
	uint32		uiCluster;
	EFatCode	eResult;
	SFatCache	sBuffer;

	uiCluster = GetFirstClusterFromFatEntry(&psEntry->sRaw, meFileSystem == FAT_FS_TYPE_FAT32);

	if (uiCluster != 0)
	{
		psEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterLowWord = 0;
		psEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterHighWord = 0;
		psEntry->sRaw.uEntry.sFatRawCommon.uiSize = 0x0;
		FillDirectoryEntryFromRawEntry(psEntry, &psEntry->sRaw);


		READ_SECTOR(sBuffer, psEntry->uiSectorAddress);

		memcpy(sBuffer.Get() + psEntry->uiSectorOffset, &psEntry->sRaw, sizeof(SFatRawDirectoryEntry));
		DirtySector(sBuffer);

		eResult = FreeChain(uiCluster);
		return eResult;
	}
	else
	{
		return FAT_SUCCESS;
	}
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::CalculateFATIndexAndOffset(uint32* puiOffsetInSector, uint32 uiClusterIndex, uint32* puiSector) noexcept
{
	*puiOffsetInSector = CalculateFATEntryIndex(uiClusterIndex);
	*puiSector = GetNoOfReservedSectors() + BytesToSectors(*puiOffsetInSector);
	*puiOffsetInSector = OffsetInSector(*puiOffsetInSector);
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::CalculateFATEntryIndex(uint32 uiClusterIndexInFAT) noexcept
{
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		return uiClusterIndexInFAT * 2;

	case FAT_FS_TYPE_FAT32:
		return uiClusterIndexInFAT * 4;
	default:
		break;
	}

	return 0xFFFFFFFF;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFatCache CFatVolume::ReadSector(uint32 uiFatInfoSector, bool bLock) noexcept
{
	SFatCache sSectorCache;

	sSectorCache = mcSectorCache.ReadSector(uiFatInfoSector);
	if ((sSectorCache.pvCachedSector != NULL) && bLock)
	{
		mcSectorCache.Lock(sSectorCache);
	}
	return sSectorCache;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::DirtySector(SFatCache sCachedSector) noexcept
{
	mcSectorCache.Dirty(sCachedSector);
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CFatVolume::FatLongEntryChecksum(char* szFilename) noexcept
{
	uint16	len;
	uint8	sum = 0;

	for (len = 11; len != 0; len--)
	{
		sum = ((sum & 1) ? 0x80 : 0) + (sum >> 1) + *szFilename++;
	}
	return sum;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::GetPageSize(void) const noexcept
{
	return mpcDevice->GetPageSize();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::FatIsEOFEntry(fatEntry uiFat) noexcept
{
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		return uiFat >= 0xFFF8;

	case FAT_FS_TYPE_FAT32:
		return uiFat >= 0x0FFFFFF8;
	default:
		break;
	}

	return false;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::CalculateRootSector(void) noexcept
{
	if (meFileSystem == FAT_FS_TYPE_FAT32)
	{
		return CalculateFirstSectorOfCluster(muiRootCluster);
	}
	else
	{
		return muiNoOfReservedSectors + (muiNoOfFatTables * muiFatSize);
	}
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::CalculateFirstSectorOfCluster(uint32 uiCluster) noexcept
{
	return (((uiCluster - 2) * muiNoOfSectorsPerCluster) + muiFirstDataSector);
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::ReadFat16Entry(uint32 uiOffsetInSector, uint32 uiSector, fatEntry* puiFatEntry) noexcept
{
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, uiSector);

	*puiFatEntry = *((uint16*)&(sBuffer.Get()[uiOffsetInSector]));
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::ReadFat32Entry(uint32 uiOffsetInSector, uint32 uiSector, fatEntry* puiFatEntry) noexcept
{
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, uiSector);
	*puiFatEntry = *((uint32*)&(sBuffer.Get()[uiOffsetInSector])) & FAT32_CLUSTER_MASK;
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::ReadFatEntry(uint32 uiOffsetInSector, uint32 uiClusterIndex, uint32 uiSector, fatEntry* puiFatEntry) noexcept
{
	EFatCode	eResult;

	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT16:
		{
			eResult = ReadFat16Entry(uiOffsetInSector, uiSector, puiFatEntry);
			break;
		}
	case FAT_FS_TYPE_FAT32:
		{
			eResult = ReadFat32Entry(uiOffsetInSector, uiSector, puiFatEntry);
			break;
		}
	default:
		eResult = FAT_UNKNOWN_ERROR;
		break;
	}
	return eResult;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FreeFat16Chain(uint32* puiFreedClusterIndex, uint32 uiSector, uint32 uiOffsetInSector) noexcept
{
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, uiSector);

	*puiFreedClusterIndex = *((uint16*)&(sBuffer.Get()[uiOffsetInSector]));

	*((uint16*)&(sBuffer.Get()[uiOffsetInSector])) = FREE_FAT;
	DirtySector(sBuffer);

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FreeFat32Chain(uint32* puiFreedClusterIndex, uint32 uiSector, uint32 uiOffsetInSector) noexcept
{
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, uiSector);

	*puiFreedClusterIndex = *((uint32*)&(sBuffer.Get()[uiOffsetInSector])) & FAT32_CLUSTER_MASK;

	*((uint32*)&(sBuffer.Get()[uiOffsetInSector])) &= (~FAT32_CLUSTER_MASK);
	DirtySector(sBuffer);

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FreeChain(uint32 uiClusterIndex) noexcept
{
	EFatCode	eResult;
	uint32		uiOffsetInSector;
	uint32		uiFirstClusterSector;
	uint32		uiCurrentSector;

	CalculateFATIndexAndOffset(&uiOffsetInSector, uiClusterIndex, &uiFirstClusterSector);

	for (;;)
	{
		uiCurrentSector = uiFirstClusterSector;

		while (uiCurrentSector == uiFirstClusterSector)
		{
			//One past the volume's last has no entry: what is there is the next FAT's, a directory's or a file's.
			if ((uiClusterIndex < 2) || (uiClusterIndex > muiNoOfClusters + 1))
			{
				return FAT_INVALID_CLUSTER;
			}

			switch (meFileSystem)
			{
			case FAT_FS_TYPE_FAT16:
				{
					eResult = FreeFat16Chain(&uiClusterIndex, uiFirstClusterSector, uiOffsetInSector);
					RETURN_ON_FAT_FAILURE(eResult);
					break;
				}
			case FAT_FS_TYPE_FAT32:
				{
					eResult = FreeFat32Chain(&uiClusterIndex, uiFirstClusterSector, uiOffsetInSector);
					RETURN_ON_FAT_FAILURE(eResult);
					break;
				}
			default:
				break;
			}

			SetTotalFreeClusters(GetTotalFreeClusters() + 1);

			if (FatIsEOFEntry(uiClusterIndex))
			{
				return FAT_SUCCESS;
			}

			CalculateFATIndexAndOffset(&uiOffsetInSector, uiClusterIndex, &uiFirstClusterSector);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::IsFreeFat(fatEntry uifat) noexcept
{
	switch (meFileSystem)
	{
	case FAT_FS_TYPE_FAT32:
		return (uifat & FAT32_CLUSTER_MASK) == 0;

	case FAT_FS_TYPE_FAT16:
		return (uifat & FAT16_CLUSTER_MASK) == 0;

	default:
		break;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::SetNextFreeCluster(uint32 uiCluster) noexcept
{
	muiNextFreeCluster = uiCluster;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::SetTotalFreeClusters(uint32 uiTotalFreeClusters) noexcept
{
	muiTotalFreeClusters = uiTotalFreeClusters;
}


//////////////////////////////////////////////////////////////////////////
//
// Counts the free clusters in the first FAT to *puiFreeClusters and keeps
// the count as the volume's.  Mount takes FAT32's count from its file
// system info sector, which may be stale, and guesses every cluster but
// one free when it has none (FAT16, or a bad info sector); writes and
// deletes then move it on from there.  A sector of the FAT at a time.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::CountFreeClusters(uint32* puiFreeClusters) noexcept
{
	SFatCache	sBuffer;
	uint8*		puiSector;
	uint32		uiCluster;
	uint32		uiEnd;
	uint32		uiSector;
	uint32		uiOffset;
	uint32		uiFree;
	uint32		uiEntry;
	uint32		uiEntrySize;

	if ((meFileSystem != FAT_FS_TYPE_FAT16) && (meFileSystem != FAT_FS_TYPE_FAT32))
	{
		return FAT_UNKNOWN_ERROR;
	}

	uiEntrySize = (meFileSystem == FAT_FS_TYPE_FAT32) ? 4 : 2;
	uiEnd = muiNoOfClusters + 2;		//Clusters 0 and 1 are the FAT's own entries.
	uiFree = 0;
	uiCluster = 2;
	while (uiCluster < uiEnd)
	{
		CalculateFATIndexAndOffset(&uiOffset, uiCluster, &uiSector);
		READ_SECTOR(sBuffer, uiSector);
		puiSector = sBuffer.Get();
		for (; (uiOffset < muiBytesPerSector) && (uiCluster < uiEnd); uiOffset += uiEntrySize, uiCluster++)
		{
			uiEntry = (uiEntrySize == 4) ? (*((uint32*)&puiSector[uiOffset]) & FAT32_CLUSTER_MASK) : *((uint16*)&puiSector[uiOffset]);
			if (uiEntry == 0)
			{
				uiFree++;
			}
		}
	}
	muiTotalFreeClusters = uiFree;
	*puiFreeClusters = uiFree;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::CreateFakeRootEntry(SFatDirectoryEntry* psEntry) noexcept
{
	uint32	uiRootCluster;

	strcpy((char*)psEntry->szName, "ROOT");
	GetFatShortNameForEntry((char*)psEntry->sRaw.uEntry.sFatRawCommon.szShortName, (char*)psEntry->szName, 1);

	psEntry->uiAttributes = psEntry->sRaw.uEntry.sFatRawCommon.uiAttributes = FAT_ATTR_DIRECTORY;
	psEntry->uiSize = psEntry->sRaw.uEntry.sFatRawCommon.uiSize = 0x0;

	psEntry->uiSectorAddress = 0;
	psEntry->uiSectorOffset = 0;

	uiRootCluster = GetRootCluster();
	psEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterLowWord = (uint16)uiRootCluster;
	psEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterHighWord = (uint16)(uiRootCluster >> 16);

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the path fits the buffers that paths are cut up in.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPathLengthValid(const char* szPath) noexcept
{
	return !StrEmpty(szPath) && (strlen(szPath) <= FAT_MAX_PATH);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* FindNextPathItem(const char* szPath, char* szCurrentLevelPath)
{
	char* szPathLevel;

	szPathLevel = szCurrentLevelPath;

	szPath = StepPathOverSlash(szPath);

	uint16 uiCount = 0;
	while (*szPath != '\0' && *szPath != '\\')
	{
		if (uiCount++ >= FAT_MAX_PATH)
		{
			return NULL;
		}
		*szPathLevel++ = *szPath++;
	}
	*szPathLevel = 0;

	return szPath;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::GetRootDirectorySector(void) const noexcept
{
	return GetNoOfReservedSectors() + (GetNoOfFatTables() * GetFatSize());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatVolume::HasNoMoreEntries(SFatFileSystemQuery* psQuery) noexcept
{
	return psQuery->sQuery.psCurrentEntryRaw == NULL;
}


/////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::TerminalQueryEntry(SFatFileSystemQuery* psQuery) noexcept
{
	psQuery->sCurrentEntry.szName[0] = '\0';
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::CalculateQuerySector(SFatQueryState* psQuery) noexcept
{
	if (IsRootDirectoryCluster(psQuery->uiCurrentCluster))
	{
		return GetRootDirectorySector() + psQuery->uiCurrentSector;
	}
	else
	{
		return CalculateFirstSectorOfCluster(psQuery->uiCurrentCluster) + (psQuery->uiCurrentSector & (NumSectorsPerCluster() - 1));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::CalculateQuerySectorOffset(SFatFileSystemQuery* psQuery) noexcept
{
	return (uint16)(((uintptr_t)psQuery->sQuery.psCurrentEntryRaw) - ((uintptr_t)psQuery->sQuery.psFirstEntryRaw));
}


//////////////////////////////////////////////////////////////////////////
//
// A directory's entry: an error if there is nothing there, whose empty entry would be
// taken for the root directory, or it is a file, which may have no first cluster either.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::GetExistingDirectory(const char* szPath, SFatDirectoryEntry* psEntry) noexcept
{
	EFatCode	eResult;

	eResult = GetFileEntry(szPath, psEntry);
	RETURN_ON_FAT_FAILURE(eResult);
	if (psEntry->szName[0] == '\0')
	{
		return FAT_DIRECTORY_DOES_NOT_EXIST;
	}
	if (!(psEntry->uiAttributes & FAT_ATTR_DIRECTORY))
	{
		return FAT_NOT_A_DIRECTORY;
	}
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
// Makes the entry a query is at its current entry, with its place on the card and
// its long name.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::TakeQueryEntry(SFatDirectoryEntry** ppsDirectoryEntry, SFatFileSystemQuery* psQuery) noexcept
{
	if (HasNoMoreEntries(psQuery))
	{
		return TerminalQueryEntry(psQuery);
	}

	FillDirectoryEntryFromRawEntry(&psQuery->sCurrentEntry, psQuery->sQuery.psCurrentEntryRaw);

	psQuery->sCurrentEntry.uiSectorAddress = CalculateQuerySector(&psQuery->sQuery);
	psQuery->sCurrentEntry.uiSectorOffset = CalculateQuerySectorOffset(psQuery);
	psQuery->sCurrentEntry.sRaw = *psQuery->sQuery.psCurrentEntryRaw;

	CopyLongFilenameIntoString((char*)psQuery->sCurrentEntry.szName, psQuery->sQuery.auiLongFilename);

	SafeAssign(ppsDirectoryEntry, &psQuery->sCurrentEntry);

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindFirstFATEntry(const char* szParentPath, uint8 uiAttributes, SFatDirectoryEntry** ppsDirectoryEntry, SFatFileSystemQuery* psQuery) noexcept
{
	EFatCode			eResult;
	SFatDirectoryEntry	sParentEntry;

	szParentPath = StepPathOverSlash(szParentPath);

	if (szParentPath != NULL)
	{
		eResult = GetExistingDirectory(szParentPath, &sParentEntry);
		RETURN_ON_FAT_FAILURE(eResult);

		eResult = QueryFirstEntry(&sParentEntry.sRaw, uiAttributes, &psQuery->sQuery, 0);
		RETURN_ON_FAT_FAILURE(eResult);
	}
	else
	{
		eResult = QueryFirstEntry(0, uiAttributes, &psQuery->sQuery, 0);
		RETURN_ON_FAT_FAILURE(eResult);
	}

	return TakeQueryEntry(ppsDirectoryEntry, psQuery);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindNextFATEntry(SFatDirectoryEntry** ppsDirectoryEntry, SFatFileSystemQuery* psQuery) noexcept
{
	EFatCode				eResult;

	eResult = QueryNextEntry(&psQuery->sQuery, false, false);
	if (eResult != FAT_SUCCESS)
	{
		return eResult;
	}

	return TakeQueryEntry(ppsDirectoryEntry, psQuery);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::FillDirectoryEntryFromRawEntry(SFatDirectoryEntry* psEntry, SFatRawDirectoryEntry* psRawEntry) noexcept
{
	ConvertFATShortInternalNameInto8Dot3Format(psEntry->szName, (uint8*)psRawEntry->uEntry.sFatRawCommon.szShortName);

	psEntry->uiAttributes = psRawEntry->uEntry.sFatRawCommon.uiAttributes;
	psEntry->uiSize = psRawEntry->uEntry.sFatRawCommon.uiSize;
	psEntry->sRaw = *psRawEntry;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::GenerateUniqueShortNameWithSuffix(SFatRawDirectoryEntry* psParentDirectory, uint8* szShortName) noexcept
{
	SFatQueryState	sQuery;
	uint8			auiBaseName[11];
	uint16			uiNameSuffix;
	bool			bIsValidEntry;
	EFatCode		eResult;

	uiNameSuffix = 0;
	memcpy(auiBaseName, szShortName, 11);
	sQuery.Init();
	do
	{
		bIsValidEntry = true;
		sQuery.Kill(GetSectorCache());
		eResult = QueryFirstEntry(psParentDirectory, FAT_ATTR_ANY_FILE, &sQuery, 0);
		if (eResult != FAT_SUCCESS)
		{
			break;
		}

		memcpy(szShortName, auiBaseName, 11);
		GenerateShortNameWithSuffix(uiNameSuffix, szShortName);
		uiNameSuffix++;

		while (sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName[0] != '\0')
		{
			if (memcmp(sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName, szShortName, 11) == 0)
			{
				bIsValidEntry = false;
				break;
			}
			eResult = QueryNextEntry(&sQuery, false, false);
			if (eResult != FAT_SUCCESS)
			{
				break;
			}
		}
		if (eResult != FAT_SUCCESS)
		{
			break;
		}
	}
	while (!bIsValidEntry);

	sQuery.Kill(GetSectorCache());
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::InitialiseNewEntry(SFatDirectoryEntry* psNewEntry, const char* szName, uint8 uiAttributes, uint32 uiEntryCluster) noexcept
{
	StrCpySafe((char*)psNewEntry->szName, szName, sizeof(psNewEntry->szName));
	psNewEntry->uiAttributes = uiAttributes;
	psNewEntry->uiSize = 0;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiAttributes = uiAttributes;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiReserved = 0;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiSize = 0;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterLowWord = (uint16)uiEntryCluster;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterHighWord = (uint16)(uiEntryCluster >> 16);
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateTimeTenths = 0;
	FatSetCreateDateTime(&psNewEntry->sRaw);
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiModifyDate = psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateDate;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiModifyTime = psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateTime;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiAccessDate = psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateDate;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CFatVolume::LongNameCharToWideChar(uint16 uiLFNIndex, uint16 uiNameLength, const char* szName, uint16 uiNameIndex) noexcept
{
	if (uiLFNIndex + uiNameIndex > uiNameLength)
	{
		return FAT_LONG_NAME_END_WCHAR;
	}
	else
	{
		return (uint8)szName[uiLFNIndex + uiNameIndex];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::GenerateDirectoryEntryNameParts(uint8* aui, uint16 uiLFNIndex, uint16 uiNameLength, const char* szName, uint16 uiNameIndex) noexcept
{
	uint16	uiWideChar;

	uiWideChar = LongNameCharToWideChar(uiLFNIndex, uiNameLength, szName, uiNameIndex);
	aui[0x0] = (uint8)uiWideChar;
	aui[0x1] = (uint8)(uiWideChar >> 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::InitialiseParentEntry(SFatRawDirectoryEntry* psParentEntry, const char* szName, char cChecksum, int iLFNEntriesNeeded, int iLFNEntriesFound) noexcept
{
	uint16	uiLFNIndex;
	uint16	uiNameLength;

	// set the required fields for this entry
	psParentEntry->uEntry.sFatRawLongFileName.uiChecksum = cChecksum;
	psParentEntry->uEntry.sFatRawCommon.uiAttributes = FAT_ATTR_LONG_NAME;
	psParentEntry->uEntry.sFatRawLongFileName.uiFirstCluster = 0;
	psParentEntry->uEntry.sFatRawLongFileName.uiType = 0;

	// mark entry as the 1st entry if it is so.
	if (iLFNEntriesFound == iLFNEntriesNeeded - 1)
	{
		psParentEntry->uEntry.sFatRawLongFileName.uiSequence = (uint8)iLFNEntriesFound | FAT_FIRST_LFN_ENTRY;
	}
	else
	{
		psParentEntry->uEntry.sFatRawLongFileName.uiSequence = (uint8)iLFNEntriesFound;
	}

	// copy the lfn chars
	uiNameLength = (uint16)strlen(szName);
	uiLFNIndex = ((iLFNEntriesFound - 1) * 13);

	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars1[0x0], uiLFNIndex, uiNameLength, szName, 0x0);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars1[0x2], uiLFNIndex, uiNameLength, szName, 0x1);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars1[0x4], uiLFNIndex, uiNameLength, szName, 0x2);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars1[0x6], uiLFNIndex, uiNameLength, szName, 0x3);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars1[0x8], uiLFNIndex, uiNameLength, szName, 0x4);

	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars2[0x0], uiLFNIndex, uiNameLength, szName, 0x5);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars2[0x2], uiLFNIndex, uiNameLength, szName, 0x6);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars2[0x4], uiLFNIndex, uiNameLength, szName, 0x7);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars2[0x6], uiLFNIndex, uiNameLength, szName, 0x8);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars2[0x8], uiLFNIndex, uiNameLength, szName, 0x9);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars2[0xA], uiLFNIndex, uiNameLength, szName, 0xA);

	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars3[0x0], uiLFNIndex, uiNameLength, szName, 0xB);
	GenerateDirectoryEntryNameParts(&psParentEntry->uEntry.sFatRawLongFileName.auiChars3[0x2], uiLFNIndex, uiNameLength, szName, 0xC);
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::ValidateFatCache(SFatCache sCache) noexcept
{
	if (mcSectorCache.ValidateTimeStamp(sCache))
	{
		return FAT_SUCCESS;
	}
	else
	{
		return FAT_INVALID_FAT_CACHE;
	}
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
fatEntry CFatVolume::GetDirectoryCluster(SFatRawDirectoryEntry* psParentDirectory) noexcept
{
	fatEntry	uiDirectoryCluster;

	if ((psParentDirectory != NULL) && (psParentDirectory->uEntry.sFatRawCommon.uiFirstClusterLowWord != 0 || psParentDirectory->uEntry.sFatRawCommon.uiFirstClusterHighWord != 0))
	{
		uiDirectoryCluster = GetFirstClusterFromFatEntry(psParentDirectory, meFileSystem == FAT_FS_TYPE_FAT32);
	}
	else
	{
		uiDirectoryCluster = GetRootCluster();
	}

	return uiDirectoryCluster;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::GetDirectorySector(SFatRawDirectoryEntry* psParentDirectory) noexcept
{
	uint32	uiFirstSectorOfCluster;

	if ((psParentDirectory != NULL) && (psParentDirectory->uEntry.sFatRawCommon.uiFirstClusterLowWord != 0 || psParentDirectory->uEntry.sFatRawCommon.uiFirstClusterHighWord != 0))
	{
		uiFirstSectorOfCluster = 0;
	}
	else
	{
		uiFirstSectorOfCluster = GetRootSector();
	}

	return uiFirstSectorOfCluster;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindEnoughEntries(fatEntry* puiLastDirectoryCluster, fatEntry* puiDirectoryCluster, uint32* puiFirstSectorOfCluster, uint32* puiSector, int* piLFNEntriesFound, SFatRawDirectoryEntry** ppsParentEntry, SFatRawDirectoryEntry* psParentDirectory, int iLFNEntriesNeeded) noexcept
{
	uint32					uiFirstSectorOfCluster;
	fatEntry				uiDirectoryCluster;
	EFatCode				eResult;
	uint32					uiSector;
	int						iLFNEntriesFound;
	bool					bAllLFNEntriesFound;
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psParentEntry;
	uintptr_t				puiLastEntryAddress;
	uint16					uiDirectoryEntries;

	uiDirectoryCluster = GetDirectoryCluster(psParentDirectory);
	uiFirstSectorOfCluster = GetDirectorySector(psParentDirectory);

	uiDirectoryEntries = 0;
	iLFNEntriesFound = 0;
	bAllLFNEntriesFound = false;
	sBuffer.Clear();
	psParentEntry = NULL;

	for (;;)
	{
		if (!IsRootDirectoryCluster(uiDirectoryCluster))
		{
			uiFirstSectorOfCluster = CalculateFirstSectorOfCluster(uiDirectoryCluster);
		}

		uiSector = uiFirstSectorOfCluster;

		while (IsRootDirectoryCluster(uiDirectoryCluster) || uiSector < (uiFirstSectorOfCluster + NumSectorsPerCluster()))
		{
			READ_SECTOR(sBuffer, uiSector);
			puiLastEntryAddress = ((uintptr_t)sBuffer.Get() + GetSectorSize()) - 0x20;
			psParentEntry = (SFatRawDirectoryEntry*)sBuffer.Get();

			while ((uintptr_t)psParentEntry <= puiLastEntryAddress)
			{
				if ((uiDirectoryEntries + iLFNEntriesNeeded) == FAT_MAX_DIRECTORY_ENTRIES)
				{
					return FAT_DIRECTORY_LIMIT_EXCEEDED;
				}

				uiDirectoryEntries++;

				if (IsFreeDirectoryEntry(psParentEntry))
				{
					iLFNEntriesFound++;

					if (IsLastDirectoryEntry(psParentEntry) || iLFNEntriesFound == iLFNEntriesNeeded)
					{
						bAllLFNEntriesFound = true;
						break;
					}
				}
				else
				{
					iLFNEntriesFound = 0;
				}

				psParentEntry++;
			}

			if (bAllLFNEntriesFound)
			{
				break;
			}

			uiSector++;

			if (IsRootDirectoryCluster(uiDirectoryCluster))
			{
				if (uiSector >= uiFirstSectorOfCluster + GetRootDirectorySectors())
				{
					return FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED;
				}
			}
		}

		if (bAllLFNEntriesFound)
		{
			break;
		}

		*puiLastDirectoryCluster = uiDirectoryCluster;
		eResult = GetNextClusterEntry(uiDirectoryCluster, &uiDirectoryCluster);
		RETURN_ON_FAT_FAILURE(eResult);

		if (FatIsEOFEntry(uiDirectoryCluster))
		{
			fatEntry uiNewFat;

			uiNewFat = AllocateDataCluster(1, true, &eResult, GetEndOfClusterMarker());  // GetEndOfClusterMarker() ?  Should this be the actual previous cluster?
			RETURN_ON_FAT_FAILURE(eResult);

			eResult = SetClusterEntry(*puiLastDirectoryCluster, uiNewFat);
			RETURN_ON_FAT_FAILURE(eResult);

			uiDirectoryCluster = uiNewFat;
		}
	}

	*puiDirectoryCluster = uiDirectoryCluster;
	*ppsParentEntry = psParentEntry;
	*puiSector = uiSector;
	*piLFNEntriesFound = iLFNEntriesFound;
	*puiFirstSectorOfCluster = uiFirstSectorOfCluster;

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::RewindFoundEntries(SFatRawDirectoryEntry** ppsParentEntry, uint32* puiSector, uint32* puiFirstSectorOfCluster, fatEntry* puiDirectoryCluster, int iLFNEntriesFound, fatEntry uiFirstDirectoryCluster) noexcept
{
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psParentEntry;
	uint32					uiSector;
	uint32					uiFirstSectorOfCluster;
	fatEntry				uiDirectoryCluster;
	EFatCode				eResult;

	uiSector = *puiSector;
	uiFirstSectorOfCluster = *puiFirstSectorOfCluster;
	uiDirectoryCluster = *puiDirectoryCluster;
	psParentEntry = *ppsParentEntry;
	while (iLFNEntriesFound > 1)
	{
		READ_SECTOR(sBuffer, uiSector);
		if ((uintptr_t)psParentEntry > (uintptr_t)sBuffer.Get())
		{
			psParentEntry--;
		}
		else
		{
			//The entries may start in an earlier sector, or an earlier cluster (a FAT16 root directory is one run of sectors).
			if (uiSector > uiFirstSectorOfCluster)
			{
				uiSector--;
			}
			else
			{
				eResult = FindPreviousCluster(uiFirstDirectoryCluster, uiDirectoryCluster, &uiDirectoryCluster);
				RETURN_ON_FAT_FAILURE(eResult);
				uiFirstSectorOfCluster = CalculateFirstSectorOfCluster(uiDirectoryCluster);
				uiSector = uiFirstSectorOfCluster + NumSectorsPerCluster() - 1;
			}
			READ_SECTOR(sBuffer, uiSector);
			psParentEntry = (SFatRawDirectoryEntry*)(((uintptr_t)sBuffer.Get() + GetSectorSize()) - 0x20);
		}
		iLFNEntriesFound--;
	}
	*ppsParentEntry = psParentEntry;
	*puiSector = uiSector;
	*puiFirstSectorOfCluster = uiFirstSectorOfCluster;
	*puiDirectoryCluster = uiDirectoryCluster;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// The cluster before uiCluster in the chain starting at uiFirstCluster.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::FindPreviousCluster(fatEntry uiFirstCluster, fatEntry uiCluster, fatEntry* puiPreviousCluster) noexcept
{
	EFatCode	eResult;
	fatEntry	uiNextCluster;

	while (!FatIsEOFEntry(uiFirstCluster))
	{
		eResult = GetNextClusterEntry(uiFirstCluster, &uiNextCluster);
		RETURN_ON_FAT_FAILURE(eResult);
		if (uiNextCluster == uiCluster)
		{
			*puiPreviousCluster = uiFirstCluster;
			return FAT_SUCCESS;
		}
		uiFirstCluster = uiNextCluster;
	}
	return FAT_CORRUPTED_FILE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::CheckEntryName(const char* szName) noexcept
{
	uint16					uiLength;

	uiLength = (uint16)strlen(szName);

	if (uiLength > FAT_MAX_FILENAME)
	{
		return FAT_FILENAME_TOO_LONG;
	}

	if (IsIllegalFilename(szName, uiLength))
	{
		return FAT_INVALID_FILENAME;
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::IncrementDirectorySector(uint32* puiSector, uint32 uiFirstSectorOfCluster, fatEntry uiDirectoryCluster) noexcept
{
	(*puiSector)++;

	if (IsRootDirectoryCluster(uiDirectoryCluster))
	{
		if ((*puiSector) >= uiFirstSectorOfCluster + GetRootDirectorySectors())
		{
			return FAT_ROOT_DIRECTORY_LIMIT_EXCEEDED;
		}
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::IncrementOrAllocateDirectoryCluster(uint32* puiSector, fatEntry* puiDirectoryCluster, fatEntry uiLastDirectoryCluster) noexcept
{
	EFatCode	eResult;

	eResult = GetNextClusterEntry(*puiDirectoryCluster, puiDirectoryCluster);
	RETURN_ON_FAT_FAILURE(eResult);

	if (FatIsEOFEntry(*puiDirectoryCluster))
	{
		fatEntry uiNewFat = AllocateDataCluster(1, true, &eResult, uiLastDirectoryCluster);
		RETURN_ON_FAT_FAILURE(eResult);

		eResult = SetClusterEntry(uiLastDirectoryCluster, uiNewFat);
		RETURN_ON_FAT_FAILURE(eResult);

		*puiDirectoryCluster = uiNewFat;
	}

	*puiSector = CalculateFirstSectorOfCluster(*puiDirectoryCluster);
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::WriteFATEntry(SFatDirectoryEntry* psNewEntry, const char* szName, SFatRawDirectoryEntry* psParentDirectory, int iLFNEntriesNeeded) noexcept
{
	EFatCode				eResult;
	uint32					uiSector;
	int						iLFNEntriesFound;
	uint32					uiFirstSectorOfCluster;
	fatEntry				uiDirectoryCluster;
	fatEntry				uiLastDirectoryCluster;
	char					uiChecksum;
	SFatCache				sBuffer;
	uintptr_t				puiLastEntryAddress;
	SFatRawDirectoryEntry*	psParentEntry;

	iLFNEntriesFound = 0;
	uiSector = 0;
	uiDirectoryCluster = 0;
	uiFirstSectorOfCluster = 0;
	uiLastDirectoryCluster = 0;

	eResult = FindEnoughEntries(&uiLastDirectoryCluster, &uiDirectoryCluster, &uiFirstSectorOfCluster, &uiSector, &iLFNEntriesFound, &psParentEntry, psParentDirectory, iLFNEntriesNeeded);
	RETURN_ON_FAT_FAILURE(eResult);

	eResult = RewindFoundEntries(&psParentEntry, &uiSector, &uiFirstSectorOfCluster, &uiDirectoryCluster, iLFNEntriesFound, GetDirectoryCluster(psParentDirectory));
	RETURN_ON_FAT_FAILURE(eResult);

	uiChecksum = FatLongEntryChecksum((char*)psNewEntry->sRaw.uEntry.sFatRawCommon.szShortName);

	iLFNEntriesFound = iLFNEntriesNeeded;
	while (iLFNEntriesFound--)
	{
		if (iLFNEntriesFound > 0)
		{
			READ_SECTOR(sBuffer, uiSector);
			puiLastEntryAddress = ((uintptr_t)sBuffer.Get() + GetSectorSize()) - 0x20;

			InitialiseParentEntry(psParentEntry, szName, uiChecksum, iLFNEntriesNeeded, iLFNEntriesFound);
			DirtySector(sBuffer);

			if ((uintptr_t)psParentEntry < (uintptr_t)puiLastEntryAddress)
			{
				psParentEntry++;
			}
			else
			{
				if (IsRootDirectoryCluster(uiDirectoryCluster) || uiSector < uiFirstSectorOfCluster + NumSectorsPerCluster() - 1)
				{
					eResult = IncrementDirectorySector(&uiSector, uiFirstSectorOfCluster, uiDirectoryCluster);
					RETURN_ON_FAT_FAILURE(eResult);
				}
				else
				{
					uiLastDirectoryCluster = uiDirectoryCluster;
					eResult = IncrementOrAllocateDirectoryCluster(&uiSector, &uiDirectoryCluster, uiLastDirectoryCluster);
					RETURN_ON_FAT_FAILURE(eResult);
					uiFirstSectorOfCluster = uiSector;
				}

				READ_SECTOR(sBuffer, uiSector);

				psParentEntry = (SFatRawDirectoryEntry*)sBuffer.Get();
			}
		}
		else
		{
			READ_SECTOR(sBuffer, uiSector);
			*psParentEntry = psNewEntry->sRaw;
			DirtySector(sBuffer);
		}
	}

	eResult = ValidateFatCache(sBuffer);
	RETURN_ON_FAT_FAILURE(eResult);

	psNewEntry->uiSectorAddress = uiSector;
	psNewEntry->uiSectorOffset = (uint16)((uintptr_t)psParentEntry - (uintptr_t)sBuffer.Get());

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
FAT_WRITE_ENTRY EFatCode CFatVolume::CreateFATEntry(SFatRawDirectoryEntry* psParentDirectory, const char* szName, uint8 uiAttributes, uint32 uiEntryCluster, SFatDirectoryEntry* psNewEntry) noexcept
{
	EFatCode				eResult;
	int						iLFNEntriesNeeded;
	bool					bNewCluster;

	eResult = CheckEntryName(szName);
	RETURN_ON_FAT_FAILURE(eResult);

	memset(&psNewEntry->sRaw, 0, sizeof(SFatRawDirectoryEntry));

	eResult = GetFatShortNameForEntry((char*)psNewEntry->sRaw.uEntry.sFatRawCommon.szShortName, szName, false);
	if (eResult != FAT_SUCCESS && eResult != FAT_LFN_GENERATED)
	{
		return FAT_INVALID_FILENAME;
	}

	if (eResult == FAT_LFN_GENERATED)
	{
		eResult = GenerateUniqueShortNameWithSuffix(psParentDirectory, psNewEntry->sRaw.uEntry.sFatRawCommon.szShortName);
		RETURN_ON_FAT_FAILURE(eResult);

		iLFNEntriesNeeded = (int)((strlen(szName) + 12) / 13) + 1;
	}
	else
	{
		//Just the short name's entry.
		iLFNEntriesNeeded = 1;
	}

	bNewCluster = IsRootDirectoryCluster(uiEntryCluster) && (uiAttributes & FAT_ATTR_DIRECTORY);
	if (bNewCluster)
	{
		uiEntryCluster = AllocateDirectoryCluster(psParentDirectory, &eResult);
		RETURN_ON_FAT_FAILURE(eResult);
	}

	InitialiseNewEntry(psNewEntry, szName, uiAttributes, uiEntryCluster);
	eResult = WriteFATEntry(psNewEntry, szName, psParentDirectory, iLFNEntriesNeeded);
	if ((eResult != FAT_SUCCESS) && bNewCluster)
	{
		AbandonClusters(uiEntryCluster, GetEndOfClusterMarker());
	}
	return eResult;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::CreateDirectory(const char* szDirectory, SFatDirectoryEntry* psEntry) noexcept
{
	const char*			szNamePart;
	char				szFilePath[FAT_MAX_PATH + 1];
	SFatDirectoryEntry	sParentEntry;
	EFatCode			eResult;

	ParsePathAndFilename(szDirectory, szFilePath, &szNamePart);
	if (szNamePart[0] == '\0')
	{
		return FAT_INVALID_FILENAME;
	}

	eResult = GetFileEntry(szFilePath, &sParentEntry);
	RETURN_ON_FAT_FAILURE(eResult);

	if (sParentEntry.szName[0] == '\0')
	{
		return FAT_DIRECTORY_DOES_NOT_EXIST;
	}

	eResult = CreateFATEntry(&sParentEntry.sRaw, szNamePart, FAT_ATTR_DIRECTORY, 0, psEntry);
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::CreateDirectory(const char* szDirectory) noexcept
{
	EFatCode			eResult;
	SFatDirectoryEntry	sEntry;

	if (!IsPathLengthValid(szDirectory))
	{
		return FAT_INVALID_FILENAME;
	}

	eResult = GetFileEntry(szDirectory, &sEntry);
	RETURN_ON_FAT_FAILURE(eResult);

	if (sEntry.szName[0] == '\0')
	{
		eResult = CreateDirectory(szDirectory, &sEntry);
		return eResult;
	}

	return FAT_FILENAME_ALREADY_EXISTS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::GetFileEntry(const char* szPath, SFatDirectoryEntry* psEntry) noexcept
{
	EFatCode				eResult;
	bool					bMatch;
	char					szConstructedShortFileName[13];
	SFatRawDirectoryEntry*	psCurrentEntry;
	SFatQueryState			sQuery;
	bool					bLongFilename;

	uint16					auiConstructedLongFilename[FAT_MAX_PATH + 1];
	char					szCurrentLevelPath[FAT_MAX_PATH + 1];

	szPath = StepPathOverSlash(szPath);

	if (szPath[0] != '\0')
	{
		psCurrentEntry = NULL;
	}
	else
	{
		return CreateFakeRootEntry(psEntry);
	}

	memset(szCurrentLevelPath, 0, FAT_MAX_PATH + 1);

	sQuery.Init();
	do
	{
		szPath = FindNextPathItem(szPath, szCurrentLevelPath);
		if (szPath == NULL)
		{
			eResult = FAT_INVALID_FILENAME;
			break;
		}

		eResult = QueryFirstEntry(psCurrentEntry, FAT_ATTR_ANY_FILE, &sQuery, true);
		if (eResult != FAT_SUCCESS)
		{
			break;
		}

		if (sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName[0] == '\0')
		{
			psEntry->szName[0] = '\0';
			sQuery.Kill(GetSectorCache());
			return FAT_SUCCESS;
		}

		eResult = MatchesFatFileName(&bMatch, &bLongFilename, szConstructedShortFileName, auiConstructedLongFilename, szCurrentLevelPath, sQuery.auiLongFilename, sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName);
		if (eResult != FAT_SUCCESS)
		{
			break;
		}

		while (!bMatch)
		{
			eResult = QueryNextEntry(&sQuery, true, false);
			if (eResult != FAT_SUCCESS)
			{
				break;
			}

			eResult = ValidateFatCache(sQuery.sBuffer);
			if (eResult != FAT_SUCCESS)
			{
				break;
			}

			if (IsLastDirectoryEntry(sQuery.psCurrentEntryRaw))
			{
				psEntry->szName[0] = '\0';
				sQuery.Kill(GetSectorCache());
				return FAT_SUCCESS;
			}

			if (bLongFilename)
			{
				bMatch = CompareFatLongName(auiConstructedLongFilename, sQuery.auiLongFilename) || CompareFatShortName(szConstructedShortFileName, (char*)sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName);
			}
			else
			{
				bMatch = CompareFatShortName(szConstructedShortFileName, (char*)sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName);
			}
		}
		if (eResult != FAT_SUCCESS)
		{
			break;
		}

		psCurrentEntry = sQuery.psCurrentEntryRaw;
	}
	while (szPath[0] != '\0');

	if (eResult == FAT_SUCCESS)
	{
		eResult = ValidateFatCache(sQuery.sBuffer);
	}
	if (eResult == FAT_SUCCESS)
	{

		ConvertFATShortInternalNameInto8Dot3Format(psEntry->szName, (uint8*)sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.szShortName);

		psEntry->uiAttributes = sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.uiAttributes;
		psEntry->uiSize = sQuery.psCurrentEntryRaw->uEntry.sFatRawCommon.uiSize;

		psEntry->uiSectorAddress = CalculateQuerySector(&sQuery);
		psEntry->uiSectorOffset = (uint16)((uintptr_t)sQuery.psCurrentEntryRaw - (uintptr_t)sQuery.psFirstEntryRaw);

		psEntry->sRaw = *sQuery.psCurrentEntryRaw;
	}

	sQuery.Kill(GetSectorCache());
	return eResult;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
// Deletes the long name entries just before the short name entry at
// uiSectorAddress and uiSectorOffset in szParentPath (with its checksum).
// Other entries with the same checksum belong to other files and are left.
// The short name entry must not be deleted yet (queries skip deleted ones).
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::DeleteLongNameEntries(const char* szParentPath, uint32 uiSectorAddress, uint16 uiSectorOffset, uint8 uiChecksum) noexcept
{
	EFatCode				eResult;
	SFatFileSystemQuery		sQuery;
	SFatCache				sBuffer;
	uint32					auiSectors[FAT_MAX_LFN_ENTRIES];
	uint16					auiOffsets[FAT_MAX_LFN_ENTRIES];
	size					iRun;
	size					i;

	iRun = 0;
	sQuery.Init();
	eResult = FindFirstFATEntry(szParentPath, FAT_ATTR_LONG_NAME, 0, &sQuery);
	while ((eResult == FAT_SUCCESS) && (sQuery.sCurrentEntry.sRaw.uEntry.sFatRawCommon.szShortName[0] != '\0'))
	{
		if (sQuery.sCurrentEntry.sRaw.uEntry.sFatRawCommon.uiAttributes == FAT_ATTR_LONG_NAME)
		{
			if ((sQuery.sCurrentEntry.sRaw.uEntry.sFatRawLongFileName.uiChecksum != uiChecksum) || (iRun == FAT_MAX_LFN_ENTRIES))
			{
				iRun = 0;
			}
			else
			{
				auiSectors[iRun] = sQuery.sCurrentEntry.uiSectorAddress;
				auiOffsets[iRun] = sQuery.sCurrentEntry.uiSectorOffset;
				iRun++;
			}
		}
		else
		{
			if ((sQuery.sCurrentEntry.uiSectorAddress == uiSectorAddress) && (sQuery.sCurrentEntry.uiSectorOffset == uiSectorOffset))
			{
				for (i = 0; i < iRun; i++)
				{
					sBuffer = mcSectorCache.ReadSector(auiSectors[i]);
					if (!sBuffer.IsValid())
					{
						eResult = FAT_CANNOT_READ_MEDIA;
						break;
					}
					sBuffer.Get()[auiOffsets[i]] = FAT_DELETED_ENTRY;
					DirtySector(sBuffer);
				}
				break;
			}
			iRun = 0;
		}
		eResult = FindNextFATEntry(0, &sQuery);
	}
	sQuery.Kill(GetSectorCache());
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes an entry's 32 bytes back to their place on the card.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::WriteRawEntry(SFatDirectoryEntry* psEntry) noexcept
{
	SFatCache	sBuffer;

	READ_SECTOR(sBuffer, psEntry->uiSectorAddress);

	memcpy(sBuffer.Get() + psEntry->uiSectorOffset, &psEntry->sRaw, sizeof(psEntry->sRaw));
	DirtySector(sBuffer);
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// Marks an entry deleted, and those of its long name.  Its clusters aren't freed.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::DeleteEntry(const char* szParentPath, SFatDirectoryEntry* psEntry, uint8 uiChecksum) noexcept
{
	EFatCode	eResult;

	eResult = DeleteLongNameEntries(szParentPath, psEntry->uiSectorAddress, psEntry->uiSectorOffset, uiChecksum);
	RETURN_ON_FAT_FAILURE(eResult);

	psEntry->sRaw.uEntry.sFatRawCommon.szShortName[0] = (char)FAT_DELETED_ENTRY;
	return WriteRawEntry(psEntry);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::Delete(const char* szFilename) noexcept
{
	EFatCode			eResult;
	uint32				uiFirstCluster;
	SFatDirectoryEntry	sEntry;
	char				szPathPart[FAT_MAX_PATH + 1];
	const char*			szNamePart;
	uint8				uiChecksum;

	if (!IsPathLengthValid(szFilename))
	{
		return FAT_INVALID_FILENAME;
	}

	eResult = GetFileEntry(szFilename, &sEntry);
	RETURN_ON_FAT_FAILURE(eResult);

	if (sEntry.szName[0] != '\0')
	{
		uiChecksum = FatLongEntryChecksum((char*)sEntry.sRaw.uEntry.sFatRawCommon.szShortName);

		if (sEntry.uiAttributes & FAT_ATTR_DIRECTORY)
		{
			return FAT_NOT_A_FILE;
		}
		if (sEntry.uiAttributes & FAT_ATTR_READ_ONLY)
		{
			return FAT_FILE_IS_READ_ONLY;
		}

		uiFirstCluster = GetFirstClusterFromFatEntry(&sEntry.sRaw, meFileSystem == FAT_FS_TYPE_FAT32);

		if (uiFirstCluster)
		{
			eResult = FreeChain(uiFirstCluster);
			RETURN_ON_FAT_FAILURE(eResult);
		}

		ParsePathAndFilename(szFilename, szPathPart, &szNamePart);
		eResult = DeleteEntry(szPathPart, &sEntry, uiChecksum);
		RETURN_ON_FAT_FAILURE(eResult);
	}
	else
	{
		return FAT_FILE_NOT_FOUND;
	}

	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatVolume::CopyRawEntry(SFatDirectoryEntry* psOriginalEntry, SFatDirectoryEntry* psNewEntry) noexcept
{
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiAccessDate = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiAccessDate;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiAttributes = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiAttributes;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateDate = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiCreateDate;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateTime = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiCreateTime;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiCreateTimeTenths = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiCreateTimeTenths;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterHighWord = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterHighWord;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterLowWord = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiFirstClusterLowWord;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiModifyDate = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiModifyDate;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiModifyTime = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiModifyTime;
	psNewEntry->sRaw.uEntry.sFatRawCommon.uiSize = psOriginalEntry->sRaw.uEntry.sFatRawCommon.uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
// FAT_INVALID_PATH if the directory szPath names is the one that starts at
// uiCluster or is below it: a directory can't be moved into itself.  psEntry
// is looked up in for each part of the path, and left as szPath's own entry.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::CheckPathAvoids(char* szPath, uint32 uiCluster, SFatDirectoryEntry* psEntry) noexcept
{
	EFatCode	eResult;
	size		i;
	char		c;

	for (i = 0;; i++)
	{
		c = szPath[i];
		if ((c == '\\') || (c == '\0'))
		{
			szPath[i] = '\0';
			eResult = GetFileEntry(szPath, psEntry);
			szPath[i] = c;
			RETURN_ON_FAT_FAILURE(eResult);

			if (GetEntryCluster(&psEntry->sRaw) == uiCluster)
			{
				return FAT_INVALID_PATH;
			}
		}
		if (c == '\0')
		{
			return FAT_SUCCESS;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the directory that starts at uiDirectoryCluster one of the directory
// that starts at uiParentCluster (0 for the root): its ".." entry, the second.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::SetDotDotCluster(uint32 uiDirectoryCluster, uint32 uiParentCluster) noexcept
{
	SFatCache				sBuffer;
	SFatRawDirectoryEntry*	psDotDot;

	READ_SECTOR(sBuffer, CalculateFirstSectorOfCluster(uiDirectoryCluster));
	psDotDot = (SFatRawDirectoryEntry*)sBuffer.Get() + 1;
	//noinspection HelperBypassed: CompareFatShortName takes char*, and one of these is a literal.
	if (memcmp(psDotDot->uEntry.sFatRawCommon.szShortName, "..         ", 11) == 0)
	{
		psDotDot->uEntry.sFatRawCommon.uiFirstClusterLowWord = (uint16)uiParentCluster;
		psDotDot->uEntry.sFatRawCommon.uiFirstClusterHighWord = (uint16)(uiParentCluster >> 16);
		DirtySector(sBuffer);
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psEntry is a directory's "." or ".." entry, which a path ending in a
// backslash finds: no other's short name starts with a dot.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDotEntry(SFatDirectoryEntry* psEntry) noexcept
{
	return psEntry->sRaw.uEntry.sFatRawCommon.szShortName[0] == '.';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::Rename(const char* szOriginalFilename, const char* szNewFilename) noexcept
{
	EFatCode			eResult;
	uint32				uiEntryCluster;
	char				szNewParent[FAT_MAX_PATH + 1];
	const char*			szOriginalFilenamePart;
	SFatDirectoryEntry	sOriginalEntry;
	SFatDirectoryEntry	sNewEntry;
	uint8				uiChecksum = 0;
	char				szOriginalParent[FAT_MAX_PATH + 1];
	const char*			szNewFilenamePart;

	if (!IsPathLengthValid(szOriginalFilename) || !IsPathLengthValid(szNewFilename))
	{
		return FAT_INVALID_FILENAME;
	}

	ParsePathAndFilename(szOriginalFilename, szOriginalParent, &szOriginalFilenamePart);
	ParsePathAndFilename(szNewFilename, szNewParent, &szNewFilenamePart);

	eResult = GetFileEntry(szNewFilename, &sNewEntry);
	RETURN_ON_FAT_FAILURE(eResult);
	if (*sNewEntry.szName != 0)
	{
		return FAT_FILENAME_ALREADY_EXISTS;
	}

	eResult = GetFileEntry(szOriginalFilename, &sOriginalEntry);
	RETURN_ON_FAT_FAILURE(eResult);

	if (sOriginalEntry.szName[0] != '\0')
	{
		SFatDirectoryEntry parent;

		//The root has no entry (the one made up for it is at the drive's sector 0), and "." and ".." aren't the directory's own.
		if ((sOriginalEntry.uiSectorAddress == 0) || IsDotEntry(&sOriginalEntry))
		{
			return FAT_INVALID_PATH;
		}

		uiChecksum = FatLongEntryChecksum((char*)sOriginalEntry.sRaw.uEntry.sFatRawCommon.szShortName);

		uiEntryCluster = GetFirstClusterFromFatEntry(&sOriginalEntry.sRaw, GetFileSystemType() == FAT_FS_TYPE_FAT32);

		eResult = GetExistingDirectory(szNewParent, &parent);
		RETURN_ON_FAT_FAILURE(eResult);
		if (sOriginalEntry.uiAttributes & FAT_ATTR_DIRECTORY)
		{
			eResult = CheckPathAvoids(szNewParent, uiEntryCluster, &parent);
			RETURN_ON_FAT_FAILURE(eResult);
		}

		eResult = CreateFATEntry(&parent.sRaw, szNewFilenamePart, sOriginalEntry.uiAttributes, uiEntryCluster, &sNewEntry);
		RETURN_ON_FAT_FAILURE(eResult);

		CopyRawEntry(&sOriginalEntry, &sNewEntry);

		eResult = WriteRawEntry(&sNewEntry);
		RETURN_ON_FAT_FAILURE(eResult);

		if (sOriginalEntry.uiAttributes & FAT_ATTR_DIRECTORY)
		{
			eResult = SetDotDotCluster(uiEntryCluster, GetDotDotCluster(&parent.sRaw));
			RETURN_ON_FAT_FAILURE(eResult);
		}

		eResult = DeleteEntry(szOriginalParent, &sOriginalEntry, uiChecksum);
		RETURN_ON_FAT_FAILURE(eResult);
	}
	else
	{
		return FAT_FILE_NOT_FOUND;
	}

	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatVolume::GetID(void) const noexcept { return muiID; }
uint32 CFatVolume::GetFatSize(void) const noexcept { return muiFatSize; }
uint32 CFatVolume::GetRootCluster(void) const noexcept { return muiRootCluster; }
uint32 CFatVolume::GetRootSector(void) const noexcept { return muiRootSector; }
uint32 CFatVolume::GetFirstDataSector(void) const noexcept { return muiFirstDataSector; }
uint32 CFatVolume::GetNoOfSectors(void) const noexcept { return muiNoOfSectors; }
uint32 CFatVolume::GetNumClusters(void) const noexcept { return muiNoOfClusters; }
uint32 CFatVolume::GetNextFreeCluster(void) const noexcept { return muiNextFreeCluster; }
uint32 CFatVolume::GetTotalFreeClusters(void) const noexcept { return muiTotalFreeClusters; }
uint32 CFatVolume::GetFileSystemInfoSector(void) const noexcept { return muiFileSystemInfoSector; }
uint16 CFatVolume::GetRootDirectorySectors(void) const noexcept { return muiRootDirectorySectors; }
EFatFileSystemType CFatVolume::GetFileSystemType(void) const noexcept { return meFileSystem; }
uint8 CFatVolume::GetNoOfFatTables(void) const noexcept { return muiNoOfFatTables; }
const char* CFatVolume::GetLabel(void) const noexcept { return mszLabel.Text(); }
CFileDrive* CFatVolume::GetFileDrive(void) const noexcept { return mpcDevice; }
CFatInfoSectorCache* CFatVolume::GetSectorCache(void) noexcept { return &mcSectorCache; }
#endif // __W65C816_ASSEMBLY__



//////////////////////////////////////////////////////////////////////////
//
// Removes the directory szDirectory if it is empty (but for "." and
// ".."): FAT_DIRECTORY_NOT_EMPTY if it isn't, FAT_NOT_A_DIRECTORY for a
// file.  Its entry is made a file's on the card, then Delete frees its
// clusters and its entries as a file's.  Compiled on the W65C816 too, with
// the rest of the write path.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatVolume::RemoveDirectory(const char* szDirectory) noexcept
{
	SFatDirectoryEntry		sEntry;
	SFatDirectoryEntry*		psChild;
	SFatFileSystemQuery		sQuery;
	SFatCache				sBuffer;
	EFatCode				eResult;
	bool					bEmpty;
	const char*				szName;

	if (!IsPathLengthValid(szDirectory))
	{
		return FAT_INVALID_FILENAME;
	}

	eResult = GetFileEntry(szDirectory, &sEntry);
	if (eResult != FAT_SUCCESS)
	{
		return eResult;
	}
	if (sEntry.szName[0] == '\0')
	{
		return FAT_DIRECTORY_DOES_NOT_EXIST;
	}
	if (!(sEntry.uiAttributes & FAT_ATTR_DIRECTORY) || (sEntry.uiSectorAddress == 0))
	{
		return FAT_NOT_A_DIRECTORY;
	}
	if (IsDotEntry(&sEntry))
	{
		return FAT_INVALID_PATH;
	}

	sQuery.Init();
	bEmpty = true;
	eResult = FindFirstFATEntry(szDirectory, FAT_ATTR_ANY_FILE, &psChild, &sQuery);
	while (eResult == FAT_SUCCESS)
	{
		szName = (const char*)psChild->szName;
		if (szName[0] == '\0')
		{
			break;
		}
		if ((StringCompare(szName, ".") != 0) && (StringCompare(szName, "..") != 0))
		{
			bEmpty = false;
			break;
		}
		eResult = FindNextFATEntry(&psChild, &sQuery);
	}
	sQuery.Kill(GetSectorCache());
	if (eResult != FAT_SUCCESS)
	{
		return eResult;
	}
	if (!bEmpty)
	{
		return FAT_DIRECTORY_NOT_EMPTY;
	}

	sBuffer = mcSectorCache.ReadSector(sEntry.uiSectorAddress);
	if (!sBuffer.IsValid())
	{
		return FAT_CANNOT_READ_MEDIA;
	}
	sEntry.sRaw.uEntry.sFatRawCommon.uiAttributes = (uint8)(sEntry.sRaw.uEntry.sFatRawCommon.uiAttributes & ~(FAT_ATTR_DIRECTORY | FAT_ATTR_READ_ONLY));
	memcpy(sBuffer.Get() + sEntry.uiSectorOffset, &sEntry.sRaw, sizeof(sEntry.sRaw));
	DirtySector(sBuffer);
	return Delete(szDirectory);
}

