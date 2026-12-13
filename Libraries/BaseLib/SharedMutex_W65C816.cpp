/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#if defined(__LIBC65__) && defined(__HCP65_THREADS__)
#include "KernalThreads_W65C816.h"
#include "SharedMutex.h"


//The HCP65's kernal's threads (HCP65's Kernal/ThreadsPlan.txt T8): the shared mutex's counts in maMutex, read and
//changed under its own lock word, and a word its waiters sleep on, which every release that may let one in changes.
//A thread waiting to hold it alone stops later shared holds being taken, as Windows' and Linux's do.
struct SSharedMutexW65C816
{
	uint16	uiLock;			//KernalWordLock's word, over the rest.
	uint16	uiReaders;		//The threads holding it shared.
	uint16	uiWriter;		//1 while a thread holds it alone.
	uint16	uiWriters;		//The threads waiting to hold it alone.
	uint16	uiSequence;		//What the waiters sleep on (KernalWordWait).
};

#define SharedMutexOf(maMutex)	((volatile SSharedMutexW65C816*)(maMutex))


//////////////////////////////////////////////////////////////////////////
//
// Called with psMutex's lock held: lets it go and sleeps until a release
// changes the sequence, then takes the lock again.
//
//////////////////////////////////////////////////////////////////////////
static void SharedMutexWait(volatile SSharedMutexW65C816* psMutex)
{
	uint16	uiSequence;

	uiSequence = KernalWordSequence(&psMutex->uiSequence);
	KernalWordUnlock(&psMutex->uiLock);
	KernalWordWait(&psMutex->uiSequence, uiSequence);
	KernalWordLock(&psMutex->uiLock);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMutex::Init(void)
{
	volatile SSharedMutexW65C816*	psMutex;

	psMutex = SharedMutexOf(maMutex);
	psMutex->uiLock = 0;
	psMutex->uiReaders = 0;
	psMutex->uiWriter = 0;
	psMutex->uiWriters = 0;
	psMutex->uiSequence = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMutex::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMutex::Lock(void)
{
	volatile SSharedMutexW65C816*	psMutex;

	psMutex = SharedMutexOf(maMutex);
	KernalWordLock(&psMutex->uiLock);
	psMutex->uiWriters++;
	while ((psMutex->uiWriter != 0) || (psMutex->uiReaders != 0))
	{
		SharedMutexWait(psMutex);
	}
	psMutex->uiWriters--;
	psMutex->uiWriter = 1;
	KernalWordUnlock(&psMutex->uiLock);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMutex::Unlock(void)
{
	volatile SSharedMutexW65C816*	psMutex;

	psMutex = SharedMutexOf(maMutex);
	KernalWordLock(&psMutex->uiLock);
	psMutex->uiWriter = 0;
	KernalWordUnlock(&psMutex->uiLock);
	KernalWordWake(&psMutex->uiSequence, KERNAL_THREADS_WAKE_ALL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMutex::LockShared(void)
{
	volatile SSharedMutexW65C816*	psMutex;

	psMutex = SharedMutexOf(maMutex);
	KernalWordLock(&psMutex->uiLock);
	while ((psMutex->uiWriter != 0) || (psMutex->uiWriters != 0))
	{
		SharedMutexWait(psMutex);
	}
	psMutex->uiReaders++;
	KernalWordUnlock(&psMutex->uiLock);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSharedMutex::UnlockShared(void)
{
	volatile SSharedMutexW65C816*	psMutex;
	bool							bLast;

	psMutex = SharedMutexOf(maMutex);
	KernalWordLock(&psMutex->uiLock);
	psMutex->uiReaders--;
	bLast = psMutex->uiReaders == 0;
	KernalWordUnlock(&psMutex->uiLock);
	if (bLast)
	{
		KernalWordWake(&psMutex->uiSequence, KERNAL_THREADS_WAKE_ALL);
	}
}


#endif // __LIBC65__ && __HCP65_THREADS__

