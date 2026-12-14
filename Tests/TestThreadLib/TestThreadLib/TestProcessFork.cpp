#include "BaseLib/NativeThread.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "ThreadLib/ProcessFork.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProcessForkFile(char* szFileName)
{
	CFileUtil		cFileUtil;
	int				i;
	bool			bFileExists;
	CTextFile		cTextFile;

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete(szFileName);
	AssertFalse(cFileUtil.Exists(szFileName));

	ForkProcess("--test-client-process", szFileName, false);

	bFileExists = false;
	for (i = 0; i < 50; i++)
	{
		ThreadSleep(16);
		bFileExists = cFileUtil.Exists(szFileName);
		if (bFileExists)
		{
			break;
		}
	}
	Pass();

	AssertTrue(bFileExists);

	AssertTrue(cTextFile.Init()->Read(szFileName));
	AssertString("Hello World\n", cTextFile.Text());
	cTextFile.Kill();
	Pass();

	cFileUtil.Delete(szFileName);

}


//////////////////////////////////////////////////////////////////////////
//
// What can't be opened isn't: no file, or a program that isn't there.
// The IDE's checks open a file with a stand-in program (editor.py's
// SYSTEM_OPEN), which this test can't without a window of its own.
//
//////////////////////////////////////////////////////////////////////////
void TestProcessForkOpenFile(void)
{
	AssertFalse(OpenFileWithSystemProgram(NULL));
	AssertFalse(OpenFileWithSystemProgram(NULL, "Output" _FS_ "Open.cmd"));
	AssertFalse(OpenFileWithSystemProgram("Output" _FS_ "Missing.txt", "Output" _FS_ "No Such Program.exe"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestProcessFork(void)
{
	BeginTests();

	TestProcessForkFile("Output" _FS_ "test-client-process.txt");

	//Each ForkProcess parameter is one argument even with spaces in it.
	TestProcessForkFile("Output" _FS_ "test client process.txt");
	TestProcessForkOpenFile();

	TestStatistics();
}

