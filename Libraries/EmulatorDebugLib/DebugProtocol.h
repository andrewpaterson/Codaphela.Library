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
#ifndef __DEBUG_PROTOCOL_H__
#define __DEBUG_PROTOCOL_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayChar.h"
#include "DebugTarget.h"


//The messages between a debugger (CDebugClient) and an emulator (CDebugServer) over a CProcessChannel.  Each is
//a CProcessChannel message: an EDebugMessage type, an SDebugHeader, then one of the structs below, little endian,
//laid out as written (every field is aligned to its size).  Lists follow their struct, their count in it.
//
//Each request has an ID (SDebugHeader::uiRequest, counting up from 1); the reply to it, or the DM_Error if it
//failed, has the same ID.  A request that moves the processor (DM_Continue, DM_Pause, DM_Step, DM_StepRange,
//DM_StepOver, DM_StepOut, DM_Reset) is always answered by DM_Stopped or DM_Running with its ID, and later stops
//have the ID of the last such request.  So the debugger knows what the processor is doing without guessing.
//
//The client sends DM_Hello first.  The server answers DM_Welcome, then DM_Stopped or DM_Running.  A server that
//starts stopped (an emulator told to wait for its debugger) lets the debugger set breakpoints and Load before
//anything runs; one that starts running can be attached to while it runs.
//
//The emulator describes itself: its registers (with their flags' letters), how its addresses are written, and
//(DM_Disassembly) its instructions.  A debugger needs no knowledge of the processor.
//
//A breakpoint is in one of the target's breakpoint spaces, which the welcome names (a computer with a kernel and
//user mode has "Kernel" and "User": a breakpoint in one stops only in that mode), or in every one (DEBUG_SPACE_ANY).
//A message's uiSpace is DEBUG_SPACE_ANY or a space's index plus one.  Memory is read in a space too (DM_ReadMemory's
//ranges): as that mode sees it now, user mode's the process the stop names (SDebugStopped::uiUserProcess), so a
//debugger stopped in a kernel's call can read the calling process's stack; DEBUG_SPACE_ANY is the mode it is in.
//
//An emulator whose computer runs processes (DEBUG_CAN_PROCESSES) tells the debugger of those running when it says
//hello, and of each one started (DM_ProcessStarted) and ended (DM_ProcessEnded).  A process started while running
//stops it (DS_Process) before the process's first instruction, so the debugger can give it its breakpoints first: a
//breakpoint's uiProcess is the process it stops in, or DEBUG_PROCESS_ANY.  A stop says the space and process it is
//in, so a debugger with programs at the same addresses in different spaces knows whose code it is.
//
//An emulator whose operating system loads modules into memory (DEBUG_CAN_MODULES: a kernal's drivers) tells the
//debugger of those loaded when it says hello, and of each one loaded (DM_ModuleLoaded: its file, where it is and how
//big).  A module loaded while running stops it (DS_Module) before the module's code runs, so the debugger can put
//breakpoints in it first.  When the computer resets they are gone (DM_ModulesCleared): it loads them again.
//
//An emulator that can watch memory (DEBUG_CAN_WATCH) takes data breakpoints: a breakpoint whose uiKind is
//DBK_Write or DBK_ReadWrite watches uiBytes from its address in its space (and process), and the processor stops
//after the instruction that wrote (or read) one of them (DS_DataBreakpoint, with the address and whether it was a
//write).  Only the processor's own accesses are watched, not a device's.  Instruction fetches never are.
//
//A process that fails a check (a kernal program's BREAK(): the kernal's break call, which ends it) stops it while
//running (DS_Break) where the operating system is told, before the process ends: the stop's uiDataAddress is the
//address of the process's call, in the process uiUserProcess, whose calls a stack walk goes on into.
//
//An emulator that can profile (DEBUG_CAN_PROFILE) counts a program as it runs (Assembler65Lib's
//CAsmProfileCounter): DM_Profile gives it the program's functions and lines where it runs (CAsmProfileProgram's
//Write), in parts, and the space and process to count in; it counts from when the last part comes.  Only
//instructions run there are counted, so kernel calls, interrupts and other programs aren't in the program's counts;
//a program with a code range (a driver, counted in kernel mode, version 11) is counted only in it.
//It sends what it counted (CAsmProfileCounts' Write, in parts: DM_ProfileCounts) when the process ends, before it
//says so (DM_ProcessEnded), when the computer resets, or when asked (DM_EndProfile).  A profiled session takes no
//breakpoints: they are cleared when it starts and refused while it counts.  Since version 14 several programs are
//counted at once, each with an ID the debugger gives it (SDebugProfileData::uiProfile, DEBUG_PROFILE_FIRST to
//DEBUG_PROFILE_FIRST + DEBUG_MAX_PROFILES - 1): a coprocessor's program in its processor's space beside the main processor's.  Each is
//sent whole before the next, its counts sent with its ID, and DM_EndProfile ends them all, or since version 15 the
//one it names (SDebugProfileChoice), whose ID may then be given another program.  There are IDs enough for every
//processor of a computer of many coprocessors (an HCP65 with a Coprocessor Board in each slot).
//
//An emulator whose computer has more than one processor (DEBUG_CAN_PROCESSORS, version 12: a coprocessor board's)
//lists them in its welcome (since version 16 up to 64, and 64 spaces: an HCP65 with three main processors and a
//Coprocessor Board in every other slot has 51 and 54), the first the main one, each with its name and its
//breakpoint space (where its breakpoints go and its memory is read; DEBUG_SPACE_ANY for the main processor, whose
//spaces are its modes').
//They are all of the welcome's processor kind, with its registers.  The requests that read or move a processor
//(DM_ReadRegisters, DM_WriteRegister, DM_Step, DM_StepRange, DM_StepOver, DM_StepOut, DM_Disassemble) name one, 0 the
//main one; DM_Continue and DM_Pause are the whole computer's.  Any stop stops them all, and says which processor it
//is of (SDebugStopped::uiProcessor: the one at the breakpoint, the one stepped, otherwise the main one) with that
//one's registers.  Stepping one runs the others alongside, as the computer would.  What program a processor other
//than the main one runs is told when the debugger says hello and whenever it changes (DM_ProcessorProgram: its file,
//or none); one given a program while running stops it (DS_Program) before the program runs, so the debugger can give
//its breakpoints first.  A breakpoint in DEBUG_SPACE_ANY is in every space of the main processor's, never another
//processor's; a data breakpoint in another processor's space watches its memory, and stops when that processor, or
//another bus master seeing its memory through an alias, reads or writes it.  A stop says where each processor is
//(SDebugStopped::auiProcessorAddresses) and registers say whose address they hold (SDebugRegisters::uiAddress), so
//the debugger shows any processor it chooses (version 13); the stop's space and processes are always the main
//processor's, and since version 16 each processor's are beside its address (auiProcessorSpaces,
//auiProcessorProcesses, auiProcessorUserProcesses: an HCP65's MPU1 and MPU2 have modes and processes too; another
//processor's is its welcome's space and no process).
//
//An emulator whose processes run threads (DEBUG_CAN_THREADS, version 17) gives a process's threads when asked
//(DM_ReadThreads, answered by DM_Threads): each one's ID, state, stack room and registers, and which one runs.  They
//are the main processor's.  Every thread of a process is stopped at any stop (one processor runs them in turns), and a
//step, step over or step out keeps to the thread it started in: another thread running the same code doesn't end it.
#define DEBUG_PROTOCOL_VERSION		17
#define DEBUG_PROCESSOR_NAME_SIZE	32
#define DEBUG_MAX_REGISTERS			16
#define DEBUG_MAX_MEMORY			0x8000		//The most bytes a Load, WriteMemory or Memory message carries.
#define DEBUG_MAX_LIST				0x1000		//The most breakpoints or step ranges in one message.
#define DEBUG_MAX_MEMORY_RANGES		256			//The most ranges one ReadMemory asks for.
#define DEBUG_MAX_DISASSEMBLY		64			//The most instructions in one DM_Disassembly.
#define DEBUG_MAX_THREADS			64			//The most threads in one DM_Threads.
#define DEBUG_MAX_TEXT				256
#define DEBUG_MAX_MESSAGE			(sizeof(SDebugHeader) + sizeof(SDebugMemoryList) + DEBUG_MAX_MEMORY_RANGES * sizeof(SDebugMemoryRange) + DEBUG_MAX_MEMORY)
#define DEBUG_NO_ADDRESS			0xFFFFFFFF
#define DEBUG_MAX_SPACES			64			//Each main processor's kernel and user modes and every coprocessor's (version 16).
#define DEBUG_MAX_PROCESSORS		64			//An HCP65's three main processors and 48 coprocessors, with room (version 16).
#define DEBUG_SPACE_NAME_SIZE		16


