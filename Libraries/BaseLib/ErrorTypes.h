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
#ifndef __ERROR_TYPES_H__
#define __ERROR_TYPES_H__


#if (true == -1)
#error True must have a value of 1
#endif


enum ETristate
{
	TRITRUE	= true,
	TRIFALSE = false,
	//-2 and -1 (as 0xfffffffe and 0xffffffff were in an int enum): an int holds them, so it is an int on the W65C816 too.
	TRIGNORED = -2,
	TRIERROR = -1
};


//A macro that tests its answer more than once keeps it in a variable of its own block, so it is asked for once.
#define InvertTrueAndFalse(p)			if (p == TRITRUE) { p = TRIFALSE; } else if (p == TRIFALSE) { p = TRITRUE; } 
#define ReturnOnErrorBreakOnFalse(p)	{ ETristate eMacroAnswer = p; if (eMacroAnswer == TRIERROR) { return TRIERROR; } else if (eMacroAnswer == TRIFALSE) { break; } }
#define ReturnOnErrorBreakOnTrue(p)		{ ETristate eMacroAnswer = p; if (eMacroAnswer == TRIERROR) { return TRIERROR; } else if (eMacroAnswer == TRITRUE) { break; } }
#define ReturnOnErrorAndFalse(p)		{ ETristate eMacroAnswer = p; if ((eMacroAnswer == TRIERROR) || (eMacroAnswer == TRIFALSE)) { return eMacroAnswer; } }
#define ReturnOnErrorAndTrue(p)			{ ETristate eMacroAnswer = p; if ((eMacroAnswer == TRIERROR) || (eMacroAnswer == TRITRUE)) { return eMacroAnswer; } }
#define ReturnOnError(p)				if ((p) == TRIERROR) { return TRIERROR; }
#define ReturnOnFalse(p)				if ((p) == TRIFALSE) { return TRIFALSE; }
#define ReturnOnTrue(p)					if ((p) == TRITRUE)  { return TRITRUE; }
#define ReturnErrorOnFalse(p)			if ((p) == TRIFALSE) { return TRIERROR; }
#define ReturnNullOnFalse(p)			if ((p) == TRIFALSE) { return NULL; }
#define ReturnFalseOnError(p)			if ((p) == TRIERROR) { return TRIFALSE; }
#define ReturnFalseOnErrorAndFalse(p)	{ ETristate eMacroAnswer = p; if ((eMacroAnswer == TRIERROR) || (eMacroAnswer == TRIFALSE)) { return TRIFALSE; } }
#define ReturnErrorOnErrorAndFalse(p)	{ ETristate eMacroAnswer = p; if ((eMacroAnswer == TRIERROR) || (eMacroAnswer == TRIFALSE)) { return TRIERROR; } }
#define BreakOnErrorAndFalse(p)			if ((p) != TRITRUE) { break; }
#define BreakOnError(p)					if ((p) == TRIERROR) { break; }
#define BreakOnFalse(p)					if ((p) == TRIFALSE) { break; }
#define BreakOnTrue(p)					if ((p) == TRITRUE) { break; }
#define ContinueOnTrue(p)				if ((p) == TRITRUE) { continue; }
#define ContinueOnTrueReturnOnError(p)	{ ETristate eMacroAnswer = p; if ((eMacroAnswer == TRITRUE)) { continue; } else if ((eMacroAnswer == TRIERROR)) { return TRIERROR; } }
ETristate Negate(ETristate tristate);
ETristate Fix(ETristate tristate);
bool NotTrue(ETristate tristate);

//Not specifically ETristate related but errors nonetheless.
#define ReturnZeroOnZero(p)				if ((p) == 0)  { return 0; }
#define ReturnMinusOneOnMinusOne(p)		if ((p) == -1)  { return -1; }


#endif // __ERROR_TYPES_H__

