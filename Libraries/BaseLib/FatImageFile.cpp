#include <stdlib.h>
#include <string.h>
#include "DiskFile.h"
#include "FileUtil.h"
#include "MemoryDrive.h"
#include "FatVolume.h"
#include "FatFile.h"
#include "ArrayChars.h"
#include "FatImageFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatImage::Init(void)
{
	muiSize = 0;
	mbOpen = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatImage::Kill(void)
{
	Close();
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the image file szImage into memory and mounts its volume.  False
// if it can't be read or has no FAT volume.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::Open(const char* szImage)
{
	CDiskFile	cImage;
	filePos		iSize;
	bool		bResult;

	Close();
	cImage.Init(szImage);
	if (!cImage.Open(EFM_Read))
	{
		cImage.Kill();
		return false;
	}
	iSize = cImage.Size();
	bResult = (iSize > 0) && mcDrive.Init((uint64)iSize, 512);
	if (bResult)
	{
		muiSize = (uint64)iSize;
		bResult = cImage.Read(mcDrive.GetMemory(), (lsize)iSize, 1) == 1;
		if (bResult)
		{
			bResult = mcVolume.Mount(&mcDrive) == FAT_SUCCESS;
			if (!bResult)
			{
				//Unmount frees the sector cache Mount made, even after a mount that failed.
				mcVolume.Unmount();
			}
		}
		if (!bResult)
		{
			mcDrive.Kill();
		}
	}
	cImage.Close();
	cImage.Kill();
	mbOpen = bResult;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each folder szName (\Games\Mod\song.mod) is in is made if it isn't
// there: \Games, then \Games\Mod.  False if one can't be (a file has
// its name).
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::MakeFolders(const char* szName)
{
	char		szFolder[FAT_MAX_PATH + 1];
	size		uiLength;
	size		i;
	EFatCode	eResult;

	uiLength = strlen(szName);
	if (uiLength > FAT_MAX_PATH)
	{
		return false;
	}
	for (i = 1; i < uiLength; i++)
	{
		if ((szName[i] != '\\') && (szName[i] != '/'))
		{
			continue;
		}
		memcpy(szFolder, szName, i);
		szFolder[i] = '\0';
		eResult = mcVolume.CreateDirectory(szFolder);
		if ((eResult != FAT_SUCCESS) && (eResult != FAT_FILENAME_ALREADY_EXISTS))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder szName and those it is in, made if they aren't there.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::MakeFolder(const char* szName)
{
	EFatCode	eResult;

	if (!mbOpen || !MakeFolders(szName))
	{
		return false;
	}
	eResult = mcVolume.CreateDirectory((char*)szName);
	return (eResult == FAT_SUCCESS) || (eResult == FAT_FILENAME_ALREADY_EXISTS);
}


//////////////////////////////////////////////////////////////////////////
//
// uiSize bytes as the file szName, replacing it if it is there.  False
// if it can't be written (the volume is full, a folder it is in is a
// file).
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::PutFile(const char* szName, void* pvData, size uiSize)
{
	CFatFile	cFile;
	bool		bResult;

	if (!mbOpen)
	{
		return false;
	}
	cFile.Init(&mcVolume);
	bResult = MakeFolders(szName);
	bResult = bResult && cFile.Open(szName, FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_OVERWRITE | FAT_FILE_ACCESS_WRITE) == FAT_SUCCESS;
	bResult = bResult && (cFile.Write((uint8*)pvData, uiSize) == FAT_SUCCESS);
	bResult &= cFile.Close() == FAT_SUCCESS;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes of the file szFile on this computer as szName.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::PutDiskFile(const char* szName, const char* szFile)
{
	CFileUtil	cFileUtil;
	size		uiSize;
	void*		pvData;
	bool		bResult;

	pvData = cFileUtil.ReadAll(szFile, &uiSize);
	if (pvData == NULL)
	{
		return false;
	}
	bResult = PutFile(szName, pvData, uiSize);
	free(pvData);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder szFolder on this computer, with every file and folder in
// it, as the folder szName: its files in the order this computer lists
// them (CFileUtil's: by name), so FAT lists them in that order too, then
// its folders.  Files already there are replaced; others are left.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::PutDiskFolder(const char* szName, const char* szFolder)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	CArrayChars	aszFolders;
	CChars		szPath;
	CChars		szEntry;
	CChars		szDirectory;
	size		i;
	bool		bResult;

	if (!cFileUtil.IsDirectory(szFolder) || !MakeFolder(szName))
	{
		return false;
	}
	aszFiles.Init();
	aszFolders.Init();
	bResult = cFileUtil.FindAllFiles(szFolder, &aszFiles, false, true);
	cFileUtil.FindAllDirectories(szFolder, &aszFolders, true);
	szEntry.Init();
	szDirectory.Init();
	for (i = 0; bResult && (i < aszFiles.NumElements()); i++)
	{
		szEntry.Clear();
		szDirectory.Clear();
		cFileUtil.SplitPath(aszFiles.GetText(i), &szEntry, &szDirectory);  //It appends.
		szPath.Init(szName)->Append('\\')->Append(szEntry);
		bResult = PutDiskFile(szPath.Text(), aszFiles.GetText(i));
		szPath.Kill();
	}
	for (i = 0; bResult && (i < aszFolders.NumElements()); i++)
	{
		szEntry.Clear();
		szDirectory.Clear();
		cFileUtil.SplitPath(aszFolders.GetText(i), &szEntry, &szDirectory);  //It appends.
		szPath.Init(szName)->Append('\\')->Append(szEntry);
		bResult = PutDiskFolder(szPath.Text(), aszFolders.GetText(i));
		szPath.Kill();
	}
	szDirectory.Kill();
	szEntry.Kill();
	aszFolders.Kill();
	aszFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The image as it is now written to the file szImage, replacing it.  The
// volume is unmounted first, which writes FAT32's free cluster count and
// every changed sector, and mounted again after for more Puts.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::Save(const char* szImage)
{
	CDiskFile	cImage;
	bool		bResult;

	if (!mbOpen)
	{
		return false;
	}
	bResult = mcVolume.Unmount() == FAT_SUCCESS;
	if (bResult)
	{
		cImage.Init(szImage);
		bResult = cImage.Open(EFM_Write_Replace);
		bResult = bResult && (cImage.Write(mcDrive.GetMemory(), (lsize)muiSize, 1) == 1);
		bResult &= cImage.Close();
		cImage.Kill();
	}
	if (mcVolume.Mount(&mcDrive) != FAT_SUCCESS)
	{
		mcVolume.Unmount();
		mcDrive.Kill();
		mbOpen = false;
		return false;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFatImage::Close(void)
{
	if (mbOpen)
	{
		mcVolume.Unmount();
		mcDrive.Kill();
		mbOpen = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if the image can't be read or written, has no FAT volume, or the
// file can't be written on it (the image is then left as it was).
//
//////////////////////////////////////////////////////////////////////////
bool FatPutFileOnImage(const char* szImage, const char* szName, void* pvData, size uiSize)
{
	CFatImage	cImage;
	bool		bResult;

	cImage.Init();
	bResult = cImage.Open(szImage);
	bResult = bResult && cImage.PutFile(szName, pvData, uiSize);
	bResult = bResult && cImage.Save(szImage);
	cImage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// False if szFile can't be read, or as FatPutFileOnImage.
//
//////////////////////////////////////////////////////////////////////////
bool FatPutDiskFileOnImage(const char* szImage, const char* szName, const char* szFile)
{
	CFileUtil	cFileUtil;
	size		uiSize;
	void*		pvData;
	bool		bResult;

	pvData = cFileUtil.ReadAll(szFile, &uiSize);
	if (pvData == NULL)
	{
		return false;
	}
	bResult = FatPutFileOnImage(szImage, szName, pvData, uiSize);
	free(pvData);
	return bResult;
}



#define FAT_IMAGE_SECTOR_SIZE	512


//A disk image file as a drive that can only be read, a sector at a time from the file.
class CFatImageDrive : public CFileDrive
{
protected:
	CDiskFile*	mpcImage;

public:
	void	Init(CDiskFile* pcImage, uint64 uiSize)
	{
		CFileDrive::Init(FAT_IMAGE_SECTOR_SIZE);
		mpcImage = pcImage;
		muiMaxSector = uiSize / FAT_IMAGE_SECTOR_SIZE;
	}

	void	Kill(void) override
	{
		mpcImage = NULL;
	}

	bool	Read(uint64 uiSector, void* pvData) override
	{
		return Read(uiSector, 1, pvData);
	}

	bool	Read(uint64 uiSector, uint32 uiNumSectors, void* pvData) override
	{
		if (uiSector + uiNumSectors > muiMaxSector)
		{
			return false;
		}
		return mpcImage->Seek((filePos)(uiSector * FAT_IMAGE_SECTOR_SIZE), EFSO_SET) && (mpcImage->Read(pvData, (lsize)uiNumSectors * FAT_IMAGE_SECTOR_SIZE, 1) == 1);
	}

	bool	Write(uint64 uiSector, void* pvData) override						{ return false; }
	bool	Write(uint64 uiSector, uint32 uiNumSectors, void* pvData) override	{ return false; }
	bool	Erase(uint64 uiStartSector, uint64 uiStopSectorInclusive) override	{ return false; }
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FatGetFileFromImage(const char* szImage, const char* szName, void** ppvData, size* puiSize)
{
	CDiskFile		cImage;
	CFatImageDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	filePos			iSize;
	lsize			uiRead;
	uint8*			puiData;
	bool			bResult;

	*ppvData = NULL;
	*puiSize = 0;
	cImage.Init(szImage);
	if (!cImage.Open(EFM_Read))
	{
		cImage.Kill();
		return false;
	}
	iSize = cImage.Size();
	cDrive.Init(&cImage, (iSize > 0) ? (uint64)iSize : 0);
	puiData = NULL;
	bResult = (iSize > 0) && (cVolume.Mount(&cDrive) == FAT_SUCCESS);
	if (bResult)
	{
		cFile.Init(&cVolume);
		bResult = cFile.Open(szName, FAT_FILE_ACCESS_READ) == FAT_SUCCESS;
		if (bResult)
		{
			*puiSize = cFile.Size();
			puiData = (uint8*)malloc((*puiSize > 0) ? *puiSize : 1);
			uiRead = 0;
			bResult = (*puiSize == 0) || ((cFile.Read(puiData, *puiSize, &uiRead) == FAT_SUCCESS) && (uiRead == *puiSize));
		}

		//Whether or not it opened: Open makes the file's cluster cache before it looks for the file, and Close is what
		//frees it.
		cFile.Close();
	}
	cVolume.Unmount();
	cDrive.Kill();
	cImage.Close();
	cImage.Kill();
	if (!bResult)
	{
		free(puiData);
		*puiSize = 0;
		return false;
	}
	*ppvData = puiData;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FatGetEntryFromImage(const char* szImage, const char* szName, SFatDirectoryEntry* psEntry)
{
	CDiskFile		cImage;
	CFatImageDrive	cDrive;
	CFatVolume		cVolume;
	filePos			iSize;
	bool			bResult;

	memset(psEntry, 0, sizeof(SFatDirectoryEntry));
	cImage.Init(szImage);
	if (!cImage.Open(EFM_Read))
	{
		cImage.Kill();
		return false;
	}
	iSize = cImage.Size();
	cDrive.Init(&cImage, (iSize > 0) ? (uint64)iSize : 0);
	bResult = (iSize > 0) && (cVolume.Mount(&cDrive) == FAT_SUCCESS);
	if (bResult)
	{
		bResult = (cVolume.GetFileEntry(szName, psEntry) == FAT_SUCCESS) && (psEntry->szName[0] != '\0');
		cVolume.Unmount();
	}
	cDrive.Kill();
	cImage.Close();
	cImage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FatGetSpaceFromImage(const char* szImage, uint32* puiClusters, uint32* puiFreeClusters, uint32* puiClusterSize)
{
	CDiskFile		cImage;
	CFatImageDrive	cDrive;
	CFatVolume		cVolume;
	filePos			iSize;
	bool			bResult;

	*puiClusters = 0;
	*puiFreeClusters = 0;
	*puiClusterSize = 0;
	cImage.Init(szImage);
	if (!cImage.Open(EFM_Read))
	{
		cImage.Kill();
		return false;
	}
	iSize = cImage.Size();
	cDrive.Init(&cImage, (iSize > 0) ? (uint64)iSize : 0);
	bResult = (iSize > 0) && (cVolume.Mount(&cDrive) == FAT_SUCCESS);
	if (bResult)
	{
		bResult = cVolume.CountFreeClusters(puiFreeClusters) == FAT_SUCCESS;
		*puiClusters = cVolume.GetNumClusters();
		*puiClusterSize = cVolume.GetClusterSize();
		cVolume.Unmount();
	}
	cDrive.Kill();
	cImage.Close();
	cImage.Kill();
	return bResult;
}
