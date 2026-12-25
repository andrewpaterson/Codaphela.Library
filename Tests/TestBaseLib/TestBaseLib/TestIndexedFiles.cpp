#include <string.h>
#include "BaseLib/DataMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/Logger.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/ArrayBit.h"
#include "BaseLib/IndexedFiles.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertIndexedFile(char* szDirectory, const char* szFileName, void* pvExpectedData, size iExpectedLen)
{
	CChars		szTemp;
	CFileUtil	cFileUtil;

	szTemp.Init(szDirectory);
	cFileUtil.AppendToPath(&szTemp, szFileName);
	AssertTrue(cFileUtil.Exists(szTemp.Text()));
	AssertInt(0, CompareFileToMemory(szTemp.Text(), pvExpectedData, iExpectedLen));
	szTemp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesWorkingDirectory(void)
{
	CIndexedFiles			cIndexedFiles;
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	char					szDirectorty[] = "Output" _FS_ "Files1";
	char					szRewriteDirectorty[] = "Output" _FS_ "_Files1";

	cFileUtil.RemoveDirs(szDirectorty, szRewriteDirectorty, NULL);

	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cController.Begin();
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");
	AssertTrue(cIndexedFiles.ReadIndexedFileDescriptors());
	AssertFalse(cFileUtil.Exists(szDirectorty));
	AssertFalse(cFileUtil.Exists(szRewriteDirectorty));

	cController.End();
	AssertTrue(cFileUtil.Exists(szDirectorty));
	AssertTrue(cFileUtil.Exists(szRewriteDirectorty));

	cIndexedFiles.Kill();
	cController.Kill();

	cFileUtil.RemoveDirs(szDirectorty, szRewriteDirectorty, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesInitAndKillWihtoutOpen(void)
{
	CIndexedFiles			cIndexedFiles;
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	char					szDirectorty[] = "Output" _FS_ "Files2";
	char					szRewriteDirectorty[] = "Output" _FS_ "_Files2";
	SLogConfig				sLogConfig;

	cFileUtil.RemoveDirs(szDirectorty, szRewriteDirectorty, NULL);

	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cIndexedFiles.ReadIndexedFileDescriptors());
	gcLogger.SetConfig(&sLogConfig);

	AssertFalse(cFileUtil.Exists(szDirectorty));
	AssertFalse(cFileUtil.Exists(szRewriteDirectorty));

	cIndexedFiles.Kill();
	cController.Kill();

	cFileUtil.RemoveDirs(szDirectorty, szRewriteDirectorty, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesWrite(void)
{
	CIndexedFiles			cIndexedFiles;
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	char					szDirectorty[] = "Output" _FS_ "Files3";
	char					szRewriteDirectorty[] = "Output" _FS_ "_Files3";
	char					szData1[] = "For the single case of just one bed of a certain type, you use bed directly with a text.";
	char					szData2[] = "Text's trusty Rights and Export Coordinator, Khadija Caffoor, went to the London Book Fair in March.";
	char					szData3[] = "Unpleasant nor diminution excellence apartments imprudence the met new.  Draw part them.";
	char					szData4[] = "Nor hence hoped he after her other known to defer his. For county sister seasonal better had waited.";
	size						iLen1;
	size						iLen2;
	size						iLen3;
	size						iLen4;
	CChars					szTemp;
	CFileDataIndex			cDataIndex;
	CFileDataIndex			cDataIndex1;
	CFileDataIndex			cDataIndex2;
	CFileDataIndex			cDataIndex3;
	CFileDataIndex			cDataIndex4;
	lsize			uiDataSize;
	char					szData[1024];
	SLogConfig				sLogConfig;

	iLen1 = strlen(szData1);
	iLen2 = strlen(szData2);
	AssertSize(88, iLen1);
	AssertSize(100, iLen2);

	cFileUtil.RemoveDirs(szDirectorty, szRewriteDirectorty, NULL);
	AssertFalse(cFileUtil.Exists(szDirectorty));
	AssertFalse(cFileUtil.Exists(szRewriteDirectorty));

	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");

	AssertTrue(cController.Begin());
	AssertTrue(cIndexedFiles.ReadIndexedFileDescriptors());
	AssertLong(0, cIndexedFiles.NumDatas());

	cDataIndex1 = cIndexedFiles.WriteNew(szData1, iLen1);
	AssertTrue(cDataIndex1.HasFile());
	AssertInt((uint32)0, cDataIndex1.muiFile);
	AssertLong(0, cDataIndex1.muiIndex);
	AssertLong(1, cIndexedFiles.NumDatas());

	cDataIndex2 = cIndexedFiles.WriteNew(szData2, iLen2);
	AssertTrue(cDataIndex2.HasFile());
	AssertInt((uint32)1, cDataIndex2.muiFile);
	AssertLong(0, cDataIndex2.muiIndex);
	AssertLong(2, cIndexedFiles.NumDatas());
	
	AssertTrue(cController.End());
	AssertLong(2, cIndexedFiles.NumDatas());

	AssertTrue(cFileUtil.Exists(szDirectorty));
	AssertTrue(cFileUtil.Exists(szRewriteDirectorty));

	AssertIndexedFile(szDirectorty, "88_0.DAT", szData1, iLen1);
	AssertIndexedFile(szDirectorty, "100_0.DAT", szData2, iLen2);
	AssertIndexedFile(szRewriteDirectorty, "_88_0.DAT", szData1, iLen1);
	AssertIndexedFile(szRewriteDirectorty, "_100_0.DAT", szData2, iLen2);

	cIndexedFiles.Kill();
	cController.Kill();


	iLen3 = strlen(szData3);
	iLen4 = strlen(szData4);
	AssertSize(88, iLen3);
	AssertSize(100, iLen4);

	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cIndexedFiles.ReadIndexedFileDescriptors());  //Controller not begun.
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cController.Begin());
	AssertTrue(cIndexedFiles.ReadIndexedFileDescriptors());
	AssertFalse(cIndexedFiles.ReadIndexedFileDescriptors());  //Indices already read.
	AssertTrue(cController.End());
	AssertLong(2, cIndexedFiles.NumDatas());

	AssertSize(2, cIndexedFiles.NumFiles());
	AssertLong(1, cIndexedFiles.NumDatas(88));
	AssertLong(0, cIndexedFiles.NumDatas(89));
	AssertLong(1, cIndexedFiles.NumDatas(100));
	AssertLong(0, cIndexedFiles.NumDatas(101));

	AssertTrue(cController.Begin());

	cDataIndex3 = cIndexedFiles.WriteNew(szData3, iLen3);
	AssertTrue(cDataIndex3.HasFile());
	AssertInt((uint32)0, cDataIndex3.muiFile);
	AssertLong(1, cDataIndex3.muiIndex);
	AssertLong(3, cIndexedFiles.NumDatas());

	cDataIndex4 = cIndexedFiles.WriteNew(szData4, iLen4);
	AssertTrue(cDataIndex4.HasFile());
	AssertInt((uint32)1, cDataIndex4.muiFile);
	AssertLong(1, cDataIndex4.muiIndex);
	AssertLong(4, cIndexedFiles.NumDatas());
	
	AssertTrue(cController.End());

	szTemp.InitList(szData1, szData3, NULL);
	AssertIndexedFile(szDirectorty, "88_0.DAT", szTemp.Text(), szTemp.Length());
	AssertIndexedFile(szRewriteDirectorty, "_88_0.DAT", szTemp.Text(), szTemp.Length());
	szTemp.Kill();
	szTemp.InitList(szData2, szData4, NULL);
	AssertIndexedFile(szDirectorty, "100_0.DAT", szTemp.Text(), szTemp.Length());
	AssertIndexedFile(szRewriteDirectorty, "_100_0.DAT", szTemp.Text(), szTemp.Length());
	cIndexedFiles.Kill();
	cController.Kill();
	szTemp.Kill();

	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");
	AssertTrue(cController.Begin());
	cIndexedFiles.ReadIndexedFileDescriptors();
	AssertTrue(cController.End());

	AssertSize(2, cIndexedFiles.NumFiles());
	AssertLong(2, cIndexedFiles.NumDatas(88));
	AssertLong(0, cIndexedFiles.NumDatas(89));
	AssertLong(2, cIndexedFiles.NumDatas(100));
	AssertLong(0, cIndexedFiles.NumDatas(101));

	cIndexedFiles.Kill();
	cController.Kill();


	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");
	AssertTrue(cController.Begin());
	AssertTrue(cIndexedFiles.ReadIndexedFileDescriptors());
	AssertTrue(cController.End());
	AssertLong(4, cIndexedFiles.NumDatas());

	cIndexedFiles.Kill();
	cController.Kill();

	cController.Init(szDirectorty, szRewriteDirectorty);
	cController.SetSync(DS_No);
	cIndexedFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");
	cController.Begin();
	cIndexedFiles.ReadIndexedFileDescriptors();

	uiDataSize = cIndexedFiles.GetFileDataSize(0);
	AssertLSize(88, uiDataSize);

	cDataIndex.Init(0, 0);
	memset(szData, 0, 1024);
	AssertTrue(cIndexedFiles.Read(&cDataIndex, szData));
	AssertString(szData1, szData);

	cDataIndex.Init(0, 1);
	memset(szData, 0, 1024);
	AssertTrue(cIndexedFiles.Read(&cDataIndex, szData));
	AssertString(szData3, szData);

	uiDataSize = cIndexedFiles.GetFileDataSize(1);
	AssertLSize(100, uiDataSize);

	cDataIndex.Init(1, 0);
	memset(szData, 0, 1024);
	AssertTrue(cIndexedFiles.Read(&cDataIndex, szData));
	AssertString(szData2, szData);

	cDataIndex.Init(1, 1);
	memset(szData, 0, 1024);
	AssertTrue(cIndexedFiles.Read(&cDataIndex, szData));
	AssertString(szData4, szData);

	AssertTrue(cController.End());
	cIndexedFiles.Kill();
	cController.Kill();

	cFileUtil.RemoveDirs(szDirectorty, szRewriteDirectorty, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Files over a store in a directory, as an owner opens and commits them.
//
//////////////////////////////////////////////////////////////////////////
struct STestIndexedFiles
{
	CDurableFileController	cController;
	CIndexedFiles			cFiles;

	void Open(void)
	{
		cController.Init("Output" _FS_ "FilesEmptied", "Output" _FS_ "_FilesEmptied");
		cController.SetSync(DS_No);
		cFiles.Init(&cController, NULL, "DAT", "Files.IDX", "_Files.IDX");
		AssertTrue(cController.Recover());
		AssertTrue(cController.Begin());
		AssertTrue(cFiles.ReadIndexedFileDescriptors());
	}

	void Commit(void)
	{
		AssertTrue(cController.End());
		AssertTrue(cController.Begin());
	}

	void Close(void)
	{
		AssertTrue(cController.End());
		Kill();
	}

	void Kill(void)
	{
		AssertTrue(cFiles.Kill());
		cController.Kill();
	}

	void Remove(void)
	{
		CFileUtil	cFileUtil;

		cFileUtil.RemoveDirs("Output" _FS_ "FilesEmptied", "Output" _FS_ "_FilesEmptied", NULL);
	}

	CFileDataIndex Write(char c, lsize uiSize)
	{
		char			sz[256];
		CFileDataIndex	cIndex;

		memset(sz, c, (size)uiSize);
		cIndex = cFiles.WriteNew(sz, uiSize);
		AssertTrue(cIndex.HasFile());
		return cIndex;
	}

	void AssertData(char c, lsize uiSize, CFileDataIndex cIndex)
	{
		char	szExpected[256];
		char	szActual[256];

		memset(szExpected, c, (size)uiSize);
		memset(szActual, 0, 256);
		AssertLSize(uiSize, cFiles.GetFileDataSize(cIndex.muiFile));
		AssertTrue(cFiles.Read(&cIndex, szActual));
		AssertMemory(szExpected, szActual, (size)uiSize);
	}

	void AssertExists(bool bExpected, const char* szName)
	{
		CFileUtil	cFileUtil;
		CChars		sz;

		sz.Init("Output" _FS_ "FilesEmptied" _FS_);
		sz.Append(szName);
		AssertBool(bExpected, cFileUtil.Exists(sz.Text()));
		sz.Kill();
		sz.Init("Output" _FS_ "_FilesEmptied" _FS_ "_");
		sz.Append(szName);
		AssertBool(bExpected, cFileUtil.Exists(sz.Text()));
		sz.Kill();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Emptied datas are used again, the last emptied first, in the bracket that
// emptied them and when the files are opened again.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesUsedAgain(void)
{
	STestIndexedFiles	sFiles;
	CFileDataIndex		acIndex[5];
	CFileDataIndex		cIndex;
	CIndexedFile*		pcFile;
	CArrayBit			ab;
	int					i;

	sFiles.Remove();
	sFiles.Open();
	for (i = 0; i < 5; i++)
	{
		acIndex[i] = sFiles.Write((char)('A' + i), 100);
		AssertInt(i, (int)acIndex[i].muiIndex);
	}
	sFiles.Commit();

	AssertTrue(sFiles.cFiles.Delete(&acIndex[1]));
	AssertTrue(sFiles.cFiles.Delete(&acIndex[3]));
	AssertTrue(sFiles.cFiles.Delete(&acIndex[2]));
	AssertLong(5, sFiles.cFiles.NumDatas());
	pcFile = sFiles.cFiles.GetFile(100, 0);
	AssertLong(3, pcFile->NumEmpties());
	ab.Init();
	AssertLong(2, pcFile->GetUsedDataIndices(&ab));
	AssertTrue(ab.Get(0));
	AssertFalse(ab.Get(1));
	AssertFalse(ab.Get(2));
	AssertFalse(ab.Get(3));
	AssertTrue(ab.Get(4));
	ab.Kill();

	cIndex = sFiles.Write('x', 100);
	AssertInt(2, (int)cIndex.muiIndex);
	sFiles.AssertData('x', 100, cIndex);
	sFiles.Close();

	sFiles.Open();
	sFiles.AssertData('A', 100, acIndex[0]);
	sFiles.AssertData('x', 100, cIndex);
	sFiles.AssertData('E', 100, acIndex[4]);
	cIndex = sFiles.Write('y', 100);
	AssertInt(3, (int)cIndex.muiIndex);
	sFiles.Close();

	sFiles.Open();
	cIndex = sFiles.Write('z', 100);
	AssertInt(1, (int)cIndex.muiIndex);
	cIndex = sFiles.Write('w', 100);
	AssertInt(5, (int)cIndex.muiIndex);
	AssertLong(6, sFiles.cFiles.NumDatas());
	sFiles.AssertData('A', 100, acIndex[0]);
	sFiles.AssertData('z', 100, acIndex[1]);
	sFiles.AssertData('x', 100, acIndex[2]);
	sFiles.AssertData('y', 100, acIndex[3]);
	sFiles.AssertData('E', 100, acIndex[4]);
	sFiles.Close();
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// A file with nothing in it is deleted, and its place in the list goes to the
// next size that has no file, though not in the bracket that emptied it.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesDeleted(void)
{
	STestIndexedFiles	sFiles;
	CFileDataIndex		cOne;
	CFileDataIndex		cTwo;
	CFileDataIndex		cOther;

	sFiles.Remove();
	sFiles.Open();
	cOne = sFiles.Write('1', 50);
	cTwo = sFiles.Write('2', 50);
	cOther = sFiles.Write('o', 60);
	sFiles.Commit();
	sFiles.AssertExists(true, "50_0.DAT");

	AssertTrue(sFiles.cFiles.Delete(&cOne));
	AssertTrue(sFiles.cFiles.Delete(&cTwo));
	AssertLong(0, sFiles.cFiles.NumDatas(50));
	AssertFalse(sFiles.cFiles.Read(&cOne, NULL));
	sFiles.AssertExists(true, "50_0.DAT");
	cOne = sFiles.Write('3', 70);
	AssertInt(2, (int)cOne.muiFile);
	sFiles.Commit();
	sFiles.AssertExists(false, "50_0.DAT");
	sFiles.AssertExists(true, "70_0.DAT");
	AssertSize(3, sFiles.cFiles.NumFiles());

	cTwo = sFiles.Write('4', 80);
	AssertInt(0, (int)cTwo.muiFile);
	AssertInt(0, (int)cTwo.muiIndex);
	AssertSize(3, sFiles.cFiles.NumFiles());
	AssertSize(0, sFiles.cFiles.NumFiles(50));
	sFiles.Close();

	sFiles.Open();
	AssertSize(3, sFiles.cFiles.NumFiles());
	sFiles.AssertData('4', 80, cTwo);
	sFiles.AssertData('o', 60, cOther);
	sFiles.AssertData('3', 70, cOne);

	//Emptied and written to again in one bracket, and made and emptied in one.
	AssertTrue(sFiles.cFiles.Delete(&cTwo));
	cTwo = sFiles.Write('5', 80);
	AssertInt(0, (int)cTwo.muiFile);
	cOne = sFiles.Write('6', 90);
	AssertTrue(sFiles.cFiles.Delete(&cOne));
	sFiles.Commit();
	sFiles.AssertData('5', 80, cTwo);
	sFiles.AssertExists(false, "90_0.DAT");
	sFiles.Close();

	sFiles.Open();
	sFiles.AssertData('5', 80, cTwo);
	sFiles.AssertData('o', 60, cOther);
	sFiles.Close();
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// Records too small to have the next emptied one's index in them are left
// where they are.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesTooSmall(void)
{
	STestIndexedFiles	sFiles;
	CFileDataIndex		cIndex;
	CFileDataIndex		cNext;

	sFiles.Remove();
	sFiles.Open();
	cIndex = sFiles.Write('a', 3);
	AssertTrue(sFiles.cFiles.Delete(&cIndex));
	cNext = sFiles.Write('b', 3);
	AssertInt(1, (int)cNext.muiIndex);

	cIndex = sFiles.Write('c', 4);
	cNext = sFiles.Write('d', 4);
	AssertTrue(sFiles.cFiles.Delete(&cIndex));
	cIndex = sFiles.Write('e', 4);
	AssertInt(0, (int)cIndex.muiIndex);
	sFiles.AssertData('d', 4, cNext);
	sFiles.Close();
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// A list of emptied datas that is wrong never has a data in use written over
// or its file deleted.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesDamagedEmpties(void)
{
	STestIndexedFiles	sFiles;
	CFileDataIndex		cOne;
	CFileDataIndex		cTwo;
	CFileDataIndex		cNew;
	SLogConfig			sLogConfig;
	char				szUsed[100];

	//Deleted twice: with the count alone, the file would have nothing in it.
	sFiles.Remove();
	sFiles.Open();
	cOne = sFiles.Write('1', 100);
	cTwo = sFiles.Write('2', 100);
	AssertTrue(sFiles.cFiles.Delete(&cOne));
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(sFiles.cFiles.Delete(&cOne));
	gcLogger.SetConfig(&sLogConfig);
	sFiles.AssertData('2', 100, cTwo);
	cNew = sFiles.Write('3', 100);
	AssertInt(2, (int)cNew.muiIndex);
	sFiles.Commit();

	//Deleted twice, and used again once.
	cOne = sFiles.Write('4', 100);
	AssertTrue(sFiles.cFiles.Delete(&cNew));
	AssertTrue(sFiles.cFiles.Delete(&cNew));
	cNew = sFiles.Write('5', 100);
	sLogConfig = gcLogger.SetSilent();
	cTwo = sFiles.Write('6', 100);
	gcLogger.SetConfig(&sLogConfig);
	sFiles.AssertData('5', 100, cNew);
	sFiles.AssertData('6', 100, cTwo);
	sFiles.AssertData('4', 100, cOne);
	sFiles.Commit();

	//The first of them written to behind the list's back.
	AssertTrue(sFiles.cFiles.Delete(&cOne));
	memset(szUsed, 'u', 100);
	AssertTrue(sFiles.cFiles.WriteExisting(&cOne, szUsed, 100));
	sFiles.Close();
	sLogConfig = gcLogger.SetSilent();
	sFiles.Open();
	gcLogger.SetConfig(&sLogConfig);
	cNew = sFiles.Write('7', 100);
	sFiles.AssertData('u', 100, cOne);
	sFiles.AssertData('7', 100, cNew);
	sFiles.Close();
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// A bracket that empties datas, uses them again and deletes a file, stopped
// at every step: the files are all as they were before it or all as they are
// after, and what is written next harms neither.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesUsedAgainCrash(void)
{
	STestIndexedFiles	sFiles;
	CFileDataIndex		cA;
	CFileDataIndex		cB;
	CFileDataIndex		cC;
	CFileDataIndex		cNewA;
	CFileDataIndex		cNewC;
	CFileDataIndex		cNext;
	SLogConfig			sLogConfig;
	char				sz[256];
	size				uiSteps;
	size				uiBefore;
	size				uiAfter;
	bool				bEnded;
	bool				bAfter;

	uiBefore = 0;
	uiAfter = 0;
	bEnded = false;
	for (uiSteps = 0; !bEnded; uiSteps++)
	{
		sFiles.Remove();
		sFiles.Open();
		cA = sFiles.Write('a', 40);
		cB = sFiles.Write('b', 40);
		cC = sFiles.Write('c', 41);
		sFiles.Commit();

		AssertTrue(sFiles.cFiles.Delete(&cA));
		cNewC = sFiles.Write('C', 40);
		AssertInt((int)cA.muiIndex, (int)cNewC.muiIndex);
		AssertTrue(sFiles.cFiles.Delete(&cC));
		cNewA = sFiles.Write('A', 42);
		sFiles.cController.StopEndAfter(uiSteps);
		bEnded = sFiles.cController.End();
		if (!bEnded)
		{
			sFiles.cController.Abort();
		}
		sFiles.Kill();

		sLogConfig = gcLogger.SetSilent();
		sFiles.Open();
		gcLogger.SetConfig(&sLogConfig);
		memset(sz, 0, 256);
		AssertTrue(sFiles.cFiles.Read(&cA, sz));
		bAfter = sz[0] == 'C';
		sFiles.AssertData('b', 40, cB);
		if (bAfter)
		{
			uiAfter++;
			sFiles.AssertData('C', 40, cNewC);
			sFiles.AssertData('A', 42, cNewA);
			sFiles.AssertExists(false, "41_0.DAT");
			sFiles.AssertExists(true, "42_0.DAT");
		}
		else
		{
			AssertFalse(bEnded);
			uiBefore++;
			sFiles.AssertData('a', 40, cA);
			sFiles.AssertData('c', 41, cC);
			sFiles.AssertExists(true, "41_0.DAT");
			sFiles.AssertExists(false, "42_0.DAT");
		}
		cNext = sFiles.Write('n', 40);
		AssertInt(2, (int)cNext.muiIndex);
		sFiles.Close();
	}
	AssertTrue(uiBefore > 1);
	AssertTrue(uiAfter > 1);
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// Every file's backup has its own name, in a store with no subdirectory too.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesBackupNames(void)
{
	STestIndexedFiles	sFiles;
	CFileUtil			cFileUtil;

	sFiles.Remove();
	sFiles.Open();
	sFiles.Write('a', 40);
	sFiles.Close();
	sFiles.AssertExists(true, "Files.IDX");
	sFiles.AssertExists(true, "40_0.DAT");
	AssertTrue(cFileUtil.Exists("Output" _FS_ "_FilesEmptied" _FS_ "_Files.IDX"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "_FilesEmptied" _FS_ "_40_0.DAT"));
	AssertFalse(cFileUtil.Exists("Output" _FS_ "_FilesEmptied" _FS_ "Files.IDX"));
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// A file that can't be made isn't kept, and the empty one whose place it was to have stays.
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFilesNotMade(void)
{
	STestIndexedFiles	sFiles;
	CIndexedFiles		cFiles;
	CFileDataIndex		cIndex;
	CChars				sz;
	SLogConfig			sLogConfig;
	CFileUtil			cFileUtil;
	CFileBasic			cFile;
	int					i;

	//A file there already that isn't a whole number of records long.
	sFiles.Remove();
	sFiles.Open();
	cIndex = sFiles.Write('a', 40);
	sFiles.Commit();
	cFile.Init(DiskFile("Output" _FS_ "FilesEmptied" _FS_ "50_0.DAT"));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertTrue(cFile.WriteData("bad", 3));
	AssertTrue(cFile.Close());
	cFile.Kill();
	for (i = 0; i < 2; i++)
	{
		AssertNull(sFiles.cFiles.GetOrCreateFile(50));
		AssertSize(1, sFiles.cFiles.NumFiles());
	}

	//The same, with an empty file's place to have.
	AssertTrue(sFiles.cFiles.Delete(&cIndex));
	sFiles.Commit();
	for (i = 0; i < 2; i++)
	{
		AssertNull(sFiles.cFiles.GetOrCreateFile(50));
		AssertSize(1, sFiles.cFiles.NumFiles());
		AssertSize(1, sFiles.cFiles.NumFiles(40));
	}
	AssertTrue(cFileUtil.Delete("Output" _FS_ "FilesEmptied" _FS_ "50_0.DAT"));
	cIndex = sFiles.Write('b', 50);
	AssertInt(0, (int)cIndex.muiFile);
	sFiles.Close();
	sFiles.Open();
	sFiles.AssertData('b', 50, cIndex);
	sFiles.Close();

	//A directory so long that a data file's name in it is too long.
	sz.InitLength(MAX_DIRECTORY_LENGTH - 5);
	memset(sz.Text(), 'd', sz.Length());
	sFiles.cController.Init("Output" _FS_ "FilesEmptied", "Output" _FS_ "_FilesEmptied");
	AssertTrue(sFiles.cController.Begin());
	cFiles.Init(&sFiles.cController, sz.Text(), "DAT", "Files.IDX", "_Files.IDX");
	sLogConfig = gcLogger.SetSilent();
	AssertNull(cFiles.GetOrCreateFile(50));
	gcLogger.SetConfig(&sLogConfig);
	AssertSize(0, cFiles.NumFiles());
	sFiles.cController.Abort();
	AssertTrue(cFiles.Kill());
	sFiles.cController.Kill();
	sz.Kill();
	sFiles.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIndexedFiles(void)
{
	TypeConverterInit();
	DataMemoryInit();
	BeginTests();

	TestIndexedFilesInitAndKillWihtoutOpen();
	TestIndexedFilesWorkingDirectory();
	TestIndexedFilesWrite();
	TestIndexedFilesUsedAgain();
	TestIndexedFilesDeleted();
	TestIndexedFilesTooSmall();
	TestIndexedFilesDamagedEmpties();
	TestIndexedFilesUsedAgainCrash();
	TestIndexedFilesBackupNames();
	TestIndexedFilesNotMade();

	TestStatistics();
	DataMemoryKill();
	TypeConverterKill();
}

