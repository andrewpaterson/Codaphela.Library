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
#ifndef __KERNAL_THREADS_W65C816_H__
#define __KERNAL_THREADS_W65C816_H__
#if defined(__LIBC65__) && defined(__HCP65_THREADS__)
#include <atomic>
#include "PrimitiveTypes.h"


//BaseLib's threads on the HCP65's kernal (the *_W65C816.cpp files: CNativeThread, CMutex, CConditionVariable and
//CSharedMutex), in a program built with the threads define, __HCP65_THREADS__ (HCP65's Kernal/ThreadsPlan.txt T8;
//without it the *_65C64.cpp files' one thread is BaseLib's on the W65C816 too).  The kernal's calls are HCP65's UserLib's
//(HCP65User.h), which every program the kernal runs links; BaseLib doesn't include it, as CommonLibraries builds without
//HCP65 beside it, so the few it uses are declared here as HCP65User.h declares them.
typedef void* (*KernalThreadEntry)(void* pvArgument);

extern "C" uint16	KernalStartThread(KernalThreadEntry fEntry, void* pvArgument, uint16 uiStackSize, uint16* puiThread);
extern "C" uint16	KernalWaitForThread(uint16 uiThread, uint32 uiTicks, void** ppvResult);
extern "C" uint16	KernalLetGoThread(uint16 uiThread);
extern "C" uint16	KernalThreadID(void);
extern "C" uint16	KernalSleep(uint32 uiTicks);
extern "C" void		KernalYield(void) noexcept;
extern "C" uint16	KernalWaitOnAddress(volatile uint16* puiWord, uint16 uiValue, uint32 uiTicks) noexcept;
extern "C" uint16	KernalWakeAddress(volatile uint16* puiWord, uint16 uiCount) noexcept;

#define KERNAL_THREADS_SUCCESS			0				//KERNAL_RESULT_SUCCESS.
#define KERNAL_THREADS_WAIT_FOREVER		0xFFFFFFFF		//KERNAL_WAIT_FOREVER.
#define KERNAL_THREADS_TICKS_PER_SECOND	256				//KERNAL_TICKS_PER_SECOND.
#define KERNAL_THREADS_WAKE_ALL			0xFFFF

//A thread's stack.  The kernal puts every thread's in the program's bank 0, with its copy of the thread_local data
//(LogString's scratch pad its most), so the 16KB it gives one that asks for none leaves room for three; BaseLib's tests
//start eight, and with 4KB stacks only seven fit.  3KB holds BaseLib's own work.
#define KERNAL_THREADS_STACK_SIZE		0x0C00


//A lock word (a futex): 0 free, 1 held, 2 held and waited for.  Taken with an atomic compare and exchange (Libc65's
//<atomic>, which holds the interrupts off); a thread finding it held marks it 2 and sleeps on it until the holder's
//unlock wakes one.  Not recursive.
inline void KernalWordLock(volatile uint16* puiWord)
{
	uint16	uiOld;

	uiOld = 0;
	if (std::__AtomicAccess<uint16>::CompareExchange(puiWord, uiOld, 1))
	{
		return;
	}
	if (uiOld != 2)
	{
		uiOld = std::__AtomicAccess<uint16>::Exchange(puiWord, 2);
	}
	while (uiOld != 0)
	{
		KernalWaitOnAddress(puiWord, 2, KERNAL_THREADS_WAIT_FOREVER);
		uiOld = std::__AtomicAccess<uint16>::Exchange(puiWord, 2);
	}
}


inline void KernalWordUnlock(volatile uint16* puiWord)
{
	if (std::__AtomicAccess<uint16>::Exchange(puiWord, 0) == 2)
	{
		KernalWakeAddress(puiWord, 1);
	}
}


//A word threads sleep on until it changes (a condition variable's): what it holds, read before the caller lets go of
//whatever it waits under, so that a change made after is seen by the kernal's look and isn't missed.
inline uint16 KernalWordSequence(volatile uint16* puiWord)
{
	return std::__AtomicAccess<uint16>::Load(puiWord);
}


inline void KernalWordWait(volatile uint16* puiWord, uint16 uiSequence)
{
	KernalWaitOnAddress(puiWord, uiSequence, KERNAL_THREADS_WAIT_FOREVER);
}


inline void KernalWordWake(volatile uint16* puiWord, uint16 uiCount)
{
	std::__AtomicAccess<uint16>::Fetch(puiWord, 1, 0);
	KernalWakeAddress(puiWord, uiCount);
}


#endif // __LIBC65__ && __HCP65_THREADS__
#endif // __KERNAL_THREADS_W65C816_H__
