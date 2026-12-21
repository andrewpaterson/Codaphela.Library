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
#ifndef __DEBUG_OUTPUT_H__
#define __DEBUG_OUTPUT_H__

//EngineError is for a message a break follows: built with GCC it goes to stderr, unbuffered, so a run the break ends
//still shows it (EngineOutput's standard output may keep it back).


#ifdef _MSC_VER
#include "WindowsHeaders.h"
#define EngineOutput(p)	OutputDebugString(p)
#define EngineError(p)	OutputDebugString(p)
#endif // _MSC_VER


#ifdef WIN_GNU_32
#include <stdio.h>
#define EngineOutput(p)	printf("%s", p)
#define EngineError(p)	fputs(p, stderr)
#endif // WIN_GNU_32


#ifdef LINUX_GNU
#include <stdio.h>
#define EngineOutput(p)	printf("%s", p)
#define EngineError(p)	fputs(p, stderr)
#endif // LINUX_GNU


#ifdef __LIBC65__
//The 65C64 and W65C816 have nowhere to send debug output: it is dropped (and nothing it would need is linked).
#define EngineOutput(p)
#define EngineError(p)
#endif // __LIBC65__


#endif // __DEBUG_OUTPUT_H__

