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
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "DebugTarget.h"
#include "DebugProfiler.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfiler::Init(void)
{
	mcProgram.Init();
	mcCounts.Init();
	muiSpace = DEBUG_SPACE_ANY;
	muiProcess = DEBUG_PROCESS_ANY;
	mbCounting = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfiler::Kill(void)
{
	Stop();
	mcCounts.Kill();
	mcProgram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Counts the program written in pvProgram (CAsm65ProfileProgram's Write)
// from now, in uiSpace (DEBUG_SPACE_ANY or a breakpoint space's index plus
// one) and uiProcess (DEBUG_PROCESS_ANY or a process).  False if it isn't
// a program, or one is being counted.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugProfiler::Start(void* pvProgram, size uiSize, uint32 uiSpace, uint32 uiProcess)
{
	if (mbCounting)
	{
		return false;
	}
	mcProgram.Kill();
	mcProgram.Init();
	if (!ReadDebugProfileProgram(&mcProgram, pvProgram, uiSize))
	{
		return false;
	}
	mcCounts.Kill();
	mcCounts.Init(mcProgram.masFunctions.NumElements(), mcProgram.masLines.NumElements());
	mcCounter.Init(&mcProgram, &mcCounts);
	muiSpace = uiSpace;
	muiProcess = uiProcess;
	mbCounting = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The count is over: the calls still running are closed and what was
// counted is written to pacDest (CAsm65ProfileCounts' Write).  False if
// nothing was being counted.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugProfiler::End(CArrayChar* pacCounts)
{
	if (!mbCounting)
	{
		return false;
	}
	mcCounter.End();
	mcCounter.Kill();
	mbCounting = false;
	return WriteDebugProfileCounts(&mcCounts, pacCounts);
}


//////////////////////////////////////////////////////////////////////////
//
// The count is over, and what was counted thrown away (the debugger went).
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfiler::Stop(void)
{
	if (mbCounting)
	{
		mcCounter.Kill();
		mbCounting = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an instruction run in breakpoint space uiSpace and process
// uiProcess is counted, as CDebugTarget::GetCurrentSpace and
// GetCurrentProcess give them: a target with no spaces (DEBUG_SPACE_ANY)
// is in every one; one in no process (DEBUG_PROCESS_ANY, a kernel's code)
// is counted only when the profiler counts in any.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugProfiler::IsCountedIn(uint32 uiSpace, uint32 uiProcess) const
{
	return mbCounting && ((muiSpace == DEBUG_SPACE_ANY) || (uiSpace == DEBUG_SPACE_ANY) || (muiSpace == uiSpace)) && ((muiProcess == DEBUG_PROCESS_ANY) || (muiProcess == uiProcess));
}


//////////////////////////////////////////////////////////////////////////
//
// Counts one instruction run where it is counted (IsCountedIn).
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfiler::Record(SAsm65ProfileStep* psStep)
{
	mcCounter.Record(psStep);
}


bool CDebugProfiler::IsCounting(void) const		{ return mbCounting; }
uint32 CDebugProfiler::GetSpace(void) const		{ return muiSpace; }
uint32 CDebugProfiler::GetProcess(void) const	{ return muiProcess; }


//////////////////////////////////////////////////////////////////////////
//
// The bytes written to pcFile (its file pcMemory) put in pacDest, and the
// file closed.
//
//////////////////////////////////////////////////////////////////////////
static bool CloseDebugProfileWrite(CFileBasic* pcFile, CMemoryFile* pcMemory, bool bWritten, CArrayChar* pacDest)
{
	if (bWritten)
	{
		pacDest->ReInit();
		pacDest->Add((char*)pcMemory->GetBufferPointer(), (size)pcMemory->GetBufferSize());
	}
	pcFile->Close();
	pcFile->Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WriteDebugProfileProgram(CAsm65ProfileProgram* pcProgram, CArrayChar* pacDest)
{
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	bool			bWritten;

	pcMemory = MemoryFile();
	cFile.Init(pcMemory);
	bWritten = cFile.Open(EFM_Write_Create) && pcProgram->Write(&cFile);
	return CloseDebugProfileWrite(&cFile, pcMemory, bWritten, pacDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WriteDebugProfileCounts(CAsm65ProfileCounts* pcCounts, CArrayChar* pacDest)
{
	CFileBasic		cFile;
	CMemoryFile*	pcMemory;
	bool			bWritten;

	pcMemory = MemoryFile();
	cFile.Init(pcMemory);
	bWritten = cFile.Open(EFM_Write_Create) && pcCounts->Write(&cFile);
	return CloseDebugProfileWrite(&cFile, pcMemory, bWritten, pacDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The program written in pvData, added to pcProgram (empty).  False if it
// is cut short, or has bytes after it.
//
//////////////////////////////////////////////////////////////////////////
bool ReadDebugProfileProgram(CAsm65ProfileProgram* pcProgram, void* pvData, size uiSize)
{
	CFileBasic	cFile;
	bool		bRead;

	cFile.Init(MemoryFile(pvData, uiSize));
	bRead = cFile.Open(EFM_Read) && pcProgram->Read(&cFile) && (cFile.GetFilePos() == (filePos)uiSize);
	cFile.Close();
	cFile.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// The counts written in pvData, in place of pcCounts' (Init).  False if
// they are cut short, or have bytes after them.
//
//////////////////////////////////////////////////////////////////////////
bool ReadDebugProfileCounts(CAsm65ProfileCounts* pcCounts, void* pvData, size uiSize)
{
	CFileBasic	cFile;
	bool		bRead;

	cFile.Init(MemoryFile(pvData, uiSize));
	bRead = cFile.Open(EFM_Read) && pcCounts->Read(&cFile) && (cFile.GetFilePos() == (filePos)uiSize);
	cFile.Close();
	cFile.Kill();
	return bRead;
}

