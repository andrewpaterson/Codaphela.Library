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
#include "Mutex.h"


//The HCP65's kernal's threads (HCP65's Kernal/ThreadsPlan.txt T8): the mutex is a lock word at the start of maMutex,
//taken with an atomic exchange, a thread that finds it held sleeping on it in the kernal (KernalThreads_W65C816.h).
#define MutexWord(maMutex)	((volatile uint16*)(maMutex))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMutex::Init(void)
{
	*MutexWord(maMutex) = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMutex::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMutex::Lock(void)
{
	KernalWordLock(MutexWord(maMutex));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMutex::Unlock(void)
{
	KernalWordUnlock(MutexWord(maMutex));
}


#endif // __LIBC65__ && __HCP65_THREADS__

