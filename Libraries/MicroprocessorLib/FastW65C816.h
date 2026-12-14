/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __FAST_W65C816_H__
#define __FAST_W65C816_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/Chars.h"
#include "W65C816.h"
#include "Breakpoints.h"


//Memory outside the flat block.  Each is one bus cycle the W65C816S drives with VDA or VPA high.
typedef uint8(*CFastW65C816ReadByte)(void* pvContext, uint32 uiAddress);
typedef void(*CFastW65C816WriteByte)(void* pvContext, uint32 uiAddress, uint8 uiValue);

//Bus events a computer around the processor may need to see, for example to switch memory maps.
typedef void(*CFastW65C816Signal)(void* pvContext, uint8 uiSignal);


#define FAST_W65C816_BANKS					0x100	//The 24 bit address space's 64KB banks.


#define FAST_W65C816_NEXT_INSTRUCTION	0
#define FAST_W65C816_NEXT_IRQ			1
#define FAST_W65C816_NEXT_NMI			2


#define FAST_W65C816_SIGNAL_VECTOR_PULL	0	//VPB is about to go low: an interrupt, BRK, COP or reset vector is read next.
#define FAST_W65C816_SIGNAL_RTI			1	//An RTI opcode has been fetched; its pulls come next.
#define FAST_W65C816_SIGNAL_NATIVE		2	//XCE has just cleared E.
#define FAST_W65C816_SIGNAL_WDM			3	//WDM has run (a no-op): its signature byte is the one before PC.
#define FAST_W65C816_SIGNAL_VECTOR_SECOND	4	//The vector's first byte has been read; its second is read next (VPB is still low).


//An instruction level W65C816S.  It does what CW65C816 does an instruction at a time, without pins, bus
//cycles or a timeline.  One Step is one CW65CMeta::TickInstruction: an instruction, a hardware interrupt,
//one byte of a block move, or a cycle while WAI waits.  Interrupt inputs are sampled at the end of each
//Step, as the simulator samples them on an instruction's last cycle.
//
//It counts every clock cycle (internal ones too) and makes the memory accesses the simulator makes with
//VDA or VPA high, in the same order.  Internal cycles (VDA and VPA low) are only counted.  ABORTB and RDY
//are not modelled.  NMIB is edge triggered.
//
//Memory is a flat block at 00:0000 (puiMemory, uiMemorySize bytes, read and written directly) and the
//callbacks for every other address, and for a hole in the block (SetHole, where devices are).  SetMirror makes the
//block repeat up the address space (a processor with fewer address lines than 24: a coprocessor's 1MB): every bank is
//then the block's bank at its address modulo the mirror, the hole too, and the callbacks get the whole address.
//
//Step and Run return, without executing it, when the next instruction is at an enabled breakpoint
//(GetBreakpoints, IsAtBreakpoint).  The next Step or Run executes it.  Run only checks addresses while a
//breakpoint is enabled: without one its loop is a copy that doesn't look them up.
//
//They also return after an instruction that read or wrote a watched address (GetWatches, UseWatches, IsAtWatch):
//reads and writes have bank tables of their own (mapuiReadBanks, mapuiWriteBanks), without the banks a watch is in,
//so only accesses to those banks look (WatchesChanged).  Fetches use mapuiBanks and are never watched.
//Design page: Docs/libraries/microprocessorlib/simulators.md
class CFastW65C816
{
protected:
	uint16					muiC;
	uint16					muiX;
	uint16					muiY;
	uint16					muiS;
	uint16					muiD;
	uint16					muiPC;
	uint8					muiDBR;
	uint8					muiPBR;
	uint8					muiP;		//M and X (bits 5 and 4) are always set in emulation mode.
	bool					mbE;

	bool					mbStopped;
	bool					mbWaiting;
	bool					mbIrq;
	bool					mbNmi;
	bool					mbNmiPending;
	uint8					muiNext;	//FAST_W65C816_NEXT_*, decided at the end of each Step.

	uint64					muiCycles;
	uint32					muiWrap;	//How the byte after an operand's address wraps, see Next.

