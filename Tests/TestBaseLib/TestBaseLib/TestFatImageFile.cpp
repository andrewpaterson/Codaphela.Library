#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Chars.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/MemoryDrive.h"
#include "BaseLib/Fat32.h"
#include "BaseLib/FatImageFile.h"
#include "BaseLib/FatAbstractFile.h"
#include "TestLib/Assert.h"


#define TEST_FAT_IMAGE_FILE		"Output" _FS_ "FatImage.img"
//Cafe with an acute accent as this computer's file names have it, UTF-8 on Linux, and as the volume has it.  Without
//the accent on the W65C816: its simulator's files are the PC's, which may take no name that isn't UTF-8.
#ifdef LINUX_GNU
#define TEST_FAT_IMAGE_CAFE		"caf\xC3\xA9"
#define TEST_FAT_IMAGE_CAFE_FAT	"caf\xE9"
#elif defined(__W65C816__)
#define TEST_FAT_IMAGE_CAFE		"cafe"
#define TEST_FAT_IMAGE_CAFE_FAT	"cafe"
#else
#define TEST_FAT_IMAGE_CAFE		"caf\xE9"
#define TEST_FAT_IMAGE_CAFE_FAT	"caf\xE9"
#endif // LINUX_GNU
#define TEST_FAT_IMAGE_SECTORS	10240		//5MB, FAT16 with 1KB clusters: a drive in the W65C816's 14MB heap, whatever is in its middle.


