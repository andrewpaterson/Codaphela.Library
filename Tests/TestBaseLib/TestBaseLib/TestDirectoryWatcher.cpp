//CDirectoryWatcher watches with the host's notifications, which the 65C64 and the W65C816 haven't; their compiler is
//given every test's source.
#if defined(_WIN32) || defined(LINUX_GNU)
#include <new>
#include <stdio.h>
#include <string.h>
#ifdef LINUX_GNU
#include <sys/resource.h>
#endif // LINUX_GNU
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/DirectoryWatcher.h"
#include "TestLib/Assert.h"


#define DIRECTORY_WATCHER_TEST_DIR		"Output" _FS_ "DirectoryWatcher"
#define DIRECTORY_WATCHER_TEST_WAIT		5000	//Milliseconds to wait for a change that is coming.
#define DIRECTORY_WATCHER_TEST_QUIET	400		//And to be sure one isn't.


//////////////////////////////////////////////////////////////////////////
//
// The test's folder, empty, as a full path.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDirectoryWatcherTestDirectory(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(DIRECTORY_WATCHER_TEST_DIR);
	cFileUtil.FullPath(pszDest);
	cFileUtil.RemoveDir(pszDest->Text());
	cFileUtil.MakeDir(pszDest->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void WriteDirectoryWatcherTestFile(const char* szDirectory, const char* szName, const char* szText)
{
	CChars		szPath;
	CTextFile	cFile;
	CFileUtil	cFileUtil;

	szPath.Init(szDirectory);
	cFileUtil.AppendToPath(&szPath, szName);
	cFile.Init(szText);
	cFile.Write(szPath.Text());
	cFile.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a path named szName is among paszChanged.
//
//////////////////////////////////////////////////////////////////////////
static bool HasDirectoryWatcherChange(CArrayChars* paszChanged, const char* szName)
{
	size	i;

	for (i = 0; i < paszChanged->NumElements(); i++)
	{
		if (StringCompare(FindPathFileName(paszChanged->GetText(i)), szName) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The changes are taken into paszChanged until a path named szName is
// among them, for as long as iMilliseconds; with szName NULL, for all of
// that time.  True if it came (or, with NULL, if anything did).
//
//////////////////////////////////////////////////////////////////////////
static bool WaitForDirectoryWatcherChange(CDirectoryWatcher* pcWatcher, const char* szName, int iMilliseconds, CArrayChars* paszChanged, bool* pbLost)
{
	int		iWaited;
	bool	bLost;

	*pbLost = false;
	for (iWaited = 0; iWaited < iMilliseconds; iWaited += 10)
	{
		pcWatcher->TakeChanges(paszChanged, &bLost);
		*pbLost |= bLost;
		if ((szName != NULL) && HasDirectoryWatcherChange(paszChanged, szName))
		{
			return true;
		}
		ThreadSleep(10);
	}
	return (szName == NULL) && ((paszChanged->NumElements() > 0) || *pbLost);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits until the thread watches uiFolders folders (it watches them when
// it next looks).
//
//////////////////////////////////////////////////////////////////////////
static bool WaitForDirectoryWatcherFolders(CDirectoryWatcher* pcWatcher, size uiFolders)
{
	int	iWaited;

	for (iWaited = 0; iWaited < DIRECTORY_WATCHER_TEST_WAIT; iWaited += 10)
	{
		if (pcWatcher->NumWatched() == uiFolders)
		{
			return true;
		}
		ThreadSleep(10);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherFileStamp(void)
{
	CChars		szDirectory;
	CChars		szPath;
	CFileUtil	cFileUtil;
	SFileStamp	sFirst;
	SFileStamp	sSecond;
	SFileStamp	sGone;

	MakeDirectoryWatcherTestDirectory(&szDirectory);
	szPath.Init(szDirectory);
	cFileUtil.AppendToPath(&szPath, "Stamp.txt");

	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Stamp.txt", "Four");
	AssertTrue(ReadFileStamp(szPath.Text(), &sFirst));
	AssertTrue(sFirst.Exists());
	AssertInt(4, (int)sFirst.iSize);
	AssertTrue(sFirst.Equals(&sFirst));

	//A file written again with other text is another stamp, even within the same second.
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Stamp.txt", "Seven!!");
	AssertTrue(ReadFileStamp(szPath.Text(), &sSecond));
	AssertInt(7, (int)sSecond.iSize);
	AssertFalse(sFirst.Equals(&sSecond));

	cFileUtil.Delete(szPath.Text());
	AssertFalse(ReadFileStamp(szPath.Text(), &sGone));
	AssertFalse(sGone.Exists());
	AssertFalse(sGone.Equals(&sSecond));

	szPath.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file written, renamed and deleted in a watched folder is told each
// time; one in its sub-folder isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherChanges(void)
{
	CDirectoryWatcher	cWatcher;
	CChars				szDirectory;
	CChars				szSub;
	CChars				szFrom;
	CChars				szTo;
	CArrayChars			aszChanged;
	CFileUtil			cFileUtil;
	bool				bLost;

	MakeDirectoryWatcherTestDirectory(&szDirectory);
	szSub.Init(szDirectory);
	cFileUtil.AppendToPath(&szSub, "Sub");
	cFileUtil.MakeDir(szSub.Text());

	AssertTrue(cWatcher.Init());
	AssertTrue(cWatcher.IsRunning());
	cWatcher.Watch(szDirectory.Text());
	cWatcher.Watch(szDirectory.Text());
	AssertTrue(WaitForDirectoryWatcherFolders(&cWatcher, 1));

	aszChanged.Init();
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Written.txt", "Text");
	AssertTrue(WaitForDirectoryWatcherChange(&cWatcher, "Written.txt", DIRECTORY_WATCHER_TEST_WAIT, &aszChanged, &bLost));
	AssertFalse(bLost);
	AssertTrue(StringCompare(aszChanged.GetText(0), szDirectory.Text()) > 0);

	szFrom.Init(szDirectory);
	cFileUtil.AppendToPath(&szFrom, "Written.txt");
	szTo.Init(szDirectory);
	cFileUtil.AppendToPath(&szTo, "Renamed.txt");
	aszChanged.ReInit();
	AssertInt(0, rename(szFrom.Text(), szTo.Text()));
	AssertTrue(WaitForDirectoryWatcherChange(&cWatcher, "Renamed.txt", DIRECTORY_WATCHER_TEST_WAIT, &aszChanged, &bLost));
	WaitForDirectoryWatcherChange(&cWatcher, "Written.txt", DIRECTORY_WATCHER_TEST_WAIT, &aszChanged, &bLost);
	AssertTrue(HasDirectoryWatcherChange(&aszChanged, "Written.txt"));

	aszChanged.ReInit();
	cFileUtil.Delete(szTo.Text());
	AssertTrue(WaitForDirectoryWatcherChange(&cWatcher, "Renamed.txt", DIRECTORY_WATCHER_TEST_WAIT, &aszChanged, &bLost));

	//Each path is told once however often it changed before it was taken.
	aszChanged.ReInit();
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Often.txt", "1");
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Often.txt", "22");
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Often.txt", "333");
	ThreadSleep(DIRECTORY_WATCHER_TEST_QUIET);
	cWatcher.TakeChanges(&aszChanged, &bLost);
	AssertSize(1, aszChanged.NumElements());
	AssertTrue(HasDirectoryWatcherChange(&aszChanged, "Often.txt"));

	//A sub-folder isn't watched.
	aszChanged.ReInit();
	WriteDirectoryWatcherTestFile(szSub.Text(), "Deeper.txt", "Text");
	WaitForDirectoryWatcherChange(&cWatcher, NULL, DIRECTORY_WATCHER_TEST_QUIET, &aszChanged, &bLost);
	AssertFalse(HasDirectoryWatcherChange(&aszChanged, "Deeper.txt"));

	//Let go, its files aren't told.
	cWatcher.Unwatch(szDirectory.Text());
	AssertTrue(WaitForDirectoryWatcherFolders(&cWatcher, 0));
	aszChanged.ReInit();
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Unwatched.txt", "Text");
	AssertFalse(WaitForDirectoryWatcherChange(&cWatcher, NULL, DIRECTORY_WATCHER_TEST_QUIET, &aszChanged, &bLost));

	cWatcher.Kill();
	aszChanged.Kill();
	szTo.Kill();
	szFrom.Kill();
	szSub.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Waits until the thread has finished uiCompares compares.
//
//////////////////////////////////////////////////////////////////////////
static bool WaitForDirectoryWatcherCompares(CDirectoryWatcher* pcWatcher, size uiCompares)
{
	int	iWaited;

	for (iWaited = 0; iWaited < DIRECTORY_WATCHER_TEST_WAIT; iWaited += 10)
	{
		if (pcWatcher->NumCompares() >= uiCompares)
		{
			return true;
		}
		ThreadSleep(10);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Tracked files compared on the thread: only those whose stamps changed
// since they were tracked are told, a file that's gone among them, and a
// second compare tells nothing more.  A file tracked again keeps its
// stamp; one no longer given is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherTrack(void)
{
	CDirectoryWatcher	cWatcher;
	CChars				szDirectory;
	CArrayChars			aszFiles;
	CArrayChars			aszChanged;
	CFileUtil			cFileUtil;
	CChars*				pszPath;
	bool				bLost;
	size				i;
	static const char*	aszNames[3] = { "Same.txt", "Changed.txt", "Gone.txt" };

	MakeDirectoryWatcherTestDirectory(&szDirectory);
	aszFiles.Init();
	for (i = 0; i < 3; i++)
	{
		WriteDirectoryWatcherTestFile(szDirectory.Text(), aszNames[i], "Text");
		pszPath = aszFiles.Add(szDirectory.Text());
		cFileUtil.AppendToPath(pszPath, aszNames[i]);
	}

	//Nothing is watched: the compare alone tells them.
	AssertTrue(cWatcher.Init());
	cWatcher.Track(&aszFiles);
	cWatcher.CompareTracked();
	AssertTrue(WaitForDirectoryWatcherCompares(&cWatcher, 1));
	AssertSize(3, cWatcher.NumTracked());
	aszChanged.Init();
	AssertFalse(cWatcher.TakeChanges(&aszChanged, &bLost));

	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Changed.txt", "Other text");
	cFileUtil.Delete(aszFiles.GetText(2));
	cWatcher.CompareTracked();
	AssertTrue(WaitForDirectoryWatcherCompares(&cWatcher, 2));
	AssertTrue(cWatcher.TakeChanges(&aszChanged, &bLost));
	AssertFalse(bLost);
	AssertSize(2, aszChanged.NumElements());
	AssertTrue(HasDirectoryWatcherChange(&aszChanged, "Changed.txt"));
	AssertTrue(HasDirectoryWatcherChange(&aszChanged, "Gone.txt"));

	cWatcher.CompareTracked();
	AssertTrue(WaitForDirectoryWatcherCompares(&cWatcher, 3));
	aszChanged.ReInit();
	AssertFalse(cWatcher.TakeChanges(&aszChanged, &bLost));

	//Tracked again without Same.txt, which changes: it isn't told.  Changed.txt keeps the stamp it has.
	aszFiles.Remove((size)0);
	cWatcher.Track(&aszFiles);
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "Same.txt", "Now changed");
	cWatcher.CompareTracked();
	AssertTrue(WaitForDirectoryWatcherCompares(&cWatcher, 4));
	AssertSize(2, cWatcher.NumTracked());
	AssertFalse(cWatcher.TakeChanges(&aszChanged, &bLost));

	cWatcher.Kill();
	aszChanged.Kill();
	aszFiles.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A folder that isn't there can't be watched, and its changes are lost.
// On Windows a notification bigger than the buffer is lost as well (the
// test's buffer holds none).
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherLost(void)
{
	CDirectoryWatcher	cWatcher;
	CChars				szDirectory;
	CChars				szMissing;
	CArrayChars			aszChanged;
	CFileUtil			cFileUtil;
	bool				bLost;
#ifdef _WIN32
	CArrayChars			aszFiles;
	CChars*				pszPath;
#endif // _WIN32

	MakeDirectoryWatcherTestDirectory(&szDirectory);
	szMissing.Init(szDirectory);
	cFileUtil.AppendToPath(&szMissing, "Missing");

	aszChanged.Init();
	AssertTrue(cWatcher.Init());
	cWatcher.Watch(szMissing.Text());
	AssertTrue(WaitForDirectoryWatcherChange(&cWatcher, NULL, DIRECTORY_WATCHER_TEST_QUIET, &aszChanged, &bLost));
	AssertTrue(bLost);
	AssertSize(0, cWatcher.NumWatched());
	cWatcher.Kill();

#ifdef _WIN32
	//The change lost is found by the compare the thread makes of the tracked files.
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "TooLongForTheBuffer.txt", "Text");
	aszFiles.Init();
	pszPath = aszFiles.Add(szDirectory.Text());
	cFileUtil.AppendToPath(pszPath, "TooLongForTheBuffer.txt");
	AssertTrue(cWatcher.Init(8));
	cWatcher.Track(&aszFiles);
	cWatcher.Watch(szDirectory.Text());
	AssertTrue(WaitForDirectoryWatcherFolders(&cWatcher, 1));
	aszChanged.ReInit();
	WriteDirectoryWatcherTestFile(szDirectory.Text(), "TooLongForTheBuffer.txt", "Other text");
	AssertTrue(WaitForDirectoryWatcherChange(&cWatcher, "TooLongForTheBuffer.txt", DIRECTORY_WATCHER_TEST_WAIT, &aszChanged, &bLost));
	AssertTrue(bLost);
	cWatcher.Kill();
	aszFiles.Kill();
#endif // _WIN32

	aszChanged.Kill();
	szMissing.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A watched folder that is deleted isn't watched any more, and what it held may have changed.  Made again, it can be
// watched again.
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherFolderDeleted(void)
{
	CDirectoryWatcher	cWatcher;
	CChars				szDirectory;
	CChars				szSub;
	CArrayChars			aszChanged;
	CFileUtil			cFileUtil;
	bool				bLost;

	MakeDirectoryWatcherTestDirectory(&szDirectory);
	szSub.Init(szDirectory);
	cFileUtil.AppendToPath(&szSub, "Sub");
	AssertTrue(cFileUtil.MakeDir(szSub.Text()));

	aszChanged.Init();
	AssertTrue(cWatcher.Init());
	cWatcher.Watch(szSub.Text());
	AssertTrue(WaitForDirectoryWatcherFolders(&cWatcher, 1));
	cWatcher.TakeChanges(&aszChanged, &bLost);
	AssertFalse(bLost);

	AssertTrue(cFileUtil.RemoveDir(szSub.Text()));
	AssertTrue(WaitForDirectoryWatcherFolders(&cWatcher, 0));
	cWatcher.TakeChanges(&aszChanged, &bLost);
	AssertTrue(bLost);

	AssertTrue(cFileUtil.MakeDir(szSub.Text()));
	cWatcher.Watch(szSub.Text());
	AssertTrue(WaitForDirectoryWatcherFolders(&cWatcher, 1));
	WriteDirectoryWatcherTestFile(szSub.Text(), "Again.txt", "Text");
	AssertTrue(WaitForDirectoryWatcherChange(&cWatcher, "Again.txt", DIRECTORY_WATCHER_TEST_WAIT, &aszChanged, &bLost));
	cWatcher.Kill();

	aszChanged.Kill();
	szSub.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What was in a watcher's memory before its Init makes no difference to it.
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherInit(void)
{
	alignas(CDirectoryWatcher) uint8	auiMemory[sizeof(CDirectoryWatcher)];
	CDirectoryWatcher*					pcWatcher;

	memset(auiMemory, 0xFF, sizeof(auiMemory));
	pcWatcher = new(auiMemory) CDirectoryWatcher;
	AssertTrue(pcWatcher->Init());
	AssertTrue(pcWatcher->IsRunning());
	pcWatcher->Kill();
	pcWatcher->~CDirectoryWatcher();
}


#ifdef LINUX_GNU
//////////////////////////////////////////////////////////////////////////
//
// A watcher whose wait fails has stopped, and says so.  A limit of one open
// file makes poll refuse the watcher's two.
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherWaitFails(void)
{
	CDirectoryWatcher	cWatcher;
	struct rlimit		sSaved;
	struct rlimit		sOne;
	int					i;

	AssertTrue(cWatcher.Init());
	AssertTrue(cWatcher.IsRunning());
	getrlimit(RLIMIT_NOFILE, &sSaved);
	sOne = sSaved;
	sOne.rlim_cur = 1;
	setrlimit(RLIMIT_NOFILE, &sOne);
	cWatcher.CompareTracked();
	for (i = 0; (i < 2000) && cWatcher.IsRunning(); i++)
	{
		ThreadSleep(1);
	}
	setrlimit(RLIMIT_NOFILE, &sSaved);
	AssertFalse(cWatcher.IsRunning());
	cWatcher.Kill();
	AssertFalse(cWatcher.IsRunning());
}
#endif // LINUX_GNU


//////////////////////////////////////////////////////////////////////////
//
// A compare asked for while another is under way is waited for by its own count, so
// it finds what was changed before it was asked for.
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcherCompareAsked(void)
{
	CDirectoryWatcher	cWatcher;
	CChars				szDirectory;
	CChars				szText;
	CArrayChars			aszFiles;
	CArrayChars			aszChanged;
	CFileUtil			cFileUtil;
	CChars*				pszPath;
	char				szName[16];
	size				uiCompares;
	size				i;
	size				uiFound;

	MakeDirectoryWatcherTestDirectory(&szDirectory);
	aszFiles.Init();
	for (i = 0; i < 100; i++)
	{
		snprintf(szName, sizeof(szName), "File%d.txt", (int)i);
		WriteDirectoryWatcherTestFile(szDirectory.Text(), szName, "Text");
		pszPath = aszFiles.Add(szDirectory.Text());
		cFileUtil.AppendToPath(pszPath, szName);
	}

	AssertTrue(cWatcher.Init());
	cWatcher.Track(&aszFiles);
	cWatcher.CompareTracked();
	AssertTrue(WaitForDirectoryWatcherCompares(&cWatcher, 1));

	aszChanged.Init();
	szText.Init("Text");
	uiFound = 0;
	for (i = 0; i < 100; i++)
	{
		//A compare is probably under way as the file is changed.
		cWatcher.CompareTracked();
		szText.Append('.');
		WriteDirectoryWatcherTestFile(szDirectory.Text(), "File0.txt", szText.Text());

		uiCompares = cWatcher.NumCompares();
		cWatcher.CompareTracked();
		if (!WaitForDirectoryWatcherCompares(&cWatcher, uiCompares + 1))
		{
			break;
		}
		aszChanged.ReInit();
		cWatcher.TakeChanges(&aszChanged, NULL);
		uiFound += HasDirectoryWatcherChange(&aszChanged, "File0.txt") ? 1 : 0;
	}
	AssertSize(100, uiFound);

	cWatcher.Kill();
	szText.Kill();
	aszChanged.Kill();
	aszFiles.Kill();
	szDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDirectoryWatcher(void)
{
	CFileUtil	cFileUtil;
	CChars		szDirectory;

	BeginTests();
	MemoryInit();

	TestDirectoryWatcherFileStamp();
	TestDirectoryWatcherInit();
#ifdef LINUX_GNU
	TestDirectoryWatcherWaitFails();
#endif // LINUX_GNU
	TestDirectoryWatcherChanges();
	TestDirectoryWatcherTrack();
	TestDirectoryWatcherCompareAsked();
	TestDirectoryWatcherLost();
	TestDirectoryWatcherFolderDeleted();

	szDirectory.Init(DIRECTORY_WATCHER_TEST_DIR);
	cFileUtil.RemoveDir(szDirectory.Text());
	szDirectory.Kill();

	MemoryKill();
	TestStatistics();
}


#endif // defined(_WIN32) || defined(LINUX_GNU)
