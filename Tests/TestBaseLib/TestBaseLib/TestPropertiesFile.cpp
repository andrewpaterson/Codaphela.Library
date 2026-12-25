#include "BaseLib/FileUtil.h"
#include "BaseLib/MapHelper.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/PropertiesFile.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPropertiesFileWrite(void)
{
	CPropertiesFile		cFile;
	CFileUtil			cFileUtil;
	CTextFile			cText;
	char*				szText;

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete("Output/Properties.txt");

	cFile.Init("Output/Properties.txt");
	cFile.Set("BELL", "Phone");
	cFile.Set("Studio", "IO");
	cFile.Set("Yogurt", "");
	cFile.Set("Calypso", "");
	cFile.Write();
	cFile.Kill();

	cText.Init();
	cText.Read(DiskFile("Output/Properties.txt"));
	szText = cText.Text();
	AssertString("BELL = Phone\nCalypso\nStudio = IO\nYogurt\n", szText);
	cText.Kill();

	cFile.Init("Output/Properties.txt");
	cFile.Read();
	AssertString("Phone", cFile.Get("BELL"));
	AssertString("IO", cFile.Get("Studio"));
	AssertString("", cFile.Get("Yogurt"));
	AssertString("", cFile.Get("Calypso"));
	AssertNull(cFile.Get("Camps"));

	cFile.Kill();

	cFileUtil.Delete("Output/Properties.txt");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPropertiesFileRead(void)
{
	CPropertiesFile		cFile;
	CFileUtil			cFileUtil;
	CTextFile			cText;

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete("Output/Properties.txt");

	cText.Init("\nAge = Chaos\n  Nothing\nToday=Yodel\n\n");
	cText.Write("Output/Properties.txt");
	cText.Kill();

	cFile.Init("Output/Properties.txt");
	cFile.Read();
	AssertSize(3, cFile.NumProperties());
	AssertString("Chaos", cFile.Get("Age"));
	AssertString("Yodel", cFile.Get("Today"));
	AssertString("", cFile.Get("Nothing"));
	AssertNull(cFile.Get(""));
	AssertNull(cFile.Get("Calypso"));

	cFile.Kill();

	cFileUtil.Delete("Output/Properties.txt");
}


//////////////////////////////////////////////////////////////////////////
//
// A property's name can be as long as a map's key can (it was read into 1024
// characters on the stack, whatever its length).
//
//////////////////////////////////////////////////////////////////////////
void TestPropertiesFileLongName(void)
{
	CPropertiesFile		cFile;
	CFileUtil			cFileUtil;
	CTextFile			cText;
	CChars				szName;

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete("Output/Properties.txt");

	szName.Init('N', MAX_KEY_SIZE - 1);  //The key has its zero too.
	cText.Init("Before=1\n  ");
	cText.mcText.Append(&szName);
	cText.mcText.Append(" = Long\nAfter=2\n\n");
	cText.Write("Output/Properties.txt");
	cText.Kill();

	cFile.Init("Output/Properties.txt");
	AssertTrue(cFile.Read());
	AssertSize(3, cFile.NumProperties());
	AssertString("1", cFile.Get("Before"));
	AssertString("Long", cFile.Get(szName.Text()));
	AssertString("2", cFile.Get("After"));
	cFile.Kill();
	szName.Kill();

	cFileUtil.Delete("Output/Properties.txt");
}


//////////////////////////////////////////////////////////////////////////
//
// What szText, written as a file, reads as: its properties as Print has them.
//
//////////////////////////////////////////////////////////////////////////
void AssertPropertiesRead(const char* szText, const char* szExpected)
{
	CPropertiesFile		cFile;
	CFileUtil			cFileUtil;
	CTextFile			cText;
	CChars				sz;

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete("Output/Properties.txt");
	cText.Init(szText);
	cText.Write("Output/Properties.txt");
	cText.Kill();

	cFile.Init("Output/Properties.txt");
	AssertTrue(cFile.Read());
	sz.Init();
	cFile.Print(&sz);
	AssertString(szExpected, sz.Text());
	sz.Kill();
	cFile.Kill();

	cFileUtil.Delete("Output/Properties.txt");
}


//////////////////////////////////////////////////////////////////////////
//
// A file a person wrote: a last line with no newline, comments, and lines that
// aren't a property (Read never returned for these).
//
//////////////////////////////////////////////////////////////////////////
void TestPropertiesFileLines(void)
{
	AssertPropertiesRead("A = 1\nB = 2", "A = 1\nB = 2\n");
	AssertPropertiesRead("A = 1\nB", "A = 1\nB\n");
	AssertPropertiesRead("A = 1\nB =", "A = 1\nB\n");
	AssertPropertiesRead("# A comment\nA = 1\n// Another\nB = 2\n", "A = 1\nB = 2\n");
	AssertPropertiesRead("1 = 2\nA.b = 3\nC = 4\n-\n", "C = 4\n");
	AssertPropertiesRead("= Nameless\nA = 1 # 2\n", "A = 1 # 2\n");
	AssertPropertiesRead("A =\nB = 2\n", "A\nB = 2\n");
	AssertPropertiesRead("A = http://x\r\n\r\n  \t\r\nB=2\r\n", "A = http://x\nB = 2\n");
}


//////////////////////////////////////////////////////////////////////////
//
// A file of more than 64KB is read to its end.
//
//////////////////////////////////////////////////////////////////////////
void TestPropertiesFileLong(void)
{
	CPropertiesFile	cFile;
	CFileUtil		cFileUtil;
	CTextFile		cText;
	size			i;

	cFileUtil.MakeDir("Output");
	cFileUtil.Delete("Output/LongProperties.txt");
	cText.Init();
	for (i = 0; i < 700; i++)
	{
		cText.mcText.Append("# A comment that is one hundred characters long, so that seven hundred of them are longer than 64KB...\n");
	}
	cText.mcText.Append("Last = 1\n");
	cText.Write("Output/LongProperties.txt");
	cText.Kill();

	cFile.Init("Output/LongProperties.txt");
	AssertTrue(cFile.Read());
	AssertString("1", cFile.Get("Last"));
	cFile.Kill();
	cFileUtil.Delete("Output/LongProperties.txt");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPropertiesFile(void)
{
	BeginTests();
		
	TestPropertiesFileRead();
	TestPropertiesFileWrite();
	TestPropertiesFileLongName();
	TestPropertiesFileLines();
	TestPropertiesFileLong();

	TestStatistics();
}

