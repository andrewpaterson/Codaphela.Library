#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "TestLib/Assert.h"


#define TEXT_FILE_TEST_DIR	"Output" _FS_ "TextFile"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextFileWriteAndRead(void)
{
	CFileUtil	cFileUtil;
	CTextFile	cTextFile;

	cFileUtil.RemoveDir(TEXT_FILE_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(TEXT_FILE_TEST_DIR, false));

	cTextFile.Init("Written text");
	AssertTrue(cTextFile.Write(TEXT_FILE_TEST_DIR _FS_ "File.txt"));
	AssertFalse(cTextFile.Write(NULL));
	cTextFile.Kill();

	cTextFile.Init();
	AssertTrue(cTextFile.Read(TEXT_FILE_TEST_DIR _FS_ "File.txt"));
	AssertString("Written text", cTextFile.Text());
	cTextFile.Kill();

	AssertTrue(cFileUtil.RemoveDir(TEXT_FILE_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextFileWriteShorter(void)
{
	CFileUtil	cFileUtil;
	CTextFile	cTextFile;

	cFileUtil.RemoveDir(TEXT_FILE_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(TEXT_FILE_TEST_DIR, false));

	cTextFile.Init("A much longer text than the next one");
	AssertTrue(cTextFile.Write(TEXT_FILE_TEST_DIR _FS_ "File.txt"));
	cTextFile.Kill();

	//Writing shorter text over an existing file must not leave the end of the old text.
	cTextFile.Init("Short");
	AssertTrue(cTextFile.Write(TEXT_FILE_TEST_DIR _FS_ "File.txt"));
	cTextFile.Kill();
	AssertLong(5, cFileUtil.Size(TEXT_FILE_TEST_DIR _FS_ "File.txt"));

	cTextFile.Init();
	AssertTrue(cTextFile.Read(TEXT_FILE_TEST_DIR _FS_ "File.txt"));
	AssertString("Short", cTextFile.Text());
	cTextFile.Kill();

	AssertTrue(cFileUtil.RemoveDir(TEXT_FILE_TEST_DIR));
}


//A file in memory whose reads give nothing.
class CTestTextFileUnreadable : public CMemoryFile
{
public:
	lsize	Read(void* pvBuffer, lsize iSize, lsize iCount) override
	{
		return 0;
	}
};


//A file in memory that says it has more bytes than there can be.
class CTestTextFileHuge : public CMemoryFile
{
public:
	filePos	Size(void) override
	{
		return -1;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A file that opens but can't be read fails the read, and leaves no text;
// an empty file reads.
//
//////////////////////////////////////////////////////////////////////////
void TestTextFileReadFails(void)
{
	CTestTextFileUnreadable	cFile;
	CTestTextFileHuge		cHuge;
	CTextFile				cText;
	char					szData[] = "Never read";

	cFile.Init(szData, 10);
	cText.Init();
	AssertFalse(cText.Read(&cFile));
	AssertInt(0, (int)cText.Length());
	cText.Kill();
	cFile.Kill();

	//No file, and one that says it is bigger than any text.
	cText.Init();
	AssertFalse(cText.Read((CAbstractFile*)NULL));
	cText.Kill();
	cHuge.Init(szData, 10);
	cText.Init();
	AssertFalse(cText.Read(&cHuge));
	AssertInt(0, (int)cText.Length());
	cText.Kill();
	cHuge.Kill();

	cFile.Init(szData, 0);
	cText.Init();
	AssertTrue(cText.Read(&cFile));
	AssertInt(0, (int)cText.Length());
	cText.Kill();
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextFile(void)
{
	TypeConverterInit();
	MemoryInit();
	BeginTests();

	TestTextFileWriteAndRead();
	TestTextFileWriteShorter();
	TestTextFileReadFails();

	TestStatistics();
	MemoryKill();
	TypeConverterKill();
}

