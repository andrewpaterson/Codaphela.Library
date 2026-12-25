#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/MemCompare.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileSimple(void)
{
	CMemoryFile		cMemoryFile;
	char			szHello[] = "Hello";
	char			szWorld[] = " World";
	bool			bResult;
	size			uiResult;
	char			szResult[100];

	cMemoryFile.Init(szHello, strlen(szHello) + 1);
	bResult = cMemoryFile.Open(EFM_Read);
	AssertTrue(bResult);

	uiResult = (int)cMemoryFile.Read(szResult, strlen(szHello) + 1, 1);
	AssertSize(1, uiResult);
	AssertString(szHello, szResult);
	cMemoryFile.Seek(0, EFSO_SET);
	uiResult = cMemoryFile.Read(szResult, 1, strlen(szHello) + 1);
	AssertSize(strlen(szHello) + 1, uiResult);
	AssertString(szHello, szResult);

	bResult = cMemoryFile.Close();
	AssertTrue(bResult);
	cMemoryFile.Kill();

	cMemoryFile.Init(szHello, strlen(szHello));
	bResult = cMemoryFile.Open(EFM_ReadWrite);
	AssertTrue(bResult);
	cMemoryFile.Seek(0, EFSO_END);
	uiResult = cMemoryFile.Write(szWorld, strlen(szWorld) + 1, 1);
	AssertSize(1, uiResult);
	AssertString("Hello World", (char*)cMemoryFile.GetBufferPointer());

	bResult = cMemoryFile.Close();
	AssertTrue(bResult);
	cMemoryFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileWriteSeekRewrite(void)
{
	CMemoryFile		cMemoryFile;
	char			szHello[] = "Hello";
	char			szWorld[] = " World";
	char			szBlurgle[] = " Blurgl";
	bool			bResult;
	size			uiResult;
	char			szResult[100];
	filePos			iFilePos;

	cMemoryFile.Init();
	bResult = cMemoryFile.Open(EFM_ReadWrite);
	AssertTrue(bResult);

	uiResult = cMemoryFile.Write(szHello, 1, strlen(szHello));
	AssertSize(5, uiResult);
	uiResult = cMemoryFile.Write(szWorld, 1, strlen(szWorld) + 1);
	AssertSize(7, uiResult);

	bResult = cMemoryFile.Seek(0, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(12, uiResult);
	AssertString(szResult, "Hello World");
	
	bResult = cMemoryFile.Seek(5, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Write("@", 1, 1);
	AssertSize(1, uiResult);
	bResult = cMemoryFile.Seek(0, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(12, uiResult);
	AssertString("Hello@World", szResult);

	bResult = cMemoryFile.Seek(5, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Write(" Blurgl", 1, strlen(szBlurgle) + 1);
	AssertSize(8, uiResult);
	bResult = cMemoryFile.Seek(0, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(13, uiResult);
	AssertString(szResult, "Hello Blurgl");

	bResult = cMemoryFile.Close();
	AssertTrue(bResult);

	bResult = cMemoryFile.Open(EFM_ReadWrite);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(13, uiResult);
	AssertString(szResult, "Hello Blurgl");

	uiResult = cMemoryFile.Write(szWorld, 1, strlen(szWorld) + 1);
	AssertSize(7, uiResult);
	bResult = cMemoryFile.Seek(12, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Write("@", 1, 1);
	AssertSize(1, uiResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(7, uiResult);
	AssertString(szResult, " World");

	bResult = cMemoryFile.Seek(0, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(20, uiResult);
	AssertString(szResult, "Hello Blurgl@ World");

	iFilePos = cMemoryFile.Size();
	AssertLong(20LL, iFilePos);

	bResult = cMemoryFile.Seek(19, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Write("!", 1, 1);
	AssertSize(1, uiResult);
	uiResult = cMemoryFile.Write("", 1, 1);
	AssertSize(1, uiResult);
	bResult = cMemoryFile.Seek(0, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(21, uiResult);
	AssertString(szResult, "Hello Blurgl@ World!");
	iFilePos = cMemoryFile.Tell();
	AssertLong(21LL, iFilePos);

	iFilePos = cMemoryFile.Size();
	AssertLong(21LL, iFilePos);

	bResult = cMemoryFile.Seek(-12, EFSO_END);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Write("", 1, 1);
	AssertSize(1, uiResult);
	bResult = cMemoryFile.Seek(0, EFSO_SET);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(21, uiResult);
	AssertString(szResult, "Hello Blu");

	bResult = cMemoryFile.Truncate(10);
	AssertTrue(bResult);
	iFilePos = cMemoryFile.Size();
	AssertLong(10LL, iFilePos);

	bResult = cMemoryFile.Seek(-12, EFSO_END);
	AssertTrue(bResult);
	uiResult = cMemoryFile.Read(szResult, 1, 100);
	AssertSize(10, uiResult);
	AssertString(szResult, "Hello Blu");

	bResult = cMemoryFile.Close();
	AssertTrue(bResult);
	cMemoryFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Opened to replace, a memory file starts empty: what it was made with and
// what was written before go.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileReplace(void)
{
	CMemoryFile	cMemoryFile;
	char		szHello[] = "Hello";

	cMemoryFile.Init(szHello, strlen(szHello));
	AssertTrue(cMemoryFile.Open(EFM_Write_Replace));
	AssertLong(0, cMemoryFile.Size());
	AssertSize(1, cMemoryFile.Write("ab", 2, 1));
	AssertTrue(cMemoryFile.Close());
	AssertSize(2, cMemoryFile.GetBufferSize());

	AssertTrue(cMemoryFile.Open(EFM_Write_Replace));
	AssertLong(0, cMemoryFile.Size());
	AssertSize(1, cMemoryFile.Write("c", 1, 1));
	AssertTrue(cMemoryFile.Close());
	AssertSize(1, cMemoryFile.GetBufferSize());
	AssertMemory("c", cMemoryFile.GetBufferPointer(), 1);
	cMemoryFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The position is at the new end, so what is written next follows it and there is nothing to read.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileTruncate(void)
{
	CMemoryFile		cFile;
	char			sz[20];

	cFile.Init();
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertLSize(8, cFile.Write("abcdefgh", 1, 8));
	AssertTrue(cFile.Truncate(4));
	AssertLong(4, cFile.Tell());
	AssertLong(4, cFile.Size());
	AssertLSize(0, cFile.Read(sz, 1, 8));
	AssertLSize(2, cFile.Write("XY", 1, 2));
	AssertLong(6, cFile.Size());
	cFile.Seek(0, EFSO_SET);
	AssertLSize(6, cFile.Read(sz, 1, 6));
	AssertMemory("abcdXY", sz, 6);

	AssertTrue(cFile.Truncate(0));
	AssertLong(0, cFile.Tell());
	AssertTrue(cFile.Truncate(3));
	AssertLong(3, cFile.Size());
	cFile.Seek(0, EFSO_SET);
	AssertLSize(3, cFile.Read(sz, 1, 3));
	AssertMemory("\0\0\0", sz, 3);

	AssertTrue(cFile.Close());
	cFile.Kill();

	//Smaller with the position left past the end.
	memcpy(sz, "abcdefgh", 8);
	cFile.Init(sz, 8);
	AssertTrue(cFile.Open(EFM_Read));
	cFile.Seek(8, EFSO_SET);
	cFile.SetBufferSize(2);
	AssertLSize(0, cFile.Read(&sz[10], 1, 3));
	AssertLong(2, cFile.Tell());
	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No bytes are written and read by either kind of file, and by a text file with nothing in it.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileNoBytes(void)
{
	CFileBasic		cFile;
	CTextFile		cTextFile;
	CNaiveFile		cNaiveFile;
	CFileUtil		cFileUtil;
	char			c;
	int				i;

	cFileUtil.MakeDir("Output");
	for (i = 0; i < 2; i++)
	{
		if (i == 0)
		{
			cFile.Init(MemoryFile());
		}
		else
		{
			cFile.Init(DiskFile("Output" _FS_ "NoBytes.bin"));
		}
		AssertTrue(cFile.Open(EFM_ReadWrite_Create));
		AssertTrue(cFile.WriteData(NULL, 0));
		AssertTrue(cFile.ReadData(&c, 0));
		AssertTrue(cFile.Close());
		cFile.Kill();
	}

	cTextFile.Init();
	AssertTrue(cTextFile.Write("Output" _FS_ "NoBytes.txt"));
	cTextFile.Kill();
	cNaiveFile.Init();
	AssertTrue(cNaiveFile.Write("Output" _FS_ "NoBytes.txt"));
	cNaiveFile.Kill();
	cFileUtil.Delete("Output" _FS_ "NoBytes.txt");
	cFileUtil.Delete("Output" _FS_ "NoBytes.bin");
}


//////////////////////////////////////////////////////////////////////////
//
// The shorter name is made as long as the other, so what follows them lines up.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileCompareNames(void)
{
	CChars	sz1;
	CChars	sz2;
	char	szFirst[] = "abc";
	char	szSecond[] = "abd";

	sz1.Init();
	sz2.Init();
	AssertFalse(MemCompare("Short", "MuchLonger", &sz1, &sz2, szFirst, szSecond, 3, 3));
	AssertTrue(sz1.StartsWith("Short      0x"));
	AssertTrue(sz2.StartsWith("MuchLonger 0x"));
	sz1.Kill();
	sz2.Kill();

	sz1.Init();
	sz2.Init();
	AssertFalse(MemCompare("MuchLonger", "Short", &sz1, &sz2, szFirst, szSecond, 3, 3));
	AssertTrue(sz1.StartsWith("MuchLonger 0x"));
	AssertTrue(sz2.StartsWith("Short      0x"));
	sz1.Kill();
	sz2.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file opened to read the caller's block and then to write writes in memory of
// its own.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileReadThenWrite(void)
{
	char		ac[8];
	char		sz[8];
	CMemoryFile	cFile;

	memcpy(ac, "ABCDEFGH", 8);
	cFile.Init(ac, 8);
	AssertTrue(cFile.Open(EFM_Read));
	AssertLSize(2, cFile.Read(sz, 1, 2));
	AssertTrue(cFile.Close());

	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertLong(8, cFile.Size());
	AssertLSize(3, cFile.Write("xyz", 1, 3));
	AssertTrue(cFile.Seek(0, EFSO_END));
	AssertLSize(3, cFile.Write("IJK", 1, 3));
	AssertTrue(cFile.Close());
	AssertTrue(memcmp(ac, "ABCDEFGH", 8) == 0);
	AssertLSize(11, cFile.GetBufferSize());
	AssertMemory("xyzDEFGHIJK", cFile.GetBufferPointer(), 11);
	cFile.Kill();

	cFile.Init(ac, 8);
	AssertTrue(cFile.Open(EFM_Read));
	AssertTrue(cFile.Close());
	AssertTrue(cFile.Open(EFM_Write_Replace));
	AssertLong(0, cFile.Size());
	AssertLSize(3, cFile.Write("xyz", 1, 3));
	AssertTrue(cFile.Close());
	AssertTrue(memcmp(ac, "ABCDEFGH", 8) == 0);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file that is closed neither reads nor writes; its bytes stay.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileClosed(void)
{
	CMemoryFile	cFile;
	char		c;

	cFile.Init();
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertLSize(3, cFile.Write("abc", 1, 3));
	AssertTrue(cFile.Close());
	AssertFalse(cFile.Close());
	c = 'x';
	AssertTrue(cFile.Seek(0, EFSO_SET));
	AssertLSize(0, cFile.Read(&c, 1, 1));
	AssertChar('x', c);
	AssertLSize(0, cFile.Write("z", 1, 1));
	AssertLSize(3, cFile.GetBufferSize());
	AssertMemory("abc", cFile.GetBufferPointer(), 3);

	AssertTrue(cFile.Open(EFM_Read));
	AssertLSize(1, cFile.Read(&c, 1, 1));
	AssertChar('a', c);
	AssertTrue(cFile.Close());
	AssertLSize(0, cFile.Read(&c, 1, 1));
	AssertTrue(cFile.Open(EFM_Read));
	AssertLSize(1, cFile.Read(&c, 1, 1));
	AssertTrue(cFile.Close());
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file made over a block is empty once it is deleted, and can then be written.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileDelete(void)
{
	CMemoryFile	cFile;
	char		ac[] = "ABCDEFGH";
	int			i;

	for (i = 0; i < 2; i++)
	{
		cFile.Init(ac, 8);
		if (i == 1)
		{
			AssertTrue(cFile.Open(EFM_Read));
			AssertFalse(cFile.Delete());
			AssertTrue(cFile.Close());
		}
		AssertTrue(cFile.Delete());
		AssertLong(0, cFile.Size());
		AssertTrue(cFile.Open(EFM_Read));
		AssertLong(0, cFile.Size());
		AssertTrue(cFile.Close());

		AssertTrue(cFile.Open(EFM_ReadWrite_Create));
		AssertLong(0, cFile.Size());
		AssertLSize(9, cFile.Write("123456789", 1, 9));
		AssertTrue(cFile.Close());
		AssertLSize(9, cFile.GetBufferSize());
		AssertMemory("123456789", cFile.GetBufferPointer(), 9);
		AssertString("ABCDEFGH", ac);
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first 16 differences are written, and how many more there are if there are any.
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFileCompareCounts(void)
{
	CChars	sz1;
	CChars	sz2;
	char	acFirst[18];
	char	acSecond[18];
	lsize	uiLength;

	memset(acFirst, 'a', 18);
	memset(acSecond, 'b', 18);
	for (uiLength = 15; uiLength <= 18; uiLength++)
	{
		sz1.Init();
		sz2.Init();
		AssertFalse(MemCompare("A", "B", &sz1, &sz2, acFirst, acSecond, uiLength, uiLength));
		AssertSize((uiLength > 16) ? 16 : (size)uiLength, sz1.Occurrences('['));
		AssertBool(uiLength > 16, sz1.Contains("more differences"));
		AssertBool(uiLength > 16, sz2.Contains("more differences"));
		if (uiLength == 18)
		{
			AssertTrue(sz1.EndsWith(" ... 2 more differences"));
			AssertTrue(sz2.EndsWith(" ... 2 more differences"));
		}
		sz1.Kill();
		sz2.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemoryFile(void)
{
	BeginTests();

	TestMemoryFileSimple();
	TestMemoryFileWriteSeekRewrite();
	TestMemoryFileReplace();
	TestMemoryFileReadThenWrite();
	TestMemoryFileTruncate();
	TestMemoryFileNoBytes();
	TestMemoryFileCompareNames();
	TestMemoryFileClosed();
	TestMemoryFileDelete();
	TestMemoryFileCompareCounts();

	TestStatistics();
}

