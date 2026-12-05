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
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/ConstructorCall.h"
#include "IR65BackendInternal.h"
#include "CPP65DebugWriter.h"
#include "IRPipeline.h"
#include "IRTailCalls.h"


//////////////////////////////////////////////////////////////////////////
//
// piLabels is the counter labels are numbered from (the generator's).  The
// soft float routines' labels the code calls are GetRuntime's.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Init(CIRModule* pcModule, int* piLabels, CScratchPadAllocator* pcArena)
{
	mcSelector.Init(this);
	mcCalls.Init(this);
	mcFusion.Init(this);
	mcFolds.Init(this);
	mcPlaces.Init(this);
	InitBackend(pcModule, piLabels, NULL);
	mcDominators.Init();
	mcLiveness.Init();
	masTemporaries.Init();
	mauiAddressed.Init();
	masArguments.Init();
	miRegisterArguments = 0;
	masHomes.Init();
	maiCalls.Init();
	maiChangesXY.Init();
	maiChangesY.Init();
	masCopies.Init();
	masCopySteps.Init();
	masStubs.Init();
	msFrame.Init();
	miReturnLabel = 0;
	msInA = IRNone();
	msAvailable = IRNone();
	masFused.Init();
	mszDeferred.Init();
	mszBodyLabel.Init();
	mpsFlags = NULL;
	mpcFlags = NULL;
	mbFlagsKnown = false;
	mbRightImmediate = false;
	mszAddress = "B";
	mbCopyAddress = false;
	mcCode.Init();
	mcHead.Init();
	mpcWriting = &mcCode;
	muiPending = IR65M_Unknown;
	mszPending.Init();
	mbPrologue = false;
	miPrologueLines = 0;
	mcHead.SetMarkers(&mcMarkers);
	mcCode.SetMarkers(&mcMarkers);
	mcFlags.Init();
	mcWidths.Init();
	mcPeephole.Init();
	mcBackendPasses.Init();
	mcMost.Init();
	maiChangesB.Init();
	maiLosesB.Init();
	masChunks.Init();
	mbHomeB = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Kill(void)
{
	size	ui;

	mszBodyLabel.Kill();
	mcSelector.Kill();
	mcCalls.Kill();
	mcFusion.Kill();
	mcFolds.Kill();
	mcPlaces.Kill();
	masChunks.Kill();
	maiLosesB.Kill();
	maiChangesB.Kill();
	mcMost.Kill();
	mcPeephole.Kill();
	mcBackendPasses.Kill();
	mcWidths.Kill();
	mcFlags.Kill();
	mszPending.Kill();
	mcHead.Kill();
	mcCode.Kill();
	mszDeferred.Kill();
	masFused.Kill();
	masStubs.Kill();
	masCopySteps.Kill();
	masCopies.Kill();
	maiChangesY.Kill();
	maiChangesXY.Kill();
	maiCalls.Kill();
	for (ui = 0; ui < masHomes.NumElements(); ui++)
	{
		masHomes.Get(ui)->asRanges.Kill();
	}
	masHomes.Kill();
	masArguments.Kill();
	mauiAddressed.Kill();
	masTemporaries.Kill();
	mcLiveness.Kill();
	mcDominators.Kill();
	CIRBackend::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function's label, frame, blocks and return, appended to pszDest
// (see Prologue and Epilogue).
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::GenerateFunction(CIRFunction* pcFunction, const char* szLabel, CChars* pszDest, CCPPErrors* pcErrors)
{
	size		uiStart;
	int			iTry;
	bool		bHomeB;
	size		uiErrors;
	size		ui;
	SIR65Frame	sLaidOut;
	SIR65Frame	sWritten;

	mpcFunction = pcFunction;
	mpszOut = NULL;
	mpcErrors = pcErrors;
	mbResult = true;
	uiStart = pszDest->Length();
	muiSource = 0;
	BeginTailCalls(pcFunction, true);

	ExpandMultiplies();
	mcBackendPasses.IsolateThrowns(pcFunction);
	pcFunction->Renumber();
	pcFunction->ComputePredecessors();
	masTemporaries.FakeSetUsedElements(0);
	CountUses();
	AdjustComparisons();
	PreferSingleBranches();
	mcBackendPasses.OrderBlocks(pcFunction, false);
	mcBackendPasses.MoveLoopTests(pcFunction);
	mcBackendPasses.SinkLoads(pcFunction);
	mcBackendPasses.SinkSteps(pcFunction);
	CountUses();
	CopyAddresses();
	CountUses();
	mcPlaces.FindNarrowOnly();
	mpcModule->Count(CPPCC_Dominators);
	mcDominators.Compute(pcFunction);
	mcLiveness.Compute(pcFunction, &mcDominators);
	mcPlaces.FunctionArguments();
	mcPlaces.Layout();
	mcMost.Compute(pcFunction);
	sLaidOut = msFrame;
	for (ui = 0; ui < masTemporaries.NumElements(); ui++)
	{
		masTemporaries.Get(ui)->sLaidOut = masTemporaries.Get(ui)->sPlace;
	}
	maiChangesB.FakeSetUsedElements(0);
	maiLosesB.FakeSetUsedElements(0);
	mbHomeB = false;
	mcPlaces.Allocate();
	WriteBody(szLabel, uiStart);

	//B as a home: the code just written says where B is worked in, which a class kept in B must not be live across.
	//The code is written again with B given to such classes and checked (CheckHomeB); where it lost a value kept in
	//B the classes live there are kept elsewhere and it is written again, and after IR65_HOME_B_TRIES without B.
	if (mpcOptions->mbHomeB && mbResult)
	{
		uiErrors = mpcErrors ? mpcErrors->NumErrors() : 0;
		sWritten = msFrame;
		mcPlaces.CheckHomeB(true);
		bHomeB = false;
		for (iTry = 0; iTry < IR65_HOME_B_TRIES; iTry++)
		{
			Reallocate(&sLaidOut, true);
			if (masHomes.Get(IR65R_B)->asRanges.NumElements() == 0)
			{
				if (iTry == 0)
				{
					//The same homes as the code written.
					msFrame = sWritten;
					bHomeB = true;
				}
				break;
			}
			if (!WriteBody(szLabel, uiStart))
			{
				//Kept from the code without B, which has none.
				if (mpcErrors)
				{
					mpcErrors->Truncate(uiErrors);
				}
				mbResult = true;
				break;
			}
			if (mcPlaces.CheckHomeB(false))
			{
				bHomeB = true;
				break;
			}
		}
		if (!bHomeB)
		{
			Reallocate(&sLaidOut, false);
			WriteBody(szLabel, uiStart);
		}
	}
	//The code ends with a new line: the empty line after it (with the markers after the last line).
	mcCode.AppendText("");
	//The passes over the body's code: a register function's stub before it (RegisterStub) is as it must be, and
	//the body's label is theirs to start from (the stub's jsr of it is no branch they know).
	mpcModule->Begin(CPPCP_CodePasses);
	mcCode.SetReturnReadsCarry(mpcOptions->mbExceptions);
	RunPasses();
	KeepPrologue();
	mcHead.WriteLines(pszDest);
	mcCode.Write(pszDest);
	mpszOut = pszDest;
	mpcModule->End(CPPCP_CodePasses);
	return mbResult;
}


//A pass over a 65C64 function's code (gasIR65Passes): its name, and what runs it (true if it changed the code).
struct SIR65Pass
{
	const char*	szName;
	bool		(CIR65Backend::*fRun)(void);
};


//The passes over a 65C64 function's body, in the order they run.  The stores read straight back first (the
//selector's code as it was written); then the compares whose flags are set, the registers' widths, the copies and
//jumps; then the pseudo registers written without W; last the tail calls, which no pass after them has to know.
static const SIR65Pass gasIR65Passes[] =
{
	{ "65C64StoreLoads", &CIR65Backend::RunStoreLoads },
	{ "65C64Flags", &CIR65Backend::RunFlags },
	{ "65C64Widths", &CIR65Backend::RunWidths },
	{ "65C64Peephole", &CIR65Backend::RunPeephole },
	{ "65C64PseudoWithoutW", &CIR65Backend::RunPseudoWithoutW },
	{ "65C64TailCalls", &CIR65Backend::RunTailCalls },
};


#define IR65_NUM_PASSES	(sizeof(gasIR65Passes) / sizeof(gasIR65Passes[0]))


//////////////////////////////////////////////////////////////////////////
//
// The passes over the body's code (gasIR65Passes) in their order, each
// counted and timed in the unit's statistics (when it has them) as the
// optimiser's passes are, numbered after them.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::RunPasses(void)
{
	CCPPCompileStatistics*	pcStatistics;
	size					ui;
	int64					lliStart;
	bool					bChanged;

	pcStatistics = mpcModule->mpcStatistics;
	lliStart = 0;
	for (ui = 0; ui < IR65_NUM_PASSES; ui++)
	{
		if (pcStatistics)
		{
			lliStart = pcStatistics->Now();
		}
		bChanged = (this->*gasIR65Passes[ui].fRun)();
		if (pcStatistics && (IRP_NumPasses + ui < CPP_MAX_PASSES))
		{
			pcStatistics->CountPass((int)(IRP_NumPasses + ui), gasIR65Passes[ui].szName, bChanged, CPP_NO_ROUND, pcStatistics->Now() - lliStart);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body's code after the passes starts with its label and the
// frame's prologue as FramePrologue writes it (mbPrologue), and its lines,
// for DescribeFrame.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::KeepPrologue(void)
{
	CIR65Code	cPrologue;
	size		ui;
	size		uiLine;

	cPrologue.Init();
	FramePrologue(&cPrologue, &msFrame);
	miPrologueLines = (int32)cPrologue.NumLines();
	mbPrologue = true;
	uiLine = 1;
	for (ui = 0; ui < cPrologue.NumLines(); ui++)
	{
		while ((uiLine < mcCode.NumLines()) && mcCode.IsRemoved(uiLine))
		{
			uiLine++;
		}
		if ((uiLine >= mcCode.NumLines()) || (mcCode.WrittenMnemonic(uiLine) != cPrologue.WrittenMnemonic(ui)) || !mcCode.LineText(uiLine)->Equals(cPrologue.LineText(ui)->Text()))
		{
			mbPrologue = false;
			break;
		}
		uiLine++;
	}
	cPrologue.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The stores read straight back (PeepholeCode).
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::RunStoreLoads(void)
{
	return PeepholeCode(&mcCode, &maiBlockLabels, msFrame.bHomeV);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::RunFlags(void)
{
	bool	bChanged;

	bChanged = mcFlags.Run(&mcCode);
	CountLoaded(mcCode.IsLoaded());
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::RunWidths(void)
{
	bool	bChanged;

	bChanged = mcWidths.Run(&mcCode);
	CountLoaded(mcCode.IsLoaded());
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::RunPeephole(void)
{
	bool	bChanged;

	bChanged = mcPeephole.Run(&mcCode, msFrame.bHomeV);
	CountLoaded(mcCode.IsLoaded());
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::RunPseudoWithoutW(void)
{
	return IR65PseudoWithoutW(&mcCode);
}


//A call RunTailCalls makes a jump: its jsr's line, the bras of its thrown after it (or the jsr's line, for none), and
//the epilogue's lines it is given (muiCount of RunTailCalls' list from muiFirst).
struct SIR65TailCall
{
	size	uiCall;
	size	uiThrown;
	size	uiFirst;
	size	uiCount;
};


//////////////////////////////////////////////////////////////////////////
//
// The calls in tail position (TailCallPlan.txt step 3): a jsr of a callee
// noted in tail position (CIRBackend::NoteTailCall: the IR's
// CIRTailCalls::IsTailCall, with nothing pushed for it), followed by nothing but the function's
// epilogue (TailEpilogue) and ret, is the epilogue and a jmp to the
// callee, which then returns to this function's caller.  What only
// keeps the result may come first (IsTailResultLine): the caller of a
// function returning a narrow type makes it narrow itself.  A thrown's bras
// after the jsr goes too when the way it goes is the same epilogue
// throwing (cmp S, S): the callee leaves the carry as the function would
// have.  The lines that only the jsr went on to go; a label and what is
// after it stay, for the other ways in.  Run last: no pass after it knows
// a jmp.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::RunTailCalls(void)
{
	CArrayTemplate<SIR65TailCall>	asCalls;
	CArrayTemplate<size>			auiLines;
	CArrayTemplate<size>			auiThrowLines;
	SIR65TailCall*					psCall;
	CChars							szLabel;
	CChars*							pszText;
	size							uiNext;
	size							uiLabel;
	size							uiCalls;
	size							ui;
	size							uj;
	size							uk;
	bool							bThrow;
	bool							bSame;
	bool							bDead;

	if (!mbTailCalls || (maszTailCallees.NumElements() == 0))
	{
		return false;
	}
	asCalls.Init();
	auiLines.Init();
	auiThrowLines.Init();
	for (ui = 0; ui < mcCode.NumLines(); ui++)
	{
		if (mcCode.IsRemoved(ui) || (mcCode.WrittenMnemonic(ui) != IR65M_Jsr) || !IsTailCallee(mcCode.LineText(ui)->Text(), mcCode.LineText(ui)->Length()))
		{
			continue;
		}
		uiNext = ui + 1;
		uiLabel = MAX_SIZE;
		if ((uiNext < mcCode.NumLines()) && (mcCode.WrittenMnemonic(uiNext) == IR65M_Bras) && mcCode.LineText(uiNext)->StartsWith("c, "))
		{
			szLabel.Init(mcCode.LineText(uiNext)->Text(3));
			uiLabel = LabelLine(&szLabel);
			szLabel.Kill();
			if (uiLabel == MAX_SIZE)
			{
				continue;
			}
			uiNext++;
		}
		//The result made as narrow as its type (the function returns the same type, which its caller makes narrow), and
		//copied to a register a call may change (B, X, Y, W), which nothing reads before the ret.
		while ((uiNext < mcCode.NumLines()) && !mcCode.IsRemoved(uiNext) && IsTailResultLine(uiNext))
		{
			uiNext++;
		}
		uiCalls = auiLines.NumElements();
		if (!TailEpilogue(uiNext, &auiLines, &bThrow) || bThrow)
		{
			auiLines.FakeSetUsedElements(uiCalls);
			continue;
		}
		if (uiLabel != MAX_SIZE)
		{
			//The way the thrown goes must be the same epilogue, throwing.  An add S, 0 only clears the carry.
			auiThrowLines.FakeSetUsedElements(0);
			bSame = TailEpilogue(uiLabel + 1, &auiThrowLines, &bThrow) && bThrow;
			uj = uiCalls;
			uk = 0;
			while (bSame)
			{
				while ((uj < auiLines.NumElements()) && mcCode.LineText(*auiLines.Get(uj))->Equals("S, 0"))
				{
					uj++;
				}
				while ((uk < auiThrowLines.NumElements()) && mcCode.LineText(*auiThrowLines.Get(uk))->Equals("S, 0"))
				{
					uk++;
				}
				if ((uj == auiLines.NumElements()) || (uk == auiThrowLines.NumElements()))
				{
					bSame = (uj == auiLines.NumElements()) && (uk == auiThrowLines.NumElements());
					break;
				}
				bSame = mcCode.SameInstruction(*auiLines.Get(uj), *auiThrowLines.Get(uk));
				uj++;
				uk++;
			}
			if (!bSame)
			{
				auiLines.FakeSetUsedElements(uiCalls);
				continue;
			}
		}
		psCall = asCalls.Add();
		psCall->uiCall = ui;
		psCall->uiThrown = (uiLabel != MAX_SIZE) ? ui + 1 : ui;
		psCall->uiFirst = uiCalls;
		psCall->uiCount = auiLines.NumElements() - uiCalls;
	}

	if (asCalls.NumElements() > 0)
	{
		mcCode.BeginLines();
		uj = 0;
		bDead = false;
		for (ui = 0; ui < mcCode.NumLines(); ui++)
		{
			psCall = asCalls.SafeGet(uj);
			if (psCall && (ui == psCall->uiCall))
			{
				for (uk = 0; uk < psCall->uiCount; uk++)
				{
					uiLabel = *auiLines.Get(psCall->uiFirst + uk);
					mcCode.AddLine(mcCode.WrittenMnemonic(uiLabel), mcCode.LineText(uiLabel)->Text());
				}
				mcCode.AddLine(IR65M_Jmp, mcCode.LineText(ui)->Text());
				ui = psCall->uiThrown;
				uj++;
				bDead = true;
				continue;
			}
			pszText = mcCode.LineText(ui);
			if (bDead && (mcCode.WrittenMnemonic(ui) == IR65M_Unknown) && pszText->EndsWith(":"))
			{
				//Another way in: what follows is run again.
				bDead = false;
			}
			if (!bDead)
			{
				mcCode.KeepLine(ui);
			}
		}
		mcCode.EndLines();
	}
	auiThrowLines.Kill();
	auiLines.Kill();
	uiCalls = asCalls.NumElements();
	asCalls.Kill();
	return uiCalls > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether line uiLine, after a call in tail position, only does with the
// callee's result what its return needs no more: makes it as narrow as
// its type (and A, 255 or 65535) or copies it to a register a call may
// change (B, X, Y or W).
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::IsTailResultLine(size uiLine)
{
	CChars*	pszText;

	pszText = mcCode.LineText(uiLine);
	switch (mcCode.WrittenMnemonic(uiLine))
	{
	case IR65M_And:
		return pszText->Equals("A, 255") || pszText->Equals("A, 65535");
	case IR65M_Cpy:
		return pszText->Equals("B, A") || pszText->Equals("X, A") || pszText->Equals("Y, A") || pszText->Equals("W, A");
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the code from line uiFrom on, through labels and the bras it
// goes by, is only the function's epilogue up to its ret: the kept pseudo
// registers pulled ([n]), V pulled and S added to by the frame's bytes,
// no more (no arguments removed: a call that pushed them isn't in tail
// position).  pauiLines gets the epilogue's lines; pbThrow whether a cmp
// S, S sets the carry before the ret (a throw's epilogue), a line not
// added.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::TailEpilogue(size uiFrom, CArrayTemplate<size>* pauiLines, bool* pbThrow)
{
	size		uiLine;
	size		uiTarget;
	int			iSteps;
	int			iJumps;
	int32		iAdded;
	CChars*		pszText;
	const char*	sz;

	*pbThrow = false;
	iAdded = 0;
	iJumps = 0;
	uiLine = uiFrom;
	for (iSteps = 0; iSteps < IR65_TAIL_EPILOGUE_LINES; iSteps++, uiLine++)
	{
		if (uiLine >= mcCode.NumLines())
		{
			return false;
		}
		if (mcCode.IsRemoved(uiLine))
		{
			continue;
		}
		pszText = mcCode.LineText(uiLine);
		switch (mcCode.WrittenMnemonic(uiLine))
		{
		case IR65M_Unknown:
			if (!pszText->Empty() && !pszText->EndsWith(":"))
			{
				return false;
			}
			break;

		case IR65M_Ret:
			return iAdded == (msFrame.bFrameless ? 0 : msFrame.iFrameBytes);

		case IR65M_Bra:
			uiTarget = LabelLine(pszText);
			iJumps++;
			if ((uiTarget == MAX_SIZE) || (iJumps > IR65_TAIL_EPILOGUE_JUMPS))
			{
				return false;
			}
			uiLine = uiTarget;
			break;

		case IR65M_Pul:
			if (!pszText->Equals("V"))
			{
				//A kept pseudo register: [n].
				sz = pszText->Text();
				if ((sz[0] != '[') || !pszText->EndsWith("]") || pszText->Contains(" ") || pszText->Contains("+"))
				{
					return false;
				}
			}
			pauiLines->Add(&uiLine);
			break;

		case IR65M_Add:
			if (!pszText->StartsWith("S, "))
			{
				return false;
			}
			iAdded += (int32)atoi(pszText->Text(3));
			pauiLines->Add(&uiLine);
			break;

		case IR65M_Cmp:
			if (!pszText->Equals("S, S"))
			{
				return false;
			}
			*pbThrow = true;
			break;

		default:
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The line of the code's label pszLabel (without its colon), MAX_SIZE for
// none.
//
//////////////////////////////////////////////////////////////////////////
size CIR65Backend::LabelLine(CChars* pszLabel)
{
	size	ui;
	CChars*	pszText;

	for (ui = 0; ui < mcCode.NumLines(); ui++)
	{
		if (mcCode.IsRemoved(ui) || (mcCode.WrittenMnemonic(ui) != IR65M_Unknown))
		{
			continue;
		}
		pszText = mcCode.LineText(ui);
		if ((pszText->Length() == pszLabel->Length() + 1) && pszText->StartsWith(pszLabel->Text()) && pszText->EndsWith(":"))
		{
			return ui;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Homes given again, from the frame and places Layout left (psLaidOut,
// each temporary's sLaidOut), with B one of them or not.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Reallocate(SIR65Frame* psLaidOut, bool bHomeB)
{
	size	ui;

	msFrame = *psLaidOut;
	for (ui = 0; ui < masTemporaries.NumElements(); ui++)
	{
		masTemporaries.Get(ui)->sPlace = masTemporaries.Get(ui)->sLaidOut;
	}
	mbHomeB = bHomeB;
	mcPlaces.Allocate();
}


//////////////////////////////////////////////////////////////////////////
//
// A record for each of the function's temporaries, and one more (as
// CIRFunction::CountUses counts).  The records made are nothing known; those
// there already are kept, as the function may have more temporaries than
// when the last pass ran.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::GrowTemporaries(void)
{
	SIR65Temporary	sNew;

	memset(&sNew, 0, sizeof(SIR65Temporary));
	sNew.iNextInClass = -1;
	sNew.iLeader = -1;
	while (masTemporaries.NumElements() < mpcFunction->NumTemporaries() + 1)
	{
		masTemporaries.Add(&sNew);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many times each temporary is used, by instructions, phis and jumps.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::CountUses(void)
{
	CArrayTemplate<uint32>	auiUses;
	size					ui;

	auiUses.Init();
	mpcFunction->CountUses(&auiUses);
	GrowTemporaries();
	for (ui = 0; ui < auiUses.NumElements(); ui++)
	{
		masTemporaries.Get(ui)->uiUses = *auiUses.Get(ui);
	}
	auiUses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIR65Temporary* CIR65Backend::GetTemporary(size uiTemporary)
{
	return masTemporaries.Get(uiTemporary);
}


//////////////////////////////////////////////////////////////////////////
//
// What the epilogue does after its label: the kept pseudo registers
// pulled, the frame removed and V pulled, then ret.
//
// With exceptions (ExceptionsPlan.txt) a function returns with the carry
// clear unless it threw, whether or not it can throw (it may be called
// through a pointer, and that call is tested).  Removing the frame (add S,
// n) leaves it clear; with no frame to remove, add S, 0 does.  bThrow: the
// exit of a block that ends in throw, which sets it (cmp S, S: no borrow).
// pul and ret leave the flags alone.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::ReturnCode(bool bThrow)
{
	bool	bClear;

	int32	iUnit;

	for (iUnit = IR65_PSEUDO_UNITS - 1; iUnit >= 0; iUnit--)
	{
		if (msFrame.uiSaved & (1u << iUnit))
		{
			Line(IR65M_Pul, "[")->Append(IR65_SAVED_UNIT(iUnit))->Append(" + W]");
		}
	}
	bClear = false;
	if (!msFrame.bFrameless)
	{
		if (msFrame.iFrameBytes > 0)
		{
			Line(IR65M_Add, "S, ")->Append(msFrame.iFrameBytes);
			bClear = true;
		}
		Line(IR65M_Pul, "V");
	}
	if (msFrame.bHomeV)
	{
		Line(IR65M_Pul, "V");
	}
	if (bThrow)
	{
		Line(IR65M_Cmp, "S, S");
	}
	else if (mpcOptions->mbExceptions && !bClear)
	{
		Line(IR65M_Add, "S, 0");
	}
	Line(IR65M_Ret);
}


//////////////////////////////////////////////////////////////////////////
//
// How many instructions ReturnCode writes.
//
//////////////////////////////////////////////////////////////////////////
int CIR65Backend::ReturnInstructions(void)
{
	int	iInstructions;

	iInstructions = msFrame.NumSaved() + 1;
	if (!msFrame.bFrameless)
	{
		iInstructions += (msFrame.iFrameBytes > 0) ? 2 : 1;
	}
	if (mpcOptions->mbExceptions && (msFrame.bFrameless || (msFrame.iFrameBytes == 0)))
	{
		//The add S, 0 that clears the carry.
		iInstructions++;
	}
	if (msFrame.bHomeV)
	{
		iInstructions++;
	}
	return iInstructions;
}


//////////////////////////////////////////////////////////////////////////
//
// The function's code from its homes (Allocate): the prologue, the blocks
// and the epilogue, written again into mcHead and mcCode, each block's
// instructions and jump noted in masChunks.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::WriteBody(const char* szLabel, size uiStart)
{
	size		ui;
	CIRBlock*	pcBlock;
	int32		iLabel;

	//A function with nothing in the frame doesn't set V up when its arguments can be found from S: a leaf (S doesn't
	//move) or one that reads them before pushing anything.  Otherwise V points at the frame.
	msFrame.SetFrameless(msFrame.bHomeV || ((msFrame.iFrameBytes == 0) && (msFrame.iThisOffset < 0) && (mcPlaces.IsLeaf() || mcPlaces.ArgumentsReadFirst())));

	maiBlockLabels.FakeSetUsedElements(0);
	for (ui = 0; ui < mpcFunction->NumBlocks(); ui++)
	{
		iLabel = NewLabel();
		maiBlockLabels.Add(&iLabel);
	}
	miReturnLabel = NewLabel();
	masChunks.FakeSetUsedElements(0);
	maszTailCallees.ReInit();
	muiSource = 0;
	mcHead.Clear();
	mcCode.Clear();
	mpcWriting = &mcCode;
	muiPending = IR65M_Unknown;
	mcMarkers.Clear();

	Prologue(szLabel);
	mpsFlags = NULL;
	mpcFlags = NULL;
	BeginDebugPlaces(&mcDominators, &mcLiveness);
	for (ui = 0; ui < mpcFunction->NumBlocks(); ui++)
	{
		pcBlock = mpcFunction->GetBlock(ui);
		if (!Block(pcBlock, (ui + 1 < mpcFunction->NumBlocks()) ? mpcFunction->GetBlock(ui + 1) : NULL))
		{
			mbResult = false;
		}
	}
	EndDebugPlaces();
	Epilogue();
	return mbResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A pass over the function's code read it (bLoaded) or left it as it was.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::CountLoaded(bool bLoaded)
{
	mpcModule->Count(bLoaded ? CPPCC_Code65Loaded : CPPCC_Code65Refused);
}


//////////////////////////////////////////////////////////////////////////
//
//	label:						; with arguments in registers the stub for callers that push them all
//			...					; (RegisterStub), then label.aby:
//			psh V
//			sub S, frame
//			cpy V, S			; only psh V where V is a home (SIR65Frame::bHomeV)
//			psh [n + W]			; each [$80 + W] to [$FF + W] unit used
//			...					; parameters copied to their homes
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Prologue(const char* szLabel)
{
	size			ui;
	SIRReference	sParameter;
	SIRType			sType;
	SIR65Place*		psPlace;
	SIR65Place		sArrival;
	CChars			szBody;

	szBody.Init(szLabel);
	szBody.Append(':');
	if (miRegisterArguments > 0)
	{
		Write(&mcHead);
	}
	TextLine(szBody.Text());
	szBody.Kill();
	mszBodyLabel.Clear();
	if (miRegisterArguments > 0)
	{
		//A register function: the plain label is the stub for callers that push everything, then the body's own label
		//(visible to other objects when the plain one is).
		szBody.Init(szLabel);
		AppendRegisterSuffix(&szBody, &masArguments, IR65_REGISTER_LETTERS);
		mcCalls.RegisterStub(szBody.Text());
		mszBodyLabel.Set(szBody);
		if (!(mpcFunction->muiAttributes & IRA_Local) && !mpcModule->IsLocal(mpcFunction->muiSymbol))
		{
			szBody.Insert(0, (mpcFunction->muiAttributes & IRA_Weak) ? "\t\t.weak " : "\t\t.global ");
			TextLine(szBody.Text());
		}
		Write(&mcCode);
		szBody.Set(mszBodyLabel);
		szBody.Append(':');
		TextLine(szBody.Text());
		szBody.Kill();
	}
	Commit();
	FramePrologue(&mcCode, &msFrame);

	//The parameters that came in registers first (the pushed ones are read through A).
	StoreRegisterParameters();
	for (ui = 0; ui < mpcFunction->masParameters.NumElements(); ui++)
	{
		sParameter = *mpcFunction->masParameters.Get(ui);
		sType = mpcFunction->GetTemporaryType(sParameter);
		psPlace = mcPlaces.PlaceOf(sParameter);
		if (((ui == 0) && (mpcFunction->muiAttributes & IRA_ThisCall)) || (mcPlaces.ParameterRegister(ui) >= 0))
		{
			continue;
		}
		if ((psPlace->uiKind == IR65P_Register) || (psPlace->uiKind == IR65P_Pseudo) || (psPlace->uiKind == IR65P_Frame))
		{
			mcPlaces.ArrivalPlace(ui, &sArrival);
			if (psPlace->uiKind == IR65P_Register)
			{
				mcSelector.LoadPlace(&sArrival, sType, mcPlaces.RegisterName(psPlace), IR65E_Zero);
			}
			else
			{
				mcSelector.LoadPlace(&sArrival, sType, "A", IR65E_Zero);
				mcSelector.StorePlace(psPlace, sType, "A");
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter that arrived in szRegister goes to its home psPlace: to a
// pseudo register or the frame now; to X or Y later (StoreRegisterParameters
// orders those), noted in aszSources and apsPlaces.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::StoreArrivedRegister(const char* szRegister, SIR65Place* psPlace, SIRType sType, const char** aszSources, SIR65Place** apsPlaces, int* piMoves)
{
	if ((psPlace->uiKind == IR65P_Pseudo) || (psPlace->uiKind == IR65P_Frame))
	{
		mcSelector.StorePlace(psPlace, sType, szRegister);
	}
	else if ((psPlace->uiKind == IR65P_Register) && (StringCompare(mcPlaces.RegisterName(psPlace), szRegister) != 0))
	{
		aszSources[*piMoves] = szRegister;
		apsPlaces[*piMoves] = psPlace;
		(*piMoves)++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters that arrived in registers (a thiscall's this in X, the
// others in A, B and Y: FunctionArguments) are copied to their homes, and
// to the frame when an argaddr wants their address: those kept in memory
// first, then those kept in X and Y, a register read before it is written
// (this from X to Y before a parameter into X), and two that swap X and Y
// through A, which by then has nothing left to give.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::StoreRegisterParameters(void)
{
	static const char*	aszRegisters[IR65_ARGUMENT_REGISTERS] = { "A", "B", "Y" };
	const char*			aszSources[IR65_ARGUMENT_REGISTERS + 1];
	SIR65Place*			apsPlaces[IR65_ARGUMENT_REGISTERS + 1];
	const char*			szRegister;
	SIRReference		sParameter;
	size				ui;
	int					iMoves;
	int					iRegister;
	int					i;
	int					j;
	bool				bRead;

	iMoves = 0;
	for (ui = 0; ui < mpcFunction->masParameters.NumElements(); ui++)
	{
		sParameter = *mpcFunction->masParameters.Get(ui);
		if ((ui == 0) && (mpcFunction->muiAttributes & IRA_ThisCall))
		{
			szRegister = "X";
			if (msFrame.iThisOffset >= 0)
			{
				Line(IR65M_Cpy, "[")->Append(1 + msFrame.iThisOffset)->Append(" + V], X");
			}
		}
		else
		{
			iRegister = mcPlaces.ParameterRegister(ui);
			if (iRegister < 0)
			{
				continue;
			}
			szRegister = aszRegisters[iRegister];
			if (msFrame.aiRegisterOffset[iRegister] >= 0)
			{
				Line(IR65M_Cpy, "[")->Append(1 + msFrame.aiRegisterOffset[iRegister])->Append(" + V], ")->Append(szRegister);
			}
		}
		StoreArrivedRegister(szRegister, mcPlaces.PlaceOf(sParameter), mpcFunction->GetTemporaryType(sParameter), aszSources, apsPlaces, &iMoves);
	}

	//Into X and Y: one nothing still to be copied reads goes first.
	while (iMoves > 0)
	{
		for (i = 0; i < iMoves; i++)
		{
			bRead = false;
			for (j = 0; j < iMoves; j++)
			{
				bRead |= (j != i) && (StringCompare(aszSources[j], mcPlaces.RegisterName(apsPlaces[i])) == 0);
			}
			if (!bRead)
			{
				break;
			}
		}
		if (i == iMoves)
		{
			//X and Y take each other's.
			Line(IR65M_Cpy, "A, X");
			Line(IR65M_Cpy, "X, Y");
			Line(IR65M_Cpy, "Y, A");
			return;
		}
		Line(IR65M_Cpy)->Append(mcPlaces.RegisterName(apsPlaces[i]))->Append(", ")->Append(aszSources[i]);
		iMoves--;
		aszSources[i] = aszSources[iMoves];
		apsPlaces[i] = apsPlaces[iMoves];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The prologue's instructions that make psFrame (FramePrologue), as text:
// V saved (a home), or V saved and the frame made from S, then the
// [$80 + W] units it keeps.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::AppendFramePrologue(CChars* pszDest, SIR65Frame* psFrame)
{
	CIR65Code	cCode;

	cCode.Init();
	FramePrologue(&cCode, psFrame);
	cCode.WriteLines(pszDest);
	cCode.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The prologue's instructions that make psFrame, written into pcCode.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::FramePrologue(CIR65Code* pcCode, SIR65Frame* psFrame)
{
	CChars	sz;
	int32	iUnit;

	if (psFrame->bHomeV)
	{
		pcCode->AppendInstruction(IR65M_Psh, "V");
	}
	if (!psFrame->bFrameless)
	{
		pcCode->AppendInstruction(IR65M_Psh, "V");
		if (psFrame->iFrameBytes > 0)
		{
			sz.Init("S, ");
			sz.Append(psFrame->iFrameBytes);
			pcCode->AppendInstruction(IR65M_Sub, sz.Text());
			sz.Kill();
		}
		pcCode->AppendInstruction(IR65M_Cpy, "V, S");
	}
	for (iUnit = 0; iUnit < IR65_PSEUDO_UNITS; iUnit++)
	{
		if (psFrame->uiSaved & (1u << iUnit))
		{
			sz.Init("[");
			sz.Append(IR65_SAVED_UNIT(iUnit))->Append(" + W]");
			pcCode->AppendInstruction(IR65M_Psh, sz.Text());
			sz.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No prologue known to be as written (DescribeFrame then follows the code).
//
//////////////////////////////////////////////////////////////////////////
void CIR65Written::Init(void)
{
	CIRWrittenFunction::Init();
	mbPrologue = false;
	miPrologueLines = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The function's frame for a debugger, its variables' slots' places, and a
// register function's body as an entry of its own (its stub may call it
// after pushing what it was given).
//
//////////////////////////////////////////////////////////////////////////
CIRWrittenFunction* CIR65Backend::TakeWritten(void)
{
	CIR65Written*	pcWritten;

	pcWritten = NewMalloc<CIR65Written>();
	pcWritten->Init();
	pcWritten->msFrame = msFrame;
	pcWritten->mbPrologue = mbPrologue;
	pcWritten->miPrologueLines = miPrologueLines;
	AddVariableSlots(pcWritten);
	if (!mszBodyLabel.Empty())
	{
		pcWritten->AddEntry(mszBodyLabel.Text());
	}
	return pcWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// A variable's slot is at [1 + its offset + V].  A parameter read where it
// was passed (its argaddr) is in the frame too when it came in a register,
// else in the bytes its caller pushed, just above the frame address: from V
// where the arguments start (SIR65Frame::iArguments) in a function with a
// frame of its own, from the frame address in one without.
//
//////////////////////////////////////////////////////////////////////////
int32 CIR65Backend::VariableSlotPlace(SIRInstruction* psSlot)
{
	SIR65Place*	psPlace;

	psPlace = &masTemporaries.Get(psSlot->sResult.Index())->sPlace;
	if (psPlace->uiKind == IR65P_ArgumentAddress)
	{
		return psPlace->iOffset + (msFrame.bFrameless ? 1 : msFrame.iArguments);
	}
	return 1 + psPlace->iOffset;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a value is kept, for a debugger (CIRBackend::DebugPlace): its
// register, its pseudo register ($n, IR65PseudoWithoutW), or its frame or argument
// place from the function's base (V, or with no frame the frame address,
// as VariableSlotPlace); a slot's or argaddr's address its value.  A value
// only left in A, or folded, has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::DebugPlace(SIRReference sValue, CChars* pszPlace)
{
	SIR65Place*	psPlace;

	psPlace = mcPlaces.PlaceOf(sValue);
	if (psPlace->bInA)
	{
		return false;
	}
	switch (psPlace->uiKind)
	{
	case IR65P_Register:
		pszPlace->Append("register, ")->Append(mcPlaces.RegisterName(psPlace));
		return true;
	case IR65P_Pseudo:
		pszPlace->Append("address, ")->Append(psPlace->iOffset);
		return true;
	case IR65P_Frame:
		if (msFrame.bFrameless)
		{
			return false;
		}
		pszPlace->Append("frame, ")->Append(1 + psPlace->iOffset);
		return true;
	case IR65P_Argument:
		pszPlace->Append("frame, ")->Append(psPlace->iOffset + (msFrame.bFrameless ? 1 : msFrame.iArguments));
		return true;
	case IR65P_FrameAddress:
		if (msFrame.bFrameless)
		{
			return false;
		}
		pszPlace->Append("frameaddress, ")->Append(1 + psPlace->iOffset);
		return true;
	case IR65P_ArgumentAddress:
		pszPlace->Append("frameaddress, ")->Append(psPlace->iOffset + (msFrame.bFrameless ? 1 : msFrame.iArguments));
		return true;
	default:
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For a debugger (the frame model, Debugger65C64Plan.txt), after the
// prologue (AppendFramePrologue, at its body's label): the frame address
// (S before the jsr pushed its 4 byte return address) is V plus what is
// below it (a frame of its own: .dframe V, its variables from V too), or
// found by following its code (frameless, V a home or untouched); what it
// pushed is saved there (.dsaved): the caller's V, and each [$80 + W]
// unit it keeps.  A prologue the passes changed (what was kept when the
// function was written, CIR65Written::mbPrologue) is described by
// following it.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::DescribeFrame(CChars* pszCode, const char* szLabel, CIRWrittenFunction* pcWritten)
{
	CIR65Written*	pcWritten65;
	SIR65Frame*		psFrame;
	CChars			szDirectives;
	size			uiAt;
	int32			iLines;
	int32			iBelow;
	int32			iUnit;
	const char*		szEnd;

	if (!pcWritten)
	{
		return;
	}
	pcWritten65 = (CIR65Written*)pcWritten;
	psFrame = &pcWritten65->msFrame;
	uiAt = CCPP65DebugWriter::FindAfterLabel(pszCode->Text(), (pcWritten->NumEntries() > 0) ? pcWritten->GetEntry(0) : szLabel);
	if (uiAt == MAX_SIZE)
	{
		return;
	}
	szDirectives.Init();
	if (!pcWritten65->mbPrologue)
	{
		szDirectives.Append("\t\t.dframe none")->AppendNewLine();
	}
	else
	{
		//After the prologue's lines, past the marker lines among them.
		for (iLines = 0; (iLines < pcWritten65->miPrologueLines) && (pszCode->Text()[uiAt] != '\0'); )
		{
			if (!IRIsMarkerLine(pszCode->Text() + uiAt))
			{
				iLines++;
			}
			szEnd = strchr(pszCode->Text() + uiAt, '\n');
			uiAt = szEnd ? (size)(szEnd - pszCode->Text()) + 1 : pszCode->Length();
		}
		iBelow = 4;
		if (psFrame->bHomeV || !psFrame->bFrameless)
		{
			iBelow += 4;
			szDirectives.Append("\t\t.dsaved V, ")->Append(1 - iBelow)->AppendNewLine();
		}
		if (psFrame->bFrameless)
		{
			szDirectives.Append("\t\t.dframe none")->AppendNewLine();
		}
		else
		{
			iBelow += psFrame->iFrameBytes;
			szDirectives.Append("\t\t.dframe V, ")->Append(iBelow)->AppendNewLine();
			szDirectives.Append("\t\t.dbase V")->AppendNewLine();
		}
		for (iUnit = 0; iUnit < IR65_PSEUDO_UNITS; iUnit++)
		{
			if (psFrame->uiSaved & (1u << iUnit))
			{
				iBelow += 4;
				szDirectives.Append("\t\t.dsaved [")->Append(IR65_SAVED_UNIT(iUnit))->Append("], 4, ")->Append(1 - iBelow)->AppendNewLine();
			}
		}
	}
	pszCode->Insert(uiAt, &szDirectives);
	szDirectives.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//	Lreturn:
//			pul [n + W]			; in reverse
//			add S, frame
//			pul V
//			ret
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Epilogue(void)
{
	size		ui;
	size		uj;
	size		uiText;
	SIR65Stub*	psStub;
	SIR65Stub*	psSame;

	Label(miReturnLabel);
	ReturnCode();

	//Edges whose copies were moved out of the way.  Tested calls' that copy nothing share their code when they go to the
	//same block with the same bytes to remove (the tested calls of one landing): their labels are written together.
	for (ui = 0; ui < masStubs.NumElements(); ui++)
	{
		psStub = masStubs.Get(ui);
		if (psStub->bWritten)
		{
			continue;
		}
		uiText = CodeLines();
		Label(psStub->iLabel);
		if (psStub->bTested && !EdgeCopies(psStub->pcFrom, psStub->pcTo))
		{
			for (uj = ui + 1; uj < masStubs.NumElements(); uj++)
			{
				psSame = masStubs.Get(uj);
				if (psSame->bTested && !psSame->bWritten && (psSame->pcTo == psStub->pcTo) && (psSame->iRemove == psStub->iRemove) && !EdgeCopies(psSame->pcFrom, psSame->pcTo))
				{
					Label(psSame->iLabel);
					psSame->bWritten = true;
				}
			}
		}
		if (psStub->iRemove > 0)
		{
			Line(IR65M_Add, "S, ")->Append(psStub->iRemove);
		}
		Edge(psStub->pcFrom, psStub->pcTo);
		Branch(IR65M_Bra, NULL, *maiBlockLabels.Get(psStub->pcTo->muiIndex));
		mcPlaces.AddChunk(mcLiveness.Jump(psStub->pcFrom), mcLiveness.Jump(psStub->pcFrom), uiText);
	}
	masStubs.FakeSetUsedElements(0);
	TextLine("");
}


//////////////////////////////////////////////////////////////////////////
//
// Starts an instruction: uiMnemonic with szOperands, to which the caller
// may append more.  It goes into the code when the next line starts.
//
//////////////////////////////////////////////////////////////////////////
CChars* CIR65Backend::Line(uint8 uiMnemonic, const char* szOperands)
{
	Commit();
	muiPending = uiMnemonic;
	mszPending.Clear();
	if (szOperands)
	{
		mszPending.Append(szOperands);
	}
	return &mszPending;
}


//////////////////////////////////////////////////////////////////////////
//
// The instruction being written (Line) into the code, its operands
// written.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Commit(void)
{
	if (muiPending != IR65M_Unknown)
	{
		mpcWriting->AppendInstruction(muiPending, mszPending.Text());
		muiPending = IR65M_Unknown;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line of text (a label, a directive, an empty line) next.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::TextLine(const char* szText)
{
	Commit();
	mpcWriting->AppendText(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// "Ln:".
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Label(int32 iLabel)
{
	CChars	sz;

	sz.Init("L");
	sz.Append(iLabel);
	sz.Append(':');
	TextLine(sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What is written next goes into pcCode (mcHead or mcCode).
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Write(CIR65Code* pcCode)
{
	Commit();
	mpcWriting = pcCode;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines of the body written so far, for a chunk's bounds or a place
// to cut back to (CutCode).
//
//////////////////////////////////////////////////////////////////////////
size CIR65Backend::CodeLines(void)
{
	Commit();
	return mcCode.NumLines();
}


//////////////////////////////////////////////////////////////////////////
//
// What was written into the body after its first uiLines lines goes.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::CutCode(size uiLines)
{
	Commit();
	mcCode.Cut(uiLines);
}


//////////////////////////////////////////////////////////////////////////
//
// A marker line (Source's, DebugPlaceMarker's) before what is written
// next: the instruction being written is done (Commit), so the marker is
// the next line's (CIRLineMarkers).
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::MarkerLine(const char* szMarker)
{
	Commit();
	mcMarkers.Add(szMarker);
}


//////////////////////////////////////////////////////////////////////////
//
// uiMnemonic to the label Ln; szCondition is the flags it tests ("z, "),
// NULL for a bra.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Branch(uint8 uiMnemonic, const char* szCondition, int32 iLabel)
{
	Line(uiMnemonic, szCondition)->Append('L')->Append(iLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// Bytes a value of sType takes as an argument or in memory.
//
//////////////////////////////////////////////////////////////////////////
int CIR65Backend::ValueBytes(SIRType sType)
{
	return mpcModule->GetSize(sType);
}


//////////////////////////////////////////////////////////////////////////
//
// 64 bit values are worked on with the registers 64 bits wide.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::IsWide(SIRType sType)
{
	return sType.Bits() == 64;
}


//////////////////////////////////////////////////////////////////////////
//
// i8 and i16 (and i1), held zero extended.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::IsNarrow(SIRType sType)
{
	int	iBits;

	iBits = sType.IntegerBits();
	return (iBits > 0) && (iBits < 32);
}


//////////////////////////////////////////////////////////////////////////
//
// True if going from pcFrom to pcTo copies values to pcTo's phis (a phi
// that shares its home with the value it takes needs no copy).
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::HasMoves(CIRBlock* pcFrom, CIRBlock* pcTo)
{
	size			ui;
	SIRPhi*			psPhi;
	SIRPhiArgument*	psArgument;

	for (ui = 0; ui < pcTo->masPhis.NumElements(); ui++)
	{
		psPhi = pcTo->masPhis.Get(ui);
		psArgument = pcTo->FindPhiArgument(psPhi, pcFrom);
		if (psArgument && (mcPlaces.PlaceOf(psPhi->sResult)->uiKind != IR65P_None) && !mcPlaces.SamePlace(psArgument->sValue, psPhi->sResult))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// True if an instruction writes nothing: a folded ptradd, slots, argaddrs,
// args (the call pushes them) and instructions without effects whose
// results aren't used.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::Skipped(SIRInstruction* psInstruction)
{
	switch (psInstruction->uiOpcode)
	{
	case IRO_Slot:
	case IRO_ArgAddress:
	case IRO_Arg:
	case IRO_Thrown:
		return true;
	case IRO_Call:
	case IRO_Store:
		return false;
	case IRO_Load:
		if (psInstruction->uiFlags & IRF_Volatile)
		{
			return false;
		}
		break;
	}
	if (!psInstruction->sResult.IsTemporary())
	{
		return false;
	}
	return (mcPlaces.PlaceOf(psInstruction->sResult)->uiKind == IR65P_Folded) || (masTemporaries.Get(psInstruction->sResult.Index())->uiUses == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The first instruction after uiAfter (before uiEnd) that writes something
// (see Skipped); uiEnd if none does.
//
//////////////////////////////////////////////////////////////////////////
size CIR65Backend::NextWritten(CIRBlock* pcBlock, size uiAfter, size uiEnd)
{
	size	uiNext;

	for (uiNext = uiAfter + 1; (uiNext < uiEnd) && Skipped(pcBlock->masInstructions.Get(uiNext)); uiNext++)
	{
	}
	return uiNext;
}


//////////////////////////////////////////////////////////////////////////
//
// A block: its instructions and its jump.  An instruction CanFuse says
// isn't written in its turn is written by the next one written, its
// consumer (WriteInstruction), as the W65C816 back end's fused instructions
// are; the block's jump writes those left.  A comparison used only by the
// block's brif branches directly.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::Block(CIRBlock* pcBlock, CIRBlock* pcNext)
{
	size			ui;
	size			uiFirst;
	size			uiText;
	size			uiNumInstructions;
	SIRInstruction*	psFused;
	bool			bResult;

	msAvailable = IRNone();
	msInA = IRNone();
	masFused.FakeSetUsedElements(0);
	Label(*maiBlockLabels.Get(pcBlock->muiIndex));

	psFused = mcPlaces.FusedComparison(pcBlock);
	uiNumInstructions = pcBlock->masInstructions.NumElements();
	if (psFused)
	{
		uiNumInstructions--;
	}
	mbFlagsKnown = (uiNumInstructions == 0) && FlagsKnown(pcBlock, psFused);

	bResult = true;
	uiFirst = 0;
	for (ui = 0; ui < uiNumInstructions; ui++)
	{
		if (Skipped(pcBlock->masInstructions.Get(ui)) || mcFusion.CanFuse(pcBlock, ui))
		{
			//Writes nothing, or its consumer writes it.
			continue;
		}
		DebugPlaces(pcBlock, uiFirst, ui);
		uiText = CodeLines();
		bResult &= WriteInstruction(pcBlock, ui);
		mcPlaces.AddChunk(mcLiveness.Position(pcBlock, uiFirst), mcLiveness.Position(pcBlock, ui), uiText);
		uiFirst = ui + 1;
	}
	DebugPlaces(pcBlock, uiFirst, pcBlock->masInstructions.NumElements());
	uiText = CodeLines();
	bResult &= WriteFused(pcBlock, masFused.NumElements());
	NextInstruction();
	Source(psFused ? psFused->uiSource : pcBlock->msJump.uiSource);
	bResult &= Jump(pcBlock, pcNext, psFused);
	mcPlaces.AddChunk(mcLiveness.Position(pcBlock, uiFirst), mcLiveness.Jump(pcBlock), uiText);
	masFused.FakeSetUsedElements(0);
	mbFlagsKnown = false;
	if (psFused && !psFused->sType.IsFloat())
	{
		//Kept until another block compares: a block FlagsKnown allows has only this one before it.
		mpsFlags = psFused;
		mpcFlags = pcBlock;
	}
	msAvailable = IRNone();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Instruction uiIndex, the consumer of the instructions CanFuse left for it
// (masFused): the ones it writes as part of itself first (a sext its load,
// a div's partner the div, a store the operation it stores back: add
// [4 + X], 1), else each written in order and then itself.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::WriteInstruction(CIRBlock* pcBlock, size uiIndex)
{
	SIRInstruction*	psInstruction;
	SIR65Fused*		psLast;
	size			uiBefore;
	bool			bResult;

	psInstruction = pcBlock->masInstructions.Get(uiIndex);
	psLast = (masFused.NumElements() > 0) ? masFused.Get(masFused.NumElements() - 1) : NULL;
	bResult = true;
	if (psLast)
	{
		uiBefore = masFused.NumElements() - 1;
		if (psLast->uiKind == IR65FU_Extended)
		{
			bResult &= WriteFused(pcBlock, uiBefore);
			Source(psLast->psInstruction->uiSource);
			NextInstruction();
			bResult &= mcSelector.Load(pcBlock, psLast->uiIndex, psInstruction);
			masFused.FakeSetUsedElements(0);
			return bResult;
		}
		if (psLast->uiKind == IR65FU_Paired)
		{
			bResult &= WriteFused(pcBlock, uiBefore);
			Source(psLast->psInstruction->uiSource);
			NextInstruction();
			bResult &= mcSelector.Divide(psLast->psInstruction, psInstruction);
			masFused.FakeSetUsedElements(0);
			return bResult;
		}
		if ((psLast->uiKind == IR65FU_InA) && (psInstruction->uiOpcode == IRO_Store))
		{
			bResult &= WriteFused(pcBlock, uiBefore);
			Source(psLast->psInstruction->uiSource);
			NextInstruction();
			if (mcSelector.ReadModifyWrite(psLast->psInstruction, psInstruction))
			{
				masFused.FakeSetUsedElements(0);
				return bResult;
			}
			bResult &= mcSelector.Instruction(pcBlock, psLast->uiIndex);
			masFused.FakeSetUsedElements(0);
		}
		//What is left (none after an operation the store couldn't write with itself) is written, then the consumer
		//(which may read a deferred load among them).
	}
	bResult &= WriteFused(pcBlock, masFused.NumElements());
	Source(psInstruction->uiSource);
	NextInstruction();
	bResult &= mcSelector.Instruction(pcBlock, uiIndex);
	masFused.FakeSetUsedElements(0);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The first uiCount instructions CanFuse left for the consumer, in order:
// those it takes from A written, a deferred load (read later as an operand)
// nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::WriteFused(CIRBlock* pcBlock, size uiCount)
{
	size		ui;
	SIR65Fused*	psFused;
	bool		bResult;

	bResult = true;
	for (ui = 0; ui < uiCount; ui++)
	{
		psFused = masFused.Get(ui);
		Source(psFused->psInstruction->uiSource);
		if (psFused->uiKind == IR65FU_InA)
		{
			NextInstruction();
			bResult &= mcSelector.Instruction(pcBlock, psFused->uiIndex);
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Before an instruction is written: what the one before left in A is what
// A holds as it starts.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::NextInstruction(void)
{
	msAvailable = msInA;
	msInA = IRNone();
}


//////////////////////////////////////////////////////////////////////////
//
// Branches to iLabel when a brif's condition is bJumpIf: psFused's compare
// if it has one, else the condition tested against 0.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::BranchOn(SIRInstruction* psFused, SIRReference sCondition, bool bJumpIf, int32 iLabel)
{
	if (psFused)
	{
		return mcSelector.Compare(psFused, bJumpIf, iLabel);
	}
	TestZero(sCondition);
	Branch(bJumpIf ? IR65M_Brac : IR65M_Bras, "z, ", iLabel);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if pcBlock (without phis) is only entered by pcFrom's jump, with no
// copies on the way, so it starts with the flags pcFrom left.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::EnteredOnlyFrom(CIRBlock* pcBlock, CIRBlock* pcFrom)
{
	return (pcBlock->masPhis.NumElements() == 0) && (pcBlock->mapcPredecessors.NumElements() == 1) && (pcBlock->mapcPredecessors.GetPtr(0) == pcFrom) && !HasMoves(pcFrom, pcBlock);
}


//////////////////////////////////////////////////////////////////////////
//
// True if sValue is the constant 0.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::IsZero(SIRReference sValue)
{
	return sValue.IsConstant() && (mpcFunction->GetConstant(sValue)->ulliBits == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// True if the flags pcBlock is entered with already give psFused, an eq or
// ne whose block has nothing else in it: its only predecessor's jump
// compared the same operands (cmp leaves z set when they are equal) and
// nothing was copied on the way.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::FlagsKnown(CIRBlock* pcBlock, SIRInstruction* psFused)
{
	if ((psFused == NULL) || (mpsFlags == NULL) || ((psFused->uiOpcode != IRO_Eq) && (psFused->uiOpcode != IRO_Ne)) || !psFused->sType.Equals(mpsFlags->sType) || !EnteredOnlyFrom(pcBlock, mpcFlags))
	{
		return false;
	}
	return SameOperands(psFused, mpsFlags);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the edge from pcFrom to pcTo copies anything (Edge): a phi of
// pcTo's whose value from pcFrom isn't in its place already.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::EdgeCopies(CIRBlock* pcFrom, CIRBlock* pcTo)
{
	size			ui;
	SIRPhi*			psPhi;
	SIRPhiArgument*	psArgument;

	for (ui = 0; ui < pcTo->masPhis.NumElements(); ui++)
	{
		psPhi = pcTo->masPhis.Get(ui);
		psArgument = pcTo->FindPhiArgument(psPhi, pcFrom);
		if (!psArgument || ((mcPlaces.PlaceOf(psPhi->sResult)->uiKind != IR65P_None) && !mcPlaces.SamePlace(psArgument->sValue, psPhi->sResult)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The copies pcTo's phis need from pcFrom, as one parallel copy
// (ParallelCopy): a cycle is broken through B.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Edge(CIRBlock* pcFrom, CIRBlock* pcTo)
{
	size			ui;
	SIRPhi*			psPhi;
	SIRPhiArgument*	psArgument;
	SIRCopy*		psCopy;
	SIRCopyStep*	psStep;

	masCopies.FakeSetUsedElements(0);
	for (ui = 0; ui < pcTo->masPhis.NumElements(); ui++)
	{
		psPhi = pcTo->masPhis.Get(ui);
		psArgument = pcTo->FindPhiArgument(psPhi, pcFrom);
		if (psArgument == NULL)
		{
			Error("Phi has no argument for a predecessor.");
			continue;
		}
		if ((mcPlaces.PlaceOf(psPhi->sResult)->uiKind == IR65P_None) || mcPlaces.SamePlace(psArgument->sValue, psPhi->sResult))
		{
			continue;
		}
		psCopy = masCopies.Add();
		psCopy->sDestination = psPhi->sResult;
		psCopy->sSource = psArgument->sValue;
		psCopy->sType = psPhi->sType;
		psCopy->bSaved = false;
	}

	ParallelCopy(&masCopies, &masCopySteps);
	for (ui = 0; ui < masCopySteps.NumElements(); ui++)
	{
		psStep = masCopySteps.Get(ui);
		if (psStep->bSave)
		{
			mcSelector.LoadValue(psStep->sSource, "B", IR65E_Zero);
		}
		else
		{
			Move(psStep->sDestination, psStep->sSource, psStep->sType, psStep->bSaved);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// True if writing sDestination's place changes sSource's (ParallelCopy).
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::CopyOverlaps(SIRReference sSource, SIRReference sDestination)
{
	return sSource.IsTemporary() && mcPlaces.Overlaps(mcPlaces.PlaceOf(sSource), mcPlaces.PlaceOf(sDestination));
}


//////////////////////////////////////////////////////////////////////////
//
// True if the two values are in one home (ParallelCopy).
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::CopySamePlace(SIRReference sValue1, SIRReference sValue2)
{
	return mcPlaces.SamePlace(sValue1, sValue2);
}


//////////////////////////////////////////////////////////////////////////
//
// One phi copy: into a register, from a register or a small constant
// straight to memory, otherwise through A (or from B, for a cycle).
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::Move(SIRReference sDestination, SIRReference sSource, SIRType sType, bool bFromB)
{
	SIR65Place*	psDestination;
	CChars*		psz;

	psDestination = mcPlaces.PlaceOf(sDestination);
	if (bFromB)
	{
		mcSelector.StorePlace(psDestination, sType, "B");
	}
	else if (psDestination->uiKind == IR65P_Register)
	{
		mcSelector.LoadValue(sSource, mcPlaces.RegisterName(psDestination), IR65E_Zero);
	}
	else if (mcPlaces.InRegister(sSource) && !IsWide(sType))
	{
		mcSelector.StorePlace(psDestination, sType, mcPlaces.RegisterName(mcPlaces.PlaceOf(sSource)));
	}
	else if (mcSelector.SmallImmediate(sSource, -8, 8))
	{
		psz = Line(IR65M_Cpy);
		mcSelector.AppendPlace(psz, psDestination);
		psz->Append(", ");
		mcSelector.AppendImmediate(psz, sSource, IR65E_Zero);
	}
	else
	{
		mcSelector.LoadValue(sSource, "A", IR65E_Zero);
		mcSelector.StorePlace(psDestination, sType, "A");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Sets z from a value: cmp with 0 where it is kept, or in A.
//
//////////////////////////////////////////////////////////////////////////
void CIR65Backend::TestZero(SIRReference sValue)
{
	CChars*		psz;
	SIR65Place*	psPlace;

	if (sValue.IsTemporary() && !mcPlaces.IsInA(sValue))
	{
		psPlace = mcPlaces.PlaceOf(sValue);
		if ((psPlace->uiKind == IR65P_Register) || (psPlace->uiKind == IR65P_Pseudo))
		{
			psz = Line(IR65M_Cmp);
			mcSelector.AppendPlace(psz, psPlace);
			psz->Append(", 0");
			return;
		}
	}
	mcSelector.LoadValue(sValue, "A", IR65E_Zero);
	Line(IR65M_Cmp, "A, 0");
}


//////////////////////////////////////////////////////////////////////////
//
// The block's jump.  A branch tests its condition (or does psFused's
// comparison) and goes to the else block, a target's phis getting their
// values on the way; the then block is fallen through to when it is next.
//
//////////////////////////////////////////////////////////////////////////
bool CIR65Backend::Jump(CIRBlock* pcBlock, CIRBlock* pcNext, SIRInstruction* psFused)
{
	SIRJump*	psJump;
	int32		iElse;
	bool		bResult;
	bool		bThenMoves;
	bool		bElseMoves;
	SIR65Stub*	psStub;

	psJump = &pcBlock->msJump;
	bResult = true;
	switch (psJump->uiKind)
	{
	case IRJ_Jump:
		Edge(pcBlock, psJump->pcThen);
		if (psJump->pcThen != pcNext)
		{
			Branch(IR65M_Bra, NULL, *maiBlockLabels.Get(psJump->pcThen->muiIndex));
		}
		break;

	case IRJ_Branch:
		if ((pcBlock->masInstructions.NumElements() > 0) && (pcBlock->masInstructions.Tail()->uiOpcode == IRO_Thrown) && pcBlock->masInstructions.Tail()->sResult.Equals(psJump->sArgument))
		{
			//A tested call (IsolateThrowns: a thrown is always this): the call branched on the carry to the code for the
			//way that threw, which is after the function's ret (CIR65Calls::Call).  This is the way that didn't.
			Edge(pcBlock, psJump->pcElse);
			if (psJump->pcElse != pcNext)
			{
				Branch(IR65M_Bra, NULL, *maiBlockLabels.Get(psJump->pcElse->muiIndex));
			}
			break;
		}
		bThenMoves = HasMoves(pcBlock, psJump->pcThen);
		bElseMoves = HasMoves(pcBlock, psJump->pcElse);
		if ((psJump->pcElse == pcNext) && (psJump->pcThen != pcNext) && bThenMoves && !bElseMoves)
		{
			//The then edge's copies go after the function's ret (a loop that goes round when the test is true).
			psStub = masStubs.Add();
			psStub->iLabel = NewLabel();
			psStub->pcFrom = pcBlock;
			psStub->pcTo = psJump->pcThen;
			psStub->iRemove = 0;
			psStub->bTested = false;
			psStub->bWritten = false;
			bResult = BranchOn(psFused, psJump->sArgument, true, psStub->iLabel);
			break;
		}
		if ((psJump->pcElse == pcNext) && (psJump->pcThen != pcNext) && !bThenMoves)
		{
			//Branch to the then block, fall through to the else block.
			bResult = BranchOn(psFused, psJump->sArgument, true, *maiBlockLabels.Get(psJump->pcThen->muiIndex));
			Edge(pcBlock, psJump->pcElse);
			break;
		}
		iElse = bElseMoves ? NewLabel() : *maiBlockLabels.Get(psJump->pcElse->muiIndex);
		bResult = BranchOn(psFused, psJump->sArgument, false, iElse);
		Edge(pcBlock, psJump->pcThen);
		if ((psJump->pcThen != pcNext) || bElseMoves)
		{
			Branch(IR65M_Bra, NULL, *maiBlockLabels.Get(psJump->pcThen->muiIndex));
		}
		if (bElseMoves)
		{
			Label(iElse);
			Edge(pcBlock, psJump->pcElse);
			Branch(IR65M_Bra, NULL, *maiBlockLabels.Get(psJump->pcElse->muiIndex));
		}
		break;

	case IRJ_Return:
		if (!psJump->sType.IsNone())
		{
			mcSelector.LoadValue(psJump->sArgument, "A", IR65E_Zero);
		}
		if (pcNext != NULL)
		{
			if (!mpcOptions->PrefersSize() && (ReturnInstructions() <= IR65_INLINE_RETURN))
			{
				//A short epilogue is written here rather than jumped to (for speed: it costs code).
				ReturnCode();
			}
			else
			{
				Branch(IR65M_Bra, NULL, miReturnLabel);
			}
		}
		break;

	case IRJ_Unreachable:
		Line(IR65M_Stp);
		break;

	case IRJ_Throw:
		//The function's exit with the carry set: the caller's thrown.
		ReturnCode(true);
		break;

	default:
		return Error("Block has no jump.");
	}
	return bResult;
}
