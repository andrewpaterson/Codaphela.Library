#include "BaseLib/DiskFile.h"
#include "BaseLib/BufferedFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileRead(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	CTextFile	cText;
	char		sz[20];
	char		c;
	int			iCount;
	int			i;
	char		szExpected[20];

	cFileUtil.TouchDir("Output");
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));

	cText.Init();
	cText.mcText.Append("abcdefghijk");
	cText.Write("Output" _FS_ "Test.txt");
	cText.Kill();

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 3));

	cFile.Open(EFM_Read);

	for (c = 'a'; c <= 'k'; c++)
	{
		memset(sz, 0, 20);
		iCount = (int)cFile.Read(sz, 1, 1);
		AssertChar(c, sz[0]);
		AssertChar(0, sz[1]);
		AssertInt(1, iCount);
	}

	cFile.Seek(0);

	szExpected[2] = 0;
	for (i = 0; i < 5; i++)
	{
		memset(sz, 0, 20);
		iCount = (int)cFile.Read(sz, 1, 2);
		szExpected[0] = 'a' + (char)i * 2;
		szExpected[1] = 'b' + (char)i * 2;
		AssertString(szExpected, sz);
		AssertInt(2, iCount);
	}
	memset(sz, 0, 20);
	iCount = (int)cFile.Read(sz, 1, 2);
	AssertString("k", sz);
	AssertInt(1, iCount);

	cFile.Seek(0);

	szExpected[3] = 0;
	for (i = 0; i < 3; i++)
	{
		memset(sz, 0, 20);
		iCount = (int)cFile.Read(sz, 1, 3);
		szExpected[0] = 'a' + (char)i * 3;
		szExpected[1] = 'b' + (char)i * 3;
		szExpected[2] = 'c' + (char)i * 3;
		AssertString(szExpected, sz);
		AssertInt(3, iCount);
	}
	memset(sz, 0, 20);
	iCount = (int)cFile.Read(sz, 1, 3);
	AssertString("jk", sz);
	AssertInt(2, iCount);

	cFile.Close();
	cFile.Kill();

	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileWrite(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	CTextFile	cText;

	cFileUtil.TouchDir("Output");
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 3));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(2, cFile.Write("ab", 1, 2));
	AssertLong(2, cFile.Write("cd", 1, 2));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test.txt"));
	AssertString("abcd", cText.mcText.Text());
	cText.Kill();

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 5));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(9, cFile.Write("abcdefghi", 1, 9));
	AssertLong(5, cFile.Write("jklmn", 1, 5));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test.txt"));
	AssertString("abcdefghijklmn", cText.mcText.Text());
	cText.Kill();

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 5));
	AssertTrue(cFile.Open(EFM_ReadWrite));
	AssertTrue(cFile.Seek(4));
	AssertLong(1, cFile.Write("xyz", 3, 1));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test.txt"));
	AssertString("abcdxyzhijklmn", cText.mcText.Text());
	cText.Kill();

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 8));
	AssertTrue(cFile.Open(EFM_ReadWrite));
	AssertTrue(cFile.Seek(0, EFSO_END));
	AssertLong(1, cFile.Write("opqrst", 6, 1));
	AssertTrue(cFile.Seek(0));
	AssertLong(1, cFile.Write("123456", 6, 1));
	AssertLong(1, cFile.Write("78", 2, 1));
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test.txt"));
	AssertString("12345678ijklmnopqrst", cText.mcText.Text());
	cText.Kill();

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 3));
	AssertTrue(cFile.Open(EFM_Write_Create));
	AssertLong(2, cFile.Write("ab", 1, 2));
	AssertLong(4, cFile.Write("cdef", 1, 4));
	AssertLong(2, cFile.Write("gh", 1, 2));
	AssertLong(20, cFile.GetFileLength());
	AssertTrue(cFile.Close());
	cFile.Kill();

	cText.Init();
	AssertTrue(cText.Read("Output" _FS_ "Test.txt"));
	AssertString("abcdefghijklmnopqrst", cText.mcText.Text());
	cText.Kill();

	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileReadWrite(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	CTextFile	cText;
	char		sz[20];

	cFileUtil.TouchDir("Output");
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));

	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 3));
	cFile.Open(EFM_ReadWrite_Create);
	cFile.Write("abcdefghijklmn", 1, 14);
	cFile.Write("op", 1, 2);
	cFile.Seek(3);
	memset(sz, 0, 20);
	cFile.Read(sz, 2, 1);
	AssertString("de", sz);
	cFile.Read(sz, 2, 1);
	AssertString("fg", sz);
	cFile.Write("12", 2, 1);
	cFile.Read(sz, 2, 1);
	AssertString("jk", sz);
	cFile.Write("34", 2, 1);
	cFile.Read(sz, 2, 1);
	AssertString("no", sz);
	cFile.Seek(2);
	cFile.Write("XY", 2, 1);
	cFile.Read(sz, 1, 3);
	AssertString("efg", sz);
	cFile.Close();
	cFile.Kill();

	cText.Init();
	cText.Read("Output" _FS_ "Test.txt");
	AssertString("abXYefg12jk34nop", cText.mcText.Text());
	cText.Kill();

	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));
}


