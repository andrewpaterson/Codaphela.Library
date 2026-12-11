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
#ifdef __LIBC65__
#include "Timer.h"


//Libc65's (time.cpp): the HCP65 kernal's timer's ticks, 256 a second, 0 where there is no kernal.
extern "C" unsigned long	__TimeKernalTicks(void) noexcept;

#define TIMER_65_TICKS_PER_SECOND	256


//////////////////////////////////////////////////////////////////////////
//
// Milliseconds.  A program under the HCP65 kernal has its timer's ticks,
// 3.90625 ms each.  The 65C64, and a program with no kernal (the Lib65
// suites' on the simulator), have no clock, so no time passes.
//
//////////////////////////////////////////////////////////////////////////
int64 GetDebugTickCount()
{
	return ((int64)__TimeKernalTicks() * 1000) / TIMER_65_TICKS_PER_SECOND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 GetDebugMicroseconds()
{
	return ((int64)__TimeKernalTicks() * 1000000) / TIMER_65_TICKS_PER_SECOND;
}


#endif // __LIBC65__

