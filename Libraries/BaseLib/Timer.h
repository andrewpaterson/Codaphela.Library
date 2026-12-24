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
#ifndef __TIMER_H__
#define __TIMER_H__
#include "Chars.h"


//A stopwatch in milliseconds, updated once a frame.
//Facility: Logging and time
//Design page: Docs/libraries/baselib/threads.md
class CTimer
{
private:
	int64	miStart;
	int64	miStart2;
	int64	miUpdateMicroseconds;  //When the last update was, on GetDebugMicroseconds' clock.

public:
	int64	miTotalTime;  //Time in milliseconds since the timer was intialised/reset.
	int64	miUpdateTime;  //Time in milliseconds since the last update function.
	float	mfTotalTime;
	float	mfUpdateTime;
	float	mfUpdatesPerSecond;

	void	Init(void);
	void	Update(void);
	void	Reset(void);
	void	Kill(void);

	float	GetUpdateTimeInSeconds(void) const;
	float	GetTotalTimeInSeconds(void) const;

	int64	GetUpdateTimeInMillieconds(void) const;
	int64	GetTotalTimeInMillieconds(void) const;

};


extern CTimer	gcTimer;


//Milliseconds from the platform's clock (Timer_Windows.cpp, Timer_Linux.cpp or Timer_65C64.cpp).
int64 GetDebugTickCount(void);

//Microseconds from the same clock, for timing what takes less than a millisecond.
int64 GetDebugMicroseconds(void);


#endif // __TIMER_H__