enum EDebugMessage
{
	//Debugger to emulator.
	DM_Hello = 1,				//SDebugHello.
	DM_SetBreakpoints,			//SDebugBreakpoints then SDebugBreakpoint[uiCount]: replaces them all.
	DM_AddBreakpoint,			//SDebugBreakpoint.
	DM_RemoveBreakpoint,		//SDebugBreakpoint (uiEnabled unused).
	DM_EnableBreakpoint,		//SDebugBreakpoint.
	DM_EnableAllBreakpoints,	//SDebugFlag.
	DM_Continue,				//Nothing.
	DM_Pause,					//Nothing.
	DM_Step,					//SDebugStep.
	DM_StepRange,				//SDebugStepRange then SDebugRange[uiCount].
	DM_Reset,					//SDebugReset.
	DM_Load,					//SDebugMemory then the bytes: written to memory (stopped or not), in its space.
	DM_SetProgramAddress,		//SDebugAddress.
	DM_ReadRegisters,			//Nothing; answered by DM_Registers.
	DM_WriteRegister,			//SDebugRegisterValue.
	DM_ReadMemory,				//SDebugMemoryList then SDebugMemoryRange[uiCount]; answered by DM_Memory.
	DM_WriteMemory,				//SDebugMemory then the bytes, in its space.
	DM_Detach,					//Nothing: the breakpoints are cleared and it runs on without a debugger.
	DM_Quit,					//Nothing: the emulator exits.
	DM_StepOver,				//Nothing: one instruction, or the whole of a call (and what it calls).
	DM_StepOut,					//Nothing: until the function it is in returns.
	DM_Disassemble,				//SDebugDisassemble; answered by DM_Disassembly.
	DM_Profile,					//SDebugProfileData then the bytes: a part of the program to count.
	DM_EndProfile,				//An SDebugProfileChoice: that program's counts are sent (DM_ProfileCounts), every one's for DEBUG_PROFILE_ALL, or a DM_Error if it isn't counting.
	DM_ReadThreads,				//SDebugThreadChoice; answered by DM_Threads (version 17).

