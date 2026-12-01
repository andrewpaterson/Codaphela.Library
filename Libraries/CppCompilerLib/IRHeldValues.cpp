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
#include "IRHeldValues.h"


//The pass over what registers hold that the 65C64's and the W65C816's text passes share (ConsolidationPlan.txt
//step 11b): forward over the blocks of a function's code until it settles, each block starting with what every block
//that goes to it ends with, then the lines that load a register with what it holds already.  What a line does to
//what registers hold, and which loads may go, are the back end's (CIRHeldCode).


//////////////////////////////////////////////////////////////////////////
//
// Nothing known held, and no facts.
//
//////////////////////////////////////////////////////////////////////////
void IRForgetHeld(SIRHeld* psHeld)
{
	int	i;
	int	j;

	for (i = 0; i < IR_HELD_REGISTERS; i++)
	{
		for (j = 0; j < IR_HELD_SLOTS; j++)
		{
			psHeld->aaiValues[i][j] = IR_HELD_NONE;
		}
	}
	psHeld->uiFacts = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What both hold, in psHeld: each register keeps only the values psOther
// knows it holds too (each in its slot), and the facts both have.
//
//////////////////////////////////////////////////////////////////////////
void IRMeetHeld(SIRHeld* psHeld, SIRHeld* psOther, int iRegisters, int iSlots)
{
	int		i;
	int		j;
	int		k;
	bool	bBoth;

	for (i = 0; i < iRegisters; i++)
	{
		for (j = 0; j < iSlots; j++)
		{
			if (psHeld->aaiValues[i][j] == IR_HELD_NONE)
			{
				continue;
			}
			bBoth = false;
			for (k = 0; k < iSlots; k++)
			{
				bBoth |= (psHeld->aaiValues[i][j] == psOther->aaiValues[i][k]);
			}
			if (!bBoth)
			{
				psHeld->aaiValues[i][j] = IR_HELD_NONE;
			}
		}
	}
	psHeld->uiFacts &= psOther->uiFacts;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every register holds the same values in both (in any order),
// and the facts are the same.
//
//////////////////////////////////////////////////////////////////////////
bool IRSameHeld(SIRHeld* psHeld, SIRHeld* psOther, int iRegisters, int iSlots)
{
	int		i;
	int		j;
	int		k;
	int		iHeld;
	int		iOther;
	bool	bBoth;

	if (psHeld->uiFacts != psOther->uiFacts)
	{
		return false;
	}
	for (i = 0; i < iRegisters; i++)
	{
		iHeld = 0;
		iOther = 0;
		for (j = 0; j < iSlots; j++)
		{
			iOther += (psOther->aaiValues[i][j] != IR_HELD_NONE) ? 1 : 0;
			if (psHeld->aaiValues[i][j] == IR_HELD_NONE)
			{
				continue;
			}
			iHeld++;
			bBoth = false;
			for (k = 0; k < iSlots; k++)
			{
				bBoth |= (psHeld->aaiValues[i][j] == psOther->aaiValues[i][k]);
			}
			if (!bBoth)
			{
				return false;
			}
		}
		if (iHeld != iOther)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines of pcCode (uiLines of them, in pasBlocks) that load a register
// with what it holds already, marked in pabLoads (made uiLines long).  A
// block starts with what every block worked out so far that goes to it
// ends with (nothing known, if it may be entered from outside), worked out
// forward until nothing changes (with bReachedOnly, only from the blocks
// worked out already: a block none of whose ways in is worked out yet is
// left until one is).  Once worked out, a block's end only loses
// what it holds: a back end's register may hold only so many values, so
// knowing more at its start may leave less known at its end, and dropping
// what is known is always safe; so the loop settles.  Without bReachedOnly
// such a block starts with nothing known, as does one no way reaches.  IsHeldLoad is told whether a
// line's block is reached.  True if any line was marked.
//
//////////////////////////////////////////////////////////////////////////
bool IRFindHeldLoads(CIRHeldCode* pcCode, CArrayIRHeldBlock* pasBlocks, size uiLines, bool bReachedOnly, CArrayTemplate<uint8>* pabLoads, CMallocator* pcMalloc)
{
	CArrayIRHeld			asIn;
	CArrayIRHeld			asOut;
	CArrayTemplate<uint8>	abDone;			//Per block: whether its end is worked out yet.
	CArrayTemplate<uint8>	abReached;		//Per block: whether a way from a block entered reaches it.
	CArrayTemplate<int>		aiFromStart;	//Per block (and one more): where its blocks gone to from start in aiFrom.
	CArrayTemplate<int>		aiFrom;
	CArrayTemplate<int>		aiFill;
	SIRHeldBlock*			psBlock;
	SIRHeld					sHeld;
	SIRHeld					sNone;
	size					uiBlocks;
	size					ui;
	size					uj;
	int						i;
	int						iTo;
	int						iFrom;
	int						iRegisters;
	int						iSlots;
	bool					bChanged;
	bool					bFirst;
	bool					bAny;

	iRegisters = pcCode->NumRegisters();
	iSlots = pcCode->NumSlots();
	uiBlocks = pasBlocks->NumElements();
	IRForgetHeld(&sNone);
	asIn.Init(pcMalloc);
	asOut.Init(pcMalloc);
	abDone.Init(pcMalloc);
	asIn.GrowToAtLeastNumElements(uiBlocks, false);
	asOut.GrowToAtLeastNumElements(uiBlocks, false);
	abDone.GrowToAtLeastNumElements(uiBlocks, true, 0);
	for (ui = 0; ui < uiBlocks; ui++)
	{
		*asIn.Get(ui) = sNone;
		*asOut.Get(ui) = sNone;
	}

	//The blocks going to each block, in block order: block ui's are aiFrom[aiFromStart[ui]] up to aiFromStart[ui + 1].
	aiFromStart.Init(pcMalloc);
	aiFrom.Init(pcMalloc);
	aiFromStart.GrowToAtLeastNumElements(uiBlocks + 1, true, 0);
	for (ui = 0; ui < uiBlocks; ui++)
	{
		psBlock = pasBlocks->Get(ui);
		for (i = 0; i < 2; i++)
		{
			if ((psBlock->aiNext[i] >= 0) && ((i == 0) || (psBlock->aiNext[1] != psBlock->aiNext[0])))
			{
				(*aiFromStart.Get(psBlock->aiNext[i] + 1))++;
			}
		}
	}
	for (ui = 0; ui < uiBlocks; ui++)
	{
		*aiFromStart.Get(ui + 1) += *aiFromStart.Get(ui);
	}
	aiFrom.GrowToAtLeastNumElements(*aiFromStart.Get(uiBlocks), true, 0);
	aiFill.Init(pcMalloc);
	aiFill.GrowToAtLeastNumElements(uiBlocks, true, 0);
	for (ui = 0; ui < uiBlocks; ui++)
	{
		psBlock = pasBlocks->Get(ui);
		for (i = 0; i < 2; i++)
		{
			if ((psBlock->aiNext[i] >= 0) && ((i == 0) || (psBlock->aiNext[1] != psBlock->aiNext[0])))
			{
				iTo = psBlock->aiNext[i];
				*aiFrom.Get(*aiFromStart.Get(iTo) + *aiFill.Get(iTo)) = (int)ui;
				(*aiFill.Get(iTo))++;
			}
		}
	}
	aiFill.Kill();

	abReached.Init(pcMalloc);
	abReached.GrowToAtLeastNumElements(uiBlocks, true, 0);
	do
	{
		bChanged = false;
		for (ui = 0; ui < uiBlocks; ui++)
		{
			psBlock = pasBlocks->Get(ui);
			if (*abReached.Get(ui) || !psBlock->bEntered)
			{
				continue;
			}
			*abReached.Get(ui) = 1;
			bChanged = true;
		}
		for (ui = 0; ui < uiBlocks; ui++)
		{
			psBlock = pasBlocks->Get(ui);
			for (i = 0; i < 2; i++)
			{
				if (*abReached.Get(ui) && (psBlock->aiNext[i] >= 0) && !*abReached.Get((size)psBlock->aiNext[i]))
				{
					*abReached.Get((size)psBlock->aiNext[i]) = 1;
					bChanged = true;
				}
			}
		}
	}
	while (bChanged);

	do
	{
		bChanged = false;
		for (ui = 0; ui < uiBlocks; ui++)
		{
			psBlock = pasBlocks->Get(ui);
			if (bReachedOnly && !*abReached.Get(ui))
			{
				continue;
			}
			bFirst = true;
			if (psBlock->bEntered)
			{
				sHeld = sNone;
				bFirst = false;
			}
			for (iFrom = *aiFromStart.Get(ui); iFrom < *aiFromStart.Get(ui + 1); iFrom++)
			{
				uj = (size)*aiFrom.Get(iFrom);
				if (!*abDone.Get(uj))
				{
					continue;
				}
				if (bFirst)
				{
					sHeld = *asOut.Get(uj);
					bFirst = false;
				}
				else
				{
					IRMeetHeld(&sHeld, asOut.Get(uj), iRegisters, iSlots);
				}
			}
			if (bFirst)
			{
				if (bReachedOnly)
				{
					//No way in worked out yet: left until one is.
					continue;
				}
				sHeld = sNone;
			}
			*asIn.Get(ui) = sHeld;
			for (uj = psBlock->uiFirst; uj < psBlock->uiEnd; uj++)
			{
				pcCode->Transfer(uj, uj == psBlock->uiFirst, &sHeld);
			}
			if (*abDone.Get(ui))
			{
				IRMeetHeld(&sHeld, asOut.Get(ui), iRegisters, iSlots);
			}
			if (!*abDone.Get(ui) || !IRSameHeld(asOut.Get(ui), &sHeld, iRegisters, iSlots))
			{
				*asOut.Get(ui) = sHeld;
				*abDone.Get(ui) = 1;
				bChanged = true;
			}
		}
	}
	while (bChanged);

	//The loads of what the register holds.
	pabLoads->FakeSetUsedElements(0);
	pabLoads->GrowToAtLeastNumElements(uiLines, true, 0);
	bAny = false;
	for (ui = 0; ui < uiBlocks; ui++)
	{
		psBlock = pasBlocks->Get(ui);
		sHeld = *asIn.Get(ui);
		for (uj = psBlock->uiFirst; uj < psBlock->uiEnd; uj++)
		{
			if (pcCode->IsHeldLoad(uj, uj == psBlock->uiFirst, *abReached.Get(ui) != 0, &sHeld))
			{
				*pabLoads->Get(uj) = 1;
				bAny = true;
				if (!pcCode->TransfersHeldLoads())
				{
					continue;
				}
			}
			pcCode->Transfer(uj, uj == psBlock->uiFirst, &sHeld);
		}
	}

	abReached.Kill();
	aiFrom.Kill();
	aiFromStart.Kill();
	abDone.Kill();
	asOut.Kill();
	asIn.Kill();
	return bAny;
}