//////////////////////////////////////////////////////////////////////////
//
// The bytes of szName on the image file's volume, which must be uiSize long.
//
//////////////////////////////////////////////////////////////////////////
static void TestFatImageFileRead(const char* szName, uint8* puiExpected, uint32 uiSize)
{
	CDiskFile		cImage;
	CMemoryDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8*			puiRead;
	lsize			uiRead;

	cImage.Init(TEST_FAT_IMAGE_FILE);
	AssertTrue(cImage.Open(EFM_Read));
	AssertLong((int64)TEST_FAT_IMAGE_SECTORS * 512, cImage.Size());
	AssertTrue(cDrive.Init((uint64)TEST_FAT_IMAGE_SECTORS * 512, 512));
	AssertTrue(cImage.Read(cDrive.GetMemory(), (lsize)TEST_FAT_IMAGE_SECTORS * 512, 1) == 1);
	cImage.Close();
	cImage.Kill();

	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open(szName, FAT_FILE_ACCESS_READ));
	puiRead = (uint8*)malloc(uiSize + 16);
	uiRead = 0;
	AssertInt(FAT_SUCCESS, cFile.Read(puiRead, uiSize + 16, &uiRead));
	AssertLong(uiSize, (int64)uiRead);
	AssertTrue(memcmp(puiRead, puiExpected, uiSize) == 0);
	free(puiRead);
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file put on a formatted image is there when it is mounted again, and
// putting it again replaces it; so is one in folders it makes.  An image that isn't there, or has no
// volume, isn't changed.
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFilePut(void)
{
	CFileUtil			cFileUtil;
	CMemoryDrive		cDrive;
	CDiskFile			cImage;
	uint8				auiFirst[3000];
	uint8				auiSecond[700];
	void*				pvRead;
	size				uiRead;
	SFatDirectoryEntry	sEntry;
	uint32				uiClusters;
	uint32				uiFree;
	uint32				uiCounted;
	uint32				uiClusterSize;
	uint32				i;

	for (i = 0; i < sizeof(auiFirst); i++)
	{
		auiFirst[i] = (uint8)(i * 7 + 1);
	}
	for (i = 0; i < sizeof(auiSecond); i++)
	{
		auiSecond[i] = (uint8)(i * 13 + 5);
	}

	cFileUtil.MakeDir("Output");
	AssertTrue(cDrive.Init((uint64)TEST_FAT_IMAGE_SECTORS * 512, 512));
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Image", 2, &cDrive));
	cImage.Init(TEST_FAT_IMAGE_FILE);
	AssertTrue(cImage.Open(EFM_Write_Create));
	AssertTrue(cImage.Write(cDrive.GetMemory(), (lsize)TEST_FAT_IMAGE_SECTORS * 512, 1) == 1);
	AssertTrue(cImage.Close());
	cImage.Kill();
	cDrive.Kill();

	AssertTrue(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\boot.exe", auiFirst, sizeof(auiFirst)));
	TestFatImageFileRead("\\boot.exe", auiFirst, sizeof(auiFirst));
	AssertTrue(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\boot.exe", auiSecond, sizeof(auiSecond)));
	TestFatImageFileRead("\\boot.exe", auiSecond, sizeof(auiSecond));

	//From a file on this computer.
	cImage.Init("Output" _FS_ "Song.mod");
	AssertTrue(cImage.Open(EFM_Write_Create));
	AssertTrue(cImage.Write(auiFirst, sizeof(auiFirst), 1) == 1);
	AssertTrue(cImage.Close());
	cImage.Kill();
	AssertTrue(FatPutDiskFileOnImage(TEST_FAT_IMAGE_FILE, "\\Song.mod", "Output" _FS_ "Song.mod"));
	TestFatImageFileRead("\\Song.mod", auiFirst, sizeof(auiFirst));
	AssertFalse(FatPutDiskFileOnImage(TEST_FAT_IMAGE_FILE, "\\Song.mod", "Output" _FS_ "Missing.mod"));

	//In folders that aren't there yet: they are made.  Put again, the file is replaced and the folders are kept.  A
	//"folder" that is a file can't be.
	AssertTrue(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\Games\\Mod\\modplay.exe", auiFirst, sizeof(auiFirst)));
	TestFatImageFileRead("\\Games\\Mod\\modplay.exe", auiFirst, sizeof(auiFirst));
	AssertTrue(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\Games\\other.exe", auiSecond, sizeof(auiSecond)));
	TestFatImageFileRead("\\Games\\other.exe", auiSecond, sizeof(auiSecond));
	TestFatImageFileRead("\\Games\\Mod\\modplay.exe", auiFirst, sizeof(auiFirst));
	AssertTrue(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\Games\\Mod\\modplay.exe", auiSecond, sizeof(auiSecond)));
	TestFatImageFileRead("\\Games\\Mod\\modplay.exe", auiSecond, sizeof(auiSecond));
	AssertFalse(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\boot.exe\\inside.exe", auiFirst, sizeof(auiFirst)));
	TestFatImageFileRead("\\boot.exe", auiSecond, sizeof(auiSecond));

	AssertFalse(FatPutFileOnImage("Output" _FS_ "Missing.img", "\\boot.exe", auiFirst, sizeof(auiFirst)));
	cImage.Init("Output" _FS_ "NotFat.img");
	AssertTrue(cImage.Open(EFM_Write_Create));
	AssertTrue(cImage.Write(auiFirst, sizeof(auiFirst), 1) == 1);
	AssertTrue(cImage.Close());
	cImage.Kill();
	AssertFalse(FatPutFileOnImage("Output" _FS_ "NotFat.img", "\\boot.exe", auiSecond, sizeof(auiSecond)));

	//Read back from the image file a sector at a time: what was put, whatever the name's case (Song.mod has a long
	//name, so SONG.MOD isn't its short name); nothing for a file, an image or a volume that isn't there.
	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage(TEST_FAT_IMAGE_FILE, "\\Games\\Mod\\modplay.exe", &pvRead, &uiRead));
	AssertSize(sizeof(auiSecond), uiRead);
	AssertTrue((pvRead != NULL) && (memcmp(pvRead, auiSecond, sizeof(auiSecond)) == 0));
	free(pvRead);
	AssertTrue(FatGetFileFromImage(TEST_FAT_IMAGE_FILE, "\\song.mod", &pvRead, &uiRead));
	AssertSize(sizeof(auiFirst), uiRead);
	AssertTrue((pvRead != NULL) && (memcmp(pvRead, auiFirst, sizeof(auiFirst)) == 0));
	free(pvRead);
	AssertTrue(FatGetFileFromImage(TEST_FAT_IMAGE_FILE, "\\SONG.MOD", &pvRead, &uiRead));
	AssertSize(sizeof(auiFirst), uiRead);
	free(pvRead);
	AssertTrue(FatGetFileFromImage(TEST_FAT_IMAGE_FILE, "\\GAMES\\MOD\\MODPLAY.EXE", &pvRead, &uiRead));
	AssertSize(sizeof(auiSecond), uiRead);
	free(pvRead);
	AssertFalse(FatGetFileFromImage(TEST_FAT_IMAGE_FILE, "\\missing.exe", &pvRead, &uiRead));
	AssertTrue(pvRead == NULL);
	AssertSize(0, uiRead);
	AssertFalse(FatGetFileFromImage("Output" _FS_ "Missing.img", "\\boot.exe", &pvRead, &uiRead));
	AssertFalse(FatGetFileFromImage("Output" _FS_ "NotFat.img", "\\boot.exe", &pvRead, &uiRead));

	//A name's directory entry: a file's size, a folder's attribute, and nothing for what isn't there.
	AssertTrue(FatGetEntryFromImage(TEST_FAT_IMAGE_FILE, "\\Games\\Mod\\modplay.exe", &sEntry));
	AssertInt((int)sizeof(auiSecond), (int)sEntry.uiSize);
	AssertInt(0, sEntry.uiAttributes & FAT_ATTR_DIRECTORY);
	AssertTrue(sEntry.sRaw.uEntry.sFatRawCommon.uiModifyDate != 0);
	AssertTrue(FatGetEntryFromImage(TEST_FAT_IMAGE_FILE, "\\Games", &sEntry));
	AssertInt(FAT_ATTR_DIRECTORY, sEntry.uiAttributes & FAT_ATTR_DIRECTORY);
	AssertFalse(FatGetEntryFromImage(TEST_FAT_IMAGE_FILE, "\\missing.exe", &sEntry));
	AssertFalse(FatGetEntryFromImage("Output" _FS_ "Missing.img", "\\boot.exe", &sEntry));
	AssertFalse(FatGetEntryFromImage("Output" _FS_ "NotFat.img", "\\boot.exe", &sEntry));

	//The volume's space, counted from its FAT: a file of three clusters takes three.
	AssertTrue(FatGetSpaceFromImage(TEST_FAT_IMAGE_FILE, &uiClusters, &uiFree, &uiClusterSize));
	AssertTrue(uiClusterSize >= 512);
	AssertTrue((uiFree > 0) && (uiFree < uiClusters));
	pvRead = malloc(3 * uiClusterSize);
	memset(pvRead, 3, 3 * uiClusterSize);
	AssertTrue(FatPutFileOnImage(TEST_FAT_IMAGE_FILE, "\\Three.bin", pvRead, 3 * uiClusterSize));
	free(pvRead);
	AssertTrue(FatGetSpaceFromImage(TEST_FAT_IMAGE_FILE, &uiClusters, &uiCounted, &uiClusterSize));
	AssertInt(uiFree - 3, uiCounted);
	AssertFalse(FatGetSpaceFromImage("Output" _FS_ "Missing.img", &uiClusters, &uiFree, &uiClusterSize));
	AssertFalse(FatGetSpaceFromImage("Output" _FS_ "NotFat.img", &uiClusters, &uiFree, &uiClusterSize));
}


//////////////////////////////////////////////////////////////////////////
//
// A file written on a FAT16 volume is there, with what was written, once
// it is unmounted and mounted again: Unmount writes the cached root directory sector.
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFileRemount(void)
{
	CMemoryDrive	cDrive;
	CFatVolume		cVolume;
	CFatFile		cFile;
	uint8			auiData[100];
	uint8			auiRead[200];
	lsize			uiRead;

	memset(auiData, 0x5A, sizeof(auiData));
	cDrive.Init((uint64)TEST_FAT_IMAGE_SECTORS * 512, 512);
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Image", 2, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\boot.exe", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_OVERWRITE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiData, sizeof(auiData)));
	AssertInt(FAT_SUCCESS, cFile.Close());
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\boot.exe", FAT_FILE_ACCESS_READ));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\boot.exe", FAT_FILE_ACCESS_READ));
	uiRead = 0;
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, sizeof(auiRead), &uiRead));
	AssertLong(sizeof(auiData), (int64)uiRead);
	AssertMemory(auiData, auiRead, sizeof(auiData));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A FAT file opened to replace through its abstract file starts empty: what
