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
#ifndef __DEBUG_CLIENT_H__
#define __DEBUG_CLIENT_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayChar.h"
#include "ThreadLib/ProcessChannel.h"
#include "DebugProtocol.h"
#include "DebugMemoryCache.h"
#include "DebugProfiler.h"


enum EDebugClientState
{
	DCS_Connecting,		//DM_Hello sent, no DM_Welcome yet.
	DCS_Stopped,
	DCS_Running,		//Running, or stepping (IsStepping).
	DCS_Closed,			//The emulator closed the channel, or Detach or Quit was sent.
};


//A process the emulator said started or ended (DM_ProcessStarted, DM_ProcessEnded).
struct SDebugProcessEvent
{
	bool			bStarted;
	SDebugProcess	sProcess;
};


//The debugger's end of a debugging connection.  The channel is connected before Init and is not owned.
//
//The requests only send, and return the request's ID (0 if it couldn't be sent).  Poll reads what the emulator
//has sent and keeps the latest of each: the processor's description, the state, the last stop and its registers,
//the last DM_Registers, DM_Disassembly and DM_Error, each with the ID of the request it answered.  Their counts go
//up as they arrive, so a caller can tell a new one from the one it has seen.
//
//Memory is read from what has come since the target last stopped (CDebugMemoryCache): ReadMemory is false for what
//hasn't, FetchMemory asks for all of that in one DM_Memory, and NumMemoryReplies goes up when it has come.
//IsMemoryFilled says whether everything read has come.
//
//A profiled run (Profile, given the program's functions and lines where it runs) is counted by the emulator, which
//sends the counts when it is over (DM_ProfileCounts): NumProfileCounts goes up when they have all come, and
//GetProfileCounts reads them.  Several programs may be counted at once (version 14), each with its ID (uiProfile,
//DEBUG_PROFILE_FIRST up), and each's counts are kept apart.
//
//A request that moves the processor is always answered by its state (DM_Stopped or DM_Running) or an error, so
//IsBusy says whether the last such request is still to be answered: no other should be sent until it has been.
//
//A computer with more than one processor (HasProcessors) names them in its welcome; the requests that read or move
//one take it (0 the main one), a stop says whose it is (GetStopProcessor) and where each is (GetProcessorStopAddress,
//and since version 16 its space and processes: GetProcessorStopSpace, GetProcessorStopProcess,
//GetProcessorStopUserProcess),
//the registers kept are the last stop's or DM_Registers' processor's (GetRegistersProcessor, with its program address,
//GetRegistersAddress), and GetProgram says what each runs, as last told.
//
//An emulator whose processes run threads (HasThreads, version 17) gives a process's threads when asked (ReadThreads):
//the last DM_Threads is kept (NumThreads, GetThread, GetRunningThread, with the request it answered), and
//NumThreadReplies goes up as each comes.
class CDebugClient
{
protected:
	CProcessChannel*	mpcChannel;
	uint8*				mpuiMessage;	//DEBUG_MAX_MESSAGE bytes, for each message received and sent.
	EDebugClientState	meState;
	bool				mbStepping;
	uint32				muiNextRequest;
	uint32				muiMotionSent;		//The ID of the last request sent that moves the processor.
	uint32				muiMotionAnswered;	//The ID of the last one answered.
	uint32				muiHelloRequest;	//The ID of the last DM_Hello sent, 0 for none (IDs start at 1).
	bool				mbRefused;			//The emulator answered it with DM_Error: it doesn't speak this version.

	SDebugWelcome		msWelcome;
	SDebugRegister		masRegisters[DEBUG_MAX_REGISTERS];

	EDebugStop			meStopReason;
	uint32				muiStopAddress;
	uint32				muiStopSpace;		//DEBUG_SPACE_ANY or the space's index plus one.
	uint32				muiStopProcess;
	uint32				muiStopUserProcess;
	uint32				muiStopProcessor;
	uint32				muiStopDataAddress;
	bool				mbStopDataWrite;
	uint32				muiStopDataBreakpoint;
	uint32				muiStopDataBytes;
	uint8				mauiStopData[DEBUG_MAX_WATCH_BYTES];
	uint64				mauiValues[DEBUG_MAX_REGISTERS];	//At the last stop, or the last DM_Registers.
	uint32				muiValuesProcessor;					//Whose they are,
	uint32				muiValuesAddress;					//and its program address then.
	uint32				mauiStopAddresses[DEBUG_MAX_PROCESSORS];	//Where each processor is stopped,
	uint32				mauiStopSpaces[DEBUG_MAX_PROCESSORS];		//its space then,
	uint32				mauiStopProcesses[DEBUG_MAX_PROCESSORS];	//its process
	uint32				mauiStopUserProcesses[DEBUG_MAX_PROCESSORS];	//and its user process.
	size				muiNumStops;
	size				muiNumRegisterReplies;