	//Emulator to debugger.
	DM_Welcome = 64,			//SDebugWelcome then SDebugRegister[uiNumRegisters].
	DM_Stopped,					//SDebugStopped then uint64[uiNumRegisters].
	DM_Running,					//SDebugRunning.
	DM_Registers,				//SDebugRegisters then uint64[uiNumRegisters].
	DM_Memory,					//SDebugMemoryList then SDebugMemoryRange[uiCount], each uiSize the bytes there were memory for
	//from its start, then each one's bytes in turn (DEBUG_MAX_MEMORY in all, the last cut short).
	DM_Error,					//SDebugError.
	DM_Disassembly,				//SDebugDisassembly then SDebugInstruction[uiCount].
	DM_ProcessStarted,			//SDebugProcess.
	DM_ProcessEnded,			//SDebugProcess, with its exit code.
	DM_ModuleLoaded,			//SDebugModule.
	DM_ModulesCleared,			//Nothing: the computer reset.
	DM_ProfileCounts,			//SDebugProfileData then the bytes: a part of what was counted.
	DM_ProcessorProgram,		//SDebugProcessorProgram: what a processor other than the main one runs now.
	DM_Threads,					//SDebugThreads then SDebugThread[uiCount].
};


//Why the processor stopped.
enum EDebugStop
{
	DS_Start,		//The server started stopped, before the first instruction.
	DS_Breakpoint,
	DS_Step,		//A step finished.
	DS_Pause,
	DS_Stopped,		//The processor stopped itself (STP).
	DS_Reset,
	DS_Process,		//A process was started (DM_ProcessStarted): it hasn't run yet.
	DS_Module,		//A module was loaded (DM_ModuleLoaded): it hasn't run yet.
	DS_DataBreakpoint,	//An instruction read or wrote a data breakpoint's address (SDebugStopped::uiDataAddress); it has run.
	DS_Break,		//A process failed a check (its break call at SDebugStopped::uiDataAddress): it ends when it goes on.
	DS_Program,		//A processor was given a program (DM_ProcessorProgram): it hasn't run yet.
};


