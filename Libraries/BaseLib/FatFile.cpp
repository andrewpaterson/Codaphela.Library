/*
 * fat32lib - Portable FAT12/16/32 Filesystem Library
 * Copyright (C) 2013 Fernando Rodriguez (frodriguez.developer@outlook.com)
 * 
 * https://github.com/fdev1/fat32lib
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
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "PointerFunctions.h"
#include "Logger.h"
#include "FatVolume.h"
#include "FatTime.h"
#include "FatFile.h"


//The W65C816's reading is FatFileW65C816.asm: the functions it has are left out here (#ifndef
//__W65C816_ASSEMBLY__ round each), and the rest, the write path, is compiled.


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatFile::Init(CFatVolume* pcVolume) noexcept
{
	memset(&msFile, 0, sizeof(SFatFile));
	mpcVolume = pcVolume;
	memset((void*)&mcCache, 0, sizeof(CFatClusterCache));	//None until Open makes it: Close kills it, opened or not.
	mpuiCache = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode FindBackslash(const char* szFilename, const char** pszFilenameScanner)
{
	size		iPathLength;
	const char*	pcFilenameScanner;

	iPathLength = StrLen(szFilename);

	pcFilenameScanner = szFilename + (iPathLength - 1);

	if (*pcFilenameScanner == '\\')
	{
		return FAT_INVALID_FILENAME;
	}

	for (;;)
	{
		if (*pcFilenameScanner == '\\')
		{
			break;
		}

		if (pcFilenameScanner == szFilename)
		{
			return FAT_INVALID_PATH;
		}
		pcFilenameScanner--;
	}

	*pszFilenameScanner = pcFilenameScanner;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::Open(const char* szFilename, uint8 uiAccessFlags) noexcept
{
	EFatCode			eResult;

	memset(mszName, 0, sizeof(mszName));
	mcCache.Init(mpcVolume->GetFileDrive(), mpcVolume->GetClusterSize(), mpcVolume->GetSectorSize(), mpuiCache);

	if (szFilename == 0 || strlen(szFilename) > FAT_MAX_PATH)
	{
		return FAT_INVALID_FILENAME;
	}

	eResult = mpcVolume->GetFileEntry(szFilename, &msFile.sDirectoryEntry);
	RETURN_ON_FAT_FAILURE(eResult);

	if (msFile.sDirectoryEntry.szName[0] == '\0')
	{
		if (uiAccessFlags & FAT_FILE_ACCESS_CREATE)
		{
			size				iPathLength;
			const char*			pcFilenameScanner;
			char				szFilePath[FAT_MAX_PATH + 1];
			SFatDirectoryEntry	sParentEntry;

			eResult = FindBackslash(szFilename, &pcFilenameScanner);
			RETURN_ON_FAT_FAILURE(eResult);

			iPathLength = pcFilenameScanner - szFilename;

			memcpy(szFilePath, szFilename, iPathLength);
			szFilePath[iPathLength] = '\0';


			eResult = mpcVolume->GetFileEntry(szFilePath, &sParentEntry);
			RETURN_ON_FAT_FAILURE(eResult);

			if (*sParentEntry.szName == 0)
			{
				return FAT_DIRECTORY_DOES_NOT_EXIST;
			}

			pcFilenameScanner++;
			eResult = mpcVolume->CreateFATEntry(&sParentEntry.sRaw, pcFilenameScanner, FAT_ATTR_ARCHIVE, 0, &msFile.sDirectoryEntry);
			RETURN_ON_FAT_FAILURE(eResult);

			uiAccessFlags = uiAccessFlags & (0xFF ^ FAT_FILE_ACCESS_APPEND);

			msFile.uiFileSize = 0;
			msFile.uiAccessFlags = uiAccessFlags;
			msFile.uiMagic = FAT_OPEN_HANDLE_MAGIC;
			msFile.bBusy = false;

			RETURN_ON_FAT_FAILURE(eResult);
		}
		else
		{
			return FAT_FILE_NOT_FOUND;
		}
	}

	strcpy(mszName, (char*)msFile.sDirectoryEntry.szName);

	eResult = OpenFileByEntry(&msFile.sDirectoryEntry, uiAccessFlags);
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::Open(SFatDirectoryEntry* psEntry, uint8 uiAccessFlags) noexcept
{
	mcCache.Init(mpcVolume->GetFileDrive(), mpcVolume->GetClusterSize(), mpcVolume->GetSectorSize(), mpuiCache);

	return OpenFileByEntry(psEntry, uiAccessFlags);
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::OpenFileByEntry(SFatDirectoryEntry* psEntry, uint8 uiAccessFlags) noexcept
{
	EFatCode	eResult;

	uiAccessFlags |= FAT_FILE_ACCESS_READ;
	if (uiAccessFlags & (FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_APPEND | FAT_FILE_ACCESS_OVERWRITE))
	{
		uiAccessFlags |= FAT_FILE_ACCESS_WRITE;
	}

	if (psEntry->uiAttributes & FAT_ATTR_DIRECTORY)
	{
		return FAT_NOT_A_FILE;
	}
	if ((psEntry->uiAttributes & FAT_ATTR_READ_ONLY) && (uiAccessFlags & FAT_FILE_ACCESS_WRITE))
	{
		return FAT_FILE_IS_READ_ONLY;
	}

	msFile.sDirectoryEntry = *psEntry;
	msFile.uiFileSize = psEntry->uiSize;
	msFile.uiAccessFlags = uiAccessFlags;
	msFile.uiMagic = FAT_OPEN_HANDLE_MAGIC;
	msFile.bBusy = false;

	msFile.uiFilePositionCluster = GetFirstClusterFromFatEntry(&psEntry->sRaw, IsFat32Volume());

	if (uiAccessFlags & FAT_FILE_ACCESS_APPEND)
	{
		eResult = Seek(0, FAT_SEEK_END);
		if (eResult != FAT_SUCCESS)
		{
			msFile.uiMagic = 0;
			return eResult;
		}
	}
	else if (uiAccessFlags & FAT_FILE_ACCESS_OVERWRITE)
	{
		eResult = mpcVolume->FreeDirectoryEntry(&msFile.sDirectoryEntry);
		if (eResult != FAT_SUCCESS)
		{
			msFile.uiMagic = 0;
			return eResult;
		}

		msFile.uiFileSize = 0;
		msFile.uiFilePosition = 0;
		msFile.uiFilePositionCluster = 0;
	}
	else
	{
		msFile.uiFilePosition = 0;
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatFile::FatFileGetUniqueId(void) noexcept
{
	return GetFirstClusterFromFatEntry(&msFile.sDirectoryEntry.sRaw, IsFat32Volume());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::CounterClustersInFile(uint32* puiClustersInFile, fatEntry* puiPreviousCluster, fatEntry uiFirstCluster) noexcept
{
	EFatCode	eResult;
	fatEntry	uiCluster;
	fatEntry	uiPreviousCluster;
	uint32		uiClustersInFile;
	fatEntry	uiNextCluster;

	uiClustersInFile = 0;
	uiPreviousCluster = mpcVolume->GetEndOfClusterMarker();
	if (uiFirstCluster != 0)
	{
		uiCluster = uiFirstCluster;
		while (!mpcVolume->FatIsEOFEntry(uiCluster))
		{
			eResult = mpcVolume->GetNextClusterEntry(uiCluster, &uiNextCluster);
			if (eResult != FAT_SUCCESS)
			{
				return eResult;
			}

			uiClustersInFile++;
			uiPreviousCluster = uiCluster;
			uiCluster = uiNextCluster;
		}
	}

	*puiPreviousCluster = uiPreviousCluster;
	*puiClustersInFile = uiClustersInFile;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::AllocateClusters(uint32 uiBytes) noexcept
{
	EFatCode	eResult;
	fatEntry	uiNewCluster;
	uint32		uiClustersNeeded;
	uint32		uiClustersInFile;
	fatEntry	uiFirstCluster;
	fatEntry	uiPreviousCluster;

	if (msFile.uiMagic != FAT_OPEN_HANDLE_MAGIC)
	{
		return FAT_INVALID_HANDLE;
	}

	if (msFile.bBusy)
	{
		return FAT_FILE_HANDLE_IN_USE;
	}
	msFile.bBusy = true;

	uiFirstCluster = CalculateFirstCluster();

	eResult = CounterClustersInFile(&uiClustersInFile, &uiPreviousCluster, uiFirstCluster);
	if (eResult != FAT_SUCCESS)
	{
		msFile.bBusy = false;
		return eResult;
	}

	uiClustersNeeded = mpcVolume->BytesToClusters(uiBytes + mpcVolume->GetClusterSize() - 1);

	if (uiClustersNeeded > uiClustersInFile)
	{
		uiClustersNeeded = uiClustersNeeded - uiClustersInFile;
	}
	else
	{
		msFile.bBusy = false;
		return FAT_SUCCESS;
	}

	eResult = mpcVolume->AllocateClusters(uiClustersNeeded, uiFirstCluster, &uiNewCluster, uiPreviousCluster);
	if (eResult != FAT_SUCCESS)
	{
		msFile.bBusy = false;
		return eResult;
	}

	eResult = mpcVolume->UpdateDirectoryEntry(&msFile.sDirectoryEntry, uiFirstCluster, uiNewCluster, uiClustersInFile);
	if (eResult != FAT_SUCCESS)
	{
		msFile.bBusy = false;
		return eResult;
	}

	msFile.bBusy = false;
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatFile::CalculateFirstCluster(void) noexcept
{
	return GetFirstClusterFromFatEntry(&msFile.sDirectoryEntry.sRaw, IsFat32Volume());
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::CalculateSeekPosition(uint32 offset, EFatSeek eSeekMode, uint32* puiBytePositionInFile) noexcept
{
	switch (eSeekMode)
	{
	case FAT_SEEK_START:
		{
			*puiBytePositionInFile = offset;
			return FAT_SUCCESS;
		}

	case FAT_SEEK_CURRENT:
		{
			*puiBytePositionInFile = msFile.uiFilePosition + offset;
			return FAT_SUCCESS;
		}

	case FAT_SEEK_END:
		{
			*puiBytePositionInFile = msFile.uiFileSize - offset;
			return FAT_SUCCESS;
		}

	default:
		{
			*puiBytePositionInFile = 0;
			return FAT_SEEK_FAILED;
		}
	}
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::Seek(uint32 offset, EFatSeek eSeekMode) noexcept
{
	uint32		uiBytePositionInFile;
	uint32		uiClusterIndex;
	uint32		uiStartIndex;
	uint32		uiPositionIndex;
	fatEntry	uiStartCluster;
	fatEntry	uiNext;
	bool		bEndOfFullCluster;
	EFatCode	eResult;

	if (msFile.uiMagic != FAT_OPEN_HANDLE_MAGIC)
	{
		return FAT_INVALID_HANDLE;
	}

	if (msFile.bBusy)
	{
		return FAT_FILE_HANDLE_IN_USE;
	}

	eResult = CalculateSeekPosition(offset, eSeekMode, &uiBytePositionInFile);
	RETURN_ON_FAT_FAILURE(eResult);

	msFile.bBusy = true;

	if (uiBytePositionInFile > msFile.uiFileSize)
	{
		msFile.bBusy = false;
		return FAT_SEEK_FAILED;
	}

	uiClusterIndex = mpcVolume->BytesToClusters(uiBytePositionInFile);

	//The end of a file that fills its last cluster: its cluster is the last one, unless a write has added one after it.
	//The last is found first, then the one after it is looked for.
	bEndOfFullCluster = (uiBytePositionInFile == msFile.uiFileSize) && (uiClusterIndex > 0) && (mpcVolume->OffsetInCluster(uiBytePositionInFile) == 0);
	if (bEndOfFullCluster)
	{
		uiClusterIndex--;
	}

	//A FAT chain only goes forward: walk on from the position's cluster if it isn't past the new one, else from the first.
	//The position's cluster is at the position's index, except at the end of a file that fills its last cluster (the last
	//or the one after it, which isn't known).
	uiStartCluster = CalculateFirstCluster();
	uiStartIndex = 0;
	if ((msFile.uiFilePositionCluster != 0) && !((msFile.uiFilePosition == msFile.uiFileSize) && (msFile.uiFilePosition > 0) && (mpcVolume->OffsetInCluster(msFile.uiFilePosition) == 0)))
	{
		uiPositionIndex = mpcVolume->BytesToClusters(msFile.uiFilePosition);
		if (uiPositionIndex <= uiClusterIndex)
		{
			uiStartCluster = msFile.uiFilePositionCluster;
			uiStartIndex = uiPositionIndex;
		}
	}

	msFile.uiFilePositionCluster = uiStartCluster;
	if (uiClusterIndex > uiStartIndex)
	{
		eResult = mpcVolume->SeekByClusterCount(msFile.uiFilePositionCluster, uiClusterIndex - uiStartIndex, &msFile.uiFilePositionCluster);
		if (eResult != FAT_SUCCESS)
		{
			msFile.bBusy = false;
			return FAT_CORRUPTED_FILE;
		}
	}

	if (bEndOfFullCluster && (msFile.uiFilePositionCluster != 0) && !mpcVolume->FatIsEOFEntry(msFile.uiFilePositionCluster))
	{
		if ((mpcVolume->GetNextClusterEntry(msFile.uiFilePositionCluster, &uiNext) == FAT_SUCCESS) && (uiNext != 0) && !mpcVolume->FatIsEOFEntry(uiNext))
		{
			msFile.uiFilePositionCluster = uiNext;
		}
	}

	msFile.uiFilePosition = uiBytePositionInFile;

	msFile.bBusy = false;
	return FAT_SUCCESS;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::ValidateCanWrite(void) noexcept
{
	if (msFile.uiMagic != FAT_OPEN_HANDLE_MAGIC)
	{
		return FAT_INVALID_HANDLE;
	}
	if (!(msFile.uiAccessFlags & FAT_FILE_ACCESS_WRITE))
	{
		return FAT_FILE_NOT_OPENED_FOR_WRITE_ACCESS;
	}
	if (msFile.bBusy)
	{
		return FAT_FILE_HANDLE_IN_USE;
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::PotentiallyAllocateClusters(uint32 uiLength) noexcept
{
	EFatCode	eResult;
	uint32		uiOverFileLength;

	if ((msFile.uiFilePosition + uiLength) > msFile.uiFileSize)
	{
		uiOverFileLength = (msFile.uiFilePosition + uiLength);
		eResult = AllocateClusters(uiOverFileLength);
		RETURN_ON_FAT_FAILURE(eResult);

		eResult = Seek(msFile.uiFilePosition, FAT_SEEK_START);
		RETURN_ON_FAT_FAILURE(eResult);
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
FAT_WRITE_ENTRY EFatCode CFatFile::Write(uint8* puiSource, lsize uiLength) noexcept
{
	EFatCode	eResult;

	eResult = ValidateCanWrite();
	RETURN_ON_FAT_FAILURE(eResult);

	if (uiLength > MAX_UINT32)
	{
		return FAT_INVALID_PARAMETERS;
	}
	if (uiLength == 0)
	{
		//Nothing changes.  An empty file has no cluster: the cache would write into cluster 0's sectors.
		return FAT_SUCCESS;
	}

	eResult = PotentiallyAllocateClusters((uint32)uiLength);
	RETURN_ON_FAT_FAILURE(eResult);

	eResult = WriteIntoExistingClusters((uint32)uiLength, puiSource);
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::WriteIntoExistingClusters(uint32 uiBytesRemaining, uint8* puiSource) noexcept
{
	EFatCode	uiResult;
	bool		bSuccess;
	uint32		uiFirstSectorOfCluster;
	uint32		uiClustersInFile;
	uint32		uiWriteClusterIndex;
	uint16		uiWriteOffsetInCluster;
	uint16		uiPreviousMaximumOffset;
	uint32		uiBytesWritten;

	msFile.bBusy = true;

	for (;;)
	{
		uiFirstSectorOfCluster = mpcVolume->CalculateFirstSectorOfCluster(msFile.uiFilePositionCluster);
		uiClustersInFile = mpcVolume->BytesToClusters(msFile.uiFileSize);
		uiWriteClusterIndex = mpcVolume->BytesToClusters(msFile.uiFilePosition);
		uiWriteOffsetInCluster = mpcVolume->OffsetInCluster(msFile.uiFilePosition);
		if (uiWriteClusterIndex < uiClustersInFile)
		{
			uiPreviousMaximumOffset = mpcVolume->GetClusterSize();
		}
		else
		{
			uiPreviousMaximumOffset = mpcVolume->OffsetInCluster(msFile.uiFileSize);
		}

		uiBytesWritten = uiBytesRemaining;
		bSuccess = mcCache.Write(puiSource, msFile.uiFilePositionCluster, uiFirstSectorOfCluster, uiWriteOffsetInCluster, &uiBytesRemaining, uiPreviousMaximumOffset);
		if (!bSuccess)
		{
			msFile.bBusy = false;
			return FAT_CANNOT_WRITE_MEDIA;
		}

		uiBytesWritten -= uiBytesRemaining;

		puiSource += uiBytesWritten;
		msFile.uiFilePosition += uiBytesWritten;
		if (msFile.uiFilePosition > msFile.uiFileSize)
		{
			msFile.uiFileSize = msFile.uiFilePosition;
		}

		if (uiBytesRemaining == 0)
		{
			uiResult = StepToClusterOfPosition();
			msFile.bBusy = false;
			return uiResult;
		}

		uiResult = mpcVolume->GetNextClusterEntry(msFile.uiFilePositionCluster, &msFile.uiFilePositionCluster);
		if (uiResult != FAT_SUCCESS)
		{
			msFile.bBusy = false;
			return uiResult;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::ValidateCanRead(void) noexcept
{
	if (msFile.uiMagic != FAT_OPEN_HANDLE_MAGIC)
	{
		return FAT_INVALID_HANDLE;
	}

	if (msFile.bBusy)
	{
		return FAT_FILE_HANDLE_IN_USE;
	}
	return FAT_SUCCESS;
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::Read(uint8* puiDestination, lsize uiLength, lsize* puiBytesRead) noexcept
{
	EFatCode	eResult;

	eResult = ValidateCanRead();
	RETURN_ON_FAT_FAILURE(eResult);

	if (uiLength > MAX_UINT32)
	{
		uiLength = MAX_UINT32;  //A FAT file is never longer than 4GB.
	}

	return ReadFromClusters((uint32)uiLength, puiBytesRead, puiDestination);
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::ReadFromClusters(uint32 uiBytesRemaining, lsize* puiBytesRead, uint8* puiDestination) noexcept
{
	EFatCode	eResult;
	bool		bSuccess;
	uint32		uiFirstSector;
	uint32		uiClustersInFile;
	uint32		uiReadClusterIndex;
	uint16		uiReadOffsetInCluster;
	uint16		uiPreviousMaximumOffset;
	uint32		uiBytesRead;
	lsize		uiTotalBytesRead;

	if (msFile.uiFileSize == 0 || msFile.uiFilePositionCluster == 0 || msFile.uiFilePosition >= msFile.uiFileSize)
	{
		*puiBytesRead = 0;
		return FAT_SUCCESS;
	}

	msFile.bBusy = true;
	uiTotalBytesRead = 0;
	for (;;)
	{
		uiFirstSector = mpcVolume->CalculateFirstSectorOfCluster(msFile.uiFilePositionCluster);
		uiClustersInFile = mpcVolume->BytesToClusters(msFile.uiFileSize);
		uiReadClusterIndex = mpcVolume->BytesToClusters(msFile.uiFilePosition);
		uiReadOffsetInCluster = mpcVolume->OffsetInCluster(msFile.uiFilePosition);
		if (uiReadClusterIndex < uiClustersInFile)
		{
			uiPreviousMaximumOffset = mpcVolume->GetClusterSize();
		}
		else
		{
			uiPreviousMaximumOffset = mpcVolume->OffsetInCluster(msFile.uiFileSize);
		}

		uiBytesRead = uiBytesRemaining;
		bSuccess = mcCache.Read(puiDestination, msFile.uiFilePositionCluster, uiFirstSector, uiReadOffsetInCluster, &uiBytesRemaining, uiPreviousMaximumOffset);
		uiBytesRead -= uiBytesRemaining;

		uiTotalBytesRead += uiBytesRead;
		puiDestination += uiBytesRead;
		msFile.uiFilePosition += uiBytesRead;
		if (msFile.uiFilePosition >= msFile.uiFileSize)
		{
			msFile.uiFilePosition = msFile.uiFileSize;
			uiBytesRemaining = 0;
		}

		if (!bSuccess)
		{
			msFile.bBusy = false;
			SafeAssign(puiBytesRead, uiTotalBytesRead);
			return FAT_CANNOT_READ_MEDIA;
		}

		if (uiBytesRemaining == 0)
		{
			eResult = StepToClusterOfPosition();
			msFile.bBusy = false;
			SafeAssign(puiBytesRead, uiTotalBytesRead);
			return eResult;
		}

		eResult = mpcVolume->GetNextClusterEntry(msFile.uiFilePositionCluster, &msFile.uiFilePositionCluster);
		if (eResult != FAT_SUCCESS)
		{
			msFile.bBusy = false;
			SafeAssign(puiBytesRead, uiTotalBytesRead);
			return eResult;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A read or write that ends on a cluster boundary inside the file leaves
// the position at the start of the next cluster: move to it, as Seek does.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::StepToClusterOfPosition(void) noexcept
{
	if ((mpcVolume->OffsetInCluster(msFile.uiFilePosition) == 0) && (msFile.uiFilePosition < msFile.uiFileSize))
	{
		return mpcVolume->GetNextClusterEntry(msFile.uiFilePositionCluster, &msFile.uiFilePositionCluster);
	}
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFatFile::IsFat32Volume(void) const noexcept
{
	return mpcVolume->GetFileSystemType() == FAT_FS_TYPE_FAT32;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::FlushCacheUpdateAccess(void) noexcept
{
	SFatCache	sBuffer;

	msFile.bBusy = true;

	if (!mcCache.Flush())
	{
		msFile.bBusy = false;
		return FAT_CANNOT_WRITE_MEDIA;
	}

	//Only once the data is on the drive.
	msFile.sDirectoryEntry.sRaw.uEntry.sFatRawCommon.uiSize = msFile.uiFileSize;
	FatSetModifyDateTime(&msFile.sDirectoryEntry.sRaw);
	msFile.sDirectoryEntry.sRaw.uEntry.sFatRawCommon.uiAccessDate = msFile.sDirectoryEntry.sRaw.uEntry.sFatRawCommon.uiModifyDate;

	sBuffer = mpcVolume->ReadSector(msFile.sDirectoryEntry.uiSectorAddress);
	if (!sBuffer.IsValid())
	{
		msFile.bBusy = false;
		return FAT_CANNOT_READ_MEDIA;
	}

	memcpy(sBuffer.Get() + msFile.sDirectoryEntry.uiSectorOffset, &msFile.sDirectoryEntry.sRaw, sizeof(SFatRawDirectoryEntry));
	mpcVolume->DirtySector(sBuffer);

	msFile.bBusy = false;
	return FAT_SUCCESS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
FAT_WRITE_ENTRY EFatCode CFatFile::Flush(void) noexcept
{
	EFatCode	eResult;

	eResult = ValidateCanRead();
	RETURN_ON_FAT_FAILURE(eResult);

	if (msFile.uiAccessFlags & FAT_FILE_ACCESS_WRITE)
	{
		eResult = FlushCacheUpdateAccess();
		RETURN_ON_FAT_FAILURE(eResult);
	}
	return FAT_SUCCESS;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
FAT_WRITE_ENTRY EFatCode CFatFile::Truncate(void) noexcept
{
	EFatCode	eResult;

	eResult = ValidateCanWrite();
	RETURN_ON_FAT_FAILURE(eResult);

	msFile.bBusy = true;
	if (msFile.uiFilePosition > 0)
	{
		eResult = TruncateAfterPosition();
	}
	else
	{
		mcCache.Clear();
		eResult = mpcVolume->FreeDirectoryEntry(&msFile.sDirectoryEntry);
		if (eResult == FAT_SUCCESS)
		{
			msFile.uiFileSize = 0;
			msFile.uiFilePositionCluster = 0;
		}
	}
	msFile.bBusy = false;
	return eResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Truncate at a position that isn't the file's start: the clusters after the
// last one kept are freed.  The cluster cached may be one of them, so what
// changed in it is written first and it is let go.
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::TruncateAfterPosition(void) noexcept
{
	EFatCode	eResult;
	fatEntry	uiFatEntry;
	uint32		uiLastCluster;

	if (!mcCache.Flush())
	{
		return FAT_CANNOT_WRITE_MEDIA;
	}
	mcCache.Clear();

	//The last cluster kept holds the byte before the position (on a cluster boundary the position's cluster goes too).
	uiLastCluster = msFile.uiFilePositionCluster;
	if (mpcVolume->OffsetInCluster(msFile.uiFilePosition) == 0)
	{
		eResult = mpcVolume->SeekByClusterCount(CalculateFirstCluster(), mpcVolume->BytesToClusters(msFile.uiFilePosition) - 1, &uiLastCluster);
		RETURN_ON_FAT_FAILURE(eResult);
		msFile.uiFilePositionCluster = uiLastCluster;
	}

	eResult = mpcVolume->GetNextClusterEntry(uiLastCluster, &uiFatEntry);
	RETURN_ON_FAT_FAILURE(eResult);

	msFile.uiFileSize = msFile.uiFilePosition;
	if (mpcVolume->FatIsEOFEntry(uiFatEntry))
	{
		return FAT_SUCCESS;
	}

	eResult = mpcVolume->FreeChain(uiFatEntry);
	RETURN_ON_FAT_FAILURE(eResult);
	return mpcVolume->SetClusterEntry(uiLastCluster, mpcVolume->GetEndOfClusterMarker());
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFatCode CFatFile::Close(void) noexcept
{
	EFatCode	eResult;

	if (msFile.uiMagic != FAT_OPEN_HANDLE_MAGIC)
	{
		mcCache.Kill();
		return FAT_INVALID_HANDLE;
	}
	if (msFile.bBusy)
	{
		return FAT_FILE_HANDLE_IN_USE;
	}

	//Closed whether or not it could be written: its cache is gone.
	eResult = Flush();
	msFile.uiMagic = 0;
	mcCache.Kill();
	return eResult;
}
#endif // __W65C816_ASSEMBLY__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFatFile::GetShortFileName(void) const noexcept
{
	if (mszName[0] == '\0')
	{
		return "<NOT YET SET>";
	}
	else
	{
		return mszName;
	}
}


#ifndef __W65C816_ASSEMBLY__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CFatFile::Size(void) noexcept { return msFile.uiFileSize; }
uint32 CFatFile::Tell(void) noexcept { return msFile.uiFilePosition; }
bool CFatFile::IsBusy(void) const noexcept { return msFile.bBusy; }
uint8 CFatFile::GetAccessFlags(void) const noexcept { return msFile.uiAccessFlags; }
#endif // __W65C816_ASSEMBLY__



//////////////////////////////////////////////////////////////////////////
//
// The buffer the next Open caches a cluster in: the volume's
// GetClusterSize bytes, kept until the file is closed.  NULL (as after
// Init) mallocs it.  Outside the W65C816's assembly, which reads
// mpuiCache when it opens.
//
//////////////////////////////////////////////////////////////////////////
void CFatFile::SetCache(uint8* puiCache) noexcept
{
	mpuiCache = puiCache;
}

