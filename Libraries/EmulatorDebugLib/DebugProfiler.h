/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela EmulatorDebugLib

Codaphela EmulatorDebugLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela EmulatorDebugLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela EmulatorDebugLib.  If not, see <http://www.gnu.org/licenses/>.
** ------------------------------------------------------------------------ **/
#ifndef __DEBUG_PROFILER_H__
#define __DEBUG_PROFILER_H__
#include "BaseLib/ArrayChar.h"
#include "AssemblerLib/AsmProfileCounter.h"


//An emulator's count of a program as it runs (DM_Profile): the program's functions and lines where it runs, read from
//what the debugger sent, and where to count (a breakpoint space and a process, as a message gives them).  A target
//that can profile is given it (CDebugTarget::SetProfiler) and feeds it every instruction it runs there (Record), each
//described from the processor (SAsmProfileStep: its cycles, S and the frame register before and after it, and its
//kind, from MicroprocessorLib: CFastW65C816::IsCall and the others, CFast65C64::IsCallOrJump and IsReturn).  End closes the calls still running and writes what was
//counted to send back (DM_ProfileCounts).
class CDebugProfiler
{
protected:
	CAsmProfileProgram		mcProgram;
	CAsmProfileCounts		mcCounts;
	CAsmProfileCounter		mcCounter;
	uint32					muiSpace;
	uint32					muiProcess;
	bool					mbCounting;

public:
	void		Init(void);
	void		Kill(void);

	bool		Start(void* pvProgram, size uiSize, uint32 uiSpace, uint32 uiProcess);
	bool		End(CArrayChar* pacCounts);
	void		Stop(void);

	bool		IsCounting(void) const;
	uint32		GetSpace(void) const;
	uint32		GetProcess(void) const;
	bool		IsCountedIn(uint32 uiSpace, uint32 uiProcess) const;

	void		Record(SAsmProfileStep* psStep);
};


//What a program or counts are written as for a message (their Write into memory), and read back.
bool WriteDebugProfileProgram(CAsmProfileProgram* pcProgram, CArrayChar* pacDest);
bool ReadDebugProfileProgram(CAsmProfileProgram* pcProgram, void* pvData, size uiSize);
bool WriteDebugProfileCounts(CAsmProfileCounts* pcCounts, CArrayChar* pacDest);
bool ReadDebugProfileCounts(CAsmProfileCounts* pcCounts, void* pvData, size uiSize);


#endif // __DEBUG_PROFILER_H__

