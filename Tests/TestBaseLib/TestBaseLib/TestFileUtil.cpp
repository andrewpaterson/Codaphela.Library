#include <stdio.h>
#ifdef LINUX_GNU
#include <sys/stat.h>
#include <unistd.h>
#endif // LINUX_GNU
//noinspection IncludeHygiene: the file attributes the Windows code sets come from it, and Linux's build has none.
#include "BaseLib/WindowsHeaders.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"


#define FILE_UTIL_TEST_DIR	"Output" _FS_ "FileUtil"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilMisc(void)
{
	CFileUtil	cFileUtil;
	bool		bResult;
	CChars		szPath;

	szPath.Init("TestFileUtil");
	cFileUtil.RemoveDir(szPath.Text());

	bResult = cFileUtil.MakeDir(szPath.Text());
	AssertTrue(bResult);

	cFileUtil.AppendToPath(&szPath, "FileOfDoom.Indiana");
	bResult = cFileUtil.Touch(szPath.Text());
	AssertTrue(bResult);

	bResult = cFileUtil.Exists(szPath.Text());
	AssertTrue(bResult);

	cFileUtil.RemoveLastFromPath(&szPath);
	cFileUtil.AppendToPath(&szPath, "AnotherDir");
	bResult = cFileUtil.MakeDir(szPath.Text());
	AssertTrue(bResult);

	cFileUtil.RemoveLastFromPath(&szPath);
	cFileUtil.AppendToPath(&szPath, "Master.Chief");
	bResult = cFileUtil.Touch(szPath.Text());
	AssertTrue(bResult);

	bResult = cFileUtil.Delete(szPath.Text());
	AssertTrue(bResult);

	bResult = cFileUtil.Exists(szPath.Text());
	AssertFalse(bResult);

	cFileUtil.RemoveLastFromPath(&szPath);
	cFileUtil.RemoveDir(szPath.Text());
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertCollapsedPath(const char* szExpected, const char* szPath)
{
	CFileUtil	cFileUtil;
	CChars		sz;

	sz.Init(szPath);
	cFileUtil.CollapsePath(&sz);
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilNaming(void)
{
	CFileUtil	cFileUtil;
	CChars		sz;
	CChars		szCurrent;
	CChars		szExpected;

	//FullPath depends on where the tests are run from so compare against the current directory.
	szCurrent.Init();
	cFileUtil.CurrentDirectory(&szCurrent);
	if (szCurrent.EndsWith(_FS_))
	{
		szCurrent.RemoveFromEnd(1);
	}

	sz.Init();
	cFileUtil.FullPath(&sz);
	AssertStringCase(szCurrent.Text(), sz.Text(), false);
	sz.Kill();

	szExpected.Init(szCurrent);
	szExpected.Append(_FS_ "Input");
	sz.Init("Input");
	cFileUtil.FullPath(&sz);
	AssertStringCase(szExpected.Text(), sz.Text(), false);
	sz.Kill();

	sz.Init("Input" _FS_ "." _FS_ ".." _FS_ "Output" _FS_);
	cFileUtil.FullPath(&sz);
	szExpected.Set(szCurrent);
	szExpected.Append(_FS_ "Output");
	AssertStringCase(szExpected.Text(), sz.Text(), false);
	sz.Kill();

	sz.Init(szExpected);
	cFileUtil.FullPath(&sz);
	AssertStringCase(szExpected.Text(), sz.Text(), false);
	sz.Kill();
	szExpected.Kill();
	szCurrent.Kill();

	sz.Init(_FS_ "Documents and Settings" _FS_ "Joe" _FS_ ".." _FS_ ".." _FS_);
	cFileUtil.CollapsePath(&sz);
	AssertString(_FS_, sz.Text());
	sz.Kill();

	sz.Init(_FS_ "Documents" _FS_ "and" _FS_ "Settings" _FS_ ".." _FS_ ".." _FS_ "Joe");
	cFileUtil.CollapsePath(&sz);
	AssertString(_FS_ "Documents" _FS_ "Joe", sz.Text());
	sz.Kill();

	sz.Init(_FS_ "Documents" _FS_ "and" _FS_ "Settings" _FS_ ".." _FS_ ".." _FS_ "Joe" _FS_);
	cFileUtil.CollapsePath(&sz);
	AssertString(_FS_ "Documents" _FS_ "Joe", sz.Text());
	sz.Kill();

	sz.Init("." _FS_ "." _FS_ "." _FS_ ".");
	cFileUtil.CollapsePath(&sz);
	AssertString("", sz.Text());
	sz.Kill();

	sz.Init("." _FS_ "." _FS_ "." _FS_);
	cFileUtil.CollapsePath(&sz);
	AssertString("", sz.Text());
	sz.Kill();

	//Nothing is above the root.
	AssertCollapsedPath(_FS_, _FS_ ".." _FS_ "..");
	AssertCollapsedPath(_FS_ "a", _FS_ ".." _FS_ "a");

	//Above the folder a path is relative to is somewhere else.
	AssertCollapsedPath("..", "..");
	AssertCollapsedPath(".." _FS_ "a", ".." _FS_ "a");
	AssertCollapsedPath(".." _FS_ ".." _FS_ "a", ".." _FS_ "." _FS_ ".." _FS_ "a");
	AssertCollapsedPath(".." _FS_ "b" _FS_ "c", "a" _FS_ ".." _FS_ ".." _FS_ "b" _FS_ "c");
	AssertCollapsedPath("", "a" _FS_ "..");
	AssertCollapsedPath("a" _FS_ "b", "a" _FS_ _FS_ "b" _FS_);

#ifdef _WIN32
	sz.Init("c:\\Documents and Settings\\Joe\\..\\..\\");
	cFileUtil.CollapsePath(&sz);
	AssertStringCase("C:\\", sz.Text(), false);
	sz.Kill();

	sz.Init("c:\\..");
	cFileUtil.CollapsePath(&sz);
	AssertString("c:\\", sz.Text());
	sz.Kill();

	sz.Init("c:\\..\\..");
	cFileUtil.CollapsePath(&sz);
	AssertString("c:\\", sz.Text());
	sz.Kill();

	//A network path keeps the two separators it starts with.
	sz.Init("\\\\wsl$\\Ubuntu\\usr\\.\\lib\\..\\include\\");
	cFileUtil.CollapsePath(&sz);
	AssertString("\\\\wsl$\\Ubuntu\\usr\\include", sz.Text());
	sz.Kill();

	sz.Init("\\\\server\\share");
	cFileUtil.FullPath(&sz);
	AssertString("\\\\server\\share", sz.Text());
	sz.Kill();
#endif // _WIN32
}




//////////////////////////////////////////////////////////////////////////
//
// szPath from szDirectory, and back again.
//
//////////////////////////////////////////////////////////////////////////
static void AssertRelativePath(const char* szExpected, const char* szPath, const char* szDirectory)
{
	CChars		sz;
	CChars		szBack;
	CFileUtil	cFileUtil;

	sz.Init(szPath);
	cFileUtil.RelativePath(&sz, szDirectory);
	AssertString(szExpected, sz.Text());

	if (!cFileUtil.IsAbsolutePath(sz.Text()))
	{
		szBack.Init(szDirectory);
		cFileUtil.AppendToPath(&szBack, sz.Text());
		cFileUtil.CollapsePath(&szBack);
		AssertString(szPath, szBack.Text());
		szBack.Kill();
	}
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilIsPathBelow(void)
{
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.IsPathBelow(""));
	AssertTrue(cFileUtil.IsPathBelow("."));
	AssertTrue(cFileUtil.IsPathBelow("File.xml"));
	AssertTrue(cFileUtil.IsPathBelow("..File.xml"));
	AssertTrue(cFileUtil.IsPathBelow("Sub/File.xml"));
	AssertTrue(cFileUtil.IsPathBelow("./Sub//../File.xml"));
	AssertTrue(cFileUtil.IsPathBelow("Sub/.."));

	AssertFalse(cFileUtil.IsPathBelow(".."));
	AssertFalse(cFileUtil.IsPathBelow("../File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("..\\File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("./../File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("Sub/../../Sub/File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("Sub//..//..//File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("/File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("\\File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("C:\\File.xml"));
	AssertFalse(cFileUtil.IsPathBelow("C:File.xml"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRelativePath(void)
{
	AssertRelativePath("Audio.bin", _FS_ "Boards" _FS_ "Audio" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio");
	AssertRelativePath("Flash" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio" _FS_ "Flash" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio");
	AssertRelativePath(".." _FS_ "Flash" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Flash" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio");
	AssertRelativePath(".." _FS_ ".." _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio" _FS_ "Clock");

	//A folder whose name only starts as the other's isn't it.
	AssertRelativePath(".." _FS_ "Audio2" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio2" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio");

	//A separator at the folder's end is only that.
	AssertRelativePath("Audio.bin", _FS_ "Boards" _FS_ "Audio" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio" _FS_);
	AssertRelativePath(".." _FS_ "Flash" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Flash" _FS_ "Audio.bin", _FS_ "Boards" _FS_ "Audio" _FS_);

	//Nothing in common.
	AssertRelativePath(_FS_ "Other" _FS_ "Audio.bin", _FS_ "Other" _FS_ "Audio.bin", _FS_ "Boards");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilFindExtension(void)
{
	CFileUtil	cFileUtil;
	size			iIndex;

	iIndex = cFileUtil.FindExtension("/mnt/world/hello.txt");
	AssertSize(16, iIndex);

	iIndex = cFileUtil.FindExtension(".");
	AssertSize(0, iIndex);

	iIndex = cFileUtil.FindExtension("We.Are.The.Champions");
	AssertSize(10, iIndex);

	iIndex = cFileUtil.FindExtension("c:\\In\\The\\Age");
	AssertSize(-1, iIndex);

	iIndex = cFileUtil.FindExtension(NULL);
	AssertSize(-1, iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The extension compared exactly, or ignoring case.  A file with no
// extension has the empty one.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilIsExtension(void)
{
	CFileUtil	cFileUtil;

	AssertTrue(cFileUtil.IsExtension("Folder" _FS_ "Notes.txt", "txt"));
	AssertFalse(cFileUtil.IsExtension("Folder" _FS_ "Notes.TXT", "txt"));
	AssertTrue(cFileUtil.IsExtension("Folder" _FS_ "Notes.TXT", "txt", true));
	AssertFalse(cFileUtil.IsExtension("Folder" _FS_ "Notes.text", "txt", true));
	AssertTrue(cFileUtil.IsExtension("Notes", ""));
	AssertFalse(cFileUtil.IsExtension("Notes", "txt", true));
}


//////////////////////////////////////////////////////////////////////////
//
// The home folder, where there is a user, is a folder.  The 65C64 has
// none.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilHomeDirectory(void)
{
	CFileUtil	cFileUtil;
	CChars		sz;
	bool		bHome;

	sz.Init();
	bHome = cFileUtil.HomeDirectory(&sz);
#ifdef __LIBC65__
	AssertFalse(bHome);
	AssertString("", sz.Text());
#else
	AssertTrue(bHome);
	AssertTrue(cFileUtil.IsAbsolutePath(sz.Text()));
	AssertTrue(cFileUtil.IsDirectory(sz.Text()));
#endif // __LIBC65__
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRemoveExtension(void)
{
	CChars		szFilename;
	CFileUtil	cFileUtil;

	szFilename.Init("/mnt/world/hello.txt");
	cFileUtil.RemoveExtension(&szFilename);
	AssertString("/mnt/world/hello", szFilename.Text());

	cFileUtil.RemoveExtension(&szFilename);
	AssertString("/mnt/world/hello", szFilename.Text());
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilMakeNameFromDirectory(void)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szDirectory;
	CChars		szFilename;

	szDirectory.Init("c:" _FS_ "Some" _FS_ "Directory" _FS_ "Or" _FS_ "Other" _FS_);
	szFilename.Init("c:" _FS_ "Some" _FS_ "Directory" _FS_ "Or" _FS_ "Other" _FS_ "More" _FS_ "Dir" _FS_ "Filename.txt");
	AssertTrue(cFileUtil.MakeNameFromDirectory(&szName, &szFilename, &szDirectory));

	AssertString("More/Dir/Filename.txt", szName.Text());
	szName.Kill();

	AssertTrue(cFileUtil.MakeNameFromDirectory(&szName, &szDirectory, &szDirectory));

	AssertString("", szName.Text());
	szName.Kill();

	szDirectory.Kill();
	szFilename.Kill();

	//Absolute filename with a relative directory.
	szDirectory.Init("Some" _FS_ "Directory" _FS_);
	szFilename.Init();
	cFileUtil.CurrentDirectory(&szFilename);
	cFileUtil.AppendToPath(&szFilename, "Some" _FS_ "Directory" _FS_ "Filename.txt");
	AssertTrue(cFileUtil.MakeNameFromDirectory(&szName, &szFilename, &szDirectory));

	AssertString("Filename.txt", szName.Text());
	szName.Kill();

	szDirectory.Kill();
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilMakeDirectory(void)
{
	CFileUtil		cFileUtil;
	CChars			szDirectory;
	CChars			szFilename;
	CArrayChars		aszFiles;
	CChars			szParentDirectory;
	CChars			szCurrentDirectory;
	bool			bResult;

	cFileUtil.RemoveDir("file_util");

	szParentDirectory.Init("file_util" _FS_ "directory" _FS_ "make" _FS_ "test");
	szDirectory.Init(szParentDirectory);
	szDirectory.Append(_FS_);
	szDirectory.Append("GABBA");
	szFilename.Init(szDirectory);
	szFilename.Append(_FS_);
	szFilename.Append("Filename.txt");

	bResult = cFileUtil.Touch(szFilename.Text());
	AssertFalse(bResult);

	bResult = cFileUtil.TouchDir(szDirectory.Text(), false);
	AssertTrue(bResult);

	szCurrentDirectory.Init();
	cFileUtil.CurrentDirectory(&szCurrentDirectory);
	szCurrentDirectory.Append(_FS_);
	szCurrentDirectory.Append(szDirectory);

	aszFiles.Init();
	cFileUtil.FindAllDirectories(szParentDirectory.Text(), &aszFiles, false);
	AssertSize(1, aszFiles.NumElements());
	AssertString(szCurrentDirectory.Text(), aszFiles.GetText(0));
	aszFiles.Kill();

	bResult = cFileUtil.Touch(szFilename.Text());
	AssertTrue(bResult);

	szCurrentDirectory.Kill();
	szParentDirectory.Kill();
	szDirectory.Kill();
	szFilename.Kill();

	cFileUtil.RemoveDir("file_util");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRemoveLastFromPath(void)
{
	CFileUtil	cFileUtil;
	CChars		szFilename;

	szFilename.Init("home" _FS_ "directory");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString("home", szFilename.Text());
	szFilename.Kill();

	szFilename.Init(_FS_ "directory");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString(_FS_, szFilename.Text());
	szFilename.Kill();

	szFilename.Init(_FS_ "home" _FS_ "directory");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString(_FS_ "home", szFilename.Text());
	szFilename.Kill();

#ifdef _WIN32
	szFilename.Init("C:\\directory");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString("C:\\", szFilename.Text());
	szFilename.Kill();

	szFilename.Init("C:\\home\\directory");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString("C:\\home", szFilename.Text());
	szFilename.Kill();
#endif // _WIN32

	szFilename.Init("directory");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString("", szFilename.Text());
	szFilename.Kill();

	szFilename.Init("");
	cFileUtil.RemoveLastFromPath(&szFilename);
	AssertString("", szFilename.Text());
	szFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilTouchDirectory(void)
{
	CFileUtil		cFileUtil;
	CChars			szDirectory;
	CChars			szFilename;

	cFileUtil.RemoveDir("file_util");

	szDirectory.Init("file_util" _FS_ "directory" _FS_ "make" _FS_ "test");
	cFileUtil.FullPath(&szDirectory);
	szFilename.Init(szDirectory);
	cFileUtil.AppendToPath(&szFilename, "Warthog.PIG");
	AssertTrue(cFileUtil.TouchDir(szFilename.Text(), true));
	AssertTrue(cFileUtil.Touch(szFilename.Text()));

	szDirectory.Kill();
	szFilename.Kill();

	cFileUtil.RemoveDir("file_util");

	AssertFalse(cFileUtil.TouchDir("C:\\Warthog.PIG", true));
	AssertFalse(cFileUtil.TouchDir("\\Warthog.PIG", true));

	szDirectory.Init();
	cFileUtil.CurrentDirectory(&szDirectory);
	szDirectory.Append("War-pig.hog");
	AssertFalse(cFileUtil.TouchDir(szDirectory.Text(), true));
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilTouchDirectoryOnlyFilename(void)
{
	CFileUtil		cFileUtil;
	CChars			szDirectory;

	szDirectory.Init("War-pig.hog");
	AssertFalse(cFileUtil.TouchDir(szDirectory.Text(), true));
	szDirectory.Kill();

	szDirectory.Init("C:\\War-pig.hog");
	AssertFalse(cFileUtil.TouchDir(szDirectory.Text(), true));
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilPrependToPath(void)
{
	CFileUtil		cFileUtil;
	CChars			szPathName;

	szPathName.Init("Games" _FS_ "R" _FS_ "Us" _FS_);
	cFileUtil.PrependToPath(&szPathName, "Extraordinary");
	AssertString("Extraordinary" _FS_ "Games" _FS_ "R" _FS_ "Us" _FS_, szPathName.Text());
	szPathName.Kill();

	szPathName.Init(_FS_ "Games" _FS_ "R" _FS_ "Us" _FS_);
	cFileUtil.PrependToPath(&szPathName, "Extraordinary");
	AssertString(_FS_ "Extraordinary" _FS_ "Games" _FS_ "R" _FS_ "Us" _FS_, szPathName.Text());
	szPathName.Kill();

	szPathName.Init("Games");
	cFileUtil.PrependToPath(&szPathName, "Extraordinary");
	AssertString("Extraordinary" _FS_ "Games", szPathName.Text());
	szPathName.Kill();

	szPathName.Init(_FS_);
	cFileUtil.PrependToPath(&szPathName, "");
	AssertString(_FS_, szPathName.Text());
	szPathName.Kill();

	szPathName.Init("");
	cFileUtil.PrependToPath(&szPathName, "Giana");
	AssertString("Giana" _FS_, szPathName.Text());
	szPathName.Kill();

#ifdef _WIN32
	szPathName.Init("C:\\Games\\R\\Us\\");
	cFileUtil.PrependToPath(&szPathName, "Extraordinary");
	AssertString("C:\\Extraordinary\\Games\\R\\Us\\", szPathName.Text());
	szPathName.Kill();

	szPathName.Init("C:\\");
	cFileUtil.PrependToPath(&szPathName, "Extraordinary");
	AssertString("C:\\Extraordinary\\", szPathName.Text());
	szPathName.Kill();
#endif // _WIN32
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRootDirectory(void)
{
	CFileUtil		cFileUtil;
	AssertTrue(cFileUtil.IsRootDirectory(_FS_));
	AssertFalse(cFileUtil.IsRootDirectory(_FS_ "A"));
	AssertFalse(cFileUtil.IsRootDirectory(_FS_ "A" _FS_));
	AssertFalse(cFileUtil.IsRootDirectory("A" _FS_));

#if defined(_WIN32) || defined(__LIBC65__)
	//A 65 program's paths are the host's: a Windows host's have drives.
	AssertTrue(cFileUtil.IsRootDirectory("C:" _FS_));
	AssertFalse(cFileUtil.IsRootDirectory("C:" _FS_ "A"));
	AssertFalse(cFileUtil.IsRootDirectory("C:" _FS_ "A" _FS_));
#endif // _WIN32 || __LIBC65__

	AssertFalse(cFileUtil.IsRootDirectory(""));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilWriteFile(const char* szFilename, const char* szText)
{
	FILE*	pFile;

	pFile = fopen(szFilename, "w");
	fputs(szText, pFile);
	fclose(pFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size TestFileUtilCountEndingWith(CArrayChars* paszFiles, const char* szEnd)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		if (paszFiles->Get(i)->EndsWith(szEnd))
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilTouchExisting(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR, false));

	//Touch creates a file, or leaves what is in it if it already exists.
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Existing.txt", "Content");
	AssertLong(7, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Existing.txt"));
	AssertTrue(cFileUtil.Touch(FILE_UTIL_TEST_DIR _FS_ "Existing.txt"));
	AssertLong(7, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Existing.txt"));

	AssertTrue(cFileUtil.Touch(FILE_UTIL_TEST_DIR _FS_ "New.txt"));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "New.txt"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilExistsAndSize(void)
{
	CFileUtil	cFileUtil;
	void*		pvData;
	size		uiSize;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR, false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Six.txt", "123456");

	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Six.txt"));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Missing.txt"));

	//A directory has no size, like a file that does not exist.
	AssertLong(6, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Six.txt"));
	AssertLong(-1, cFileUtil.Size(FILE_UTIL_TEST_DIR));
	AssertLong(-1, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Missing.txt"));

	AssertTrue(cFileUtil.MakeDir(FILE_UTIL_TEST_DIR _FS_ "Made"));
	AssertFalse(cFileUtil.MakeDir(FILE_UTIL_TEST_DIR _FS_ "Made"));

	//The whole of a file read into memory; none from a file that isn't there or a directory; an empty file is no bytes.
	pvData = cFileUtil.ReadAll(FILE_UTIL_TEST_DIR _FS_ "Six.txt", &uiSize);
	AssertNotNull(pvData);
	AssertSize(6, uiSize);
	AssertMemory("123456", pvData, 6);
	free(pvData);
	uiSize = 7;
	AssertNull(cFileUtil.ReadAll(FILE_UTIL_TEST_DIR _FS_ "Missing.txt", &uiSize));
	AssertSize(0, uiSize);
	AssertNull(cFileUtil.ReadAll(FILE_UTIL_TEST_DIR, &uiSize));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Empty.txt", "");
	pvData = cFileUtil.ReadAll(FILE_UTIL_TEST_DIR _FS_ "Empty.txt", &uiSize);
	AssertNotNull(pvData);
	AssertSize(0, uiSize);
	free(pvData);

#ifdef LINUX_GNU
	//A file that cannot be read still exists.
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Unreadable.txt", "x");
	chmod(FILE_UTIL_TEST_DIR _FS_ "Unreadable.txt", 0);
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Unreadable.txt"));
	chmod(FILE_UTIL_TEST_DIR _FS_ "Unreadable.txt", 0644);
#endif // LINUX_GNU

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilFindHidden(void)
{
	CFileUtil		cFileUtil;
	CArrayChars		aszFiles;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Visible", false));
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ ".HiddenDir", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Shown.txt", "x");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ ".Hidden.txt", "x");

	//Linux hides dot files.  Windows uses the hidden attribute.
#ifdef _WIN32
	SetFileAttributes(FILE_UTIL_TEST_DIR _FS_ ".HiddenDir", FILE_ATTRIBUTE_HIDDEN);
	SetFileAttributes(FILE_UTIL_TEST_DIR _FS_ ".Hidden.txt", FILE_ATTRIBUTE_HIDDEN);
#endif // _WIN32

	aszFiles.Init();
	AssertTrue(cFileUtil.FindAllFiles(FILE_UTIL_TEST_DIR, &aszFiles, false, false));
	AssertSize(1, aszFiles.NumElements());
	AssertSize(1, TestFileUtilCountEndingWith(&aszFiles, "Shown.txt"));
	aszFiles.Kill();

	aszFiles.Init();
	AssertTrue(cFileUtil.FindAllFiles(FILE_UTIL_TEST_DIR, &aszFiles, false, true));
	AssertSize(2, aszFiles.NumElements());
	AssertSize(1, TestFileUtilCountEndingWith(&aszFiles, ".Hidden.txt"));
	aszFiles.Kill();

	aszFiles.Init();
	cFileUtil.FindAllDirectories(FILE_UTIL_TEST_DIR, &aszFiles, false);
	AssertSize(1, aszFiles.NumElements());
	AssertSize(1, TestFileUtilCountEndingWith(&aszFiles, "Visible"));
	aszFiles.Kill();

	aszFiles.Init();
	cFileUtil.FindAllDirectories(FILE_UTIL_TEST_DIR, &aszFiles, true);
	AssertSize(2, aszFiles.NumElements());
	AssertSize(1, TestFileUtilCountEndingWith(&aszFiles, ".HiddenDir"));
	aszFiles.Kill();

	//A directory that does not exist cannot be searched.
	aszFiles.Init();
	AssertFalse(cFileUtil.FindAllFiles(FILE_UTIL_TEST_DIR _FS_ "Missing", &aszFiles, false, false));
	AssertSize(0, aszFiles.NumElements());
	aszFiles.Kill();

#ifdef _WIN32
	SetFileAttributes(FILE_UTIL_TEST_DIR _FS_ ".HiddenDir", FILE_ATTRIBUTE_NORMAL);
	SetFileAttributes(FILE_UTIL_TEST_DIR _FS_ ".Hidden.txt", FILE_ATTRIBUTE_NORMAL);
#endif // _WIN32
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilCopyDir(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "A.txt", "Hello");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "B.txt", "World!");

	AssertTrue(cFileUtil.MakeDir(FILE_UTIL_TEST_DIR _FS_ "Dest"));
	AssertTrue(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "Dest"));
	AssertLong(5, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "A.txt"));
	AssertLong(6, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Sub" _FS_ "B.txt"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilIsDirectory(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Dir", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "File.txt", "x");

	AssertTrue(cFileUtil.IsDirectory(FILE_UTIL_TEST_DIR));
	AssertTrue(cFileUtil.IsDirectory(FILE_UTIL_TEST_DIR _FS_ "Dir"));
	AssertFalse(cFileUtil.IsDirectory(FILE_UTIL_TEST_DIR _FS_ "File.txt"));
	AssertFalse(cFileUtil.IsDirectory(FILE_UTIL_TEST_DIR _FS_ "Missing"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// A directory with a file just made in it is synced, and its file's
// parent; one that isn't there isn't (on Windows it once only said whether
// the directory was there; now it is flushed, CodabaseTransactions.txt).
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilSyncDirectory(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Dir", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Dir" _FS_ "File.txt", "x");

	AssertTrue(cFileUtil.SyncDirectory(FILE_UTIL_TEST_DIR _FS_ "Dir"));
	AssertTrue(cFileUtil.SyncParentDirectory(FILE_UTIL_TEST_DIR _FS_ "Dir" _FS_ "File.txt"));
	AssertFalse(cFileUtil.SyncDirectory(FILE_UTIL_TEST_DIR _FS_ "Missing"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilCopyDirCreatesDestination(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "SubSub", false));
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Empty", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "A.txt", "Hello");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "SubSub" _FS_ "C.txt", "Deep down");

	//The destination and its parent do not exist yet.  A trailing separator on the source is allowed.
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Dest"));
	AssertTrue(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_, FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Deeper"));

	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "A.txt", FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Deeper" _FS_ "A.txt"));
	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "SubSub" _FS_ "C.txt", FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Deeper" _FS_ "Sub" _FS_ "SubSub" _FS_ "C.txt"));
	AssertTrue(cFileUtil.IsDirectory(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Deeper" _FS_ "Empty"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilCopyDirOverExisting(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "A.txt", "Hello");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "B.txt", "World!");

	//Existing files are replaced, even longer ones.  Files only in the destination are kept.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "A.txt", "An older and much longer file");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Sub" _FS_ "B.txt", "Old");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Extra.txt", "Extra");

	AssertTrue(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "Dest"));
	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "A.txt", FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "A.txt"));
	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "B.txt", FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Sub" _FS_ "B.txt"));
	AssertLong(5, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Dest" _FS_ "Extra.txt"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilCopyDirFailures(void)
{
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "A.txt", "Hello");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "NotADirectory.txt", "x");

	sLogConfig = gcLogger.SetSilent();

	//A missing source fails without creating the destination.
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Missing", FILE_UTIL_TEST_DIR _FS_ "Dest"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Dest"));

	//A file is not a directory.
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "NotADirectory.txt", FILE_UTIL_TEST_DIR _FS_ "Dest"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Dest"));

	//The destination cannot be the source or inside it.
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "Source"));
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "Copy"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Source" _FS_ "Sub" _FS_ "Copy"));

	//A destination with a similar name is not inside the source.
	AssertTrue(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "SourceCopy"));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "SourceCopy" _FS_ "A.txt"));

	//The destination cannot be a file.
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "NotADirectory.txt"));

#ifdef LINUX_GNU
	//A file that cannot be read is reported.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Locked", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Locked" _FS_ "Secret.txt", "x");
	chmod(FILE_UTIL_TEST_DIR _FS_ "Locked" _FS_ "Secret.txt", 0);
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Locked", FILE_UTIL_TEST_DIR _FS_ "LockedCopy"));
	chmod(FILE_UTIL_TEST_DIR _FS_ "Locked" _FS_ "Secret.txt", 0644);

	//A sub directory that cannot be read is reported.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Hidden" _FS_ "Closed", false));
	chmod(FILE_UTIL_TEST_DIR _FS_ "Hidden" _FS_ "Closed", 0);
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Hidden", FILE_UTIL_TEST_DIR _FS_ "HiddenCopy"));
	chmod(FILE_UTIL_TEST_DIR _FS_ "Hidden" _FS_ "Closed", 0755);

	//A destination that cannot be written to is reported.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "ReadOnly", false));
	chmod(FILE_UTIL_TEST_DIR _FS_ "ReadOnly", 0555);
	AssertFalse(cFileUtil.CopyDir(FILE_UTIL_TEST_DIR _FS_ "Source", FILE_UTIL_TEST_DIR _FS_ "ReadOnly"));
	chmod(FILE_UTIL_TEST_DIR _FS_ "ReadOnly", 0755);
#endif // LINUX_GNU

	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilWriteLargeFile(const char* szFilename, lsize iSize)
{
	FILE*	pFile;
	lsize	i;

	pFile = fopen(szFilename, "wb");
	for (i = 0; i < iSize; i++)
	{
		fputc((int)((i * 7 + i / 251) & 0xff), pFile);
	}
	fclose(pFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilCopyAndCompare(void)
{
	CFileUtil	cFileUtil;
	lsize		iLarge;
	FILE*		pFile;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR, false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Short.txt", "Short");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Shirt.txt", "Shirt");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Long.txt", "A much longer file");

	//A missing source cannot be copied and leaves the destination alone.
	AssertFalse(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Missing.txt", FILE_UTIL_TEST_DIR _FS_ "Long.txt"));
	AssertLong(18, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Long.txt"));

#ifdef LINUX_GNU
	//Nor does a source, or a destination, that can't be opened touch it (root can open them all the same).
	if (geteuid() != 0)
	{
		TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Locked.txt", "Locked");
		AssertInt(0, chmod(FILE_UTIL_TEST_DIR _FS_ "Locked.txt", 0));
		AssertFalse(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Locked.txt", FILE_UTIL_TEST_DIR _FS_ "Long.txt"));
		AssertLong(18, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Long.txt"));
		AssertInt(0, chmod(FILE_UTIL_TEST_DIR _FS_ "Locked.txt", 0444));
		AssertFalse(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Short.txt", FILE_UTIL_TEST_DIR _FS_ "Locked.txt"));
		AssertLong(6, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Locked.txt"));
	}
#endif // LINUX_GNU

	//Copying over a longer file leaves nothing of it.
	AssertTrue(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Short.txt", FILE_UTIL_TEST_DIR _FS_ "Long.txt"));
	AssertLong(5, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Long.txt"));
	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Short.txt", FILE_UTIL_TEST_DIR _FS_ "Long.txt"));

	//An empty file copied over one empties it.
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Empty.txt", "");
	AssertTrue(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Empty.txt", FILE_UTIL_TEST_DIR _FS_ "Long.txt"));
	AssertLong(0, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Long.txt"));

	//Two missing files are the same.  One missing file is different.
	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Missing1.txt", FILE_UTIL_TEST_DIR _FS_ "Missing2.txt"));
	AssertFalse(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Short.txt", FILE_UTIL_TEST_DIR _FS_ "Missing.txt"));
	AssertFalse(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Missing.txt", FILE_UTIL_TEST_DIR _FS_ "Short.txt"));

	//The same size with different contents.
	AssertFalse(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Short.txt", FILE_UTIL_TEST_DIR _FS_ "Shirt.txt"));
	AssertTrue(cFileUtil.CompareSize(FILE_UTIL_TEST_DIR _FS_ "Short.txt", FILE_UTIL_TEST_DIR _FS_ "Shirt.txt"));

	//A file bigger than one copy block, with a partial last block.
	iLarge = FILE_BLOCK_SIZE * 2 + 1000;
	TestFileUtilWriteLargeFile(FILE_UTIL_TEST_DIR _FS_ "Large.bin", iLarge);
	AssertTrue(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Large.bin", FILE_UTIL_TEST_DIR _FS_ "LargeCopy.bin"));
	AssertLong(iLarge, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "LargeCopy.bin"));
	AssertTrue(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Large.bin", FILE_UTIL_TEST_DIR _FS_ "LargeCopy.bin"));

	//A difference in the last partial block is found.
	pFile = fopen(FILE_UTIL_TEST_DIR _FS_ "LargeCopy.bin", "r+b");
	fseek(pFile, (long)(iLarge - 1), SEEK_SET);
	fputc(0x5a ^ fgetc(pFile), pFile);
	fclose(pFile);
	AssertFalse(cFileUtil.Compare(FILE_UTIL_TEST_DIR _FS_ "Large.bin", FILE_UTIL_TEST_DIR _FS_ "LargeCopy.bin"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRemoveDir(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);

	//A directory that does not exist is already removed.
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Missing"));

	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Tree" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Tree" _FS_ "Sub" _FS_ "File.txt", "x");
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Tree"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Tree"));

	//A read-only file (as git's objects are) is removed with its directory.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "ReadOnly" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "ReadOnly" _FS_ "Sub" _FS_ "Object", "x");
#ifdef _WIN32
	AssertTrue(SetFileAttributes(FILE_UTIL_TEST_DIR _FS_ "ReadOnly" _FS_ "Sub" _FS_ "Object", FILE_ATTRIBUTE_READONLY) != 0);
#elif defined(LINUX_GNU)
	AssertInt(0, chmod(FILE_UTIL_TEST_DIR _FS_ "ReadOnly" _FS_ "Sub" _FS_ "Object", 0444));
#endif // _WIN32
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "ReadOnly"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "ReadOnly"));

#ifdef LINUX_GNU
	//A symbolic link to a directory is removed, not followed into.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Target", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Keep.txt", "x");
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Linked", false));
	AssertInt(0, symlink(".." _FS_ "Target", FILE_UTIL_TEST_DIR _FS_ "Linked" _FS_ "Link"));
	AssertInt(0, symlink("Nowhere", FILE_UTIL_TEST_DIR _FS_ "Linked" _FS_ "Broken"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Linked"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Linked"));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Keep.txt"));

	//A file that cannot be deleted is reported.
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Locked", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Locked" _FS_ "File.txt", "x");
	chmod(FILE_UTIL_TEST_DIR _FS_ "Locked", 0555);
	AssertFalse(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Locked"));
	chmod(FILE_UTIL_TEST_DIR _FS_ "Locked", 0755);
#endif // LINUX_GNU

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// An empty path isn't the current folder, whose contents would all go.
// The current folder is one of the test's meanwhile.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRemoveDirEmptyPath(void)
{
	CFileUtil	cFileUtil;
	CChars		szCurrent;
	SLogConfig	sLogConfig;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Current", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Current" _FS_ "Keep.txt", "x");

	szCurrent.Init();
	cFileUtil.CurrentDirectory(&szCurrent);
#ifdef _WIN32
	AssertTrue(SetCurrentDirectory(FILE_UTIL_TEST_DIR _FS_ "Current") != 0);
#elif defined(LINUX_GNU)
	AssertInt(0, chdir(FILE_UTIL_TEST_DIR _FS_ "Current"));
#endif // _WIN32

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cFileUtil.RemoveDir(""));
	AssertFalse(cFileUtil.RemoveDirs("", NULL));
	AssertFalse(cFileUtil.RemoveDir(NULL));
	gcLogger.SetConfig(&sLogConfig);

#ifdef _WIN32
	AssertTrue(SetCurrentDirectory(szCurrent.Text()) != 0);
#elif defined(LINUX_GNU)
	AssertInt(0, chdir(szCurrent.Text()));
#endif // _WIN32
	szCurrent.Kill();

	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Current" _FS_ "Keep.txt"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// A path that is a link to a folder is removed as a link inside a folder
// is: what it points to stays.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRemoveDirLink(void)
{
#ifdef LINUX_GNU
	CFileUtil		cFileUtil;
	struct stat		sBuffer;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Sub", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Keep.txt", "x");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Sub" _FS_ "Keep.txt", "x");

	AssertInt(0, symlink("Target", FILE_UTIL_TEST_DIR _FS_ "Link"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Link"));
	AssertInt(-1, lstat(FILE_UTIL_TEST_DIR _FS_ "Link", &sBuffer));

	//The system follows a link whose path has a separator at its end.
	AssertInt(0, symlink("Target", FILE_UTIL_TEST_DIR _FS_ "Separator"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Separator" _FS_));
	AssertInt(-1, lstat(FILE_UTIL_TEST_DIR _FS_ "Separator", &sBuffer));

	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Keep.txt"));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Sub" _FS_ "Keep.txt"));

	//One that points to nothing goes too.
	AssertInt(0, symlink("Nowhere", FILE_UTIL_TEST_DIR _FS_ "Broken"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Broken"));
	AssertInt(-1, lstat(FILE_UTIL_TEST_DIR _FS_ "Broken", &sBuffer));

	//A link to a file is no folder, as the file isn't, and both stay.
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "File.txt", "x");
	AssertInt(0, symlink("File.txt", FILE_UTIL_TEST_DIR _FS_ "FileLink"));
	AssertFalse(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "FileLink"));
	AssertFalse(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "File.txt"));
	AssertInt(0, lstat(FILE_UTIL_TEST_DIR _FS_ "FileLink", &sBuffer));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "File.txt"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
#elif defined(_WIN32)
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "Target", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Keep.txt", "x");

	//Windows may not let this user make links.
	if (CreateSymbolicLink(FILE_UTIL_TEST_DIR _FS_ "Link", "Target", SYMBOLIC_LINK_FLAG_DIRECTORY))
	{
		AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR _FS_ "Link"));
		AssertTrue(GetFileAttributes(FILE_UTIL_TEST_DIR _FS_ "Link") == INVALID_FILE_ATTRIBUTES);
		AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Target" _FS_ "Keep.txt"));
	}

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilPathParts(void)
{
	const char*	szPath;
	const char*	szMixed;

	AssertTrue(IsPathSeparator('/'));
	AssertTrue(IsPathSeparator('\\'));
	AssertFalse(IsPathSeparator(':'));
	AssertFalse(IsPathSeparator('.'));
	AssertFalse(IsPathSeparator('\0'));

	szPath = "C:\\Work\\Lib.d/File.Name.cpp";
	AssertString("/File.Name.cpp", FindLastPathSeparator(szPath));
	AssertString("File.Name.cpp", FindPathFileName(szPath));
	AssertString(".cpp", FindPathExtension(szPath));
	AssertTrue(FindPathStemEnd(szPath) == FindPathExtension(szPath));

	szMixed = "Work/Lib.d\\File";
	AssertString("\\File", FindLastPathSeparator(szMixed));
	AssertString("File", FindPathFileName(szMixed));
	AssertNull(FindPathExtension(szMixed));
	AssertTrue(FindPathStemEnd(szMixed) == szMixed + strlen(szMixed));

	szPath = "File.txt";
	AssertNull(FindLastPathSeparator(szPath));
	AssertTrue(FindPathFileName(szPath) == szPath);
	AssertString(".txt", FindPathExtension(szPath));

	AssertString("", FindPathFileName("Work/Lib.d/"));
	AssertNull(FindPathExtension("Work/Lib.d/"));
	AssertString(".gitignore", FindPathExtension("Work/.gitignore"));
	AssertString(".", FindPathExtension("Work/File."));
	AssertString(".gitignore", FindPathStemEnd("Work/.gitignore"));
	AssertString("", FindPathStemEnd("Work/Lib.d/"));

	AssertNull(FindLastPathSeparator(""));
	AssertString("", FindPathFileName(""));
	AssertNull(FindPathExtension(""));
	AssertNull(FindLastPathSeparator(NULL));
	AssertNull(FindPathFileName(NULL));
	AssertNull(FindPathExtension(NULL));
	AssertNull(FindPathStemEnd(NULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A rename to a new name, over a file of that name, and of a file that
// isn't there.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilRename(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR, false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Old.txt", "Old");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Longer.txt", "A longer file");

	AssertTrue(cFileUtil.Rename(FILE_UTIL_TEST_DIR _FS_ "Old.txt", FILE_UTIL_TEST_DIR _FS_ "New.txt"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Old.txt"));
	AssertLong(3, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "New.txt"));

	//Over a file, which it replaces.
	AssertTrue(cFileUtil.Rename(FILE_UTIL_TEST_DIR _FS_ "New.txt", FILE_UTIL_TEST_DIR _FS_ "Longer.txt"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "New.txt"));
	AssertLong(3, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Longer.txt"));

	//A missing file leaves the other alone.
	AssertFalse(cFileUtil.Rename(FILE_UTIL_TEST_DIR _FS_ "Missing.txt", FILE_UTIL_TEST_DIR _FS_ "Longer.txt"));
	AssertLong(3, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Longer.txt"));

	//To its own name, and to another case of it, which are the same file on some systems.
	AssertTrue(cFileUtil.Rename(FILE_UTIL_TEST_DIR _FS_ "Longer.txt", FILE_UTIL_TEST_DIR _FS_ "Longer.txt"));
	AssertLong(3, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Longer.txt"));
	AssertTrue(cFileUtil.Rename(FILE_UTIL_TEST_DIR _FS_ "Longer.txt", FILE_UTIL_TEST_DIR _FS_ "LONGER.txt"));
	AssertLong(3, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "LONGER.txt"));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "LONGER.txt.ren"));

	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// A file copied onto itself, under whichever name, is refused and keeps what is in
// it.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilCopyOntoItself(void)
{
	CFileUtil	cFileUtil;
	SLogConfig	sLogConfig;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR, false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "Same.txt", "Content");

	sLogConfig = gcLogger.SetSilent();
	AssertFalse(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Same.txt", FILE_UTIL_TEST_DIR _FS_ "Same.txt"));
	AssertLong(7, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Same.txt"));
	AssertFalse(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Same.txt", FILE_UTIL_TEST_DIR _FS_ "." _FS_ "Same.txt"));
	AssertLong(7, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Same.txt"));
#ifdef LINUX_GNU
	AssertInt(0, symlink("Same.txt", FILE_UTIL_TEST_DIR _FS_ "Link.txt"));
	AssertFalse(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Same.txt", FILE_UTIL_TEST_DIR _FS_ "Link.txt"));
	AssertLong(7, cFileUtil.Size(FILE_UTIL_TEST_DIR _FS_ "Same.txt"));
#endif // LINUX_GNU
	gcLogger.SetConfig(&sLogConfig);

	AssertTrue(cFileUtil.Copy(FILE_UTIL_TEST_DIR _FS_ "Same.txt", FILE_UTIL_TEST_DIR _FS_ "Other.txt"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// A folder that exists doesn't stop those after it from being made.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilMakeDirsExisting(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR _FS_ "One", false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "One" _FS_ "Kept.txt", "Kept");
	AssertTrue(cFileUtil.MakeDirs(false, FILE_UTIL_TEST_DIR _FS_ "One", FILE_UTIL_TEST_DIR _FS_ "Two", NULL));
	AssertTrue(cFileUtil.IsDirectory(FILE_UTIL_TEST_DIR _FS_ "Two"));
	AssertTrue(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "One" _FS_ "Kept.txt"));

	//A file isn't a folder.
	AssertFalse(cFileUtil.MakeDirs(false, FILE_UTIL_TEST_DIR _FS_ "One" _FS_ "Kept.txt", FILE_UTIL_TEST_DIR _FS_ "Three", NULL));
	AssertFalse(cFileUtil.Exists(FILE_UTIL_TEST_DIR _FS_ "Three"));
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertFindExtension(size uiExpected, const char* szExtension)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;

	aszFiles.Init();
	cFileUtil.FindFilesWithExtension(FILE_UTIL_TEST_DIR, szExtension, &aszFiles);
	AssertSize(uiExpected, aszFiles.NumElements());
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only the whole of a file's extension matches.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilFindWholeExtension(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR);
	AssertTrue(cFileUtil.TouchDir(FILE_UTIL_TEST_DIR, false));
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "A.c", "");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "B.cpp", "");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "C.cp", "");
	TestFileUtilWriteFile(FILE_UTIL_TEST_DIR _FS_ "D", "");
	AssertFindExtension(1, "c");
	AssertFindExtension(1, "cp");
	AssertFindExtension(1, "cpp");
	AssertFindExtension(0, "cppx");
	AssertFindExtension(1, "");
	AssertTrue(cFileUtil.RemoveDir(FILE_UTIL_TEST_DIR));
}


//////////////////////////////////////////////////////////////////////////
//
// The whole of what is written, in place of what was there, that no one
// but the user can read, and nothing left beside it.  Its modes are looked
// at on Linux; on Windows only that the user can read it.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilWritePrivate(void)
{
#ifndef NO_65X	//The host's: the 65s have no users.
	CFileUtil	cFileUtil;
	char		szName[] = "Output" _FS_ "Private.txt";
#ifdef LINUX_GNU
	struct stat	sStat;
	mode_t		uiMask;
#endif // LINUX_GNU

	cFileUtil.TouchDir("Output");
	cFileUtil.Delete(szName);
	AssertTrue(cFileUtil.WritePrivate(szName, "Secret", 6));
	AssertFileString(szName, "Secret");
#ifdef LINUX_GNU
	AssertInt(0, stat(szName, &sStat));
	AssertInt(0600, (int)(sStat.st_mode & 07777));

	//One that others could read, in its place.
	AssertInt(0, chmod(szName, 0644));
	uiMask = umask(0);
	AssertTrue(cFileUtil.WritePrivate(szName, "Other", 5));
	umask(uiMask);
	AssertInt(0, stat(szName, &sStat));
	AssertInt(0600, (int)(sStat.st_mode & 07777));
#else
	AssertTrue(cFileUtil.WritePrivate(szName, "Other", 5));
#endif // LINUX_GNU
	AssertFileString(szName, "Other");
	AssertFalse(cFileUtil.Exists("Output" _FS_ "Private.txt.new"));

	AssertTrue(cFileUtil.WritePrivate(szName, "", 0));
	AssertInt(0, (int)cFileUtil.Size(szName));
	AssertFalse(cFileUtil.WritePrivate("Output" _FS_ "NoFolder" _FS_ "Private.txt", "Secret", 6));
	cFileUtil.Delete(szName);
#endif // !NO_65X
}


//////////////////////////////////////////////////////////////////////////
//
// In the root folder, the current folder is the root folder.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilInRoot(void)
{
#ifdef LINUX_GNU
	CFileUtil	cFileUtil;
	CChars		szCurrent;
	CChars		sz;
	const char*	aszPaths[4] = { "", ".", "./", "usr/.." };
	int			i;

	szCurrent.Init();
	cFileUtil.CurrentDirectory(&szCurrent);
	AssertInt(0, chdir("/"));
	for (i = 0; i < 4; i++)
	{
		sz.Init(aszPaths[i]);
		cFileUtil.FullPath(&sz);
		AssertString("/", sz.Text());
		sz.Kill();
		AssertTrue(cFileUtil.IsRootDirectory(aszPaths[i]));
	}
	sz.Init("usr/");
	cFileUtil.FullPath(&sz);
	AssertString("/usr", sz.Text());
	sz.Kill();
	AssertInt(0, chdir(szCurrent.Text()));
	szCurrent.Kill();
#endif // LINUX_GNU
}


//////////////////////////////////////////////////////////////////////////
//
// A folder of one character is a folder, and so is the root.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilSplitPath(void)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szDirectory;
	const char*	aszPaths[5] = { "a/file", "/file", "/a/file", "Some/Folder/file.txt", "file" };
	const char*	aszDirectories[5] = { "a", _FS_, _FS_ "a", "Some" _FS_ "Folder", "" };
	int			i;

	for (i = 0; i < 5; i++)
	{
		szName.Init();
		szDirectory.Init();
		cFileUtil.SplitPath(aszPaths[i], &szName, &szDirectory);
		AssertString((i == 3) ? "file.txt" : "file", szName.Text());
		AssertString(aszDirectories[i], szDirectory.Text());
		szName.Kill();
		szDirectory.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The files in a folder whose name ends with a full stop are found.
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtilFindInDottedFolder(void)
{
#if !defined(_WIN32) && !defined(__LIBC65__)
	//Windows drops a full stop at a name's end, and a FAT name can't end with one.
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;

	cFileUtil.RemoveDir("Output" _FS_ "Dotted");
	AssertTrue(cFileUtil.MakeDirs(true, "Output" _FS_ "Dotted" _FS_ "etc.", NULL));
	AssertTrue(cFileUtil.Touch("Output" _FS_ "Dotted" _FS_ "etc." _FS_ "In.txt"));
	aszFiles.Init();
	cFileUtil.FindAllFiles("Output" _FS_ "Dotted", &aszFiles, true, false);
	AssertSize(1, aszFiles.NumElements());
	aszFiles.Kill();
	cFileUtil.RemoveDir("Output" _FS_ "Dotted");
#endif // !_WIN32 && !__LIBC65__
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFileUtil(void)
{
	BeginTests();
	MemoryInit();

	TestFileUtilRemoveExtension();
	TestFileUtilFindExtension();
	TestFileUtilIsExtension();
	TestFileUtilHomeDirectory();
	TestFileUtilNaming();
	TestFileUtilIsPathBelow();
	TestFileUtilRelativePath();
	TestFileUtilMisc();
	TestFileUtilMakeNameFromDirectory();
	TestFileUtilMakeDirectory();
	TestFileUtilRemoveLastFromPath();
	TestFileUtilTouchDirectory();
	TestFileUtilTouchDirectoryOnlyFilename();
	TestFileUtilPrependToPath();
	TestFileUtilRootDirectory();
	TestFileUtilTouchExisting();
	TestFileUtilExistsAndSize();
	TestFileUtilFindHidden();
	TestFileUtilIsDirectory();
	TestFileUtilSyncDirectory();
	TestFileUtilCopyDir();
	TestFileUtilCopyDirCreatesDestination();
	TestFileUtilCopyDirOverExisting();
	TestFileUtilCopyDirFailures();
	TestFileUtilCopyAndCompare();
	TestFileUtilRename();
	TestFileUtilRemoveDir();
	TestFileUtilRemoveDirEmptyPath();
	TestFileUtilRemoveDirLink();
	TestFileUtilPathParts();
	TestFileUtilCopyOntoItself();
	TestFileUtilMakeDirsExisting();
	TestFileUtilFindWholeExtension();
	TestFileUtilWritePrivate();
	TestFileUtilInRoot();
	TestFileUtilSplitPath();
	TestFileUtilFindInDottedFolder();

	MemoryKill();
	TestStatistics();
}

