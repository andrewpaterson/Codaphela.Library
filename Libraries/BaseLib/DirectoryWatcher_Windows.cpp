#ifdef _WIN32
#include <stdlib.h>
#include <string.h>
#include "WindowsHeaders.h"
#include "PointerFunctions.h"
#include "ConstructorCall.h"
#include "DirectoryWatcher.h"


#define DIRECTORY_WATCHER_WAKE_KEY		0	//A completion with no folder: the thread is woken to look at what it was asked.
#define DIRECTORY_WATCHER_NOTIFY		(FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_CREATION)


//A folder's directory handle and the read Windows is filling.  It outlives the folder's SDirectoryWatched when the
//read is still pending as the folder is let go: closing the handle completes the read, cancelled, and only then is
//this freed (so Windows never writes into freed memory).
struct SWindowsWatched
{
	HANDLE		hDirectory;
	OVERLAPPED	sOverlapped;
	CChars		szDirectory;
	uint8*		puiBuffer;
	DWORD		uiBufferSize;
	bool		bPending;		//A read is issued and hasn't completed.
	bool		bClosing;		//Let go: freed when its read completes.
};


//The thread's: the completion port every folder's reads complete to, and the folders let go whose reads are pending.
struct SWindowsWatcher
{
	HANDLE		hPort;
	size		uiClosing;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadFileStamp(const char* szFileName, SFileStamp* psDest)
{
	WIN32_FILE_ATTRIBUTE_DATA	sData;

	psDest->Init();
	if (!GetFileAttributesExA(szFileName, GetFileExInfoStandard, &sData))
	{
		return false;
	}
	psDest->iSize = (int64)(((uint64)sData.nFileSizeHigh << 32) | (uint64)sData.nFileSizeLow);
	psDest->iWritten = (int64)(((uint64)sData.ftLastWriteTime.dwHighDateTime << 32) | (uint64)sData.ftLastWriteTime.dwLowDateTime);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FreeWindowsWatched(SWindowsWatched* psNative)
{
	if (psNative->hDirectory != INVALID_HANDLE_VALUE)
	{
		CloseHandle(psNative->hDirectory);
	}
	psNative->szDirectory.Kill();
	SafeFree(psNative->puiBuffer);
	free(psNative);
}


//////////////////////////////////////////////////////////////////////////
//
// The folder's next notifications are read into its buffer, completing
// to the port.  False if Windows wouldn't.
//
//////////////////////////////////////////////////////////////////////////
static bool IssueWindowsRead(SWindowsWatched* psNative)
{
	BOOL	bIssued;

	memset(&psNative->sOverlapped, 0, sizeof(OVERLAPPED));
	bIssued = ReadDirectoryChangesW(psNative->hDirectory, psNative->puiBuffer, psNative->uiBufferSize, FALSE, DIRECTORY_WATCHER_NOTIFY, NULL, &psNative->sOverlapped, NULL);
	psNative->bPending = bIssued != FALSE;
	return psNative->bPending;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::StartNative(void)
{
	SWindowsWatcher*	psWatcher;
	HANDLE				hPort;

	hPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
	if (hPort == NULL)
	{
		return false;
	}
	psWatcher = NewMalloc<SWindowsWatcher>();
	psWatcher->hPort = hPort;
	psWatcher->uiClosing = 0;
	mpvNative = psWatcher;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// After the thread has stopped (it let every folder go): the reads still
// pending are waited for, as they complete cancelled, then the port is
// closed.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::StopNative(void)
{
	SWindowsWatcher*	psWatcher;
	SWindowsWatched*	psNative;
	DWORD				uiBytes;
	ULONG_PTR			uiKey;
	OVERLAPPED*			psOverlapped;
	BOOL				bDone;

	psWatcher = (SWindowsWatcher*)mpvNative;
	if (psWatcher == NULL)
	{
		return;
	}
	while (psWatcher->uiClosing > 0)
	{
		bDone = GetQueuedCompletionStatus(psWatcher->hPort, &uiBytes, &uiKey, &psOverlapped, 1000);
		if (!bDone && (psOverlapped == NULL))
		{
			//Nothing came in a second: a read that never completes isn't waited for, and its memory is kept.
			break;
		}
		if (uiKey != DIRECTORY_WATCHER_WAKE_KEY)
		{
			psNative = (SWindowsWatched*)uiKey;
			if (psNative->bClosing)
			{
				FreeWindowsWatched(psNative);
				psWatcher->uiClosing--;
			}
		}
	}
	CloseHandle(psWatcher->hPort);
	free(psWatcher);
	mpvNative = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::WakeNative(void)
{
	SWindowsWatcher*	psWatcher;

	psWatcher = (SWindowsWatcher*)mpvNative;
	if (psWatcher)
	{
		PostQueuedCompletionStatus(psWatcher->hPort, 0, DIRECTORY_WATCHER_WAKE_KEY, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for a folder's read to complete, or to be woken.  A read's
// notifications are told as changed paths and the folder read again; a
// read that completed with nothing in it overflowed its buffer, so its
// changes were lost.  False if the port failed.
//
//////////////////////////////////////////////////////////////////////////
bool CDirectoryWatcher::WaitNative(void)
{
	SWindowsWatcher*			psWatcher;
	SWindowsWatched*			psNative;
	DWORD						uiBytes;
	ULONG_PTR					uiKey;
	OVERLAPPED*					psOverlapped;
	BOOL						bDone;
	FILE_NOTIFY_INFORMATION*	psInfo;
	uint8*						puiNext;
	char						szName[MAX_PATH * 4];
	int							iLength;

	psWatcher = (SWindowsWatcher*)mpvNative;
	bDone = GetQueuedCompletionStatus(psWatcher->hPort, &uiBytes, &uiKey, &psOverlapped, INFINITE);
	if (!bDone && (psOverlapped == NULL))
	{
		return false;
	}
	if (uiKey == DIRECTORY_WATCHER_WAKE_KEY)
	{
		return true;
	}

	psNative = (SWindowsWatched*)uiKey;
	psNative->bPending = false;
	if (psNative->bClosing)
	{
		FreeWindowsWatched(psNative);
		psWatcher->uiClosing--;
		return true;
	}
	if (!bDone)
	{
		//The folder went away (deleted, its drive gone): its files' changes aren't seen any more.
		RemoveWatched(psNative->szDirectory.Text());
		Lost();
		return true;
	}

	if (uiBytes == 0)
	{
		Lost();
	}
	else
	{
		puiNext = psNative->puiBuffer;
		for (;;)
		{
			psInfo = (FILE_NOTIFY_INFORMATION*)puiNext;
			iLength = WideCharToMultiByte(CP_ACP, 0, psInfo->FileName, (int)(psInfo->FileNameLength / sizeof(WCHAR)), szName, (int)sizeof(szName) - 1, NULL, NULL);
			if (iLength > 0)
			{
				szName[iLength] = '\0';
				Changed(psNative->szDirectory.Text(), szName);
			}
			if (psInfo->NextEntryOffset == 0)
			{
				break;
			}
			puiNext += psInfo->NextEntryOffset;
		}
	}

	if (!IssueWindowsRead(psNative))
	{
		RemoveWatched(psNative->szDirectory.Text());
		Lost();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder opened for its notifications, its reads completing to the
// port, and the first read issued.  NULL if it couldn't be.
//
//////////////////////////////////////////////////////////////////////////
SDirectoryWatched* CDirectoryWatcher::WatchNative(const char* szDirectory)
{
	SWindowsWatcher*	psWatcher;
	SWindowsWatched*	psNative;
	SDirectoryWatched*	psWatched;
	HANDLE				hDirectory;

	psWatcher = (SWindowsWatcher*)mpvNative;
	hDirectory = CreateFileA(szDirectory, FILE_LIST_DIRECTORY, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, NULL);
	if (hDirectory == INVALID_HANDLE_VALUE)
	{
		return NULL;
	}

	psNative = NewMalloc<SWindowsWatched>();
	psNative->hDirectory = hDirectory;
	psNative->szDirectory.Init(szDirectory);
	psNative->uiBufferSize = (DWORD)muiBufferSize;
	psNative->puiBuffer = (uint8*)malloc(muiBufferSize);
	psNative->bPending = false;
	psNative->bClosing = false;
	if ((CreateIoCompletionPort(hDirectory, psWatcher->hPort, (ULONG_PTR)psNative, 0) == NULL) || !IssueWindowsRead(psNative))
	{
		FreeWindowsWatched(psNative);
		return NULL;
	}

	psWatched = NewMalloc<SDirectoryWatched>();
	psWatched->szDirectory.Init(szDirectory);
	psWatched->pvNative = psNative;
	return psWatched;
}


//////////////////////////////////////////////////////////////////////////
//
// The folder's handle is closed, which completes its pending read,
// cancelled: the read's memory is freed when it does.
//
//////////////////////////////////////////////////////////////////////////
void CDirectoryWatcher::UnwatchNative(SDirectoryWatched* psWatched)
{
	SWindowsWatcher*	psWatcher;
	SWindowsWatched*	psNative;

	psWatcher = (SWindowsWatcher*)mpvNative;
	psNative = (SWindowsWatched*)psWatched->pvNative;
	psWatched->pvNative = NULL;
	if (psNative->bPending)
	{
		psNative->bClosing = true;
		psWatcher->uiClosing++;
		CancelIoEx(psNative->hDirectory, NULL);
		CloseHandle(psNative->hDirectory);
		psNative->hDirectory = INVALID_HANDLE_VALUE;
	}
	else
	{
		FreeWindowsWatched(psNative);
	}
}


#endif // _WIN32
