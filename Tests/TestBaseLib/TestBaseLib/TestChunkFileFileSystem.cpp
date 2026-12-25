#include "BaseLib/FileUtil.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/ChunkFileFileSystem.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/PointerFunctions.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemWriting(void)
{
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cChunkFileFileSystem;
	CDiskFile*				pcDiskFile;
	CChunkFile				cTestFile;
	lsize					iIndex;
	CChars					szText;
	CFileUtil				cFileUtil;

	cFileUtil.RemoveDir("Output" _FS_ "ChunkFileFileSystem");
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "ChunkFileFileSystem"));

	pcDiskFile = DiskFile("Output" _FS_ "ChunkFileFileSystem" _FS_ "FrenchToast.DRG");
	cChunkFile.Init(pcDiskFile);
	cChunkFileFileSystem.Init(&cChunkFile);

	AssertTrue(cChunkFileFileSystem.WriteOpen());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("new/age/violet/Tempest"));
	AssertTrue(cChunkFileFileSystem.WriteString("No man, Mr. President, thinks more highly than I do of the patriotism"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("new/age/shrinking/daisy/Sunlight"));
	AssertTrue(cChunkFileFileSystem.WriteString("The question before the House is one of awful moment to this country."));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("new/age/shrinking/daisy/Pusher"));
	AssertTrue(cChunkFileFileSystem.WriteString("We are apt to shut our eyes against a painful truth"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("new/age/violet/Forensics"));
	AssertTrue(cChunkFileFileSystem.WriteString("Shall we try argument?"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("Unknown"));
	AssertTrue(cChunkFileFileSystem.WriteString("Sir, we have been trying that for the last ten years."));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("last/time/in/Paris"));
	AssertTrue(cChunkFileFileSystem.WriteString("There is no longer any room for hope."));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("last/time/in/world/on/See"));
	AssertTrue(cChunkFileFileSystem.WriteString("But when shall we be stronger?"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("last/Schism"));
	AssertTrue(cChunkFileFileSystem.WriteString("Finally! Something with Doom!"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("last/Tragic"));
	AssertTrue(cChunkFileFileSystem.WriteString("If you give me a one word text back, I'm gonna give you the same"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("Final"));
	AssertTrue(cChunkFileFileSystem.WriteString("Countdown"));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteChunkBegin("new/really/Final"));
	AssertTrue(cChunkFileFileSystem.WriteString("Seriously, how is it not possible to find text on the internet."));
	AssertTrue(cChunkFileFileSystem.WriteChunkEnd());

	AssertTrue(cChunkFileFileSystem.WriteClose());
	cChunkFileFileSystem.Kill();
	cChunkFile.Kill();

	//What's expected:
	//
	// 1:   new/age/violet/Tempest
	// 1:   new/age/shrinking/daisy/Sunlight
	// 1:   new/age/shrinking/daisy/Pusher
	// 1:   new/age/violet/Forensics
	// 2:   Unknown
	// 3:   last/time/in/world/on/See
	// 3:   last/Schism
	// 3:   last/Tragic
	// 4:   Final
	// 5:   new/really/Final

	pcDiskFile = DiskFile("Output" _FS_ "ChunkFileFileSystem" _FS_ "FrenchToast.DRG");
	cTestFile.Init(pcDiskFile);
	AssertTrue(cTestFile.ReadOpen());

	AssertLSize(5, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("new");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(1, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("age");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(3, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("violet");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(1, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("Tempest");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("No man, Mr. President, thinks more highly than I do of the patriotism", szText.Text());
	szText.Kill();

	AssertTrue(cTestFile.ReadChunkEnd(2));

	iIndex = cTestFile.FindFirstChunkWithName("shrinking");
	AssertLSize(1, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(1, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("daisy");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(2, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("Sunlight");
	AssertLSize(0, iIndex);
	cTestFile.ReadChunkBegin(iIndex);
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("The question before the House is one of awful moment to this country.", szText.Text());
	szText.Kill();
	AssertTrue(cTestFile.ReadChunkEnd());

	iIndex = cTestFile.FindFirstChunkWithName("Pusher");
	AssertLSize(1, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("We are apt to shut our eyes against a painful truth", szText.Text());
	szText.Kill();
	AssertTrue(cTestFile.ReadChunkEnd(3));

	iIndex = cTestFile.FindFirstChunkWithName("violet");
	AssertLSize(0, iIndex);
	iIndex = cTestFile.FindNextChunkWithName();
	AssertLSize(2, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(1, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("Forensics");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("Shall we try argument?", szText.Text());
	szText.Kill();
	AssertTrue(cTestFile.ReadChunkEnd(4));

	iIndex = cTestFile.FindFirstChunkWithName("Unknown");
	AssertLSize(1, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("Sir, we have been trying that for the last ten years.", szText.Text());
	szText.Kill();
	AssertTrue(cTestFile.ReadChunkEnd());
	AssertLSize(5, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("Final");
	AssertLSize(3, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("Countdown", szText.Text());
	szText.Kill();
	AssertTrue(cTestFile.ReadChunkEnd());
	AssertLSize(5, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("new");
	AssertLSize(0, iIndex);
	iIndex = cTestFile.FindNextChunkWithName();
	AssertLSize(4, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(1, cTestFile.GetNumChunks());

	iIndex = cTestFile.FindFirstChunkWithName("really");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(1, cTestFile.GetNumChunks());
	
	iIndex = cTestFile.FindFirstChunkWithName("Final");
	AssertLSize(0, iIndex);
	AssertTrue(cTestFile.ReadChunkBegin(iIndex));
	AssertLSize(0, cTestFile.GetNumChunks());
	AssertTrue(szText.ReadChars(&cTestFile));
	AssertString("Seriously, how is it not possible to find text on the internet.", szText.Text());
	szText.Kill();
	AssertTrue(cTestFile.ReadChunkEnd(3));
	AssertLSize(5, cTestFile.GetNumChunks());

	cTestFile.ReadClose();
	cTestFile.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "ChunkFileFileSystem");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemReading(void)
{
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cChunkFileFileSystem;
	CDiskFile*				pcDiskFile;
	CChars					szText;

	pcDiskFile = DiskFile("Input" _FS_ "FrenchToast.DRG");
	cChunkFile.Init(pcDiskFile);
	cChunkFileFileSystem.Init(&cChunkFile);

	AssertTrue(cChunkFileFileSystem.ReadOpen());

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/violet/Tempest"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("No man, Mr. President, thinks more highly than I do of the patriotism", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("new/age/Duke"));

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/shrinking/daisy/Sunlight"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("The question before the House is one of awful moment to this country.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("new/age/Duke"));

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/shrinking/daisy/Pusher"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("We are apt to shut our eyes against a painful truth", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/violet/Forensics"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Shall we try argument?", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Unknown"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Sir, we have been trying that for the last ten years.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/time/in/Paris"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("There is no longer any room for hope.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/time/in/world/on/See"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("But when shall we be stronger?", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/Schism"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Finally! Something with Doom!", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/Tragic"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("If you give me a one word text back, I'm gonna give you the same", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Final"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Countdown", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/really/Final"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Seriously, how is it not possible to find text on the internet.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertFalse(cChunkFileFileSystem.ReadChunkBegin(""));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("CCC//XX/xx"));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin(NULL));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("/"));

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/shrinking/daisy/Sunlight"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("The question before the House is one of awful moment to this country.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/violet/Tempest"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("No man, Mr. President, thinks more highly than I do of the patriotism", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/shrinking/daisy/Pusher"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("We are apt to shut our eyes against a painful truth", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/Schism"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Finally! Something with Doom!", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/age/violet/Forensics"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Shall we try argument?", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/Tragic"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("If you give me a one word text back, I'm gonna give you the same", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("new/really/Final"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Seriously, how is it not possible to find text on the internet.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Final"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Countdown", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/time/in/world/on/See"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("But when shall we be stronger?", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("last/time/in/Paris"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("There is no longer any room for hope.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Unknown"));
	AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
	AssertString("Sir, we have been trying that for the last ten years.", szText.Text());
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	szText.Kill();

	cChunkFileFileSystem.ReadClose();
	cChunkFileFileSystem.Kill();
	cChunkFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemNameIteration(void)
{
	CChunkFile					cChunkFile;
	CChunkFileFileSystem		cChunkFileFileSystem;
	CDiskFile*					pcDiskFile;
	SChunkFilenameIterator		sIter;
	char*						szName;

	pcDiskFile = DiskFile("Input" _FS_ "FrenchToast.DRG");
	cChunkFile.Init(pcDiskFile);
	cChunkFileFileSystem.Init(&cChunkFile);

	cChunkFileFileSystem.ReadOpen();


	szName = cChunkFileFileSystem.StartNameIteration(&sIter);
	AssertString("new/age/violet/Tempest", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("new/age/shrinking/daisy/Sunlight", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("new/age/shrinking/daisy/Pusher", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("new/age/violet/Forensics", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("Unknown", szName);
	
	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("last/time/in/Paris", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("last/time/in/world/on/See", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("last/Schism", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("last/Tragic", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("Final", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertString("new/really/Final", szName);

	szName = cChunkFileFileSystem.IterateName(&sIter);
	AssertNull(szName);

	cChunkFileFileSystem.StopIteration(&sIter);

	cChunkFileFileSystem.ReadClose();
	cChunkFileFileSystem.Kill();
	cChunkFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemWriteText(CChunkFileFileSystem* pcFileSystem, const char* szName, const char* szText)
{
	AssertTrue(pcFileSystem->WriteChunkBegin(szName));
	AssertTrue(pcFileSystem->WriteString(szText));
	AssertTrue(pcFileSystem->WriteChunkEnd());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemAssertText(CChunkFileFileSystem* pcFileSystem, const char* szName, const char* szExpected)
{
	CChars	szText;

	AssertTrue(pcFileSystem->ReadChunkBegin(szName));
	AssertTrue(szText.ReadChars(pcFileSystem));
	AssertString(szExpected, szText.Text());
	szText.Kill();
	AssertTrue(pcFileSystem->ReadChunkEnd());
}


//////////////////////////////////////////////////////////////////////////
//
// Reading leaves the chunks containing the one read open, so reading many
// from one container reads its index once.  A container written twice
// ("Box") has two chunks with its name: what isn't in the open one is
// looked for in the other.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemReadingKeepsContainersOpen(void)
{
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cChunkFileFileSystem;
	SChunkFilenameIterator	sIter;
	CChars					szName;
	CChars					szText;
	char*					szIterated;
	size					i;
	size					uiNumNames;
	size					uiIndicesRead;
	size					uiWrong;
	CFileUtil				cFileUtil;

	cFileUtil.RemoveDir("Output" _FS_ "ChunkFileFileSystem");
	AssertTrue(cFileUtil.TouchDir("Output" _FS_ "ChunkFileFileSystem"));

	cChunkFile.Init(DiskFile("Output" _FS_ "ChunkFileFileSystem" _FS_ "Boxes.DRG"));
	cChunkFileFileSystem.Init(&cChunkFile);
	AssertTrue(cChunkFileFileSystem.WriteOpen());
	for (i = 0; i < 200; i++)
	{
		szName.Init("Box/Leaf ");
		szName.Append((int)i);
		szText.Init("Text ");
		szText.Append((int)i);
		TestChunkFileFileSystemWriteText(&cChunkFileFileSystem, szName.Text(), szText.Text());
		szText.Kill();
		szName.Kill();
	}
	TestChunkFileFileSystemWriteText(&cChunkFileFileSystem, "Other/Deep/Thing", "Thing");
	TestChunkFileFileSystemWriteText(&cChunkFileFileSystem, "Box/Late", "Late");
	TestChunkFileFileSystemWriteText(&cChunkFileFileSystem, "Top", "Top");
	AssertTrue(cChunkFileFileSystem.WriteClose());
	cChunkFileFileSystem.Kill();
	cChunkFile.Kill();

	cChunkFile.Init(DiskFile("Output" _FS_ "ChunkFileFileSystem" _FS_ "Boxes.DRG"));
	cChunkFileFileSystem.Init(&cChunkFile);
	AssertTrue(cChunkFileFileSystem.ReadOpen());
	AssertFalse(cChunkFileFileSystem.ReadChunkEnd());

	uiIndicesRead = cChunkFile.NumIndicesRead();
	uiWrong = 0;
	for (i = 0; i < 200; i++)
	{
		szName.Init("Box/Leaf ");
		szName.Append((int)i);
		AssertTrue(cChunkFileFileSystem.ReadChunkBegin(szName.Text()));
		AssertTrue(szText.ReadChars(&cChunkFileFileSystem));
		if (!szText.EndsWith(szName.Text() + 9) || !szText.StartsWith("Text "))
		{
			uiWrong++;
		}
		szText.Kill();
		AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
		szName.Kill();
	}
	AssertSize(0, uiWrong);
	AssertSize(uiIndicesRead + 1, cChunkFile.NumIndicesRead());
	AssertFalse(cChunkFileFileSystem.ReadChunkEnd());

	//Not in the open "Box": found in the other.
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Late", "Late");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Leaf 7", "Text 7");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Late", "Late");

	//Other depths, and back.
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Top", "Top");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Other/Deep/Thing", "Thing");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Leaf 199", "Text 199");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Other/Deep/Thing", "Thing");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Top", "Top");

	//Missing, then there.
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("Box/Leaf 200"));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("Other/Thing"));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("Other/Deep/Thing/More"));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin("Nothing"));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin(""));
	AssertFalse(cChunkFileFileSystem.ReadChunkBegin(NULL));
	AssertFalse(cChunkFileFileSystem.ReadChunkEnd());
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Leaf 3", "Text 3");

	//Containers ("Other/Deep") can be read as chunks too.
	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Other/Deep"));
	AssertTrue(cChunkFileFileSystem.ReadChunkEnd());
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Other/Deep/Thing", "Thing");

	//Iterating names starts from the top, whatever was open.
	AssertTrue(cChunkFileFileSystem.ReadChunkBegin("Box/Leaf 4"));
	uiNumNames = 0;
	szIterated = cChunkFileFileSystem.StartNameIteration(&sIter);
	while (szIterated)
	{
		uiNumNames++;
		szIterated = cChunkFileFileSystem.IterateName(&sIter);
	}
	cChunkFileFileSystem.StopIteration(&sIter);
	AssertSize(203, uiNumNames);
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Late", "Late");
	TestChunkFileFileSystemAssertText(&cChunkFileFileSystem, "Box/Leaf 0", "Text 0");

	AssertTrue(cChunkFileFileSystem.ReadClose());
	cChunkFileFileSystem.Kill();
	cChunkFile.Kill();

	cFileUtil.RemoveDir("Output" _FS_ "ChunkFileFileSystem");
}


//////////////////////////////////////////////////////////////////////////
//
// Containers whose names differ in case are two, written and read.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemContainersCase(void)
{
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;

	cChunkFile.Init(MemoryFile());
	cFileSystem.Init(&cChunkFile);
	AssertTrue(cFileSystem.WriteOpen());
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/One", "1");
	TestChunkFileFileSystemWriteText(&cFileSystem, "box/Two", "2");
	AssertTrue(cFileSystem.WriteClose());

	AssertTrue(cFileSystem.ReadOpen());
	TestChunkFileFileSystemAssertText(&cFileSystem, "Box/One", "1");
	TestChunkFileFileSystemAssertText(&cFileSystem, "box/Two", "2");
	AssertTrue(cFileSystem.ReadClose());
	cFileSystem.Kill();
	cChunkFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk whose header is damaged isn't begun: the next with its name is, if there is one.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemDamaged(void)
{
	CMemoryFile				cMemory;
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;
	CChunkHeader*			psHeader;

	cMemory.Init();
	cChunkFile.Init(&cMemory);
	cFileSystem.Init(&cChunkFile);
	AssertTrue(cFileSystem.WriteOpen());
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/One", "1");
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/One", "2");
	AssertTrue(cFileSystem.WriteClose());

	AssertTrue(cFileSystem.ReadOpen());
	TestChunkFileFileSystemAssertText(&cFileSystem, "Box/One", "1");
	AssertTrue(cFileSystem.ReadChunkBegin("Box/One"));
	psHeader = (CChunkHeader*)RemapSinglePointer(cMemory.GetBufferPointer(), (lsize)cChunkFile.ChunkStart() - sizeof(CChunkHeader));
	AssertTrue(cFileSystem.ReadChunkEnd());
	psHeader->muiMagic = 0;
	TestChunkFileFileSystemAssertText(&cFileSystem, "Box/One", "2");

	AssertTrue(cFileSystem.ReadChunkBegin("Box/One"));
	psHeader = (CChunkHeader*)RemapSinglePointer(cMemory.GetBufferPointer(), (lsize)cChunkFile.ChunkStart() - sizeof(CChunkHeader));
	AssertTrue(cFileSystem.ReadChunkEnd());
	psHeader->muiMagic = 0;
	AssertFalse(cFileSystem.ReadChunkBegin("Box/One"));
	AssertSize(1, cChunkFile.StackDepth());
	AssertTrue(cFileSystem.ReadClose());
	cFileSystem.Kill();
	cChunkFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file written a second time through the same file system has its containers begun again.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemWriteAgain(void)
{
	CMemoryFile				cMemory;
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;

	cMemory.Init();
	cChunkFile.Init(&cMemory);
	cFileSystem.Init(&cChunkFile);
	AssertTrue(cFileSystem.WriteOpen());
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/One", "1");
	AssertTrue(cFileSystem.WriteClose());

	AssertTrue(cFileSystem.WriteOpen(7));
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/Two", "2");
	AssertTrue(cFileSystem.WriteClose());

	AssertTrue(cFileSystem.ReadOpen());
	TestChunkFileFileSystemAssertText(&cFileSystem, "Box/Two", "2");
	AssertFalse(cFileSystem.ReadChunkBegin("Box/One"));
	AssertTrue(cFileSystem.ReadClose());
	cFileSystem.Kill();
	cChunkFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk file with no chunks has no names.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemNoChunks(void)
{
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;
	SChunkFilenameIterator	sIter;

	cChunkFile.Init(MemoryFile());
	cFileSystem.Init(&cChunkFile);
	AssertTrue(cFileSystem.WriteOpen());
	AssertTrue(cFileSystem.WriteClose());

	AssertTrue(cFileSystem.ReadOpen());
	AssertNull(cFileSystem.StartNameIteration(&sIter));
	AssertNull(cFileSystem.IterateName(&sIter));
	AssertTrue(cFileSystem.StopIteration(&sIter));
	AssertFalse(cFileSystem.ReadChunkBegin("One"));
	AssertTrue(cFileSystem.ReadClose());
	cFileSystem.Kill();
	cChunkFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A chunk with no name isn't begun, and the file goes on as if it hadn't been asked for.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemNoName(void)
{
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;
	SLogConfig				sLogConfig;

	cChunkFile.Init(MemoryFile());
	cFileSystem.Init(&cChunkFile);
	AssertTrue(cFileSystem.WriteOpen());
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/One", "1");
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cFileSystem.WriteChunkBegin(""));
	AssertFalse(cFileSystem.WriteChunkBegin(NULL));
	gcLogger.SetConfig(&sLogConfig);
	TestChunkFileFileSystemWriteText(&cFileSystem, "Box/Two", "2");
	AssertTrue(cFileSystem.WriteClose());

	AssertTrue(cFileSystem.ReadOpen());
	TestChunkFileFileSystemAssertText(&cFileSystem, "Box/One", "1");
	TestChunkFileFileSystemAssertText(&cFileSystem, "Box/Two", "2");
	AssertTrue(cFileSystem.ReadClose());
	cFileSystem.Kill();
	cChunkFile.Kill();
}


//A file in memory whose writes can be told to fail.
class CTestChunkFileMemory : public CMemoryFile
{
public:
	bool	mbFailWrites;

	lsize Write(const void* pvBuffer, lsize iSize, lsize iCount) override
	{
		return mbFailWrites ? 0 : CMemoryFile::Write(pvBuffer, iSize, iCount);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// WriteChunkEnd says when the chunk couldn't be finished.
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystemWriteFails(void)
{
	CTestChunkFileMemory	cMemory;
	CChunkFile				cChunkFile;
	CChunkFileFileSystem	cFileSystem;
	SLogConfig				sLogConfig;

	cMemory.Init();
	cMemory.mbFailWrites = false;
	cChunkFile.Init(&cMemory);
	cFileSystem.Init(&cChunkFile);
	AssertTrue(cFileSystem.WriteOpen());
	AssertTrue(cFileSystem.WriteChunkBegin("One"));
	AssertTrue(cFileSystem.WriteInt(1));
	cMemory.mbFailWrites = true;
	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cFileSystem.WriteChunkEnd());
	AssertFalse(cFileSystem.WriteChunkBegin("Box/Two"));
	AssertFalse(cFileSystem.WriteClose());
	gcLogger.SetConfig(&sLogConfig);
	cFileSystem.Kill();
	cChunkFile.Kill();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestChunkFileFileSystem(void)
{
	BeginTests();
	MemoryInit();

	TestChunkFileFileSystemWriting();
	TestChunkFileFileSystemReading();
	TestChunkFileFileSystemNameIteration();
	TestChunkFileFileSystemReadingKeepsContainersOpen();
	TestChunkFileFileSystemContainersCase();
	TestChunkFileFileSystemDamaged();
	TestChunkFileFileSystemWriteAgain();
	TestChunkFileFileSystemNoChunks();
	TestChunkFileFileSystemNoName();
	TestChunkFileFileSystemWriteFails();

	MemoryKill();
	TestStatistics();
}
