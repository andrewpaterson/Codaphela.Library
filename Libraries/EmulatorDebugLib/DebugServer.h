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
#ifndef __DEBUG_SERVER_H__
#define __DEBUG_SERVER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DiskFile.h"
#include "ThreadLib/ProcessChannel.h"
#include "DebugProtocol.h"
#include "DebugTarget.h"
#include "DebugProfiler.h"


#define DEBUG_STEPS_PER_TICK	0x10000		//The most steps of a DM_StepRange in one Tick.


enum EDebugServerState
{
	DSS_Stopped,
	DSS_Running,
	DSS_Stepping,	//A DM_StepRange, DM_StepOver or DM_StepOut, over as many Ticks as it takes.
};


typedef CArrayTemplate<SDebugRange>			CArrayDebugRanges;
typedef CArrayTemplate<SDebugBreakpoint>	CArrayDebugBreakpoints;


//The emulator's end of a debugging connection: it does what the debugger's messages ask to a CDebugTarget and
//tells the debugger when the target stops.  The channel is connected before Init or Attach and is not owned; with
//none the target just runs (or holds stopped) until a debugger is attached.
//
//The emulator calls Tick as often as it would run the processor (each window tick), with the budget it would
//run it for.  Tick reads the messages that have arrived, then runs the target for the budget if it is running,
//or carries on a step.  It never waits.  A server starts stopped (bStopped) or running.
//
//If the debugger detaches or its channel closes the breakpoints are cleared and the target runs on; another
//channel can then be attached.
//
//Data breakpoints are the server's (masDataBreakpoints): it fills the target's watches from them, and a watched
//access stops only if one of them is for the space and process the target is in, so the target can watch
//addresses more widely (one set for a mode's every process).  An access in a space that is only aliases (another
//bus master's, CDebugTarget::GetOtherWatchHit) stops if it is an alias of one.  The watches are filled again when
//the target's aliases move (CDebugTarget::TakeWatchAliasesChanged).
//
//With a watch log (LogWatches, the emulator's DEBUG_ARGUMENT_WATCH_LOG) every change to the data breakpoints, each
//watched access that ends a run or a step (a data breakpoint's or not), each stop sent and each continue go to its file
//a line at a time as they happen, so it is all there however the emulator ends: where a data breakpoint's stop went
//missing, it says whether the emulator saw the access and told of it.
//
//A target that can profile counts programs for the debugger (DM_Profile): the server keeps a profiler for each
//(mcProfilers, by the ID the debugger gives it), gives them to the target when a program's last part comes, and sends
//what each counted (DM_ProfileCounts, with its ID) when the process it counts ends, or all of them when the computer
//resets or the debugger asks (DM_EndProfile: one, version 15, or all).  If the debugger goes the counts are thrown
//away.
class CDebugServer
{
protected:
	CProcessChannel*	mpcChannel;
	CDebugTarget*		mpcTarget;
	uint8*				mpuiMessage;	//DEBUG_MAX_MESSAGE bytes, for each message received and sent: the header then the body.
	EDebugServerState	meState;
	bool				mbStepped;		//The last stop was the end of a step: Continue executes that instruction first.
	bool				mbConnected;	//DM_Hello has been received.
	bool				mbClosed;		//The channel closed or the debugger detached.
	bool				mbQuit;
	uint32				muiRequest;			//The ID of the request being handled.
	uint32				muiBreakAddress;	//The last DS_Break's process's break call.
	uint32				muiMotionRequest;	//The ID of the last request that moved the processor: its state messages have it.

	CArrayDebugRanges	masRanges;		//A DM_StepRange's.
	CArrayDebugBreakpoints	masDataBreakpoints;
	bool				mbOver;
	bool				mbOut;			//A DM_StepOut: steps until a return of its own takes the stack above muiDepth.
	uint32				muiDepth;		//The stack pointer at the step's last instruction in a range, or where a step out started.
	size				muiCalls;		//Calls a step over or out has made that haven't returned.
	uint32				muiStepProcess;	//The process a step or step out started in (GetCurrentProcess): only its code ends one.
	uint32				muiStepThread;	//And its thread (GetCurrentThread): another thread running the same code doesn't.
	bool				mbLeftByCall;	//It was left by a call counted in muiCalls (a COP into a kernel): the return into it closes it.

	CDiskFile			mcWatchLog;		//LogWatches' file, open if mbWatchLog.
	bool				mbWatchLog;

	CDebugProfilers		mcProfilers;
	CArrayChar			macProfile;		//The parts of the program coming that have come (DM_Profile).
	uint32				muiPartProfile;	//Its ID.

public:
	void				Init(CProcessChannel* pcChannel, CDebugTarget* pcTarget, bool bStopped = true);
	void				Kill(void);
	void				Attach(CProcessChannel* pcChannel);

