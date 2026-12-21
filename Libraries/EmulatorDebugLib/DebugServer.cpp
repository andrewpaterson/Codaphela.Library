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
#include "DebugServer.h"


//The stop reasons as the watch log writes them, by EDebugStop.
const char*	gaszDebugStopNames[] = { "start", "breakpoint", "step", "pause", "stopped", "reset", "process", "module", "data breakpoint", "break", "program" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Init(CProcessChannel* pcChannel, CDebugTarget* pcTarget, bool bStopped)
{
	mpcChannel = pcChannel;
	mpcTarget = pcTarget;
	mpuiMessage = (uint8*)malloc(DEBUG_MAX_MESSAGE);
	meState = bStopped ? DSS_Stopped : DSS_Running;
	mbStepped = false;
	mbConnected = false;
	mbClosed = false;
	mbQuit = false;
	muiRequest = 0;
	muiMotionRequest = 0;
	muiBreakAddress = 0;
	masRanges.Init();
	masDataBreakpoints.Init();
	mcProfilers.Init();
	muiPartProfile = 0;
	macProfile.Init();
	mbOver = false;
	mbOut = false;
	muiDepth = 0;
	muiStepProcess = DEBUG_PROCESS_ANY;
	muiStepThread = DEBUG_THREAD_ANY;
	mbLeftByCall = false;
	muiCalls = 0;
	mbWatchLog = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Kill(void)
{
	if (mbWatchLog)
	{
		mcWatchLog.Close();
		mcWatchLog.Kill();
		mbWatchLog = false;
	}
	StopProfile();
	macProfile.Kill();
	mcProfilers.Kill();
	masDataBreakpoints.Kill();
	masRanges.Kill();
	free(mpuiMessage);
	mpuiMessage = NULL;
	mpcTarget = NULL;
	mpcChannel = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A debugger's channel, when there was none or the last one closed.  It
// sends DM_Hello first, as on a channel given to Init.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Attach(CProcessChannel* pcChannel)
{
	mpcChannel = pcChannel;
	mbConnected = false;
	mbClosed = false;
	muiMotionRequest = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The watch log goes to szFile (made again) from now on.  False if it
// can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::LogWatches(const char* szFile)
{
	CChars	szLine;

	if (mbWatchLog)
	{
		mcWatchLog.Close();
		mcWatchLog.Kill();
		mbWatchLog = false;
	}
	mcWatchLog.Init(szFile);
	if (!mcWatchLog.Open(EFM_Write_Replace))
	{
		mcWatchLog.Kill();
		return false;
	}
	mbWatchLog = true;
	szLine.Init("watch log: ");
	szLine.Append(mpcTarget->GetProcessorName());
	szLine.Append(mpcTarget->CanWatch() ? ", can watch" : ", can't watch");
	LogLine(&szLine);
	szLine.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the messages that have arrived, then runs the target for uiBudget
// (its own unit) if it is running, or carries on stepping.  A budget of 0
// only reads the messages: a target that ran nothing would still be at the
// breakpoint it is continuing from.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Tick(uint64 uiBudget)
{
	Poll();
	if ((meState == DSS_Running) && (uiBudget != 0))
	{
		mpcTarget->Run(uiBudget);
		LogAccess("run");
		CheckRun();
		CheckWatchAliases();
	}
	else if (meState == DSS_Stepping)
	{
		StepRange(DEBUG_STEPS_PER_TICK);
	}
	SendEvents();
}


//////////////////////////////////////////////////////////////////////////
//
// Handles every message that has arrived, without waiting.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Poll(void)
{
	EChannelResult	eResult;
	uint32			uiType;
	size			uiSize;

	while (!mbClosed && (mpcChannel != NULL))
	{
		eResult = mpcChannel->Receive(&uiType, mpuiMessage, DEBUG_MAX_MESSAGE, &uiSize, 0);
		if (eResult == CR_Message)
		{
			Handle(uiType, mpuiMessage, uiSize);
		}
		else if (eResult == CR_TooLarge)
		{
			muiRequest = 0;
			Error(uiType, "Message too large.");
		}
		else if (eResult == CR_Closed)
		{
			Detach();
		}
		else
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's user resets the target, rather than the debugger asking
// (DM_Reset).  A running target runs on from the reset.  A stopped or
// stepping one stops at the reset and the debugger is told, except that one
// which stopped itself with no debugger here runs: nobody would continue it.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::ResetTarget(void)
{
	bool	bRun;

	bRun = (meState == DSS_Running) || (!mbConnected && mpcTarget->IsStopped());
	EndProfile(0);
	mpcTarget->Reset();
	mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
	mbStepped = false;
	if (bRun)
	{
		meState = DSS_Running;
	}
	else
	{
		Stop(DS_Reset);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The header gives the request's ID, then the body is handled.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Handle(uint32 uiType, uint8* puiData, size uiSize)
{
	SDebugHeader*	psHeader;

	muiRequest = 0;
	if (uiSize < sizeof(SDebugHeader))
	{
		Error(uiType, "Message too short.");
		return;
	}
	psHeader = (SDebugHeader*)puiData;
	muiRequest = psHeader->uiRequest;
	HandleBody(uiType, &puiData[sizeof(SDebugHeader)], uiSize - sizeof(SDebugHeader));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::HandleBody(uint32 uiType, void* pvData, size uiSize)
{
	SDebugAddress*		psAddress;
	SDebugFlag*			psFlag;
	CDebugProfiler*		pcProfiler;
	uint32				uiProfile;

	if (uiType == DM_Hello)
	{
		Hello(pvData, uiSize);
		return;
	}
	if (!mbConnected)
	{
		Error(uiType, "DM_Hello must be first.");
		return;
	}

	if (RefuseWhileProfiling(uiType))
	{
		return;
	}

	switch (uiType)
	{
	case DM_SetBreakpoints:
		SetBreakpoints(pvData, uiSize);
		break;

	case DM_AddBreakpoint:
	case DM_EnableBreakpoint:
	case DM_RemoveBreakpoint:
		if (uiSize < sizeof(SDebugBreakpoint))
		{
			Error(uiType, "Message too short.");
			break;
		}
		ChangeBreakpoint(uiType, (SDebugBreakpoint*)pvData, uiType);
		break;

	case DM_EnableAllBreakpoints:
		if (uiSize < sizeof(SDebugFlag))
		{
			Error(uiType, "Message too short.");
			break;
		}
		psFlag = (SDebugFlag*)pvData;
		EnableAllBreakpoints(psFlag->uiFlag != 0);
		break;

	case DM_Continue:
		muiMotionRequest = muiRequest;
		Continue();
		break;

	case DM_Pause:
		muiMotionRequest = muiRequest;
		Pause();
		break;

	case DM_Step:
		muiMotionRequest = muiRequest;
		Step(pvData, uiSize);
		break;

	case DM_StepRange:
		muiMotionRequest = muiRequest;
		StartStepRange(pvData, uiSize);
		break;

	case DM_StepOver:
		muiMotionRequest = muiRequest;
		StepOver(pvData, uiSize);
		break;

	case DM_StepOut:
		muiMotionRequest = muiRequest;
		StepOut(pvData, uiSize);
		break;

	case DM_Reset:
		muiMotionRequest = muiRequest;
		Reset(pvData, uiSize);
		break;

	case DM_Load:
	case DM_WriteMemory:
		WriteMemory(uiType, pvData, uiSize);
		break;

	case DM_SetProgramAddress:
		if (uiSize < sizeof(SDebugAddress))
		{
			Error(uiType, "Message too short.");
			break;
		}
		psAddress = (SDebugAddress*)pvData;
		mpcTarget->SetProgramAddress(psAddress->uiAddress);
		mbStepped = false;
		break;

	case DM_ReadRegisters:
		SendRegisters(pvData, uiSize);
		break;

	case DM_WriteRegister:
		WriteRegister(pvData, uiSize);
		break;

	case DM_ReadMemory:
		ReadMemory(pvData, uiSize);
		break;

	case DM_Disassemble:
		Disassemble(pvData, uiSize);
		break;

	case DM_Detach:
		Detach();
		break;

	case DM_Profile:
		Profile(pvData, uiSize);
		break;

	case DM_ReadThreads:
		SendThreads(pvData, uiSize);
		break;

	case DM_EndProfile:
		uiProfile = (uiSize >= sizeof(SDebugProfileChoice)) ? ((SDebugProfileChoice*)pvData)->uiProfile : DEBUG_PROFILE_ALL;
		if (uiProfile != DEBUG_PROFILE_ALL)
		{
			pcProfiler = mcProfilers.Get(uiProfile);
			if (pcProfiler == NULL)
			{
				Error(uiType, "Not profiling that program.");
				break;
			}
			EndProfiler(pcProfiler, muiRequest);
		}
		else if (!mcProfilers.IsCounting())
		{
			Error(uiType, "Not profiling.");
		}
		else
		{
			EndProfile(muiRequest);
		}
		break;

	case DM_Quit:
		mbQuit = true;
		break;

	default:
		Error(uiType, "Unknown message.");
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Answered by the welcome and the state, with the hello's ID.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Hello(void* pvData, size uiSize)
{
	SDebugHello*			psHello;
	SDebugProcess			sProcess;
	SDebugModule			sModule;
	SDebugProcessorProgram	sProgram;
	size					i;

	if (uiSize < sizeof(SDebugHello))
	{
		Error(DM_Hello, "Message too short.");
		return;
	}
	psHello = (SDebugHello*)pvData;
	if (psHello->uiVersion != DEBUG_PROTOCOL_VERSION)
	{
		Error(DM_Hello, "Protocol version not supported.");
		return;
	}

	mbConnected = true;
	muiMotionRequest = muiRequest;
	SendWelcome();

	//The processes running and the modules loaded now, then each one started, ended or loaded from here.
	for (i = 0; i < mpcTarget->NumProcesses(); i++)
	{
		if (mpcTarget->GetProcess(i, &sProcess))
		{
			SendProcess(DM_ProcessStarted, &sProcess);
		}
	}
	for (i = 0; i < mpcTarget->NumModules(); i++)
	{
		if (mpcTarget->GetModule(i, &sModule))
		{
			SendModule(&sModule);
		}
	}
	for (i = 1; i < mpcTarget->NumProcessors(); i++)
	{
		if (mpcTarget->GetProgram(i, &sProgram))
		{
			SendProgram(&sProgram);
		}
	}
	mpcTarget->WatchEvents(true);
	SendState();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SetBreakpoints(void* pvData, size uiSize)
{
	SDebugBreakpoints*	psBreakpoints;
	SDebugBreakpoint*	asBreakpoint;
	uint32				i;

	psBreakpoints = (SDebugBreakpoints*)pvData;
	if ((uiSize < sizeof(SDebugBreakpoints)) || (uiSize < sizeof(SDebugBreakpoints) + (size)psBreakpoints->uiCount * sizeof(SDebugBreakpoint)))
	{
		Error(DM_SetBreakpoints, "Message too short.");
		return;
	}

	ClearBreakpoints();
	asBreakpoint = (SDebugBreakpoint*)&psBreakpoints[1];
	for (i = 0; i < psBreakpoints->uiCount; i++)
	{
		ChangeBreakpoint(DM_AddBreakpoint, &asBreakpoint[i], DM_SetBreakpoints);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds (uiChange DM_AddBreakpoint, enabling or disabling one already
// there), enables or disables (DM_EnableBreakpoint) or removes
// (DM_RemoveBreakpoint) the breakpoint in its space, or in each space for
// DEBUG_SPACE_ANY, for its process (or every one).  A space the target
// hasn't, a process it can't keep breakpoints for there, or no breakpoint
// to enable or remove, is an error of the message uiType.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::ChangeBreakpoint(uint32 uiChange, SDebugBreakpoint* psBreakpoint, uint32 uiType)
{
	CBreakpoints*	pcBreakpoints;
	size			uiFirst;
	size			uiEnd;
	size			i;
	bool			bChanged;
	bool			bEnabled;

	if (psBreakpoint->uiSpace > mpcTarget->NumBreakpointSpaces())
	{
		Error(uiType, "No such breakpoint space.");
		return;
	}
	if (psBreakpoint->IsData())
	{
		ChangeDataBreakpoint(uiChange, psBreakpoint, uiType);
		return;
	}

	uiFirst = (psBreakpoint->uiSpace == DEBUG_SPACE_ANY) ? 0 : (size)(psBreakpoint->uiSpace - 1);
	uiEnd = (psBreakpoint->uiSpace == DEBUG_SPACE_ANY) ? mpcTarget->NumBreakpointSpaces() : (uiFirst + 1);
	bEnabled = psBreakpoint->uiEnabled != 0;
	bChanged = false;
	for (i = uiFirst; i < uiEnd; i++)
	{
		if (!IsInSpace(psBreakpoint->uiSpace, i))
		{
			continue;
		}
		pcBreakpoints = (psBreakpoint->uiProcess == DEBUG_PROCESS_ANY) ? mpcTarget->GetSpaceBreakpoints(i) : mpcTarget->GetProcessBreakpoints(i, psBreakpoint->uiProcess);
		if (pcBreakpoints == NULL)
		{
			Error(uiType, "No breakpoints for a process there.");
			return;
		}
		if (uiChange == DM_AddBreakpoint)
		{
			if (!pcBreakpoints->Add(psBreakpoint->uiAddress, bEnabled))
			{
				pcBreakpoints->Enable(psBreakpoint->uiAddress, bEnabled);
			}
			bChanged = true;
		}
		else if (uiChange == DM_EnableBreakpoint)
		{
			bChanged |= pcBreakpoints->Enable(psBreakpoint->uiAddress, bEnabled);
		}
		else
		{
			bChanged |= pcBreakpoints->Remove(psBreakpoint->uiAddress);
		}
	}
	if (!bChanged)
	{
		Error(uiType, "No breakpoint there.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// ChangeBreakpoint's for a data breakpoint: in the server's list, then
// the target's watches filled again.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::ChangeDataBreakpoint(uint32 uiChange, SDebugBreakpoint* psBreakpoint, uint32 uiType)
{
	SDebugBreakpoint*	psFound;
	size				i;

	if (!mpcTarget->CanWatch())
	{
		Error(uiType, "The emulator can't watch memory.");
		return;
	}
	if ((psBreakpoint->uiKind > DBK_ReadWrite) || (psBreakpoint->uiBytes == 0) || (psBreakpoint->uiBytes > DEBUG_MAX_WATCH_BYTES))
	{
		Error(uiType, "A data breakpoint watches 1 to 8 bytes.");
		return;
	}

	psFound = NULL;
	for (i = 0; (i < masDataBreakpoints.NumElements()) && (psFound == NULL); i++)
	{
		if (masDataBreakpoints.Get(i)->SameAs(psBreakpoint))
		{
			psFound = masDataBreakpoints.Get(i);
		}
	}
	if (uiChange == DM_AddBreakpoint)
	{
		if (psFound == NULL)
		{
			psFound = masDataBreakpoints.Add(psBreakpoint);
		}
		psFound->uiEnabled = psBreakpoint->uiEnabled != 0;
	}
	else if (psFound == NULL)
	{
		Error(uiType, "No breakpoint there.");
		return;
	}
	else if (uiChange == DM_EnableBreakpoint)
	{
		psFound->uiEnabled = psBreakpoint->uiEnabled != 0;
	}
	else
	{
		masDataBreakpoints.Remove(psFound);
	}
	FillWatches();
}


//////////////////////////////////////////////////////////////////////////
//
// Every breakpoint, data breakpoints too.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::ClearBreakpoints(void)
{
	mpcTarget->ClearBreakpoints();
	masDataBreakpoints.RemoveAll();
	FillWatches();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::EnableAllBreakpoints(bool bEnabled)
{
	size	i;

	mpcTarget->EnableAllBreakpoints(bEnabled);
	for (i = 0; i < masDataBreakpoints.NumElements(); i++)
	{
		masDataBreakpoints.Get(i)->uiEnabled = bEnabled;
	}
	FillWatches();
}


//////////////////////////////////////////////////////////////////////////
//
// The target's watches, from the enabled data breakpoints: each byte in
// its space (every space for DEBUG_SPACE_ANY) and wherever another space
// sees it (GetWatchAlias).
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::FillWatches(void)
{
	SDebugBreakpoint*	psBreakpoint;
	CDataWatches*		pcWatches;
	size				uiSpaces;
	size				uiSpace;
	size				uiAliasSpace;
	uint32				uiAlias;
	uint32				uiAddress;
	size				i;
	size				j;
	bool				bReads;

	if (!mpcTarget->CanWatch())
	{
		return;
	}
	for (uiSpace = 0; uiSpace < mpcTarget->NumWatchSpaces(); uiSpace++)
	{
		pcWatches = mpcTarget->GetSpaceWatches(uiSpace);
		if (pcWatches)
		{
			pcWatches->Clear();
		}
	}
	uiSpaces = mpcTarget->NumBreakpointSpaces();

	for (i = 0; i < masDataBreakpoints.NumElements(); i++)
	{
		psBreakpoint = masDataBreakpoints.Get(i);
		if (!psBreakpoint->uiEnabled)
		{
			continue;
		}
		bReads = psBreakpoint->uiKind == DBK_ReadWrite;
		for (uiSpace = 0; uiSpace < uiSpaces; uiSpace++)
		{
			if (!IsInSpace(psBreakpoint->uiSpace, uiSpace))
			{
				continue;
			}
			for (j = 0; j < psBreakpoint->uiBytes; j++)
			{
				uiAddress = psBreakpoint->uiAddress + (uint32)j;
				Watch(uiSpace, uiAddress, bReads);
				if (mpcTarget->GetWatchAlias(uiSpace, psBreakpoint->uiProcess, uiAddress, &uiAliasSpace, &uiAlias))
				{
					Watch(uiAliasSpace, uiAlias, bReads);
				}
			}
		}
	}
	mpcTarget->WatchesChanged();
	LogDataBreakpoints();
}


//////////////////////////////////////////////////////////////////////////
//
// One address watched in a space: for writes, and reads too if bReads.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Watch(size uiSpace, uint32 uiAddress, bool bReads)
{
	CDataWatches*	pcWatches;

	pcWatches = mpcTarget->GetSpaceWatches(uiSpace);
	if (pcWatches == NULL)
	{
		return;
	}
	pcWatches->GetWrites()->Add(uiAddress, true);
	if (bReads)
	{
		pcWatches->GetReads()->Add(uiAddress, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the target's last watched access is one of the data
// breakpoints' (FindDataBreakpointHit).
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsDataBreakpointHit(void)
{
	return FindDataBreakpointHit() != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The data breakpoint the target's last watched access is: of its kind,
// in the space and process the target is in (or seen there through an
// alias), or failing that the access in a space only of aliases
// (GetOtherWatchHit) seen through one of the breakpoint's.  NULL if none:
// the target may watch more widely than that.  puiAddress is the byte as the
// breakpoint names it, pbWrite whether it was written.
//
//////////////////////////////////////////////////////////////////////////
SDebugBreakpoint* CDebugServer::FindDataBreakpointHit(uint32* puiAddress, bool* pbWrite)
{
	const SDataWatchHit*	psHit;
	SDebugBreakpoint*		psBreakpoint;
	size					uiSpace;
	uint32					uiAddress;

	psHit = mpcTarget->GetWatchHit();
	psBreakpoint = NULL;
	if ((psHit != NULL) && psHit->bHit)
	{
		uiSpace = (mpcTarget->GetCurrentSpace() == DEBUG_SPACE_ANY) ? 0 : (size)(mpcTarget->GetCurrentSpace() - 1);
		psBreakpoint = FindDataBreakpointHitIn(psHit, uiSpace, mpcTarget->GetCurrentProcess(), &uiAddress);
	}
	if (psBreakpoint == NULL)
	{
		psHit = mpcTarget->GetOtherWatchHit(&uiSpace);
		if ((psHit != NULL) && psHit->bHit)
		{
			psBreakpoint = FindDataBreakpointHitIn(psHit, uiSpace, DEBUG_PROCESS_ANY, &uiAddress);
		}
	}
	if (psBreakpoint != NULL)
	{
		if (puiAddress)
		{
			*puiAddress = uiAddress;
		}
		if (pbWrite)
		{
			*pbWrite = psHit->bWrite;
		}
	}
	return psBreakpoint;
}


//////////////////////////////////////////////////////////////////////////
//
// The data breakpoint the watched access psHit in the space uiSpace (an
// index), by uiProcess there, is: of its kind, and its byte, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
SDebugBreakpoint* CDebugServer::FindDataBreakpointHitIn(const SDataWatchHit* psHit, size uiSpace, uint32 uiProcess, uint32* puiAddress)
{
	SDebugBreakpoint*	psBreakpoint;
	uint32				uiByte;
	size				i;

	for (i = 0; i < masDataBreakpoints.NumElements(); i++)
	{
		psBreakpoint = masDataBreakpoints.Get(i);
		if (psBreakpoint->uiEnabled && (psHit->bWrite || (psBreakpoint->uiKind == DBK_ReadWrite)) && Covers(psBreakpoint, uiSpace, uiProcess, psHit->uiAddress, &uiByte))
		{
			*puiAddress = psBreakpoint->uiAddress + uiByte;
			return psBreakpoint;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The target's aliases moved (a process was given memory): the watches are
// filled again, if there are any.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::CheckWatchAliases(void)
{
	if (mpcTarget->TakeWatchAliasesChanged() && (masDataBreakpoints.NumElements() != 0))
	{
		FillWatches();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a data breakpoint watches uiAddress as uiProcess sees it in the
// space uiSpace (an index): its own bytes in its space and process, or an
// alias of them there.  puiByte is which of its bytes.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::Covers(SDebugBreakpoint* psBreakpoint, size uiSpace, uint32 uiProcess, uint32 uiAddress, uint32* puiByte)
{
	size	uiOwnSpace;
	size	uiAliasSpace;
	uint32	uiAlias;
	size	j;

	for (uiOwnSpace = 0; uiOwnSpace < mpcTarget->NumBreakpointSpaces(); uiOwnSpace++)
	{
		if (!IsInSpace(psBreakpoint->uiSpace, uiOwnSpace))
		{
			continue;
		}
		for (j = 0; j < psBreakpoint->uiBytes; j++)
		{
			if ((uiOwnSpace == uiSpace) && (psBreakpoint->uiAddress + (uint32)j == uiAddress) &&
				((psBreakpoint->uiProcess == DEBUG_PROCESS_ANY) || (psBreakpoint->uiProcess == uiProcess)))
			{
				*puiByte = (uint32)j;
				return true;
			}
			if (mpcTarget->GetWatchAlias(uiOwnSpace, psBreakpoint->uiProcess, psBreakpoint->uiAddress + (uint32)j, &uiAliasSpace, &uiAlias) &&
				(uiAliasSpace == uiSpace) && (uiAlias == uiAddress))
			{
				*puiByte = (uint32)j;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// DM_ProcessStarted or DM_ProcessEnded, with no request.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendProcess(uint32 uiType, SDebugProcess* psProcess)
{
	memcpy(GetBody(), psProcess, sizeof(SDebugProcess));
	((SDebugProcess*)GetBody())->szName[DEBUG_PROCESS_NAME_SIZE - 1] = '\0';
	Send(uiType, 0, sizeof(SDebugProcess));
}


//////////////////////////////////////////////////////////////////////////
//
// DM_ModuleLoaded, with no request.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendModule(SDebugModule* psModule)
{
	memcpy(GetBody(), psModule, sizeof(SDebugModule));
	((SDebugModule*)GetBody())->szName[DEBUG_MODULE_NAME_SIZE - 1] = '\0';
	Send(DM_ModuleLoaded, 0, sizeof(SDebugModule));
}


//////////////////////////////////////////////////////////////////////////
//
// DM_ProcessorProgram, with no request.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendProgram(SDebugProcessorProgram* psProgram)
{
	memcpy(GetBody(), psProgram, sizeof(SDebugProcessorProgram));
	((SDebugProcessorProgram*)GetBody())->szName[DEBUG_MODULE_NAME_SIZE - 1] = '\0';
	Send(DM_ProcessorProgram, 0, sizeof(SDebugProcessorProgram));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a breakpoint in uiBreakpointSpace (DEBUG_SPACE_ANY or a space's
// index plus one) is in space uiSpace (an index): every space of the main
// processor's is DEBUG_SPACE_ANY's, never another processor's, whose
// addresses are its own.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsInSpace(uint32 uiBreakpointSpace, size uiSpace)
{
	if (uiBreakpointSpace == DEBUG_SPACE_ANY)
	{
		return !IsOtherProcessorSpace(uiSpace);
	}
	return uiBreakpointSpace == uiSpace + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether space uiSpace (an index) is a processor's other than the main
// one's.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsOtherProcessorSpace(size uiSpace)
{
	size	i;

	for (i = 1; i < mpcTarget->NumProcessors(); i++)
	{
		if (mpcTarget->GetProcessorSpace(i) == uiSpace + 1)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Chooses the processor a request (of uiType) names, or answers it with
// an error if there is no such processor.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::Choose(uint32 uiType, uint32 uiProcessor)
{
	if ((uiProcessor >= mpcTarget->NumProcessors()) || !mpcTarget->SelectProcessor(uiProcessor))
	{
		Error(uiType, "No such processor.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Chooses the processor a request's SDebugProcessorChoice names.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::ChooseIn(uint32 uiType, void* pvData, size uiSize)
{
	if (uiSize < sizeof(SDebugProcessorChoice))
	{
		Error(uiType, "Message too short.");
		return false;
	}
	return Choose(uiType, ((SDebugProcessorChoice*)pvData)->uiProcessor);
}


//////////////////////////////////////////////////////////////////////////
//
// The processes started and ended and the modules loaded since the last
// tick, and each program a processor was given, to the debugger.  One
// started, loaded or given while running stops it before it runs, so the
// debugger can give it its breakpoints.  A process
// that failed a check stops it too (DS_Break), before the process ends.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendEvents(void)
{
	EDebugProcessEvent	eProcessEvent;
	SDebugProcess		sProcess;
	EDebugModuleEvent		eModuleEvent;
	SDebugModule			sModule;
	SDebugProcessorProgram	sProgram;
	EDebugStop				eStop;
	size					i;
	bool					bStop;

	bStop = false;
	eStop = DS_Process;
	while (mbConnected && mpcTarget->TakeProcessEvent(&eProcessEvent, &sProcess))
	{
		for (i = mcProfilers.NumCounting(); (eProcessEvent == DPE_Ended) && (i > 0); i--)
		{
			if (mcProfilers.GetCounting(i - 1)->GetProcess() == sProcess.uiProcess)
			{
				EndProfiler(mcProfilers.GetCounting(i - 1), 0);
			}
		}
		SendProcess((eProcessEvent == DPE_Started) ? DM_ProcessStarted : DM_ProcessEnded, &sProcess);
		bStop |= eProcessEvent == DPE_Started;
	}
	while (mbConnected && mpcTarget->TakeModuleEvent(&eModuleEvent, &sModule))
	{
		if (eModuleEvent == DME_Loaded)
		{
			SendModule(&sModule);
			if (!bStop)
			{
				eStop = DS_Module;
			}
			bStop = true;
		}
		else
		{
			EndProfile(0);
			Send(DM_ModulesCleared, 0, 0);
		}
	}
	while (mbConnected && mpcTarget->TakeProgramEvent(&sProgram))
	{
		SendProgram(&sProgram);
		if (sProgram.szName[0] != '\0')
		{
			if (!bStop)
			{
				eStop = DS_Program;
			}
			bStop = true;
		}
	}
	if (mbConnected && mpcTarget->TakeBreak(&sProcess, &muiBreakAddress))
	{
		eStop = DS_Break;
		bStop = true;
	}
	if (bStop && (meState == DSS_Running))
	{
		mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
		Stop(eStop);
	}
}




//////////////////////////////////////////////////////////////////////////
//
// After a step the instruction at the program address is executed first,
// even at a breakpoint, so Continue goes on from the step instead of
// stopping where it is.  After a breakpoint the target executes it itself.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Continue(void)
{
	CChars	szLine;

	if (meState == DSS_Running)
	{
		SendRunning(false);
		return;
	}

	if (mbStepped)
	{
		mbStepped = false;
		if (!ForceStep())
		{
			StopAfterStep();
			return;
		}
	}
	mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
	if (mpcTarget->IsStopped())
	{
		Stop(DS_Stopped);
		return;
	}

	meState = DSS_Running;
	if (mbWatchLog)
	{
		szLine.Init("continue at $");
		szLine.AppendHex(mpcTarget->GetProgramAddress(), 6);
		LogLine(&szLine);
		szLine.Kill();
	}
	SendRunning(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Answered by a stop even when it is already stopped.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Pause(void)
{
	mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
	Stop(DS_Pause);
}


//////////////////////////////////////////////////////////////////////////
//
// Each instruction is executed even if it is at a breakpoint: the
// debugger asked for it.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Step(void* pvData, size uiSize)
{
	SDebugStep*	psStep;
	uint32		i;

	if (uiSize < sizeof(SDebugStep))
	{
		Error(DM_Step, "Message too short.");
		return;
	}
	psStep = (SDebugStep*)pvData;
	if (!Choose(DM_Step, psStep->uiProcessor))
	{
		return;
	}

	for (i = 0; i < psStep->uiInstructions; i++)
	{
		if (!ForceStep())
		{
			break;
		}
	}
	StopAfterStep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StartStepRange(void* pvData, size uiSize)
{
	SDebugStepRange*	psStepRange;
	SDebugRange*		asRange;
	uint32				i;

	psStepRange = (SDebugStepRange*)pvData;
	if ((uiSize < sizeof(SDebugStepRange)) || (uiSize < sizeof(SDebugStepRange) + (size)psStepRange->uiCount * sizeof(SDebugRange)))
	{
		Error(DM_StepRange, "Message too short.");
		return;
	}
	if (!Choose(DM_StepRange, psStepRange->uiProcessor))
	{
		return;
	}

	masRanges.Kill();
	masRanges.Init();
	asRange = (SDebugRange*)&psStepRange[1];
	for (i = 0; i < psStepRange->uiCount; i++)
	{
		masRanges.Add(&asRange[i]);
	}
	StartStepping(psStepRange->uiOver != 0, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A call is stepped as a range of just itself, stepping over: until it
// returns to the instruction after it.  Anything else (or anything, if
// the target has no decoder) is one step.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StepOver(void* pvData, size uiSize)
{
	SDebugInstruction	sInstruction;
	SDebugRange			sRange;
	uint32				uiAddress;

	if (!ChooseIn(DM_StepOver, pvData, uiSize))
	{
		return;
	}
	uiAddress = mpcTarget->GetProgramAddress();
	if ((DecodeDebugInstructions(mpcTarget, uiAddress, 1, &sInstruction) != 1) || (sInstruction.uiKind != DI_Call))
	{
		ForceStep();
		StopAfterStep();
		return;
	}

	sRange.uiStart = uiAddress;
	sRange.uiEnd = uiAddress + sInstruction.uiLength;
	masRanges.Kill();
	masRanges.Init();
	masRanges.Add(&sRange);
	StartStepping(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Until a return that isn't of a call made since takes the stack above
// where it is now (the function's own pushes and pulls don't count).
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StepOut(void* pvData, size uiSize)
{
	if (!ChooseIn(DM_StepOut, pvData, uiSize))
	{
		return;
	}
	if (mpcTarget->GetDecoder() == NULL)
	{
		Error(DM_StepOut, "The emulator can't decode instructions.");
		return;
	}
	masRanges.Kill();
	masRanges.Init();
	StartStepping(false, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The first instruction is executed even at a breakpoint, then StepRange
// carries on, over as many Ticks as it takes.  If it doesn't stop now the
// debugger is told it is stepping.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StartStepping(bool bOver, bool bOut)
{
	mbOver = bOver;
	mbOut = bOut;
	muiDepth = mpcTarget->GetStackPointer();
	muiCalls = 0;
	muiStepProcess = mpcTarget->GetCurrentProcess();
	muiStepThread = mpcTarget->GetCurrentThread();
	mbLeftByCall = false;
	if (bOut)
	{
		if (!StepOutStep(true))
		{
			return;
		}
	}
	else if (!ForceStep())
	{
		StopAfterStep();
		return;
	}
	meState = DSS_Stepping;
	StepRange(DEBUG_STEPS_PER_TICK);
	if (meState == DSS_Stepping)
	{
		SendRunning(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One instruction of a step out, counting the calls it makes and their
// returns.  False when it has stopped: out of the function, at a
// breakpoint (bForce steps past one) or because the processor stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::StepOutStep(bool bForce)
{
	uint8	uiKind;
	bool	bStepped;

	if (!IsStepProcess())
	{
		bStepped = StepAway(bForce);
		if (!bStepped)
		{
			Stop(StopReason(DS_Step));
		}
		return bStepped;
	}
	uiKind = NextInstructionKind();
	bStepped = bForce ? ForceStep() : TargetStep();
	if (!bStepped)
	{
		Stop(StopReason(DS_Step));
		return false;
	}
	if (!IsStepProcess())
	{
		CountCallAway(uiKind);
		return true;
	}
	if (!CountCall(uiKind) && (uiKind == DI_Return) && (mpcTarget->GetStackPointer() > muiDepth))
	{
		Stop(DS_Step);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the processor is in the process the step started in: another
// process's code, or the kernel's when the step started in a process's,
// is stepped through without counting its calls or judging its stack (a
// kernel's stack or another process's isn't the step's).  A target
// without processes is always in DEBUG_PROCESS_ANY.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsStepProcess(void)
{
	return (mpcTarget->GetCurrentProcess() == muiStepProcess) && (mpcTarget->GetCurrentThread() == muiStepThread);
}


//////////////////////////////////////////////////////////////////////////
//
// An instruction of uiKind took the processor out of the step's process:
// a call (a COP into a kernel) is counted, and the return that comes back
// into the process closes it (StepAway).  An interrupt isn't an
// instruction's, so neither it nor its return is counted.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::CountCallAway(uint8 uiKind)
{
	mbLeftByCall = CountCall(uiKind) && (uiKind == DI_Call);
}


//////////////////////////////////////////////////////////////////////////
//
// One instruction outside the step's process (bForce steps past a
// breakpoint).  The return that brings the processor back into it closes
// the call that left it (CountCallAway).  False if it didn't step.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::StepAway(bool bForce)
{
	uint8	uiKind;
	bool	bStepped;

	uiKind = mbLeftByCall ? NextInstructionKind() : (uint8)DI_Other;
	bStepped = bForce ? ForceStep() : TargetStep();
	if (bStepped && mbLeftByCall && IsStepProcess())
	{
		mbLeftByCall = false;
		if (uiKind == DI_Return)
		{
			CountCall(uiKind);
		}
	}
	return bStepped;
}


//////////////////////////////////////////////////////////////////////////
//
// What the instruction at the program address is (EDebugInstruction):
// DI_Other if the target can't say.
//
//////////////////////////////////////////////////////////////////////////
uint8 CDebugServer::NextInstructionKind(void)
{
	SDebugInstruction	sInstruction;

	if (DecodeDebugInstructions(mpcTarget, mpcTarget->GetProgramAddress(), 1, &sInstruction) != 1)
	{
		return DI_Other;
	}
	return sInstruction.uiKind;
}


//////////////////////////////////////////////////////////////////////////
//
// An instruction of uiKind was stepped: a call opens one (muiCalls), a
// return closes one.  False for a return with none open (it leaves where
// the step started) or any other instruction.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::CountCall(uint8 uiKind)
{
	if (uiKind == DI_Call)
	{
		muiCalls++;
		return true;
	}
	if ((uiKind == DI_Return) && (muiCalls > 0))
	{
		muiCalls--;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Steps while the program address is in the ranges, or (stepping over)
// while a call it made hasn't returned (counted, as a step out counts
// them) or the stack is deeper than at its last instruction in them (an
// interrupt).  Code of the ranges a call runs (a function calling itself
// runs its line again) is the call's: only code with no call open is the
// step's.  The stack above that again closes any call still counted (an
// exception unwound).  A step out steps until it returns (StepOutStep).
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StepRange(size uiMaxSteps)
{
	size	i;
	uint32	uiStack;
	uint8	uiKind;

	for (i = 0; i < uiMaxSteps; i++)
	{
		if (mbOut)
		{
			if (!StepOutStep(false))
			{
				return;
			}
			continue;
		}

		if (!IsStepProcess())
		{
			if (!StepAway(false))
			{
				Stop(StopReason(DS_Stopped));
				return;
			}
			continue;
		}

		uiStack = mpcTarget->GetStackPointer();
		if ((muiCalls > 0) && (uiStack > muiDepth))
		{
			muiCalls = 0;
		}
		if (muiCalls == 0)
		{
			if (IsInRanges(mpcTarget->GetProgramAddress()))
			{
				muiDepth = uiStack;
			}
			else if (!mbOver || (uiStack >= muiDepth))
			{
				Stop(DS_Step);
				return;
			}
		}

		uiKind = mbOver ? NextInstructionKind() : (uint8)DI_Other;
		if (!TargetStep())
		{
			Stop(StopReason(DS_Stopped));
			return;
		}
		if (IsStepProcess())
		{
			CountCall(uiKind);
		}
		else
		{
			CountCallAway(uiKind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsInRanges(uint32 uiAddress)
{
	size			i;
	SDebugRange*	psRange;

	for (i = 0; i < masRanges.NumElements(); i++)
	{
		psRange = masRanges.Get(i);
		if ((uiAddress >= psRange->uiStart) && (uiAddress < psRange->uiEnd))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Stops at the reset, or runs on from it.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Reset(void* pvData, size uiSize)
{
	SDebugReset*	psReset;

	if (uiSize < sizeof(SDebugReset))
	{
		Error(DM_Reset, "Message too short.");
		return;
	}
	psReset = (SDebugReset*)pvData;

	EndProfile(0);
	mpcTarget->Reset();
	mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
	mbStepped = false;
	if (psReset->uiRun)
	{
		meState = DSS_Running;
		SendRunning(false);
	}
	else
	{
		Stop(DS_Reset);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// DM_Load and DM_WriteMemory.  Memory is written whether the target is
// running or not.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::WriteMemory(uint32 uiType, void* pvData, size uiSize)
{
	SDebugMemory*	psMemory;
	size			uiWritten;

	psMemory = (SDebugMemory*)pvData;
	if ((uiSize < sizeof(SDebugMemory)) || (uiSize < sizeof(SDebugMemory) + (size)psMemory->uiSize))
	{
		Error(uiType, "Message too short.");
		return;
	}

	uiWritten = mpcTarget->PokeIn(psMemory->uiSpace, psMemory->uiAddress, &psMemory[1], psMemory->uiSize);
	if (uiWritten != psMemory->uiSize)
	{
		Error(uiType, "Not all of it is memory.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Answered with DM_Memory: each range with the bytes there was memory for
// in its space, as many as fit.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::ReadMemory(void* pvData, size uiSize)
{
	SDebugMemoryList*	psList;
	SDebugMemoryList*	psReply;
	SDebugMemoryRange*	psRange;
	size				uiCount;
	size				uiBytes;
	size				uiLength;
	uint8*				puiBytes;
	size				ui;

	psList = (SDebugMemoryList*)pvData;
	if ((uiSize < sizeof(SDebugMemoryList)) || (psList->uiCount > DEBUG_MAX_MEMORY_RANGES) || (uiSize < sizeof(SDebugMemoryList) + psList->uiCount * sizeof(SDebugMemoryRange)))
	{
		Error(DM_ReadMemory, "Message too short.");
		return;
	}

	//The request is in the buffer the reply is built in: its ranges stay where they are, their bytes follow them.
	uiCount = psList->uiCount;
	psReply = (SDebugMemoryList*)GetBody();
	memmove(psReply, psList, sizeof(SDebugMemoryList) + uiCount * sizeof(SDebugMemoryRange));
	psRange = (SDebugMemoryRange*)&psReply[1];
	puiBytes = (uint8*)&psRange[uiCount];
	uiBytes = 0;
	for (ui = 0; ui < uiCount; ui++, psRange++)
	{
		uiLength = psRange->uiSize;
		if (uiLength > DEBUG_MAX_MEMORY - uiBytes)
		{
			uiLength = DEBUG_MAX_MEMORY - uiBytes;
		}
		uiLength = mpcTarget->PeekIn(psRange->uiSpace, psRange->uiAddress, &puiBytes[uiBytes], uiLength);
		psRange->uiSize = (uint32)uiLength;
		uiBytes += uiLength;
	}
	Send(DM_Memory, muiRequest, sizeof(SDebugMemoryList) + uiCount * sizeof(SDebugMemoryRange) + uiBytes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::WriteRegister(void* pvData, size uiSize)
{
	SDebugRegisterValue*	psValue;
	size					uiChosen;

	if (uiSize < sizeof(SDebugRegisterValue))
	{
		Error(DM_WriteRegister, "Message too short.");
		return;
	}
	psValue = (SDebugRegisterValue*)pvData;
	uiChosen = mpcTarget->GetSelectedProcessor();
	if (!Choose(DM_WriteRegister, psValue->uiProcessor))
	{
		return;
	}
	if ((psValue->uiRegister >= mpcTarget->NumRegisters()) || !mpcTarget->SetRegisterValue(psValue->uiRegister, psValue->uiValue))
	{
		Error(DM_WriteRegister, "Register can't be written.");
	}
	mpcTarget->SelectProcessor(uiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// The target's decoder's instructions, answered with DM_Disassembly.  If
// none of them starts at uiLand they start at uiLand instead.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Disassemble(void* pvData, size uiSize)
{
	SDebugDisassemble*	psRequest;
	SDebugDisassembly*	psReply;
	SDebugInstruction*	asInstructions;
	uint32				uiAddress;
	uint32				uiCount;
	uint32				uiLand;
	size				uiDecoded;
	size				i;
	size				uiChosen;
	bool				bLanded;

	if (uiSize < sizeof(SDebugDisassemble))
	{
		Error(DM_Disassemble, "Message too short.");
		return;
	}
	if (mpcTarget->GetDecoder() == NULL)
	{
		Error(DM_Disassemble, "The emulator can't decode instructions.");
		return;
	}

	//The request is in the buffer the reply is built in.
	psRequest = (SDebugDisassemble*)pvData;
	uiAddress = psRequest->uiAddress;
	uiCount = psRequest->uiCount;
	uiLand = psRequest->uiLand;
	uiChosen = mpcTarget->GetSelectedProcessor();
	if (!Choose(DM_Disassemble, psRequest->uiProcessor))
	{
		return;
	}
	if (uiCount > DEBUG_MAX_DISASSEMBLY)
	{
		uiCount = DEBUG_MAX_DISASSEMBLY;
	}

	psReply = (SDebugDisassembly*)GetBody();
	asInstructions = (SDebugInstruction*)&psReply[1];
	uiDecoded = DecodeDebugInstructions(mpcTarget, uiAddress, uiCount, asInstructions);
	if (uiLand != DEBUG_NO_ADDRESS)
	{
		bLanded = false;
		for (i = 0; i < uiDecoded; i++)
		{
			bLanded |= asInstructions[i].uiAddress == uiLand;
		}
		if (!bLanded)
		{
			uiDecoded = DecodeDebugInstructions(mpcTarget, uiLand, uiCount, asInstructions);
		}
	}

	mpcTarget->SelectProcessor(uiChosen);
	psReply->uiCount = (uint32)uiDecoded;
	psReply->uiPadding = 0;
	Send(DM_Disassembly, muiRequest, sizeof(SDebugDisassembly) + uiDecoded * sizeof(SDebugInstruction));
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger has gone: nothing stops the target now.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Detach(void)
{
	StopProfile();
	ClearBreakpoints();
	mpcTarget->WatchEvents(false);
	mbClosed = true;
	mbConnected = false;
	if (!mpcTarget->IsStopped())
	{
		meState = DSS_Running;
	}
	else
	{
		meState = DSS_Stopped;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One step of the target's: false at a breakpoint, if the processor
// stopped, or after a data breakpoint's access (a watched access that
// isn't one, IsDataBreakpointHit, is a step like any other: IsStrayWatch).
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::TargetStep(void)
{
	bool	bStepped;

	bStepped = mpcTarget->Step();
	LogAccess("step");
	bStepped = bStepped || IsStrayWatch();
	CheckWatchAliases();
	return bStepped;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a step ended only for a watched access that is no data
// breakpoint's: the stepped processor's, or another's that stopped it
// (GetStoppedProcessor) and isn't at a breakpoint.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsStrayWatch(void)
{
	size	uiChosen;
	size	uiStopped;
	bool	bStray;

	if (mpcTarget->IsStopped())
	{
		return false;
	}
	uiChosen = mpcTarget->GetSelectedProcessor();
	uiStopped = mpcTarget->GetStoppedProcessor();
	if (uiStopped == uiChosen)
	{
		return mpcTarget->IsAtWatch() && !IsDataBreakpointHit();
	}
	mpcTarget->SelectProcessor(uiStopped);
	bStray = !mpcTarget->IsAtBreakpoint() && mpcTarget->IsAtWatch() && !IsDataBreakpointHit();
	mpcTarget->SelectProcessor(uiChosen);
	return bStray;
}


//////////////////////////////////////////////////////////////////////////
//
// A step that the target refused at a breakpoint is executed anyway.
// False if the processor stopped, or a data breakpoint stopped it.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::ForceStep(void)
{
	if (TargetStep())
	{
		return true;
	}
	if (mpcTarget->IsAtBreakpoint())
	{
		return TargetStep();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The main processor's space and processes, for a stop of any processor:
// another's space is its own, as the welcome says, and it runs in no
// process.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::FillStopPlace(SDebugStopped* psStopped)
{
	size	uiChosen;

	uiChosen = mpcTarget->GetSelectedProcessor();
	mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
	psStopped->uiSpace = mpcTarget->GetCurrentSpace();
	psStopped->uiProcess = mpcTarget->GetCurrentProcess();
	psStopped->uiUserProcess = mpcTarget->GetUserProcess();
	mpcTarget->SelectProcessor(uiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// Where each processor is stopped, for a stop (the first
// DEBUG_MAX_PROCESSORS): its address, space, process and user process,
// each chosen in turn and the chosen one again.  One that can't be
// chosen, or isn't there, is in no space or process.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::FillProcessorPlaces(SDebugStopped* psStopped)
{
	size	uiChosen;
	size	i;

	for (i = 0; i < DEBUG_MAX_PROCESSORS; i++)
	{
		psStopped->auiProcessorSpaces[i] = DEBUG_SPACE_ANY;
		psStopped->auiProcessorProcesses[i] = DEBUG_PROCESS_ANY;
		psStopped->auiProcessorUserProcesses[i] = DEBUG_PROCESS_ANY;
	}
	uiChosen = mpcTarget->GetSelectedProcessor();
	for (i = 0; (i < mpcTarget->NumProcessors()) && (i < DEBUG_MAX_PROCESSORS); i++)
	{
		if (mpcTarget->SelectProcessor(i))
		{
			psStopped->auiProcessorAddresses[i] = mpcTarget->GetProgramAddress();
			psStopped->auiProcessorSpaces[i] = mpcTarget->GetCurrentSpace();
			psStopped->auiProcessorProcesses[i] = mpcTarget->GetCurrentProcess();
			psStopped->auiProcessorUserProcesses[i] = mpcTarget->GetUserProcess();
		}
	}
	mpcTarget->SelectProcessor(uiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// Why the target stopped a step or a run: at a breakpoint, by itself or
// after a data breakpoint's access; eOtherwise if none of those.  The
// processor at a breakpoint (another than the one stepped, perhaps) is
// chosen, so the stop is of it.
//
//////////////////////////////////////////////////////////////////////////
EDebugStop CDebugServer::StopReason(EDebugStop eOtherwise)
{
	mpcTarget->SelectProcessor(mpcTarget->GetStoppedProcessor());
	if (mpcTarget->IsAtBreakpoint())
	{
		return DS_Breakpoint;
	}
	if (mpcTarget->IsStopped())
	{
		return DS_Stopped;
	}
	if (IsDataBreakpointHit())
	{
		return DS_DataBreakpoint;
	}
	return eOtherwise;
}


//////////////////////////////////////////////////////////////////////////
//
// After the target ran: whether it stopped at a breakpoint, by itself or
// after a data breakpoint's access.  A watched access that isn't one only
// ended the run early: the next Tick runs on.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::CheckRun(void)
{
	EDebugStop	eReason;

	eReason = StopReason(DS_Step);
	if (eReason != DS_Step)
	{
		Stop(eReason);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A step that another processor stopped, at its breakpoint or after a data
// breakpoint's access, is that one's stop (StopReason); a watched access
// of another's that is no data breakpoint's leaves it the stepped one's.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StopAfterStep(void)
{
	EDebugStop	eReason;
	size		uiChosen;

	if (mpcTarget->IsStopped())
	{
		Stop(DS_Stopped);
		return;
	}
	uiChosen = mpcTarget->GetSelectedProcessor();
	if (mpcTarget->GetStoppedProcessor() != uiChosen)
	{
		eReason = StopReason(DS_Step);
		if (eReason != DS_Step)
		{
			Stop(eReason);
			return;
		}
		mpcTarget->SelectProcessor(uiChosen);
	}
	Stop(IsDataBreakpointHit() ? DS_DataBreakpoint : DS_Step);
}


//////////////////////////////////////////////////////////////////////////
//
// The target is stopped; the debugger is told why, where, and the
// registers, with the ID of the request that last moved it.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Stop(EDebugStop eReason)
{
	SDebugStopped*		psStopped;
	SDebugBreakpoint*	psBreakpoint;
	uint32				uiDataAddress;
	bool				bDataWrite;

	meState = DSS_Stopped;
	mbStepped = eReason == DS_Step;
	if (!mbConnected)
	{
		LogStop(eReason, NULL, 0, false);
		return;
	}

	psStopped = (SDebugStopped*)GetBody();
	memset(psStopped, 0, sizeof(SDebugStopped));
	psStopped->uiReason = eReason;
	psStopped->uiAddress = mpcTarget->GetProgramAddress();
	psStopped->uiProcessor = (uint32)mpcTarget->GetSelectedProcessor();
	FillStopPlace(psStopped);
	FillProcessorPlaces(psStopped);
	if (eReason == DS_Break)
	{
		psStopped->uiDataAddress = muiBreakAddress;
	}
	uiDataAddress = 0;
	bDataWrite = false;
	psBreakpoint = (eReason == DS_DataBreakpoint) ? FindDataBreakpointHit(&uiDataAddress, &bDataWrite) : NULL;
	if (psBreakpoint)
	{
		psStopped->uiDataAddress = uiDataAddress;
		psStopped->uiDataWrite = bDataWrite;
		psStopped->uiDataBreakpoint = psBreakpoint->uiAddress;
		psStopped->uiDataBytes = (uint32)mpcTarget->PeekIn(psBreakpoint->uiSpace, psBreakpoint->uiAddress, psStopped->auiData, psBreakpoint->uiBytes);
	}
	psStopped->uiNumRegisters = (uint32)AppendRegisters((uint64*)&psStopped[1]);
	LogStop(eReason, psBreakpoint, uiDataAddress, bDataWrite);
	Send(DM_Stopped, muiMotionRequest, sizeof(SDebugStopped) + psStopped->uiNumRegisters * sizeof(uint64));
}


//////////////////////////////////////////////////////////////////////////
//
// A line of the watch log, if there is one, written now: the emulator may
// be killed at any time.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::LogLine(CChars* pszLine)
{
	if (mbWatchLog)
	{
		pszLine->AppendNewLine();
		mcWatchLog.Write(pszLine->Text(), 1, pszLine->Length());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The data breakpoints the target's watches were just filled from.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::LogDataBreakpoints(void)
{
	SDebugBreakpoint*	psBreakpoint;
	CChars				szLine;
	size				i;

	if (!mbWatchLog)
	{
		return;
	}
	szLine.Init("watches filled: ");
	szLine.Append((uint64)masDataBreakpoints.NumElements());
	szLine.Append(" data breakpoints");
	LogLine(&szLine);
	for (i = 0; i < masDataBreakpoints.NumElements(); i++)
	{
		psBreakpoint = masDataBreakpoints.Get(i);
		szLine.Clear();
		szLine.Append("  $");
		szLine.AppendHex(psBreakpoint->uiAddress, 6);
		szLine.Append(", ");
		szLine.Append(psBreakpoint->uiBytes);
		szLine.Append(" bytes, space ");
		szLine.AppendHex(psBreakpoint->uiSpace);
		szLine.Append(", process ");
		szLine.AppendHex(psBreakpoint->uiProcess);
		szLine.Append((psBreakpoint->uiKind == DBK_ReadWrite) ? ", reads and writes" : ", writes");
		szLine.Append(psBreakpoint->uiEnabled ? ", enabled" : ", disabled");
		LogLine(&szLine);
	}
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The watched access that ended a run or a step (szAfter), if one did: the
// processor that made it, where, and the data breakpoint it is, or that it
// is none (the target runs on).
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::LogAccess(const char* szAfter)
{
	const SDataWatchHit*	psHit;
	SDebugBreakpoint*		psBreakpoint;
	CChars					szLine;
	size					uiChosen;
	size					uiStopped;
	size					uiOtherSpace;
	uint32					uiAddress;
	bool					bOther;

	if (!mbWatchLog || !mpcTarget->CanWatch())
	{
		return;
	}
	uiChosen = mpcTarget->GetSelectedProcessor();
	uiStopped = mpcTarget->GetStoppedProcessor();
	mpcTarget->SelectProcessor(uiStopped);
	if (mpcTarget->IsAtWatch())
	{
		psHit = mpcTarget->GetWatchHit();
		bOther = (psHit == NULL) || !psHit->bHit;
		if (bOther)
		{
			psHit = mpcTarget->GetOtherWatchHit(&uiOtherSpace);
		}
		szLine.Init(szAfter);
		szLine.Append(psHit->bWrite ? ": write of $" : ": read of $");
		szLine.AppendHex(psHit->uiAddress, 6);
		if (bOther)
		{
			szLine.Append(" in other space ");
			szLine.Append((uint64)uiOtherSpace);
		}
		szLine.Append(" by processor ");
		szLine.Append((uint64)uiStopped);
		szLine.Append(" at $");
		szLine.AppendHex(mpcTarget->GetProgramAddress(), 6);
		szLine.Append(", space ");
		szLine.AppendHex(mpcTarget->GetCurrentSpace());
		szLine.Append(", process ");
		szLine.AppendHex(mpcTarget->GetCurrentProcess());
		psBreakpoint = FindDataBreakpointHit(&uiAddress);
		if (psBreakpoint)
		{
			szLine.Append(": data breakpoint $");
			szLine.AppendHex(psBreakpoint->uiAddress, 6);
			szLine.Append(psBreakpoint->uiEnabled ? "" : " (disabled)");
		}
		else
		{
			szLine.Append(": no data breakpoint's");
		}
		LogLine(&szLine);
		szLine.Kill();
	}
	mpcTarget->SelectProcessor(uiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// A stop, as the debugger is told of it (or would be, with none attached):
// why and where, and for a data breakpoint's which one, the byte and
// whether it was written.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::LogStop(EDebugStop eReason, SDebugBreakpoint* psBreakpoint, uint32 uiDataAddress, bool bDataWrite)
{
	CChars	szLine;

	if (!mbWatchLog)
	{
		return;
	}
	szLine.Init("stop: ");
	szLine.Append(((size)eReason < sizeof(gaszDebugStopNames) / sizeof(gaszDebugStopNames[0])) ? gaszDebugStopNames[eReason] : "?");
	szLine.Append(" at $");
	szLine.AppendHex(mpcTarget->GetProgramAddress(), 6);
	szLine.Append(" by processor ");
	szLine.Append((uint64)mpcTarget->GetSelectedProcessor());
	if (!mbConnected)
	{
		szLine.Append(", no debugger to tell");
	}
	else if (psBreakpoint)
	{
		szLine.Append(", data breakpoint $");
		szLine.AppendHex(psBreakpoint->uiAddress, 6);
		szLine.Append(bDataWrite ? " written at $" : " read at $");
		szLine.AppendHex(uiDataAddress, 6);
	}
	else if (eReason == DS_DataBreakpoint)
	{
		szLine.Append(", but no data breakpoint found");
	}
	LogLine(&szLine);
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendRunning(bool bStepping)
{
	SDebugRunning*	psRunning;

	if (!mbConnected)
	{
		return;
	}
	psRunning = (SDebugRunning*)GetBody();
	psRunning->uiStepping = bStepping;
	Send(DM_Running, muiMotionRequest, sizeof(SDebugRunning));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendWelcome(void)
{
	SDebugWelcome*	psWelcome;
	SDebugRegister*	asRegister;
	size			uiNumRegisters;
	size			i;

	uiNumRegisters = mpcTarget->NumRegisters();
	if (uiNumRegisters > DEBUG_MAX_REGISTERS)
	{
		uiNumRegisters = DEBUG_MAX_REGISTERS;
	}

	psWelcome = (SDebugWelcome*)GetBody();
	memset(psWelcome, 0, sizeof(SDebugWelcome));
	psWelcome->uiVersion = DEBUG_PROTOCOL_VERSION;
	psWelcome->uiAddressBits = (uint32)mpcTarget->NumAddressBits();
	psWelcome->uiAddressFormat = (uint32)mpcTarget->GetAddressFormat();
	psWelcome->uiCapabilities = ((mpcTarget->GetDecoder() != NULL) ? DEBUG_CAN_DECODE : 0) | (mpcTarget->HasProcesses() ? DEBUG_CAN_PROCESSES : 0) |
								 (mpcTarget->HasModules() ? DEBUG_CAN_MODULES : 0) | (mpcTarget->CanWatch() ? DEBUG_CAN_WATCH : 0) |
								 (mpcTarget->CanProfile() ? DEBUG_CAN_PROFILE : 0) | ((mpcTarget->NumProcessors() > 1) ? DEBUG_CAN_PROCESSORS : 0) |
								 (mpcTarget->HasThreads() ? DEBUG_CAN_THREADS : 0);
	psWelcome->uiNumRegisters = (uint32)uiNumRegisters;
	strncpy(psWelcome->szProcessor, mpcTarget->GetProcessorName(), DEBUG_PROCESSOR_NAME_SIZE - 1);
	psWelcome->uiNumSpaces = (uint32)mpcTarget->NumBreakpointSpaces();
	if (psWelcome->uiNumSpaces > DEBUG_MAX_SPACES)
	{
		psWelcome->uiNumSpaces = DEBUG_MAX_SPACES;
	}
	for (i = 0; i < psWelcome->uiNumSpaces; i++)
	{
		strncpy(psWelcome->aszSpaces[i], mpcTarget->GetBreakpointSpaceName(i), DEBUG_SPACE_NAME_SIZE - 1);
	}
	psWelcome->uiNumProcessors = (uint32)mpcTarget->NumProcessors();
	if (psWelcome->uiNumProcessors > DEBUG_MAX_PROCESSORS)
	{
		psWelcome->uiNumProcessors = DEBUG_MAX_PROCESSORS;
	}
	for (i = 0; i < psWelcome->uiNumProcessors; i++)
	{
		strncpy(psWelcome->asProcessors[i].szName, mpcTarget->GetProcessorTitle(i), DEBUG_PROCESSOR_NAME_SIZE - 1);
		psWelcome->asProcessors[i].uiSpace = mpcTarget->GetProcessorSpace(i);
	}

	asRegister = (SDebugRegister*)&psWelcome[1];
	for (i = 0; i < uiNumRegisters; i++)
	{
		memset(&asRegister[i], 0, sizeof(SDebugRegister));
		mpcTarget->GetRegister(i, &asRegister[i]);
	}
	Send(DM_Welcome, muiRequest, sizeof(SDebugWelcome) + uiNumRegisters * sizeof(SDebugRegister));
}


//////////////////////////////////////////////////////////////////////////
//
// DM_Stopped (as if it had just stopped) or DM_Running.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendState(void)
{
	if (meState == DSS_Stopped)
	{
		Stop(mbStepped ? DS_Step : DS_Start);
	}
	else
	{
		SendRunning(meState == DSS_Stepping);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendRegisters(void* pvData, size uiSize)
{
	SDebugRegisters*	psRegisters;
	size				uiChosen;
	uint32				uiProcessor;

	uiChosen = mpcTarget->GetSelectedProcessor();
	if (!ChooseIn(DM_ReadRegisters, pvData, uiSize))
	{
		return;
	}
	uiProcessor = ((SDebugProcessorChoice*)pvData)->uiProcessor;
	psRegisters = (SDebugRegisters*)GetBody();
	memset(psRegisters, 0, sizeof(SDebugRegisters));
	psRegisters->uiProcessor = uiProcessor;
	psRegisters->uiAddress = mpcTarget->GetProgramAddress();
	psRegisters->uiNumRegisters = (uint32)AppendRegisters((uint64*)&psRegisters[1]);
	mpcTarget->SelectProcessor(uiChosen);
	Send(DM_Registers, muiRequest, sizeof(SDebugRegisters) + psRegisters->uiNumRegisters * sizeof(uint64));
}


//////////////////////////////////////////////////////////////////////////
//
// The threads of the process DM_ReadThreads names (the main processor's),
// each with its registers.  A target without threads has none.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::SendThreads(void* pvData, size uiSize)
{
	SDebugThreads*	psThreads;
	SDebugThread*	psThread;
	uint32			uiProcess;
	size			uiChosen;
	size			uiCount;
	size			i;

	if (uiSize < sizeof(SDebugThreadChoice))
	{
		Error(DM_ReadThreads, "Message too short.");
		return;
	}
	uiProcess = ((SDebugThreadChoice*)pvData)->uiProcess;
	uiChosen = mpcTarget->GetSelectedProcessor();
	mpcTarget->SelectProcessor(DEBUG_PROCESSOR_MAIN);
	psThreads = (SDebugThreads*)GetBody();
	memset(psThreads, 0, sizeof(SDebugThreads));
	psThreads->uiProcess = uiProcess;
	psThreads->uiRunning = mpcTarget->GetCurrentThread();
	psThreads->uiNumRegisters = (uint32)((mpcTarget->NumRegisters() < DEBUG_THREAD_REGISTERS) ? mpcTarget->NumRegisters() : DEBUG_THREAD_REGISTERS);
	psThread = (SDebugThread*)&psThreads[1];
	uiCount = mpcTarget->NumThreads(uiProcess);
	for (i = 0; (i < uiCount) && (psThreads->uiCount < DEBUG_MAX_THREADS); i++)
	{
		memset(psThread, 0, sizeof(SDebugThread));
		if (mpcTarget->GetThread(uiProcess, i, psThread))
		{
			psThread++;
			psThreads->uiCount++;
		}
	}
	mpcTarget->SelectProcessor(uiChosen);
	Send(DM_Threads, muiRequest, sizeof(SDebugThreads) + psThreads->uiCount * sizeof(SDebugThread));
}


//////////////////////////////////////////////////////////////////////////
//
// The registers' values at puiDest.  Returns how many.
//
//////////////////////////////////////////////////////////////////////////
size CDebugServer::AppendRegisters(uint64* puiDest)
{
	size	uiNumRegisters;
	size	i;

	uiNumRegisters = mpcTarget->NumRegisters();
	if (uiNumRegisters > DEBUG_MAX_REGISTERS)
	{
		uiNumRegisters = DEBUG_MAX_REGISTERS;
	}
	for (i = 0; i < uiNumRegisters; i++)
	{
		puiDest[i] = mpcTarget->GetRegisterValue(i);
	}
	return uiNumRegisters;
}


//////////////////////////////////////////////////////////////////////////
//
// With the ID of the request being handled.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Error(uint32 uiType, const char* szText)
{
	SDebugError*	psError;

	psError = (SDebugError*)GetBody();
	memset(psError, 0, sizeof(SDebugError));
	psError->uiType = uiType;
	strncpy(psError->szText, szText, DEBUG_MAX_TEXT - 1);
	Send(DM_Error, muiRequest, sizeof(SDebugError));
}


//////////////////////////////////////////////////////////////////////////
//
// Where a reply's struct is built, after its header.
//
//////////////////////////////////////////////////////////////////////////
uint8* CDebugServer::GetBody(void) const
{
	return &mpuiMessage[sizeof(SDebugHeader)];
}


//////////////////////////////////////////////////////////////////////////
//
// Sends the uiBodySize bytes built at GetBody, after a header with
// uiRequest.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Send(uint32 uiType, uint32 uiRequest, size uiBodySize)
{
	SDebugHeader*	psHeader;

	if (mbClosed || (mpcChannel == NULL))
	{
		return;
	}
	psHeader = (SDebugHeader*)mpuiMessage;
	psHeader->uiRequest = uiRequest;
	psHeader->uiReserved = 0;
	mpcChannel->Send(uiType, mpuiMessage, sizeof(SDebugHeader) + uiBodySize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EDebugServerState CDebugServer::GetState(void) const
{
	return meState;
}


//////////////////////////////////////////////////////////////////////////
//
// DM_Hello has been received and the debugger hasn't gone.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsConnected(void) const
{
	return mbConnected;
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger detached or its channel closed.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsClosed(void) const
{
	return mbClosed;
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger sent DM_Quit.
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::IsQuitting(void) const
{
	return mbQuit;
}


//////////////////////////////////////////////////////////////////////////
//
// A part of a program to count (SDebugProfileData then its bytes): the
// parts come in order, one program's before the next's, and with the last
// it is counted as its ID (uiProfile), the target given the profilers
// again and the breakpoints cleared.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::Profile(void* pvData, size uiSize)
{
	SDebugProfileData*	psData;

	if (!mpcTarget->CanProfile())
	{
		Error(DM_Profile, "The target can't profile.");
		return;
	}
	if (uiSize < sizeof(SDebugProfileData))
	{
		Error(DM_Profile, "Message too short.");
		return;
	}
	psData = (SDebugProfileData*)pvData;
	if ((psData->uiProfile < DEBUG_PROFILE_FIRST) || (psData->uiProfile >= DEBUG_PROFILE_FIRST + DEBUG_MAX_PROFILES))
	{
		Error(DM_Profile, "No such profile ID.");
		return;
	}
	if (mcProfilers.Get(psData->uiProfile) != NULL)
	{
		Error(DM_Profile, "Already profiling.");
		return;
	}
	if (psData->uiOffset == 0)
	{
		macProfile.ReInit();
		muiPartProfile = psData->uiProfile;
	}
	if ((psData->uiSize > uiSize - sizeof(SDebugProfileData)) || (psData->uiSize > DEBUG_MAX_MEMORY) || ((size)psData->uiOffset != macProfile.NumElements()) ||
		((uint64)psData->uiOffset + psData->uiSize > psData->uiTotal) || (psData->uiProfile != muiPartProfile))
	{
		macProfile.ReInit();
		Error(DM_Profile, "Profile part out of order.");
		return;
	}
	macProfile.Add((char*)&psData[1], psData->uiSize);
	if (macProfile.NumElements() < psData->uiTotal)
	{
		return;
	}

	ClearBreakpoints();
	if (!mcProfilers.Start(psData->uiProfile, macProfile.GetData(), macProfile.NumElements(), psData->uiSpace, psData->uiProcess))
	{
		macProfile.ReInit();
		Error(DM_Profile, "Not a profile's program.");
		return;
	}
	macProfile.ReInit();
	mpcTarget->SetProfilers(&mcProfilers);
}


//////////////////////////////////////////////////////////////////////////
//
// Every count is over, if there are any (EndProfiler), in the order they
// started, with uiRequest (the DM_EndProfile's, or 0).
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::EndProfile(uint32 uiRequest)
{
	while (mcProfilers.IsCounting())
	{
		EndProfiler(mcProfilers.GetCounting(0), uiRequest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcProfiler's count is over: the target is given the ones still
// counting (NULL if none) and what it counted is sent in parts
// (DM_ProfileCounts, with its ID), with uiRequest.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::EndProfiler(CDebugProfiler* pcProfiler, uint32 uiRequest)
{
	SDebugProfileData*	psData;
	CArrayChar			acCounts;
	uint32				uiSpace;
	uint32				uiProcess;
	uint32				uiProfile;
	size				uiDone;
	size				uiPart;
	bool				bWritten;

	uiSpace = pcProfiler->GetSpace();
	uiProcess = pcProfiler->GetProcess();
	uiProfile = pcProfiler->GetProfile();
	acCounts.Init();
	bWritten = mcProfilers.End(pcProfiler, &acCounts);
	mpcTarget->SetProfilers(mcProfilers.IsCounting() ? &mcProfilers : NULL);
	if (!bWritten)
	{
		acCounts.Kill();
		Error(DM_EndProfile, "The counts couldn't be written.");
		return;
	}
	uiDone = 0;
	do
	{
		uiPart = acCounts.NumElements() - uiDone;
		if (uiPart > DEBUG_MAX_MEMORY)
		{
			uiPart = DEBUG_MAX_MEMORY;
		}
		psData = (SDebugProfileData*)GetBody();
		memset(psData, 0, sizeof(SDebugProfileData));
		psData->uiOffset = (uint32)uiDone;
		psData->uiSize = (uint32)uiPart;
		psData->uiTotal = (uint32)acCounts.NumElements();
		psData->uiSpace = uiSpace;
		psData->uiProcess = uiProcess;
		psData->uiProfile = uiProfile;
		memcpy(&psData[1], acCounts.GetData() + uiDone, uiPart);
		Send(DM_ProfileCounts, uiRequest, sizeof(SDebugProfileData) + uiPart);
		uiDone += uiPart;
	}
	while (uiDone < acCounts.NumElements());
	acCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The counts are over and thrown away: the debugger went.
//
//////////////////////////////////////////////////////////////////////////
void CDebugServer::StopProfile(void)
{
	if (mcProfilers.IsCounting())
	{
		mpcTarget->SetProfilers(NULL);
		mcProfilers.Stop();
	}
	macProfile.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A profiled session takes no breakpoints: one set, added or enabled
// while counting is refused (DM_Error).
//
//////////////////////////////////////////////////////////////////////////
bool CDebugServer::RefuseWhileProfiling(uint32 uiType)
{
	if (mcProfilers.IsCounting() && ((uiType == DM_SetBreakpoints) || (uiType == DM_AddBreakpoint) || (uiType == DM_EnableBreakpoint) || (uiType == DM_EnableAllBreakpoints)))
	{
		Error(uiType, "A profiled session takes no breakpoints.");
		return true;
	}
	return false;
}
