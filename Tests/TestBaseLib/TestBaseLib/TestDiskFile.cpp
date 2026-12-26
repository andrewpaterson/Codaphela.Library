#ifdef LINUX_GNU
#include <unistd.h>
#include "BaseLib/NativeThread.h"
#endif // LINUX_GNU
#include "BaseLib/BufferedFile.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileCopier.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/LogFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MD5HashFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/TextFile.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileComplex(void)
{
	CFileUtil		cFileUtil;
	CDiskFile		cDiskFile;
	filePos			iResult;
	CFileBasic		cFile;

	char			szA[] = "AAAA";
	char			szB[] = "BBBB";
	char			szC[] = "CCDD";
	char			szE[] = "EEEE";
	char			szF[] = "FFFF";

	char			szDest[5];
	char			szAll[18];

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete("Output" _FS_ "Test1.txt");

	cDiskFile.Init("Output" _FS_ "Test1.txt");
	cFile.Init(&cDiskFile);
	cFile.Open(EFM_ReadWrite_Create);

	AssertTrue(cFile.Seek(4));
	iResult = cFile.Write(szB, 2, 2);
	AssertLong(2, iResult);
	AssertLong(8, cDiskFile.Tell());
	AssertLong(8, cDiskFile.Size());

	AssertTrue(cFile.Seek(10));
	iResult = cDiskFile.Write(szC, 2, 2);
	AssertLong(2, iResult);
	AssertLong(14, cDiskFile.Tell());
	AssertLong(14, cDiskFile.Size());

	memset(szDest, 0, 5);
	AssertTrue(cFile.Seek(8));
	iResult = cDiskFile.Read(szDest, 2, 2);
	AssertLong(2, iResult);
	AssertString("", szDest);
	AssertString("CC", &szDest[2]);
	AssertLong(12, cDiskFile.Tell());
	AssertLong(12, cDiskFile.Tell());
	AssertLong(14, cDiskFile.Size());

	AssertTrue(cFile.Seek(12));
	iResult = cDiskFile.Write(szE, 1, 4);
	AssertLong(4, iResult);
	AssertLong(16, cDiskFile.Tell());
	AssertLong(16, cDiskFile.Size());

	memset(szDest, 0, 5);
	AssertTrue(cFile.Seek(14));
	iResult = cDiskFile.Read(szDest, 2, 2);
	AssertLong(1, iResult);
	AssertString("EE", szDest);
	AssertLong(16, cDiskFile.Tell());
	AssertLong(16, cDiskFile.Tell());
	AssertLong(16, cDiskFile.Size());

	AssertTrue(cFile.Flush());
	AssertTrue(cFile.Close());
	cDiskFile.Kill();
	cFile.Kill();

	cDiskFile.Init("Output" _FS_ "Test1.txt");
	cFile.Init(&cDiskFile);
	cFile.Open(EFM_ReadWrite);

	AssertString("Output" _FS_ "Test1.txt", cDiskFile.GetFilename());
	AssertLong(0, cDiskFile.Tell());
	AssertLong(16, cDiskFile.Size());

	AssertLong(0, cDiskFile.Tell());
	AssertLong(16, cDiskFile.Size());
	AssertLong(0, cDiskFile.Tell());
	AssertLong(16, cDiskFile.Size());

	AssertTrue(cFile.Seek(0));
	iResult = cDiskFile.Write(szA, 2, 2);
	AssertLong(2, iResult);
	AssertLong(4, cDiskFile.Tell());
	AssertTrue(cFile.Seek(8));
	iResult = cDiskFile.Write(szC, 2, 1);

	memset(szAll, 0, 18);
	AssertTrue(cFile.Seek(0));
	iResult = cDiskFile.Read(szAll, 4, 4);
	AssertLong(4, iResult);
	AssertString("AAAABBBBCCCCEEEE", szAll);

	memset(szAll, 0, 18);
	AssertTrue(cFile.Seek(11));
	iResult = cDiskFile.Read(szAll, 3, 2);
	AssertLong(1, iResult);
	AssertString("CEEEE", szAll);

	memset(szAll, 0, 18);
	AssertTrue(cFile.Seek(16));
	iResult = cDiskFile.Write(szF, 1, 1);
	AssertTrue(cFile.Seek(11));
	iResult = cDiskFile.Read(szAll, 3, 2);
	AssertLong(2, iResult);
	AssertString("CEEEEF", szAll);

	AssertTrue(cFile.Flush());
	AssertTrue(cFile.Close());
	cDiskFile.Kill();
	cFile.Kill();

	AssertFileString("Output" _FS_ "Test1.txt", "AAAABBBBCCCCEEEEF");
		
	cFileUtil.Delete("Output" _FS_ "Test1.txt");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileTruncate(void)
{
	CDiskFile	cDiskFile;
	CFileUtil	cFileUtil;
	char		szHello[] = "Hello";
	bool		bResult;
	size		iResult;

	cFileUtil.TouchDir("Output");

	cFileUtil.Delete("Output" _FS_ "Test2.txt");

	cDiskFile.Init("Output" _FS_ "Test2.txt");
	bResult = cDiskFile.Open(EFM_Write_Create);
	AssertTrue(bResult);
	iResult = (int)cDiskFile.Write(szHello, strlen(szHello) + 1, 1);
	AssertLong(1, iResult);
	AssertTrue(cDiskFile.Truncate(4));
	AssertLong(4, cDiskFile.Size());
	AssertTrue(cDiskFile.Close());
	cDiskFile.Kill();
	AssertLong(4, cFileUtil.Size("Output" _FS_ "Test2.txt"));

	cFileUtil.Delete("Output" _FS_ "Test2.txt");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileWrite(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	CTextFile	cText;

	cFileUtil.TouchDir("Output");
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test3.txt"));

	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(2, cFile.Write("ab", 1, 2));
	AssertLong(2, cFile.Write("cd", 1, 2));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test3.txt"));
	AssertString("abcd", cText.mcText.Text());
	cText.Kill();

	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(9, cFile.Write("abcdefghi", 1, 9));
	AssertLong(5, cFile.Write("jklmn", 1, 5));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test3.txt"));
	AssertString("abcdefghijklmn", cText.mcText.Text());
	cText.Kill();

	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_ReadWrite));
	AssertTrue(cFile.Seek(4));
	AssertLong(1, cFile.Write("xyz", 3, 1));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test3.txt"));
	AssertString("abcdxyzhijklmn", cText.mcText.Text());
	cText.Kill();

	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_ReadWrite));
	AssertTrue(cFile.Seek(0, EFSO_END));
	AssertLong(1, cFile.Write("opqrst", 6, 1));
	AssertTrue(cFile.Seek(0));
	AssertLong(1, cFile.Write("123456", 6, 1));
	AssertLong(1, cFile.Write("78", 2, 1));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test3.txt"));
	AssertString("12345678ijklmnopqrst", cText.mcText.Text());
	cText.Kill();

	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(2, cFile.Write("ab", 1, 2));
	AssertLong(4, cFile.Write("cdef", 1, 4));
	AssertLong(2, cFile.Write("gh", 1, 2));
	AssertLong(20, cFile.GetFileLength());
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test3.txt"));
	AssertString("abcdefghijklmnopqrst", cText.mcText.Text());
	cText.Kill();

	//Replacing empties it first.
	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertLong(0, cFile.GetFileLength());
	AssertLong(2, cFile.Write("xy", 1, 2));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test3.txt"));
	AssertString("xy", cText.mcText.Text());
	cText.Kill();

	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test3.txt"));

	//Or makes it.
	cFile.Init(DiskFile("Output" _FS_ "Test3.txt"));
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertLong(1, cFile.Write("z", 1, 1));
	AssertTrue(cFile.Close());
	cFile.Kill();
	AssertLong(1, cFileUtil.Size("Output" _FS_ "Test3.txt"));

	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test3.txt"));
}


