#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/ImageFileDrive.h"
#include "TestLib/Assert.h"


#define TEST_IMAGE_DRIVE_FILE		"Output" _FS_ "ImageDrive.img"
#define TEST_IMAGE_DRIVE_COPY		"Output" _FS_ "ImageDriveCopy.img"
#define TEST_IMAGE_DRIVE_SECTORS	64


//////////////////////////////////////////////////////////////////////////
//
// Sector i of the image as it was made: every byte i.
//
//////////////////////////////////////////////////////////////////////////
static void TestImageFileDriveMake(void)
{
	CFileUtil	cFileUtil;
	CDiskFile	cFile;
	uint8		auiSector[512];
	int			i;

	cFileUtil.TouchDir("Output");
	cFile.Init(TEST_IMAGE_DRIVE_FILE);
	AssertTrue(cFile.Open(EFM_Write_Replace));
	for (i = 0; i < TEST_IMAGE_DRIVE_SECTORS; i++)
	{
		memset(auiSector, i, sizeof(auiSector));
		AssertTrue(cFile.Write(auiSector, sizeof(auiSector), 1) == 1);
	}
	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether sector uiSector of the file szImage is all uiByte.
//
//////////////////////////////////////////////////////////////////////////
static bool TestImageFileDriveFileHas(const char* szImage, uint32 uiSector, uint8 uiByte)
{
	CDiskFile	cFile;
	uint8		auiSector[512];
	bool		bResult;
	int			i;

	cFile.Init(szImage);
	bResult = cFile.Open(EFM_Read);
	bResult = bResult && cFile.Seek((filePos)uiSector * 512, EFSO_SET) && (cFile.Read(auiSector, sizeof(auiSector), 1) == 1);
	cFile.Close();
	cFile.Kill();
	for (i = 0; bResult && (i < 512); i++)
	{
		bResult = auiSector[i] == uiByte;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every byte of uiSize at puiData is uiByte.
//
//////////////////////////////////////////////////////////////////////////
static bool TestImageFileDriveAll(uint8* puiData, size uiSize, uint8 uiByte)
{
	size	i;

	for (i = 0; i < uiSize; i++)
	{
		if (puiData[i] != uiByte)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Sectors are read from the file until they are written or erased; what
// is written stays in memory, the file as it was, until Save: over another
// file a copy with the changes (kept), over its own the changes written
// into it (and no longer kept).  Kill drops what wasn't saved.
//
//////////////////////////////////////////////////////////////////////////
void TestImageFileDriveChanges(void)
{
	CImageFileDrive	cDrive;
	CFileUtil		cFileUtil;
	uint8			auiSectors[512 * 9];

	TestImageFileDriveMake();
	cFileUtil.Delete(TEST_IMAGE_DRIVE_COPY);

	AssertTrue(cDrive.Init(TEST_IMAGE_DRIVE_FILE));
	AssertLong(TEST_IMAGE_DRIVE_SECTORS - 1, (int64)cDrive.GetTotalSectors());	//The last sector's number, as CFileDrive gives it.
	AssertTrue(cDrive.Read(5, auiSectors));
	AssertTrue(TestImageFileDriveAll(auiSectors, 512, 5));
	AssertFalse(cDrive.Read(TEST_IMAGE_DRIVE_SECTORS - 1, 2, auiSectors));
	AssertFalse(cDrive.Write(TEST_IMAGE_DRIVE_SECTORS, auiSectors));
	AssertSize(0, cDrive.NumChanged());

	//Written and erased: read back so, the file unchanged.
	memset(auiSectors, 0xA5, 512);
	AssertTrue(cDrive.Write(5, auiSectors));
	memset(auiSectors, 0x5A, 1024);
	AssertTrue(cDrive.Write(10, 2, auiSectors));
	AssertTrue(cDrive.Erase(20, 22));
	AssertFalse(cDrive.Erase(22, 20));
	AssertSize(6, cDrive.NumChanged());
	AssertTrue(cDrive.Read(4, 9, auiSectors));
	AssertTrue(TestImageFileDriveAll(&auiSectors[0], 512, 4));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512], 512, 0xA5));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512 * 2], 512, 6));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512 * 5], 512, 9));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512 * 6], 1024, 0x5A));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512 * 8], 512, 12));
	AssertTrue(cDrive.Read(19, 5, auiSectors));
	AssertTrue(TestImageFileDriveAll(&auiSectors[0], 512, 19));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512], 512 * 3, 0));
	AssertTrue(TestImageFileDriveAll(&auiSectors[512 * 4], 512, 23));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 5, 5));

	//Written again: one sector still.
	memset(auiSectors, 0x3C, 512);
	AssertTrue(cDrive.Write(5, auiSectors));
	AssertSize(6, cDrive.NumChanged());

	//Saved as a copy: the copy has them, the file not, and the drive keeps them.
	AssertTrue(cDrive.Save(TEST_IMAGE_DRIVE_COPY));
	AssertSize(6, cDrive.NumChanged());
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_COPY, 5, 0x3C));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_COPY, 11, 0x5A));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_COPY, 21, 0));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_COPY, 63, 63));
	AssertLong((int64)TEST_IMAGE_DRIVE_SECTORS * 512, cFileUtil.Size(TEST_IMAGE_DRIVE_COPY));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 5, 5));

	//Saved over its own file: written into it, and read from it after.
	AssertTrue(cDrive.Save(TEST_IMAGE_DRIVE_FILE));
	AssertSize(0, cDrive.NumChanged());
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 5, 0x3C));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 10, 0x5A));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 22, 0));
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 23, 23));
	AssertLong((int64)TEST_IMAGE_DRIVE_SECTORS * 512, cFileUtil.Size(TEST_IMAGE_DRIVE_FILE));
	AssertTrue(cDrive.Read(10, auiSectors));
	AssertTrue(TestImageFileDriveAll(auiSectors, 512, 0x5A));

	//What isn't saved is dropped.
	memset(auiSectors, 0x77, 512);
	AssertTrue(cDrive.Write(30, auiSectors));
	cDrive.Kill();
	AssertTrue(TestImageFileDriveFileHas(TEST_IMAGE_DRIVE_FILE, 30, 30));
}


//////////////////////////////////////////////////////////////////////////
//
// An image that isn't there, or is empty, isn't a drive.
//
//////////////////////////////////////////////////////////////////////////
void TestImageFileDriveNone(void)
{
	CImageFileDrive	cDrive;
	CFileUtil		cFileUtil;
	CDiskFile		cFile;
	uint8			auiSector[512];

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete(TEST_IMAGE_DRIVE_COPY);
	AssertFalse(cDrive.Init(TEST_IMAGE_DRIVE_COPY));
	AssertFalse(cDrive.Read(0, auiSector));
	AssertFalse(cDrive.Save(TEST_IMAGE_DRIVE_FILE));
	cDrive.Kill();

	cFile.Init(TEST_IMAGE_DRIVE_COPY);
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertTrue(cFile.Close());
	cFile.Kill();
	AssertFalse(cDrive.Init(TEST_IMAGE_DRIVE_COPY));
	cDrive.Kill();
	cFileUtil.Delete(TEST_IMAGE_DRIVE_COPY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestImageFileDrive(void)
{
	BeginTests();

	TestImageFileDriveChanges();
	TestImageFileDriveNone();

	TestStatistics();
}

