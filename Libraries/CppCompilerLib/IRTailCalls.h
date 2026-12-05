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
#ifndef __I_R_TAIL_CALLS_H__
#define __I_R_TAIL_CALLS_H__
#include "IRModule.h"


//Which calls are the last thing their function does (TailCallPlan.txt step 1), for the optimiser's
//EliminateTailRecursion (a call of the function itself becomes a jump back to its start) and for the back ends (a call
//of another function becomes a jump to it once the frame is gone: CIR65Backend::RunTailCalls,
//CIRW65C816Backend::TailCalls).  A call is in tail position when nothing is done after it but return what it
//returned (or nothing): its block returns, or jumps to a block that only returns, and with exceptions it may also be
//tested (a thrown) and go to a block that only throws.  Whether the callee may then run without the caller's frame is
//the function's question (FrameEscapes), asked once.
//Design page: Docs/compiler/design/ir.md
class CIRTailCalls
{
public:
	static bool			IsTailCall(CIRModule* pcModule, CIRFunction* pcFunction, CIRBlock* pcBlock, size uiCall, bool bExceptions);
	static bool			IsSelfTailCall(CIRModule* pcModule, CIRFunction* pcFunction, CIRBlock* pcBlock, size uiCall);
	static bool			FrameEscapes(CIRFunction* pcFunction);
	static CIRBlock*	ReturnBlock(CIRBlock* pcBlock, size uiCall);
	static CIRBlock*	ThrowBlock(CIRBlock* pcBlock, size uiCall);

protected:
	static bool			TailShape(CIRFunction* pcFunction, CIRBlock* pcBlock, size uiCall);
	static bool			ReturnsResult(CIRFunction* pcFunction, CIRBlock* pcFrom, CIRBlock* pcTo, SIRInstruction* psCall);
	static bool			OnlyThrows(CIRBlock* pcBlock);
};


#endif // __I_R_TAIL_CALLS_H__

