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
#include <stdlib.h>
#include "Logger.h"
#include "NativeThread.h"


//The HCP65's kernal's threads: maThread holds the kernal's ID of the thread.
#define ThreadID(maThread)	(*(uint16*)(maThread))


//The running thread's ID, 0 until it has asked the kernal for it: a kernal call costs thousands of cycles, and a
//recursive lock asks each time it is taken.
static thread_local int	giCurrentThreadId;


//////////////////////////////////////////////////////////////////////////
//
// The kernal's entry: runs the thread's function, freeing its start.
//
//////////////////////////////////////////////////////////////////////////
static void* NativeThreadEntry(void* pvStart)
{
	RunNativeThreadStart((SNativeThreadStart*)pvStart);
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeThread::Init(void)
{
	ThreadID(maThread) = 0;
	mbStarted = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeThread::Kill(void)
{
	if (mbStarted)
	{
		gcLogger.Error2(__METHOD__, " Thread was not joined or detached.", NULL);
	}
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The thread's stack is uiStackSize bytes of the program's bank 0, or
// KERNAL_THREADS_STACK_SIZE's if 0:
// the kernal rounds it up to 256 bytes.
//
//////////////////////////////////////////////////////////////////////////
bool CNativeThread::Start(NativeThreadFunction fFunction, void* pvData, size uiStackSize)
{
	SNativeThreadStart*	psStart;
	uint16				uiThread;
	uint16				uiResult;

	if (mbStarted)
	{
		return gcLogger.Error2(__METHOD__, " The thread is started already and hasn't been joined or detached.", NULL);
	}

	if (uiStackSize == 0)
	{
		uiStackSize = KERNAL_THREADS_STACK_SIZE;
	}
	else if (uiStackSize > 0xFFFF)
	{
		return gcLogger.Error2(__METHOD__, " A stack of [", IntToString((uint32)uiStackSize), "] bytes is more than bank 0.", NULL);
	}

	psStart = NewNativeThreadStart(fFunction, pvData);
	uiResult = KernalStartThread(NativeThreadEntry, psStart, (uint16)uiStackSize, &uiThread);
	if (uiResult != KERNAL_THREADS_SUCCESS)
	{
		free(psStart);
		return gcLogger.Error2(__METHOD__, " KernalStartThread failed [", IntToString(uiResult), "].", NULL);
	}

	ThreadID(maThread) = uiThread;
	mbStarted = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeThread::Join(void)
{
	void*	pvResult;

	if (mbStarted)
	{
		KernalWaitForThread(ThreadID(maThread), KERNAL_THREADS_WAIT_FOREVER, &pvResult);
		ThreadID(maThread) = 0;
		mbStarted = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNativeThread::Detach(void)
{
	if (mbStarted)
	{
		KernalLetGoThread(ThreadID(maThread));
		ThreadID(maThread) = 0;
		mbStarted = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ThreadYield(void)
{
	KernalYield();
}


//////////////////////////////////////////////////////////////////////////
//
// The kernal sleeps in its timer's ticks: a sleep of any milliseconds is
// at least one.
//
//////////////////////////////////////////////////////////////////////////
void ThreadSleep(int iMilliseconds)
{
	uint32	uiTicks;

	if (iMilliseconds <= 0)
	{
		KernalYield();
		return;
	}
	uiTicks = ((uint32)iMilliseconds * KERNAL_THREADS_TICKS_PER_SECOND + 999) / 1000;
	KernalSleep(uiTicks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int NumHardwareThreads(void)
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The kernal's ID of the thread: main's is the program's, never 0.
//
//////////////////////////////////////////////////////////////////////////
int CurrentThreadId(void)
{
	if (giCurrentThreadId == 0)
	{
		giCurrentThreadId = KernalThreadID();
	}
	return giCurrentThreadId;
}


#endif // __LIBC65__ && __HCP65_THREADS__

