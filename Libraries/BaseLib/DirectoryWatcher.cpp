#if defined(_WIN32) || defined(LINUX_GNU)
#include <stdlib.h>
#include "PointerFunctions.h"
#include "FileUtil.h"
#include "DirectoryWatcher.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SFileStamp::Init(void)
{
	iSize = FILE_STAMP_MISSING;
	iWritten = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SFileStamp::Equals(SFileStamp* psOther)
{
	return (iSize == psOther->iSize) && (iWritten == psOther->iWritten);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SFileStamp::Exists(void)
{
	return iSize != FILE_STAMP_MISSING;
}


//////////////////////////////////////////////////////////////////////////
//
// The thread is started, with each folder's notifications read into a
// buffer of the platform's usual size.  False if it couldn't be (or this
// platform has no notifications): Kill is still to be called.
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::Init(void)
{
	return Init(64 * 1024);
}


//////////////////////////////////////////////////////////////////////////
//
// uiBufferSize is how many bytes of a folder's notifications Windows
// keeps between two reads; past it they are lost (a test makes it small
// to lose them).
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::Init(lsize uiBufferSize)
{
	mcMutex.Init();
	mcThread.Init();
	mpvNative = NULL;
	mbRunning = false;
	mapcWatched.Init();
	mcTracked.Init();
	maszToWatch.Init();
	maszToUnwatch.Init();
	maszToTrack.Init();
	mbTrackAsked = false;
	mbCompareAsked = false;
	mcChanged.Init();
	mbLost = false;
	mbStop = false;
	mbFailed = false;
	muiBufferSize = uiBufferSize;
	muiWatched = 0;
	muiTracked = 0;
	muiCompares = 0;

	if (!StartNative())
	{
		return false;
	}
	mbRunning = mcThread.Start(ThreadFunction, this);
	if (!mbRunning)
	{
		StopNative();
	}
	return mbRunning;
}


//////////////////////////////////////////////////////////////////////////
//
// The thread is stopped and every folder let go.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Kill(void)
{
	if (mbRunning)
	{
		mcMutex.Lock();
		mbStop = true;
		mcMutex.Unlock();
		WakeNative();
		mcThread.Join();
		StopNative();
		mbRunning = false;
	}

	mcChanged.Kill();
	maszToTrack.Kill();
	maszToUnwatch.Kill();
	maszToWatch.Kill();
	mcTracked.Kill();
	mapcWatched.Kill();
	mcThread.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files in szDirectory are watched from now on (not those in its
// folders).  Watching a folder already watched does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Watch(const char* szDirectory)
{
	if (!mbRunning)
	{
		return;
	}
	mcMutex.Lock();
	maszToUnwatch.Remove(szDirectory);
	if (!maszToWatch.Contains(szDirectory))
	{
		maszToWatch.Add(szDirectory);
	}
	mcMutex.Unlock();
	WakeNative();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Unwatch(const char* szDirectory)
{
	if (!mbRunning)
	{
		return;
	}
	mcMutex.Lock();
	maszToWatch.Remove(szDirectory);
	if (!maszToUnwatch.Contains(szDirectory))
	{
		maszToUnwatch.Add(szDirectory);
	}
	mcMutex.Unlock();
	WakeNative();
}


//////////////////////////////////////////////////////////////////////////
//
// paszFiles are the files tracked from now on, in place of those before
// (copied).  A file tracked before keeps the stamp the thread has for it;
// a new one's is read, on the thread, as it is then.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Track(CArrayChars* paszFiles)
{
	if (!mbRunning)
	{
		return;
	}
	mcMutex.Lock();
	maszToTrack.ReInit();
	maszToTrack.Copy(paszFiles);
	mbTrackAsked = true;
	mcMutex.Unlock();
	WakeNative();
}


//////////////////////////////////////////////////////////////////////////
//
// Every tracked file's stamp is read again on the thread: each that
// differs from the one it had is a changed path.  NumCompares goes up
// when it is done.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::CompareTracked(void)
{
	if (!mbRunning)
	{
		return;
	}
	mcMutex.Lock();
	mbCompareAsked = true;
	mcMutex.Unlock();
	WakeNative();
}


//////////////////////////////////////////////////////////////////////////
//
// The paths changed since the last take are added to paszDest, each once;
// *pbLost, if given, says whether changes were lost since (the tracked
// files have been compared, or are being).  False if there were none and
// nothing was lost.
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::TakeChanges(CArrayChars* paszDest, bool* pbLost)
{
	size	i;
	bool	bLost;
	bool	bAny;

	if (!mbRunning)
	{
		if (pbLost)
		{
			*pbLost = false;
		}
		return false;
	}

	mcMutex.Lock();
	for (i = 0; i < mcChanged.NumElements(); i++)
	{
		paszDest->Add(mcChanged.GetKey(i));
	}
	bAny = mcChanged.NumElements() > 0;
	mcChanged.ReInit();
	bLost = mbLost;
	mbLost = false;
	mcMutex.Unlock();

	if (pbLost)
	{
		*pbLost = bLost;
	}
	return bAny || bLost;
}


//////////////////////////////////////////////////////////////////////////
//
// How many folders the thread watches now (a folder asked for is counted
// once the thread has watched it).
//
//////////////////////////////////////////////////////////////////////////
size CDirectoryWatcher::NumWatched(void)
{
	size	uiWatched;

	mcMutex.Lock();
	uiWatched = muiWatched;
	mcMutex.Unlock();
	return uiWatched;
}


//////////////////////////////////////////////////////////////////////////
//
// How many files the thread tracks now (as NumWatched, once it has).
//
//////////////////////////////////////////////////////////////////////////
size CDirectoryWatcher::NumTracked(void)
{
	size	uiTracked;

	mcMutex.Lock();
	uiTracked = muiTracked;
	mcMutex.Unlock();
	return uiTracked;
}


//////////////////////////////////////////////////////////////////////////
//
// How many compares the thread has finished with no other asked for since
// they began: one asked for is made once this has gone up since.
//
//////////////////////////////////////////////////////////////////////////
size CDirectoryWatcher::NumCompares(void)
{
	size	uiCompares;

	mcMutex.Lock();
	uiCompares = muiCompares;
	mcMutex.Unlock();
	return uiCompares;
}


bool CDirectoryWatcher::IsRunning(void)
{
	bool	bFailed;

	if (!mbRunning)
	{
		return false;
	}
	mcMutex.Lock();
	bFailed = mbFailed;
	mcMutex.Unlock();
	return !bFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// The platform says szName in szDirectory changed: its path is kept once
// until taken, and if it is tracked its stamp is read again (so a compare
// later doesn't tell it again).
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Changed(const char* szDirectory, const char* szName)
{
	CChars		szPath;
	CFileUtil	cFileUtil;
	SFileStamp*	psStamp;

	//noinspection RepeatedExpression: a folder and a name joined (CFileUtil::AppendToPath); the others join their own.
	szPath.Init(szDirectory);
	cFileUtil.AppendToPath(&szPath, szName);
	psStamp = mcTracked.Get(szPath.Text());
	if (psStamp)
	{
		ReadFileStamp(szPath.Text(), psStamp);
	}
	mcMutex.Lock();
	mcChanged.FindOrAddIndex(szPath.Text());
	mcMutex.Unlock();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The platform lost changes, or a folder couldn't be watched: the thread
// compares the tracked files before it waits again.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Lost(void)
{
	mcMutex.Lock();
	mbLost = true;
	mbCompareAsked = true;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::ThreadFunction(void* pvWatcher)
{
	((CDirectoryWatcher*)pvWatcher)->Run();
}


//////////////////////////////////////////////////////////////////////////
//
// The thread: what was asked of it is done (folders watched and let go,
// files tracked and compared), then it waits for a folder to change or
// to be woken with more, until it is stopped.  Every folder is let go as
// it stops.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Run(void)
{
	CArrayChars			aszWatch;
	CArrayChars			aszUnwatch;
	CArrayChars			aszTrack;
	SDirectoryWatched*	psWatched;
	bool				bTrack;
	bool				bCompare;
	size				i;

	aszWatch.Init();
	aszUnwatch.Init();
	aszTrack.Init();
	while (TakeRequests(&aszWatch, &aszUnwatch, &aszTrack, &bTrack, &bCompare))
	{
		for (i = 0; i < aszUnwatch.NumElements(); i++)
		{
			RemoveWatched(aszUnwatch.GetText(i));
		}
		for (i = 0; i < aszWatch.NumElements(); i++)
		{
			AddWatched(aszWatch.GetText(i));
		}
		if (bTrack)
		{
			TrackFiles(&aszTrack);
		}
		if (bCompare)
		{
			CompareFiles();
		}
		mcMutex.Lock();
		muiWatched = mapcWatched.NumElements();
		muiTracked = mcTracked.NumElements();
		//One asked for since this one began isn't answered by it: that one will be counted.
		if (bCompare && !mbCompareAsked)
		{
			muiCompares++;
		}
		bCompare = mbCompareAsked;
		mcMutex.Unlock();

		aszWatch.ReInit();
		aszUnwatch.ReInit();
		aszTrack.ReInit();

		//A folder that couldn't be watched just now asked for a compare: it is made before waiting.
		if (!bCompare && !WaitNative())
		{
			Lost();
			mcMutex.Lock();
			mbFailed = true;
			mcMutex.Unlock();
			break;
		}
	}

	for (i = 0; i < mapcWatched.NumElements(); i++)
	{
		psWatched = *mapcWatched.Get(i);
		UnwatchNative(psWatched);
		psWatched->szDirectory.Kill();
		free(psWatched);
	}
	mapcWatched.ReInit();
	aszTrack.Kill();
	aszUnwatch.Kill();
	aszWatch.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the user's thread asked for since the last look, moved to the
// thread's own arrays.  False if the thread is to stop.
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::TakeRequests(CArrayChars* paszWatch, CArrayChars* paszUnwatch, CArrayChars* paszTrack, bool* pbTrack, bool* pbCompare)
{
	bool	bStop;

	mcMutex.Lock();
	paszWatch->Copy(&maszToWatch);
	paszUnwatch->Copy(&maszToUnwatch);
	*pbTrack = mbTrackAsked;
	if (mbTrackAsked)
	{
		paszTrack->Copy(&maszToTrack);
		maszToTrack.ReInit();
	}
	*pbCompare = mbCompareAsked;
	maszToWatch.ReInit();
	maszToUnwatch.ReInit();
	mbTrackAsked = false;
	mbCompareAsked = false;
	bStop = mbStop;
	mcMutex.Unlock();
	return !bStop;
}


//////////////////////////////////////////////////////////////////////////
//
// paszFiles are tracked in place of those before: a file tracked before
// keeps its stamp, one no longer given is forgotten, and a new one's is
// read.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::TrackFiles(CArrayChars* paszFiles)
{
	UpdateFileStamps(&mcTracked, paszFiles, false);
}


//////////////////////////////////////////////////////////////////////////
//
// pcStamps has paszFiles' stamps in place of those it had: a file it had
// keeps its stamp (with bAll it is read again), one no longer given is
// forgotten, and a new one's is read.
//
//////////////////////////////////////////////////////////////////////////
void UpdateFileStamps(CDirectoryWatcherStamps* pcStamps, CArrayChars* paszFiles, bool bAll)
{
	CDirectoryWatcherPaths	cFiles;
	SFileStamp*				psStamp;
	size					i;
	bool					bAdded;

	cFiles.Init();
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		cFiles.FindOrAddIndex(paszFiles->GetText(i));
	}

	i = pcStamps->NumElements();
	while (i > 0)
	{
		i--;
		if (!cFiles.HasKey(pcStamps->GetKey(i)))
		{
			pcStamps->RemoveAt(i);
		}
	}

	for (i = 0; i < cFiles.NumElements(); i++)
	{
		psStamp = pcStamps->FindOrAdd(cFiles.GetKey(i), cFiles.GetKeyLength(i), &bAdded);
		if (bAdded || bAll)
		{
			ReadFileStamp(cFiles.GetKey(i), psStamp);
		}
	}
	cFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each tracked file whose stamp isn't the one it had is a changed path,
// and has its new stamp.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::CompareFiles(void)
{
	CArrayChars	aszChanged;
	SFileStamp	sStamp;
	SFileStamp*	psStamp;
	size		i;

	aszChanged.Init();
	for (i = 0; i < mcTracked.NumElements(); i++)
	{
		psStamp = mcTracked.GetValue(i);
		ReadFileStamp(mcTracked.GetKey(i), &sStamp);
		if (!sStamp.Equals(psStamp))
		{
			*psStamp = sStamp;
			aszChanged.Add(mcTracked.GetKey(i));
		}
	}

	mcMutex.Lock();
	for (i = 0; i < aszChanged.NumElements(); i++)
	{
		mcChanged.FindOrAddIndex(aszChanged.GetText(i));
	}
	mcMutex.Unlock();
	aszChanged.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The folder the thread watches that is szDirectory, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
SDirectoryWatched* CDirectoryWatcher::FindWatched(const char* szDirectory, size* puiIndex)
{
	size				i;
	SDirectoryWatched*	psWatched;

	for (i = 0; i < mapcWatched.NumElements(); i++)
	{
		psWatched = *mapcWatched.Get(i);
		if (psWatched->szDirectory.Equals(szDirectory))
		{
			if (puiIndex)
			{
				*puiIndex = i;
			}
			return psWatched;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A folder that can't be watched (it isn't there) loses its changes: the
// tracked files are compared.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::AddWatched(const char* szDirectory)
{
	SDirectoryWatched*	psWatched;

	if (FindWatched(szDirectory, NULL))
	{
		return;
	}
	psWatched = WatchNative(szDirectory);
	if (psWatched == NULL)
	{
		Lost();
		return;
	}
	mapcWatched.Add(psWatched);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::RemoveWatched(const char* szDirectory)
{
	SDirectoryWatched*	psWatched;
	size				uiIndex;

	psWatched = FindWatched(szDirectory, &uiIndex);
	if (psWatched == NULL)
	{
		return;
	}
	mapcWatched.RemoveAt(uiIndex);
	UnwatchNative(psWatched);
	psWatched->szDirectory.Kill();
	free(psWatched);
}


#endif // defined(_WIN32) || defined(LINUX_GNU)
