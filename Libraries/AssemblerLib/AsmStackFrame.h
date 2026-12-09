/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela AssemblerLib

Codaphela AssemblerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela AssemblerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela AssemblerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __ASM_STACK_FRAME_H__
#define __ASM_STACK_FRAME_H__
#include "BaseLib/ArrayTemplate.h"
#include "AsmDebugRecords.h"


//The memories a walk reads.  A computer with a user mode sees other memory there at the same addresses (the HCP65's
//processes, each its own); one without has only the kernel's.  A kernel's interrupt from user mode is called from user
//mode's code (a kind of entry of the processor's: Assembler65Lib's ADE_UserInterrupt).
enum EAsmStackSpace
{
	ASS_Kernel,
	ASS_User,
};


//A stopped processor's registers as a walk knows them, by the processor's own register names (AsmDebugRecords.h's
//EAsmW65C816DebugRegister or EAsm65C64DebugRegister, S first), with the program address and the space its code runs
//in.  A caller's registers are those its callee saved for it, and those calls keep; the rest aren't known.  A
//processor's are read from a stopped emulator by its toolchain (for the 65, Assembler65Lib's AsmW65C816StackRegisters
//and Asm65C64StackRegisters).
struct SAsmStackRegisters
{
	uint32	uiPC;
	uint8	uiSpace;		//EAsmStackSpace.
	uint32	uiKnown;		//A bit for each register known.
	uint64	auiValues[ASM_DEBUG_REGISTERS];

	void	Init(uint32 uiPCIn, EAsmStackSpace eSpace);
	void	Set(size uiRegister, uint64 uiValue);
	void	Forget(size uiRegister);
	bool	IsKnown(size uiRegister) const;
	uint64	Get(size uiRegister) const;
	uint32	GetS(void) const;
};


//A function on the stack, as a stack walk finds it (for the 65, Assembler65Lib's CAsm65StackWalker::Walk): where it is
//(uiPC, the instruction it runs next, or for a caller the one its call returns to), its registers (S as it was before
//the call it made; the first frame's are the processor's), the space its code and stack are in, and its frame address
//(S before its own call, bFrame once a walk has found it).  psFunction is NULL for code the debug records don't
//describe: the walk stops there.  bInnermost for the first call of a walk.
//
//A walk with inlines (DebuggerFPlan.txt F2-4) has a row for each inlined call the code is in, innermost first, before
//its function's: iInline is the row's inline (an index among psFunction's, -1 for the function itself), and iCalled
//the inline just inside it (-1 for the innermost row of its call), whose call is the row's line.
//Design page: Docs/compiler/design/assemblerlib.md
struct SAsmStackFrame : public SAsmStackRegisters
{
	SAsmDebugFunction*		psFunction;
	CAsmDebugRecords*		pcRecords;
	uint32					uiFrame;
	bool					bFrame;
	bool					bInnermost;
	int32					iInline;
	int32					iCalled;

	uint32				GetLineAddress(void);
	const char*			GetName(void);
	SAsmDebugInline*	GetCalled(void);
	bool				IsInline(void);
};


typedef CArrayTemplate<SAsmStackFrame>		CArrayAsmStackFrames;


#endif // __ASM_STACK_FRAME_H__

