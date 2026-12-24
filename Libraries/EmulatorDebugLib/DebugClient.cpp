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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "DebugFormat.h"
#include "DebugClient.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Init(CProcessChannel* pcChannel)
{
	size	i;

	mpcChannel = pcChannel;
	mpuiMessage = (uint8*)malloc(DEBUG_MAX_MESSAGE);
	meState = DCS_Connecting;
	masProcesses.Init();
	masProcessEvents.Init();
	masModules.Init();
	muiModuleChanges = 0;
	memset(maszPrograms, 0, sizeof(maszPrograms));
	muiProgramChanges = 0;
	memset(mauiProcessorProgramChanges, 0, sizeof(mauiProcessorProgramChanges));
	mbStepping = false;
	muiNextRequest = 1;
	muiMotionSent = 0;
	muiMotionAnswered = 0;
	muiHelloRequest = 0;
	mbRefused = false;

	memset(&msWelcome, 0, sizeof(msWelcome));
	memset(masRegisters, 0, sizeof(masRegisters));

	meStopReason = DS_Start;
	muiStopAddress = 0;
	muiStopSpace = DEBUG_SPACE_ANY;
	muiStopProcess = DEBUG_PROCESS_ANY;
	muiStopUserProcess = DEBUG_PROCESS_ANY;
	muiStopProcessor = DEBUG_PROCESSOR_MAIN;
	muiValuesProcessor = DEBUG_PROCESSOR_MAIN;
	muiValuesAddress = 0;
	memset(mauiStopAddresses, 0, sizeof(mauiStopAddresses));
	memset(mauiStopSpaces, 0, sizeof(mauiStopSpaces));
	memset(mauiStopProcesses, 0xFF, sizeof(mauiStopProcesses));
	memset(mauiStopUserProcesses, 0xFF, sizeof(mauiStopUserProcesses));
	muiStopDataAddress = 0;
	mbStopDataWrite = false;
	muiStopDataBreakpoint = 0;
	muiStopDataBytes = 0;
	memset(mauiValues, 0, sizeof(mauiValues));
	muiNumStops = 0;
	muiNumRegisterReplies = 0;

	mcMemory.Init();
	muiMemoryFrom = 0;
	muiNumMemoryReplies = 0;

	memset(masInstructions, 0, sizeof(masInstructions));
	muiNumInstructions = 0;
	muiDisassemblyRequest = 0;
	muiNumDisassemblies = 0;

	muiNumThreads = 0;
	muiThreadsRunning = DEBUG_THREAD_ANY;
	muiThreadsProcess = DEBUG_PROCESS_ANY;
	muiThreadsRequest = 0;
	muiNumThreadReplies = 0;

	muiErrorType = 0;
	muiErrorRequest = 0;
	mszError.Init();
	muiNumErrors = 0;

	for (i = 0; i < DEBUG_MAX_PROFILES; i++)
	{
		macProfileCounts[i].Init();
		mauiProfileCountsSize[i] = 0;
	}
	muiNumProfileCounts = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Kill(void)
{
	size	i;

	for (i = 0; i < DEBUG_MAX_PROFILES; i++)
	{
		macProfileCounts[i].Kill();
	}
	masModules.Kill();
	masProcessEvents.Kill();
	masProcesses.Kill();
	mszError.Kill();
	mcMemory.Kill();
	free(mpuiMessage);
	mpuiMessage = NULL;
	mpcChannel = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Answered by the welcome and the state, so it is a request that is
// waited for, as one that moves the processor is.  An emulator that
// doesn't speak this version answers it with DM_Error, and the client is
// refused (IsRefused, GetError says why): it stays connecting, and
// nothing more will come.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Hello(void)
{
	return HelloVersion(DEBUG_PROTOCOL_VERSION);
}


//////////////////////////////////////////////////////////////////////////
//
// Hello as a client of another version would say it, for a test of a
// server refusing it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::HelloVersion(uint32 uiVersion)
{
	SDebugHello	sHello;

	sHello.uiVersion = uiVersion;
	meState = DCS_Connecting;
	mbRefused = false;
	muiHelloRequest = SendMotion(DM_Hello, &sHello, sizeof(sHello));
	return muiHelloRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces all the emulator's breakpoints.  Too many for one message are
// added one at a time after it: the ID is the last message's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::SetBreakpoints(SDebugBreakpoint* asBreakpoints, size uiCount)
{
	SDebugBreakpoints*	psBreakpoints;
	size				i;
	uint32				uiRequest;

	if (uiCount > DEBUG_MAX_LIST)
	{
		uiRequest = SetBreakpoints(asBreakpoints, DEBUG_MAX_LIST);
		for (i = DEBUG_MAX_LIST; (i < uiCount) && (uiRequest != 0); i++)
		{
			uiRequest = ChangeBreakpoint(DM_AddBreakpoint, &asBreakpoints[i]);
		}
		return uiRequest;
	}

	psBreakpoints = (SDebugBreakpoints*)GetBody();
	psBreakpoints->uiCount = (uint32)uiCount;
	if (uiCount != 0)
	{
		memcpy(&psBreakpoints[1], asBreakpoints, uiCount * sizeof(SDebugBreakpoint));
	}
	return Send(DM_SetBreakpoints, psBreakpoints, sizeof(SDebugBreakpoints) + uiCount * sizeof(SDebugBreakpoint));
}


//////////////////////////////////////////////////////////////////////////
//
// If there is already a breakpoint at uiAddress it is enabled or disabled.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::AddBreakpoint(uint32 uiAddress, bool bEnabled, uint32 uiSpace, uint32 uiProcess)
{
	SDebugBreakpoint	sBreakpoint;

	sBreakpoint.Init(uiAddress, bEnabled, uiSpace, uiProcess);
	return ChangeBreakpoint(DM_AddBreakpoint, &sBreakpoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::RemoveBreakpoint(uint32 uiAddress, uint32 uiSpace, uint32 uiProcess)
{
	SDebugBreakpoint	sBreakpoint;

	sBreakpoint.Init(uiAddress, false, uiSpace, uiProcess);
	return ChangeBreakpoint(DM_RemoveBreakpoint, &sBreakpoint);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::EnableBreakpoint(uint32 uiAddress, bool bEnabled, uint32 uiSpace, uint32 uiProcess)
{
	SDebugBreakpoint	sBreakpoint;

	sBreakpoint.Init(uiAddress, bEnabled, uiSpace, uiProcess);
	return ChangeBreakpoint(DM_EnableBreakpoint, &sBreakpoint);
}


//////////////////////////////////////////////////////////////////////////
//
// Any breakpoint, a data breakpoint too: uiType is DM_AddBreakpoint,
// DM_RemoveBreakpoint or DM_EnableBreakpoint.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::ChangeBreakpoint(uint32 uiType, SDebugBreakpoint* psBreakpoint)
{
	return Send(uiType, psBreakpoint, sizeof(SDebugBreakpoint));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::EnableAllBreakpoints(bool bEnabled)
{
	SDebugFlag	sFlag;

	sFlag.uiFlag = bEnabled;
	return Send(DM_EnableAllBreakpoints, &sFlag, sizeof(sFlag));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Continue(void)
{
	return SendMotion(DM_Continue, NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Pause(void)
{
	return SendMotion(DM_Pause, NULL, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Step(uint32 uiInstructions, uint32 uiProcessor)
{
	SDebugStep	sStep;

	sStep.uiInstructions = uiInstructions;
	sStep.uiProcessor = uiProcessor;
	return SendMotion(DM_Step, &sStep, sizeof(sStep));
}


//////////////////////////////////////////////////////////////////////////
//
// See SDebugStepRange.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::StepRange(SDebugRange* asRanges, size uiCount, bool bOver, uint32 uiProcessor)
{
	SDebugStepRange*	psStepRange;

	if (uiCount > DEBUG_MAX_LIST)
	{
		return 0;
	}
	psStepRange = (SDebugStepRange*)GetBody();
	psStepRange->uiOver = bOver;
	psStepRange->uiCount = (uint32)uiCount;
	psStepRange->uiProcessor = uiProcessor;
	psStepRange->uiPadding = 0;
	memcpy(&psStepRange[1], asRanges, uiCount * sizeof(SDebugRange));
	return SendMotion(DM_StepRange, psStepRange, sizeof(SDebugStepRange) + uiCount * sizeof(SDebugRange));
}


//////////////////////////////////////////////////////////////////////////
//
// One instruction, or a whole call if it is one.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::StepOver(uint32 uiProcessor)
{
	SDebugProcessorChoice	sChoice;

	sChoice.uiProcessor = uiProcessor;
	sChoice.uiPadding = 0;
	return SendMotion(DM_StepOver, &sChoice, sizeof(sChoice));
}


//////////////////////////////////////////////////////////////////////////
//
// Until the function the processor is in returns.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::StepOut(uint32 uiProcessor)
{
	SDebugProcessorChoice	sChoice;

	sChoice.uiProcessor = uiProcessor;
	sChoice.uiPadding = 0;
	return SendMotion(DM_StepOut, &sChoice, sizeof(sChoice));
}


//////////////////////////////////////////////////////////////////////////
//
// Stops at the reset, or with bRun runs on from it.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Reset(bool bRun)
{
	SDebugReset	sReset;

	sReset.uiRun = bRun;
	return SendMotion(DM_Reset, &sReset, sizeof(sReset));
}


//////////////////////////////////////////////////////////////////////////
//
// The program's bytes at uiAddress, in as many messages as it takes.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Load(uint32 uiAddress, void* pvData, size uiSize)
{
	return SendMemory(DM_Load, DEBUG_SPACE_ANY, uiAddress, pvData, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::SetProgramAddress(uint32 uiAddress)
{
	SDebugAddress	sAddress;

	sAddress.uiAddress = uiAddress;
	return Send(DM_SetProgramAddress, &sAddress, sizeof(sAddress));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::ReadThreads(uint32 uiProcess)
{
	SDebugThreadChoice	sChoice;

	sChoice.uiProcess = uiProcess;
	sChoice.uiPadding = 0;
	return Send(DM_ReadThreads, &sChoice, sizeof(sChoice));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::ReadRegisters(uint32 uiProcessor)
{
	SDebugProcessorChoice	sChoice;

	sChoice.uiProcessor = uiProcessor;
	sChoice.uiPadding = 0;
	return Send(DM_ReadRegisters, &sChoice, sizeof(sChoice));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::WriteRegister(size uiRegister, uint64 uiValue, uint32 uiProcessor)
{
	SDebugRegisterValue	sValue;

	sValue.uiRegister = (uint32)uiRegister;
	sValue.uiProcessor = uiProcessor;
	sValue.uiValue = uiValue;
	return Send(DM_WriteRegister, &sValue, sizeof(sValue));
}


//////////////////////////////////////////////////////////////////////////
//
// uiSize bytes from uiAddress in uiSpace (DEBUG_SPACE_ANY or a space's
// index plus one), from what has been read since the target stopped.
// False if they haven't all been: FetchMemory asks for them.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugClient::ReadMemory(uint32 uiSpace, uint32 uiAddress, void* pvDest, size uiSize)
{
	return mcMemory.Read(uiSpace, uiAddress, pvDest, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Asks for the memory ReadMemory wanted and hasn't asked for yet, in one
// DM_ReadMemory.  0 if there is none (or it couldn't be sent).
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::FetchMemory(void)
{
	SDebugMemoryList*	psList;
	size				uiCount;

	psList = (SDebugMemoryList*)GetBody();
	uiCount = mcMemory.TakeWanted((SDebugMemoryRange*)&psList[1], DEBUG_MAX_MEMORY / DEBUG_MEMORY_PAGE);
	if (uiCount == 0)
	{
		return 0;
	}
	psList->uiCount = (uint32)uiCount;
	psList->uiPadding = 0;
	return Send(DM_ReadMemory, psList, sizeof(SDebugMemoryList) + uiCount * sizeof(SDebugMemoryRange));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::WriteMemory(uint32 uiAddress, void* pvData, size uiSize, uint32 uiSpace)
{
	return SendMemory(DM_WriteMemory, uiSpace, uiAddress, pvData, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// At most DEBUG_MAX_DISASSEMBLY instructions from uiAddress, answered by
// DM_Disassembly.  See SDebugDisassemble for uiLand.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Disassemble(uint32 uiAddress, size uiCount, uint32 uiLand, uint32 uiProcessor)
{
	SDebugDisassemble	sDisassemble;

	sDisassemble.uiProcessor = uiProcessor;
	sDisassemble.uiAddress = uiAddress;
	sDisassemble.uiCount = (uint32)((uiCount > DEBUG_MAX_DISASSEMBLY) ? DEBUG_MAX_DISASSEMBLY : uiCount);
	sDisassemble.uiLand = uiLand;
	return Send(DM_Disassemble, &sDisassemble, sizeof(sDisassemble));
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator clears the breakpoints and runs on.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Detach(void)
{
	uint32	uiRequest;

	uiRequest = Send(DM_Detach, NULL, 0);
	meState = DCS_Closed;
	return uiRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// Counts pcProgram as it runs, its addresses where it runs, in uiSpace
// (DEBUG_SPACE_ANY or a space's index plus one) and uiProcess, as
// uiProfile: sent in parts (DM_Profile), the ID of the last request
// returned.  The emulator clears its breakpoints and takes none while it
// counts.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Profile(CAsmProfileProgram* pcProgram, uint32 uiSpace, uint32 uiProcess, uint32 uiProfile)
{
	SDebugProfileData*	psData;
	CArrayChar			acProgram;
	size				uiDone;
	size				uiPart;
	uint32				uiRequest;

	acProgram.Init();
	if (!WriteDebugProfileProgram(pcProgram, &acProgram))
	{
		acProgram.Kill();
		return 0;
	}
	if ((uiProfile >= DEBUG_PROFILE_FIRST) && (uiProfile < DEBUG_PROFILE_FIRST + DEBUG_MAX_PROFILES))
	{
		//An ID given again (version 15) has no counts until its new program's come.
		macProfileCounts[uiProfile - DEBUG_PROFILE_FIRST].ReInit();
		mauiProfileCountsSize[uiProfile - DEBUG_PROFILE_FIRST] = 0;
	}
	uiDone = 0;
	uiRequest = 0;
	do
	{
		uiPart = acProgram.NumElements() - uiDone;
		if (uiPart > DEBUG_MAX_MEMORY)
		{
			uiPart = DEBUG_MAX_MEMORY;
		}
		psData = (SDebugProfileData*)GetBody();
		memset(psData, 0, sizeof(SDebugProfileData));
		psData->uiOffset = (uint32)uiDone;
		psData->uiSize = (uint32)uiPart;
		psData->uiTotal = (uint32)acProgram.NumElements();
		psData->uiSpace = uiSpace;
		psData->uiProcess = uiProcess;
		psData->uiProfile = uiProfile;
		memcpy(&psData[1], acProgram.GetData() + uiDone, uiPart);
		uiRequest = Send(DM_Profile, psData, sizeof(SDebugProfileData) + uiPart);
		if (uiRequest == 0)
		{
			break;
		}
		uiDone += uiPart;
	}
	while (uiDone < acProgram.NumElements());
	acProgram.Kill();
	return uiRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// The count of program uiProfile is over, or every program's
// (DEBUG_PROFILE_ALL): the emulator sends their counts.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::EndProfile(uint32 uiProfile)
{
	SDebugProfileChoice	sChoice;

	sChoice.uiProfile = uiProfile;
	sChoice.uiPadding = 0;
	return Send(DM_EndProfile, &sChoice, sizeof(sChoice));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Quit(void)
{
	uint32	uiRequest;

	uiRequest = Send(DM_Quit, NULL, 0);
	meState = DCS_Closed;
	return uiRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads every message that has arrived, waiting up to
// iTimeoutMilliseconds for the first.  Returns true if any did.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugClient::Poll(int iTimeoutMilliseconds)
{
	EChannelResult	eResult;
	uint32			uiType;
	size			uiSize;
	bool			bAny;

	bAny = false;
	while (meState != DCS_Closed)
	{
		eResult = mpcChannel->Receive(&uiType, mpuiMessage, DEBUG_MAX_MESSAGE, &uiSize, bAny ? 0 : iTimeoutMilliseconds);
		if (eResult == CR_Message)
		{
			Handle(uiType, mpuiMessage, uiSize);
			bAny = true;
		}
		else if (eResult == CR_Closed)
		{
			meState = DCS_Closed;
		}
		else
		{
			break;
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Handle(uint32 uiType, uint8* puiData, size uiSize)
{
	uint32	uiRequest;
	void*	pvBody;

	if (uiSize < sizeof(SDebugHeader))
	{
		return;
	}
	uiRequest = ((SDebugHeader*)puiData)->uiRequest;
	pvBody = &puiData[sizeof(SDebugHeader)];
	uiSize -= sizeof(SDebugHeader);

	switch (uiType)
	{
	case DM_Welcome:
		Welcome(pvBody, uiSize);
		break;
	case DM_Stopped:
		Stopped(uiRequest, pvBody, uiSize);
		break;
	case DM_Running:
		Running(uiRequest, pvBody, uiSize);
		break;
	case DM_Registers:
		Registers(pvBody, uiSize);
		break;
	case DM_Memory:
		Memory(uiRequest, pvBody, uiSize);
		break;
	case DM_Disassembly:
		Disassembly(uiRequest, pvBody, uiSize);
		break;
	case DM_Error:
		Error(uiRequest, pvBody, uiSize);
		break;
	case DM_ProcessStarted:
		Process(true, pvBody, uiSize);
		break;
	case DM_ProcessEnded:
		Process(false, pvBody, uiSize);
		break;
	case DM_ModuleLoaded:
		Module(pvBody, uiSize);
		break;
	case DM_ModulesCleared:
		ModulesCleared();
		break;
	case DM_ProcessorProgram:
		Program(pvBody, uiSize);
		break;
	case DM_Threads:
		Threads(uiRequest, pvBody, uiSize);
		break;
	case DM_ProfileCounts:
		ProfileCounts(pvBody, uiSize);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A process started (it is running) or ended (it isn't).
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Process(bool bStarted, void* pvData, size uiSize)
{
	SDebugProcess*		psProcess;
	SDebugProcessEvent*	psEvent;
	size				i;

	if (uiSize < sizeof(SDebugProcess))
	{
		return;
	}
	psProcess = (SDebugProcess*)pvData;
	psProcess->szName[DEBUG_PROCESS_NAME_SIZE - 1] = '\0';
	for (i = 0; i < masProcesses.NumElements(); i++)
	{
		if (masProcesses.Get(i)->uiProcess == psProcess->uiProcess)
		{
			masProcesses.RemoveAt(i);
			break;
		}
	}
	if (bStarted)
	{
		memcpy(masProcesses.Add(), psProcess, sizeof(SDebugProcess));
	}
	psEvent = masProcessEvents.Add();
	psEvent->bStarted = bStarted;
	memcpy(&psEvent->sProcess, psProcess, sizeof(SDebugProcess));
}


//////////////////////////////////////////////////////////////////////////
//
// A module the emulator loaded.  One loaded where one of the same name was
// (loaded again) replaces it.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Module(void* pvData, size uiSize)
{
	SDebugModule*	psModule;
	SDebugModule*	psOld;

	if (uiSize < sizeof(SDebugModule))
	{
		return;
	}
	psModule = (SDebugModule*)pvData;
	psModule->szName[DEBUG_MODULE_NAME_SIZE - 1] = '\0';
	psOld = FindModule(psModule->szName);
	memcpy(psOld ? psOld : masModules.Add(), psModule, sizeof(SDebugModule));
	muiModuleChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
// The computer reset: its modules are gone.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::ModulesCleared(void)
{
	masModules.ReInit();
	muiModuleChanges++;
}


//////////////////////////////////////////////////////////////////////////
//
// What a processor other than the main one runs now.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Program(void* pvData, size uiSize)
{
	SDebugProcessorProgram*	psProgram;

	if (uiSize < sizeof(SDebugProcessorProgram))
	{
		return;
	}
	psProgram = (SDebugProcessorProgram*)pvData;
	if (psProgram->uiProcessor >= DEBUG_MAX_PROCESSORS)
	{
		return;
	}
	psProgram->szName[DEBUG_MODULE_NAME_SIZE - 1] = '\0';
	StrCpySafe(maszPrograms[psProgram->uiProcessor], psProgram->szName, DEBUG_MODULE_NAME_SIZE);
	muiProgramChanges++;
	mauiProcessorProgramChanges[psProgram->uiProcessor]++;
}


//////////////////////////////////////////////////////////////////////////
//
// A part of a profiled run's counts, of its ID's: once they have all
// come they are kept (GetProfileCounts) and NumProfileCounts goes up.  A
// part out of order starts them again.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::ProfileCounts(void* pvData, size uiSize)
{
	SDebugProfileData*	psData;
	CArrayChar*			pacCounts;
	size				uiIndex;

	if (uiSize < sizeof(SDebugProfileData))
	{
		return;
	}
	psData = (SDebugProfileData*)pvData;
	if ((psData->uiProfile < DEBUG_PROFILE_FIRST) || (psData->uiProfile >= DEBUG_PROFILE_FIRST + DEBUG_MAX_PROFILES))
	{
		return;
	}
	uiIndex = psData->uiProfile - DEBUG_PROFILE_FIRST;
	pacCounts = &macProfileCounts[uiIndex];
	if ((psData->uiOffset == 0) || ((size)psData->uiOffset != pacCounts->NumElements()) || (mauiProfileCountsSize[uiIndex] != 0))
	{
		pacCounts->ReInit();
		mauiProfileCountsSize[uiIndex] = 0;
		if (psData->uiOffset != 0)
		{
			return;
		}
	}
	if ((psData->uiSize > uiSize - sizeof(SDebugProfileData)) || ((uint64)psData->uiOffset + psData->uiSize > psData->uiTotal))
	{
		pacCounts->ReInit();
		return;
	}
	pacCounts->Add((char*)&psData[1], psData->uiSize);
	if (pacCounts->NumElements() == psData->uiTotal)
	{
		mauiProfileCountsSize[uiIndex] = psData->uiTotal;
		muiNumProfileCounts++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last counts of uiProfile's program, read into pcDest (Init).  False
// if none have come, or they aren't counts.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugClient::GetProfileCounts(CAsmProfileCounts* pcDest, uint32 uiProfile)
{
	size	uiIndex;

	if (!HasProfileCounts(uiProfile))
	{
		return false;
	}
	uiIndex = uiProfile - DEBUG_PROFILE_FIRST;
	return ReadDebugProfileCounts(pcDest, macProfileCounts[uiIndex].GetData(), macProfileCounts[uiIndex].NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether uiProfile's counts have all come.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugClient::HasProfileCounts(uint32 uiProfile)
{
	size	uiIndex;

	if ((uiProfile < DEBUG_PROFILE_FIRST) || (uiProfile >= DEBUG_PROFILE_FIRST + DEBUG_MAX_PROFILES))
	{
		return false;
	}
	uiIndex = uiProfile - DEBUG_PROFILE_FIRST;
	return (mauiProfileCountsSize[uiIndex] != 0) && (mauiProfileCountsSize[uiIndex] == macProfileCounts[uiIndex].NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Welcome(void* pvData, size uiSize)
{
	SDebugWelcome*	psWelcome;
	uint32			uiNumRegisters;
	size			i;

	if (uiSize < sizeof(SDebugWelcome))
	{
		return;
	}
	psWelcome = (SDebugWelcome*)pvData;
	uiNumRegisters = psWelcome->uiNumRegisters;
	if ((uiNumRegisters > DEBUG_MAX_REGISTERS) || (uiSize < sizeof(SDebugWelcome) + uiNumRegisters * sizeof(SDebugRegister)))
	{
		return;
	}

	memcpy(&msWelcome, psWelcome, sizeof(SDebugWelcome));
	msWelcome.szProcessor[DEBUG_PROCESSOR_NAME_SIZE - 1] = '\0';
	if ((msWelcome.uiNumSpaces == 0) || (msWelcome.uiNumSpaces > DEBUG_MAX_SPACES))
	{
		msWelcome.uiNumSpaces = 1;
		msWelcome.aszSpaces[0][0] = '\0';
	}
	for (i = 0; i < DEBUG_MAX_SPACES; i++)
	{
		msWelcome.aszSpaces[i][DEBUG_SPACE_NAME_SIZE - 1] = '\0';
	}
	if ((msWelcome.uiNumProcessors == 0) || (msWelcome.uiNumProcessors > DEBUG_MAX_PROCESSORS))
	{
		msWelcome.uiNumProcessors = 1;
		strcpy(msWelcome.asProcessors[0].szName, "Main");
		msWelcome.asProcessors[0].uiSpace = DEBUG_SPACE_ANY;
	}
	for (i = 0; i < DEBUG_MAX_PROCESSORS; i++)
	{
		msWelcome.asProcessors[i].szName[DEBUG_PROCESSOR_NAME_SIZE - 1] = '\0';
	}
	memset(maszPrograms, 0, sizeof(maszPrograms));
	memset(masRegisters, 0, sizeof(masRegisters));
	memcpy(masRegisters, &psWelcome[1], uiNumRegisters * sizeof(SDebugRegister));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Stopped(uint32 uiRequest, void* pvData, size uiSize)
{
	SDebugStopped*	psStopped;
	uint32			uiNumRegisters;

	if (uiSize < sizeof(SDebugStopped))
	{
		return;
	}
	psStopped = (SDebugStopped*)pvData;
	uiNumRegisters = psStopped->uiNumRegisters;
	if ((uiNumRegisters > DEBUG_MAX_REGISTERS) || (uiSize < sizeof(SDebugStopped) + uiNumRegisters * sizeof(uint64)))
	{
		return;
	}

	meState = DCS_Stopped;
	mbStepping = false;
	meStopReason = (EDebugStop)psStopped->uiReason;
	muiStopAddress = psStopped->uiAddress;
	muiStopSpace = psStopped->uiSpace;
	muiStopProcess = psStopped->uiProcess;
	muiStopUserProcess = psStopped->uiUserProcess;
	muiStopProcessor = psStopped->uiProcessor;
	muiValuesProcessor = psStopped->uiProcessor;
	muiValuesAddress = psStopped->uiAddress;
	memcpy(mauiStopAddresses, psStopped->auiProcessorAddresses, sizeof(mauiStopAddresses));
	memcpy(mauiStopSpaces, psStopped->auiProcessorSpaces, sizeof(mauiStopSpaces));
	memcpy(mauiStopProcesses, psStopped->auiProcessorProcesses, sizeof(mauiStopProcesses));
	memcpy(mauiStopUserProcesses, psStopped->auiProcessorUserProcesses, sizeof(mauiStopUserProcesses));
	muiStopDataAddress = psStopped->uiDataAddress;
	mbStopDataWrite = psStopped->uiDataWrite != 0;
	muiStopDataBreakpoint = psStopped->uiDataBreakpoint;
	muiStopDataBytes = (psStopped->uiDataBytes <= DEBUG_MAX_WATCH_BYTES) ? psStopped->uiDataBytes : 0;
	memcpy(mauiStopData, psStopped->auiData, muiStopDataBytes);
	ForgetMemory();
	memcpy(mauiValues, &psStopped[1], uiNumRegisters * sizeof(uint64));
	muiNumStops++;
	Answered(uiRequest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Running(uint32 uiRequest, void* pvData, size uiSize)
{
	if (uiSize < sizeof(SDebugRunning))
	{
		return;
	}
	meState = DCS_Running;
	mbStepping = ((SDebugRunning*)pvData)->uiStepping != 0;
	ForgetMemory();
	Answered(uiRequest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Registers(void* pvData, size uiSize)
{
	SDebugRegisters*	psRegisters;
	uint32				uiNumRegisters;

	if (uiSize < sizeof(SDebugRegisters))
	{
		return;
	}
	psRegisters = (SDebugRegisters*)pvData;
	uiNumRegisters = psRegisters->uiNumRegisters;
	if ((uiNumRegisters > DEBUG_MAX_REGISTERS) || (uiSize < sizeof(SDebugRegisters) + uiNumRegisters * sizeof(uint64)))
	{
		return;
	}

	memcpy(mauiValues, &psRegisters[1], uiNumRegisters * sizeof(uint64));
	muiValuesProcessor = psRegisters->uiProcessor;
	muiValuesAddress = psRegisters->uiAddress;
	muiNumRegisterReplies++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Memory(uint32 uiRequest, void* pvData, size uiSize)
{
	SDebugMemoryList*	psList;
	SDebugMemoryRange*	psRange;
	uint8*				puiBytes;
	size				uiBytes;
	size				ui;

	psList = (SDebugMemoryList*)pvData;
	if ((uiRequest < muiMemoryFrom) || (uiSize < sizeof(SDebugMemoryList)) || (psList->uiCount > DEBUG_MAX_MEMORY_RANGES) || (uiSize < sizeof(SDebugMemoryList) + psList->uiCount * sizeof(SDebugMemoryRange)))
	{
		return;
	}

	psRange = (SDebugMemoryRange*)&psList[1];
	puiBytes = (uint8*)&psRange[psList->uiCount];
	uiBytes = uiSize - sizeof(SDebugMemoryList) - psList->uiCount * sizeof(SDebugMemoryRange);
	for (ui = 0; (ui < psList->uiCount) && (psRange->uiSize <= uiBytes); ui++, psRange++)
	{
		mcMemory.Fill(psRange, puiBytes);
		puiBytes += psRange->uiSize;
		uiBytes -= psRange->uiSize;
	}
	muiNumMemoryReplies++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Disassembly(uint32 uiRequest, void* pvData, size uiSize)
{
	SDebugDisassembly*	psDisassembly;
	size				i;

	if (uiSize < sizeof(SDebugDisassembly))
	{
		return;
	}
	psDisassembly = (SDebugDisassembly*)pvData;
	if ((psDisassembly->uiCount > DEBUG_MAX_DISASSEMBLY) || (uiSize < sizeof(SDebugDisassembly) + psDisassembly->uiCount * sizeof(SDebugInstruction)))
	{
		return;
	}

	muiNumInstructions = psDisassembly->uiCount;
	memcpy(masInstructions, &psDisassembly[1], muiNumInstructions * sizeof(SDebugInstruction));
	for (i = 0; i < muiNumInstructions; i++)
	{
		masInstructions[i].szText[DEBUG_INSTRUCTION_TEXT - 1] = '\0';
		if (masInstructions[i].uiLength > DEBUG_INSTRUCTION_BYTES)
		{
			masInstructions[i].uiLength = DEBUG_INSTRUCTION_BYTES;
		}
	}
	muiDisassemblyRequest = uiRequest;
	muiNumDisassemblies++;
}


//////////////////////////////////////////////////////////////////////////
//
// A process's threads, as asked (ReadThreads).
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Threads(uint32 uiRequest, void* pvData, size uiSize)
{
	SDebugThreads*	psThreads;

	if (uiSize < sizeof(SDebugThreads))
	{
		return;
	}
	psThreads = (SDebugThreads*)pvData;
	if ((psThreads->uiCount > DEBUG_MAX_THREADS) || (uiSize < sizeof(SDebugThreads) + psThreads->uiCount * sizeof(SDebugThread)))
	{
		return;
	}
	muiNumThreads = psThreads->uiCount;
	memcpy(masThreads, &psThreads[1], muiNumThreads * sizeof(SDebugThread));
	muiThreadsRunning = psThreads->uiRunning;
	muiThreadsProcess = psThreads->uiProcess;
	muiThreadsRequest = uiRequest;
	muiNumThreadReplies++;
}


//////////////////////////////////////////////////////////////////////////
//
// An error for the request that moves the processor answers it too.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Error(uint32 uiRequest, void* pvData, size uiSize)
{
	SDebugError*	psError;

	if (uiSize < sizeof(SDebugError))
	{
		return;
	}
	psError = (SDebugError*)pvData;
	psError->szText[DEBUG_MAX_TEXT - 1] = '\0';
	muiErrorType = psError->uiType;
	muiErrorRequest = uiRequest;
	mszError.Kill();
	mszError.Init(psError->szText);
	muiNumErrors++;
	if ((psError->uiType == DM_Hello) && (muiHelloRequest != 0) && (uiRequest == muiHelloRequest) && (meState == DCS_Connecting))
	{
		mbRefused = true;
	}
	if (uiRequest == muiMotionSent)
	{
		Answered(uiRequest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::Answered(uint32 uiRequest)
{
	if (uiRequest > muiMotionAnswered)
	{
		muiMotionAnswered = uiRequest;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// DM_Load or DM_WriteMemory, DEBUG_MAX_MEMORY bytes at a time: the memory
// read before is forgotten.  The ID is the last message's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::SendMemory(uint32 uiType, uint32 uiSpace, uint32 uiAddress, void* pvData, size uiSize)
{
	SDebugMemory*	psMemory;
	size			uiChunk;
	size			uiDone;
	uint32			uiRequest;

	ForgetMemory();
	uiDone = 0;
	do
	{
		uiChunk = uiSize - uiDone;
		if (uiChunk > DEBUG_MAX_MEMORY)
		{
			uiChunk = DEBUG_MAX_MEMORY;
		}
		psMemory = (SDebugMemory*)GetBody();
		psMemory->uiAddress = (uint32)(uiAddress + uiDone);
		psMemory->uiSize = (uint32)uiChunk;
		psMemory->uiSpace = uiSpace;
		psMemory->uiPadding = 0;
		memcpy(&psMemory[1], &((uint8*)pvData)[uiDone], uiChunk);
		uiRequest = Send(uiType, psMemory, sizeof(SDebugMemory) + uiChunk);
		if (uiRequest == 0)
		{
			return 0;
		}
		uiDone += uiChunk;
	}
	while (uiDone < uiSize);
	return uiRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// The memory read so far is no longer the target's (it ran, or was
// written): what was asked for before now is dropped when it comes.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::ForgetMemory(void)
{
	mcMemory.Clear();
	muiMemoryFrom = muiNextRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// A request that will be answered by the processor's state.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::SendMotion(uint32 uiType, void* pvData, size uiSize)
{
	uint32	uiRequest;

	uiRequest = Send(uiType, pvData, uiSize);
	if (uiRequest != 0)
	{
		muiMotionSent = uiRequest;
	}
	return uiRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a request's struct can be built, after its header.
//
//////////////////////////////////////////////////////////////////////////
uint8* CDebugClient::GetBody(void) const
{
	return &mpuiMessage[sizeof(SDebugHeader)];
}


//////////////////////////////////////////////////////////////////////////
//
// The header with the next ID, then uiSize bytes of pvData (which may be
// built at GetBody already).  Returns the ID, 0 if it couldn't be sent.
//
//////////////////////////////////////////////////////////////////////////
uint32 CDebugClient::Send(uint32 uiType, void* pvData, size uiSize)
{
	SDebugHeader*	psHeader;
	uint32			uiRequest;

	if (meState == DCS_Closed)
	{
		return 0;
	}
	if ((uiSize != 0) && (pvData != GetBody()))
	{
		memmove(GetBody(), pvData, uiSize);
	}
	uiRequest = muiNextRequest;
	psHeader = (SDebugHeader*)mpuiMessage;
	psHeader->uiRequest = uiRequest;
	psHeader->uiReserved = 0;
	if (!mpcChannel->Send(uiType, mpuiMessage, sizeof(SDebugHeader) + uiSize))
	{
		return 0;
	}
	muiNextRequest++;
	return uiRequest;
}


//////////////////////////////////////////////////////////////////////////
//
// The address as the emulator's welcome said to write it.
//
//////////////////////////////////////////////////////////////////////////
void CDebugClient::AppendAddress(CChars* psz, uint32 uiAddress)
{
	AppendDebugAddress(psz, uiAddress, GetAddressFormat(), NumAddressBits());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EDebugClientState CDebugClient::GetState(void) const			{ return meState; }
bool CDebugClient::IsStopped(void) const						{ return meState == DCS_Stopped; }
bool CDebugClient::IsRunning(void) const						{ return meState == DCS_Running; }
bool CDebugClient::IsStepping(void) const						{ return (meState == DCS_Running) && mbStepping; }
bool CDebugClient::IsBusy(void) const							{ return muiMotionAnswered < muiMotionSent; }
bool CDebugClient::IsRefused(void) const						{ return mbRefused; }
const char* CDebugClient::GetProcessorName(void) const		{ return msWelcome.szProcessor; }
size CDebugClient::NumAddressBits(void) const					{ return msWelcome.uiAddressBits; }
EDebugAddressFormat CDebugClient::GetAddressFormat(void) const	{ return (EDebugAddressFormat)msWelcome.uiAddressFormat; }
bool CDebugClient::CanDecode(void)						{ return (msWelcome.uiCapabilities & DEBUG_CAN_DECODE) != 0; }
bool CDebugClient::HasProcesses(void) const					{ return (msWelcome.uiCapabilities & DEBUG_CAN_PROCESSES) != 0; }
size CDebugClient::NumProcesses(void) const					{ return masProcesses.NumElements(); }
SDebugProcess* CDebugClient::GetProcess(size uiIndex)	{ return masProcesses.SafeGet(uiIndex); }
size CDebugClient::NumProcessEvents(void)				{ return masProcessEvents.NumElements(); }
bool CDebugClient::HasModules(void) const						{ return (msWelcome.uiCapabilities & DEBUG_CAN_MODULES) != 0; }
bool CDebugClient::CanWatch(void) const						{ return (msWelcome.uiCapabilities & DEBUG_CAN_WATCH) != 0; }
bool CDebugClient::CanProfile(void) const						{ return (msWelcome.uiCapabilities & DEBUG_CAN_PROFILE) != 0; }
bool CDebugClient::HasProcessors(void) const					{ return (msWelcome.uiCapabilities & DEBUG_CAN_PROCESSORS) != 0; }
size CDebugClient::NumProcessors(void) const					{ return (msWelcome.uiNumProcessors > 0) ? msWelcome.uiNumProcessors : 1; }
size CDebugClient::NumProgramChanges(void)						{ return muiProgramChanges; }
bool CDebugClient::HasThreads(void) const						{ return (msWelcome.uiCapabilities & DEBUG_CAN_THREADS) != 0; }
size CDebugClient::NumThreads(void) const						{ return muiNumThreads; }
SDebugThread* CDebugClient::GetThread(size uiIndex)				{ return (uiIndex < muiNumThreads) ? &masThreads[uiIndex] : NULL; }
uint32 CDebugClient::GetRunningThread(void) const				{ return muiThreadsRunning; }
uint32 CDebugClient::GetThreadsProcess(void) const				{ return muiThreadsProcess; }
uint32 CDebugClient::GetThreadsRequest(void) const				{ return muiThreadsRequest; }
size CDebugClient::NumThreadReplies(void)						{ return muiNumThreadReplies; }


//////////////////////////////////////////////////////////////////////////
//
// The last DM_Threads' thread uiThread, NULL if it hadn't one.
//
//////////////////////////////////////////////////////////////////////////
SDebugThread* CDebugClient::FindThread(uint32 uiThread)
{
	size	i;

	for (i = 0; i < muiNumThreads; i++)
	{
		if (masThreads[i].uiThread == uiThread)
		{
			return &masThreads[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many times uiProcessor was given a program, or none: one given the
// same program again (reset and loaded) counts too, though GetProgram's
// name is the same.
//
//////////////////////////////////////////////////////////////////////////
size CDebugClient::NumProgramChanges(size uiProcessor)
{
	return (uiProcessor < DEBUG_MAX_PROCESSORS) ? mauiProcessorProgramChanges[uiProcessor] : 0;
}

size CDebugClient::NumModules(void) const						{ return masModules.NumElements(); }
SDebugModule* CDebugClient::GetModule(size uiIndex)		{ return masModules.SafeGet(uiIndex); }
size CDebugClient::NumModuleChanges(void)				{ return muiModuleChanges; }
SDebugProcessEvent* CDebugClient::GetProcessEvent(size uiIndex)	{ return masProcessEvents.SafeGet(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The running process whose name is szName (ignoring case: its program's
// file, "\\boot.exe").  False if none is.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugClient::FindProcess(const char* szName, uint32* puiProcess)
{
	size	i;

	for (i = 0; i < masProcesses.NumElements(); i++)
	{
		if (StringInsensitiveCompare(masProcesses.Get(i)->szName, szName) == 0)
		{
			*puiProcess = masProcesses.Get(i)->uiProcess;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The module loaded from the file szName (any case), NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
SDebugModule* CDebugClient::FindModule(const char* szName)
{
	size	i;

	for (i = 0; i < masModules.NumElements(); i++)
	{
		if (StringInsensitiveCompare(masModules.Get(i)->szName, szName) == 0)
		{
			return masModules.Get(i);
		}
	}
	return NULL;
}
size CDebugClient::NumRegisters(void) const					{ return msWelcome.uiNumRegisters; }
EDebugStop CDebugClient::GetStopReason(void) const			{ return meStopReason; }
uint32 CDebugClient::GetStopAddress(void) const				{ return muiStopAddress; }
uint32 CDebugClient::GetStopSpace(void) const					{ return muiStopSpace; }
uint32 CDebugClient::GetStopProcess(void) const				{ return muiStopProcess; }
uint32 CDebugClient::GetStopUserProcess(void) const			{ return muiStopUserProcess; }
uint32 CDebugClient::GetStopProcessor(void) const				{ return muiStopProcessor; }
uint32 CDebugClient::GetProcessorStopAddress(size uiProcessor) const	{ return (uiProcessor < DEBUG_MAX_PROCESSORS) ? mauiStopAddresses[uiProcessor] : 0; }
uint32 CDebugClient::GetProcessorStopSpace(size uiProcessor) const		{ return (uiProcessor < DEBUG_MAX_PROCESSORS) ? mauiStopSpaces[uiProcessor] : DEBUG_SPACE_ANY; }
uint32 CDebugClient::GetProcessorStopProcess(size uiProcessor) const	{ return (uiProcessor < DEBUG_MAX_PROCESSORS) ? mauiStopProcesses[uiProcessor] : DEBUG_PROCESS_ANY; }
uint32 CDebugClient::GetProcessorStopUserProcess(size uiProcessor) const	{ return (uiProcessor < DEBUG_MAX_PROCESSORS) ? mauiStopUserProcesses[uiProcessor] : DEBUG_PROCESS_ANY; }
uint32 CDebugClient::GetRegistersProcessor(void) const			{ return muiValuesProcessor; }
uint32 CDebugClient::GetRegistersAddress(void) const			{ return muiValuesAddress; }
uint32 CDebugClient::GetStopDataAddress(void) const			{ return muiStopDataAddress; }
bool CDebugClient::IsStopDataWrite(void) const				{ return mbStopDataWrite; }
uint32 CDebugClient::GetStopDataBreakpoint(void) const			{ return muiStopDataBreakpoint; }
size CDebugClient::NumStops(void)						{ return muiNumStops; }
size CDebugClient::NumRegisterReplies(void)				{ return muiNumRegisterReplies; }
size CDebugClient::NumMemoryReplies(void)				{ return muiNumMemoryReplies; }
bool CDebugClient::IsMemoryFilled(void)					{ return mcMemory.IsFilled(); }
size CDebugClient::NumInstructions(void) const				{ return muiNumInstructions; }
uint32 CDebugClient::GetDisassemblyRequest(void) const		{ return muiDisassemblyRequest; }
size CDebugClient::NumDisassemblies(void)				{ return muiNumDisassemblies; }
const char* CDebugClient::GetError(void) const				{ return mszError.Text(); }
uint32 CDebugClient::GetErrorType(void) const					{ return muiErrorType; }
uint32 CDebugClient::GetErrorRequest(void) const				{ return muiErrorRequest; }
size CDebugClient::NumErrors(void)						{ return muiNumErrors; }
size CDebugClient::NumProfileCounts(void)				{ return muiNumProfileCounts; }


//////////////////////////////////////////////////////////////////////////
//
// A DS_DataBreakpoint's breakpoint's bytes as they were at the stop, up to
// uiBytes.  Returns how many there were.
//
//////////////////////////////////////////////////////////////////////////
size CDebugClient::GetStopData(void* pvDest, size uiBytes) const
{
	uiBytes = (uiBytes < muiStopDataBytes) ? uiBytes : muiStopDataBytes;
	memcpy(pvDest, mauiStopData, uiBytes);
	return uiBytes;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL past the last DM_Disassembly's instructions.
//
//////////////////////////////////////////////////////////////////////////
SDebugInstruction* CDebugClient::GetInstruction(size uiIndex)
{
	if (uiIndex >= muiNumInstructions)
	{
		return NULL;
	}
	return &masInstructions[uiIndex];
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's breakpoint spaces (at least one): a breakpoint in one
// stops only there (a computer's kernel or user mode).
//
//////////////////////////////////////////////////////////////////////////
size CDebugClient::NumBreakpointSpaces(void) const
{
	return (msWelcome.uiNumSpaces != 0) ? msWelcome.uiNumSpaces : 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDebugClient::GetBreakpointSpaceName(size uiIndex)
{
	return (uiIndex < NumBreakpointSpaces()) ? msWelcome.aszSpaces[uiIndex] : "";
}


//////////////////////////////////////////////////////////////////////////
//
// The space named szName (ignoring case) as a message's uiSpace: its
// index plus one.  False if the emulator has none of that name.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugClient::FindBreakpointSpace(const char* szName, uint32* puiSpace)
{
	size	i;

	for (i = 0; i < NumBreakpointSpaces(); i++)
	{
		if ((msWelcome.aszSpaces[i][0] != '\0') && (StringInsensitiveCompare(msWelcome.aszSpaces[i], szName) == 0))
		{
			*puiSpace = (uint32)(i + 1);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL past the registers DM_Welcome described.
//
//////////////////////////////////////////////////////////////////////////
SDebugRegister* CDebugClient::GetRegister(size uiRegister)
{
	if (uiRegister >= msWelcome.uiNumRegisters)
	{
		return NULL;
	}
	return &masRegisters[uiRegister];
}


//////////////////////////////////////////////////////////////////////////
//
// At the last stop or DM_Registers, whichever came last.
//
//////////////////////////////////////////////////////////////////////////
uint64 CDebugClient::GetRegisterValue(size uiRegister)
{
	if (uiRegister >= DEBUG_MAX_REGISTERS)
	{
		return 0;
	}
	return mauiValues[uiRegister];
}


//////////////////////////////////////////////////////////////////////////
//
// A processor's name and breakpoint space as the welcome gave them ("" and
// DEBUG_SPACE_ANY for one there isn't), and the program it runs, as last
// told ("" for none, and always for the main processor).
//
//////////////////////////////////////////////////////////////////////////
const char* CDebugClient::GetProcessorTitle(size uiProcessor)
{
	if (uiProcessor >= NumProcessors())
	{
		return "";
	}
	return msWelcome.asProcessors[uiProcessor].szName;
}


uint32 CDebugClient::GetProcessorSpace(size uiProcessor)
{
	if (uiProcessor >= NumProcessors())
	{
		return DEBUG_SPACE_ANY;
	}
	return msWelcome.asProcessors[uiProcessor].uiSpace;
}


const char* CDebugClient::GetProgram(size uiProcessor)
{
	if (uiProcessor >= DEBUG_MAX_PROCESSORS)
	{
		return "";
	}
	return maszPrograms[uiProcessor];
}
