/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#if !defined(__LIBC65__) || defined(__HCP65_THREADS__)
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/Chars.h"
#include "BaseLib/NativeThread.h"
#include "BaseObject.h"
#include "Objects.h"
#include "PointerObject.h"
#include "ObjectsThreads.h"


//One of a thread's stack pointers, and the object it points at.
struct SThreadStackFrom
{
	CPointer*			pcPointer;
	CEmbeddedObject*	pcObject;
};


typedef CArrayTemplate<SThreadStackFrom>	CArrayThreadStackFrom;


#define OBJECTS_CACHE_LINE	64

//How many times a thread that would read waits for a writer before it takes the lock itself.
#define OBJECTS_READER_TRIES	4


//What is kept for a thread that uses objects while the locking is on: what it reads by, with nothing else on its
//cache line, and the stack froms it keeps itself (the home thread keeps none).
struct SObjectsThread
{
	SObjectsReader			sReader;
	char					acRestOfLine[OBJECTS_CACHE_LINE - sizeof(SObjectsReader)];
	CArrayThreadStackFrom	asStackFroms;
	int						iThread;
	bool					bKeeping;	//Counted in giObjectsThreadsKeeping.
	bool					bMarked;	//The home thread has marked its ways in (ObjectsThreadsMarkWaysIn)...
	int32					iWaysInMarked;	//...at this.
	void*					pvAllocated;
};


typedef CArrayTemplatePtr<SObjectsThread>	CArrayObjectsThreadPtr;


lsize									guiObjectsThreads = 0;
int32									giObjectsThreadsKeeping = 0;
OBJECTS_PER_THREAD SObjectsReader*		gpsObjectsReader = NULL;

static CArrayObjectsThreadPtr			gapsObjectsThreads;			//Every thread's, the home thread's among them.  Initialised while the locking is on.
static bool								gbObjectsReaders = false;	//Threads may read: the locking is on.  Changed by the home thread while it is the only one.

static OBJECTS_PER_THREAD SObjectsThread*	gpsObjectsThread = NULL;	//The running thread's, NULL if it has none.


