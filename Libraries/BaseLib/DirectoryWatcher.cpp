#if defined(_WIN32) || defined(LINUX_GNU)
#include <stdlib.h>
#include <string.h>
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
//
//////////////////////////////////////////////////////////////////////////
void KillDirectoryWatcherCompare(SDirectoryWatcherCompare* psCompare)
{
	psCompare->aszFiles.Kill();
	SafeFree(psCompare->asStamps);
	psCompare->uiFiles = 0;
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
bool CDirectoryWatcher::Init(size uiBufferSize)
{
	mcMutex.Init();
	mpvNative = NULL;
	mbRunning = false;
	mapcWatched.Init();
	maszToWatch.Init();
	maszToUnwatch.Init();
	mapsCompares.Init();
	maszChanged.Init();
	mbLost = false;
	mbStop = false;
	muiBufferSize = uiBufferSize;
	muiWatched = 0;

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
	size						i;
	SDirectoryWatcherCompare*	psCompare;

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

	for (i = 0; i < mapsCompares.NumElements(); i++)
	{
		psCompare = *mapsCompares.Get(i);
		KillDirectoryWatcherCompare(psCompare);
		free(psCompare);
	}
	mapsCompares.Kill();
	maszChanged.Kill();
	maszToUnwatch.Kill();
	maszToWatch.Kill();
	mapcWatched.Kill();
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
	maszToWatch.AddIfUnique(szDirectory);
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
	maszToUnwatch.AddIfUnique(szDirectory);
	mcMutex.Unlock();
	WakeNative();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of paszFiles whose stamp isn't the one given beside it in asStamps
// (as many) becomes a changed path, its stamp read on the thread.  Both
// are copied.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Compare(CArrayChars* paszFiles, SFileStamp* asStamps)
{
	SDirectoryWatcherCompare*	psCompare;
	size						uiFiles;

	if (!mbRunning)
	{
		return;
	}
	uiFiles = paszFiles->NumElements();
	psCompare = (SDirectoryWatcherCompare*)malloc(sizeof(SDirectoryWatcherCompare));
	psCompare->aszFiles.Init(paszFiles);
	psCompare->uiFiles = uiFiles;
	psCompare->asStamps = (SFileStamp*)malloc(sizeof(SFileStamp) * (uiFiles > 0 ? uiFiles : 1));
	memcpy(psCompare->asStamps, asStamps, sizeof(SFileStamp) * uiFiles);

	mcMutex.Lock();
	mapsCompares.Add(psCompare);
	mcMutex.Unlock();
	WakeNative();
}


//////////////////////////////////////////////////////////////////////////
//
// The paths changed since the last take are added to paszDest, each once;
// *pbLost, if given, says whether changes were lost since (then compare
// every file held).  False if there were none and nothing was lost.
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
	for (i = 0; i < maszChanged.NumElements(); i++)
	{
		paszDest->Add(maszChanged.GetText(i));
	}
	bAny = maszChanged.NumElements() > 0;
	maszChanged.ReInit();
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


bool CDirectoryWatcher::IsRunning(void) { return mbRunning; }


//////////////////////////////////////////////////////////////////////////
//
// The platform says szName in szDirectory changed: its path is kept once
// until taken.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Changed(const char* szDirectory, const char* szName)
{
	CChars		szPath;
	CFileUtil	cFileUtil;

	szPath.Init(szDirectory);
	cFileUtil.AppendToPath(&szPath, szName);
	mcMutex.Lock();
	maszChanged.AddIfUnique(szPath.Text());
	mcMutex.Unlock();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The platform lost changes, or a folder couldn't be watched.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Lost(void)
{
	mcMutex.Lock();
	mbLost = true;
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
// files compared), then it waits for a folder to change or to be woken
// with more, until it is stopped.  Every folder is let go as it stops.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::Run(void)
{
	CArrayChars						aszWatch;
	CArrayChars						aszUnwatch;
	CArrayDirectoryWatcherCompares	apsCompares;
	SDirectoryWatcherCompare*		psCompare;
	SDirectoryWatched*				psWatched;
	bool							bStop;
	size							i;

	aszWatch.Init();
	aszUnwatch.Init();
	apsCompares.Init();
	for (;;)
	{
		TakeRequests(&aszWatch, &aszUnwatch, &apsCompares, &bStop);
		if (bStop)
		{
			break;
		}

		for (i = 0; i < aszUnwatch.NumElements(); i++)
		{
			RemoveWatched(aszUnwatch.GetText(i));
		}
		for (i = 0; i < aszWatch.NumElements(); i++)
		{
			AddWatched(aszWatch.GetText(i));
		}
		mcMutex.Lock();
		muiWatched = mapcWatched.NumElements();
		mcMutex.Unlock();

		for (i = 0; i < apsCompares.NumElements(); i++)
		{
			psCompare = *apsCompares.Get(i);
			MakeCompare(psCompare);
			KillDirectoryWatcherCompare(psCompare);
			free(psCompare);
		}
		apsCompares.ReInit();
		aszWatch.ReInit();
		aszUnwatch.ReInit();

		if (!WaitNative())
		{
			Lost();
			break;
		}
	}

	for (i = 0; i < apsCompares.NumElements(); i++)
	{
		psCompare = *apsCompares.Get(i);
		KillDirectoryWatcherCompare(psCompare);
		free(psCompare);
	}
	for (i = 0; i < mapcWatched.NumElements(); i++)
	{
		psWatched = *mapcWatched.Get(i);
		UnwatchNative(psWatched);
		psWatched->szDirectory.Kill();
		free(psWatched);
	}
	mapcWatched.ReInit();
	apsCompares.Kill();
	aszUnwatch.Kill();
	aszWatch.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the user's thread asked for since the last look, moved to the
// thread's own arrays.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::TakeRequests(CArrayChars* paszWatch, CArrayChars* paszUnwatch, CArrayDirectoryWatcherCompares* papsCompares, bool* pbStop)
{
	size	i;

	mcMutex.Lock();
	for (i = 0; i < maszToWatch.NumElements(); i++)
	{
		paszWatch->Add(maszToWatch.GetText(i));
	}
	for (i = 0; i < maszToUnwatch.NumElements(); i++)
	{
		paszUnwatch->Add(maszToUnwatch.GetText(i));
	}
	for (i = 0; i < mapsCompares.NumElements(); i++)
	{
		papsCompares->Add(*mapsCompares.Get(i));
	}
	maszToWatch.ReInit();
	maszToUnwatch.ReInit();
	mapsCompares.ReInit();
	*pbStop = mbStop;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Each file whose stamp isn't the one it was given is a changed path.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::MakeCompare(SDirectoryWatcherCompare* psCompare)
{
	CArrayChars	aszChanged;
	SFileStamp	sStamp;
	size		i;

	aszChanged.Init();
	for (i = 0; i < psCompare->uiFiles; i++)
	{
		ReadFileStamp(psCompare->aszFiles.GetText(i), &sStamp);
		if (!sStamp.Equals(&psCompare->asStamps[i]))
		{
			aszChanged.Add(psCompare->aszFiles.GetText(i));
		}
	}

	mcMutex.Lock();
	for (i = 0; i < aszChanged.NumElements(); i++)
	{
		maszChanged.AddIfUnique(aszChanged.GetText(i));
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
// user is told to compare.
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