//////////////////////////////////////////////////////////////////////////
//
// A whole file written from memory and read back; with no name it isn't
// written (and makes no file to free).
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileNaiveWrite(void)
{
	CNaiveFile	cWrite;
	CNaiveFile	cRead;
	CFileUtil	cFileUtil;
	char		szData[] = "Naive";

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete("Output" _FS_ "Naive.txt");

	cWrite.Init(szData, 5);
	AssertFalse(cWrite.Write(NULL));
	AssertTrue(cWrite.Write("Output" _FS_ "Naive.txt"));
	cWrite.Kill();

	cRead.Init();
	AssertTrue(cRead.Read("Output" _FS_ "Naive.txt"));
	AssertLong(5, cRead.Size());
	AssertInt(0, cRead.Compare(szData, 5));
	cRead.Kill();

	cFileUtil.Delete("Output" _FS_ "Naive.txt");
}


//////////////////////////////////////////////////////////////////////////
//
// A position past 4GB, which Windows' 32 bit calls lost the top of.  Nothing
// is written there: the file stays two bytes long.
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileSeekFar(void)
{
	CFileUtil	cFileUtil;
	CDiskFile	cDiskFile;
	char		c;

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete("Output" _FS_ "Far.txt");
	cDiskFile.Init("Output" _FS_ "Far.txt");
	AssertTrue(cDiskFile.Open(EFM_ReadWrite_Create));
	AssertLong(2, cDiskFile.Write("AB", 1, 2));

#if defined(__LIBC65__) && defined(__HCP65_THREADS__)
	//A program the HCP65's kernal runs (TESTBASE.EXE): its files are an SD card's, a FAT file ends at 4GB and the
	//kernal's positions are 32 bits.  A position past 4GB is refused and the file stays where it was.
	AssertFalse(cDiskFile.Seek(0x140000000LL, EFSO_SET));
	AssertLong(2, cDiskFile.Tell());
	AssertTrue(cDiskFile.Seek(0xC0000000LL, EFSO_SET));
	AssertTrue(cDiskFile.Seek(0x3FFFFFFCLL, EFSO_CURRENT));
	AssertLong(0xFFFFFFFCLL, cDiskFile.Tell());
	AssertFalse(cDiskFile.Seek(4, EFSO_CURRENT));
	AssertFalse(cDiskFile.Seek(0x100000000LL, EFSO_END));
	AssertFalse(cDiskFile.Seek(0, (EFileSeekOrigin)99));
	AssertLong(0xFFFFFFFCLL, cDiskFile.Tell());
	AssertLong(2, cDiskFile.Size());
#else
	AssertTrue(cDiskFile.Seek(0x140000000LL, EFSO_SET));
	AssertLong(0x140000000LL, cDiskFile.Tell());
	AssertTrue(cDiskFile.Seek(-4, EFSO_CURRENT));
	AssertLong(0x13FFFFFFCLL, cDiskFile.Tell());
	AssertFalse(cDiskFile.Seek(0, (EFileSeekOrigin)99));
	AssertLong(0x13FFFFFFCLL, cDiskFile.Tell());
	AssertLong(2, cDiskFile.Size());
#endif

	AssertTrue(cDiskFile.Seek(-1, EFSO_END));
	c = '\0';
	AssertLong(1, cDiskFile.Read(&c, 1, 1));
	AssertChar('B', c);

	AssertTrue(cDiskFile.Close());
	cDiskFile.Kill();
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Far.txt"));
}


