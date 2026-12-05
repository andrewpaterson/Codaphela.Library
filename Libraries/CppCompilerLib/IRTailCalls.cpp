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
#include "IRTailCalls.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether the call at uiCall in pcBlock is the last thing pcFunction does
// (TailShape) and the callee may be jumped to in place of it: it is named
// (not called through a pointer) and isn't variadic (a variadic call's
// arguments are all pushed, for the caller to remove).  With exceptions
// (bExceptions) the callee must be a function of the module: a jump to it
// returns with the carry as the callee leaves it, which only a function
// compiled here is known to leave clear when nothing was thrown (another
// unit's may be assembly).  Whether the callee may run without the
// caller's frame is FrameEscapes'.
//
//////////////////////////////////////////////////////////////////////////
bool CIRTailCalls::IsTailCall(CIRModule* pcModule, CIRFunction* pcFunction, CIRBlock* pcBlock, size uiCall, bool bExceptions)
{
	SIRInstruction*	psCall;
	SIRReference	sCallee;

	psCall = pcBlock->masInstructions.SafeGet(uiCall);
	if ((psCall == NULL) || (psCall->uiOpcode != IRO_Call) || (psCall->uiFlags & IRF_Variadic))
	{
		return false;
	}
	sCallee = psCall->asArguments[0];
	if (!sCallee.IsSymbol())
	{
		return false;
	}
	if (bExceptions && (pcModule->FindFunction(sCallee.Index()) == NULL))
	{
		return false;
	}
	return TailShape(pcFunction, pcBlock, uiCall);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the call at uiCall in pcBlock is pcFunction calling itself as
// the last thing it does, which EliminateTailRecursion makes a jump back
// to its start.
//
//////////////////////////////////////////////////////////////////////////
bool CIRTailCalls::IsSelfTailCall(CIRModule* pcModule, CIRFunction* pcFunction, CIRBlock* pcBlock, size uiCall)
{
	SIRInstruction*	psCall;
	SIRReference	sCallee;

	psCall = pcBlock->masInstructions.SafeGet(uiCall);
	if ((psCall == NULL) || (psCall->uiOpcode != IRO_Call) || (psCall->uiFlags & IRF_Variadic))
	{
		return false;
	}
	sCallee = psCall->asArguments[0];
	if (!sCallee.IsSymbol() || (sCallee.Index() != pcFunction->muiSymbol))
	{
		return false;
	}
	return TailShape(pcFunction, pcBlock, uiCall);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is done after the call at uiCall but return what it returned:
//
//		%r = call T f(...)					%r = call T f(...)
//		ret T %r							jmp exit	(exit: {%p = phi T [.., %r]} ret T %p)
//
// or, with exceptions, the call tested and an exception going straight on:
//
//		%r = call T f(...)
//		%t = thrown i1
//		brif %t, throw, exit				(throw: only a throw; exit: as above)
//
// A function that returns nothing returns after the call whatever the call
// returns.  One that returns a value returns the call's, of its own type.
//
//////////////////////////////////////////////////////////////////////////
bool CIRTailCalls::TailShape(CIRFunction* pcFunction, CIRBlock* pcBlock, size uiCall)
{
	SIRInstruction*	psCall;
	SIRInstruction*	psThrown;
	SIRJump*		psJump;
	size			uiInstructions;

	psCall = pcBlock->masInstructions.Get(uiCall);
	uiInstructions = pcBlock->masInstructions.NumElements();
	psJump = &pcBlock->msJump;
	if (uiCall + 1 == uiInstructions)
	{
		if (psJump->uiKind == IRJ_Return)
		{
			return ReturnsResult(pcFunction, pcBlock, NULL, psCall);
		}
		if (psJump->uiKind == IRJ_Jump)
		{
			return ReturnsResult(pcFunction, pcBlock, psJump->pcThen, psCall);
		}
		return false;
	}
	if (uiCall + 2 != uiInstructions)
	{
		return false;
	}
	psThrown = pcBlock->masInstructions.Get(uiCall + 1);
	if ((psThrown->uiOpcode != IRO_Thrown) || (psJump->uiKind != IRJ_Branch) || !psJump->sArgument.Equals(psThrown->sResult) || !OnlyThrows(psJump->pcThen))
	{
		return false;
	}
	return ReturnsResult(pcFunction, pcBlock, psJump->pcElse, psCall);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFrom returns psCall's result (or nothing, for a function that
// returns nothing): itself (pcTo NULL), or by going to pcTo, a block of no
// instructions that returns it, as itself or as a phi's argument from
// pcFrom.
//
//////////////////////////////////////////////////////////////////////////
bool CIRTailCalls::ReturnsResult(CIRFunction* pcFunction, CIRBlock* pcFrom, CIRBlock* pcTo, SIRInstruction* psCall)
{
	SIRJump*		psJump;
	SIRPhi*			psPhi;
	SIRPhiArgument*	psArgument;

	if (pcTo && (pcTo->masInstructions.NumElements() != 0))
	{
		return false;
	}
	psJump = pcTo ? &pcTo->msJump : &pcFrom->msJump;
	if (psJump->uiKind != IRJ_Return)
	{
		return false;
	}
	if (pcFunction->msReturnType.IsNone())
	{
		return true;
	}
	if (psCall->sResult.IsNone() || !psCall->sType.Equals(pcFunction->msReturnType))
	{
		return false;
	}
	if (psJump->sArgument.Equals(psCall->sResult))
	{
		return true;
	}
	if (pcTo == NULL)
	{
		return false;
	}
	psPhi = pcTo->FindPhi(psJump->sArgument);
	if (psPhi == NULL)
	{
		return false;
	}
	psArgument = pcTo->FindPhiArgument(psPhi, pcFrom);
	return (psArgument != NULL) && psArgument->sValue.Equals(psCall->sResult);
}


//////////////////////////////////////////////////////////////////////////
//
// The block does nothing but leave the function with the exception.
//
//////////////////////////////////////////////////////////////////////////
bool CIRTailCalls::OnlyThrows(CIRBlock* pcBlock)
{
	return (pcBlock != NULL) && (pcBlock->masInstructions.NumElements() == 0) && (pcBlock->msJump.uiKind == IRJ_Throw);
}


//////////////////////////////////////////////////////////////////////////
//
// The block whose ret returns what the tail call at uiCall in pcBlock
// returned (TailShape): pcBlock, or the block it goes to.
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRTailCalls::ReturnBlock(CIRBlock* pcBlock, size uiCall)
{
	if (pcBlock->msJump.uiKind == IRJ_Return)
	{
		return pcBlock;
	}
	if (pcBlock->msJump.uiKind == IRJ_Jump)
	{
		return pcBlock->msJump.pcThen;
	}
	return pcBlock->msJump.pcElse;
}


//////////////////////////////////////////////////////////////////////////
//
// The block that only throws that the tail call at uiCall in pcBlock goes
// to when the callee threw, or NULL when the call isn't tested.
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRTailCalls::ThrowBlock(CIRBlock* pcBlock, size uiCall)
{
	if ((uiCall + 2 == pcBlock->masInstructions.NumElements()) && (pcBlock->msJump.uiKind == IRJ_Branch))
	{
		return pcBlock->msJump.pcThen;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an address in the function's own frame (a slot or an argaddr,
// or a pointer added to or copied from one) may be seen outside the
// function: used as anything but the address a load reads or a store
// writes (stored, passed, returned, compared, made an integer, a phi's
// argument).  A callee could then reach the frame, which a tail call
// takes away before it runs.
//
//////////////////////////////////////////////////////////////////////////
bool CIRTailCalls::FrameEscapes(CIRFunction* pcFunction)
{
	CArrayTemplate<uint8>	auiFrame;
	CIRBlock*				pcBlock;
	SIRInstruction*			psInstruction;
	SIRPhi*					psPhi;
	SIRReference			sValue;
	size					ui;
	size					uj;
	size					uk;
	int						i;
	bool					bChanged;
	bool					bAllowed;
	bool					bEscapes;

	auiFrame.Init();
	auiFrame.GrowToAtLeastNumElements(pcFunction->NumTemporaries(), true, 0);

	//The frame's addresses, through adds and copies (a loop's in any order).
	do
	{
		bChanged = false;
		for (ui = 0; ui < pcFunction->NumBlocks(); ui++)
		{
			pcBlock = pcFunction->GetBlock(ui);
			for (uj = 0; uj < pcBlock->masInstructions.NumElements(); uj++)
			{
				psInstruction = pcBlock->masInstructions.Get(uj);
				if (!psInstruction->sResult.IsTemporary() || *auiFrame.Get(psInstruction->sResult.Index()))
				{
					continue;
				}
				if ((psInstruction->uiOpcode == IRO_Slot) || (psInstruction->uiOpcode == IRO_ArgAddress) ||
					(((psInstruction->uiOpcode == IRO_PtrAdd) || (psInstruction->uiOpcode == IRO_Copy)) && psInstruction->asArguments[0].IsTemporary() && *auiFrame.Get(psInstruction->asArguments[0].Index())))
				{
					*auiFrame.Get(psInstruction->sResult.Index()) = 1;
					bChanged = true;
				}
			}
		}
	}
	while (bChanged);

	//Their uses.
	bEscapes = false;
	for (ui = 0; !bEscapes && (ui < pcFunction->NumBlocks()); ui++)
	{
		pcBlock = pcFunction->GetBlock(ui);
		for (uj = 0; !bEscapes && (uj < pcBlock->masPhis.NumElements()); uj++)
		{
			psPhi = pcBlock->masPhis.Get(uj);
			for (uk = 0; uk < psPhi->asArguments.NumElements(); uk++)
			{
				sValue = psPhi->asArguments.Get(uk)->sValue;
				if (sValue.IsTemporary() && *auiFrame.Get(sValue.Index()))
				{
					bEscapes = true;
					break;
				}
			}
		}
		for (uj = 0; !bEscapes && (uj < pcBlock->masInstructions.NumElements()); uj++)
		{
			psInstruction = pcBlock->masInstructions.Get(uj);
			for (i = 0; i < IR_INSTRUCTION_ARGUMENTS; i++)
			{
				sValue = psInstruction->asArguments[i];
				if (!sValue.IsTemporary() || !*auiFrame.Get(sValue.Index()))
				{
					continue;
				}
				bAllowed = ((psInstruction->uiOpcode == IRO_Load) && (i == 0)) ||
						   ((psInstruction->uiOpcode == IRO_Store) && (i == 1)) ||
						   (((psInstruction->uiOpcode == IRO_PtrAdd) || (psInstruction->uiOpcode == IRO_Copy)) && (i == 0));
				if (!bAllowed)
				{
					bEscapes = true;
					break;
				}
			}
		}
		sValue = pcBlock->msJump.sArgument;
		if (!bEscapes && sValue.IsTemporary() && *auiFrame.Get(sValue.Index()))
		{
			bEscapes = true;
		}
	}
	auiFrame.Kill();
	return bEscapes;
}

