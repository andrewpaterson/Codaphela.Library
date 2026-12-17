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
#ifndef __DEBUG_TARGET_H__
#define __DEBUG_TARGET_H__
#include "BaseLib/PrimitiveTypes.h"
#include "MicroprocessorLib/Breakpoints.h"


#define DEBUG_REGISTER_NAME_SIZE	8
#define DEBUG_REGISTER_FLAGS_SIZE	16
#define DEBUG_INSTRUCTION_BYTES		16
#define DEBUG_INSTRUCTION_TEXT		48


//How a register is shown.
enum EDebugRegisterKind
{
	DRK_Value,		//A number.
	DRK_Address,	//A program or data address.
	DRK_Flags,		//Status bits, named by SDebugRegister::szFlags.
};


//How the processor's addresses are written.
enum EDebugAddressFormat
{
	DAF_Flat,		//$00001234, as many digits as the address bits.
	DAF_Bank,		//$12:3456: the bits above 16 are a bank.
};


//What an instruction does to the flow.
enum EDebugInstruction
{
	DI_Other,
	DI_Call,		//It returns to the instruction after it (a subroutine call, or a software interrupt).
	DI_Return,		//From a subroutine or an interrupt.
	DI_Jump,		//Always goes to another address (uiTarget when it is known).
	DI_Branch,		//May go to uiTarget.
};


//One of a processor's registers, as the debugger shows it.  A flags register's szFlags are its bits' letters, the
//highest first and the last for bit 0 ('-' for a bit without one); shown upper case when set.
struct SDebugRegister
{
	char	szName[DEBUG_REGISTER_NAME_SIZE];
	uint8	uiBits;
	uint8	uiKind;		//EDebugRegisterKind.
	uint8	auiPadding[2];
	char	szFlags[DEBUG_REGISTER_FLAGS_SIZE];
};


//One instruction as the processor decodes it now (with its current modes): where it is, its bytes, what it does to
//the flow and its text in the processor's assembly syntax (empty if the decoder has none).
struct SDebugInstruction
{
	uint32	uiAddress;
	uint32	uiTarget;		//Where a call, jump or branch goes, if uiHasTarget.
	uint8	uiLength;
	uint8	uiKind;			//EDebugInstruction.
	uint8	uiHasTarget;
	uint8	uiPadding;
	uint8	auiBytes[DEBUG_INSTRUCTION_BYTES];
	char	szText[DEBUG_INSTRUCTION_TEXT];
};


class CDebugTarget;
class CDebugProfiler;
class CDebugProfilers;


//Knows a processor's instructions: the one place a debugger learns them from.  It lives with whatever knows the
//processor (an assembler, the emulator, or here with MicroprocessorLib's instructions) so EmulatorDebugLib has no
//instruction tables of its own.
class CDebugDecoder
{
public:
	//Up to uiCount instructions from uiAddress, read with pcTarget->PeekMemory and decoded with its registers as they
	//are now.  Returns how many: fewer where memory ends.
	virtual size	Decode(CDebugTarget* pcTarget, uint32 uiAddress, size uiCount, SDebugInstruction* asDest) =0;
};


//A process the target's operating system runs (a kernal's program), as the debugger is told of it.  Its ID is the
//target's own; the name is what the system ran (its program's file, "\\boot.exe").
#define DEBUG_PROCESS_ANY			0xFFFFFFFF
#define DEBUG_SPACE_ANY				0			//A breakpoint space: every one; otherwise a space's index plus one.
#define DEBUG_PROCESS_NAME_SIZE		64

struct SDebugProcess
{
	uint32	uiProcess;
	int32	iExitCode;		//Once it has ended.
	char	szName[DEBUG_PROCESS_NAME_SIZE];
};


enum EDebugProcessEvent
{
	DPE_Started,
	DPE_Ended,
};


//A module the target's operating system loaded (a kernal's driver): its file, where it is and how big.
#define DEBUG_MODULE_NAME_SIZE		64

struct SDebugModule
{
	uint32	uiAddress;
	uint32	uiSize;
	char	szName[DEBUG_MODULE_NAME_SIZE];
};


enum EDebugModuleEvent
{
	DME_Loaded,
	DME_Cleared,		//Every module is gone (the computer reset).
};


//A thread of a process (a kernal's slot): its ID (the target's own; a process's main thread's is the process's), its
//process, what it does now, where its stack may go (its lowest and highest bytes, 0 and 0 if the target doesn't say),
//where it runs next (as GetProgramAddress says it for the running one) and its registers (the target's, NumRegisters
//of them, as the thread would have them if it ran now).
#define DEBUG_THREAD_ANY			0xFFFFFFFF
#define DEBUG_THREAD_REGISTERS		16			//At least NumRegisters.

enum EDebugThreadState
{
	DTS_Running,		//The processor runs it (it is in its code or the kernel's for it).
	DTS_Ready,			//It would run, given its turn.
	DTS_Waiting,		//It waits (a lock, a time, another thread, a device).
	DTS_Ended,			//It has ended; its process hasn't taken its result yet.
};

