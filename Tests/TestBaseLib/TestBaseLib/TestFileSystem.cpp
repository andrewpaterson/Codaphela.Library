#include "BaseLib/FileSystem.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/FileSystemIterator.h"
#include "TestLib/AssertFile.h"
#include "TestLib/FailingAllocator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemInit(void)
{
	CFileSystem		cSystem;
	const char*		szFullName;
	CFileUtil		cFileUtil;
	CChars			szWorkingDirectory;
	CChars			szTemp;
	CTextFile		cTextFile;

	szWorkingDirectory.Init("Finder");
	cFileUtil.FullPath(&szWorkingDirectory);

	cSystem.Init("Finder");

	szFullName = cSystem.GetFilename("Lord/1.rar");
	szTemp.Init(szFullName);
	szTemp.RemoveFromStart(szWorkingDirectory.Length()+1);
	szTemp.Replace(FILE_SEPARATOR[0], '/');

	AssertString("Lord/1.rar", szTemp.Text());
	szTemp.Kill();

	szFullName = cSystem.GetFilename("File.txt");
	cTextFile.Init();
	cTextFile.Read(szFullName);

	AssertString("Hello World.", cTextFile.Text());

	szWorkingDirectory.Kill();
	cTextFile.Kill();
	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemNearest(void)
{
	CFileSystem				cSystem;
	CFileUtil				cFileUtil;
	CChars					szWorkingDirectory;
	CFileNodeSystemFile*	pcNode;
	CChars					szRemaining;

	szWorkingDirectory.Init("Finder");
	cFileUtil.FullPath(&szWorkingDirectory);

	cSystem.Init("Finder");

	szRemaining.Init();
	pcNode = cSystem.GetFileNode("Lord/1.rar/Happy/Quan", &szRemaining);
	AssertNotNull(pcNode);
	AssertString("Happy/Quan", szRemaining.Text());
	szRemaining.Kill();

	szRemaining.Init();
	pcNode = cSystem.GetFileNode("File.txt/Sad/Quan", &szRemaining);
	AssertNotNull(pcNode);
	AssertString("Sad/Quan", szRemaining.Text());

	szRemaining.Kill();
	szWorkingDirectory.Kill();
	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemFindExtension(void)
{
	CFileSystem				cSystem;
	CArraySystemFilePtr	aFileNodePtrs;

	cSystem.Init("Finder");

	aFileNodePtrs.Init();
	cSystem.GetFiles(&aFileNodePtrs, "rar");

	AssertSize(6, aFileNodePtrs.NumElements());
	
	AssertFilePath("Finder" _FS_ "Lord" _FS_ "1.rar", (*aFileNodePtrs.Get(0))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Rising" _FS_ "2.rar", (*aFileNodePtrs.Get(1))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Storm" _FS_ "3.rar", (*aFileNodePtrs.Get(2))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ants.rar", (*aFileNodePtrs.Get(3))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Echo.rar", (*aFileNodePtrs.Get(4))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "March.rar", (*aFileNodePtrs.Get(5))->File()->GetFullName());

	aFileNodePtrs.Kill();
	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemGetFiles(void)
{
	CFileSystem							cSystem;
	CArraySystemFilePtr				cArrayFiles;

	cSystem.Init("Finder");
	cArrayFiles.Init();

	cSystem.GetFiles(&cArrayFiles);

	AssertSize(12, cArrayFiles.NumElements());

	AssertFilePath("Finder" _FS_ "Lord" _FS_ "1.rar", (*cArrayFiles.Get(0))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Rising" _FS_ "2.rar", (*cArrayFiles.Get(1))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Storm" _FS_ "3.rar", (*cArrayFiles.Get(2))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ants.rar", (*cArrayFiles.Get(3))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ants.txt", (*cArrayFiles.Get(4))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Echo.rar", (*cArrayFiles.Get(5))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "File.txt", (*cArrayFiles.Get(6))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Glenmark.wav", (*cArrayFiles.Get(7))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Last.txt", (*cArrayFiles.Get(8))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "March.rar", (*cArrayFiles.Get(9))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Marching.txt", (*cArrayFiles.Get(10))->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ninja.txt", (*cArrayFiles.Get(11))->File()->GetFullName());

	cArrayFiles.Kill();
	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemIterator(void)
{
	CFileSystem			cSystem;
	CFileSystemIterator	cIter;

	cSystem.Init("Finder");

	AssertFilePath("Finder" _FS_ "Lord" _FS_ "1.rar", cSystem.StartIteration(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Rising" _FS_ "2.rar", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Storm" _FS_ "3.rar", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ants.rar", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ants.txt", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Echo.rar", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "File.txt", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Glenmark.wav", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Last.txt", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "March.rar", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Marching.txt", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertFilePath("Finder" _FS_ "Ninja.txt", cSystem.Iterate(&cIter)->File()->GetFullName());
	AssertNull(cSystem.Iterate(&cIter));
	cSystem.StopIteration(&cIter);

	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file with no extension has an empty one, a full stop in its folder's name
// or not, and a folder isn't a file.
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemNoExtension(void)
{
	CFileUtil			cFileUtil;
	CFileSystem			cSystem;
	CArraySystemFilePtr	cArrayFiles;
	CChars				szRemaining;

	cFileUtil.RemoveDir("Output" _FS_ "FileSystem.dir");
	AssertTrue(cFileUtil.MakeDirs(true, "Output" _FS_ "FileSystem.dir" _FS_ "Sub", NULL));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "FileSystem.dir" _FS_ "Plain"));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "FileSystem.dir" _FS_ "Name.dir"));

	cSystem.Init("Output" _FS_ "FileSystem.dir");
	szRemaining.Init();
	AssertString("", cSystem.GetFileNode("Plain", &szRemaining)->GetExtension());
	AssertString("dir", cSystem.GetFileNode("Name.dir", &szRemaining)->GetExtension());
	szRemaining.Kill();
	AssertNotNull(cSystem.GetFilename("Plain"));
	AssertNull(cSystem.GetFilename("Missing"));

	cArrayFiles.Init();
	cSystem.GetFiles(&cArrayFiles, "dir");
	AssertSize(1, cArrayFiles.NumElements());
	cArrayFiles.Kill();
	cArrayFiles.Init();
	cSystem.GetFiles(&cArrayFiles, "");
	AssertSize(1, cArrayFiles.NumElements());
	AssertString("Plain", (*cArrayFiles.Get(0))->GetName());
	cArrayFiles.Kill();
	cSystem.Kill();

	cSystem.Init("Finder");
	AssertNull(cSystem.GetFilename("Lord"));
	AssertNotNull(cSystem.GetFilename("Lord/1.rar"));
	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rest of a path that goes on past a file, with no memory for it: the
// file isn't given as if it were the path's own.  Nor is a part of a
// node's path.  A folder that isn't there has no files.
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystemNoMemory(void)
{
	CTestFailingAllocator	cAlloc;
	CFileSystem				cSystem;
	CFileSystemIterator		cIter;
	CSystemFileNode*		pcNode;
	CChars					szRemaining;
	CChars					szName;

	cAlloc.Init();
	AssertTrue(cSystem.Init("Finder"));
	szRemaining.Init(&cAlloc);
	cAlloc.mbFail = true;
	AssertNull(cSystem.GetFileNode("Lord/1.rar/A name that is longer than the room a string has before it is given more", &szRemaining));
	AssertString("", szRemaining.Text());
	AssertNotNull(cSystem.GetFileNode("Lord/1.rar", &szRemaining));

	pcNode = cSystem.StartIteration(&cIter);
	AssertNotNull(pcNode);
	AssertNull(pcNode->GetFullName(&szRemaining));
	AssertString("", szRemaining.Text());
	cAlloc.FailNever();
	szName.Init();
	AssertString(pcNode->GetFullName(&szName), pcNode->GetFullName(&szRemaining));
	szName.Kill();
	cSystem.StopIteration(&cIter);
	szRemaining.Kill();
	cSystem.Kill();
	AssertInt(0, cAlloc.miAllocations);

	AssertTrue(cSystem.Init("Not a folder"));
	AssertNull(cSystem.StartIteration(&cIter));
	cSystem.StopIteration(&cIter);
	cSystem.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileSystem(void)
{
	BeginTests();

	TestFileSystemInit();
	TestFileSystemNearest();
	TestFileSystemFindExtension();
	TestFileSystemGetFiles();
	TestFileSystemIterator();
	TestFileSystemNoExtension();
	TestFileSystemNoMemory();

	TestStatistics();
}

