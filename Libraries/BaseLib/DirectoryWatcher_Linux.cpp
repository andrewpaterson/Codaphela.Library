#ifdef LINUX_GNU
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/inotify.h>
#include <sys/eventfd.h>
#include "ConstructorCall.h"
#include "DirectoryWatcher.h"


#define DIRECTORY_WATCHER_EVENTS	(IN_CREATE | IN_DELETE | IN_MODIFY | IN_CLOSE_WRITE | IN_MOVED_FROM | IN_MOVED_TO | IN_ATTRIB | IN_ONLYDIR)
#define DIRECTORY_WATCHER_READ		(64 * 1024)


//The thread's: the inotify descriptor every folder's watch is on, and the event descriptor that wakes the thread.
struct SLinuxWatcher
{
	int		iNotify;
	int		iWake;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadFileStamp(const char* szFileName, SFileStamp* psDest)
{
	struct stat	sStat;

	psDest->Init();
	if (stat(szFileName, &sStat) != 0)
	{
		return false;
	}
	psDest->iSize = (int64)sStat.st_size;
	psDest->iWritten = (int64)sStat.st_mtim.tv_sec * (int64)1000000000 + (int64)sStat.st_mtim.tv_nsec;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::StartNative(void)
{
	SLinuxWatcher*	psWatcher;
	int				iNotify;
	int				iWake;

	iNotify = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
	if (iNotify < 0)
	{
		return false;
	}
	iWake = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
	if (iWake < 0)
	{
		close(iNotify);
		return false;
	}
	psWatcher = NewMalloc<SLinuxWatcher>();
	psWatcher->iNotify = iNotify;
	psWatcher->iWake = iWake;
	mpvNative = psWatcher;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::StopNative(void)
{
	SLinuxWatcher*	psWatcher;

	psWatcher = (SLinuxWatcher*)mpvNative;
	if (psWatcher == NULL)
	{
		return;
	}
	close(psWatcher->iWake);
	close(psWatcher->iNotify);
	free(psWatcher);
	mpvNative = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::WakeNative(void)
{
	SLinuxWatcher*	psWatcher;
	uint64			uiOne;
	ssize_t			iWritten;

	psWatcher = (SLinuxWatcher*)mpvNative;
	if (psWatcher)
	{
		uiOne = 1;
		iWritten = write(psWatcher->iWake, &uiOne, sizeof(uiOne));
		(void)iWritten;  //A full counter has a wake waiting already.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for a watched folder's events, or to be woken.  An event names a
// changed path; the queue overflowing loses changes, and so does a folder
// going away, which isn't watched any more.  False if the descriptors
// failed.
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::WaitNative(void)
{
	SLinuxWatcher*				psWatcher;
	struct pollfd				asPoll[2];
	alignas(struct inotify_event) char	acBuffer[DIRECTORY_WATCHER_READ];
	ssize_t						iRead;
	char*						pcNext;
	struct inotify_event*		psEvent;
	SDirectoryWatched*			psWatched;
	uint64						uiCount;
	size						i;
	int							iReady;

	psWatcher = (SLinuxWatcher*)mpvNative;
	asPoll[0].fd = psWatcher->iNotify;
	asPoll[0].events = POLLIN;
	asPoll[0].revents = 0;
	asPoll[1].fd = psWatcher->iWake;
	asPoll[1].events = POLLIN;
	asPoll[1].revents = 0;
	iReady = poll(asPoll, 2, -1);
	if (iReady < 0)
	{
		return errno == EINTR;
	}

	if (asPoll[1].revents & POLLIN)
	{
		iRead = read(psWatcher->iWake, &uiCount, sizeof(uiCount));
		(void)iRead;
	}
	if ((asPoll[0].revents & POLLIN) == 0)
	{
		return true;
	}

	for (;;)
	{
		iRead = read(psWatcher->iNotify, acBuffer, sizeof(acBuffer));
		if (iRead <= 0)
		{
			break;
		}
		pcNext = acBuffer;
		while (pcNext < acBuffer + iRead)
		{
			psEvent = (struct inotify_event*)pcNext;
			if (psEvent->mask & IN_Q_OVERFLOW)
			{
				Lost();
			}
			else if ((psEvent->len > 0) && (psEvent->name[0] != '\0'))
			{
				for (i = 0; i < mapcWatched.NumElements(); i++)
				{
					psWatched = *mapcWatched.Get(i);
					if ((int)(intptr_t)psWatched->pvNative == psEvent->wd)
					{
						Changed(psWatched->szDirectory.Text(), psEvent->name);
						break;
					}
				}
			}
			else if (psEvent->mask & IN_IGNORED)
			{
				//The folder went away (deleted, its drive gone): its files' changes aren't seen any more.
				for (i = 0; i < mapcWatched.NumElements(); i++)
				{
					psWatched = *mapcWatched.Get(i);
					if ((int)(intptr_t)psWatched->pvNative == psEvent->wd)
					{
						RemoveWatched(psWatched->szDirectory.Text());
						Lost();
						break;
					}
				}
			}
			pcNext += sizeof(struct inotify_event) + psEvent->len;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A watch on the folder.  NULL if it couldn't be watched.
//
//////////////////////////////////////////////////////////////////////////
SDirectoryWatched* CDirectoryWatcher::WatchNative(const char* szDirectory)
{
	SLinuxWatcher*		psWatcher;
	SDirectoryWatched*	psWatched;
	int					iWatch;

	psWatcher = (SLinuxWatcher*)mpvNative;
	iWatch = inotify_add_watch(psWatcher->iNotify, szDirectory, DIRECTORY_WATCHER_EVENTS);
	if (iWatch < 0)
	{
		return NULL;
	}
	psWatched = NewMalloc<SDirectoryWatched>();
	psWatched->szDirectory.Init(szDirectory);
	psWatched->pvNative = (void*)(intptr_t)iWatch;
	return psWatched;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::UnwatchNative(SDirectoryWatched* psWatched)
{
	SLinuxWatcher*	psWatcher;

	psWatcher = (SLinuxWatcher*)mpvNative;
	inotify_rm_watch(psWatcher->iNotify, (int)(intptr_t)psWatched->pvNative);
	psWatched->pvNative = NULL;
}


#endif // LINUX_GNU
