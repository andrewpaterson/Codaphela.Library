#include <stdlib.h>
#include <string.h>
#include "PointerFunctions.h"
#include "FileUtil.h"
#include "ImageFileDrive.h"


//////////////////////////////////////////////////////////////////////////
//
// The image file szImage as a drive of uiSectorSize byte sectors, opened
// to be read.  False if it can't be opened or is empty; Kill it either way.
// A part sector at the end isn't one of its sectors.
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Init(const char* szImage, uint32 uiSectorSize)
{
	filePos		iSize;
	CFileUtil	cFileUtil;

	CFileDrive::Init(uiSectorSize);
	muiMaxSector = 0;
	mszImage.Init(szImage);
	cFileUtil.FullPath(&mszImage);
	mmChanged.Init();
	mcImage.Init(szImage);
	mbOpen = mcImage.Open(EFM_Read);
	if (!mbOpen)
	{
		return false;
	}
	iSize = mcImage.Size();
	if (iSize <= 0)
	{
		return false;
	}
	muiMaxSector = (uint64)iSize / uiSectorSize;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The changes not saved are dropped.
//
//////////////////////////////////////////////////////////////////////////
void CImageFileDrive::Kill(void)
{
	FreeChanged();
	mmChanged.Kill();
	if (mbOpen)
	{
		mcImage.Close();
		mbOpen = false;
	}
	mcImage.Kill();
	mszImage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageFileDrive::FreeChanged(void)
{
	size	i;

	for (i = 0; i < mmChanged.NumElements(); i++)
	{
		SafeFree(*mmChanged.GetValue(i));
	}
	mmChanged.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Read(uint64 uiSector, void* pvData)
{
	return Read(uiSector, 1, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
// The sectors from the file, then any written or erased since over them.
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Read(uint64 uiSector, uint32 uiNumSectors, void* pvData)
{
	uint32	i;
	uint8**	ppuiChanged;
	uint8*	puiData;

	if (!mbOpen || (uiSector + uiNumSectors > muiMaxSector))
	{
		return false;
	}
	puiData = (uint8*)pvData;
	if (!mcImage.Seek((filePos)(uiSector * muiSectorSize), EFSO_SET) || (mcImage.Read(puiData, (lsize)uiNumSectors * muiSectorSize, 1) != 1))
	{
		return false;
	}
	if (mmChanged.NumElements() == 0)
	{
		return true;
	}
	for (i = 0; i < uiNumSectors; i++)
	{
		ppuiChanged = mmChanged.Get((int64)(uiSector + i));
		if (ppuiChanged)
		{
			if (*ppuiChanged)
			{
				memcpy(&puiData[(lsize)i * muiSectorSize], *ppuiChanged, muiSectorSize);
			}
			else
			{
				memset(&puiData[(lsize)i * muiSectorSize], 0, muiSectorSize);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Write(uint64 uiSector, void* pvData)
{
	return Write(uiSector, 1, pvData);
}


//////////////////////////////////////////////////////////////////////////
//
// The sectors kept in memory until Save.
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Write(uint64 uiSector, uint32 uiNumSectors, void* pvData)
{
	uint32	i;
	uint8**	ppuiChanged;
	uint8*	puiSector;

	if (!mbOpen || (uiSector + uiNumSectors > muiMaxSector))
	{
		return false;
	}
	for (i = 0; i < uiNumSectors; i++)
	{
		ppuiChanged = mmChanged.Get((int64)(uiSector + i));
		puiSector = ppuiChanged ? *ppuiChanged : NULL;
		if (puiSector == NULL)
		{
			puiSector = (uint8*)malloc(muiSectorSize);
			if ((puiSector == NULL) || !mmChanged.Put((int64)(uiSector + i), &puiSector))
			{
				SafeFree(puiSector);
				return false;
			}
		}
		memcpy(puiSector, &((uint8*)pvData)[(lsize)i * muiSectorSize], muiSectorSize);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The sectors are zeros, as CMemoryDrive's are, kept as no block each.
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Erase(uint64 uiStartSector, uint64 uiStopSectorInclusive)
{
	uint64	ui;
	uint8**	ppuiChanged;

	if (!mbOpen || (uiStartSector >= muiMaxSector) || (uiStopSectorInclusive >= muiMaxSector) || (uiStopSectorInclusive < uiStartSector))
	{
		return false;
	}
	for (ui = uiStartSector; ui <= uiStopSectorInclusive; ui++)
	{
		ppuiChanged = mmChanged.Put((int64)ui);
		if (ppuiChanged == NULL)
		{
			return false;
		}
		SafeFree(*ppuiChanged);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The image as it is now written to szImage.  The drive's own file has the
// sectors changed written into it, and they are no longer kept; another
// is made a copy of the file, then has them written into it, and the drive
// keeps them.  False if a file can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::Save(const char* szImage)
{
	CFileUtil	cFileUtil;
	CChars		szFull;
	bool		bOwn;
	bool		bResult;

	if (!mbOpen)
	{
		return false;
	}

	//Compared as full paths: Output/Card.img and ./Output/Card.img are its own file, which can't be copied over itself.
	szFull.Init(szImage);
	cFileUtil.FullPath(&szFull);
	bOwn = mszImage.Equals(szFull);
	szFull.Kill();
	if (!bOwn)
	{
		return cFileUtil.Copy(mszImage.Text(), szImage) && WriteChanges(szImage);
	}

	//Its own file, written through a handle of its own, then opened to be read again.
	mcImage.Close();
	bResult = WriteChanges(szImage);
	if (bResult)
	{
		FreeChanged();
	}
	mbOpen = mcImage.Open(EFM_Read);
	return bResult && mbOpen;
}


//////////////////////////////////////////////////////////////////////////
//
// The sectors changed written over szImage's, which is as big as the drive.
//
//////////////////////////////////////////////////////////////////////////
bool CImageFileDrive::WriteChanges(const char* szImage)
{
	CDiskFile	cFile;
	uint8*		puiZeros;
	uint8*		puiSector;
	bool		bResult;
	size		i;

	cFile.Init(szImage);
	if (!cFile.Open(EFM_ReadWrite))
	{
		cFile.Kill();
		return false;
	}
	puiZeros = (uint8*)malloc(muiSectorSize);
	if (puiZeros == NULL)
	{
		cFile.Close();
		cFile.Kill();
		return false;
	}
	memset(puiZeros, 0, muiSectorSize);
	bResult = true;
	for (i = 0; bResult && (i < mmChanged.NumElements()); i++)
	{
		puiSector = *mmChanged.GetValue(i);
		bResult = cFile.Seek((filePos)((uint64)*mmChanged.GetKey(i) * muiSectorSize), EFSO_SET);
		bResult = bResult && (cFile.Write(puiSector ? puiSector : puiZeros, muiSectorSize, 1) == 1);
	}
	free(puiZeros);
	bResult &= cFile.Close();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// How many sectors were written or erased since the image was opened or
// last saved over its own file.
//
//////////////////////////////////////////////////////////////////////////
size CImageFileDrive::NumChanged(void)
{
	return mmChanged.NumElements();
}