//////////////////////////////////////////////////////////////////////////
//
// The running thread's, on a cache line boundary, and in with every thread's.
//
//////////////////////////////////////////////////////////////////////////
static SObjectsThread* ObjectsThreadNew(bool bHome)
{
	SObjectsThread*		psThread;
	void*				pvAllocated;

	pvAllocated = malloc(sizeof(SObjectsThread) + OBJECTS_CACHE_LINE);
	psThread = (SObjectsThread*)(((ptr)pvAllocated + OBJECTS_CACHE_LINE) & ~(ptr)(OBJECTS_CACHE_LINE - 1));
	psThread->pvAllocated = pvAllocated;
	psThread->sReader.iReading = 0;
	psThread->sReader.bHome = bHome;
	psThread->sReader.iReads = 0;
	psThread->sReader.iLocks = 0;
	psThread->asStackFroms.Init();
	psThread->iThread = CurrentThreadId();
	psThread->bKeeping = false;
	psThread->bMarked = false;
	psThread->iWaysInMarked = 0;

	gapsObjectsThreads.Add(psThread);
	gpsObjectsThread = psThread;
	gpsObjectsReader = &psThread->sReader;
	return psThread;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ObjectsThreadFree(SObjectsThread* psThread)
{
	if (psThread->bKeeping)
	{
		AtomicAdd(&giObjectsThreadsKeeping, -1);
	}
	gapsObjectsThreads.RemoveAt(gapsObjectsThreads.Find(psThread), false);
	psThread->asStackFroms.Kill();
	free(psThread->pvAllocated);
	gpsObjectsThread = NULL;
	gpsObjectsReader = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsThreadsAddHome(void)
{
	gapsObjectsThreads.Init();
	gbObjectsReaders = true;
	ObjectsThreadNew(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsThreadsRemoveHome(void)
{
	ObjectsThreadFree(gpsObjectsThread);
	gapsObjectsThreads.Kill();
	gbObjectsReaders = false;
}


//////////////////////////////////////////////////////////////////////////
//
// With the lock.  Once every other thread's flag has been seen down none is reading, nor will be until this thread
// lets the lock go: one that would read sees the lock held first.  A reader's flag is up for a few instructions,
// unless its thread has been put aside in the middle of them, which is what the yield is for.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsWriteBegins(void)
{
	SObjectsThread*		psThread;
	size				uiSpins;
	size				i;

	if (!gbObjectsReaders)
	{
		return;
	}

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = gapsObjectsThreads.GetPtr(i);
		uiSpins = 0;
		while (AtomicLoad(&psThread->sReader.iReading) != 0)
		{
			uiSpins++;
			if (uiSpins < 2000)
			{
				AtomicPause();
			}
			else
			{
				ThreadYield();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The thread set its flag and then saw the lock held.  It waits for the lock to be let go and tries again as a
// reader, a few times: a reader needs the lock free for two looks, a writer for one, and writers that follow each
// other closely leave a reader waiting for good (one thread making and freeing objects in a loop held up another
// that only copied pointers for minutes).  After that it stops trying to read and takes the lock, which it gets as
// soon as any writer would.  It doesn't wait at all if the lock is its own.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsReadBeginsAfterWriter(SObjectsReader* psReader)
{
	size	uiTries;

	for (uiTries = 0; uiTries < OBJECTS_READER_TRIES; uiTries++)
	{
		AtomicStore(&psReader->iReading, 0);
		if (gcObjectsLock.IsLockedByThisThread())
		{
			return false;
		}
		gcObjectsLock.WaitWhileLocked();
		AtomicExchange(&psReader->iReading, 1);
		if (!gcObjectsLock.IsLocked())
		{
			return true;
		}
	}
	AtomicStore(&psReader->iReading, 0);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsThreadsAdd(void)
{
	ObjectsThreadNew(false);
	AtomicStoreSize(&guiObjectsThreads, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A stack from the thread still keeps is of a pointer it hasn't let go of.  Each is let go of for it, as killing
// its object would: the pointer is made NULL, and what it alone held is freed.
//
//////////////////////////////////////////////////////////////////////////
size ObjectsThreadsRemove(void)
{
	SObjectsThread*		psThread;
	SThreadStackFrom	sFrom;
	size				uiStackFroms;

	psThread = gpsObjectsThread;
	if ((psThread == NULL) || psThread->sReader.bHome)
	{
		return 0;
	}

	uiStackFroms = psThread->asStackFroms.NumElements();
	while (psThread->asStackFroms.NumElements() > 0)
	{
		psThread->asStackFroms.Pop(&sFrom);
		sFrom.pcPointer->UnsafeClearObject();
		sFrom.pcObject->GetObjectsOrDefault()->FromRemoved(sFrom.pcObject, false);
	}

	ObjectsThreadFree(psThread);
	AtomicStoreSize(&guiObjectsThreads, (gapsObjectsThreads.NumElements() > 1) ? 1 : 0);
	return uiStackFroms;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ObjectsThreadsNum(void)
{
	return (guiObjectsThreads != 0) ? (gapsObjectsThreads.NumElements() - 1) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsThreadLocked(void)
{
	SObjectsReader*		psReader;

	if (gpsObjectsThread != NULL)
	{
		psReader = &gpsObjectsThread->sReader;
		AtomicStore(&psReader->iLocks, psReader->iLocks + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 ObjectsThreadWaysIn(SObjectsThread* psThread)
{
	return AtomicLoad(&psThread->sReader.iReads) + AtomicLoad(&psThread->sReader.iLocks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ObjectsThreadsNumWaysIn(void)
{
	return (gpsObjectsThread != NULL) ? (size)ObjectsThreadWaysIn(gpsObjectsThread) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// With the lock, by the home thread: every other thread's ways in now.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsThreadsMarkWaysIn(void)
{
	SObjectsThread*		psThread;
	size				i;

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = gapsObjectsThreads.GetPtr(i);
		if (psThread != gpsObjectsThread)
		{
			psThread->iWaysInMarked = ObjectsThreadWaysIn(psThread);
			psThread->bMarked = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With the lock, by the home thread.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsThreadsAllInSinceMark(void)
{
	SObjectsThread*		psThread;
	size				i;

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = gapsObjectsThreads.GetPtr(i);
		if ((psThread != gpsObjectsThread) && psThread->bMarked && (ObjectsThreadWaysIn(psThread) == psThread->iWaysInMarked))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By a writer or, of an object it has seen attached to the root, a reader: it is the running thread's own table.  A
// worker's own objects keep their froms themselves: the tables are for main objects attached to the main root.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE bool ThreadStackFromAddInside(CEmbeddedObject* pcObject, CPointer* ppPointer)
{
	SObjectsThread*		psThread;
	SThreadStackFrom*	psFrom;

	psThread = gpsObjectsThread;
	if ((psThread == NULL) || psThread->sReader.bHome || !pcObject->IsAttachedToRoot() || pcObject->IsThreadsOwn())
	{
		return false;
	}

	psFrom = psThread->asStackFroms.Add();
	psFrom->pcPointer = ppPointer;
	psFrom->pcObject = pcObject;
	if (!psThread->bKeeping)
	{
		psThread->bKeeping = true;
		AtomicAdd(&giObjectsThreadsKeeping, 1);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The uiThread'th registered thread if it keeps stack froms, NULL if it keeps none.  One that is counted as keeping
// them and has none left is uncounted: it counts itself again when it next keeps one.
//
//////////////////////////////////////////////////////////////////////////
static SObjectsThread* ObjectsThreadKeeping(size uiThread)
{
	SObjectsThread*		psThread;

	psThread = gapsObjectsThreads.GetPtr(uiThread);
	if (!psThread->bKeeping)
	{
		return NULL;
	}
	if (psThread->asStackFroms.NumElements() == 0)
	{
		psThread->bKeeping = false;
		AtomicAdd(&giObjectsThreadsKeeping, -1);
		return NULL;
	}
	return psThread;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes ppPointer's from of pcObject out of the thread's, if it is one of them: the last looked at first.  What was
// last takes its place.  Matched on both: a pointer pointed from one object at another has a from of each for a while
// (PointToInside adds the new before it takes off the old), and it is the old one that goes.
//
//////////////////////////////////////////////////////////////////////////
static bool ObjectsThreadRemoveStackFrom(SObjectsThread* psThread, CEmbeddedObject* pcObject, CPointer* ppPointer)
{
	SThreadStackFrom*	pasFroms;
	size				i;

	pasFroms = psThread->asStackFroms.GetData();
	i = psThread->asStackFroms.NumElements();
	while (i > 0)
	{
		i--;
		if ((pasFroms[i].pcPointer == ppPointer) && (pasFroms[i].pcObject == pcObject))
		{
			psThread->asStackFroms.RemoveAt(i, false);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// By a writer or a reader: it is the running thread's own table.
//
// This and the other questions of the tables about one object pass over a worker's own objects, which keep their
// froms themselves (ThreadStackFromAddInside) and are the worker's alone: it asks about them without the lock.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE bool ThreadStackFromRemoveInside(CEmbeddedObject* pcObject, CPointer* ppPointer)
{
	SObjectsThread*		psThread;

	if (pcObject->IsThreadsOwn())
	{
		return false;
	}

	psThread = gpsObjectsThread;
	return (psThread != NULL) && ObjectsThreadRemoveStackFrom(psThread, pcObject, ppPointer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE bool ThreadStackFromRemoveAnywhereInside(CEmbeddedObject* pcObject, CPointer* ppPointer)
{
	SObjectsThread*		psThread;
	size				i;

	if (pcObject->IsThreadsOwn())
	{
		return false;
	}

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if ((psThread != NULL) && ObjectsThreadRemoveStackFrom(psThread, pcObject, ppPointer))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the thread's stack froms are of pcObject.  With bAny, 1 at the first found.
//
//////////////////////////////////////////////////////////////////////////
static size ObjectsThreadNumStackFroms(SObjectsThread* psThread, CEmbeddedObject* pcObject, bool bAny)
{
	SThreadStackFrom*	pasFroms;
	size				uiNumFroms;
	size				uiNum;
	size				i;

	pasFroms = psThread->asStackFroms.GetData();
	uiNumFroms = psThread->asStackFroms.NumElements();
	uiNum = 0;
	for (i = 0; i < uiNumFroms; i++)
	{
		if (pasFroms[i].pcObject == pcObject)
		{
			uiNum++;
			if (bAny)
			{
				break;
			}
		}
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE bool ThreadStackFromsHasInside(CEmbeddedObject* pcObject)
{
	SObjectsThread*		psThread;
	size				i;

	if (pcObject->IsThreadsOwn())
	{
		return false;
	}

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if ((psThread != NULL) && (ObjectsThreadNumStackFroms(psThread, pcObject, true) != 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE size ThreadStackFromsNumInside(CEmbeddedObject* pcObject)
{
	SObjectsThread*		psThread;
	size				uiNum;
	size				i;

	if (pcObject->IsThreadsOwn())
	{
		return 0;
	}

	uiNum = 0;
	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if (psThread != NULL)
		{
			uiNum += ObjectsThreadNumStackFroms(psThread, pcObject, false);
		}
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE bool ThreadStackFromsHasOnAnotherThreadInside(CEmbeddedObject* pcObject)
{
	SObjectsThread*		psThread;
	size				i;

	if (pcObject->IsThreadsOwn())
	{
		return false;
	}

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if ((psThread != NULL) && (psThread != gpsObjectsThread) && (ObjectsThreadNumStackFroms(psThread, pcObject, true) != 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE size ThreadStackFromsNumOnOtherThreadsInside(void)
{
	SObjectsThread*		psThread;
	size				uiNum;
	size				i;

	uiNum = 0;
	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if ((psThread != NULL) && (psThread != gpsObjectsThread))
		{
			uiNum += psThread->asStackFroms.NumElements();
		}
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
// The pointers are other threads': each is on its thread's stack, and is changed here as the home thread's are
// changed where they are, by whichever thread is freeing or loading the object.
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE size ThreadStackFromsClearInside(CEmbeddedObject* pcObject)
{
	SObjectsThread*		psThread;
	SThreadStackFrom*	pasFroms;
	size				uiNum;
	size				i;
	size				j;

	if (pcObject->IsThreadsOwn())
	{
		return 0;
	}

	uiNum = 0;
	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if (psThread == NULL)
		{
			continue;
		}
		pasFroms = psThread->asStackFroms.GetData();
		j = psThread->asStackFroms.NumElements();
		while (j > 0)
		{
			j--;
			if (pasFroms[j].pcObject == pcObject)
			{
				pasFroms[j].pcPointer->UnsafeClearObject();
				psThread->asStackFroms.RemoveAt(j, false);
				pasFroms = psThread->asStackFroms.GetData();
				uiNum++;
			}
		}
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE size ThreadStackFromsRemapInside(CEmbeddedObject* pcOld, CEmbeddedObject* pcNew, bool bPoint)
{
	SObjectsThread*		psThread;
	SThreadStackFrom*	pasFroms;
	size				uiNumFroms;
	size				uiNum;
	size				i;
	size				j;

	if (pcOld->IsThreadsOwn())
	{
		return 0;
	}

	uiNum = 0;
	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if (psThread == NULL)
		{
			continue;
		}
		pasFroms = psThread->asStackFroms.GetData();
		uiNumFroms = psThread->asStackFroms.NumElements();
		for (j = 0; j < uiNumFroms; j++)
		{
			if (pasFroms[j].pcObject == pcOld)
			{
				if (bPoint)
				{
					pasFroms[j].pcPointer->UnsafePointTo(pcNew);
				}
				pasFroms[j].pcObject = pcNew;
				uiNum++;
			}
		}
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void ThreadStackFromsPointInside(CEmbeddedObject* pcObject)
{
	SObjectsThread*		psThread;
	SThreadStackFrom*	pasFroms;
	size				uiNumFroms;
	size				i;
	size				j;

	if (pcObject->IsThreadsOwn())
	{
		return;
	}

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = ObjectsThreadKeeping(i);
		if (psThread == NULL)
		{
			continue;
		}
		pasFroms = psThread->asStackFroms.GetData();
		uiNumFroms = psThread->asStackFroms.NumElements();
		for (j = 0; j < uiNumFroms; j++)
		{
			if (pasFroms[j].pcObject == pcObject)
			{
				pasFroms[j].pcPointer->UnsafePointTo(pcObject);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void ThreadStackFromsAddressesInside(CArrayVoidPtr* papvAddresses)
{
	SObjectsThread*		psThread;
	size				i;
	size				j;

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = gapsObjectsThreads.GetPtr(i);
		for (j = 0; j < psThread->asStackFroms.NumElements(); j++)
		{
			papvAddresses->Add(psThread->asStackFroms.Get(j)->pcPointer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE void ThreadStackFromsPrintInside(CChars* psz, bool bPointerMemory)
{
	SObjectsThread*		psThread;
	SThreadStackFrom*	psFrom;
	size				i;
	size				j;

	for (i = 0; i < gapsObjectsThreads.NumElements(); i++)
	{
		psThread = gapsObjectsThreads.GetPtr(i);
		for (j = 0; j < psThread->asStackFroms.NumElements(); j++)
		{
			psFrom = psThread->asStackFroms.Get(j);
			if (bPointerMemory)
			{
				psz->AppendPointer(psFrom->pcPointer);
				psz->Append(" ");
			}
			psz->Append(j);
			psz->Append(": Pointer [");
			psFrom->pcObject->PrintObject(psz);
			psz->Append("] kept by thread ");
			psz->Append(psThread->iThread);
			psz->AppendNewLine();
		}
	}
}


#endif // !__LIBC65__ || __HCP65_THREADS__

