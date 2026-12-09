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

** ------------------------------------------------------------------------ **/
#ifndef __LIBC65__
#include "BaseLib/Atomic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/RecursiveLock.h"
#include "Objects.h"
#include "ObjectsLock.h"
#include "ObjectsThreads.h"
#include "ObjectsWorker.h"
#include "StackPointers.h"


bool						gbObjectsLocking = false;

//Spinning: it is held for a few instructions at a time, thousands of times a second.  A mutex that is fought over
//puts its waiters to sleep, which measured twenty times slower than one thread doing all the work.
CRecursiveSpinLock			gcObjectsLock;

static int					giObjectsHomeThread = 0;	//0 until ObjectsInit.
int32						giObjectsFreesWaiting = 0;
static int32				giObjectsThreadErrors = 0;

//Whether the running thread may use objects: it is the home thread, or has registered.
static thread_local bool	gbObjectsThread = false;

//How many Free()s the running thread is inside (a Free() frees other objects).
static thread_local int		giObjectsFrees = 0;

//How many ways into its own object system (a worker's) the running thread is inside.
static OBJECTS_PER_THREAD int	giObjectsOwnDepth = 0;

#ifdef OBJECTS_THREAD_CHECKS
OBJECTS_PER_THREAD int			giObjectsFieldsLocks = 0;
#endif // OBJECTS_THREAD_CHECKS


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsHomeThread(bool bHome)
{
	giObjectsHomeThread = bHome ? CurrentThreadId() : 0;
	gbObjectsThread = bHome;
}


