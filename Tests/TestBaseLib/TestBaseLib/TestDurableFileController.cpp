#ifdef LINUX_GNU
#include <dirent.h>
#endif // LINUX_GNU
#include "BaseLib/DataMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/DurableFile.h"
#include "BaseLib/DurableSet.h"
#include "BaseLib/DurableFileController.h"
#include "BaseLib/NativeThread.h"
#include "TestTransactionHelper.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


#define ENDING_DIRECTORY	"Output" _FS_ "Durable8"
#define ENDING_FILES		4
#define ENDING_MAX_SIZE		20000
#define ENDING_ROUNDS		60
#define ENDING_STACK		0x4000


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerDirectoryCreation(void)
{
	CDurableFileController	cController;
	CDurableFile			cDurableFile;
	char					szDirectory[] = "Output" _FS_ "Durable2" _FS_ "Write";
	char					szRewrite[] = "Output" _FS_ "Durable2" _FS_ "Rewrite";
	CFileUtil				cFileUtil;

	cFileUtil.RemoveDir("Output" _FS_ "Durable2");

	cController.Init(szDirectory, szRewrite);

	cDurableFile.Init(&cController, "Sub" _FS_ "Test.txt", "Sub" _FS_ "Test.txt");

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable2" _FS_ "Write" _FS_ "Sub" _FS_ "Test.txt"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable2" _FS_ "Rewrite" _FS_ "Sub" _FS_ "Test.txt"));

	cController.Begin();
	cController.End();
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable2" _FS_ "Write" _FS_ "Sub" _FS_ "Test.txt"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable2" _FS_ "Rewrite" _FS_ "Sub" _FS_ "Test.txt"));


	cController.Begin();
	cDurableFile.Write("Conan", 5, 1);
	cController.End();
	AssertBool(true, cFileUtil.Exists("Output" _FS_ "Durable2" _FS_ "Write" _FS_ "Sub" _FS_ "Test.txt"));
	AssertBool(true, cFileUtil.Exists("Output" _FS_ "Durable2" _FS_ "Rewrite" _FS_ "Sub" _FS_ "Test.txt"));

	cDurableFile.Kill();
	cController.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Durable2");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerRecovery(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cDurableFile1;
	CDurableFile			cDurableFile2;
	CDurableFile			cDurableFile3;
	CDurableFile			cDurableFile4;
	bool					bResult;
	char					szDirectory[] = "Output" _FS_ "Durable1" _FS_ "Write";
	char					szRewrite[] = "Output" _FS_ "Durable1" _FS_ "Rewrite";

	cFileUtil.RemoveDir("Output" _FS_ "Durable1");

	cController.Init(szDirectory, szRewrite);

	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	cDurableFile2.Init(&cController, "2.txt", "2.txt");
	cDurableFile3.Init(&cController, "3.txt", "3.txt");
	cDurableFile4.Init(&cController, "4.txt", "4.txt");

	cController.Begin();
	cDurableFile1.Write("Dulcedo ", 8, 1);
	cDurableFile1.Write("Cogitationis", 12, 1);

	//Write some date to the files.
	cDurableFile4.Write("Age ", 4, 1);
	cDurableFile4.Write("Chaos ", 6, 1);
	cDurableFile4.Write("Battle ", 7, 1);
	cDurableFile4.Write("Orcs ", 5, 1);
	cDurableFile4.Write("Humans", 6, 1);

	cDurableFile3.Write(4, "BBBB", 4, 1);
	cDurableFile3.Write(0, "AAAA", 4, 1);
	cDurableFile3.Write(12, "DDDD", 4, 1);
	cDurableFile3.Write(8, "CCCC", 4, 1);

	cController.End();
	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();
	cController.Kill();

	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "4.txt", "Age Chaos Battle Orcs Humans");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "4.txt", "Age Chaos Battle Orcs Humans");

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "2.txt"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "2.txt"));

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "Mark1.Write"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "Mark2.Rewrite"));

	//////////////////////////////////////////////////////////////////////////

	cController.Init(szDirectory, szRewrite);

	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	cDurableFile2.Init(&cController, "2.txt", "2.txt");
	cDurableFile3.Init(&cController, "3.txt", "3.txt");
	cDurableFile4.Init(&cController, "4.txt", "4.txt");

	//Recovery should do nothing as the files are consistent.
	bResult = cController.Recover(&cDurableFile1, &cDurableFile2, &cDurableFile3, &cDurableFile4, NULL);
	AssertTrue(bResult);

	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();
	cController.Kill();

	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "4.txt", "Age Chaos Battle Orcs Humans");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "4.txt", "Age Chaos Battle Orcs Humans");

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "2.txt"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "2.txt"));

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write" _FS_ "Mark1.Write"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "Mark2.Rewrite"));

	//////////////////////////////////////////////////////////////////////////

	cFileUtil.Touch("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "Mark1.Write");
	cFileUtil.Delete("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "3.txt");
	cFileUtil.Delete("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "4.txt");

	//Init only checks its arguments.  Check finds the interrupted commit.
	bResult = cController.Init(szDirectory, szRewrite);
	AssertTrue(bResult);
	AssertFalse(cController.Check(false, false));

	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	cDurableFile2.Init(&cController, "2.txt", "2.txt");
	cDurableFile3.Init(&cController, "3.txt", "3.txt");
	cDurableFile4.Init(&cController, "4.txt", "4.txt");

	//Recovery should copy 3.txt and 4.txt back again.
	bResult = cController.Recover(&cDurableFile1, &cDurableFile2, &cDurableFile3, &cDurableFile4, NULL);
	AssertTrue(bResult);

	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();
	cController.Kill();

	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "4.txt", "Age Chaos Battle Orcs Humans");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "4.txt", "Age Chaos Battle Orcs Humans");

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "2.txt"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "2.txt"));

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "Mark1.Write"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "Mark2.Rewrite"));

	//////////////////////////////////////////////////////////////////////////

	cFileUtil.Touch("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "Mark1.Write");
	cFileUtil.Touch("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "Mark2.Rewrite");
	cFileUtil.Delete("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "1.txt");
	cFileUtil.Delete("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "4.txt");

	cController.Init(szDirectory, szRewrite);

	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	cDurableFile2.Init(&cController, "2.txt", "2.txt");
	cDurableFile3.Init(&cController, "3.txt", "3.txt");
	cDurableFile4.Init(&cController, "4.txt", "4.txt");

	//Recovery should copy _1.txt and _4.txt back again.
	bResult = cController.Recover(&cDurableFile1, &cDurableFile2, &cDurableFile3, &cDurableFile4, NULL);
	AssertTrue(bResult);

	cController.Kill();

	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "1.txt", "Dulcedo Cogitationis");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "3.txt", "AAAABBBBCCCCDDDD");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "4.txt", "Age Chaos Battle Orcs Humans");
	AssertFileString("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "4.txt", "Age Chaos Battle Orcs Humans");

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "2.txt"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "2.txt"));

	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Write"  _FS_ "Mark1.Write"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable1" _FS_ "Rewrite"  _FS_ "Mark2.Rewrite"));

	//////////////////////////////////////////////////////////////////////////
	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Durable1");
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerTwoInOneDirectory(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController1;
	CDurableFileController	cController2;
	CDurableFile			cDurableFile1;
	CDurableFile			cDurableFile2;
	CDurableFile			cDurableFile3;
	CDurableFile			cDurableFile4;
	bool					bResult;
	char					szDirectory[] = "Output" _FS_ "Durable3" _FS_ "Write";
	char					szRewrite[] = "Output" _FS_ "Durable3" _FS_ "Rewrite";

	cFileUtil.RemoveDir("Output" _FS_ "Durable3");

	bResult = cController1.Init(szDirectory, szRewrite, "C1_Mark1.Write", "C1_Mark2.Rewrite");
	AssertTrue(bResult); 
	bResult = cController2.Init(szDirectory, szRewrite, "C2_Mark1.Write", "C2_Mark2.Rewrite");
	AssertTrue(bResult);

	cController1.Begin();
	cController2.Begin();

	cDurableFile1.Init(&cController1, "1.txt", "1.txt");
	cDurableFile2.Init(&cController1, "2.txt", "2.txt");
	cDurableFile3.Init(&cController2, "3.txt", "3.txt");
	cDurableFile4.Init(&cController2, "4.txt", "4.txt");

	cDurableFile1.Write("Dulcedo ", 8, 1);
	cDurableFile1.Write("Cogitationis", 12, 1);

	cDurableFile2.Write("Alpha ", 6, 1);
	cDurableFile2.Write("Centauri", 8, 1);

	cDurableFile3.Write(4, "BBBB", 4, 1);
	cDurableFile3.Write(0, "AAAA", 4, 1);
	cDurableFile3.Write(12, "DDDD", 4, 1);
	cDurableFile3.Write(8, "CCCC", 4, 1);

	cDurableFile4.Write("Age ", 4, 1);
	cDurableFile4.Write("Chaos ", 6, 1);
	cDurableFile4.Write("Battle ", 7, 1);
	cDurableFile4.Write("Orcs ", 5, 1);
	cDurableFile4.Write("Humans", 6, 1);

	cController1.End();
	cController2.End();
	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();
	cController1.Kill();
	cController2.Kill();

	AssertTrue(cFileUtil.Touch("Output" _FS_ "Durable3" _FS_ "Write"  _FS_ "C2_Mark1.Write"));
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Durable3" _FS_ "Write"  _FS_ "3.txt"));
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Durable3" _FS_ "Write"  _FS_ "4.txt"));

	bResult = cController1.Init(szDirectory, szRewrite, "C1_Mark1.Write", "C1_Mark2.Rewrite");
	AssertTrue(bResult);
	bResult = cController2.Init(szDirectory, szRewrite, "C2_Mark1.Write", "C2_Mark2.Rewrite");
	AssertTrue(bResult);
	AssertTrue(cController1.Check(false, false));
	AssertFalse(cController2.Check(false, false));

	cDurableFile1.Init(&cController1, "1.txt", "1.txt");
	cDurableFile2.Init(&cController1, "2.txt", "2.txt");
	cDurableFile3.Init(&cController2, "3.txt", "3.txt");
	cDurableFile4.Init(&cController2, "4.txt", "4.txt");

	AssertSize(0, cController1.NumFiles());
	AssertSize(0, cController2.NumFiles());
	bResult = cController1.Recover(&cDurableFile1, &cDurableFile2, NULL);
	AssertTrue(bResult);

	bResult = cController2.Recover(&cDurableFile3, &cDurableFile4, NULL);
	AssertTrue(bResult);

	AssertTrue(cFileUtil.Exists("Output" _FS_ "Durable3" _FS_ "Write"  _FS_ "3.txt"));
	AssertTrue(cFileUtil.Exists("Output" _FS_ "Durable3" _FS_ "Write"  _FS_ "4.txt"));

	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();
	cController1.Kill();
	cController2.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "Durable3");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CountOpenFileDescriptors(void)
{
#ifdef LINUX_GNU
	DIR*			pDIR;
	struct dirent*	pDirEnt;
	int				iCount;

	iCount = 0;
	pDIR = opendir("/proc/self/fd");
	if (pDIR != NULL)
	{
		pDirEnt = readdir(pDIR);
		while (pDirEnt != NULL)
		{
			iCount++;
			pDirEnt = readdir(pDIR);
		}
		closedir(pDIR);
	}
	return iCount;
#else
	return 0;
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertDurableFileControllerCrashState(bool bNew)
{
	CFileUtil	cFileUtil;

	if (bNew)
	{
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "1.txt", "New One Longer");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "1.txt", "New One Longer");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "2.txt", "New2");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "2.txt", "New2");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "3.txt", "Three");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "3.txt", "Three");
	}
	else
	{
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "1.txt", "Old One");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "1.txt", "Old One");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "2.txt", "Old Two Is Longer");
		AssertFileString("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "2.txt", "Old Two Is Longer");
		AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "3.txt"));
		AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "3.txt"));
	}
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable4" _FS_ "Write" _FS_ "Mark1.Write"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "Mark2.Rewrite"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerCrash(int iCrashPoint, bool bPassFiles)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cDurableFile1;
	CDurableFile			cDurableFile2;
	CDurableFile			cDurableFile3;
	CDurableFile*			apcFiles[3];
	int						i;
	int						iStep;
	SLogConfig				sLogConfig;
	char					szDirectory[] = "Output" _FS_ "Durable4" _FS_ "Write";
	char					szRewrite[] = "Output" _FS_ "Durable4" _FS_ "Rewrite";
	int						iOpenFiles;

	cFileUtil.RemoveDir("Output" _FS_ "Durable4");
	iOpenFiles = CountOpenFileDescriptors();

	cController.Init(szDirectory, szRewrite);
	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	cDurableFile2.Init(&cController, "2.txt", "2.txt");
	cDurableFile3.Init(&cController, "3.txt", "3.txt");

	AssertTrue(cController.Begin());
	cDurableFile1.Write("Old One", 7, 1);
	cDurableFile2.Write("Old Two Is Longer", 17, 1);
	AssertTrue(cController.End());

	//Change the files, then do the steps of CDurableSet::WriteFiles one at a time and stop at iCrashPoint as if the process died.
	AssertTrue(cController.Begin());
	cDurableFile1.Write(0, "New One Longer", 14, 1);
	AssertTrue(cDurableFile2.Truncate(0));
	cDurableFile2.Write(0, "New2", 4, 1);
	cDurableFile3.Write("Three", 5, 1);

	apcFiles[0] = &cDurableFile1;
	apcFiles[1] = &cDurableFile2;
	apcFiles[2] = &cDurableFile3;

	iStep = 0;
	if (iStep++ < iCrashPoint)
	{
		AssertTrue(cController.StartEnd(false));
		AssertTrue(cController.GetDurableSet()->MarkStart());
	}
	for (i = 0; i < 3; i++)
	{
		if (iStep++ < iCrashPoint)
		{
			AssertTrue(apcFiles[i]->WritePrimary());
		}
	}
	if (iStep++ < iCrashPoint)
	{
		AssertTrue(cController.GetDurableSet()->MarkRewrite());
	}
	for (i = 0; i < 3; i++)
	{
		if (iStep++ < iCrashPoint)
		{
			AssertTrue(apcFiles[i]->WriteBackup());
		}
	}
	if (iStep++ < iCrashPoint)
	{
		//First half of CDurableSet::MarkFinish.
		AssertTrue(cFileUtil.Delete("Output" _FS_ "Durable4" _FS_ "Rewrite" _FS_ "Mark2.Rewrite"));
	}

	//Files left open by the 'crash' are reported as errors when killed.
	sLogConfig = gcLogger.SetSilent();
	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cController.Kill();
	gcLogger.SetConfig(&sLogConfig);

	//A crash releases every open file.  Killing the abandoned files must do the same or Windows cannot open them again.
	AssertInt(iOpenFiles, CountOpenFileDescriptors());

	//Recover finds the files to copy from the list in the start mark.  Files passed in as well are only copied once.
	cController.Init(szDirectory, szRewrite);
	if (bPassFiles)
	{
		cDurableFile1.Init(&cController, "1.txt", "1.txt");
		cDurableFile2.Init(&cController, "2.txt", "2.txt");
		cDurableFile3.Init(&cController, "3.txt", "3.txt");
		AssertTrue(cController.Recover(&cDurableFile1, &cDurableFile2, &cDurableFile3, NULL));
		cDurableFile1.Kill();
		cDurableFile2.Kill();
		cDurableFile3.Kill();
	}
	else
	{
		AssertTrue(cController.Recover());
	}
	cController.Kill();

	//Until the rewrite mark exists the old files must come back.  After it the new files must.
	AssertDurableFileControllerCrashState(iCrashPoint > 4);

	cFileUtil.RemoveDir("Output" _FS_ "Durable4");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerIncompleteMark(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cDurableFile1;
	CTextFile				cMark;
	SLogConfig				sLogConfig;
	char					szDirectory[] = "Output" _FS_ "Durable5" _FS_ "Write";
	char					szRewrite[] = "Output" _FS_ "Durable5" _FS_ "Rewrite";

	cFileUtil.RemoveDir("Output" _FS_ "Durable5");

	cController.Init(szDirectory, szRewrite);
	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	AssertTrue(cController.Begin());
	cDurableFile1.Write("Kept", 4, 1);
	AssertTrue(cController.End());
	cDurableFile1.Kill();
	cController.Kill();

	//A start mark cut short by a crash, without the "#End" line.  The second path is cut off too.
	cMark.Init();
	cMark.mcText.Append("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "1.txt");
	cMark.mcText.AppendNewLine();
	cMark.mcText.Append("Output" _FS_ "Durable5" _FS_ "Rew");
	AssertTrue(cMark.Write("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "Mark1.Write"));
	cMark.Kill();

	//Only the start mark: no primary file was written yet, so nothing is copied and the files are kept.
	cController.Init(szDirectory, szRewrite);
	sLogConfig = gcLogger.SetSilent();
	AssertTrue(cController.Recover());
	gcLogger.SetConfig(&sLogConfig);
	cController.Kill();
	AssertFileString("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "1.txt", "Kept");
	AssertFileString("Output" _FS_ "Durable5" _FS_ "Rewrite" _FS_ "1.txt", "Kept");
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "Mark1.Write"));

	//With the rewrite mark the start mark must have been complete, so an incomplete one is an error.
	cMark.Init();
	cMark.mcText.Append("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "1.txt");
	AssertTrue(cMark.Write("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "Mark1.Write"));
	cMark.Kill();
	AssertTrue(cFileUtil.Touch("Output" _FS_ "Durable5" _FS_ "Rewrite" _FS_ "Mark2.Rewrite"));

	cController.Init(szDirectory, szRewrite);
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cController.Recover());
	gcLogger.SetConfig(&sLogConfig);
	cController.Kill();
	AssertFileString("Output" _FS_ "Durable5" _FS_ "Write" _FS_ "1.txt", "Kept");
	AssertFileString("Output" _FS_ "Durable5" _FS_ "Rewrite" _FS_ "1.txt", "Kept");

	cFileUtil.RemoveDir("Output" _FS_ "Durable5");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerNoSync(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cDurableFile1;
	char					szDirectory[] = "Output" _FS_ "Durable6" _FS_ "Write";
	char					szRewrite[] = "Output" _FS_ "Durable6" _FS_ "Rewrite";

	cFileUtil.RemoveDir("Output" _FS_ "Durable6");

	cController.Init(szDirectory, szRewrite);
	AssertTrue(cController.IsSync());
	cController.SetSync(DS_No);
	AssertFalse(cController.IsSync());

	//Without syncing the files are still written to both directories and the marks are removed.
	cDurableFile1.Init(&cController, "1.txt", "1.txt");
	AssertTrue(cController.Begin());
	cDurableFile1.Write("Unsynced", 8, 1);
	AssertTrue(cController.End());
	AssertFileString("Output" _FS_ "Durable6" _FS_ "Write" _FS_ "1.txt", "Unsynced");
	AssertFileString("Output" _FS_ "Durable6" _FS_ "Rewrite" _FS_ "1.txt", "Unsynced");
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable6" _FS_ "Write" _FS_ "Mark1.Write"));
	AssertBool(false, cFileUtil.Exists("Output" _FS_ "Durable6" _FS_ "Rewrite" _FS_ "Mark2.Rewrite"));

	cController.SetSync(DS_Yes);
	AssertTrue(cController.IsSync());

	cDurableFile1.Kill();
	cController.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "Durable6");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerInit(void)
{
	CDurableFileController	cController;
	SLogConfig				sLogConfig;

	//Init only fails on bad arguments, and the controller can still be killed.
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cController.Init("", "Output" _FS_ "Durable7" _FS_ "Rewrite"));
	cController.Kill();
	AssertFalse(cController.Init("Output" _FS_ "Durable7" _FS_ "Same", "Output" _FS_ "Durable7" _FS_ "Same"));
	cController.Kill();
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cController.Init("Output" _FS_ "Durable7" _FS_ "Write", "Output" _FS_ "Durable7" _FS_ "Rewrite"));
	AssertTrue(cController.IsDurable());
	cController.Kill();

	AssertTrue(cController.Init("Output" _FS_ "Durable7" _FS_ "Write"));
	AssertFalse(cController.IsDurable());
	cController.Kill();
}


#ifndef __LIBC65__
//////////////////////////////////////////////////////////////////////////
//
// Between StartEnd and FinishEnd every file reads as it was left, whichever of the
// steps of WriteFiles have been taken, and none can be changed.
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerReadEnding(size uiSteps)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cChanged;
	CDurableFile			cDeleted;
	CDurableFile			cNew;
	CDurableFile			cRead;
	CDurableFile			cUnused;
	SLogConfig				sLogConfig;
	char					szData[32];
	bool					bResult;

	cFileUtil.RemoveDir(ENDING_DIRECTORY);
	cController.Init(ENDING_DIRECTORY _FS_ "Write", ENDING_DIRECTORY _FS_ "Rewrite");
	cController.SetSync(DS_No);
	cChanged.Init(&cController, "Changed.txt", "Changed.txt");
	cDeleted.Init(&cController, "Deleted.txt", "Deleted.txt");
	cNew.Init(&cController, "New.txt", "New.txt");
	cRead.Init(&cController, "Read.txt", "Read.txt");
	cUnused.Init(&cController, "Unused.txt", "Unused.txt");

	AssertFalse(cController.IsEnding());
	AssertTrue(cController.Begin());
	AssertLSize(1, cChanged.Write("The quick brown fox", 19, 1));
	AssertLSize(1, cDeleted.Write("Gone", 4, 1));
	AssertLSize(1, cRead.Write("Only read", 9, 1));
	AssertLSize(1, cUnused.Write("Not looked at", 13, 1));
	AssertTrue(cController.End());

	AssertTrue(cController.Begin());
	AssertLSize(1, cChanged.Write(4, "slow ", 5, 1));
	AssertTrue(cChanged.Truncate(15));
	AssertTrue(cDeleted.DeleteAtCommit());
	AssertLSize(1, cNew.Write("New", 3, 1));
	AssertLSize(1, cRead.Read(0, szData, 4, 1));
	AssertFalse(cRead.HasChanges());

	sLogConfig = gcLogger.SetSilent();
	AssertTrue(cController.StartEnd(true));
	AssertFalse(cController.StartEnd(true));
	AssertTrue(cController.IsEnding());
	AssertLSize(0, cChanged.Write(0, "Too late", 8, 1));
	AssertFalse(cChanged.Truncate(0));
	AssertFalse(cChanged.DeleteAtCommit());
	AssertLSize(0, cUnused.Write("Too late", 8, 1));

	cController.StopEndAfter(uiSteps);
	bResult = cController.WriteFiles();
	AssertBool(uiSteps >= 10, bResult);

	memset(szData, 0, 32);
	AssertLong(15, cChanged.Size());
	AssertLSize(1, cChanged.Read(0, szData, 15, 1));
	AssertString("The slow  brown", szData);
	AssertLong(0, cDeleted.Size());
	AssertLSize(0, cDeleted.Read(0, szData, 1, 1));
	memset(szData, 0, 32);
	AssertLSize(1, cNew.Read(0, szData, 3, 1));
	AssertString("New", szData);
	AssertLSize(1, cRead.Read(0, szData, 9, 1));
	AssertString("Only read", szData);
	AssertLSize(1, cUnused.Read(0, szData, 13, 1));
	AssertString("Not looked at", szData);
	gcLogger.SetConfig(&sLogConfig);

	if (bResult)
	{
		cController.FinishEnd();
		AssertFalse(cController.IsEnding());
		AssertFileMemory(ENDING_DIRECTORY _FS_ "Write" _FS_ "Changed.txt", (void*)"The slow  brown", 15);
		AssertFileMemory(ENDING_DIRECTORY _FS_ "Rewrite" _FS_ "Changed.txt", (void*)"The slow  brown", 15);
		AssertFalse(cFileUtil.Exists(ENDING_DIRECTORY _FS_ "Write" _FS_ "Deleted.txt"));
		AssertFalse(cFileUtil.Exists(ENDING_DIRECTORY _FS_ "Rewrite" _FS_ "Deleted.txt"));
	}
	else
	{
		cController.Abort();
		AssertFalse(cController.IsEnding());
		sLogConfig = gcLogger.SetSilent();
		AssertTrue(cController.Recover());
		gcLogger.SetConfig(&sLogConfig);
	}
	AssertTrue(cController.Begin());
	AssertLong((uiSteps >= 5) ? 15 : 19, cChanged.Size());
	AssertTrue(cController.End());

	cChanged.Kill();
	cDeleted.Kill();
	cNew.Kill();
	cRead.Kill();
	cUnused.Kill();
	cController.Kill();
	cFileUtil.RemoveDir(ENDING_DIRECTORY);
}


struct SEndingFile
{
	CDurableFile	cFile;
	filePos			iSize;
	char			acData[ENDING_MAX_SIZE];

	void Change(uint32* puiRandom)
	{
		static char	acWrite[3000];
		int			iKind;
		filePos		iPosition;
		lsize		uiLength;

		iKind = (int)(NextEndingRandom(puiRandom) % 12);
		if (iKind == 0)
		{
			AssertTrue(cFile.DeleteAtCommit());
			iSize = 0;
			memset(acData, 0, ENDING_MAX_SIZE);
		}
		else if (iKind <= 2)
		{
			iPosition = (filePos)(NextEndingRandom(puiRandom) % ENDING_MAX_SIZE);
			AssertTrue(cFile.Truncate((lsize)iPosition));
			if (iPosition < iSize)
			{
				memset(&acData[iPosition], 0, (size)(iSize - iPosition));
			}
			iSize = iPosition;
		}
		else
		{
			uiLength = 1 + NextEndingRandom(puiRandom) % 3000;
			iPosition = (filePos)(NextEndingRandom(puiRandom) % (ENDING_MAX_SIZE - uiLength));
			memset(acWrite, (int)(1 + NextEndingRandom(puiRandom) % 250), (size)uiLength);
			AssertLSize(1, cFile.Write(iPosition, acWrite, uiLength, 1));
			memcpy(&acData[iPosition], acWrite, (size)uiLength);
			if (iPosition + (filePos)uiLength > iSize)
			{
				iSize = iPosition + (filePos)uiLength;
			}
		}
	}

	bool ReadsRight(uint32* puiRandom)
	{
		static char	acRead[ENDING_MAX_SIZE];
		filePos		iPosition;
		lsize		uiLength;

		if (cFile.Size() != iSize)
		{
			return false;
		}
		if (iSize == 0)
		{
			return true;
		}
		iPosition = (filePos)(NextEndingRandom(puiRandom) % (uint32)iSize);
		uiLength = 1 + NextEndingRandom(puiRandom) % (uint32)(iSize - iPosition);
		return (cFile.Read(iPosition, acRead, uiLength, 1) == 1) && (memcmp(acRead, &acData[iPosition], (size)uiLength) == 0);
	}

	static uint32 NextEndingRandom(uint32* puiRandom)
	{
		*puiRandom = *puiRandom * 1103515245u + 12345u;
		return *puiRandom >> 8;
	}
};


struct SEndingThread
{
	CDurableFileController*	pcController;
	CTestStage				cDone;
	bool					bResult;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void WriteEnding(void* pvData)
{
	SEndingThread*	psData;

	psData = (SEndingThread*)pvData;
	psData->bResult = psData->pcController->WriteFiles();
	psData->cDone.Set(1);
}


//////////////////////////////////////////////////////////////////////////
//
// Files changed at random are written by one thread while another reads them.
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileControllerReadThread(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	SEndingFile*			asFiles;
	SEndingThread			sThread;
	CNativeThread			cThread;
	char					szName[16];
	CChars					szPath;
	uint32					uiRandom;
	int						i;
	int						j;
	int						iRound;
	int						iReads;
	int						iWrong;

	cFileUtil.RemoveDir(ENDING_DIRECTORY);
	cController.Init(ENDING_DIRECTORY _FS_ "Write", ENDING_DIRECTORY _FS_ "Rewrite");
	asFiles = new SEndingFile[ENDING_FILES]();
	for (i = 0; i < ENDING_FILES; i++)
	{
		snprintf(szName, 16, "%d.bin", i);
		asFiles[i].cFile.Init(&cController, szName, szName);
	}
	sThread.pcController = &cController;
	sThread.cDone.Init();

	uiRandom = 20261225;
	iReads = 0;
	iWrong = 0;
	for (iRound = 0; iRound < ENDING_ROUNDS; iRound++)
	{
		cController.SetSync((iRound % 4 == 0) ? DS_Yes : DS_No);
		AssertTrue(cController.Begin());
		for (i = 0; i < ENDING_FILES; i++)
		{
			//Some rounds leave a file unchanged, to be read for the first time while the others are written.
			for (j = (int)(SEndingFile::NextEndingRandom(&uiRandom) % 6); j > 0; j--)
			{
				asFiles[i].Change(&uiRandom);
			}
		}

		sThread.bResult = false;
		sThread.cDone.Set(0);
		AssertTrue(cController.StartEnd(true));
		cThread.Init();
		AssertTrue(cThread.Start(WriteEnding, &sThread, ENDING_STACK));
		do
		{
			iWrong += asFiles[iReads % ENDING_FILES].ReadsRight(&uiRandom) ? 0 : 1;
			iReads++;
		}
		while (sThread.cDone.Get() == 0);
		cThread.Join();
		cThread.Kill();
		AssertTrue(sThread.bResult);
		for (i = 0; i < ENDING_FILES; i++)
		{
			iWrong += asFiles[i].ReadsRight(&uiRandom) ? 0 : 1;
		}
		cController.FinishEnd();

		for (i = 0; i < ENDING_FILES; i++)
		{
			AssertTrue(asFiles[i].cFile.CheckIdentical(true, true));
			szPath.Init(asFiles[i].cFile.GetFilename());
			if (cFileUtil.Exists(szPath.Text()))
			{
				AssertFileMemory(szPath.Text(), asFiles[i].acData, (size)asFiles[i].iSize);
			}
			else
			{
				AssertLong(0, asFiles[i].iSize);
			}
			szPath.Kill();
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iReads > ENDING_ROUNDS);

	sThread.cDone.Kill();
	for (i = 0; i < ENDING_FILES; i++)
	{
		asFiles[i].cFile.Kill();
	}
	delete[] asFiles;
	cController.Kill();
	cFileUtil.RemoveDir(ENDING_DIRECTORY);
}
#endif // __LIBC65__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableFileController(void)
{
#ifndef __LIBC65__
	size	uiSteps;
#endif // __LIBC65__

	TypeConverterInit();
	DataMemoryInit();
	BeginTests();

	TestDurableFileControllerDirectoryCreation();
	TestDurableFileControllerRecovery();
	TestDurableFileControllerTwoInOneDirectory();
	TestDurableFileControllerCrash(0, false);
	TestDurableFileControllerCrash(1, false);
	TestDurableFileControllerCrash(2, false);
	TestDurableFileControllerCrash(3, false);
	TestDurableFileControllerCrash(4, false);
	TestDurableFileControllerCrash(5, false);
	TestDurableFileControllerCrash(6, false);
	TestDurableFileControllerCrash(7, false);
	TestDurableFileControllerCrash(8, false);
	TestDurableFileControllerCrash(9, false);
	TestDurableFileControllerCrash(3, true);
	TestDurableFileControllerCrash(7, true);
	TestDurableFileControllerIncompleteMark();
	TestDurableFileControllerNoSync();
	TestDurableFileControllerInit();
#ifndef __LIBC65__
	for (uiSteps = 0; uiSteps <= 10; uiSteps++)
	{
		TestDurableFileControllerReadEnding(uiSteps);
	}
	TestDurableFileControllerReadThread();
#endif // __LIBC65__

	TestStatistics();
	DataMemoryKill();
	TypeConverterKill();
}