//////////////////////////////////////////////////////////////////////////
//
// Compare is 0 for the same bytes, none among them, and otherwise has memcmp's sign; the shorter comes first.
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileNaiveCompare(void)
{
	CNaiveFile	cFile;
	CFileUtil	cFileUtil;
	char		szData[] = "Naive";

	cFileUtil.TouchDir("Output" _FS_ "Naive", false);

	cFile.Init(szData, 5);
	AssertInt(0, cFile.Compare(szData, 5));
	AssertTrue(cFile.Compare(szData, 4) > 0);
	AssertTrue(cFile.Compare(szData, 6) < 0);
	AssertTrue(cFile.Compare((void*)"Naivf", 5) < 0);
	AssertTrue(cFile.Compare((void*)"Naiva", 5) > 0);
	AssertTrue(cFile.Compare(NULL, 5) != 0);
	AssertTrue(cFile.Compare(NULL, 0) > 0);
	AssertTrue(cFile.Write("Output" _FS_ "Naive" _FS_ "Five.txt"));
	cFile.Kill();

	cFile.Init();
	AssertInt(0, cFile.Compare(NULL, 0));
	AssertInt(0, cFile.Compare(szData, 0));
	AssertTrue(cFile.Compare(szData, 5) < 0);
	cFile.Kill();

	cFileUtil.Touch("Output" _FS_ "Naive" _FS_ "Empty.txt");
	AssertInt(0, CompareFileToMemory("Output" _FS_ "Naive" _FS_ "Empty.txt", szData, 0));
	AssertInt(0, CompareFileToMemory("Output" _FS_ "Naive" _FS_ "Empty.txt", NULL, 0));
	AssertTrue(CompareFileToMemory("Output" _FS_ "Naive" _FS_ "Empty.txt", szData, 5) != 0);
	AssertInt(0, CompareFileToMemory("Output" _FS_ "Naive" _FS_ "Five.txt", szData, 5));

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Naive"));
}


//////////////////////////////////////////////////////////////////////////
//
// A file read again, or after Set, frees the bytes held before (an address sanitiser build says if it doesn't).
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileNaiveReadAgain(void)
{
	CNaiveFile	cFile;
	CFileUtil	cFileUtil;
	char		szData[] = "Naive";
	int			i;

	cFileUtil.TouchDir("Output" _FS_ "Naive", false);
	cFile.Init(szData, 5);
	AssertTrue(cFile.Write("Output" _FS_ "Naive" _FS_ "Five.txt"));
	for (i = 0; i < 2; i++)
	{
		AssertTrue(cFile.Read("Output" _FS_ "Naive" _FS_ "Five.txt"));
		AssertInt(0, cFile.Compare(szData, 5));
	}
	cFile.Kill();
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "Naive"));
}


#ifdef LINUX_GNU
#define DISK_FILE_TEST_PIPE_BYTES	200000		//More than a pipe holds.