//What a welcome says the emulator can do.
#define DEBUG_CAN_DECODE			0x0001		//It decodes instructions: DM_Disassemble, and calls are stepped over.
#define DEBUG_CAN_PROCESSES			0x0002		//It runs processes: DM_ProcessStarted, DM_ProcessEnded, and breakpoints in one.
#define DEBUG_CAN_MODULES			0x0004		//It loads modules: DM_ModuleLoaded, DM_ModulesCleared.
#define DEBUG_CAN_WATCH				0x0008		//It takes data breakpoints (DBK_Write, DBK_ReadWrite).
#define DEBUG_CAN_PROFILE			0x0010		//It counts a program as it runs: DM_Profile, DM_EndProfile, DM_ProfileCounts.
#define DEBUG_CAN_PROCESSORS		0x0020		//It has more than one processor: SDebugWelcome::asProcessors, DM_ProcessorProgram.
#define DEBUG_CAN_THREADS			0x0040		//Its processes run threads: DM_ReadThreads, DM_Threads (version 17).


//Before every message's struct.
struct SDebugHeader
{
	uint32	uiRequest;		//The request's ID; a reply's is the request's.  0 for none.
	uint32	uiReserved;
};


struct SDebugHello
{
	uint32	uiVersion;
};


//One of the computer's processors, as the welcome lists it.
struct SDebugProcessorInfo
{
	char	szName[DEBUG_PROCESSOR_NAME_SIZE];	//"Main", "Coprocessor 0".
	uint32	uiSpace;		//Its breakpoint space, DEBUG_SPACE_ANY for the main processor (or a space's index plus one).
	uint32	uiPadding;
};


//The processor a request reads or moves: 0 the main one.
struct SDebugProcessorChoice
{
	uint32	uiProcessor;
	uint32	uiPadding;
};


struct SDebugWelcome
{
	uint32	uiVersion;
	uint32	uiAddressBits;
	uint32	uiAddressFormat;	//EDebugAddressFormat.
	uint32	uiCapabilities;		//DEBUG_CAN_*.
	uint32	uiNumRegisters;
	char	szProcessor[DEBUG_PROCESSOR_NAME_SIZE];
	uint32	uiNumSpaces;		//Breakpoint spaces, at least one.
	char	aszSpaces[DEBUG_MAX_SPACES][DEBUG_SPACE_NAME_SIZE];
	uint32	uiNumProcessors;	//At least one: the main processor, asProcessors[0].
	uint32	uiPadding;
	SDebugProcessorInfo	asProcessors[DEBUG_MAX_PROCESSORS];
};


