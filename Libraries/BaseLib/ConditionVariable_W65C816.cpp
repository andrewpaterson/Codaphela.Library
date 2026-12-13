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
#include "ConditionVariable.h"


//The HCP65's kernal's threads (HCP65's Kernal/ThreadsPlan.txt T8): the condition variable is a word at the start of
//maCondition that every wake adds one to.  A waiter reads it before it unlocks the mutex and sleeps while it still
//holds that, so a wake that comes between the unlock and the sleep has changed it and the sleep returns at once.
#define ConditionWord(maCondition)	((volatile uint16*)(maCondition))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CConditionVariable::Init(void)
{
	*ConditionWord(maCondition) = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CConditionVariable::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CConditionVariable::Wait(CMutex* pcMutex)
{
	uint16	uiSequence;

	uiSequence = KernalWordSequence(ConditionWord(maCondition));
	pcMutex->Unlock();
	KernalWordWait(ConditionWord(maCondition), uiSequence);
	pcMutex->Lock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CConditionVariable::WakeOne(void)
{
	KernalWordWake(ConditionWord(maCondition), 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CConditionVariable::WakeAll(void)
{
	KernalWordWake(ConditionWord(maCondition), KERNAL_THREADS_WAKE_ALL);
}


#endif // __LIBC65__ && __HCP65_THREADS__