//////////////////////////////////////////////////////////////////////////
//
// A thread's: DISK_FILE_TEST_PIPE_BYTES bytes written to a pipe, which is then closed.
//
//////////////////////////////////////////////////////////////////////////
static void WriteTestDiskFilePipe(void* pvPipe)
{
	uint8	auiData[1000];
	int		iPipe;
	lsize	uiDone;
	int		i;

	iPipe = *(int*)pvPipe;
	for (uiDone = 0; uiDone < DISK_FILE_TEST_PIPE_BYTES; uiDone += sizeof(auiData))
	{
		for (i = 0; i < (int)sizeof(auiData); i++)
		{
			auiData[i] = (uint8)((uiDone + i) % 251);
		}
		if (write(iPipe, auiData, sizeof(auiData)) != (ssize_t)sizeof(auiData))
		{
			break;
		}
	}
	close(iPipe);
}
#endif // LINUX_GNU


//////////////////////////////////////////////////////////////////////////
//
// A read goes on until it has every byte asked for, though the operating system gives them a part at a time, as a
// pipe does.
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileReadInParts(void)
{
#ifdef LINUX_GNU
	CDiskFile		cFile;
	CNativeThread	cThread;
	CChars			szName;
	uint8*			puiRead;
	int				aiPipe[2];
	lsize			uiWrong;
	lsize			i;

	AssertInt(0, pipe(aiPipe));
	szName.Init("/proc/self/fd/");
	szName.Append(aiPipe[0]);
	cFile.Init(szName.Text());
	AssertTrue(cFile.Open(EFM_Read));
	cThread.Init();
	AssertTrue(cThread.Start(WriteTestDiskFilePipe, &aiPipe[1]));

	puiRead = (uint8*)malloc(DISK_FILE_TEST_PIPE_BYTES);
	memset(puiRead, 0xEE, DISK_FILE_TEST_PIPE_BYTES);
	AssertLSize(1, cFile.Read(puiRead, DISK_FILE_TEST_PIPE_BYTES, 1));
	uiWrong = 0;
	for (i = 0; i < DISK_FILE_TEST_PIPE_BYTES; i++)
	{
		if (puiRead[i] != (uint8)(i % 251))
		{
			uiWrong++;
		}
	}
	AssertLSize(0, uiWrong);
	while (cFile.Read(puiRead, 1, DISK_FILE_TEST_PIPE_BYTES) != 0)
	{
	}
	free(puiRead);

	cThread.Join();
	cThread.Kill();
	AssertTrue(cFile.Close());
	cFile.Kill();
	szName.Kill();
	close(aiPipe[0]);
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileNone(void)
{
	CFileBasic	cFile;
	CFileCopier	cCopier;
	bool		bReplaced;

	//What DiskFile gives when there is no memory for the file.
	cFile.Init(NULL);
	AssertFalse(cFile.Open(EFM_Read));
	AssertFalse(cFile.Open(EFM_Write_Create));
	AssertFalse(cFile.IsOpen());
	AssertFalse(cFile.Delete());
	AssertNull(cFile.GetFilename());
	cFile.Kill();

	//One over it is none either.
	AssertNull(BufferedFile(NULL));
	AssertNull(MD5HashFile(NULL));
	AssertNull(LogFile(NULL));

	//The other file of a copy is freed.
	bReplaced = true;
	AssertFalse(cCopier.Copy(NULL, MemoryFile(), &bReplaced));
	AssertFalse(bReplaced);
	AssertFalse(cCopier.Copy(MemoryFile(), NULL, &bReplaced));
	AssertFalse(bReplaced);
}


//////////////////////////////////////////////////////////////////////////
//
// InitRead reads as Init and Read do, and a file that isn't there leaves
// nothing to kill.
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFileNaiveInitRead(void)
{
	CNaiveFile	cFile;
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;
	char		szData[] = "Naive";

	cFileUtil.TouchDir("Output" _FS_ "InitRead", false);
	cFile.Init(szData, 5);
	AssertTrue(cFile.Write("Output" _FS_ "InitRead" _FS_ "Five.txt"));
	cFile.Kill();

	AssertTrue(cFile.InitRead("Output" _FS_ "InitRead" _FS_ "Five.txt"));
	AssertInt(0, cFile.Compare(szData, 5));
	cFile.Kill();

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cFile.InitRead("Output" _FS_ "InitRead" _FS_ "None.txt"));
	gcLogger.SetConfig(&sLogConfig);
	AssertNull(cFile.Get());
	AssertLong(0, cFile.Size());

	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "InitRead"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiskFile(void)
{
	BeginTests();

	TestDiskFileWrite();
	TestDiskFileComplex();
	TestDiskFileTruncate();
	TestDiskFileNaiveWrite();
	TestDiskFileSeekFar();
	TestDiskFileNaiveCompare();
	TestDiskFileNaiveReadAgain();
	TestDiskFileNaiveInitRead();
	TestDiskFileReadInParts();
	TestFileNone();

	TestStatistics();
}