//////////////////////////////////////////////////////////////////////////
//
// The size follows writes of any length and a Truncate.
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileSize(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete("Output" _FS_ "Test.txt");
	cFile.Init(BufferedFile(DiskFile("Output" _FS_ "Test.txt"), 4));
	cFile.Open(EFM_ReadWrite_Create);
	AssertLong(0, cFile.Size());
	cFile.Write("abcdefghijklmn", 1, 14);
	AssertLong(14, cFile.Size());
	cFile.Write("op", 1, 2);
	AssertLong(16, cFile.Size());
	cFile.Seek(2);
	cFile.Write("CDEFGH", 1, 6);
	AssertLong(16, cFile.Size());
	AssertTrue(cFile.Truncate(5));
	AssertLong(5, cFile.Size());
	cFile.Seek(5);
	cFile.Write("xy", 1, 2);
	AssertLong(7, cFile.Size());
	cFile.Close();
	cFile.Kill();
	AssertLong(7, cFileUtil.Size("Output" _FS_ "Test.txt"));
	AssertTrue(cFileUtil.Delete("Output" _FS_ "Test.txt"));
}


//////////////////////////////////////////////////////////////////////////
//
// A write too large for the buffer goes where the reads had got to, and nothing
// read ahead is left after a Truncate.
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFilePosition(void)
{
	CFileBasic	cFile;
	char		sz[20];

	cFile.Init(BufferedFile(MemoryFile(), 4));
	cFile.Open(EFM_ReadWrite_Create);
	cFile.Write("abcdefghijkl", 1, 12);
	cFile.Seek(0);
	memset(sz, 0, 20);
	AssertLSize(2, cFile.Read(sz, 1, 2));
	AssertString("ab", sz);
	AssertLSize(5, cFile.Write("CDEFG", 1, 5));
	AssertLong(7, cFile.GetFilePos());
	AssertLSize(3, cFile.Read(sz, 1, 3));
	AssertString("hij", sz);
	AssertLSize(1, cFile.Write("K", 1, 1));
	AssertLSize(5, cFile.Write("LMNOP", 1, 5));
	AssertLong(16, cFile.GetFilePos());
	AssertLong(16, cFile.Size());

	cFile.Seek(0);
	AssertLSize(2, cFile.Read(sz, 1, 2));
	AssertTrue(cFile.Truncate(2));
	AssertLSize(0, cFile.Read(sz, 1, 2));
	AssertLSize(1, cFile.Write("c", 1, 1));
	cFile.Seek(0);
	memset(sz, 0, 20);
	AssertLSize(3, cFile.Read(sz, 1, 3));
	AssertString("abc", sz);
	cFile.Close();
	cFile.Kill();
}


//A file in memory whose writes can be told to fail.
class CTestBufferedMemory : public CMemoryFile
{
public:
	bool	mbFailWrites;

	void Init(void)
	{
		CMemoryFile::Init();
		mbBasicFileMustFree = false;
		mbFailWrites = false;
	}

