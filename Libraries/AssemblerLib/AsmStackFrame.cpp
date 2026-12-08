/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "AsmStackFrame.h"


//////////////////////////////////////////////////////////////////////////
//
// The code at uiPCIn in eSpace, no register known.
//
//////////////////////////////////////////////////////////////////////////
void SAsmStackRegisters::Init(uint32 uiPCIn, EAsmStackSpace eSpace)
{
	uiPC = uiPCIn;
	uiSpace = (uint8)eSpace;
	uiKnown = 0;
	memset(auiValues, 0, sizeof(auiValues));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SAsmStackRegisters::Set(size uiRegister, uint64 uiValue)
{
	auiValues[uiRegister] = uiValue;
	uiKnown |= 1u << uiRegister;
}


void SAsmStackRegisters::Forget(size uiRegister) { uiKnown &= ~(1u << uiRegister); }
bool SAsmStackRegisters::IsKnown(size uiRegister) const { return (uiKnown & (1u << uiRegister)) != 0; }
uint64 SAsmStackRegisters::Get(size uiRegister) const { return auiValues[uiRegister]; }
uint32 SAsmStackRegisters::GetS(void) const { return (uint32)auiValues[ASM_DEBUG_S]; }


//////////////////////////////////////////////////////////////////////////
//
// The address whose source line the frame is at: the instruction it runs
// next for the innermost frame (the first of a walk), else its call's,
// just before where the call returns to.
//
//////////////////////////////////////////////////////////////////////////
uint32 SAsmStackFrame::GetLineAddress(void)
{
	return bInnermost ? uiPC : uiPC - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of the row's function: its inline's callee's, or its own.
// NULL for code the records don't describe.
//
//////////////////////////////////////////////////////////////////////////
const char* SAsmStackFrame::GetName(void)
{
	if (!psFunction)
	{
		return NULL;
	}
	return IsInline() ? pcRecords->GetInline(psFunction, (size)iInline)->szName.Text() : psFunction->szName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The inline just inside the row, whose call (szFile, uiLine) is the row's
// line; NULL when the row is the innermost of its call (its line is its
// line address's).
//
//////////////////////////////////////////////////////////////////////////
SAsmDebugInline* SAsmStackFrame::GetCalled(void)
{
	return (psFunction && (iCalled >= 0)) ? pcRecords->GetInline(psFunction, (size)iCalled) : NULL;
}


bool SAsmStackFrame::IsInline(void) { return iInline >= 0; }

