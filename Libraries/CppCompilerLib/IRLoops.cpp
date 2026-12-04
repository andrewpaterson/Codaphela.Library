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
#include "IRLoops.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::Init(void)
{
	mpcFunction = NULL;
	mpcDominators = NULL;
	masLoops.Init();
	mapcBlocks.Init();
	mapcOrdered.Init();
	mapcLatches.Init();
	maiInnermost.Init();
	mapcStack.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::Kill(void)
{
	mapcStack.Kill();
	maiInnermost.Kill();
	mapcLatches.Kill();
	mapcOrdered.Kill();
	mapcBlocks.Kill();
	masLoops.Kill();
	mpcDominators = NULL;
	mpcFunction = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The heads are taken in reverse post order, so a loop is found before
// the loops inside it (its head dominates theirs): a block's innermost loop
// is the last found with it in.
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::Compute(CIRFunction* pcFunction, CIRDominators* pcDominators)
{
	size	ui;

	mpcFunction = pcFunction;
	mpcDominators = pcDominators;
	masLoops.FakeSetUsedElements(0);
	mapcBlocks.FakeSetUsedElements(0);
	mapcLatches.FakeSetUsedElements(0);
	maiInnermost.FakeSetUsedElements(0);
	maiInnermost.GrowToAtLeastNumElements(pcFunction->NumBlocks(), true, 0xFF);
	for (ui = 0; ui < pcDominators->NumReachable(); ui++)
	{
		AddLoop(pcDominators->GetReversePostOrder(ui));
	}
	OrderBlocks();
}


//////////////////////////////////////////////////////////////////////////
//
// mapcOrdered: each loop's blocks as mapcBlocks has them, sorted into the
// function's order (by muiIndex), for passes whose changes depend on the
// order they meet the loop's blocks in (GetBlockInOrder).  A block added
// to the function later is in no loop, so the order stays right.
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::OrderBlocks(void)
{
	size		uiLoop;
	size		ui;
	size		uj;
	SIRLoop*	psLoop;
	CIRBlock*	pcBlock;

	mapcOrdered.FakeSetUsedElements(0);
	for (ui = 0; ui < mapcBlocks.NumElements(); ui++)
	{
		mapcOrdered.Add(mapcBlocks.GetPtr(ui));
	}
	for (uiLoop = 0; uiLoop < masLoops.NumElements(); uiLoop++)
	{
		//An insertion sort of the loop's range: loops are short, and mostly in order already.
		psLoop = masLoops.Get(uiLoop);
		for (ui = 1; ui < (size)psLoop->iNumBlocks; ui++)
		{
			pcBlock = mapcOrdered.GetPtr(psLoop->iFirstBlock + ui);
			for (uj = ui; (uj > 0) && (mapcOrdered.GetPtr(psLoop->iFirstBlock + uj - 1)->muiIndex > pcBlock->muiIndex); uj--)
			{
				mapcOrdered.SetPtr(psLoop->iFirstBlock + uj, mapcOrdered.GetPtr(psLoop->iFirstBlock + uj - 1));
			}
			mapcOrdered.SetPtr(psLoop->iFirstBlock + uj, pcBlock);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The loop pcHead heads, if any block jumps back to it: its blocks are found
// going back from the latches to the head.
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::AddLoop(CIRBlock* pcHead)
{
	SIRLoop*	psLoop;
	CIRBlock*	pcPredecessor;
	CIRBlock*	pcBlock;
	size		ui;
	int32		iLoop;
	int32		iParent;
	bool		bSeveral;

	iLoop = (int32)masLoops.NumElements();
	iParent = *maiInnermost.Get(pcHead->muiIndex);
	psLoop = NULL;
	bSeveral = false;
	for (ui = 0; ui < pcHead->mapcPredecessors.NumElements(); ui++)
	{
		pcPredecessor = pcHead->mapcPredecessors.GetPtr(ui);
		if (!mpcDominators->IsReachable(pcPredecessor) || !mpcDominators->IsBackEdge(pcPredecessor, pcHead))
		{
			continue;
		}
		if (!psLoop)
		{
			psLoop = masLoops.Add();
			psLoop->pcHead = pcHead;
			psLoop->pcEntering = NULL;
			psLoop->pcPreheader = NULL;
			psLoop->iParent = iParent;
			psLoop->iDepth = (iParent >= 0) ? masLoops.Get(iParent)->iDepth + 1 : 1;
			psLoop->iFirstLatch = (int32)mapcLatches.NumElements();
			psLoop->iNumLatches = 0;
		}
		mapcLatches.Add(pcPredecessor);
		psLoop->iNumLatches++;
	}
	if (!psLoop)
	{
		return;
	}

	//The blocks, the head first.
	psLoop->iFirstBlock = (int32)mapcBlocks.NumElements();
	mapcBlocks.Add(pcHead);
	*maiInnermost.Get(pcHead->muiIndex) = iLoop;
	mapcStack.FakeSetUsedElements(0);
	for (ui = 0; ui < (size)psLoop->iNumLatches; ui++)
	{
		mapcStack.Push(mapcLatches.GetPtr(psLoop->iFirstLatch + ui));
	}
	while (mapcStack.NumElements() > 0)
	{
		pcBlock = mapcStack.Pop();
		if (!mpcDominators->IsReachable(pcBlock) || (*maiInnermost.Get(pcBlock->muiIndex) == iLoop))
		{
			continue;
		}
		*maiInnermost.Get(pcBlock->muiIndex) = iLoop;
		mapcBlocks.Add(pcBlock);
		for (ui = 0; ui < pcBlock->mapcPredecessors.NumElements(); ui++)
		{
			mapcStack.Push(pcBlock->mapcPredecessors.GetPtr(ui));
		}
	}
	psLoop->iNumBlocks = (int32)mapcBlocks.NumElements() - psLoop->iFirstBlock;

	//The way in.
	for (ui = 0; ui < pcHead->mapcPredecessors.NumElements(); ui++)
	{
		pcPredecessor = pcHead->mapcPredecessors.GetPtr(ui);
		if (mpcDominators->IsReachable(pcPredecessor) && !Contains(iLoop, pcPredecessor))
		{
			bSeveral |= (psLoop->pcEntering != NULL) && (psLoop->pcEntering != pcPredecessor);
			psLoop->pcEntering = pcPredecessor;
		}
	}
	if (bSeveral)
	{
		psLoop->pcEntering = NULL;
	}
	if (psLoop->pcEntering && (psLoop->pcEntering->NumSuccessors() == 1))
	{
		psLoop->pcPreheader = psLoop->pcEntering;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIRLoops::NumLoops(void) const
{
	return masLoops.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIRLoop* CIRLoops::GetLoop(size uiLoop)
{
	return masLoops.Get(uiLoop);
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost loop pcBlock is in, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIRLoops::Innermost(CIRBlock* pcBlock)
{
	if (pcBlock->muiIndex >= maiInnermost.NumElements())
	{
		return -1;
	}
	return *maiInnermost.Get(pcBlock->muiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// How many loops pcBlock is in.
//
//////////////////////////////////////////////////////////////////////////
int32 CIRLoops::Depth(CIRBlock* pcBlock)
{
	int32	iLoop;

	iLoop = Innermost(pcBlock);
	return (iLoop >= 0) ? masLoops.Get(iLoop)->iDepth : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What a use at loop depth iDepth weighs: 8 times more for each loop it is
// in, counting at most iMaxDepth loops.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIRLoops::Weight(int32 iDepth, int32 iMaxDepth)
{
	return 1u << (IR_LOOP_WEIGHT_BITS * ((iDepth > iMaxDepth) ? iMaxDepth : iDepth));
}


//////////////////////////////////////////////////////////////////////////
//
// True if pcBlock is in loop uiLoop, or a loop inside it.
//
//////////////////////////////////////////////////////////////////////////
bool CIRLoops::Contains(size uiLoop, CIRBlock* pcBlock)
{
	int32	iLoop;

	for (iLoop = Innermost(pcBlock); iLoop >= (int32)uiLoop; iLoop = masLoops.Get(iLoop)->iParent)
	{
		if (iLoop == (int32)uiLoop)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIRLoops::IsHead(CIRBlock* pcBlock)
{
	int32	iLoop;

	iLoop = Innermost(pcBlock);
	return (iLoop >= 0) && (masLoops.Get(iLoop)->pcHead == pcBlock);
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks of a loop and the loops inside it, the head first.
//
//////////////////////////////////////////////////////////////////////////
size CIRLoops::NumBlocks(size uiLoop)
{
	return (size)masLoops.Get(uiLoop)->iNumBlocks;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRLoops::GetBlock(size uiLoop, size uiIndex)
{
	return mapcBlocks.GetPtr(masLoops.Get(uiLoop)->iFirstBlock + uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A loop's blocks in the function's order: the same blocks GetBlock
// gives, as a walk of the function's blocks keeping those in the loop
// would meet them.
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRLoops::GetBlockInOrder(size uiLoop, size uiIndex)
{
	return mapcOrdered.GetPtr(masLoops.Get(uiLoop)->iFirstBlock + uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks that jump back to a loop's head.
//
//////////////////////////////////////////////////////////////////////////
size CIRLoops::NumLatches(size uiLoop)
{
	return (size)masLoops.Get(uiLoop)->iNumLatches;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRLoops::GetLatch(size uiLoop, size uiIndex)
{
	return mapcLatches.GetPtr(masLoops.Get(uiLoop)->iFirstLatch + uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The edges out of a loop, in the order of its blocks.
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::GetExits(size uiLoop, CArrayIRLoopExits* pasExits)
{
	size			ui;
	size			uiSuccessor;
	CIRBlock*		pcBlock;
	CIRBlock*		pcSuccessor;
	SIRLoopExit*	psExit;

	pasExits->FakeSetUsedElements(0);
	for (ui = 0; ui < NumBlocks(uiLoop); ui++)
	{
		pcBlock = GetBlock(uiLoop, ui);
		for (uiSuccessor = 0; uiSuccessor < pcBlock->NumSuccessors(); uiSuccessor++)
		{
			pcSuccessor = pcBlock->GetSuccessor(uiSuccessor);
			if (!Contains(uiLoop, pcSuccessor))
			{
				psExit = pasExits->Add();
				psExit->pcFrom = pcBlock;
				psExit->pcTo = pcSuccessor;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// True if the loop doesn't change sValue: a constant, a symbol, a
// parameter, or a temporary defined outside it.
//
//////////////////////////////////////////////////////////////////////////
bool CIRLoops::IsInvariant(size uiLoop, SIRReference sValue, CIRDefinitions* pcDefinitions)
{
	CIRBlock*	pcBlock;

	if (!sValue.IsTemporary())
	{
		return true;
	}
	pcBlock = pcDefinitions->Block(sValue);
	return (pcBlock == NULL) || !Contains(uiLoop, pcBlock);
}


//////////////////////////////////////////////////////////////////////////
//
// pcPreheader, a block just added between a loop's entering block and its
// head, is the loop's way in now.  It is in the loops around the loop (but
// not in their lists of blocks).
//
//////////////////////////////////////////////////////////////////////////
void CIRLoops::SetPreheader(size uiLoop, CIRBlock* pcPreheader)
{
	SIRLoop*	psLoop;

	psLoop = masLoops.Get(uiLoop);
	psLoop->pcEntering = pcPreheader;
	psLoop->pcPreheader = pcPreheader;
	maiInnermost.GrowToAtLeastNumElements(pcPreheader->muiIndex + 1, true, 0xFF);
	*maiInnermost.Get(pcPreheader->muiIndex) = psLoop->iParent;
}


//////////////////////////////////////////////////////////////////////////
//
// The loop's preheader: the block that enters it and goes nowhere else,
// where what is worked out once before the loop is put.  It is made if the
// loop has none: its entering block branches (AddPreheader), or several
// blocks enter it (AddMergedPreheader).
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRLoops::Preheader(size uiLoop)
{
	CIRBlock*	pcPreheader;

	pcPreheader = GetLoop(uiLoop)->pcPreheader;
	if (pcPreheader == NULL)
	{
		pcPreheader = GetLoop(uiLoop)->pcEntering ? AddPreheader(uiLoop) : AddMergedPreheader(uiLoop);
	}
	return pcPreheader;
}


//////////////////////////////////////////////////////////////////////////
//
// A block between a loop's entering block and its head, which the entering
// block's jump now goes to and which jumps to the head: the loop's
// preheader.
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRLoops::AddPreheader(size uiLoop)
{
	CIRBlock*	pcPreheader;
	CIRBlock*	pcEntering;
	CIRBlock*	pcHead;

	pcEntering = GetLoop(uiLoop)->pcEntering;
	pcHead = GetLoop(uiLoop)->pcHead;
	pcPreheader = mpcFunction->AddBlock();
	pcPreheader->Jump(pcHead);
	pcEntering->RedirectJump(pcHead, pcPreheader);
	pcHead->RenamePhiArguments(pcEntering, pcPreheader);
	mpcFunction->ComputePredecessors();
	SetPreheader(uiLoop, pcPreheader);
	return pcPreheader;
}


//////////////////////////////////////////////////////////////////////////
//
// A preheader for a loop entered from several blocks (each loop before it
// leaving straight to its head, say): the blocks outside that jumped to the
// head jump to it, phis in it take what they passed the head's phis, and the
// head's phis take those from it.
//
//////////////////////////////////////////////////////////////////////////
CIRBlock* CIRLoops::AddMergedPreheader(size uiLoop)
{
	CIRBlock*		pcPreheader;
	CIRBlock*		pcHead;
	CIRBlock*		pcPredecessor;
	SIRPhi*			psPhi;
	SIRPhi*			psMerged;
	SIRPhiArgument*	psArgument;
	SIRType			sType;
	size			ui;
	size			uiArgument;

	pcHead = GetLoop(uiLoop)->pcHead;
	pcPreheader = mpcFunction->AddBlock();
	for (ui = 0; ui < pcHead->masPhis.NumElements(); ui++)
	{
		psPhi = pcHead->masPhis.Get(ui);
		sType = mpcFunction->GetTemporaryType(psPhi->sResult);
		psMerged = pcPreheader->AddPhi(sType, mpcFunction->AddTemporary(sType));
		for (uiArgument = psPhi->asArguments.NumElements(); uiArgument > 0; uiArgument--)
		{
			psArgument = psPhi->asArguments.Get(uiArgument - 1);
			if (!Contains(uiLoop, psArgument->pcBlock))
			{
				pcPreheader->AddPhiArgument(psMerged, psArgument->pcBlock, psArgument->sValue);
				psPhi->asArguments.RemoveAt(uiArgument - 1, true);
			}
		}
		pcHead->AddPhiArgument(psPhi, pcPreheader, psMerged->sResult);
	}
	for (ui = 0; ui < pcHead->mapcPredecessors.NumElements(); ui++)
	{
		pcPredecessor = pcHead->mapcPredecessors.GetPtr(ui);
		if (!Contains(uiLoop, pcPredecessor))
		{
			pcPredecessor->RedirectJump(pcHead, pcPreheader);
		}
	}
	pcPreheader->Jump(pcHead);
	mpcFunction->ComputePredecessors();
	SetPreheader(uiLoop, pcPreheader);
	return pcPreheader;
}
