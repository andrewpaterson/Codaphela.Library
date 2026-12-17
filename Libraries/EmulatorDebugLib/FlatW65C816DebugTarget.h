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
#ifndef __FLAT_W65C816_DEBUG_TARGET_H__
#define __FLAT_W65C816_DEBUG_TARGET_H__
#include "MicroprocessorLib/FastW65C816.h"
#include "DebugTarget.h"


class CDebugProfiler;


//A CFastW65C816 with nothing but memory: a flat block at 00:0000, uiMemorySize bytes.  Reads past it are $FF and
//writes are ignored.  Run's budget is instructions.  It has no decoder unless it is given one (SetDecoder):
//CW65C816DebugDecoder, or one that writes as an assembler does.
class CFlatW65C816DebugTarget : public CDebugTarget
{
protected:
	CFastW65C816	mcMPU;
	uint8*			mpuiMemory;
	uint32			muiMemorySize;
	CDebugDecoder*	mpcDecoder;
	CDebugProfiler*	mpcProfiler;	//While a program is counted in it.

public:
	void			Init(uint32 uiMemorySize);
	void			Kill(void);

	CFastW65C816*	GetMPU(void);
	uint8*			GetMemory(void) const;
	void			SetDecoder(CDebugDecoder* pcDecoder);

	const char*		GetProcessorName(void) const override;
	size			NumAddressBits(void) const override;
	EDebugAddressFormat	GetAddressFormat(void) const override;
	size			NumRegisters(void) const override;
	void			GetRegister(size uiRegister, SDebugRegister* psDest) override;
	uint64			GetRegisterValue(size uiRegister) override;
	bool			SetRegisterValue(size uiRegister, uint64 uiValue) override;

	uint32			GetProgramAddress(void) override;
	void			SetProgramAddress(uint32 uiAddress) override;
	uint32			GetStackPointer(void) const override;

	CBreakpoints*	GetBreakpoints(void) override;
	bool			IsAtBreakpoint(void) const override;
	bool			IsStopped(void) const override;

	CDataWatches*			GetSpaceWatches(size uiSpace) override;
	void					WatchesChanged(void) override;
	const SDataWatchHit*	GetWatchHit(void) const override;

	void			Run(uint64 uiBudget) override;
	bool			Step(void) override;
	void			Reset(void) override;

	bool			CanProfile(void) const override;
	void			SetProfilers(CDebugProfilers* pcProfilers) override;

	size			PeekMemory(uint32 uiAddress, void* pvDest, size uiSize) override;
	size			PokeMemory(uint32 uiAddress, void* pvSource, size uiSize) override;
	CDebugDecoder*	GetDecoder(void) override;

protected:
	bool			ProfiledStep(void);
	static uint8	ReadByte(void* pvContext, uint32 uiAddress);
	static void		WriteByte(void* pvContext, uint32 uiAddress, uint8 uiValue);
};


//One instruction of pcMPU's, described to pcProfiler from uiOpcode (the byte at its program address, read by the caller
//from wherever its memory is): the flat target's, the HCP65's CPU's and its coprocessors'.
bool StepW65C816Profiled(CFastW65C816* pcMPU, uint8 uiOpcode, CDebugProfiler* pcProfiler);


#endif // __FLAT_W65C816_DEBUG_TARGET_H__