struct SDebugAddress
{
	uint32	uiAddress;
};


struct SDebugFlag
{
	uint32	uiFlag;
};


//What a breakpoint stops on.
enum EDebugBreakpointKind
{
	DBK_Execute,		//Before the instruction at its address.
	DBK_Write,			//After an instruction that writes one of its bytes.
	DBK_ReadWrite,		//After an instruction that reads or writes one of its bytes.
};

#define DEBUG_MAX_WATCH_BYTES	8

struct SDebugBreakpoint
{
	uint32	uiAddress;
	uint32	uiEnabled;
	uint32	uiSpace;	//DEBUG_SPACE_ANY or a space's index plus one.
	uint32	uiProcess;	//DEBUG_PROCESS_ANY or the process it stops in.
	uint32	uiKind;		//EDebugBreakpointKind.
	uint32	uiBytes;	//A data breakpoint's, 1 to DEBUG_MAX_WATCH_BYTES; 0 for DBK_Execute.

	void	Init(uint32 uiAddress, bool bEnabled, uint32 uiSpace = DEBUG_SPACE_ANY, uint32 uiProcess = DEBUG_PROCESS_ANY, EDebugBreakpointKind eKind = DBK_Execute, uint32 uiBytes = 0);
	bool	IsData(void) const;
	bool	SameAs(SDebugBreakpoint* psOther) const;
};


struct SDebugBreakpoints
{
	uint32	uiCount;
};


struct SDebugStep
{
	uint32	uiInstructions;
	uint32	uiProcessor;
};


//Addresses uiStart to uiEnd - 1.
struct SDebugRange
{
	uint32	uiStart;
	uint32	uiEnd;
};


//Steps while the program address is in one of the ranges (a source line's code, or a whole function to step
//out of it).  With uiOver it also steps on while the stack is deeper than it was at the last instruction in a
//range: calls (and interrupts) are stepped over.  An enabled breakpoint outside the ranges stops it.
struct SDebugStepRange
{
	uint32	uiOver;
	uint32	uiCount;
	uint32	uiProcessor;
	uint32	uiPadding;
};


//With uiRun it runs again after the reset (answered DM_Running), otherwise it stops there (DM_Stopped).
struct SDebugReset
{
	uint32	uiRun;
};


struct SDebugRegisterValue
{
	uint32	uiRegister;
	uint32	uiProcessor;
	uint64	uiValue;
};


struct SDebugMemory
{
	uint32	uiAddress;
	uint32	uiSize;
	uint32	uiSpace;	//DEBUG_SPACE_ANY or a space's index plus one.
	uint32	uiPadding;
};

struct SDebugMemoryList
{
	uint32	uiCount;
	uint32	uiPadding;
};

//uiSize bytes from uiAddress in uiSpace (DEBUG_SPACE_ANY or a space's index plus one).
struct SDebugMemoryRange
{
	uint32	uiAddress;
	uint32	uiSize;
	uint32	uiSpace;
	uint32	uiPadding;
};


//uiCount instructions from uiAddress.  If uiLand is an address and none of them starts there (they go past it, or
//stop before it) they are decoded from uiLand instead: the program address is always among them, on an
//instruction's start.
struct SDebugDisassemble
{
	uint32	uiAddress;
	uint32	uiCount;
	uint32	uiLand;			//DEBUG_NO_ADDRESS for none.
	uint32	uiProcessor;	//Whose instructions, as it sees its memory.
};


struct SDebugDisassembly
{
	uint32	uiCount;
	uint32	uiPadding;
};