// is written is all it holds, and the clusters it no longer needs are free
// again.  Opened to write without replacing, it keeps what it had.
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFileAbstractReplace(void)
{
	CMemoryDrive		cDrive;
	CFatVolume			cVolume;
	CFatFile			cFile;
	CFatAbstractFile	cAbstract;
	uint8				auiFirst[3000];
	uint8				auiSecond[700];
	uint8				auiRead[3000];
	lsize				uiRead;
	uint32				uiFree;
	uint32				i;

	for (i = 0; i < sizeof(auiFirst); i++)
	{
		auiFirst[i] = (uint8)(i * 7 + 1);
	}
	for (i = 0; i < sizeof(auiSecond); i++)
	{
		auiSecond[i] = (uint8)(i * 13 + 5);
	}

	AssertTrue(cDrive.Init((uint64)TEST_FAT_IMAGE_SECTORS * 512, 512));
	AssertInt(FAT_SUCCESS, FatFormat(FAT_FS_TYPE_FAT16, "Image", 2, &cDrive));
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	uiFree = cVolume.GetTotalFreeClusters();

	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\data.bin", FAT_FILE_ACCESS_CREATE | FAT_FILE_ACCESS_WRITE));
	AssertInt(FAT_SUCCESS, cFile.Write(auiFirst, sizeof(auiFirst)));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(uiFree - 3, cVolume.GetTotalFreeClusters());

	//Opened to write, it keeps what it had.
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\data.bin", FAT_FILE_ACCESS_READ | FAT_FILE_ACCESS_WRITE));
	cAbstract.Init(&cFile);
	AssertTrue(cAbstract.Open(EFM_ReadWrite));
	AssertLong(sizeof(auiFirst), cAbstract.Size());
	AssertTrue(cAbstract.Close());

	//Opened to replace, it is emptied and holds only what is written.
	AssertTrue(cAbstract.Open(EFM_Write_Replace));
	AssertLong(0, cAbstract.Size());
	AssertLong(0, cAbstract.Tell());
	AssertLong(1, cAbstract.Write(auiSecond, sizeof(auiSecond), 1));
	AssertLong(sizeof(auiSecond), cAbstract.Size());
	AssertTrue(cAbstract.Close());
	cAbstract.Kill();
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(uiFree - 1, cVolume.GetTotalFreeClusters());

	//Still so once mounted again.
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	cFile.Init(&cVolume);
	AssertInt(FAT_SUCCESS, cFile.Open("\\data.bin", FAT_FILE_ACCESS_READ));
	uiRead = 0;
	AssertInt(FAT_SUCCESS, cFile.Read(auiRead, sizeof(auiRead), &uiRead));
	AssertLong(sizeof(auiSecond), (int64)uiRead);
	AssertMemory(auiSecond, auiRead, sizeof(auiSecond));
	AssertInt(FAT_SUCCESS, cFile.Close());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The entries of the folder szFolder on the volume in szImage, "." and
// ".." left out, in the order FAT lists them, separated by spaces, a
// folder's name ending in "\".
//
//////////////////////////////////////////////////////////////////////////
static void TestFatImageFileList(const char* szImage, const char* szFolder, CChars* pszDest)
{
	CMemoryDrive			cDrive;
	CFatVolume				cVolume;
	CDiskFile				cFile;
	SFatFileSystemQuery		sQuery;
	SFatDirectoryEntry*		psEntry;
	EFatCode				eResult;
	filePos					iSize;

	pszDest->Set("");
	cFile.Init(szImage);
	AssertTrue(cFile.Open(EFM_Read));
	iSize = cFile.Size();
	AssertTrue(cDrive.Init((uint64)iSize, 512));
	AssertTrue(cFile.Read(cDrive.GetMemory(), (lsize)iSize, 1) == 1);
	cFile.Close();
	cFile.Kill();
	AssertInt(FAT_SUCCESS, cVolume.Mount(&cDrive));
	sQuery.Init();
	eResult = cVolume.FindFirstFATEntry((char*)szFolder, 0, &psEntry, &sQuery);
	while ((eResult == FAT_SUCCESS) && (psEntry->szName[0] != '\0'))
	{
		if ((strcmp((char*)psEntry->szName, ".") != 0) && (strcmp((char*)psEntry->szName, "..") != 0))
		{
			if (!pszDest->Empty())
			{
				pszDest->Append(' ');
			}
			pszDest->Append((char*)psEntry->szName);
			if (psEntry->uiAttributes & FAT_ATTR_DIRECTORY)
			{
				pszDest->Append('\\');
			}
		}
		eResult = cVolume.FindNextFATEntry(&psEntry, &sQuery);
	}
	sQuery.Kill(cVolume.GetSectorCache());
	AssertInt(FAT_SUCCESS, cVolume.Unmount());
	cDrive.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A folder of this computer's put on an image with what it holds, its
// files listed on the volume in this computer's order then its folders
// (an empty one too), and the image saved to another file: the first is
// unchanged.  More can be put after a save.  A folder that isn't there
// can't be put; nothing can be put on an image that isn't open.
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFileFolder(void)
{
	CFileUtil	cFileUtil;
	CFatImage	cImage;
	CChars		szList;
	void*		pvRead;
	size		uiRead;

	cFileUtil.RemoveDir("Output" _FS_ "ImageFolder");
	AssertTrue(cFileUtil.MakeDirs(true, "Output" _FS_ "ImageFolder" _FS_ "Sub", "Output" _FS_ "ImageFolder" _FS_ "Empty", NULL));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "ImageFolder" _FS_ "b.txt"));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "ImageFolder" _FS_ "a.txt"));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "ImageFolder" _FS_ "Sub" _FS_ "deep.txt"));
	AssertTrue(cFileUtil.Copy("Output" _FS_ "Song.mod", "Output" _FS_ "ImageFolder" _FS_ "Song.mod"));
	AssertTrue(cFileUtil.Copy(TEST_FAT_IMAGE_FILE, "Output" _FS_ "FatImageBase.img"));

	cImage.Init();
	AssertFalse(cImage.PutFile("\\a.txt", (void*)"a", 1));
	AssertFalse(cImage.Open("Output" _FS_ "Missing.img"));
	AssertTrue(cImage.Open("Output" _FS_ "FatImageBase.img"));
	AssertTrue(cImage.PutDiskFolder("\\TESTBASE\\Input", "Output" _FS_ "ImageFolder"));
	AssertFalse(cImage.PutDiskFolder("\\TESTBASE\\Missing", "Output" _FS_ "NoSuchFolder"));
	AssertTrue(cImage.Save("Output" _FS_ "FatImageCopy.img"));
	AssertTrue(cImage.PutFile("\\TESTBASE\\After.txt", (void*)"After", 5));
	AssertTrue(cImage.Save("Output" _FS_ "FatImageCopy.img"));
	cImage.Close();
	AssertFalse(cImage.PutFile("\\a.txt", (void*)"a", 1));
	cImage.Kill();

	szList.Init();
	TestFatImageFileList("Output" _FS_ "FatImageCopy.img", "\\TESTBASE\\Input", &szList);
	AssertString("a.txt b.txt Song.mod Empty\\ Sub\\", szList.Text());
	TestFatImageFileList("Output" _FS_ "FatImageCopy.img", "\\TESTBASE\\Input\\Sub", &szList);
	AssertString("deep.txt", szList.Text());
	TestFatImageFileList("Output" _FS_ "FatImageCopy.img", "\\TESTBASE", &szList);
	AssertString("Input\\ After.txt", szList.Text());
	szList.Kill();

	pvRead = NULL;
	uiRead = 0;
	AssertTrue(FatGetFileFromImage("Output" _FS_ "FatImageCopy.img", "\\TESTBASE\\Input\\Song.mod", &pvRead, &uiRead));
	AssertSize(3000, uiRead);
	free(pvRead);
	AssertTrue(FatGetFileFromImage("Output" _FS_ "FatImageCopy.img", "\\TESTBASE\\After.txt", &pvRead, &uiRead));
	AssertSize(5, uiRead);
	AssertMemory("After", pvRead, 5);
	free(pvRead);
	AssertFalse(FatGetFileFromImage("Output" _FS_ "FatImageBase.img", "\\TESTBASE\\After.txt", &pvRead, &uiRead));
	AssertFalse(FatGetFileFromImage("Output" _FS_ "FatImageBase.img", "\\TESTBASE\\Input\\a.txt", &pvRead, &uiRead));
}