	uint8*					mpuiMemory;
	uint8*					mapuiBanks[FAST_W65C816_BANKS];	//Each bank in mpuiMemory when all of it is plain memory, else NULL.
	uint8*					mapuiReadBanks[FAST_W65C816_BANKS];		//mapuiBanks without the banks reads are watched in.
	uint8*					mapuiWriteBanks[FAST_W65C816_BANKS];	//mapuiBanks without the banks writes are watched in.
	uint8*					mpuiProgramBank;			//PBR's.
	uint32					muiMemorySize;
	uint32					muiHoleStart;
	uint32					muiHoleSize;
	uint32					muiMirrorMask;		//An address's bits that reach the flat block (SetMirror), all of them by default.
	CFastW65C816ReadByte	mfReadByte;
	CFastW65C816WriteByte	mfWriteByte;
	void*					mpvContext;
	CFastW65C816Signal		mfSignal;	//NULL if no one is listening.

	CBreakpoints			mcBreakpoints;
	CBreakpoints*			mpcBreakpoints;		//The ones looked at: mcBreakpoints unless UseBreakpoints chose others.
	CBreakpoints*			mpcMoreBreakpoints;	//Looked at too (a process's, with its mode's), NULL for none.
	bool					mbBreakpointsChanged;	//UseBreakpoints was called during Run: it chooses its loop again.
	bool					mbAtBreakpoint;		//Step or Run returned at a breakpoint; the next executes it.
	bool					mbMoving;			//The next instruction is the rest of a block move.
	bool					mbFetching;			//The bus read under way is a program fetch (VPA high): IsFetching.
	CDataWatches			mcWatches;
	CDataWatches*			mpcWatches;			//The ones looked at: mcWatches unless UseWatches chose others.
	SDataWatchHit			msWatchHit;

public:
	void		Init(CFastW65C816ReadByte fReadByte, CFastW65C816WriteByte fWriteByte, void* pvContext, uint8* puiMemory, uint32 uiMemorySize);
	void		Kill(void);

	void		SetHole(uint32 uiStart, uint32 uiEnd);
	void		SetMirror(uint32 uiSize);
	void		SetSignal(CFastW65C816Signal fSignal);
	void		Reset(void);
	bool		Step(void);
	size		Run(size uiMaxInstructions);

	void		SetIRQ(bool bLow);
	void		SetNMI(bool bLow);

	CBreakpoints*			GetBreakpoints(void);
	void					UseBreakpoints(CBreakpoints* pcBreakpoints, CBreakpoints* pcMoreBreakpoints = NULL);
	CBreakpoints*			GetUsedBreakpoints(void) const;
	CBreakpoints*			GetMoreUsedBreakpoints(void) const;
	bool					IsAtBreakpoint(void) const;
	CDataWatches*			GetWatches(void);
	void					UseWatches(CDataWatches* pcWatches);
	CDataWatches*			GetUsedWatches(void) const;
	void					WatchesChanged(void);
	bool					IsAtWatch(void) const;
	const SDataWatchHit*	GetWatchHit(void) const;

	uint16		GetC(void) const;
	uint16		GetX(void) const;
	uint16		GetY(void) const;
	uint16		GetS(void) const;
	uint16		GetD(void) const;
	uint8		GetDataBank(void) const;
	uint8		GetProgramBank(void) const;
	uint16		GetProgramCounter(void) const;
	uint32		GetProgramAddress(void) const;
	uint8		GetP(void) const;
	bool		IsEmulation(void) const;
	bool		IsStopped(void) const;
	bool		IsWaiting(void) const;
	bool		IsFetching(void) const;
	bool		IsInstructionNext(void) const;
	uint64		NumCycles(void) const;
	void		Idle(uint64 uiCycles);

	//What an instruction does, by its opcode, for a profiler (MicroprocessorLib's names for the opcodes,
	//W65C816InstructionCodes.h).
	static bool	IsCall(uint8 uiOpcode);
	static bool	IsReturn(uint8 uiOpcode);
	static bool	SetsFrame(uint8 uiOpcode);
	static bool	HasDirectPageOperand(uint8 uiOpcode);

	bool		AppendDifferences(CW65C816* pcMPU, CChars* psz);
	void		AppendDifference(CChars* psz, const char* szName, uint64 uiOther, uint64 uiThis);