struct SDebugThread
{
	uint32	uiThread;
	uint32	uiProcess;
	uint32	uiState;		//EDebugThreadState.
	uint32	uiStackLowest;
	uint32	uiStackHighest;
	uint32	uiAddress;
	uint64	auiRegisters[DEBUG_THREAD_REGISTERS];
};


//What one of the computer's processors other than the main one runs (a coprocessor's program): its file, empty for
//none (it was reset or given back).
#define DEBUG_PROCESSOR_MAIN		0

struct SDebugProcessorProgram
{
	uint32	uiProcessor;
	uint32	uiPadding;
	char	szName[DEBUG_MODULE_NAME_SIZE];
};


//A processor (and the computer around it) that CDebugServer controls.  The server only uses this, so it works
//the same for a W65C816, a 65C64 or anything else.  Addresses are the processor's, at most 32 bits.
//
//Run and Step return at the processor's enabled breakpoints (GetBreakpoints) without executing the instruction
//there; IsAtBreakpoint is then true and the next Run or Step executes it.  Stacks grow down.
//
//A target with more than one breakpoint space (a computer whose modes see different memory at the same address)
//keeps a CBreakpoints for each and stops only at those of the mode it is in.  GetBreakpoints is the first space's.
//
//A target that can watch memory (GetSpaceWatches isn't NULL) takes data breakpoints: the server fills each space's
//watches and calls WatchesChanged; Run and Step then return after an instruction that read or wrote a watched address
//(GetWatchHit).  The same byte may be seen at another address in another space (a kernel's view of a process's
//memory, GetWatchAlias), so a data breakpoint in one is watched in the other too.  A target may keep watch spaces
//that aren't breakpoint spaces (NumWatchSpaces: physical memory, which every bus master's access reaches), only ever
//aliases; an access there ends a Run or Step too (GetOtherWatchHit).  Where an alias is can change as the target runs
//(a process given memory): TakeWatchAliasesChanged says so, and the server fills the watches again.
//
//A target that runs processes (HasProcesses) tells of each one started and ended while events are watched
//(WatchEvents), and can keep breakpoints of a space for one process (GetProcessBreakpoints): they stop only while that
//process runs.  Its processes' breakpoints go when the process ends (its ID may be given to another), and a process
//that failed a check is told of while events are watched (TakeBreak: the process and its break call's address), before
//it ends.  A target that loads modules (HasModules) tells of each one loaded, and of them all going, while events are watched.
//A target whose processes run threads (HasThreads) says which runs (GetCurrentThread, also in the kernel's code for
//it) and gives a process's threads (NumThreads and GetThread, uiProcess DEBUG_PROCESS_ANY for every process's), each
//with its registers, so a debugger shows any thread's stack: one processor runs them in turns, so every thread of the
//process is stopped at any stop.  Only the chosen processor's threads are given.
//
//A target with more than one processor (NumProcessors, a computer with coprocessors) has one chosen
//(SelectProcessor): the registers, the program address, the stack pointer, PeekMemory and PokeMemory, the current
//space, IsAtBreakpoint, GetWatchHit and Step are the chosen one's.  Run runs them all and stops at any one's
//breakpoint or watched access; GetStoppedProcessor then says whose.  Step runs the others alongside the chosen one.  Processor 0 is the main one,
//chosen unless another is.  Each other processor has a breakpoint space of its own (GetProcessorSpace), and tells
//of each program it is given while events are watched (TakeProgramEvent).
//
//A target that can profile (CanProfile) is given the programs counted (SetProfilers, again whenever one starts or
//ends, NULL when none is) and gives each instruction it runs to the one that counts where it runs
//(CDebugProfilers::Find), described from the processor, as it runs: Run and Step both.  Another processor's program
//is counted in its space.
class CDebugTarget
{
public:
	virtual const char*			GetProcessorName(void) const =0;
	virtual size				NumAddressBits(void) const =0;
	virtual EDebugAddressFormat	GetAddressFormat(void) const =0;
	virtual size				NumRegisters(void) const =0;
	virtual void				GetRegister(size uiRegister, SDebugRegister* psDest) =0;
	virtual uint64				GetRegisterValue(size uiRegister) =0;
	virtual bool				SetRegisterValue(size uiRegister, uint64 uiValue) =0;

	virtual uint32				GetProgramAddress(void) =0;
	virtual void				SetProgramAddress(uint32 uiAddress) =0;
	virtual uint32				GetStackPointer(void) const =0;

	virtual CBreakpoints*		GetBreakpoints(void) =0;
	virtual size				NumBreakpointSpaces(void) const;
	virtual const char*			GetBreakpointSpaceName(size uiSpace);
	virtual CBreakpoints*		GetSpaceBreakpoints(size uiSpace);
	virtual CBreakpoints*		GetProcessBreakpoints(size uiSpace, uint32 uiProcess);
	virtual void				ClearBreakpoints(void);
	virtual void				EnableAllBreakpoints(bool bEnabled);

