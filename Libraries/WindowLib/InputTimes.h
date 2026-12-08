/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __INPUT_TIMES_H__
#define __INPUT_TIMES_H__
#include "BaseLib/PrimitiveTypes.h"


//When input came, was given to the components, and when windows painted and presented, written a line each to the
//file WINDOWLIB_INPUT_TIMES names: "<microseconds> <what> <detail> <value>", the microseconds GetDebugMicroseconds's
//(QueryPerformanceCounter's on Windows, CLOCK_MONOTONIC's on Linux), so a driver injecting input in another process
//can time it on the same clock.  For WindowThreads.txt's measures (step 0); without the variable nothing is written.
//
//  raw      key <virtual key (X11: keycode) * 10 + 1 pressed, 0 let go>, or button <raw input's button flags (X11:
//           button * 10 + 1 or 0)>: the platform's input as it is read from the window's messages.
//  input    <source or chord> <1 pressed, 0 let go>: given to the window's focus (CWindow::Input).
//  paint    <window> <1 start, 0 end>: CWindow::Paint.
//  present  <how> 1, or putoff <how> 1: pixels put to the screen, or a present put off as no image was free.
//  wait     start <milliseconds, -1 forever>, end 0: the window's loop waiting for events.
//  tick     start 1, end 0: the window's tick.
//
//The lines are written to the file twice a second at most and when a window's loop ends, never flushed to the disk.
//Only the thread the windows run on records.
bool	InputTimesOn(void);
void	InputTimesRecord(const char* szWhat, const char* szDetail, int64 iValue);
void	InputTimesFlush(void);


#endif // __INPUT_TIMES_H__