	CDebugMemoryCache	mcMemory;
	uint32				muiMemoryFrom;		//The first request whose reply is memory as it is now.
	size				muiNumMemoryReplies;

	SDebugInstruction	masInstructions[DEBUG_MAX_DISASSEMBLY];
	size				muiNumInstructions;
	uint32				muiDisassemblyRequest;
	size				muiNumDisassemblies;

	SDebugThread		masThreads[DEBUG_MAX_THREADS];	//The last DM_Threads'.
	size				muiNumThreads;
	uint32				muiThreadsRunning;
	uint32				muiThreadsProcess;
	uint32				muiThreadsRequest;
	size				muiNumThreadReplies;

	CArrayTemplate<SDebugProcess>		masProcesses;		//Running, as the emulator has told (DM_ProcessStarted, DM_ProcessEnded).
	CArrayTemplate<SDebugProcessEvent>	masProcessEvents;	//Every start and end told, in order.
	CArrayTemplate<SDebugModule>		masModules;			//Loaded, as the emulator has told (DM_ModuleLoaded, DM_ModulesCleared).
	size								muiModuleChanges;	//Each module loaded and each clearing counts one.
	char								maszPrograms[DEBUG_MAX_PROCESSORS][DEBUG_MODULE_NAME_SIZE];	//Each processor's (DM_ProcessorProgram), "" for none.
	size								muiProgramChanges;
	size								mauiProcessorProgramChanges[DEBUG_MAX_PROCESSORS];	//Each processor's, as it was given a program or none.

	uint32				muiErrorType;
	uint32				muiErrorRequest;
	CChars				mszError;
	size				muiNumErrors;

	CArrayChar			macProfileCounts[DEBUG_MAX_PROFILES];		//Each ID's counts' parts that have come (DM_ProfileCounts).
	size				mauiProfileCountsSize[DEBUG_MAX_PROFILES];	//Its last counts', once they have all come.
	size				muiNumProfileCounts;

public:
	void				Init(CProcessChannel* pcChannel);
	void				Kill(void);