//////////////////////////////////////////////////////////////////////////
//
// Names are given in UTF-8 and are Latin-1 on the volume, a folder's from
// this computer too.  One with a character Latin-1 hasn't is refused, and
// nothing is made for it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFileUnicodeNames(void)
{
	CFileUtil			cFileUtil;
	CFatImage			cImage;
	CChars				szList;
	SFatDirectoryEntry	sEntry;
	void*				pvRead;
	size				uiRead;

	cFileUtil.RemoveDir("Output" _FS_ "ImageNames");
	AssertTrue(cFileUtil.MakeDirs(true, "Output" _FS_ "ImageNames" _FS_ TEST_FAT_IMAGE_CAFE, NULL));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "ImageNames" _FS_ TEST_FAT_IMAGE_CAFE ".txt"));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "ImageNames" _FS_ TEST_FAT_IMAGE_CAFE _FS_ "in " TEST_FAT_IMAGE_CAFE ".txt"));

	cImage.Init();
	AssertTrue(cImage.Open(TEST_FAT_IMAGE_FILE));
	AssertTrue(cImage.PutFile("\\\xC3\x89t\xC3\xA9\\No\xC3\xABl.txt", (void*)"Summer", 6));
	AssertTrue(cImage.PutDiskFolder("\\\xC3\xA9T\xC3\xA9\\Names", "Output" _FS_ "ImageNames"));
	AssertFalse(cImage.PutFile("\\Euro\\\xE2\x82\xAC.txt", (void*)"Euro", 4));
	AssertFalse(cImage.MakeFolder("\\Euro\\\xE2\x82\xAC"));
	AssertFalse(cImage.PutFile("\\Euro\\No\xEBl.txt", (void*)"Latin", 5));
	AssertTrue(cImage.Save("Output" _FS_ "FatImageNames.img"));
	cImage.Kill();

	szList.Init();
	TestFatImageFileList("Output" _FS_ "FatImageNames.img", "\\\xC9t\xE9", &szList);
	AssertString("No\xEBl.txt Names\\", szList.Text());
	TestFatImageFileList("Output" _FS_ "FatImageNames.img", "\\\xC9t\xE9\\Names", &szList);
	AssertString(TEST_FAT_IMAGE_CAFE_FAT ".txt " TEST_FAT_IMAGE_CAFE_FAT "\\", szList.Text());
	TestFatImageFileList("Output" _FS_ "FatImageNames.img", "\\\xC9t\xE9\\Names\\" TEST_FAT_IMAGE_CAFE_FAT, &szList);
	AssertString("in " TEST_FAT_IMAGE_CAFE_FAT ".txt", szList.Text());
	szList.Kill();

	AssertTrue(FatGetFileFromImage("Output" _FS_ "FatImageNames.img", "\\\xC3\x89T\xC3\x89\\NO\xC3\x8BL.TXT", &pvRead, &uiRead));
	AssertSize(6, uiRead);
	AssertMemory("Summer", pvRead, 6);
	free(pvRead);
	AssertTrue(FatGetEntryFromImage("Output" _FS_ "FatImageNames.img", "\\\xC3\x89t\xC3\xA9\\Names", &sEntry));
	AssertFalse(FatGetEntryFromImage("Output" _FS_ "FatImageNames.img", "\\\xC9t\xE9\\Names", &sEntry));
	AssertFalse(FatGetFileFromImage("Output" _FS_ "FatImageNames.img", "\\\xE2\x82\xAC.txt", &pvRead, &uiRead));
	AssertTrue(pvRead == NULL);
	AssertFalse(FatGetEntryFromImage("Output" _FS_ "FatImageNames.img", "\\Euro", &sEntry));
}


//////////////////////////////////////////////////////////////////////////
//
// Forward slashes don't separate a path's parts, and no name has one: a
// path with them is refused before a folder is made for it.
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFileForwardSlash(void)
{
	CFatImage			cImage;
	SFatDirectoryEntry	sEntry;

	cImage.Init();
	AssertTrue(cImage.Open(TEST_FAT_IMAGE_FILE));
	AssertFalse(cImage.PutFile("\\Slash/In.txt", (void*)"Text", 4));
	AssertFalse(cImage.PutFile("/Slash/In.txt", (void*)"Text", 4));
	AssertTrue(cImage.Save("Output" _FS_ "FatImageSlash.img"));
	cImage.Kill();
	AssertFalse(FatGetEntryFromImage("Output" _FS_ "FatImageSlash.img", "\\Slash", &sEntry));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFatImageFile(void)
{
	BeginTests();

	TestFatImageFileRemount();
	TestFatImageFileAbstractReplace();
	TestFatImageFilePut();
	TestFatImageFileFolder();
	TestFatImageFileUnicodeNames();
	TestFatImageFileForwardSlash();

	TestStatistics();
}

