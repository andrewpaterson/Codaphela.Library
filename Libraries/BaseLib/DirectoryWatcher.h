#ifndef __DIRECTORY_WATCHER_H__
#define __DIRECTORY_WATCHER_H__
#include "PrimitiveTypes.h"
#include "Chars.h"
#include "ArrayChars.h"
#include "ArrayTemplatePtr.h"
#include "HashSetString.h"
#include "HashMapString.h"
#include "Mutex.h"
#include "NativeThread.h"
#include "ThreadRole.h"


THREAD_NAME(DirectoryWatcher);	//The thread waiting for a CDirectoryWatcher's folders to change, CDirectoryWatcher::mcThread.


//A file's size and when it was last written, to tell whether it changed.
struct SFileStamp
{
	int64	iSize;			//FILE_STAMP_MISSING if there is no file.
	int64	iWritten;		//The platform's own count from its own epoch; only compared, never shown.

	void	Init(void);
	bool	Equals(SFileStamp* psOther);
	bool	Exists(void);
};


#define FILE_STAMP_MISSING	-1


bool	ReadFileStamp(const char* szFileName, SFileStamp* psDest);	//False, and the stamp missing, if no file is there.


//A folder the thread watches.
struct SDirectoryWatched
{
	CChars	szDirectory;
	void*	pvNative;		//The platform's: Windows' directory handle, read and buffer; Linux's watch descriptor.
};


typedef CArrayTemplatePtr<SDirectoryWatched>							CArrayDirectoryWatched;
typedef CHashSetString<SArrayNaturalSize, SHashOfFileName>				CDirectoryWatcherPaths;
typedef CHashMapString<SFileStamp, SArrayNaturalSize, SHashOfFileName>	CDirectoryWatcherStamps;


void UpdateFileStamps(CDirectoryWatcherStamps* pcStamps, CArrayChars* paszFiles, bool bAll);


//Watches folders for their files changing, on a thread of its own.
//Facility: Paths and files
//Design page: Docs/libraries/baselib/files.md
class CDirectoryWatcher
{
protected:
	CMutex					mcMutex;			//Over the requests, the changes and the counts; not the thread's own.
	THREAD_ROLE(DirectoryWatcher);
	CNativeThread			mcThread;
	//noinspection LockConsistency: made before the thread starts (Init) and freed after it is joined (Kill); the thread only reads it.
	void*					mpvNative;			//The platform's: the completion port or the inotify descriptor, and what wakes the thread.
	bool					mbRunning;			//The user's: Init started the thread.

	CArrayDirectoryWatched	mapcWatched;		//The thread's: the folders it watches.
	CDirectoryWatcherStamps	mcTracked;			//The thread's: the files tracked and their stamps.

	CArrayChars				maszToWatch;		//Asked for and not yet watched.
	CArrayChars				maszToUnwatch;		//Asked to stop and not yet stopped.
	CArrayChars				maszToTrack;		//The files to track from now on, while mbTrackAsked.
	bool					mbTrackAsked;
	bool					mbCompareAsked;
	CDirectoryWatcherPaths	mcChanged;			//Changed paths, each once, until taken.
	bool					mbLost;				//Changes were lost since the last take.
	bool					mbStop;				//The thread is to stop.
	bool					mbFailed;			//The wait failed, and the thread has ended.
	lsize					muiBufferSize;		//Bytes of each folder's notification buffer (Windows); 64KB is past a 16 bit size.
	size					muiWatched;			//How many folders the thread watches, for the user to ask.
	size					muiTracked;			//And how many files it tracks.
	size					muiCompares;		//How many compares it has made, so the user can wait for one.

public:
	bool					Init(void);
	bool					Init(lsize uiBufferSize);
	void					Kill(void);

	void					Watch(const char* szDirectory);
	void					Unwatch(const char* szDirectory);
	void					Track(CArrayChars* paszFiles);
	void					CompareTracked(void);

	bool					TakeChanges(CArrayChars* paszDest, bool* pbLost);
	size					NumWatched(void);
	size					NumTracked(void);
	size					NumCompares(void);
	bool					IsRunning(void);

	//The thread's and the platform's.
	void					Changed(const char* szDirectory, const char* szName);
	void					Lost(void);

protected:
	static void				ThreadFunction(void* pvWatcher);
	void					Run(void);
	bool					TakeRequests(CArrayChars* paszWatch, CArrayChars* paszUnwatch, CArrayChars* paszTrack, bool* pbTrack, bool* pbCompare);
	void					TrackFiles(CArrayChars* paszFiles);
	void					CompareFiles(void);
	SDirectoryWatched*		FindWatched(const char* szDirectory, size* puiIndex);
	void					AddWatched(const char* szDirectory);
	void					RemoveWatched(const char* szDirectory);

	//The platform's: DirectoryWatcher_Windows.cpp and DirectoryWatcher_Linux.cpp.
	bool					StartNative(void);
	void					StopNative(void);
	void					WakeNative(void);
	bool					WaitNative(void);
	SDirectoryWatched*		WatchNative(const char* szDirectory);
	void					UnwatchNative(SDirectoryWatched* psWatched);
};


#endif // __DIRECTORY_WATCHER_H__
