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
#include <string.h>
#include "DebugTarget.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SetDebugRegister(SDebugRegister* psDest, const char* szName, uint8 uiBits, EDebugRegisterKind eKind, const char* szFlags)
{
	memset(psDest, 0, sizeof(SDebugRegister));
	strncpy(psDest->szName, szName, DEBUG_REGISTER_NAME_SIZE - 1);
	psDest->uiBits = uiBits;
	psDest->uiKind = (uint8)eKind;
	strncpy(psDest->szFlags, szFlags, DEBUG_REGISTER_FLAGS_SIZE - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ClampDebugMemory(uint32 uiAddress, size uiSize, uint32 uiMemorySize)
{
	if (uiAddress >= uiMemorySize)
	{
		return 0;
	}
	if (uiSize > uiMemorySize - uiAddress)
	{
		return uiMemorySize - uiAddress;
	}
	return uiSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size DecodeDebugInstructions(CDebugTarget* pcTarget, uint32 uiAddress, size uiCount, SDebugInstruction* asDest)
{
	CDebugDecoder*	pcDecoder;

	pcDecoder = pcTarget->GetDecoder();
	if (pcDecoder == NULL)
	{
		return 0;
	}
	return pcDecoder->Decode(pcTarget, uiAddress, uiCount, asDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void StartDebugInstruction(SDebugInstruction* psDest, CDebugTarget* pcTarget, uint32 uiAddress, size uiLength)
{
	memset(psDest, 0, sizeof(SDebugInstruction));
	if (uiLength > DEBUG_INSTRUCTION_BYTES)
	{
		uiLength = DEBUG_INSTRUCTION_BYTES;
	}
	psDest->uiAddress = uiAddress;
	psDest->uiLength = (uint8)uiLength;
	psDest->uiKind = DI_Other;
	pcTarget->PeekMemory(uiAddress, psDest->auiBytes, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// One breakpoint space unless the target has more.
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::NumBreakpointSpaces(void) const
{
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The name a debugger chooses the space by ("Kernel"); the only space of
// a target with one has none.
//
//////////////////////////////////////////////////////////////////////////
const char* CDebugTarget::GetBreakpointSpaceName(size uiSpace)
{
	return "";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBreakpoints* CDebugTarget::GetSpaceBreakpoints(size uiSpace)
{
	return (uiSpace == 0) ? GetBreakpoints() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A target without processes has no process's breakpoints.
//
//////////////////////////////////////////////////////////////////////////
CBreakpoints* CDebugTarget::GetProcessBreakpoints(size uiSpace, uint32 uiProcess)
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every space's breakpoints (and its processes', for a target with
// processes).
//
//////////////////////////////////////////////////////////////////////////
void CDebugTarget::ClearBreakpoints(void)
{
	size	i;

	for (i = 0; i < NumBreakpointSpaces(); i++)
	{
		GetSpaceBreakpoints(i)->Clear();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugTarget::EnableAllBreakpoints(bool bEnabled)
{
	size	i;

	for (i = 0; i < NumBreakpointSpaces(); i++)
	{
		GetSpaceBreakpoints(i)->EnableAll(bEnabled);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A breakpoint space's data watches, NULL (as here) if the target can't
// watch memory.
//
//////////////////////////////////////////////////////////////////////////
CDataWatches* CDebugTarget::GetSpaceWatches(size uiSpace)
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// After the server changed the watches: the processor looks again.
//
//////////////////////////////////////////////////////////////////////////
void CDebugTarget::WatchesChanged(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The last Run or Step's watched access, NULL if the target can't watch.
//
//////////////////////////////////////////////////////////////////////////
const SDataWatchHit* CDebugTarget::GetWatchHit(void) const
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the byte at uiAddress in space uiSpace (as process uiProcess sees
// it there) is seen in another space, if it is.  A target with one
// memory has no aliases.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::GetWatchAlias(size uiSpace, uint32 uiProcess, uint32 uiAddress, size* puiAliasSpace, uint32* puiAlias)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The spaces that have watches: the breakpoint spaces, then any that are
// only aliases (as here, none).
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::NumWatchSpaces(void) const
{
	return NumBreakpointSpaces();
}


//////////////////////////////////////////////////////////////////////////
//
// The last Run or Step's watched access in a space other than the one the
// processor is in (one only of aliases, NumWatchSpaces), and that space;
// NULL (as here) if none.
//
//////////////////////////////////////////////////////////////////////////
const SDataWatchHit* CDebugTarget::GetOtherWatchHit(size* puiSpace) const
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether where an alias is (GetWatchAlias) may have changed since this was
// last asked.  A target whose aliases don't move: never.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::TakeWatchAliasesChanged(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::CanWatch(void)
{
	return GetSpaceWatches(0) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the last Run or Step made a watched access, in the processor's
// space or another (GetOtherWatchHit).
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::IsAtWatch(void) const
{
	const SDataWatchHit*	psHit;
	size					uiSpace;

	psHit = GetWatchHit();
	if ((psHit != NULL) && psHit->bHit)
	{
		return true;
	}
	psHit = GetOtherWatchHit(&uiSpace);
	return (psHit != NULL) && psHit->bHit;
}


//////////////////////////////////////////////////////////////////////////
//
// A bare processor runs no processes.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::HasProcesses(void) const							{ return false; }
size CDebugTarget::NumProcesses(void) const							{ return 0; }
bool CDebugTarget::GetProcess(size uiIndex, SDebugProcess* psDest)	{ return false; }
void CDebugTarget::WatchEvents(bool bWatch)						{ }
bool CDebugTarget::TakeProcessEvent(EDebugProcessEvent* peEvent, SDebugProcess* psDest)	{ return false; }
bool CDebugTarget::TakeBreak(SDebugProcess* psProcess, uint32* puiAddress)	{ return false; }


//////////////////////////////////////////////////////////////////////////
//
// Nor loads modules.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::HasModules(void) const								{ return false; }
size CDebugTarget::NumModules(void) const								{ return 0; }
bool CDebugTarget::GetModule(size uiIndex, SDebugModule* psDest)	{ return false; }
bool CDebugTarget::TakeModuleEvent(EDebugModuleEvent* peEvent, SDebugModule* psDest)	{ return false; }


//////////////////////////////////////////////////////////////////////////
//
// Nor runs threads.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::HasThreads(void) const								{ return false; }
uint32 CDebugTarget::GetCurrentThread(void) const						{ return DEBUG_THREAD_ANY; }
size CDebugTarget::NumThreads(uint32 uiProcess)						{ return 0; }
bool CDebugTarget::GetThread(uint32 uiProcess, size uiIndex, SDebugThread* psDest)	{ return false; }


//////////////////////////////////////////////////////////////////////////
//
// The breakpoint space the processor is in (DEBUG_SPACE_ANY or its index
// plus one), the process, and the process whose memory user mode's is: a
// bare processor has none of them.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugTarget::GetCurrentSpace(void) const						{ return DEBUG_SPACE_ANY; }
uint32 CDebugTarget::GetCurrentProcess(void) const					{ return DEBUG_PROCESS_ANY; }
uint32 CDebugTarget::GetUserProcess(void) const						{ return DEBUG_PROCESS_ANY; }


//////////////////////////////////////////////////////////////////////////
//
// A target with one processor: the main one, always chosen, with no
// program of its own to tell of.  The stopped processor is the chosen
// one unless another is at a breakpoint.
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::NumProcessors(void) const							{ return 1; }
const char* CDebugTarget::GetProcessorTitle(size uiProcessor)			{ return "Main"; }
uint32 CDebugTarget::GetProcessorSpace(size uiProcessor)				{ return DEBUG_SPACE_ANY; }
bool CDebugTarget::SelectProcessor(size uiProcessor)					{ return uiProcessor == DEBUG_PROCESSOR_MAIN; }
size CDebugTarget::GetSelectedProcessor(void) const					{ return DEBUG_PROCESSOR_MAIN; }
size CDebugTarget::GetStoppedProcessor(void) const						{ return GetSelectedProcessor(); }
bool CDebugTarget::GetProgram(size uiProcessor, SDebugProcessorProgram* psDest)	{ return false; }
bool CDebugTarget::TakeProgramEvent(SDebugProcessorProgram* psDest)	{ return false; }


//////////////////////////////////////////////////////////////////////////
//
// A target that can't profile is never given a profiler.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugTarget::CanProfile(void) const								{ return false; }
void CDebugTarget::SetProfilers(CDebugProfilers* pcProfilers)		{}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::PeekSpaceMemory(size uiSpace, uint32 uiAddress, void* pvDest, size uiSize)
{
	return PeekMemory(uiAddress, pvDest, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::PokeSpaceMemory(size uiSpace, uint32 uiAddress, void* pvSource, size uiSize)
{
	return PokeMemory(uiAddress, pvSource, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// uiSpace is a message's: DEBUG_SPACE_ANY, the space the processor is in,
// or a space's index plus one.
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::PeekIn(uint32 uiSpace, uint32 uiAddress, void* pvDest, size uiSize)
{
	uiSpace = (uiSpace == DEBUG_SPACE_ANY) ? GetCurrentSpace() : uiSpace;
	return (uiSpace == DEBUG_SPACE_ANY) ? PeekMemory(uiAddress, pvDest, uiSize) : PeekSpaceMemory(uiSpace - 1, uiAddress, pvDest, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDebugTarget::PokeIn(uint32 uiSpace, uint32 uiAddress, void* pvSource, size uiSize)
{
	uiSpace = (uiSpace == DEBUG_SPACE_ANY) ? GetCurrentSpace() : uiSpace;
	return (uiSpace == DEBUG_SPACE_ANY) ? PokeMemory(uiAddress, pvSource, uiSize) : PokeSpaceMemory(uiSpace - 1, uiAddress, pvSource, uiSize);
}