//////////////////////////////////////////////////////////////////////////
//
// Switches the locking on or off.  Only the home thread can, between its own uses of objects, and it can't switch it
// off while another thread is registered.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsLocking(bool bLocking)
{
	if (CurrentThreadId() != giObjectsHomeThread)
	{
		return gcLogger.Error2(__METHOD__, " The locking of objects is switched on and off by the thread that called ObjectsInit.", NULL);
	}
	if (gcObjectsLock.IsLockedByThisThread())
	{
		return gcLogger.Error2(__METHOD__, " The locking of objects can't be switched from inside the object system (a Free or an Init).", NULL);
	}
	if (!bLocking && (ObjectsNumThreads() > 0))
	{
		return gcLogger.Error2(__METHOD__, " The locking of objects can't be switched off while [", SizeToString(ObjectsNumThreads()), "] other threads are registered.", NULL);
	}

	if (bLocking && !gbObjectsLocking)
	{
		//Threads read (level 2) unless pointing a pointer at an object can save the object.
		ObjectsThreadsAddHome(!gcObjects.IsWriteThrough());
	}
	else if (!bLocking && gbObjectsLocking)
	{
		//What the threads left to be freed is freed while there is still a lock to free it under, the forwarding hollows
		//too: no other thread is registered.
		gcObjects.Collect();
		gcObjects.FreeForwarders();
		ObjectsThreadsRemoveHome();
	}
	gbObjectsLocking = bLocking;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// With the locking off there is one thread, which is the home thread whatever its number.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsIsHomeThread(void)
{
	return !gbObjectsLocking || (CurrentThreadId() == giObjectsHomeThread);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsFreesWaiting(bool bWaiting)
{
	AtomicStore(&giObjectsFreesWaiting, bWaiting ? 1 : 0);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsObjectsLocking(void)
{
	return gbObjectsLocking;
}


//////////////////////////////////////////////////////////////////////////
//
// The running thread is going to use objects.  The home thread has switched the locking on already.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsThreadInit(void)
{
	if (!gbObjectsLocking)
	{
		return gcLogger.Error2(__METHOD__, " The locking of objects is off: the thread that called ObjectsInit switches it on (ObjectsLocking) before another thread registers.", NULL);
	}
	if (gbObjectsThread)
	{
		return gcLogger.Error2(__METHOD__, " The thread is registered already.", NULL);
	}

	gbObjectsThread = true;
	ObjectsLock();
	ObjectsThreadsAdd();
	ObjectsUnlock();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The running thread is going to make objects of its own: it registers,
// and OMalloc, ONMalloc and ORoot on it then go to an object system of its
// own (ObjectsWorker.h).
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsWorkerInit(void)
{
	if (!ObjectsThreadInit())
	{
		return false;
	}
	return ObjectsWorkerOwnInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The running thread has finished with objects.  It should hold no Ptr.  Those it kept the froms of itself are let
// go of for it, and it is said; those kept on their objects (of objects that weren't attached to the root) keep their
// objects for good, which a Debug build, which counts them, says too.  A worker's own object system goes, with what
// is left in it (its pointers into it are cleared).  False if it wasn't registered or still held some.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsThreadKill(void)
{
	size	uiStackPointers;

	if (!gbObjectsThread || (CurrentThreadId() == giObjectsHomeThread))
	{
		return gcLogger.Error2(__METHOD__, " The thread is not registered.", NULL);
	}

	uiStackPointers = ObjectsWorkerOwnKill();

	ObjectsLock();
	uiStackPointers += gcStackPointers.NumOnThread(CurrentThreadId());
	uiStackPointers += ObjectsThreadsRemove();
	ObjectsUnlock();
	gbObjectsThread = false;

	if (uiStackPointers > 0)
	{
		return gcLogger.Error2(__METHOD__, " The thread still holds [", SizeToString(uiStackPointers), "] stack pointers to objects.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ObjectsNumThreads(void)
{
	size	uiThreads;

	gcObjectsLock.Lock();
	uiThreads = ObjectsThreadsNum();
	gcObjectsLock.Unlock();
	return uiThreads;
}


//////////////////////////////////////////////////////////////////////////
//
// A thread that hasn't registered is told so (each time: it is a mistake in the program, not something to live
// with) and locks all the same, so that what it does is at least done alone.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsLock(void)
{
	if (!gbObjectsThread)
	{
		AtomicAdd(&giObjectsThreadErrors, 1);
		gcLogger.Error2(__METHOD__, " A thread that has not called ObjectsThreadInit is using objects.", NULL);
	}
#ifdef OBJECTS_THREAD_CHECKS
	if (giObjectsFieldsLocks > 0)
	{
		ObjectsFieldsLockComesIn();
	}
#endif // OBJECTS_THREAD_CHECKS
	gcObjectsLock.Lock();
	if (gcObjectsLock.Depth() == 1)
	{
		ObjectsThreadLocked();
		ObjectsWriteBegins();

		//The home thread, coming in from outside, first frees what the other threads have found dead.
		if ((giObjectsFreesWaiting != 0) && (CurrentThreadId() == giObjectsHomeThread))
		{
			gcObjects.Collect();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE int ObjectsEnterFor(const CObjects* pcObjects)
{
	if ((pcObjects != NULL) && (pcObjects == gpcObjectsOwn))
	{
		ObjectsOwnEnters();
		return OBJECTS_HELD_OWN;
	}
	ObjectsLock();
	return OBJECTS_HELD_LOCK;
}


//////////////////////////////////////////////////////////////////////////
//
// An object in no object system (on the stack, say) is the main one's
// business, as anything else is.  GetObjectsThisIn only reads (it isn't
// const as GetEmbeddingContainer isn't).
//
//////////////////////////////////////////////////////////////////////////
NO_INLINE int ObjectsEnterForObject(const CEmbeddedObject* pcObject)
{
	return ObjectsEnterFor(((CEmbeddedObject*)pcObject)->GetObjectsThisIn());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsLeave(int iHeld)
{
	if (iHeld == OBJECTS_HELD_LOCK)
	{
		ObjectsUnlock();
	}
	else
	{
		ObjectsOwnLeaves();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How deep the running thread is in its own object system: inside it as a
// lock holder is in the main one, for OBJECTS_INSIDE.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsOwnEnters(void)
{
	giObjectsOwnDepth++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsOwnLeaves(void)
{
	giObjectsOwnDepth--;
}


//////////////////////////////////////////////////////////////////////////
//
// A way in was reached with the locking off (a Debug build asks).  That is right for the home thread alone: any
// other thread is racing it.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsNotLocking(void)
{
	if (!gbObjectsThread && (giObjectsHomeThread != 0))
	{
		AtomicAdd(&giObjectsThreadErrors, 1);
		gcLogger.Error2(__METHOD__, " A thread other than the one that called ObjectsInit is using objects, and the locking of objects is off (ObjectsLocking).", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsUnlock(void)
{
	gcObjectsLock.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsIsLockedByThisThread(void)
{
	return gcObjectsLock.IsLockedByThisThread();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsIsInside(void)
{
	return gcObjectsLock.IsLockedByThisThread() || ObjectsIsReading() || (giObjectsOwnDepth > 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsFreeBegins(void)
{
	giObjectsFrees++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ObjectsFreeEnds(void)
{
	giObjectsFrees--;
}


//////////////////////////////////////////////////////////////////////////
//
// For where a class takes a lock of its own.  A Free() runs with the object system's lock held, so a lock taken
// inside one is taken after it; any thread that holds that lock and then uses an object takes them the other way
// round, and the two stop for good.  Only a Debug build counts the Free()s: elsewhere this is always true.
//
//////////////////////////////////////////////////////////////////////////
bool ObjectsAssertNoFree(const char* szMethod)
{
	if (giObjectsFrees > 0)
	{
		return gcLogger.Error2(szMethod, " was reached from inside an object's Free(), which runs with the object system's lock held.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szMethod is the object system's own machinery and was reached with the lock not held: the way in that led to it
// is missing its OBJECTS_WRITE or OBJECTS_READ.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsNotInside(const char* szMethod)
{
	AtomicAdd(&giObjectsThreadErrors, 1);
	gcLogger.Error2(szMethod, " was reached without the object system's lock held.", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ObjectsNumWaysIn(void)
{
	return ObjectsThreadsNumWaysIn();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectsFieldsLock::Init(void)
{
	mcMutex.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectsFieldsLock::Kill(void)
{
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectsFieldsLock::Lock(void)
{
	mcMutex.Lock();
#ifdef OBJECTS_THREAD_CHECKS
	giObjectsFieldsLocks++;
#endif // OBJECTS_THREAD_CHECKS
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectsFieldsLock::Unlock(void)
{
#ifdef OBJECTS_THREAD_CHECKS
	giObjectsFieldsLocks--;
#endif // OBJECTS_THREAD_CHECKS
	mcMutex.Unlock();
}


#ifdef OBJECTS_THREAD_CHECKS
//////////////////////////////////////////////////////////////////////////
//
// The running thread holds a CObjectsFieldsLock and is coming into the object system.  From inside it (a Save, which
// takes its class's lock under the object system's, coming back in) that's right; from outside, a flush holding the
// object system's lock could be waiting in a Save for the class's lock, and the two would never move.
//
//////////////////////////////////////////////////////////////////////////
void ObjectsFieldsLockComesIn(void)
{
	if (!gcObjectsLock.IsLockedByThisThread())
	{
		AtomicAdd(&giObjectsThreadErrors, 1);
		gcLogger.Error2(__METHOD__, " A thread holding a CObjectsFieldsLock is using objects: a flush waiting in a Save for that lock would wait for it for good.", NULL);
	}
}
#endif // OBJECTS_THREAD_CHECKS


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ObjectsNumThreadErrors(void)
{
	return (size)AtomicLoad(&giObjectsThreadErrors);
}


#endif // !__LIBC65__