	uint32				Hello(void);
	uint32				HelloVersion(uint32 uiVersion);
	uint32				SetBreakpoints(SDebugBreakpoint* asBreakpoints, size uiCount);
	uint32				AddBreakpoint(uint32 uiAddress, bool bEnabled, uint32 uiSpace = DEBUG_SPACE_ANY, uint32 uiProcess = DEBUG_PROCESS_ANY);
	uint32				RemoveBreakpoint(uint32 uiAddress, uint32 uiSpace = DEBUG_SPACE_ANY, uint32 uiProcess = DEBUG_PROCESS_ANY);
	uint32				EnableBreakpoint(uint32 uiAddress, bool bEnabled, uint32 uiSpace = DEBUG_SPACE_ANY, uint32 uiProcess = DEBUG_PROCESS_ANY);
	uint32				EnableAllBreakpoints(bool bEnabled);
	uint32				ChangeBreakpoint(uint32 uiType, SDebugBreakpoint* psBreakpoint);
	uint32				Continue(void);
	uint32				Pause(void);
	uint32				Step(uint32 uiInstructions, uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	uint32				StepRange(SDebugRange* asRanges, size uiCount, bool bOver, uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	uint32				StepOver(uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	uint32				StepOut(uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	uint32				Reset(bool bRun);
	uint32				Load(uint32 uiAddress, void* pvData, size uiSize);
	uint32				SetProgramAddress(uint32 uiAddress);
	uint32				ReadRegisters(uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	uint32				WriteRegister(size uiRegister, uint64 uiValue, uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	bool				ReadMemory(uint32 uiSpace, uint32 uiAddress, void* pvDest, size uiSize);
	uint32				FetchMemory(void);
	uint32				WriteMemory(uint32 uiAddress, void* pvData, size uiSize, uint32 uiSpace = DEBUG_SPACE_ANY);
	uint32				Disassemble(uint32 uiAddress, size uiCount, uint32 uiLand = DEBUG_NO_ADDRESS, uint32 uiProcessor = DEBUG_PROCESSOR_MAIN);
	uint32				Detach(void);
	uint32				Profile(CAsmProfileProgram* pcProgram, uint32 uiSpace = DEBUG_SPACE_ANY, uint32 uiProcess = DEBUG_PROCESS_ANY, uint32 uiProfile = DEBUG_PROFILE_FIRST);
	uint32				EndProfile(uint32 uiProfile = DEBUG_PROFILE_ALL);
	uint32				ReadThreads(uint32 uiProcess);
	uint32				Quit(void);

	bool				Poll(int iTimeoutMilliseconds);

	EDebugClientState	GetState(void) const;
	bool				IsStopped(void) const;
	bool				IsRunning(void) const;
	bool				IsStepping(void) const;
	bool				IsBusy(void) const;
	bool				IsRefused(void) const;

	const char*			GetProcessorName(void) const;
	size				NumAddressBits(void) const;
	EDebugAddressFormat	GetAddressFormat(void) const;
	bool				CanDecode(void);
	bool				CanWatch(void) const;
	bool				CanProfile(void) const;
	size				NumBreakpointSpaces(void) const;
	const char*			GetBreakpointSpaceName(size uiIndex);
	bool				FindBreakpointSpace(const char* szName, uint32* puiSpace);
	bool				HasProcesses(void) const;
	size				NumProcesses(void) const;
	SDebugProcess*		GetProcess(size uiIndex);
	bool				FindProcess(const char* szName, uint32* puiProcess);
	size				NumProcessEvents(void);
	SDebugProcessEvent*	GetProcessEvent(size uiIndex);
	bool				HasModules(void) const;
	size				NumModules(void) const;
	SDebugModule*		GetModule(size uiIndex);
	SDebugModule*		FindModule(const char* szName);
	size				NumModuleChanges(void);
	bool				HasProcessors(void) const;
	size				NumProcessors(void) const;
	const char*			GetProcessorTitle(size uiProcessor);
	uint32				GetProcessorSpace(size uiProcessor);
	const char*			GetProgram(size uiProcessor);
	size				NumProgramChanges(void);
	size				NumProgramChanges(size uiProcessor);
	bool				HasThreads(void) const;
	size				NumThreads(void) const;
	SDebugThread*		GetThread(size uiIndex);
	SDebugThread*		FindThread(uint32 uiThread);
	uint32				GetRunningThread(void) const;
	uint32				GetThreadsProcess(void) const;
	uint32				GetThreadsRequest(void) const;
	size				NumThreadReplies(void);
	size				NumRegisters(void) const;
	SDebugRegister*		GetRegister(size uiRegister);
	uint64				GetRegisterValue(size uiRegister);
	uint32				GetRegistersProcessor(void) const;
	uint32				GetRegistersAddress(void) const;
	void				AppendAddress(CChars* psz, uint32 uiAddress);

	EDebugStop			GetStopReason(void) const;
	bool				IsStopBeforeRun(void) const;
	uint32				GetStopAddress(void) const;
	uint32				GetStopSpace(void) const;
	uint32				GetStopProcess(void) const;
	uint32				GetStopUserProcess(void) const;
	uint32				GetStopProcessor(void) const;
	uint32				GetProcessorStopAddress(size uiProcessor) const;
	uint32				GetProcessorStopSpace(size uiProcessor) const;
	uint32				GetProcessorStopProcess(size uiProcessor) const;
	uint32				GetProcessorStopUserProcess(size uiProcessor) const;
	uint32				GetStopDataAddress(void) const;
	bool				IsStopDataWrite(void) const;
	uint32				GetStopDataBreakpoint(void) const;
	size				GetStopData(void* pvDest, size uiBytes) const;
	size				NumStops(void);
	size				NumRegisterReplies(void);

	size				NumMemoryReplies(void);
	bool				IsMemoryFilled(void);

	size				NumInstructions(void) const;
	SDebugInstruction*	GetInstruction(size uiIndex);
	uint32				GetDisassemblyRequest(void) const;
	size				NumDisassemblies(void);

	const char*			GetError(void) const;
	uint32				GetErrorType(void) const;
	uint32				GetErrorRequest(void) const;
	size				NumErrors(void);

	size				NumProfileCounts(void);
	bool				GetProfileCounts(CAsmProfileCounts* pcDest, uint32 uiProfile = DEBUG_PROFILE_FIRST);
	bool				HasProfileCounts(uint32 uiProfile);

protected:
	void				Handle(uint32 uiType, uint8* puiData, size uiSize);
	void				Welcome(void* pvData, size uiSize);
	void				Stopped(uint32 uiRequest, void* pvData, size uiSize);
	void				Running(uint32 uiRequest, void* pvData, size uiSize);
	void				Registers(void* pvData, size uiSize);
	void				Memory(uint32 uiRequest, void* pvData, size uiSize);
	void				Disassembly(uint32 uiRequest, void* pvData, size uiSize);
	void				Error(uint32 uiRequest, void* pvData, size uiSize);
	void				Process(bool bStarted, void* pvData, size uiSize);
	void				Module(void* pvData, size uiSize);
	void				ModulesCleared(void);
	void				Program(void* pvData, size uiSize);
	void				Threads(uint32 uiRequest, void* pvData, size uiSize);
	void				ProfileCounts(void* pvData, size uiSize);
	void				Answered(uint32 uiRequest);
	void				ForgetMemory(void);
	uint32				SendMemory(uint32 uiType, uint32 uiSpace, uint32 uiAddress, void* pvData, size uiSize);
	uint32				SendMotion(uint32 uiType, void* pvData, size uiSize);
	uint8*				GetBody(void) const;
	uint32				Send(uint32 uiType, void* pvData, size uiSize);
};


#endif // __DEBUG_CLIENT_H__