	//Only for tests.  They set registers directly, bypassing reset and instructions.
	void		TestSetC(uint16 uiC);
	void		TestSetX(uint16 uiX);
	void		TestSetY(uint16 uiY);
	void		TestSetS(uint16 uiS);
	void		TestSetD(uint16 uiD);
	void		TestSetDataBank(uint8 uiDataBank);
	void		TestSetProgramCounter(uint8 uiProgramBank, uint16 uiProgramCounter);
	void		TestSetP(uint8 uiP, bool bEmulation);

protected:
	void		Execute(void);
	void		SetBanks(void);
	void		SetProgramBank(uint8 uiBank);
	bool		NeedsDeciding(void);
	bool		IsBreakpointNext(void);
	bool		AnyBreakpoints(void);
	bool		IsBreakpointAt(uint32 uiAddress);
	bool		Breaks(void);
	void		Decide(void);
	void		Interrupt(uint16 uiNativeVector, uint16 uiEmulationVector, bool bHardware);

	uint8		Read(uint32 uiAddress);
	uint8		ReadBus(uint32 uiAddress);
	void		Write(uint32 uiAddress, uint8 uiValue);
	uint8		FetchHere(void);
	uint8		Fetch(void);
	uint16		Fetch16(void);
	uint32		Next(uint32 uiAddress);
	void		Push(uint8 uiValue);
	void		Push16(uint8 uiValue);
	uint8		Pull(void);
	uint8		Pull16(void);

	void		SetP(uint8 uiP);
	void		SetNZ8(uint8 uiValue);
	void		SetNZ16(uint16 uiValue);
	void		SetNZM(uint16 uiValue);
	void		SetNZX(uint16 uiValue);
	bool		IsM16(void) const;
	bool		IsX16(void) const;

	uint16		ReadM(uint32 uiAddress);
	uint16		ReadX(uint32 uiAddress);
	void		WriteM(uint32 uiAddress, uint16 uiValue);
	void		WriteX(uint32 uiAddress, uint16 uiValue);
	uint16		ImmediateM(void);
	uint16		ImmediateX(void);

	uint32		Direct(uint32 uiOffset);
	uint32		AddressAbsolute(void);
	uint32		AddressAbsoluteIndexed(uint16 uiIndex, bool bAlways);
	uint32		AddressLong(void);
	uint32		AddressLongX(void);
	uint32		AddressDirect(void);
	uint32		AddressDirectIndexed(uint16 uiIndex);
	uint32		AddressIndirect(void);
	uint32		AddressIndirectX(void);
	uint32		AddressIndirectY(bool bAlways);
	uint32		AddressIndirectLong(void);
	uint32		AddressIndirectLongY(void);
	uint32		AddressStack(void);
	uint32		AddressStackY(void);

	void		ORA(uint16 uiValue);
	void		AND(uint16 uiValue);
	void		EOR(uint16 uiValue);
	void		ADC(uint16 uiValue);
	void		SBC(uint16 uiValue);
	void		Decimal(uint16 uiValue, bool bSubtract);
	void		Compare(uint16 uiRegister, uint16 uiValue, bool b16);
	void		BIT(uint16 uiValue);
	void		LDA(uint16 uiValue);
	void		LDX(uint16 uiValue);
	void		LDY(uint16 uiValue);

	uint16		ASL(uint16 uiValue);
	uint16		LSR(uint16 uiValue);
	uint16		ROL(uint16 uiValue);
	uint16		ROR(uint16 uiValue);
	uint16		INC(uint16 uiValue);
	uint16		DEC(uint16 uiValue);
	uint16		TSB(uint16 uiValue);
	uint16		TRB(uint16 uiValue);
	void		ModifyAccumulator(uint8 uiOperation);
	void		Modify(uint32 uiAddress, uint8 uiOperation);
	uint16		Operate(uint8 uiOperation, uint16 uiValue);

	void		Branch(bool bTaken);
	void		SetIndex(uint16* puiIndex, uint16 uiValue);
	void		TransferToA(uint16 uiValue);
	void		BlockMove(int iStep);
};


#endif // __FAST_W65C816_H__

