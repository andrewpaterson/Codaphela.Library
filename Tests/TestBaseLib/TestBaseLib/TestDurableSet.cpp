#include "BaseLib/DurableFile.h"
#include "BaseLib/DurableSet.h"
#include "BaseLib/DurableFileController.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TypeConverter.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableSetAdd(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cDurableFile1;
	CDurableFile			cDurableFile2;
	CDurableFile			cDurableFile3;
	CDurableFile			cDurableFile4;
	char					szDirectory[] = "Output" _FS_ "ODurable2";
	char					szRewrite[] = "Output" _FS_ "_Durable2";
	CDurableFile*			pcDurableFile;

	cFileUtil.MakeDirs(true, szDirectory, szRewrite, NULL);

	cController.Init(szDirectory, szRewrite);

	cDurableFile1.Init(&cController, "Output" _FS_ "Durable2" _FS_ "1.txt", "Output" _FS_ "_Durable2" _FS_ "_1.txt");
	cDurableFile2.Init(&cController, "Output" _FS_ "Durable2" _FS_ "2.txt", "Output" _FS_ "_Durable2" _FS_ "_2.txt");
	cDurableFile3.Init(&cController, "Output" _FS_ "Durable2" _FS_ "3.txt", "Output" _FS_ "_Durable2" _FS_ "_3.txt");
	cDurableFile4.Init(&cController, "Output" _FS_ "Durable2" _FS_ "4.txt", "Output" _FS_ "_Durable2" _FS_ "_4.txt");
	cController.Begin();

	cController.AddFile(&cDurableFile1);
	AssertSize(1, cController.NumFiles());
	pcDurableFile = cController.GetFile(0);
	AssertPointer(&cDurableFile1, pcDurableFile);

	cController.AddFile(&cDurableFile1);
	AssertSize(1, cController.NumFiles());
	pcDurableFile = cController.GetFile(0);
	AssertPointer(&cDurableFile1, pcDurableFile);

	cController.AddFile(&cDurableFile2);
	AssertSize(2, cController.NumFiles());
	cController.AddFile(&cDurableFile3);
	AssertSize(3, cController.NumFiles());
	cController.AddFile(&cDurableFile4);
	AssertSize(4, cController.NumFiles());

	cController.AddFile(&cDurableFile2);
	AssertSize(4, cController.NumFiles());
	cController.AddFile(&cDurableFile3);
	AssertSize(4, cController.NumFiles());
	cController.AddFile(&cDurableFile4);
	AssertSize(4, cController.NumFiles());

	cController.End();
	cDurableFile1.Kill();
	cDurableFile2.Kill();
	cDurableFile3.Kill();
	cDurableFile4.Kill();
	cController.Kill();

	cFileUtil.RemoveDirs(szDirectory, szRewrite, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The files of a controller without a backup folder have nothing to be compared with.
//
//////////////////////////////////////////////////////////////////////////
void TestDurableSetNotDurable(void)
{
	CFileUtil				cFileUtil;
	CDurableFileController	cController;
	CDurableFile			cDurableFile;
	char					szDirectory[] = "Output" _FS_ "DurableSetNotDurable";
	char					szData[] = "Data";

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.MakeDir(szDirectory));
	AssertTrue(cController.Init(szDirectory));
	cDurableFile.Init(&cController, "1.txt", NULL);
	AssertFalse(cDurableFile.IsDurable());

	AssertTrue(cController.Begin(&cDurableFile, NULL));
	AssertTrue(cDurableFile.Write(EFSO_SET, 0, szData, 4, 1) == 1);
	AssertTrue(cController.End());
	AssertFileString("Output" _FS_ "DurableSetNotDurable" _FS_ "1.txt", szData);
	AssertTrue(cController.Recover(&cDurableFile, NULL));

	cDurableFile.Kill();
	cController.Kill();
	AssertTrue(cFileUtil.RemoveDir(szDirectory));
}


//////////////////////////////////////////////////////////////////////////
//
// A set whose marks have no paths, as when there was no memory for them, neither
// begins nor recovers: a commit without its marks couldn't be put right.
//
//////////////////////////////////////////////////////////////////////////
void TestDurableSetNoMarks(void)
{
	CDurableSet	cSet;
	SLogConfig	sLogConfig;

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cSet.Init(NULL, NULL));
	AssertFalse(cSet.Begin());
	AssertFalse(cSet.HasBegun());
	AssertFalse(cSet.Recover());
	cSet.Kill();

	AssertFalse(cSet.Init("Output" _FS_ "Mark1.Write", ""));
	AssertFalse(cSet.Begin());
	AssertFalse(cSet.Recover());
	cSet.Kill();
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cSet.Init("Output" _FS_ "Mark1.Write", "Output" _FS_ "Mark2.Rewrite"));
	AssertTrue(cSet.Begin());
	cSet.Abort();
	AssertTrue(cSet.Recover());
	cSet.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDurableSet(void)
{
	TypeConverterInit();
	BeginTests();

	TestDurableSetAdd();
	TestDurableSetNotDurable();
	TestDurableSetNoMarks();

	TestStatistics();
	TypeConverterKill();
}