	virtual CDataWatches*			GetSpaceWatches(size uiSpace);
	virtual void					WatchesChanged(void);
	virtual const SDataWatchHit*	GetWatchHit(void) const;
	virtual bool					GetWatchAlias(size uiSpace, uint32 uiProcess, uint32 uiAddress, size* puiAliasSpace, uint32* puiAlias);
	virtual size					NumWatchSpaces(void) const;
	virtual const SDataWatchHit*	GetOtherWatchHit(size* puiSpace) const;
	virtual bool					TakeWatchAliasesChanged(void);
	bool							CanWatch(void);
	bool							IsAtWatch(void) const;

	virtual bool				HasProcesses(void) const;
	virtual size				NumProcesses(void) const;
	virtual bool				GetProcess(size uiIndex, SDebugProcess* psDest);
	virtual void				WatchEvents(bool bWatch);
	virtual bool				TakeProcessEvent(EDebugProcessEvent* peEvent, SDebugProcess* psDest);
	virtual bool				TakeBreak(SDebugProcess* psProcess, uint32* puiAddress);
	virtual bool				HasModules(void) const;
	virtual size				NumModules(void) const;
	virtual bool				GetModule(size uiIndex, SDebugModule* psDest);
	virtual bool				TakeModuleEvent(EDebugModuleEvent* peEvent, SDebugModule* psDest);
	virtual bool				HasThreads(void) const;
	virtual uint32				GetCurrentThread(void) const;
	virtual size				NumThreads(uint32 uiProcess);
	virtual bool				GetThread(uint32 uiProcess, size uiIndex, SDebugThread* psDest);
	virtual uint32				GetCurrentSpace(void) const;
	virtual uint32				GetCurrentProcess(void) const;
	virtual uint32				GetUserProcess(void) const;
	virtual bool				CanProfile(void) const;
	virtual void				SetProfilers(CDebugProfilers* pcProfilers);

	virtual size				NumProcessors(void) const;
	virtual const char*			GetProcessorTitle(size uiProcessor);
	virtual uint32				GetProcessorSpace(size uiProcessor);
	virtual bool				SelectProcessor(size uiProcessor);
	virtual size				GetSelectedProcessor(void) const;
	virtual size				GetStoppedProcessor(void) const;
	virtual bool				GetProgram(size uiProcessor, SDebugProcessorProgram* psDest);
	virtual bool				TakeProgramEvent(SDebugProcessorProgram* psDest);
	virtual bool				IsAtBreakpoint(void) const =0;
	virtual bool				IsStopped(void) const =0;

	//uiBudget is the target's own unit: instructions for a bare processor, cycles for a computer that keeps time.
	virtual void				Run(uint64 uiBudget) =0;
	//One instruction (or one step of one, or a cycle waiting).  False at a breakpoint, after a watched access
	//(IsAtWatch) or if the processor stopped.
	virtual bool				Step(void) =0;
	virtual void				Reset(void) =0;

	//Without side effects: devices are not read or written.  Return how many bytes there were memory for.
	virtual size				PeekMemory(uint32 uiAddress, void* pvDest, size uiSize) =0;
	virtual size				PokeMemory(uint32 uiAddress, void* pvSource, size uiSize) =0;
	//As PeekMemory and PokeMemory, in a breakpoint space's memory as that mode sees it now (uiSpace its index; user
	//mode's is the user process's, GetUserProcess).  A target with one memory has it in any.
	virtual size				PeekSpaceMemory(size uiSpace, uint32 uiAddress, void* pvDest, size uiSize);
	virtual size				PokeSpaceMemory(size uiSpace, uint32 uiAddress, void* pvSource, size uiSize);
	//In a message's space: DEBUG_SPACE_ANY is the one the processor is in.
	size						PeekIn(uint32 uiSpace, uint32 uiAddress, void* pvDest, size uiSize);
	size						PokeIn(uint32 uiSpace, uint32 uiAddress, void* pvSource, size uiSize);

	//NULL if nothing decodes this target's instructions: it can't be disassembled, and calls are stepped into.
	virtual CDebugDecoder*		GetDecoder(void) =0;
};


//Fills in a register's description (szFlags only for a flags register).
void SetDebugRegister(SDebugRegister* psDest, const char* szName, uint8 uiBits, EDebugRegisterKind eKind, const char* szFlags = "");

//How many of uiSize bytes at uiAddress are in a uiMemorySize block (none if uiAddress is past it).
size ClampDebugMemory(uint32 uiAddress, size uiSize, uint32 uiMemorySize);

//What the target's decoder makes of the instructions at uiAddress; 0 if it has none.
size DecodeDebugInstructions(CDebugTarget* pcTarget, uint32 uiAddress, size uiCount, SDebugInstruction* asDest);

//Fills in an instruction's address, length and bytes (from pcTarget's memory) with no text, kind DI_Other.
void StartDebugInstruction(SDebugInstruction* psDest, CDebugTarget* pcTarget, uint32 uiAddress, size uiLength);


#endif // __DEBUG_TARGET_H__
