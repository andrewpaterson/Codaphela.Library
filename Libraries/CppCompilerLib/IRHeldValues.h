/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __I_R_HELD_VALUES_H__
#define __I_R_HELD_VALUES_H__
#include "BaseLib/PrimitiveTypes.h"
#include "BaseLib/ArrayTemplate.h"


#define IR_HELD_REGISTERS	4			//The most registers a back end follows (the 65C64's A, B, X and Y).
#define IR_HELD_SLOTS		2			//The most values one register is known to hold at once.
#define IR_HELD_NONE		-1			//An empty slot.


//What a back end's registers are known to hold as a line starts: per register, up to IR_HELD_SLOTS values (a back
//end's own numbers for its operands, IR_HELD_NONE for none), and facts of the back end's own (bits that hold only
//while every way in has them).
struct SIRHeld
{
	int32	aaiValues[IR_HELD_REGISTERS][IR_HELD_SLOTS];
	uint32	uiFacts;
};
typedef CArrayTemplate<SIRHeld>	CArrayIRHeld;


//A block of a function's code for IRFindHeldLoads: its lines uiFirst up to uiEnd, the blocks it goes on to (-1 for
//none), and whether it may be gone to from outside the code (a function's entry).
struct SIRHeldBlock
{
	size	uiFirst;
	size	uiEnd;
	int		aiNext[2];
	bool	bEntered;
};
typedef CArrayTemplate<SIRHeldBlock>	CArrayIRHeldBlock;


//A function's code as the pass over what its registers hold sees it (IRFindHeldLoads), as CIRBranchCode is for the
//branch passes: what each line does to what the registers hold, and whether a line loads a register with what it
//holds already (and may go).  The 65C64's CIR65Peephole and the W65C816's PeepholeRegisters and
//PeepholeFlowRegisters are each one.
class CIRHeldCode
{
public:
	virtual int		NumRegisters(void) = 0;
	virtual int		NumSlots(void) = 0;
	virtual void	Transfer(size uiLine, bool bBlockStart, SIRHeld* psHeld) = 0;
	virtual bool	IsHeldLoad(size uiLine, bool bBlockStart, bool bReached, SIRHeld* psHeld) = 0;
	virtual bool	TransfersHeldLoads(void) = 0;
};


void	IRForgetHeld(SIRHeld* psHeld);
void	IRMeetHeld(SIRHeld* psHeld, SIRHeld* psOther, int iRegisters, int iSlots);
bool	IRSameHeld(SIRHeld* psHeld, SIRHeld* psOther, int iRegisters, int iSlots);
bool	IRFindHeldLoads(CIRHeldCode* pcCode, CArrayIRHeldBlock* pasBlocks, size uiLines, bool bReachedOnly, CArrayTemplate<uint8>* pabLoads, CMallocator* pcMalloc);


#endif // __I_R_HELD_VALUES_H__
