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
#ifndef __W65C816_DEBUG_DECODER_H__
#define __W65C816_DEBUG_DECODER_H__
#include "MicroprocessorLib/AddressingMode.h"
#include "DebugTarget.h"


//A W65C816's instructions from what MicroprocessorLib knows of them (CW65C816InstructionFactory: their names and addressing
//modes), for a target without an assembler to ask.  The text is the manufacturer's syntax: LDA ($12),Y.  The immediates'
//widths are the target's now (its P and E, numbered as W65C816DebugRegisters numbers them), changed by any REP and SEP among
//the instructions.
class CW65C816DebugDecoder : public CDebugDecoder
{
public:
	void	Init(void);
	void	Kill(void);

	size	Decode(CDebugTarget* pcTarget, uint32 uiAddress, size uiCount, SDebugInstruction* asDest) override;

protected:
	static EAddressingMode	GetMode(uint8 uiOpcode);
	static const char*		GetName(uint8 uiOpcode);
	static size				GetLength(uint8 uiOpcode, bool bMemory8, bool bIndex8);
	static void				SetFlow(SDebugInstruction* psInstruction, uint32 uiOperand);
	static void				SetText(SDebugInstruction* psInstruction, uint32 uiOperand);
};


#endif // __W65C816_DEBUG_DECODER_H__
