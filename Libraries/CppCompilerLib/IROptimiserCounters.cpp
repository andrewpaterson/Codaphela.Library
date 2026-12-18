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
#include <string.h>
#include "IROptimiserInternal.h"


//The optimiser's loop counter passes: counters matched, narrowed and replaced, and multiplies by them reduced in
//strength.


//////////////////////////////////////////////////////////////////////////
//
// True if sStepped is sValue + 1.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::StepsByOne(SIRReference sStepped, SIRReference sValue)
{
	SIRInstruction*	psStep;

	psStep = mpcContext->mcDefinitions.Instruction(sStepped);
	return psStep && (psStep->uiOpcode == IRO_Add) && psStep->asArguments[0].Equals(sValue) && psStep->asArguments[1].IsConstant() &&
		(mpcFunction->GetSigned(psStep->asArguments[1]) == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// LoopGuarded of a compare in the form it looks for (a > b as b < a).
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::NarrowGuardedAs(size uiLoop, uint16 uiOpcode, SIRReference sA, SIRReference sB)
{
	if (IsIRSwappedComparison(uiOpcode))
	{
		return LoopGuarded(uiLoop, IRSwappedComparison(uiOpcode), sB, sA);
	}
	return LoopGuarded(uiLoop, uiOpcode, sA, sB);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the stepped counter sStepped is used only by the counter's phi,
// the compare, and phis after the loop on the way out of pcBlock (the
// block that tests it), which are added to papsExits.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::SteppedExitUses(size uiLoop, CIRBlock* pcBlock, SIRPhi* psCounter, SIRInstruction* psCompare, SIRReference sStepped, CArrayIRExitArguments* papsExits)
{
	SIRUse	sUse;
	bool	bUse;

	for (bUse = mpcFunction->FirstUse(&sUse, sStepped); bUse; bUse = mpcFunction->NextUse(&sUse))
	{
		if (sUse.eKind == IRUK_Instruction)
		{
			if (sUse.psInstruction != psCompare)
			{
				return false;
			}
		}
		else if (sUse.eKind == IRUK_Jump)
		{
			if (sUse.pcBlock != pcBlock)
			{
				return false;
			}
		}
		else if (sUse.psPhi != psCounter)
		{
			if (mpcContext->mcLoops.Contains(uiLoop, sUse.pcBlock) || (sUse.psArgument->pcBlock != pcBlock))
			{
				return false;
			}
			papsExits->Add(sUse.psArgument);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the loop is only entered when sInitial uiOpcode sBound
// (LoopGuarded), or the same of the narrower values they extend (the
// guard compares those once FoldConstants narrows it; a constant is the
// same constant narrow).
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::NarrowLoopGuarded(size uiLoop, uint16 uiOpcode, SIRReference sInitial, SIRReference sBound)
{
	SIRInstruction*	psInitial;
	SIRInstruction*	psBound;
	SIRType			sNarrow;
	SIRReference	sNarrowInitial;
	SIRReference	sNarrowBound;

	if (NarrowGuardedAs(uiLoop, uiOpcode, sInitial, sBound))
	{
		return true;
	}
	psInitial = sInitial.IsTemporary() ? mpcContext->mcDefinitions.Instruction(sInitial) : NULL;
	psBound = sBound.IsTemporary() ? mpcContext->mcDefinitions.Instruction(sBound) : NULL;
	if (psInitial && (psInitial->uiOpcode == IRO_SExt))
	{
		sNarrow = mpcFunction->TypeOf(psInitial->asArguments[0]);
	}
	else if (psBound && (psBound->uiOpcode == IRO_SExt))
	{
		sNarrow = mpcFunction->TypeOf(psBound->asArguments[0]);
	}
	else
	{
		return false;
	}

	if (psInitial && (psInitial->uiOpcode == IRO_SExt) && mpcFunction->TypeOf(psInitial->asArguments[0]).Equals(sNarrow))
	{
		sNarrowInitial = psInitial->asArguments[0];
	}
	else if (sInitial.IsConstant())
	{
		sNarrowInitial = mpcFunction->AddInteger(sNarrow, mpcFunction->GetSigned(sInitial));
	}
	else
	{
		return false;
	}
	if (psBound && (psBound->uiOpcode == IRO_SExt) && mpcFunction->TypeOf(psBound->asArguments[0]).Equals(sNarrow))
	{
		sNarrowBound = psBound->asArguments[0];
	}
	else if (sBound.IsConstant())
	{
		sNarrowBound = mpcFunction->AddInteger(sNarrow, mpcFunction->GetSigned(sBound));
	}
	else
	{
		return false;
	}
	return NarrowGuardedAs(uiLoop, uiOpcode, sNarrowInitial, sNarrowBound);
}


//////////////////////////////////////////////////////////////////////////
//
// 32 bit loop counters that stay in 16 bits count in 16 bits
// (NarrowCounter, for each block of each loop that leaves or goes round on
// a compare).
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::NarrowCounters(void)
{
	size		uiLoop;
	size		uiBlock;
	bool		bChanged;

	NeedLoops();
	bChanged = false;
	for (uiLoop = 0; uiLoop < mpcContext->mcLoops.NumLoops(); uiLoop++)
	{
		for (uiBlock = 0; uiBlock < mpcContext->mcLoops.NumBlocks(uiLoop); uiBlock++)
		{
			if (NarrowCounter(uiLoop, mpcContext->mcLoops.GetBlock(uiLoop, uiBlock)))
			{
				//The loops and definitions are found again for the next.
				ComputeLoops();
				bChanged = true;
				break;
			}
		}
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// pcBlock (in the loop) branches round the loop or out of it on a signed
// compare of a counter c (a 32 bit phi of the loop's head from c0 outside
// and c + 1 or c - 1 from inside, or that c + 1 or c - 1) with a bound N
// the loop doesn't change, going round while c moves towards N (up while
// < or <=, down while > or >=).  When c0 and N are known to fit 16 bits
// (SignedRange), with one to spare past c0 in the way it goes (unless the
// loop is only entered while c0 is towards N: NarrowLoopGuarded) and past
// N for <= and >=, c can't leave 16 bits: it stops at N (one past it for
// <= and >=), or one step past c0 when it starts past N.  So it counts in
// a 16 bit phi; the compare is of 16 bits, and other uses get it sign
// extended.  The 32 bit phi and step go (RemoveDeadCode).
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::NarrowCounter(size uiLoop, CIRBlock* pcBlock)
{
	SIRNarrowCounter	sNarrow;

	if (!FindNarrowCounter(uiLoop, pcBlock, &sNarrow) || !CheckNarrowCounter(uiLoop, pcBlock, &sNarrow))
	{
		return false;
	}
	RewriteNarrowCounter(uiLoop, pcBlock, &sNarrow);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The finding: the loop's test is a signed compare of a counter c (a phi
// of the head stepping by 1 or -1) with a bound N the loop doesn't change,
// going round while c moves towards N.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::FindNarrowCounter(size uiLoop, CIRBlock* pcBlock, SIRNarrowCounter* psNarrow)
{
	CIRBlock*		pcHead;
	size			uiPhi;

	if ((pcBlock->msJump.uiKind != IRJ_Branch) || !pcBlock->msJump.sArgument.IsTemporary() || (mpcContext->mcDefinitions.NumUses(pcBlock->msJump.sArgument) != 1))
	{
		return false;
	}
	psNarrow->psCompare = mpcContext->mcDefinitions.Instruction(pcBlock->msJump.sArgument);
	if ((psNarrow->psCompare == NULL) || (mpcContext->mcDefinitions.Block(psNarrow->psCompare->sResult) != pcBlock) || !psNarrow->psCompare->sType.Is(IRTK_I32))
	{
		return false;
	}
	psNarrow->uiOpcode = psNarrow->psCompare->uiOpcode;
	if (!IsIRSignedComparison(psNarrow->uiOpcode))
	{
		return false;
	}
	psNarrow->bRoundOnTrue = mpcContext->mcLoops.Contains(uiLoop, pcBlock->msJump.pcThen);
	if (psNarrow->bRoundOnTrue == mpcContext->mcLoops.Contains(uiLoop, pcBlock->msJump.pcElse))
	{
		return false;
	}

	//Which operand is the counter: the bound is the one the loop doesn't change.
	psNarrow->bBoundFirst = mpcContext->mcLoops.IsInvariant(uiLoop, psNarrow->psCompare->asArguments[0], &mpcContext->mcDefinitions);
	psNarrow->sCompared = psNarrow->psCompare->asArguments[psNarrow->bBoundFirst ? 1 : 0];
	psNarrow->sBound = psNarrow->psCompare->asArguments[psNarrow->bBoundFirst ? 0 : 1];
	if (!psNarrow->sCompared.IsTemporary() || !mpcContext->mcLoops.IsInvariant(uiLoop, psNarrow->sBound, &mpcContext->mcDefinitions) || mpcContext->mcLoops.IsInvariant(uiLoop, psNarrow->sCompared, &mpcContext->mcDefinitions))
	{
		return false;
	}

	//c: a phi of the head with c0 from outside and c +/- 1 from inside (psNarrow->sStepped); the compare is of c or c +/- 1.
	pcHead = mpcContext->mcLoops.GetBlock(uiLoop, 0);
	psNarrow->psCounter = NULL;
	for (uiPhi = 0; uiPhi < pcHead->masPhis.NumElements(); uiPhi++)
	{
		psNarrow->psCounter = pcHead->masPhis.Get(uiPhi);
		if (psNarrow->psCounter->sType.Is(IRTK_I32) && MatchCounter(uiLoop, psNarrow->psCounter, IR_COUNTER_SUB | IR_COUNTER_INSIDE, &psNarrow->sLoopCounter) &&
			(psNarrow->sCompared.Equals(psNarrow->psCounter->sResult) || psNarrow->sCompared.Equals(psNarrow->sLoopCounter.sNext)))
		{
			break;
		}
		psNarrow->psCounter = NULL;
	}
	if (psNarrow->psCounter == NULL)
	{
		return false;
	}
	psNarrow->sCounter = psNarrow->psCounter->sResult;
	psNarrow->sStepped = psNarrow->sLoopCounter.sNext;
	psNarrow->uiOutside = psNarrow->sLoopCounter.uiOutside;
	psNarrow->lliStep = psNarrow->sLoopCounter.lliStep;
	if ((psNarrow->lliStep != 1) && (psNarrow->lliStep != -1))
	{
		return false;
	}

	//Going round while it moves towards the bound: up while c < N or c <= N, down while c > N or c >= N.
	if (!psNarrow->bRoundOnTrue)
	{
		psNarrow->uiOpcode = IRInvertedComparison(psNarrow->uiOpcode);
	}
	if (psNarrow->bBoundFirst)
	{
		psNarrow->uiOpcode = IRSwappedComparison(psNarrow->uiOpcode);
	}
	psNarrow->bUp = (psNarrow->uiOpcode == IRO_SLt) || (psNarrow->uiOpcode == IRO_SLe);
	if (psNarrow->bUp != (psNarrow->lliStep == 1))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The checking: a test of c +/- 1 made a test of c where it can be, and
// c0 and N, with one to spare where it is needed, fitting 16 bits.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::CheckNarrowCounter(size uiLoop, CIRBlock* pcBlock, SIRNarrowCounter* psNarrow)
{
	SIRValueRange	sInitialRange;
	SIRValueRange	sBoundRange;
	SIRReference	sCounterBound;
	SIRInstruction*	psBound;
	bool			bInclusive;
	bool			bStartSpare;

	//A test of c +/- 1 that the phi only otherwise uses is a test of c, so the last step (past N) is never seen:
	//c + 1 <= N is c < N and c + 1 < N + 1 is c < N (down, c - 1 >= N is c > N and c - 1 > N - 1 is c > N).  Leaving
	//through the test, c +/- 1 is N +/- 1 when the loop is only entered with c0 <= N (or >=), so a phi after the loop
	//that takes it on that way out takes N +/- 1 worked out before the loop instead.
	psNarrow->bRewritten = false;
	psNarrow->asExits.Init();
	if (!psNarrow->sCompared.Equals(psNarrow->sCounter) && SteppedExitUses(uiLoop, pcBlock, psNarrow->psCounter, psNarrow->psCompare, psNarrow->sStepped, &psNarrow->asExits))
	{
		sCounterBound = IRNone();
		if ((psNarrow->uiOpcode == IRO_SLe) || (psNarrow->uiOpcode == IRO_SGe))
		{
			sCounterBound = psNarrow->sBound;
		}
		else
		{
			psBound = psNarrow->sBound.IsTemporary() ? mpcContext->mcDefinitions.Instruction(psNarrow->sBound) : NULL;
			if (psBound && psBound->asArguments[1].IsConstant() &&
				(((psBound->uiOpcode == IRO_Add) && (mpcFunction->GetSigned(psBound->asArguments[1]) == psNarrow->lliStep)) ||
				 ((psBound->uiOpcode == IRO_Sub) && (mpcFunction->GetSigned(psBound->asArguments[1]) == -psNarrow->lliStep))))
			{
				sCounterBound = psBound->asArguments[0];
			}
		}
		if (!sCounterBound.IsNone() && ((psNarrow->asExits.NumElements() == 0) || NarrowLoopGuarded(uiLoop, psNarrow->bUp ? IRO_SLe : IRO_SGe, psNarrow->psCounter->asArguments.Get(psNarrow->uiOutside)->sValue, sCounterBound)))
		{
			psNarrow->sBound = sCounterBound;
			psNarrow->sCompared = psNarrow->sCounter;
			psNarrow->uiOpcode = psNarrow->bUp ? IRO_SLt : IRO_SGt;
			psNarrow->bRewritten = true;
		}
	}
	if (!psNarrow->bRewritten)
	{
		psNarrow->asExits.Kill();
		psNarrow->asExits.Init();
	}

	//c0 and N fit 16 bits.  The values seen stay between them, with one to spare for a step past one: past N for <=
	//and >= (< and > stop at N), and past c0 (when it starts past N) in the way it goes, when the stepped value is seen
	//past the test (tested, or used after it) and the loop isn't only entered towards N.
	psNarrow->sInitial = psNarrow->psCounter->asArguments.Get(psNarrow->uiOutside)->sValue;
	if (!mpcContext->mcRanges.SignedRange(psNarrow->sInitial, &sInitialRange, IR_RANGE_AS_DEFINED) || !mpcContext->mcRanges.SignedRange(psNarrow->sBound, &sBoundRange, IR_RANGE_AS_DEFINED))
	{
		psNarrow->asExits.Kill();
		return false;
	}
	bInclusive = (psNarrow->uiOpcode == IRO_SLe) || (psNarrow->uiOpcode == IRO_SGe);
	bStartSpare = (!psNarrow->sCompared.Equals(psNarrow->sCounter) || (mpcContext->mcDefinitions.NumUses(psNarrow->sStepped) > (psNarrow->bRewritten ? 2u + psNarrow->asExits.NumElements() : 1u))) && !NarrowLoopGuarded(uiLoop, psNarrow->uiOpcode, psNarrow->sInitial, psNarrow->sBound);
	if ((sInitialRange.lliMin < -32768) || (sInitialRange.lliMax > 32767) || (sBoundRange.lliMin < -32768) || (sBoundRange.lliMax > 32767) ||
		(psNarrow->bUp && ((bStartSpare && (sInitialRange.lliMax > 32766)) || (bInclusive && (sBoundRange.lliMax > 32766)))) ||
		(!psNarrow->bUp && ((bStartSpare && (sInitialRange.lliMin < -32767)) || (bInclusive && (sBoundRange.lliMin < -32767)))))
	{
		psNarrow->asExits.Kill();
		return false;
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The rewriting: a 16 bit phi counting beside the 32 bit one, the compare
// of the 16 bit values, and the other uses of c and c +/- 1 sign extended.
//
//////////////////////////////////////////////////////////////////////////
void CIRCounterPasses::RewriteNarrowCounter(size uiLoop, CIRBlock* pcBlock, SIRNarrowCounter* psNarrow)
{
	CIRBlock*		pcHead;
	CIRBlock*		pcOutside;
	CIRBlock*		pcInside;
	CIRBlock*		pcStepBlock;
	SIRPhi*			psNarrowPhi;
	SIRReference	sNarrowCounter;
	SIRReference	sNarrowStepped;
	SIRReference	sNarrowInitial;
	SIRReference	sNarrowBound;
	SIRReference	sWideCounter;
	SIRReference	sWideStepped;
	SIRReference	sExitValue;
	SIRType			sWide;
	SIRType			sNarrowType;
	size			uiStep;
	size			uiExit;

	pcHead = mpcContext->mcLoops.GetBlock(uiLoop, 0);
	//The 16 bit counter: c0 and N narrowed outside, c' +/- 1 after the step.
	sWide = IRType(IRTK_I32);
	sNarrowType = IRType(IRTK_I16);
	pcOutside = psNarrow->psCounter->asArguments.Get(psNarrow->uiOutside)->pcBlock;
	sNarrowInitial = psNarrow->sInitial.IsConstant() ? mpcFunction->AddInteger(sNarrowType, mpcFunction->GetSigned(psNarrow->sInitial)) : mpcFunction->Add(pcOutside, IRO_Trunc, sNarrowType, psNarrow->sInitial, IRNone());
	sNarrowBound = psNarrow->sBound.IsConstant() ? mpcFunction->AddInteger(sNarrowType, mpcFunction->GetSigned(psNarrow->sBound)) : mpcFunction->Add(pcOutside, IRO_Trunc, sNarrowType, psNarrow->sBound, IRNone());
	if (psNarrow->asExits.NumElements() > 0)
	{
		//N +/- 1, what c +/- 1 is leaving through the test.
		sExitValue = mpcFunction->Add(pcOutside, IRO_Add, sWide, psNarrow->sBound, mpcFunction->AddInteger(sWide, psNarrow->lliStep));
		for (uiExit = 0; uiExit < psNarrow->asExits.NumElements(); uiExit++)
		{
			psNarrow->asExits.GetPtr(uiExit)->sValue = sExitValue;
		}
	}
	psNarrow->asExits.Kill();
	sNarrowCounter = mpcFunction->AddTemporary(sNarrowType);
	//AddPhi may move the head's phis, psNarrow->psCounter too.
	pcInside = psNarrow->psCounter->asArguments.Get(1 - psNarrow->uiOutside)->pcBlock;
	psNarrowPhi = pcHead->AddPhi(sNarrowType, sNarrowCounter);
	pcStepBlock = mpcContext->mcDefinitions.Block(psNarrow->sStepped);
	for (uiStep = 0; (uiStep < pcStepBlock->masInstructions.NumElements()) && !pcStepBlock->masInstructions.Get(uiStep)->sResult.Equals(psNarrow->sStepped); uiStep++)
	{
	}
	sNarrowStepped = InsertInstruction(pcStepBlock, uiStep + 1, IRO_Add, sNarrowType, sNarrowCounter, mpcFunction->AddInteger(sNarrowType, psNarrow->lliStep));
	pcStepBlock->masInstructions.Get(uiStep + 1)->uiFlags |= IRF_NoSignedWrap;	//Its values were shown to fit 16 bits.
	sWideStepped = InsertInstruction(pcStepBlock, uiStep + 2, IRO_SExt, sWide, sNarrowStepped, IRNone());
	pcHead->AddPhiArgument(psNarrowPhi, pcOutside, sNarrowInitial);
	pcHead->AddPhiArgument(psNarrowPhi, pcInside, sNarrowStepped);
	sWideCounter = InsertInstruction(pcHead, 0, IRO_SExt, sWide, sNarrowCounter, IRNone());

	//The compare is of the 16 bit values.
	FindDefinitions();
	psNarrow->psCompare = mpcContext->mcDefinitions.Instruction(pcBlock->msJump.sArgument);
	psNarrow->psCompare->sType = sNarrowType;
	if (psNarrow->bRewritten)
	{
		//c < N (or c > N) going round, its inverse leaving.
		psNarrow->psCompare->uiOpcode = psNarrow->bRoundOnTrue ? psNarrow->uiOpcode : IRInvertedComparison(psNarrow->uiOpcode);
		psNarrow->psCompare->asArguments[0] = sNarrowCounter;
		psNarrow->psCompare->asArguments[1] = sNarrowBound;
	}
	else
	{
		psNarrow->psCompare->asArguments[psNarrow->bBoundFirst ? 0 : 1] = sNarrowBound;
		psNarrow->psCompare->asArguments[psNarrow->bBoundFirst ? 1 : 0] = psNarrow->sCompared.Equals(psNarrow->sCounter) ? sNarrowCounter : sNarrowStepped;
	}

	//Everything else that used c or c +/- 1 has them sign extended.
	ClearReplacements();
	Replace(psNarrow->sCounter, sWideCounter);
	Replace(psNarrow->sStepped, sWideStepped);
	ApplyReplacements();
	FindDefinitions();
}


//////////////////////////////////////////////////////////////////////////
//
// True if loop uiLoop is only entered when sInitial uiOpcode sBound holds:
// its head, or a block up IR_GUARD_DEPTH immediate dominators from it, is
// reached (but from inside the loop) only from a branch on that compare
// (either way round: b > a is a < b), the way it holds.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::LoopGuarded(size uiLoop, uint16 uiOpcode, SIRReference sInitial, SIRReference sBound)
{
	CIRBlock*			pcBlock;
	CIRBlock*			pcFrom;
	CIRBlock*			pcPredecessor;
	SIREdgeCondition	sGuard;
	size				ui;
	int					iDepth;

	pcBlock = mpcContext->mcLoops.GetBlock(uiLoop, 0);
	for (iDepth = 0; pcBlock && (iDepth < IR_GUARD_DEPTH); iDepth++)
	{
		pcFrom = NULL;
		for (ui = 0; ui < pcBlock->mapcPredecessors.NumElements(); ui++)
		{
			pcPredecessor = pcBlock->mapcPredecessors.GetPtr(ui);
			if (!mpcContext->mcLoops.Contains(uiLoop, pcPredecessor))
			{
				pcFrom = (pcFrom == NULL) ? pcPredecessor : NULL;
				if (pcFrom == NULL)
				{
					break;
				}
			}
		}
		if (pcFrom && EdgeCondition(pcFrom, pcBlock, &sGuard))
		{
			sGuard.Unswap();
			if ((sGuard.uiOpcode == uiOpcode) && sGuard.sLeft.Equals(sInitial) && sGuard.sRight.Equals(sBound))
			{
				return true;
			}
		}
		pcBlock = mpcContext->mcDominators.GetImmediate(pcBlock);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Linear test replacement: a loop with two counters going up by 1
// together, c from a constant c0 and v from v0 (both phis of its head with
// one way in and one way round), that only uses c for its test c + 1 < N
// (ult or slt, N not changed by the loop) tests v + 1 != v0 - c0 + N
// instead, and c goes (RemoveDeadCode).  Each time round c + 1 <= N, as
// the loop is only entered when c0 < N (LoopGuarded) and leaves when
// c + 1 reaches N, so < is !=; and v - c is v0 - c0 throughout.  The new
// bound is moved out of the loop by HoistInvariants.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::ReplaceLoopCounters(void)
{
	size			uiLoop;
	size			uiBlock;
	size			uiPhi;
	size			uiOutside;
	CIRBlock*		pcBlock;
	CIRBlock*		pcHead;
	SIRInstruction*	psCompare;
	SIRPhi*			psCounter;
	SIRPhi*			psOther;
	SIRLoopCounter	sLoopCounter;
	SIRReference	sStepped;
	SIRReference	sBound;
	SIRReference	sOtherStepped;
	SIRReference	sOtherInitial;
	SIRReference	sCounterInitial;
	SIRReference	sDifference;
	SIRReference	sNewBound;
	SIRReference	sTest;
	uint16			uiOpcode;
	bool			bRoundOnTrue;
	bool			bChanged;

	NeedLoops();
	bChanged = false;
	for (uiLoop = 0; uiLoop < mpcContext->mcLoops.NumLoops(); uiLoop++)
	{
		pcHead = mpcContext->mcLoops.GetBlock(uiLoop, 0);
		if (pcHead->mapcPredecessors.NumElements() != 2)
		{
			continue;
		}
		for (uiBlock = 0; uiBlock < mpcContext->mcLoops.NumBlocks(uiLoop); uiBlock++)
		{
			pcBlock = mpcContext->mcLoops.GetBlock(uiLoop, uiBlock);
			if ((pcBlock->msJump.uiKind != IRJ_Branch) || !pcBlock->msJump.sArgument.IsTemporary() || (mpcContext->mcDefinitions.NumUses(pcBlock->msJump.sArgument) != 1))
			{
				continue;
			}
			psCompare = mpcContext->mcDefinitions.Instruction(pcBlock->msJump.sArgument);
			if ((psCompare == NULL) || ((psCompare->uiOpcode != IRO_ULt) && (psCompare->uiOpcode != IRO_SLt)) || (mpcContext->mcDefinitions.Block(psCompare->sResult) != pcBlock))
			{
				continue;
			}
			bRoundOnTrue = mpcContext->mcLoops.Contains(uiLoop, pcBlock->msJump.pcThen) && !mpcContext->mcLoops.Contains(uiLoop, pcBlock->msJump.pcElse);
			if (!bRoundOnTrue)
			{
				continue;
			}
			uiOpcode = psCompare->uiOpcode;
			sStepped = psCompare->asArguments[0];
			sBound = psCompare->asArguments[1];
			if (!sStepped.IsTemporary() || !mpcContext->mcLoops.IsInvariant(uiLoop, sBound, &mpcContext->mcDefinitions) || (mpcContext->mcDefinitions.NumUses(sStepped) != 2))
			{
				continue;
			}

			//c: a phi of the head, c0 a constant from outside and c + 1 from inside; c's only use is c + 1.
			psCounter = NULL;
			for (uiPhi = 0; uiPhi < pcHead->masPhis.NumElements(); uiPhi++)
			{
				psCounter = pcHead->masPhis.Get(uiPhi);
				if (MatchCounter(uiLoop, psCounter, 0, &sLoopCounter) && (sLoopCounter.lliStep == 1) && sLoopCounter.sNext.Equals(sStepped))
				{
					break;
				}
				psCounter = NULL;
			}
			if ((psCounter == NULL) || (mpcContext->mcDefinitions.NumUses(psCounter->sResult) != 1))
			{
				continue;
			}
			uiOutside = sLoopCounter.uiOutside;
			sCounterInitial = sLoopCounter.sInit;
			if (!sCounterInitial.IsConstant() || !LoopGuarded(uiLoop, uiOpcode, sCounterInitial, sBound))
			{
				continue;
			}

			//v: another phi of the head of the same type, v + 1 worked out in this block going round.
			psOther = NULL;
			for (uiPhi = 0; uiPhi < pcHead->masPhis.NumElements(); uiPhi++)
			{
				psOther = pcHead->masPhis.Get(uiPhi);
				if ((psOther != psCounter) && psOther->sType.Equals(psCounter->sType) && (psOther->asArguments.NumElements() == 2) &&
					!mpcContext->mcLoops.Contains(uiLoop, psOther->asArguments.Get(uiOutside)->pcBlock) &&
					(psOther->asArguments.Get(uiOutside)->pcBlock == psCounter->asArguments.Get(uiOutside)->pcBlock))
				{
					sOtherStepped = psOther->asArguments.Get(1 - uiOutside)->sValue;
					if (StepsByOne(sOtherStepped, psOther->sResult) && (mpcContext->mcDefinitions.Block(sOtherStepped) == pcBlock))
					{
						break;
					}
				}
				psOther = NULL;
			}
			if (psOther == NULL)
			{
				continue;
			}
			sOtherInitial = psOther->asArguments.Get(uiOutside)->sValue;

			//v + 1 != v0 + (N - c0).
			sDifference = AddInstruction(pcBlock, IRO_Sub, psCounter->sType, sBound, sCounterInitial, pcBlock->msJump.uiSource);
			sNewBound = AddInstruction(pcBlock, IRO_Add, psCounter->sType, sOtherInitial, sDifference, pcBlock->msJump.uiSource);
			sTest = AddInstruction(pcBlock, IRO_Ne, psCounter->sType, sOtherStepped, sNewBound, pcBlock->msJump.uiSource);
			pcBlock->msJump.sArgument = sTest;
			bChanged = true;
			FindDefinitions();
		}
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds sValue to the web (ReduceMultiplies) if it isn't in it: false if it
// can't be (another type, or too many values).
//
//////////////////////////////////////////////////////////////////////////
static bool IROptimiserAddToWeb(SIRReference* asValues, size* puiValues, SIRReference sValue, SIRType sType, CIRFunction* pcFunction)
{
	size	ui;

	if (!(sValue.IsTemporary() && pcFunction->GetTemporaryType(sValue).Equals(sType)) && !(sValue.IsConstant() && pcFunction->GetConstant(sValue)->sType.Equals(sType)))
	{
		return false;
	}
	for (ui = 0; ui < *puiValues; ui++)
	{
		if (asValues[ui].Equals(sValue))
		{
			return true;
		}
	}
	if (*puiValues == IR_REDUCE_VALUES)
	{
		return false;
	}
	asValues[(*puiValues)++] = sValue;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// In a loop with one way in, a mul of i by a value w the loop doesn't
// change, i one of a web of values the loop works out from each other
// alone (each a phi of values of the web or from before the loop, or a
// value of the web plus a constant c: a counter i0, i + 1 going round, or
// one stepped on some ways round only), becomes a web of its own: v * w
// for each value from before the loop worked out in the preheader, a phi
// for each phi, + w * c for each add.  Integers wrap the same way either
// way, so it is exact (a 16 bit int's y * width, say).  The multiply each
// time round becomes adds.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::ReduceMultiplies(void)
{
	size			uiLoop;
	size			uiBlock;
	size			uiIndex;
	size			uiValues;
	CIRBlock*		pcBlock;
	SIRInstruction*	psMul;
	SIRReference	asValues[IR_REDUCE_VALUES];
	SIRReference	sCounter;
	SIRReference	sFactor;
	SIRReference	sResult;
	SIRType			sType;
	int				iArgument;

	NeedLoops();
	for (uiLoop = 0; uiLoop < mpcContext->mcLoops.NumLoops(); uiLoop++)
	{
		if (mpcContext->mcLoops.GetLoop(uiLoop)->pcEntering == NULL)
		{
			continue;
		}
		for (uiBlock = 0; uiBlock < mpcContext->mcLoops.NumBlocks(uiLoop); uiBlock++)
		{
			pcBlock = mpcContext->mcLoops.GetBlock(uiLoop, uiBlock);
			for (uiIndex = 0; uiIndex < pcBlock->masInstructions.NumElements(); uiIndex++)
			{
				psMul = pcBlock->masInstructions.Get(uiIndex);
				if ((psMul->uiOpcode != IRO_Mul) || !psMul->sResult.IsTemporary() || !psMul->sType.IsInteger())
				{
					continue;
				}
				sType = psMul->sType;
				sResult = psMul->sResult;		//psMul moves when instructions are put in its block.

				//mul i, w (either way round): i in the loop, w not changed by it.
				for (iArgument = 0; iArgument < 2; iArgument++)
				{
					sCounter = psMul->asArguments[iArgument];
					sFactor = psMul->asArguments[1 - iArgument];
					if (sCounter.IsTemporary() && mpcContext->mcDefinitions.Block(sCounter) && mpcContext->mcLoops.Contains(uiLoop, mpcContext->mcDefinitions.Block(sCounter)) &&
						mpcContext->mcLoops.IsInvariant(uiLoop, sFactor, &mpcContext->mcDefinitions))
					{
						break;
					}
				}
				if (iArgument == 2)
				{
					continue;
				}

				if (FindMultiplyWeb(uiLoop, sType, sCounter, asValues, &uiValues))
				{
					RewriteMultiplyWeb(uiLoop, sType, sFactor, sResult, asValues, uiValues, (psMul->uiFlags & IRF_NoSignedWrap) != 0);
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The finding for ReduceMultiplies: the web of i in the loop, its phis and
// adds of a constant, reaching values from before it (in pasValues, i
// first).  False if it reaches something else, or more values than are kept.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::FindMultiplyWeb(size uiLoop, SIRType sType, SIRReference sCounter, SIRReference* pasValues, size* puiValues)
{
	size			ui;
	size			uiValues;
	size			uiArgument;
	CIRBlock*		pcValue;
	SIRInstruction*	psAdd;
	SIRPhi*			psPhi;
	SIRReference	sValue;
	bool			bWeb;

	//The web: phis and adds of a constant in the loop, reaching values from before it.
	pasValues[0] = sCounter;
	uiValues = 1;
	bWeb = true;
	for (ui = 0; bWeb && (ui < uiValues); ui++)
	{
		sValue = pasValues[ui];
		pcValue = sValue.IsTemporary() ? mpcContext->mcDefinitions.Block(sValue) : NULL;
		if ((pcValue == NULL) || !mpcContext->mcLoops.Contains(uiLoop, pcValue))
		{
			//From before the loop: its product is worked out in the preheader.
			continue;
		}
		psPhi = mpcContext->mcDefinitions.Phi(sValue);
		psAdd = mpcContext->mcDefinitions.Instruction(sValue);
		if (psPhi)
		{
			for (uiArgument = 0; bWeb && (uiArgument < psPhi->asArguments.NumElements()); uiArgument++)
			{
				bWeb = IROptimiserAddToWeb(pasValues, &uiValues, psPhi->asArguments.Get(uiArgument)->sValue, sType, mpcFunction);
			}
		}
		else if (psAdd && (psAdd->uiOpcode == IRO_Add) && psAdd->asArguments[1].IsConstant() && psAdd->sType.Equals(sType))
		{
			bWeb = IROptimiserAddToWeb(pasValues, &uiValues, psAdd->asArguments[0], sType, mpcFunction);
		}
		else
		{
			bWeb = false;
		}
	}
	
	*puiValues = uiValues;
	return bWeb;
}


//////////////////////////////////////////////////////////////////////////
//
// The rewriting for ReduceMultiplies: a product p = v * w for each value
// v of the web, worked out before the loop or kept beside v in it, and the
// mul replaced by i's product.  The products' adds are nsw when the mul
// and every add of the web were and each w * c is a constant that fits:
// each product is then exactly v * w, which the mul showed fits where it
// is used (so a pointer stepped beside it, ReduceStrength, is right).
//
//////////////////////////////////////////////////////////////////////////
void CIRCounterPasses::RewriteMultiplyWeb(size uiLoop, SIRType sType, SIRReference sFactor, SIRReference sResult, SIRReference* pasValues, size uiValues, bool bNoSignedWrap)
{
	size			ui;
	size			uj;
	size			uiArgument;
	CIRBlock*		pcPreheader;
	CIRBlock*		pcValue;
	SIRInstruction*	psAdd;
	SIRPhi*			psPhi;
	SIRPhi*			psProductPhi;
	SIRReference	asProducts[IR_REDUCE_VALUES];
	SIRReference	sValue;
	SIRReference	sProduct;
	int32			iIndex;
	int64			lliStep;

	//A product for each value: made first (phis' arguments may come later), then filled in.
	pcPreheader = mpcContext->mcLoops.GetLoop(uiLoop)->pcPreheader;
	if (pcPreheader == NULL)
	{
		pcPreheader = mpcContext->mcLoops.AddPreheader(uiLoop);
		FindDefinitions();
	}
	bNoSignedWrap &= sFactor.IsConstant();
	for (ui = 0; ui < uiValues; ui++)
	{
		pcValue = pasValues[ui].IsTemporary() ? mpcContext->mcDefinitions.Block(pasValues[ui]) : NULL;
		psAdd = ((pcValue != NULL) && mpcContext->mcLoops.Contains(uiLoop, pcValue) && !mpcContext->mcDefinitions.Phi(pasValues[ui])) ? mpcContext->mcDefinitions.Instruction(pasValues[ui]) : NULL;
		if (psAdd)
		{
			lliStep = bNoSignedWrap ? mpcFunction->GetSigned(sFactor) * mpcFunction->GetSigned(psAdd->asArguments[1]) : 0;
			bNoSignedWrap &= (psAdd->uiFlags & IRF_NoSignedWrap) && (lliStep == IRSignExtend(sType, IRTruncate(sType, (uint64)lliStep)));
		}
	}
	for (ui = 0; ui < uiValues; ui++)
	{
		pcValue = pasValues[ui].IsTemporary() ? mpcContext->mcDefinitions.Block(pasValues[ui]) : NULL;
		if ((pcValue == NULL) || !mpcContext->mcLoops.Contains(uiLoop, pcValue))
		{
			asProducts[ui] = mpcFunction->Add(pcPreheader, IRO_Mul, sType, pasValues[ui], sFactor);
		}
		else
		{
			asProducts[ui] = mpcFunction->AddTemporary(sType);
		}
	}
	for (ui = 0; ui < uiValues; ui++)
	{
		pcValue = pasValues[ui].IsTemporary() ? mpcContext->mcDefinitions.Block(pasValues[ui]) : NULL;
		if ((pcValue == NULL) || !mpcContext->mcLoops.Contains(uiLoop, pcValue))
		{
			continue;
		}
		if (mpcContext->mcDefinitions.Phi(pasValues[ui]))
		{
			//The block's phis move when one is added: found again by their results.
			pcValue->AddPhi(sType, asProducts[ui]);
			psProductPhi = pcValue->FindPhi(asProducts[ui]);
			psPhi = pcValue->FindPhi(pasValues[ui]);
			for (uiArgument = 0; uiArgument < psPhi->asArguments.NumElements(); uiArgument++)
			{
				sValue = psPhi->asArguments.Get(uiArgument)->sValue;
				for (uj = 0; !pasValues[uj].Equals(sValue); uj++)
				{
				}
				pcValue->AddPhiArgument(psProductPhi, psPhi->asArguments.Get(uiArgument)->pcBlock, asProducts[uj]);
			}
			FindDefinitions();
		}
		else
		{
			//p + w * c just after v + c.
			psAdd = mpcContext->mcDefinitions.Instruction(pasValues[ui]);
			for (uj = 0; !pasValues[uj].Equals(psAdd->asArguments[0]); uj++)
			{
			}
			sProduct = (mpcFunction->GetSigned(psAdd->asArguments[1]) == 1) ? sFactor :
				mpcFunction->Add(pcPreheader, IRO_Mul, sType, sFactor, psAdd->asArguments[1]);
			iIndex = mpcContext->mcDefinitions.Index(pasValues[ui]);
			InsertInstruction(pcValue, (size)iIndex + 1, IRO_Add, sType, asProducts[ui], asProducts[uj], sProduct, psAdd->uiSource);
			if (bNoSignedWrap)
			{
				pcValue->masInstructions.Get((size)iIndex + 1)->uiFlags |= IRF_NoSignedWrap;
			}
			FindDefinitions();
		}
	}
	ClearReplacements();
	Replace(sResult, asProducts[0]);
	ApplyReplacements();
	FindDefinitions();
}


//////////////////////////////////////////////////////////////////////////
//
// The counter sCounter if sValue is it (bExtended false), or it extended
// (bExtended true) in a way that steps with it: sign extended when
// bSignExtends, zero extended when bZeroExtends; for ReduceStrength.
// IRNone otherwise.  *puiExtend is the extension (IRO_SExt or IRO_ZExt),
// IRO_Copy when there is none.
//
//////////////////////////////////////////////////////////////////////////
SIRReference CIRCounterPasses::ExtendedCounter(SIRReference sValue, SIRReference sCounter, bool bExtended, bool bSignExtends, bool bZeroExtends, uint16* puiExtend)
{
	SIRInstruction*	psExtend;

	*puiExtend = IRO_Copy;
	if (!bExtended)
	{
		return sValue.Equals(sCounter) ? sCounter : IRNone();
	}
	psExtend = sValue.IsTemporary() ? mpcContext->mcDefinitions.Instruction(sValue) : NULL;
	if ((psExtend == NULL) || (((psExtend->uiOpcode != IRO_SExt) || !bSignExtends) && ((psExtend->uiOpcode != IRO_ZExt) || !bZeroExtends)) || !psExtend->sType.Is(IRTK_I32) || !psExtend->asArguments[0].Equals(sCounter))
	{
		return IRNone();
	}
	*puiExtend = psExtend->uiOpcode;
	return sCounter;
}


//////////////////////////////////////////////////////////////////////////
//
// The most sValue can be when pcBlock's branch goes to pcStay (and the
// branch's other way is elsewhere): when the branch is on sValue ult b,
// b - 1 for a constant b and the type's highest - 1 for any other; when it
// is on sValue ule b, a constant b.  *psBound and *puiCompare are b and
// the compare (ult or ule).  False when the branch doesn't hold sValue
// below something.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::UnsignedMaximum(CIRBlock* pcBlock, CIRBlock* pcStay, SIRReference sValue, uint64 ulliMask, uint64* pulliMax, SIRReference* psBound, uint16* puiCompare)
{
	SIREdgeCondition	sCondition;
	uint16				uiCompare;
	SIRReference		sB;
	uint64				ulliBound;

	//As the branch says it of sValue: b ugt sValue is sValue ult b and b uge sValue is sValue ule b.
	if (!EdgeCondition(pcBlock, pcStay, &sCondition) || !sCondition.PutLeft(sValue))
	{
		return false;
	}
	uiCompare = sCondition.uiOpcode;
	sB = sCondition.sRight;

	ulliBound = sB.IsConstant() ? ((uint64)mpcFunction->GetSigned(sB) & ulliMask) : 0;
	if (uiCompare == IRO_ULt)
	{
		if (!sB.IsConstant())
		{
			*pulliMax = ulliMask - 1;
		}
		else if (ulliBound != 0)
		{
			*pulliMax = ulliBound - 1;
		}
		else
		{
			return false;
		}
	}
	else if ((uiCompare == IRO_ULe) && sB.IsConstant())
	{
		*pulliMax = ulliBound;
	}
	else
	{
		return false;
	}
	*psBound = sB;
	*puiCompare = uiCompare;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if counter *psCounter's step (sNext = sPhi + lliStep) is nsw
// (IRF_NoSignedWrap): it doesn't overflow as a signed number, so its sign
// extension steps with it.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::StepNoWrap(SIRLoopCounter* psCounter)
{
	SIRInstruction*	psStep;

	psStep = psCounter->sNext.IsTemporary() ? mpcContext->mcDefinitions.Instruction(psCounter->sNext) : NULL;
	return psStep && ((psStep->uiOpcode == IRO_Add) || (psStep->uiOpcode == IRO_Sub)) && (psStep->uiFlags & IRF_NoSignedWrap);
}


//////////////////////////////////////////////////////////////////////////
//
// True if counter *psCounter of loop uiLoop (MatchCounter's: sInit coming
// in, sNext = sPhi + lliStep going round from pcLatch) never wraps
// while the loop goes round, so its zero extension steps with it.  Either
// the head only goes on into the loop while the counter is at most a maximum
// (UnsignedMaximum), or the latch only goes round while sNext is and the
// loop is only entered when sInit is too (a constant, or LoopGuarded); so
// each value stepped from is at most the maximum, and the maximum +
// lliStep must still fit.
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::CounterUnwrapped(size uiLoop, CIRBlock* pcLatch, SIRLoopCounter* psCounter, uint64 ulliMask)
{
	CIRBlock*		pcHead;
	CIRBlock*		pcInside;
	CIRBlock*		pcOutside;
	SIRReference	sBound;
	uint64			ulliMax;
	uint16			uiCompare;

	if (psCounter->lliStep <= 0)
	{
		return false;
	}

	//The head's test on the counter, going on in when it holds.
	pcHead = mpcContext->mcLoops.GetLoop(uiLoop)->pcHead;
	if (LoopWays(uiLoop, pcHead, &pcInside, &pcOutside) && UnsignedMaximum(pcHead, pcInside, psCounter->sPhi, ulliMask, &ulliMax, &sBound, &uiCompare))
	{
		return ulliMax + (uint64)psCounter->lliStep <= ulliMask;
	}

	//The latch's test on the stepped counter, going round when it holds.
	if ((pcLatch->msJump.uiKind != IRJ_Branch) || mpcContext->mcLoops.Contains(uiLoop, (pcLatch->msJump.pcThen == pcHead) ? pcLatch->msJump.pcElse : pcLatch->msJump.pcThen) ||
		!UnsignedMaximum(pcLatch, pcHead, psCounter->sNext, ulliMask, &ulliMax, &sBound, &uiCompare) || (ulliMax + (uint64)psCounter->lliStep > ulliMask))
	{
		return false;
	}
	if (psCounter->sInit.IsConstant())
	{
		return ((uint64)mpcFunction->GetSigned(psCounter->sInit) & ulliMask) <= ulliMax;
	}
	return LoopGuarded(uiLoop, uiCompare, psCounter->sInit, sBound);
}


//////////////////////////////////////////////////////////////////////////
//
// In a loop with one way in and one block going round to its head, a
// counter i (a phi of init, then i + s, s a constant above 0) that never
// wraps (CounterUnwrapped) divided by a constant c each time round (a udiv
// or urem in a block every way round passes, c not a power of 2 and at
// least s) has its remainder, and its quotient when such a udiv wants it,
// kept as counters of their own (which a divide by c anywhere in the loop
// then takes): init % c and init / c before the loop (once),
// and going round r + s, less c when that reaches it, with the quotient one
// more then.  for (i = 0; i < n; i++) ... i / 251 ... i % 3 divides nothing
// while it goes round.  For a target whose divide is a routine (the
// W65C816: some 300 cycles a divide against a few dozen).
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::ReduceDivisions(void)
{
	SIRConstantDivision	sDivision;
	SIRCounterDivisor	asDivisors[IR_COUNTER_DIVISORS];
	SIRCounterDivisor*	psDivisor;
	SIRLoopCounter		sCounter;
	size				uiLoop;
	size				uiPhi;
	size				uiBlock;
	size				uiInstruction;
	size				uiDivisors;
	size				ui;
	CIRBlock*			pcHead;
	CIRBlock*			pcBlock;
	CIRBlock*			pcEntering;
	CIRBlock*			pcLatch;
	SIRPhi*				psPhi;
	SIRInstruction*		psInstruction;
	SIRType				sType;
	uint64				ulliDivisor;
	uint64				ulliMask;
	int					iPass;
	bool				bChanged;

	NeedLoops();
	ClearReplacements();
	bChanged = false;
	for (uiLoop = 0; uiLoop < mpcContext->mcLoops.NumLoops(); uiLoop++)
	{
		if (!SimpleLoop(uiLoop, &pcHead, &pcEntering, &pcLatch))
		{
			continue;
		}

		for (uiPhi = 0; uiPhi < pcHead->masPhis.NumElements(); uiPhi++)
		{
			//The counter: i = phi [entering, init], [latch, i + s], never wrapping.
			psPhi = pcHead->masPhis.Get(uiPhi);
			sType = psPhi->sType;
			if ((!sType.Is(IRTK_I16) && !sType.Is(IRTK_I32)) || !MatchCounter(uiLoop, psPhi, IR_COUNTER_INSIDE, &sCounter) || (sCounter.lliStep <= 0) ||
				(psPhi->asArguments.Get(sCounter.uiOutside)->pcBlock != pcEntering) || (psPhi->asArguments.Get(1 - sCounter.uiOutside)->pcBlock != pcLatch))
			{
				continue;
			}
			ulliMask = (uint64)IRUnsignedMax(sType.Bits());
			if (!CounterUnwrapped(uiLoop, pcLatch, &sCounter, ulliMask))
			{
				continue;
			}

			//Found first (which divisors, and whether a quotient is wanted), then replaced.
			uiDivisors = 0;
			for (iPass = 0; iPass < 2; iPass++)
			{
				for (uiBlock = 0; uiBlock < mpcContext->mcLoops.NumBlocks(uiLoop); uiBlock++)
				{
					pcBlock = mpcContext->mcLoops.GetBlockInOrder(uiLoop, uiBlock);
					//Kept for a divide every way round passes; then a divide anywhere in the loop takes what is kept.
					if ((iPass == 0) && !mpcContext->mcDominators.Dominates(pcBlock, pcLatch))
					{
						continue;
					}
					for (uiInstruction = 0; uiInstruction < pcBlock->masInstructions.NumElements(); uiInstruction++)
					{
						psInstruction = pcBlock->masInstructions.Get(uiInstruction);
						if (!sDivision.Init(mpcFunction, psInstruction) || sDivision.bSigned || !psInstruction->asArguments[0].Equals(psPhi->sResult) ||
							!psInstruction->sResult.IsTemporary() || !psInstruction->sType.Equals(sType) ||
							!Replacement(psInstruction->sResult).Equals(psInstruction->sResult))
						{
							continue;
						}
						ulliDivisor = (uint64)sDivision.lliDivisor;
						if ((ulliDivisor < 3) || ((ulliDivisor & (ulliDivisor - 1)) == 0) || ((uint64)sCounter.lliStep > ulliDivisor) || (ulliDivisor > (ulliMask >> 1)))
						{
							continue;
						}
						psDivisor = NULL;
						for (ui = 0; ui < uiDivisors; ui++)
						{
							if (asDivisors[ui].ulliDivisor == ulliDivisor)
							{
								psDivisor = &asDivisors[ui];
							}
						}
						if (iPass == 0)
						{
							if (!psDivisor && (uiDivisors < IR_COUNTER_DIVISORS))
							{
								psDivisor = &asDivisors[uiDivisors];
								uiDivisors++;
								psDivisor->ulliDivisor = ulliDivisor;
								psDivisor->sQuotient = IRNone();
								psDivisor->sRemainder = IRNone();
								psDivisor->sWideRemainder = IRNone();
								psDivisor->sCarry = IRNone();
								psDivisor->bDivide = false;
							}
							if (psDivisor && (psInstruction->uiOpcode == IRO_UDiv))
							{
								psDivisor->bDivide = true;
							}
						}
						else if (psDivisor && ((psInstruction->uiOpcode == IRO_URem) || !psDivisor->sQuotient.IsNone()))
						{
							Replace(psInstruction->sResult, (psInstruction->uiOpcode == IRO_UDiv) ? psDivisor->sQuotient : psDivisor->sWideRemainder);
							bChanged = true;
						}
					}
				}
				if ((iPass == 1) || (uiDivisors == 0))
				{
					break;
				}

				//The counters: init % c (and init / c) before the loop, stepped in the latch.
				AddDivisorCounters(uiLoop, pcHead, pcLatch, sType, &sCounter, ulliMask, asDivisors, uiDivisors);

				//AddPhi may have moved the head's phis.
				psPhi = pcHead->masPhis.Get(uiPhi);
				FindDefinitions();
			}
		}
	}
	if (bChanged)
	{
		ApplyReplacements();
	}
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// The rewriting for ReduceDivisions: a counter for each divisor c found of
// the counter i, r = i % c (and q = i / c when a divide wants it) worked
// out before the loop from i's start and stepped in the latch.
//
//////////////////////////////////////////////////////////////////////////
void CIRCounterPasses::AddDivisorCounters(size uiLoop, CIRBlock* pcHead, CIRBlock* pcLatch, SIRType sType, SIRLoopCounter* psCounter, uint64 ulliMask, SIRCounterDivisor* pasDivisors, size uiDivisors)
{
	SIRCounterDivisor*	psDivisor;
	CIRBlock*			pcEntering;
	SIRReference		sValue;
	SIRReference		sStart;
	SIRReference		sStepped;
	SIRReference		sTest;
	SIRReference		sTaken;
	SIRType				sNarrow;
	uint64				ulliDivisor;
	uint64				ulliInit;
	size				ui;

		pcEntering = mpcContext->mcLoops.Preheader(uiLoop);
	for (ui = 0; ui < uiDivisors; ui++)
	{
		psDivisor = &pasDivisors[ui];
		ulliDivisor = psDivisor->ulliDivisor;

		//The remainder is 16 bits wide when twice the divisor fits them.
		sNarrow = (ulliDivisor <= 0x7FFF) ? IRType(IRTK_I16) : sType;
		ulliInit = psCounter->sInit.IsConstant() ? ((uint64)mpcFunction->GetSigned(psCounter->sInit) & ulliMask) : 0;
		if (psCounter->sInit.IsConstant())
		{
			sStart = mpcFunction->AddInteger(sNarrow, (int64)(ulliInit % ulliDivisor));
		}
		else
		{
			sStart = mpcFunction->Add(pcEntering, IRO_URem, sType, psCounter->sInit, mpcFunction->AddInteger(sType, (int64)ulliDivisor));
			if (!sNarrow.Equals(sType))
			{
				sStart = mpcFunction->Add(pcEntering, IRO_Trunc, sNarrow, sStart);
			}
		}
		psDivisor->sRemainder = mpcFunction->AddTemporary(sNarrow);

		//r + s, less c when it reaches c: less c & -(r + s >= c).
		sStepped = mpcFunction->Add(pcLatch, IRO_Add, sNarrow, psDivisor->sRemainder, mpcFunction->AddInteger(sNarrow, psCounter->lliStep));
		sTest = mpcFunction->Add(pcLatch, IRO_UGe, sNarrow, sStepped, mpcFunction->AddInteger(sNarrow, (int64)ulliDivisor));
		sTaken = InsertDivisorMask(pcLatch, pcLatch->masInstructions.NumElements(), sNarrow, sTest, mpcFunction->AddInteger(sNarrow, (int64)ulliDivisor));
		sStepped = mpcFunction->Add(pcLatch, IRO_Sub, sNarrow, sStepped, sTaken);
		AddCounterPhi(pcHead, sNarrow, psDivisor->sRemainder, pcEntering, sStart, pcLatch, sStepped);
		psDivisor->sWideRemainder = sNarrow.Equals(sType) ? psDivisor->sRemainder : InsertInstruction(pcHead, 0, IRO_ZExt, sType, psDivisor->sRemainder, IRNone());

		if (psDivisor->bDivide)
		{
			if (psCounter->sInit.IsConstant())
			{
				sStart = mpcFunction->AddInteger(sType, (int64)(ulliInit / ulliDivisor));
			}
			else
			{
				sStart = mpcFunction->Add(pcEntering, IRO_UDiv, sType, psCounter->sInit, mpcFunction->AddInteger(sType, (int64)ulliDivisor));
			}
			psDivisor->sQuotient = mpcFunction->AddTemporary(sType);
			sValue = mpcFunction->Add(pcLatch, IRO_ZExt, sType, sTest);
			sStepped = mpcFunction->Add(pcLatch, IRO_Add, sType, psDivisor->sQuotient, sValue);
			AddCounterPhi(pcHead, sType, psDivisor->sQuotient, pcEntering, sStart, pcLatch, sStepped);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Strength reduction: in a loop with one block going round to its head and
// a counter i (a phi of init, then i + c or i - c), an address p + i (when
// the target's loads and stores don't add it for nothing),
// p + (i << s) or p + i * k with p not changed by the loop becomes a
// pointer of its own: p + init * k before the loop, stepped by c * k going
// round.  The shift or multiply and the add each time round become one
// add.  A counter narrower than 32 bits is the target's int (mpcContext->msLibraryInt,
// the W65C816's 16 bits) extended in the index.  Sign extended, it steps
// with its extension when its step is nsw (StepNoWrap: a signed int's, whose
// overflow is undefined; the IR's add wraps, and an unsigned counter may be
// sign extended as a short).  Zero extended, when the loop's tests keep it
// from wrapping (CounterUnwrapped).
//
//////////////////////////////////////////////////////////////////////////
bool CIRCounterPasses::ReduceStrength(void)
{
	size					uiLoop;
	size					uiPhi;
	size					uiBlock;
	size					uiInstruction;
	CIRBlock*				pcHead;
	CIRBlock*				pcBlock;
	CIRBlock*				pcEntering;
	CIRBlock*				pcLatch;
	SIRPhi*					psPhi;
	SIRLoopCounter			sLoopCounter;
	SIRInstruction*			psScaled;
	SIRInstruction*			psAddress;
	SIRReference			sCounter;
	SIRReference			sBase;
	SIRReference			sAddress;
	SIRReference			sStart;
	SIRReference			sPointer;
	SIRReference			sStepped;
	SIRReference			sIndex;
	SIRType					sType;
	int64					lliScale;
	uint64					ulliMask;
	uint16					uiExtend;
	bool					bChanged;
	bool					bExtended;
	bool					bSignExtends;
	bool					bZeroExtends;

	NeedLoops();
	ClearReplacements();
	bChanged = false;
	for (uiLoop = 0; uiLoop < mpcContext->mcLoops.NumLoops(); uiLoop++)
	{
		if (!SimpleLoop(uiLoop, &pcHead, &pcEntering, &pcLatch))
		{
			continue;
		}

		for (uiPhi = 0; uiPhi < pcHead->masPhis.NumElements(); uiPhi++)
		{
			//The counter: i = phi [entering, init], [latch, i + c].
			psPhi = pcHead->masPhis.Get(uiPhi);
			sCounter = psPhi->sResult;
			bExtended = !psPhi->sType.Is(IRTK_I32);
			if ((bExtended && !psPhi->sType.Equals(mpcContext->msLibraryInt)) || !MatchCounter(uiLoop, psPhi, IR_COUNTER_SUB | IR_COUNTER_INSIDE, &sLoopCounter))
			{
				continue;
			}
			sType = IRType(IRTK_I32);
			ulliMask = bExtended ? (uint64)IRUnsignedMax(psPhi->sType.Bits()) : 0;
			bSignExtends = bExtended && StepNoWrap(&sLoopCounter);
			bZeroExtends = bExtended && CounterUnwrapped(uiLoop, pcLatch, &sLoopCounter, ulliMask);

			//Addresses p + (i << s) or p + i * k in the loop (i sign or zero extended when narrower).
			for (uiBlock = 0; uiBlock < mpcContext->mcLoops.NumBlocks(uiLoop); uiBlock++)
			{
				pcBlock = mpcContext->mcLoops.GetBlockInOrder(uiLoop, uiBlock);
				for (uiInstruction = 0; uiInstruction < pcBlock->masInstructions.NumElements(); uiInstruction++)
				{
					psAddress = pcBlock->masInstructions.Get(uiInstruction);
					if ((psAddress->uiOpcode != IRO_PtrAdd) || !psAddress->asArguments[1].IsTemporary() || !Replacement(psAddress->sResult).Equals(psAddress->sResult) || !mpcContext->mcLoops.IsInvariant(uiLoop, psAddress->asArguments[0], &mpcContext->mcDefinitions))
					{
						continue;
					}
					psScaled = mpcContext->mcDefinitions.Instruction(psAddress->asArguments[1]);
					sIndex = ExtendedCounter(psAddress->asArguments[1], sCounter, bExtended, bSignExtends, bZeroExtends, &uiExtend);
					if (sIndex.Equals(sCounter))
					{
						//p + i, unless loads and stores add it for nothing.
						if (mpcContext->mbIndexedAddresses)
						{
							continue;
						}
						lliScale = 1;
					}
					else if ((psScaled == NULL) || (psScaled->uiOpcode == IRO_SExt) || (psScaled->uiOpcode == IRO_ZExt) || !ExtendedCounter(psScaled->asArguments[0], sCounter, bExtended, bSignExtends, bZeroExtends, &uiExtend).Equals(sCounter) || !psScaled->asArguments[1].IsConstant())
					{
						continue;
					}
					else if ((psScaled->uiOpcode == IRO_Shl) && (mpcFunction->GetSigned(psScaled->asArguments[1]) >= 0) && (mpcFunction->GetSigned(psScaled->asArguments[1]) < 16))
					{
						lliScale = (int64)1 << mpcFunction->GetSigned(psScaled->asArguments[1]);
					}
					else if (psScaled->uiOpcode == IRO_Mul)
					{
						lliScale = mpcFunction->GetSigned(psScaled->asArguments[1]);
					}
					else
					{
						continue;
					}

					pcEntering = mpcContext->mcLoops.Preheader(uiLoop);

					//p + init * k before the loop; the pointer steps by c * k going round.  (Adding to the latch may
					//move this block's instructions.)
					sBase = psAddress->asArguments[0];
					sAddress = psAddress->sResult;
					if (sLoopCounter.sInit.IsConstant())
					{
						sStart = mpcFunction->AddInteger(sType, ((uiExtend == IRO_ZExt) ? (int64)((uint64)mpcFunction->GetSigned(sLoopCounter.sInit) & ulliMask) : mpcFunction->GetSigned(sLoopCounter.sInit)) * lliScale);
					}
					else
					{
						sStart = bExtended ? mpcFunction->Add(pcEntering, uiExtend, sType, sLoopCounter.sInit) : sLoopCounter.sInit;
						sStart = (lliScale == 1) ? sStart : mpcFunction->Add(pcEntering, IRO_Mul, sType, sStart, mpcFunction->AddInteger(sType, lliScale));
					}
					if (!sStart.IsConstant() || (mpcFunction->GetSigned(sStart) != 0))
					{
						sStart = mpcFunction->Add(pcEntering, IRO_PtrAdd, IRType(IRTK_Pointer), sBase, sStart);
					}
					else
					{
						sStart = sBase;
					}
					sPointer = mpcFunction->AddTemporary(IRType(IRTK_Pointer));
					sStepped = mpcFunction->Add(pcLatch, IRO_PtrAdd, IRType(IRTK_Pointer), sPointer, mpcFunction->AddInteger(sType, sLoopCounter.lliStep * lliScale));
					AddCounterPhi(pcHead, IRType(IRTK_Pointer), sPointer, pcEntering, sStart, pcLatch, sStepped);
					Replace(sAddress, sPointer);
					bChanged = true;

					//AddPhi may have moved the head's phis.
					//noinspection DeadStore: kept pointing at its phi, not at freed memory, for a read added to this loop later.
					psPhi = pcHead->masPhis.Get(uiPhi);
					FindDefinitions();
				}
			}
		}
	}
	if (bChanged)
	{
		ApplyReplacements();
	}
	return bChanged;
}
