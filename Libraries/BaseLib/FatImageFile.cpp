#include <stdlib.h>
#include <string.h>
#include "DiskFile.h"
#include "FileUtil.h"
#include "FatVolume.h"
#include "FatFile.h"
#include "ArrayChars.h"
#include "Latin1.h"
#include "FatImageFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: Open makes them and sets mbOpen, which whatever uses them asks for first.
void CFatImage::Init(void)
{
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
// Opens the image file szImage and mounts its volume.  False if it can't
// be read or has no FAT volume.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::Open(const char* szImage)
{
	bool	bResult;

	Close();
	bResult = mcDrive.Init(szImage);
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
	mbOpen = bResult;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A name this computer's file system gave, appended as UTF-8: Linux's are
// UTF-8 already, and the others' are taken as Latin-1.
//
//////////////////////////////////////////////////////////////////////////
static void AppendDiskName(const char* szDiskName, CChars* pszUTF8)
{
#ifdef LINUX_GNU
	pszUTF8->Append(szDiskName);
#else
	Latin1ToUTF8(szDiskName, pszUTF8);
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
// Each folder szName (\Games\Mod\song.mod) is in is made if it isn't
// there: \Games, then \Games\Mod.  False if one can't be (a file has
// its name).  szName is as the volume has it, in Latin-1.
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
	CChars		szFatName;
	EFatCode	eResult;
	bool		bResult;

	if (!mbOpen)
	{
		return false;
	}
	szFatName.Init();
	bResult = UTF8ToLatin1(szName, &szFatName) && MakeFolders(szFatName.Text());
	if (bResult)
	{
		eResult = mcVolume.CreateDirectory(szFatName.Text());
		bResult = (eResult == FAT_SUCCESS) || (eResult == FAT_FILENAME_ALREADY_EXISTS);
	}
	szFatName.Kill();
	return bResult;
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
	CChars		szFatName;
	bool		bResult;

	if (!mbOpen)
	{
		return false;
	}
	szFatName.Init();
	if (!UTF8ToLatin1(szName, &szFatName))
	{
		szFatName.Kill();
		return false;
	}
	cFile.Init(&mcVolume);
	bResult = MakeFolders(szFatName.Text());
	bResult = bResult && cFile.Open(szFatName.Text(), FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_OVERWRITE | FAT_FILE_ACCESS_WRITE) == FAT_SUCCESS;
	bResult = bResult && (cFile.Write((uint8*)pvData, uiSize) == FAT_SUCCESS);
	bResult &= cFile.Close() == FAT_SUCCESS;
	szFatName.Kill();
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
		szPath.Init(szName)->Append('\\');
		AppendDiskName(szEntry.Text(), &szPath);
		bResult = PutDiskFile(szPath.Text(), aszFiles.GetText(i));
		szPath.Kill();
	}
	for (i = 0; bResult && (i < aszFolders.NumElements()); i++)
	{
		szEntry.Clear();
		szDirectory.Clear();
		cFileUtil.SplitPath(aszFolders.GetText(i), &szEntry, &szDirectory);  //It appends.
		szPath.Init(szName)->Append('\\');
		AppendDiskName(szEntry.Text(), &szPath);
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
// The image as it is now written to the file szImage: the one it came
// from has the sectors changed written into it, another is made a copy
// with them (CImageFileDrive::Save).  The volume is unmounted first, which
// writes FAT32's free cluster count and every changed sector, and mounted
// again after for more Puts.
//
//////////////////////////////////////////////////////////////////////////
bool CFatImage::Save(const char* szImage)
{
	bool	bResult;

	if (!mbOpen)
	{
		return false;
	}
	bResult = mcVolume.Unmount() == FAT_SUCCESS;
	bResult = bResult && mcDrive.Save(szImage);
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



//A disk image file's FAT volume mounted to be read, for the FatGet...FromImage functions.
class CFatImageVolume
{
public:
	CImageFileDrive	mcDrive;		//Only read: nothing is saved.
	CFatVolume		mcVolume;
	bool			mbMountTried;

	//Opens szImage and mounts its volume: false if the image can't be read or has no FAT volume.  Kill it either way.
	bool Init(const char* szImage)
	{
		mbMountTried = false;
		if (!mcDrive.Init(szImage))
		{
			return false;
		}
		mbMountTried = true;
		return mcVolume.Mount(&mcDrive) == FAT_SUCCESS;
	}

	void Kill(void)
	{
		if (mbMountTried)
		{
			mcVolume.Unmount();		//After a Mount that failed too: it frees what Mount made.
		}
		mcDrive.Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FatGetFileFromImage(const char* szImage, const char* szName, void** ppvData, size* puiSize)
{
	CFatImageVolume	cImage;
	CFatFile		cFile;
	lsize			uiRead;
	uint8*			puiData;
	CChars			szFatName;
	bool			bResult;

	*ppvData = NULL;
	*puiSize = 0;
	puiData = NULL;
	szFatName.Init();
	bResult = cImage.Init(szImage) && UTF8ToLatin1(szName, &szFatName);
	if (bResult)
	{
		cFile.Init(&cImage.mcVolume);
		bResult = cFile.Open(szFatName.Text(), FAT_FILE_ACCESS_READ) == FAT_SUCCESS;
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
	cImage.Kill();
	szFatName.Kill();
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
	CFatImageVolume	cImage;
	CChars			szFatName;
	bool			bResult;

	memset(psEntry, 0, sizeof(SFatDirectoryEntry));
	szFatName.Init();
	bResult = cImage.Init(szImage) && UTF8ToLatin1(szName, &szFatName);
	bResult = bResult && (cImage.mcVolume.GetFileEntry(szFatName.Text(), psEntry) == FAT_SUCCESS) && (psEntry->szName[0] != '\0');
	szFatName.Kill();
	cImage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool FatGetSpaceFromImage(const char* szImage, uint32* puiClusters, uint32* puiFreeClusters, uint32* puiClusterSize)
{
	CFatImageVolume	cImage;
	bool			bResult;

	*puiClusters = 0;
	*puiFreeClusters = 0;
	*puiClusterSize = 0;
	bResult = cImage.Init(szImage) && (cImage.mcVolume.CountFreeClusters(puiFreeClusters) == FAT_SUCCESS);
	if (bResult)
	{
		*puiClusters = cImage.mcVolume.GetNumClusters();
		*puiClusterSize = cImage.mcVolume.GetClusterSize();
	}
	cImage.Kill();
	return bResult;
}