	void				Tick(uint64 uiBudget);
	void				Poll(void);
	void				ResetTarget(void);
	bool				LogWatches(const char* szFile);

	EDebugServerState	GetState(void) const;
	bool				IsConnected(void) const;
	bool				IsClosed(void) const;
	bool				IsQuitting(void) const;

protected:
	void				Handle(uint32 uiType, uint8* puiData, size uiSize);
	void				HandleBody(uint32 uiType, void* pvData, size uiSize);
	void				Hello(void* pvData, size uiSize);
	void				SetBreakpoints(void* pvData, size uiSize);
	void				ChangeBreakpoint(uint32 uiChange, SDebugBreakpoint* psBreakpoint, uint32 uiType);
	void				ChangeDataBreakpoint(uint32 uiChange, SDebugBreakpoint* psBreakpoint, uint32 uiType);
	void				ClearBreakpoints(void);
	void				EnableAllBreakpoints(bool bEnabled);
	void				FillWatches(void);
	void				Watch(size uiSpace, uint32 uiAddress, bool bReads);
	bool				IsDataBreakpointHit(void);
	SDebugBreakpoint*	FindDataBreakpointHit(uint32* puiAddress = NULL, bool* pbWrite = NULL);
	SDebugBreakpoint*	FindDataBreakpointHitIn(const SDataWatchHit* psHit, size uiSpace, uint32 uiProcess, uint32* puiAddress);
	bool				Covers(SDebugBreakpoint* psBreakpoint, size uiSpace, uint32 uiProcess, uint32 uiAddress, uint32* puiByte);
	void				CheckWatchAliases(void);
	void				SendProcess(uint32 uiType, SDebugProcess* psProcess);
	void				SendModule(SDebugModule* psModule);
	void				SendProgram(SDebugProcessorProgram* psProgram);
	void				FillStopPlace(SDebugStopped* psStopped);
	void				FillProcessorPlaces(SDebugStopped* psStopped);
	bool				Choose(uint32 uiType, uint32 uiProcessor);
	bool				ChooseIn(uint32 uiType, void* pvData, size uiSize);
	bool				IsInSpace(uint32 uiBreakpointSpace, size uiSpace);
	bool				IsOtherProcessorSpace(size uiSpace);
	void				SendEvents(void);
	void				Continue(void);
	void				Pause(void);
	void				Step(void* pvData, size uiSize);
	void				StartStepRange(void* pvData, size uiSize);
	void				StepOver(void* pvData, size uiSize);
	void				StepOut(void* pvData, size uiSize);
	void				StartStepping(bool bOver, bool bOut);
	bool				StepOutStep(bool bForce);
	bool				IsStepProcess(void);
	void				SendThreads(void* pvData, size uiSize);
	bool				StepAway(bool bForce);
	void				CountCallAway(uint8 uiKind);
	uint8				NextInstructionKind(void);
	bool				CountCall(uint8 uiKind);
	void				StepRange(size uiMaxSteps);
	bool				IsInRanges(uint32 uiAddress);
	void				Reset(void* pvData, size uiSize);
	void				WriteMemory(uint32 uiType, void* pvData, size uiSize);
	void				ReadMemory(void* pvData, size uiSize);
	void				WriteRegister(void* pvData, size uiSize);
	void				Disassemble(void* pvData, size uiSize);
	void				Detach(void);
	void				Profile(void* pvData, size uiSize);
	void				EndProfile(uint32 uiRequest);
	void				EndProfiler(CDebugProfiler* pcProfiler, uint32 uiRequest);
	void				StopProfile(void);
	bool				RefuseWhileProfiling(uint32 uiType);

	bool				TargetStep(void);
	bool				IsStrayWatch(void);
	bool				ForceStep(void);
	EDebugStop			StopReason(EDebugStop eOtherwise);
	void				CheckRun(void);
	void				Stop(EDebugStop eReason);
	void				LogLine(CChars* pszLine);
	void				LogDataBreakpoints(void);
	void				LogAccess(const char* szAfter);
	void				LogStop(EDebugStop eReason, SDebugBreakpoint* psBreakpoint, uint32 uiDataAddress, bool bDataWrite);
	void				StopAfterStep(void);
	void				SendRunning(bool bStepping);
	void				SendWelcome(void);
	void				SendState(void);
	void				SendRegisters(void* pvData, size uiSize);
	size				AppendRegisters(uint64* puiDest);
	void				Error(uint32 uiType, const char* szText);
	uint8*				GetBody(void) const;
	void				Send(uint32 uiType, uint32 uiRequest, size uiBodySize);
};


#endif // __DEBUG_SERVER_H__
