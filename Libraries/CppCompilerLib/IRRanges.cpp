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
#include "IRMost.h"
#include "IROptimiserInternal.h"


//How big a value can be: the questions the optimiser's passes ask (CIRRanges).


//UpperBound's operands, for the rules of the largest a value can be: each is as large as UpperBound says of it,
//looking one definition fewer back.
class CIRBoundOperands : public CIRMostRules
{
public:
	CIRRanges*		mpcRanges;
	CIRDefinitions*	mpcDefinitions;
	int				miDepth;

protected:
	uint64			Most(SIRReference sValue) override;
	SIRInstruction*	Definition(SIRReference sValue) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CIRBoundOperands::Most(SIRReference sValue)
{
	return mpcRanges->UpperBound(sValue, miDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIRInstruction* CIRBoundOperands::Definition(SIRReference sValue)
{
	return sValue.IsTemporary() ? mpcDefinitions->Instruction(sValue) : NULL;
}


//SignedRange's operands, for the rules of the signed range: each is as RangeAt says it with the branches to the
//instruction's block (when uiNarrowBy asks), looking one definition fewer back.
class CIRRangeOperands : public CIRMostRules
{
public:
	CIRRanges*		mpcRanges;
	CIRDefinitions*	mpcDefinitions;
	int				miDepth;
	uint8			muiNarrowBy;

protected:
	uint64			Most(SIRReference sValue) override;
	SIRInstruction*	Definition(SIRReference sValue) override;
	bool			OperandRange(SIRReference sOperand, CIRBlock* pcBlock, SIRValueRange* psRange) override;
	bool			NotLessAt(CIRBlock* pcBlock, SIRReference sLeft, SIRReference sRight) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CIRRangeOperands::Most(SIRReference sValue)
{
	return mpcRanges->UpperBound(sValue, miDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIRInstruction* CIRRangeOperands::Definition(SIRReference sValue)
{
	return sValue.IsTemporary() ? mpcDefinitions->Instruction(sValue) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIRRangeOperands::OperandRange(SIRReference sOperand, CIRBlock* pcBlock, SIRValueRange* psRange)
{
	return mpcRanges->RangeAt(pcBlock, sOperand, psRange, muiNarrowBy, miDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIRRangeOperands::NotLessAt(CIRBlock* pcBlock, SIRReference sLeft, SIRReference sRight)
{
	return (muiNarrowBy & IR_RANGE_BRANCHES) && mpcRanges->DominatingNotLess(pcBlock, sLeft, sRight, muiNarrowBy);
}


//////////////////////////////////////////////////////////////////////////
//
// The most sValue can be as an unsigned integer of its type: a constant;
// what its instruction works out from the most its operands can be, when
// its type holds that (the rules are CIRMostRules', the back end's too:
// an and, an add that can't wrap, a multiply, a shift, x / c ...), up to
// iDepth definitions back; the most of a phi's arguments, each as the
// branch to the phi bounds it.  Else all ones of its type.
// mpcContext->mcDefinitions must be found.
//
//////////////////////////////////////////////////////////////////////////
uint64 CIRRanges::UpperBound(SIRReference sValue, int iDepth)
{
	CIRBoundOperands	cOperands;
	SIRInstruction*	psInstruction;
	SIRPhi*			psPhi;
	SIRPhiArgument*	psArgument;
	CIRBlock*		pcBlock;
	SIRType			sType;
	uint64			ulliMost;
	uint64			ulliFirst;
	uint64			ulliSecond;
	size			ui;

	sType = mpcFunction->TypeOf(sValue);
	if (!sType.IsInteger())
	{
		return (uint64)-1;
	}
	ulliMost = IRTruncate(sType, (uint64)-1);
	if (sValue.IsConstant())
	{
		return IRTruncate(sType, mpcFunction->GetConstant(sValue)->ulliBits);
	}
	if (!sValue.IsTemporary() || (iDepth == 0))
	{
		return ulliMost;
	}

	cOperands.mpcRanges = this;
	cOperands.mpcDefinitions = &mpcContext->mcDefinitions;
	cOperands.miDepth = iDepth - 1;
	psInstruction = mpcContext->mcDefinitions.Instruction(sValue);
	if (psInstruction)
	{
		//What the instruction works out, which its type holds or cuts short.
		ulliFirst = cOperands.InstructionMost(mpcFunction, psInstruction, NULL);
		return (ulliFirst < ulliMost) ? ulliFirst : ulliMost;
	}

	psPhi = mpcContext->mcDefinitions.Phi(sValue);
	if (psPhi)
	{
		pcBlock = mpcContext->mcDefinitions.Block(sValue);
		ulliFirst = 0;
		for (ui = 0; ui < psPhi->asArguments.NumElements(); ui++)
		{
			psArgument = psPhi->asArguments.Get(ui);
			ulliSecond = cOperands.EdgeMost(psArgument->sValue, psArgument->pcBlock, pcBlock, UpperBound(psArgument->sValue, iDepth - 1));
			if (ulliSecond > ulliFirst)
			{
				ulliFirst = ulliSecond;
			}
		}
		return (ulliFirst < ulliMost) ? ulliFirst : ulliMost;
	}
	return ulliMost;
}


//////////////////////////////////////////////////////////////////////////
//
// The instruction pcFrom's branch to pcTo is on, when it reads sValue, and
// what it says of sValue that way: *puiOpcode the compare with sValue on
// the left (n > v is v < n; inverted on the way the branch takes when it is
// false) and *psOther the other operand.  NULL when pcFrom doesn't branch
// two ways to pcTo on an integer comparison reading sValue (a branch on
// anything else, such as xor i1 %x, 1, says nothing this way).
//
//////////////////////////////////////////////////////////////////////////
SIRInstruction* CIRRanges::EdgeComparison(CIRBlock* pcFrom, CIRBlock* pcTo, SIRReference sValue, uint16* puiOpcode, SIRReference* psOther)
{
	SIREdgeCondition	sCondition;

	if (!sCondition.Init(&pcFrom->msJump, pcTo, mpcContext->mcDefinitions.Instruction(pcFrom->msJump.sArgument)) || !sCondition.PutLeft(sValue))
	{
		return NULL;
	}
	*puiOpcode = sCondition.uiOpcode;
	*psOther = sCondition.sRight;
	return sCondition.psCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// The signed range of sValue as an integer of its type: a constant's; what
// its instruction works out from its operands' (CIRMostRules::
// InstructionRange: a sext, x + c and x - c, divides and remainders by a
// constant, x + y, x - y, x * c and shifts; their operands narrowed by
// the branches to the instruction's block with IR_RANGE_BRANCHES in
// uiNarrowBy, RangeAt), up to iDepth definitions back; a phi's of all its
// values, each narrowed by the branches to the phi on its way; else from 0
// to UpperBound when that is below the type's sign bit (a zext, an and).
// False if nothing narrower than the type is known.
// mpcContext->mcDefinitions must be found.
//
//////////////////////////////////////////////////////////////////////////
bool CIRRanges::SignedRange(SIRReference sValue, SIRValueRange* psRange, uint8 uiNarrowBy, int iDepth)
{
	CIRRangeOperands	cOperands;
	SIRInstruction*		psInstruction;
	SIRType				sType;
	SIRType				sNarrow;
	int					iBits;
	uint64				ulliBound;
	SIRValueRange		sArgument;
	SIRPhi*				psPhi;
	EIRRangeRule		eRule;
	bool				bKnown;
	size				ui;

	sType = mpcFunction->TypeOf(sValue);
	if (!sType.IsInteger() || (sType.IntegerBits() > 32))
	{
		return false;
	}
	iBits = sType.IntegerBits();
	bKnown = false;
	psInstruction = NULL;
	psPhi = NULL;
	if (sValue.IsConstant())
	{
		psRange->lliMin = IRSignExtend(sType, mpcFunction->GetConstant(sValue)->ulliBits);
		psRange->lliMax = psRange->lliMin;
		bKnown = true;
	}
	else
	{
		psInstruction = sValue.IsTemporary() ? mpcContext->mcDefinitions.Instruction(sValue) : NULL;
		psPhi = sValue.IsTemporary() ? mpcContext->mcDefinitions.Phi(sValue) : NULL;
		eRule = IRRR_Unknown;
		if (psInstruction && (iDepth > 0))
		{
			cOperands.mpcRanges = this;
			cOperands.mpcDefinitions = &mpcContext->mcDefinitions;
			cOperands.miDepth = iDepth - 1;
			cOperands.muiNarrowBy = uiNarrowBy;
			eRule = cOperands.InstructionRange(mpcFunction, psInstruction, mpcContext->mcDefinitions.Block(sValue), psRange);
		}
		if (eRule != IRRR_Unknown)
		{
			bKnown = eRule == IRRR_Known;
		}
		else if (psPhi && (iDepth > 0))
		{
			//A phi: the range of all its values (each narrowed by the branches on its way).
			bKnown = psPhi->asArguments.NumElements() > 0;
			for (ui = 0; bKnown && (ui < psPhi->asArguments.NumElements()); ui++)
			{
				bKnown = RangeAt(psPhi->asArguments.Get(ui)->pcBlock, psPhi->asArguments.Get(ui)->sValue, &sArgument, uiNarrowBy, iDepth - 1, mpcContext->mcDefinitions.Block(sValue));
				psRange->lliMin = ((ui == 0) || (sArgument.lliMin < psRange->lliMin)) ? sArgument.lliMin : psRange->lliMin;
				psRange->lliMax = ((ui == 0) || (sArgument.lliMax > psRange->lliMax)) ? sArgument.lliMax : psRange->lliMax;
			}
		}
		else
		{
			sNarrow = (psInstruction && (psInstruction->uiOpcode == IRO_SExt)) ? mpcFunction->TypeOf(psInstruction->asArguments[0]) : sType;
			if (sNarrow.IsInteger() && (sNarrow.IntegerBits() < iBits))
			{
				//A sext with no depth left: the narrower type's range.
				psRange->lliMin = IRSignedMin(sNarrow.IntegerBits());
				psRange->lliMax = IRSignedMax(sNarrow.IntegerBits());
				bKnown = true;
			}
			else
			{
				ulliBound = UpperBound(sValue, IR_BOUND_DEPTH);
				if (ulliBound <= (uint64)IRSignedMax(iBits))
				{
					psRange->lliMin = 0;
					psRange->lliMax = (int64)ulliBound;
					bKnown = true;
				}
			}
		}
	}

	return bKnown;
}


//////////////////////////////////////////////////////////////////////////
//
// The signed range of sValue where pcBlock runs (on its way to pcTo when
// pcTo isn't NULL): SignedRange's, or the type's when that isn't known,
// narrowed by the branches there (BranchRange, DominatingRange) when
// uiNarrowBy has IR_RANGE_BRANCHES.  False if nothing narrower than the type is known.
//
//////////////////////////////////////////////////////////////////////////
bool CIRRanges::RangeAt(CIRBlock* pcBlock, SIRReference sValue, SIRValueRange* psRange, uint8 uiNarrowBy, int iDepth, CIRBlock* pcTo)
{
	SIRType	sType;
	int64	lliLeast;
	int64	lliMost;
	bool	bKnown;

	bKnown = SignedRange(sValue, psRange, uiNarrowBy, iDepth);
	if (!(uiNarrowBy & IR_RANGE_BRANCHES) || !pcBlock)
	{
		return bKnown;
	}
	sType = mpcFunction->TypeOf(sValue);
	if (!sType.IsInteger() || (sType.IntegerBits() > 32))
	{
		return bKnown;
	}
	lliLeast = IRSignedMin(sType.IntegerBits());
	lliMost = IRSignedMax(sType.IntegerBits());
	if (!bKnown)
	{
		psRange->lliMin = lliLeast;
		psRange->lliMax = lliMost;
	}
	if (pcTo)
	{
		BranchRange(pcBlock, pcTo, sValue, psRange);
	}
	DominatingRange(pcBlock, sValue, psRange, uiNarrowBy);
	if (psRange->lliMin > psRange->lliMax)
	{
		//No value gets here (the branches contradict): any range will do.
		psRange->lliMax = psRange->lliMin;
	}
	return bKnown || (psRange->lliMin > lliLeast) || (psRange->lliMax < lliMost);
}


//////////////////////////////////////////////////////////////////////////
//
// The block above pcTo on the way every run takes to it: its one
// predecessor (*pbBranch true: that block's branch to pcTo holds in pcTo and
// everything pcTo dominates), or with IR_RANGE_DOMINATORS in uiNarrowBy and
// several predecessors (an if and else joined, a loop's head) its immediate
// dominator (*pbBranch false: nothing is known of how it got from there).
// NULL when there is none.
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRRanges::RangeStep(CIRBlock* pcTo, uint8 uiNarrowBy, bool* pbBranch)
{
	*pbBranch = pcTo->mapcPredecessors.NumElements() == 1;
	if (*pbBranch)
	{
		return pcTo->mapcPredecessors.GetPtr(0);
	}
	if (!(uiNarrowBy & IR_RANGE_DOMINATORS) || (pcTo->mapcPredecessors.NumElements() == 0))
	{
		return NULL;
	}
	return mpcContext->mcDominators.GetImmediate(pcTo);
}


//////////////////////////////////////////////////////////////////////////
//
// Narrows the signed range [psRange->lliMin, psRange->lliMax] of sValue in pcBlock by the
// branches pcBlock is reached through: while a block has one predecessor,
// that predecessor's branch on a compare of sValue with a constant holds
// (the way to the block), up to IR_RANGE_DEPTH blocks up (RangeStep: with
// IR_RANGE_DOMINATORS on up past blocks with several).
//
//////////////////////////////////////////////////////////////////////////
void CIRRanges::DominatingRange(CIRBlock* pcBlock, SIRReference sValue, SIRValueRange* psRange, uint8 uiNarrowBy)
{
	CIRBlock*		pcTo;
	CIRBlock*		pcFrom;
	int				iDepth;
	bool			bBranch;

	pcTo = pcBlock;
	for (iDepth = 0; iDepth < IR_RANGE_DEPTH; iDepth++)
	{
		pcFrom = RangeStep(pcTo, uiNarrowBy, &bBranch);
		if (!pcFrom)
		{
			break;
		}
		if (bBranch)
		{
			BranchRange(pcFrom, pcTo, sValue, psRange);
		}
		pcTo = pcFrom;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Narrows the signed range [psRange->lliMin, psRange->lliMax] of sValue by pcFrom's
// branch to pcTo, when it is on a compare of sValue with a constant
// (EdgeComparison), or below (or not above) a value that is never more than
// a bound positive as signed (UpperBound: a zext, an and; index <= last
// with last a byte): then sValue is no more than the bound either.
//
//////////////////////////////////////////////////////////////////////////
void CIRRanges::BranchRange(CIRBlock* pcFrom, CIRBlock* pcTo, SIRReference sValue, SIRValueRange* psRange)
{
	SIRReference	sConstant;
	SIRType			sType;
	uint16			uiOpcode;
	int64			lliConstant;
	uint64			ulliBound;

	if (!EdgeComparison(pcFrom, pcTo, sValue, &uiOpcode, &sConstant))
	{
		return;
	}
	if (!sConstant.IsConstant())
	{
		sType = mpcFunction->TypeOf(sValue);
		if (!sType.IsInteger() || (sType.IntegerBits() > 32) || ((uiOpcode != IRO_ULt) && (uiOpcode != IRO_ULe) && (uiOpcode != IRO_SLt) && (uiOpcode != IRO_SLe)))
		{
			return;
		}
		ulliBound = UpperBound(sConstant, IR_BOUND_DEPTH);
		if (ulliBound > (uint64)IRSignedMax(sType.IntegerBits()))
		{
			return;
		}
		//Below it: one less than the most it can be (it is at least 1 then).
		lliConstant = (int64)ulliBound - ((((uiOpcode == IRO_ULt) || (uiOpcode == IRO_SLt)) && (ulliBound > 0)) ? 1 : 0);
		if ((uiOpcode == IRO_ULt) || (uiOpcode == IRO_ULe))
		{
			psRange->lliMin = (psRange->lliMin < 0) ? 0 : psRange->lliMin;
		}
		psRange->lliMax = (lliConstant < psRange->lliMax) ? lliConstant : psRange->lliMax;
		return;
	}
	lliConstant = mpcFunction->GetSigned(sConstant);
	switch (uiOpcode)
	{
	case IRO_SLt:	psRange->lliMax = (lliConstant - 1 < psRange->lliMax) ? lliConstant - 1 : psRange->lliMax;	break;
	case IRO_SLe:	psRange->lliMax = (lliConstant < psRange->lliMax) ? lliConstant : psRange->lliMax;			break;
	case IRO_SGt:	psRange->lliMin = (lliConstant + 1 > psRange->lliMin) ? lliConstant + 1 : psRange->lliMin;	break;
	case IRO_SGe:	psRange->lliMin = (lliConstant > psRange->lliMin) ? lliConstant : psRange->lliMin;			break;
	case IRO_ULt:
	case IRO_ULe:
		//Below a constant that is positive as signed: 0 up to it.
		if (lliConstant > 0)
		{
			psRange->lliMin = (psRange->lliMin < 0) ? 0 : psRange->lliMin;
			lliConstant -= (uiOpcode == IRO_ULt) ? 1 : 0;
			psRange->lliMax = (lliConstant < psRange->lliMax) ? lliConstant : psRange->lliMax;
		}
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a branch pcBlock is reached through (as DominatingRange finds
// them) says sLeft >= sRight or sLeft > sRight, signed or
// unsigned.
//
//////////////////////////////////////////////////////////////////////////
bool CIRRanges::DominatingNotLess(CIRBlock* pcBlock, SIRReference sLeft, SIRReference sRight, uint8 uiNarrowBy)
{
	CIRBlock*		pcTo;
	CIRBlock*		pcFrom;
	SIRReference	sOther;
	uint16			uiOpcode;
	int				iDepth;
	bool			bBranch;

	if (!pcBlock || !sLeft.IsTemporary())
	{
		return false;
	}
	pcTo = pcBlock;
	for (iDepth = 0; iDepth < IR_RANGE_DEPTH; iDepth++)
	{
		pcFrom = RangeStep(pcTo, uiNarrowBy, &bBranch);
		if (!pcFrom)
		{
			break;
		}
		if (bBranch && EdgeComparison(pcFrom, pcTo, sLeft, &uiOpcode, &sOther) && sOther.Equals(sRight) &&
			((uiOpcode == IRO_UGe) || (uiOpcode == IRO_UGt) || (uiOpcode == IRO_SGe) || (uiOpcode == IRO_SGt)))
		{
			return true;
		}
		pcTo = pcFrom;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the branches pcBlock is reached through keep the integer sValue 0
// or more (DominatingRange).
//
//////////////////////////////////////////////////////////////////////////
bool CIRRanges::NotNegative(CIRBlock* pcBlock, SIRReference sValue)
{
	int		iBits;
	SIRValueRange	sRange;

	iBits = mpcFunction->TypeOf(sValue).IntegerBits();
	if ((iBits < 2) || (iBits > 32) || sValue.IsConstant())
	{
		return false;
	}
	sRange.lliMin = IRSignedMin(iBits);
	sRange.lliMax = IRSignedMax(iBits);
	DominatingRange(pcBlock, sValue, &sRange, IR_RANGE_AS_DEFINED);
	return sRange.lliMin >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFrom's branch to pcTo is taken only when sValue isn't null
// (a brif on sValue != 0 to its then, or on sValue == 0 to its else).
//
//////////////////////////////////////////////////////////////////////////
bool CIRRanges::BranchNonNull(CIRBlock* pcFrom, CIRBlock* pcTo, SIRReference sValue)
{
	SIRReference	sOther;
	uint16			uiOpcode;

	//Only an eq or ne is ne that way (IRInvertedComparison makes ne only of eq).
	return EdgeComparison(pcFrom, pcTo, sValue, &uiOpcode, &sOther) && (uiOpcode == IRO_Ne) && sOther.IsConstant() && (mpcFunction->GetConstant(sOther)->ulliBits == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the pointer sValue is never null where pcBlock runs: a global's
// address, a slot, a constant other than 0; tested not null on the way to
// pcBlock (while blocks have one predecessor); a pointer added to one that
// isn't null (C++'s pointer arithmetic stays in an object); a phi whose
// every value isn't null on its way in.  mpcContext->mcDefinitions and the
// predecessors must be found.
//
//////////////////////////////////////////////////////////////////////////
bool CIRRanges::NonNullAt(CIRBlock* pcBlock, SIRReference sValue, int iDepth)
{
	SIRInstruction*	psInstruction;
	SIRPhi*			psPhi;
	SIRPhiArgument*	psArgument;
	CIRBlock*		pcTo;
	CIRBlock*		pcDefinition;
	size			ui;
	int				i;

	if (sValue.IsSymbol())
	{
		return true;
	}
	if (sValue.IsConstant())
	{
		return mpcFunction->GetConstant(sValue)->ulliBits != 0;
	}
	if (!sValue.IsTemporary() || (iDepth <= 0))
	{
		return false;
	}
	pcTo = pcBlock;
	for (i = 0; pcTo && (i < IR_RANGE_DEPTH) && (pcTo->mapcPredecessors.NumElements() == 1); i++)
	{
		if (BranchNonNull(pcTo->mapcPredecessors.GetPtr(0), pcTo, sValue))
		{
			return true;
		}
		pcTo = pcTo->mapcPredecessors.GetPtr(0);
	}

	pcDefinition = mpcContext->mcDefinitions.Block(sValue);
	psInstruction = mpcContext->mcDefinitions.Instruction(sValue);
	if (psInstruction)
	{
		if (psInstruction->uiOpcode == IRO_Slot)
		{
			return true;
		}
		if ((psInstruction->uiOpcode == IRO_PtrAdd) || (psInstruction->uiOpcode == IRO_Copy))
		{
			return NonNullAt(pcDefinition, psInstruction->asArguments[0], iDepth - 1);
		}
		return false;
	}
	psPhi = mpcContext->mcDefinitions.Phi(sValue);
	if (!psPhi || (psPhi->asArguments.NumElements() == 0))
	{
		return false;
	}
	for (ui = 0; ui < psPhi->asArguments.NumElements(); ui++)
	{
		psArgument = psPhi->asArguments.Get(ui);
		if (!BranchNonNull(psArgument->pcBlock, pcDefinition, psArgument->sValue) && !NonNullAt(psArgument->pcBlock, psArgument->sValue, iDepth - 1))
		{
			return false;
		}
	}
	return true;
}