struct SDebugStopped
{
	uint32	uiReason;		//EDebugStop.
	uint32	uiAddress;		//The program address.
	uint32	uiNumRegisters;
	uint32	uiSpace;		//The main processor's breakpoint space (its index plus one), DEBUG_SPACE_ANY if the target has none.
	uint32	uiProcess;		//The process it is in, DEBUG_PROCESS_ANY if none is kept apart there (a kernel's code).
	uint32	uiUserProcess;	//Whose memory user mode's is now: the process it is in, or the one whose call or interrupt a
							//kernel is in; DEBUG_PROCESS_ANY if none.
	uint32	uiDataAddress;	//DS_Break's: the process's break call.  DS_DataBreakpoint's: the watched address read or written,
	uint32	uiDataWrite;	//1 if it was written,
	uint32	uiDataBreakpoint;	//the data breakpoint's address,
	uint32	uiDataBytes;	//and its bytes, as they are now:
	uint8	auiData[DEBUG_MAX_WATCH_BYTES];
	uint32	uiProcessor;	//The processor the stop is of (its registers, address and space); 0 the main one.
	uint32	uiPadding;
	uint32	auiProcessorAddresses[DEBUG_MAX_PROCESSORS];	//Each processor's program address (where each is stopped).
	uint32	auiProcessorSpaces[DEBUG_MAX_PROCESSORS];		//Each processor's space, as uiSpace; DEBUG_SPACE_ANY if none (version 16).
	uint32	auiProcessorProcesses[DEBUG_MAX_PROCESSORS];	//Each processor's process, as uiProcess (version 16).
	uint32	auiProcessorUserProcesses[DEBUG_MAX_PROCESSORS];	//Each processor's user process, as uiUserProcess (version 16).
};


struct SDebugRunning
{
	uint32	uiStepping;		//A step that takes longer than one message: it stops (DM_Stopped) when it is done.
};


struct SDebugRegisters
{
	uint32	uiNumRegisters;
	uint32	uiProcessor;
	uint32	uiAddress;		//The processor's program address, as SDebugStopped's.
	uint32	uiPadding;
};


//A part of a profile's program (DM_Profile) or counts (DM_ProfileCounts): uiSize bytes at uiOffset of uiTotal, sent in
//order, each but the last DEBUG_MAX_MEMORY.  DM_Profile's uiSpace (DEBUG_SPACE_ANY or a space's index plus one) and
//uiProcess (DEBUG_PROCESS_ANY or a process's ID) are where it counts: a kernal's code is counted in the kernel's
//space, in any process.  uiProfile is which program it is (version 14).
#define DEBUG_PROFILE_ALL			0
#define DEBUG_PROFILE_FIRST			1
#define DEBUG_MAX_PROFILES			64
struct SDebugProfileData
{
	uint32	uiOffset;
	uint32	uiSize;
	uint32	uiTotal;
	uint32	uiSpace;
	uint32	uiProcess;
	uint32	uiProfile;

	void	Init(uint32 uiSpace, uint32 uiProcess, uint32 uiProfile, size uiTotal);
	size	WritePart(void* pvBody, CArrayChar* pacBytes);
	bool	NextPart(void);
};


//Whose threads DM_ReadThreads asks for: a process's ID, or DEBUG_PROCESS_ANY for every process's.
struct SDebugThreadChoice
{
	uint32	uiProcess;
	uint32	uiPadding;
};


//DM_Threads: uiCount threads follow (at most DEBUG_MAX_THREADS), each with uiNumRegisters registers; uiRunning is the
//one the processor runs (DEBUG_THREAD_ANY if none of them).
struct SDebugThreads
{
	uint32	uiCount;
	uint32	uiRunning;
	uint32	uiProcess;		//As asked.
	uint32	uiNumRegisters;
};


//Which program's count DM_EndProfile ends (version 15): its ID, or DEBUG_PROFILE_ALL.
struct SDebugProfileChoice
{
	uint32	uiProfile;
	uint32	uiPadding;
};


struct SDebugError
{
	uint32	uiType;			//The EDebugMessage that failed (the header has its ID).
	char	szText[DEBUG_MAX_TEXT];
};


#endif // __DEBUG_PROTOCOL_H__
