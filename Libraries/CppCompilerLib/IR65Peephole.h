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
#ifndef __I_R_65_PEEPHOLE_H__
#define __I_R_65_PEEPHOLE_H__
#include "BaseLib/MapStringInt.h"
#include "BaseLib/HashMapString.h"
#include "IR65Code.h"
#include "IRHeldValues.h"


#define IR65_VALUE_UNKNOWN		IR_HELD_NONE	//A register holding nothing known.
#define IR65_HELD_ZERO_W		0x01			//W is known to be 0 (SIRHeld's uiFacts): after a cpy W, 0, until something
												//writes it or a call or a label two ways reach differently comes.


//What A, B, X and Y hold (32 bits of) is an SIRHeld: registers 0 to 3, one slot each, an index into CIR65Peephole's
//values or IR65_VALUE_UNKNOWN; and IR65_HELD_ZERO_W.


//What a value is: an operand a register was copied from (or stored to).
struct SIR65Value
{
	uint8	uiNames;		//A bit per register it names: IR65_CODE_ALL's four, then S, V and W.
	uint8	uiBase;			//For memory, the register the offset is from: 'W', 'V' or 'S'; else 0.
	int32	iOffset;		//For memory, the offset.
};


typedef CArrayTemplate<SIR65Value>	CArrayIR65Value;


//The last clean up of a function's finished 65C64 code (IR.txt 65C64 back end, Peephole), after the Flags and
//Widths passes have added their own code: a cpy of a value the register already holds goes (registers,
//constants, and the function's own memory, which is never volatile; and a cpy W, 0 where W is 0 already), a jump to a jump goes straight to where
//that one goes, a bra to a ret is a ret, a branch round a bra is the opposite branch to the bra's label, a branch
//to the next line goes and so does code nothing reaches.  The passes over branches are the ones both back ends
//share (IRBranchPasses.h), over mcCode; ReturnDirectly is the 65C64's own.  What registers hold is worked out by
//the pass both back ends share (IRFindHeldLoads), over the code as this CIRHeldCode.
class CIR65Peephole : public CIRHeldCode
{
protected:
	CIR65Code*				mpcCode;		//The code the pass runs over (Run).
	CArrayChars				maszValues;		//The operands registers hold, as written...
	CHashMapString<int32>	mmValues;		//...and each one's index there.
	CArrayIR65Value			masValues;		//What each of them is.
	CArrayTemplate<int16>	maiCopied;		//Per line: the value a cpy to a register (or a store from one) copies.
	CArrayTemplate<uint8>	mauiDemand;		//Per line: the flags read after it before they are set.
	bool					mbHomeV;		//V is a value's home in the function (SIR65Frame::bHomeV): [n + V] isn't its own memory.

public:
	void	Init(void);
	void	Kill(void);

	bool	Run(CIR65Code* pcCode, bool bHomeV);
	void	Optimise(CChars* pszCode, size uiStart, bool bHomeV);

	int		NumRegisters(void) override;
	int		NumSlots(void) override;
	void	Transfer(size uiLine, bool bBlockStart, SIRHeld* psHeld) override;
	bool	IsHeldLoad(size uiLine, bool bBlockStart, bool bReached, SIRHeld* psHeld) override;
	bool	TransfersHeldLoads(void) override;

protected:
	bool	RemoveCopies(void);
	int16	AddValue(const char* szOperand, size uiLength);
	void	ComputeCopied(void);
	void	TransferW(size uiLine, SIRHeld* psState);
	void	ComputeBlocks(CArrayIRHeldBlock* pasBlocks);
	void	TransferValues(size uiLine, SIRHeld* psState);
	void	Forget(SIRHeld* psState, uint8 uiNames);
	void	ForgetMemory(SIRHeld* psState, const char* szOperand, size uiLength);
	int16	Canonical(SIRHeld* psState, int16 iValue);

	bool	ReturnDirectly(void);
};


#endif // __I_R_65_PEEPHOLE_H__