	lsize Write(const void* pvBuffer, lsize iSize, lsize iCount) override
	{
		if (mbFailWrites)
		{
			return 0;
		}
		return CMemoryFile::Write(pvBuffer, iSize, iCount);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A seek from the current position is from where the caller is, not from the
// end of what was read ahead.
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileSeekFromCurrent(void)
{
	char			ac[100];
	int				i;
	CMemoryFile		cMemory;
	CBufferedFile	cFile;
	char			c;

	for (i = 0; i < 100; i++)
	{
		ac[i] = (char)i;
	}
	cMemory.Init(ac, 100);
	cMemory.mbBasicFileMustFree = false;
	cFile.Init(&cMemory, 32);
	AssertTrue(cFile.Open(EFM_Read));

	AssertLSize(1, cFile.Read(&c, 1, 1));
	AssertTrue(cFile.Seek(5, EFSO_CURRENT));
	AssertLong(6, cFile.Tell());
	AssertLSize(1, cFile.Read(&c, 1, 1));
	AssertInt(6, c);
	AssertTrue(cFile.Seek(-3, EFSO_CURRENT));
	AssertLong(4, cFile.Tell());
	AssertLSize(1, cFile.Read(&c, 1, 1));
	AssertInt(4, c);
	AssertTrue(cFile.Seek(-1, EFSO_END));
	AssertLSize(1, cFile.Read(&c, 1, 1));
	AssertInt(99, c);

	AssertTrue(cFile.Close());
	cFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A read larger than the buffer that ends part of the way through an element
// leaves the position after the bytes it read.
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFilePartOfAnElement(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	char		szName[] = "Output" _FS_ "PartOfAnElement.bin";
	char		sz[20];

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete(szName);
	cFile.Init(BufferedFile(DiskFile(szName), 4));
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertLSize(1, cFile.Write("0123456789", 10, 1));

	AssertTrue(cFile.Seek(0));
	AssertLSize(1, cFile.Read(sz, 8, 2));
	AssertTrue(memcmp(sz, "0123456789", 10) == 0);
	AssertLong(10, cFile.GetFilePos());
	AssertTrue(cFile.Seek(8));
	AssertLSize(2, cFile.Read(sz, 1, 2));
	AssertTrue(memcmp(sz, "89", 2) == 0);

	AssertTrue(cFile.Close());
	cFile.Kill();
	cFileUtil.Delete(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Bytes that cannot be written stay in the buffer until they can, and each
// call that tries to write them says so.
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileWriteFails(void)
{
	CTestBufferedMemory	cMemory;
	CBufferedFile		cFile;
	char				c;

	cMemory.Init();
	cFile.Init(&cMemory, 4);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertLSize(3, cFile.Write("abc", 1, 3));

	cMemory.mbFailWrites = true;
	AssertFalse(cFile.Flush());
	AssertFalse(cFile.Seek(0, EFSO_SET));
	AssertFalse(cFile.Truncate(1));
	AssertLSize(0, cFile.Read(&c, 1, 1));
	AssertLSize(0, cFile.Write("de", 1, 2));
	AssertLSize(0, cFile.Write("defghi", 1, 6));
	AssertLong(3, cFile.Tell());
	AssertLong(3, cFile.Size());

	cMemory.mbFailWrites = false;
	AssertLSize(2, cFile.Write("de", 1, 2));
	AssertLSize(6, cFile.Write("fghijk", 1, 6));
	AssertTrue(cFile.Flush());
	AssertLSize(11, cMemory.GetBufferSize());
	AssertMemory("abcdefghijk", cMemory.GetBufferPointer(), 11);

	AssertLSize(1, cFile.Write("l", 1, 1));
	cMemory.mbFailWrites = true;
	AssertFalse(cFile.Close());
	AssertFalse(cMemory.IsOpen());
	cFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Writing no bytes leaves nothing to write, which isn't a failure, and an element of no bytes is never read.
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFileNoBytes(void)
{
	CDiskFile		cDisk;
	CBufferedFile	cFile;
	CFileUtil		cFileUtil;
	char			ac[4];
	int				i;

	cFileUtil.TouchDir("Output" _FS_ "BufferedFile", false);
	cDisk.Init("Output" _FS_ "BufferedFile" _FS_ "NoBytes.txt");
	cFile.Init(&cDisk, 8);
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertLSize(0, cFile.Write(ac, 4, 0));
	AssertTrue(cFile.Flush());
	AssertLSize(0, cFile.Write(ac, 4, 0));
	AssertTrue(cFile.Seek(0, EFSO_SET));
	AssertLSize(0, cFile.Write(ac, 4, 0));
	AssertTrue(cFile.Truncate(0));
	AssertLSize(3, cFile.Write("abc", 1, 3));
	AssertLSize(0, cFile.Write(ac, 4, 0));
	AssertTrue(cFile.Flush());
	AssertTrue(cFile.Seek(0, EFSO_SET));

	//With something read ahead, and with nothing.
	AssertLSize(1, cFile.Read(ac, 1, 1));
	AssertChar('a', ac[0]);
	for (i = 0; i < 2; i++)
	{
		AssertLSize(0, cFile.Read(ac, 0, 3));
		AssertLong(1, cFile.Tell());
		AssertTrue(cFile.Seek(1, EFSO_SET));
	}
	AssertLSize(2, cFile.Read(ac, 1, 2));
	AssertMemory("bc", ac, 2);
	AssertTrue(cFile.Close());
	cFile.Kill();
	cDisk.Kill();
	AssertTrue(cFileUtil.RemoveDir("Output" _FS_ "BufferedFile"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBufferedFile(void)
{
	BeginTests();

	TestBufferedFileRead();
	TestBufferedFileWrite();
	TestBufferedFileReadWrite();
	TestBufferedFileSize();
	TestBufferedFilePosition();
	TestBufferedFileSeekFromCurrent();
	TestBufferedFilePartOfAnElement();
	TestBufferedFileWriteFails();
	TestBufferedFileNoBytes();

	TestStatistics();
}

