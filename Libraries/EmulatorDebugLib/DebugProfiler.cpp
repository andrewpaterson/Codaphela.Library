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
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "DebugTarget.h"
#include "DebugProfiler.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: Start makes mcCounter and sets mbCounting, without which nothing is recorded.
void CDebugProfiler::Init(void)
{
	mcProgram.Init();
	mcCounts.Init();
	muiSpace = DEBUG_SPACE_ANY;
	muiProcess = DEBUG_PROCESS_ANY;
	muiProfile = DEBUG_PROFILE_FIRST;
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
// Counts the program written in pvProgram (CAsmProfileProgram's Write)
// from now, in uiSpace (DEBUG_SPACE_ANY or a breakpoint space's index plus
// one) and uiProcess (DEBUG_PROCESS_ANY or a process), as uiProfile.
// False if it isn't a program, or one is being counted.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugProfiler::Start(void* pvProgram, size uiSize, uint32 uiSpace, uint32 uiProcess, uint32 uiProfile)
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
	muiProfile = uiProfile;
	mbCounting = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The count is over: the calls still running are closed and what was
// counted is written to pacDest (CAsmProfileCounts' Write).  False if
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
// Counts one instruction run where it is counted (IsCountedIn): none if
// nothing is being counted.
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfiler::Record(SAsmProfileStep* psStep)
{
	if (mbCounting)
	{
		mcCounter.Record(psStep);
	}
}


bool CDebugProfiler::IsCounting(void) const		{ return mbCounting; }
uint32 CDebugProfiler::GetSpace(void) const		{ return muiSpace; }
uint32 CDebugProfiler::GetProcess(void) const	{ return muiProcess; }
uint32 CDebugProfiler::GetProfile(void) const	{ return muiProfile; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfilers::Init(void)
{
	size	i;

	for (i = 0; i < DEBUG_MAX_PROFILES; i++)
	{
		macProfilers[i].Init();
		mapcCounting[i] = NULL;
	}
	muiCounting = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfilers::Kill(void)
{
	size	i;

	for (i = 0; i < DEBUG_MAX_PROFILES; i++)
	{
		macProfilers[i].Kill();
	}
	muiCounting = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Counts the program in pvProgram as uiProfile, in uiSpace and uiProcess
// (CDebugProfiler::Start).  NULL if that ID is counting already, all
// DEBUG_MAX_PROFILES are, or it isn't a program.
//
//////////////////////////////////////////////////////////////////////////
CDebugProfiler* CDebugProfilers::Start(uint32 uiProfile, void* pvProgram, size uiSize, uint32 uiSpace, uint32 uiProcess)
{
	CDebugProfiler*	pcProfiler;
	size			i;

	if (Get(uiProfile) != NULL)
	{
		return NULL;
	}
	pcProfiler = NULL;
	for (i = 0; (i < DEBUG_MAX_PROFILES) && (pcProfiler == NULL); i++)
	{
		if (!macProfilers[i].IsCounting())
		{
			pcProfiler = &macProfilers[i];
		}
	}
	if ((pcProfiler == NULL) || !pcProfiler->Start(pvProgram, uiSize, uiSpace, uiProcess, uiProfile))
	{
		return NULL;
	}
	mapcCounting[muiCounting] = pcProfiler;
	muiCounting++;
	return pcProfiler;
}


//////////////////////////////////////////////////////////////////////////
//
// pcProfiler's count is over: written to pacCounts (CDebugProfiler::End).
//
//////////////////////////////////////////////////////////////////////////
bool CDebugProfilers::End(CDebugProfiler* pcProfiler, CArrayChar* pacCounts)
{
	Forget(pcProfiler);
	return pcProfiler->End(pacCounts);
}


//////////////////////////////////////////////////////////////////////////
//
// Every count is over and thrown away.
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfilers::Stop(void)
{
	size	i;

	for (i = 0; i < DEBUG_MAX_PROFILES; i++)
	{
		macProfilers[i].Stop();
	}
	muiCounting = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// pcProfiler no longer counts: taken out of the ones counting.
//
//////////////////////////////////////////////////////////////////////////
void CDebugProfilers::Forget(CDebugProfiler* pcProfiler)
{
	size	i;

	for (i = 0; i < muiCounting; i++)
	{
		if (mapcCounting[i] == pcProfiler)
		{
			memmove(&mapcCounting[i], &mapcCounting[i + 1], (muiCounting - i - 1) * sizeof(CDebugProfiler*));
			muiCounting--;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one counting where an instruction run in uiSpace and uiProcess is
// counted (CDebugProfiler::IsCountedIn), the first started if more than
// one; NULL if none.
//
//////////////////////////////////////////////////////////////////////////
CDebugProfiler* CDebugProfilers::Find(uint32 uiSpace, uint32 uiProcess) const
{
	size	i;

	for (i = 0; i < muiCounting; i++)
	{
		if (mapcCounting[i]->IsCountedIn(uiSpace, uiProcess))
		{
			return mapcCounting[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one counting as uiProfile, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
CDebugProfiler* CDebugProfilers::Get(uint32 uiProfile) const
{
	size	i;

	for (i = 0; i < muiCounting; i++)
	{
		if (mapcCounting[i]->GetProfile() == uiProfile)
		{
			return mapcCounting[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDebugProfilers::IsCounting(void) const					{ return muiCounting != 0; }
size CDebugProfilers::NumCounting(void) const					{ return muiCounting; }
CDebugProfiler* CDebugProfilers::GetCounting(size uiIndex) const	{ return (uiIndex < muiCounting) ? mapcCounting[uiIndex] : NULL; }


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
bool WriteDebugProfileProgram(CAsmProfileProgram* pcProgram, CArrayChar* pacDest)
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
//noinspection DuplicatedCode: WriteDebugProfileProgram's, of a class with no base in common with a program's.
bool WriteDebugProfileCounts(CAsmProfileCounts* pcCounts, CArrayChar* pacDest)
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
bool ReadDebugProfileProgram(CAsmProfileProgram* pcProgram, void* pvData, size uiSize)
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
//noinspection DuplicatedCode: ReadDebugProfileProgram's, of a class with no base in common with a program's.
bool ReadDebugProfileCounts(CAsmProfileCounts* pcCounts, void* pvData, size uiSize)
{
	CFileBasic	cFile;
	bool		bRead;

	cFile.Init(MemoryFile(pvData, uiSize));
	bRead = cFile.Open(EFM_Read) && pcCounts->Read(&cFile) && (cFile.GetFilePos() == (filePos)uiSize);
	cFile.Close();
	cFile.Kill();
	return bRead;
}

