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
#include "BaseLib/Logger.h"
#include <stdlib.h>
#include <string.h>
#include "AsmProfileCounter.h"


#define ASM_PROFILE_BANK_SIZE		0x10000
#define ASM_PROFILE_MOST_ITEMS		0x1000000		//More functions, lines, callers or nodes than this in what was read is a fault.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileProgram::Init(void)
{
	masFunctions.Init();
	masEntries.Init();
	masLines.Init();
	msCode.uiStart = 0;
	msCode.uiEnd = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileProgram::Kill(void)
{
	masLines.Kill();
	masEntries.Kill();
	masFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function (its index) whose code uiAddress is in, or
// ASM_PROFILE_NO_FUNCTION.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmProfileProgram::Find(uint32 uiAddress)
{
	size	uiLow;
	size	uiHigh;
	size	uiMiddle;

	uiLow = 0;
	uiHigh = masFunctions.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		if (masFunctions.Get(uiMiddle)->uiEnd <= uiAddress)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	if ((uiLow < masFunctions.NumElements()) && (masFunctions.Get(uiLow)->uiStart <= uiAddress))
	{
		return (uint32)uiLow;
	}
	return ASM_PROFILE_NO_FUNCTION;
}


//////////////////////////////////////////////////////////////////////////
//
// The program moved by uiOffset (loaded there, not where it was linked):
// every address in it.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileProgram::Move(uint32 uiOffset)
{
	size	ui;

	for (ui = 0; ui < masFunctions.NumElements(); ui++)
	{
		masFunctions.Get(ui)->uiStart += uiOffset;
		masFunctions.Get(ui)->uiEnd += uiOffset;
	}
	for (ui = 0; ui < masEntries.NumElements(); ui++)
	{
		masEntries.Get(ui)->uiAddress += uiOffset;
	}
	for (ui = 0; ui < masLines.NumElements(); ui++)
	{
		masLines.Get(ui)->uiAddress += uiOffset;
	}
	if (msCode.uiEnd != 0)
	{
		msCode.uiStart += uiOffset;
		msCode.uiEnd += uiOffset;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each list's count, then its items, field by field; then the code's
// range.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfileProgram::Write(CFileWriter* pcFile)
{
	SAsmProfileRange*		psRange;
	SAsmProfileEntry*		psEntry;
	SAsmProfileLineStart*	psLine;
	size					ui;
	bool					bResult;

	bResult = pcFile->WriteInt32((uint32)masFunctions.NumElements());
	for (ui = 0; bResult && (ui < masFunctions.NumElements()); ui++)
	{
		psRange = masFunctions.Get(ui);
		bResult = pcFile->WriteInt32(psRange->uiStart) && pcFile->WriteInt32(psRange->uiEnd);
	}
	bResult = bResult && pcFile->WriteInt32((uint32)masEntries.NumElements());
	for (ui = 0; bResult && (ui < masEntries.NumElements()); ui++)
	{
		psEntry = masEntries.Get(ui);
		bResult = pcFile->WriteInt32(psEntry->uiAddress) && pcFile->WriteInt32(psEntry->uiKind);
	}
	bResult = bResult && pcFile->WriteInt32((uint32)masLines.NumElements());
	for (ui = 0; bResult && (ui < masLines.NumElements()); ui++)
	{
		psLine = masLines.Get(ui);
		bResult = pcFile->WriteInt32(psLine->uiAddress) && pcFile->WriteInt32(psLine->uiCounted);
	}
	return bResult && pcFile->WriteInt32(msCode.uiStart) && pcFile->WriteInt32(msCode.uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// As Write wrote it, added to what is here (an empty program).  False if
// it is cut short or its counts are too big.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfileProgram::Read(CFileReader* pcFile)
{
	SAsmProfileRange*		psRange;
	SAsmProfileEntry*		psEntry;
	SAsmProfileLineStart*	psLine;
	uint32					uiCount;
	uint32					ui;
	bool					bResult;

	bResult = pcFile->ReadInt32(&uiCount) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psRange = masFunctions.Add();
		bResult = pcFile->ReadInt32(&psRange->uiStart) && pcFile->ReadInt32(&psRange->uiEnd);
	}
	bResult = bResult && pcFile->ReadInt32(&uiCount) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psEntry = masEntries.Add();
		bResult = pcFile->ReadInt32(&psEntry->uiAddress) && pcFile->ReadInt32(&psEntry->uiKind);
	}
	bResult = bResult && pcFile->ReadInt32(&uiCount) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psLine = masLines.Add();
		bResult = pcFile->ReadInt32(&psLine->uiAddress) && pcFile->ReadInt32(&psLine->uiCounted);
	}
	return bResult && pcFile->ReadInt32(&msCode.uiStart) && pcFile->ReadInt32(&msCode.uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounts::Init(void)
{
	Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing counted yet of a program's functions and lines: the call tree
// its root alone.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounts::Init(size uiFunctions, size uiLines)
{
	SAsmProfileNode*	psRoot;

	mulliCycles = 0;
	masFunctions.Init();
	masFunctions.GrowToAtLeastNumElements(uiFunctions, true, 0);
	masLines.Init();
	masLines.GrowToAtLeastNumElements(uiLines, true, 0);
	masCallers.Init();
	masNodes.Init();
	psRoot = masNodes.Add();
	if (psRoot == NULL)
	{
		gcLogger.Error2(__METHOD__, " Cannot add the call tree's root.", NULL);
		return;
	}
	memset(psRoot, 0, sizeof(SAsmProfileNode));
	psRoot->uiFunction = ASM_PROFILE_NO_FUNCTION;
	psRoot->iParent = -1;
	psRoot->iFirstChild = -1;
	psRoot->iNext = -1;
	psRoot->iLastFound = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounts::Kill(void)
{
	masNodes.Kill();
	masCallers.Kill();
	masLines.Kill();
	masFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The cycles, then each list's count and its items, field by field (the
// tree's links but each node's parent left out).
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfileCounts::Write(CFileWriter* pcFile)
{
	SAsmProfileFunctionCounts*		psFunction;
	SAsmLineProfile*				psLine;
	SAsmProfileCaller*				psCaller;
	SAsmProfileNode*				psNode;
	size							ui;
	bool							bResult;

	bResult = pcFile->WriteInt64(mulliCycles) && pcFile->WriteInt32((uint32)masFunctions.NumElements());
	for (ui = 0; bResult && (ui < masFunctions.NumElements()); ui++)
	{
		psFunction = masFunctions.Get(ui);
		bResult = pcFile->WriteInt64(psFunction->ulliCalls) && pcFile->WriteInt64(psFunction->ulliDirectPage) && pcFile->WriteInt64(psFunction->ulliTotalCycles) && pcFile->WriteInt32(psFunction->uiRecursive);
	}
	bResult = bResult && pcFile->WriteInt32((uint32)masLines.NumElements());
	for (ui = 0; bResult && (ui < masLines.NumElements()); ui++)
	{
		psLine = masLines.Get(ui);
		bResult = pcFile->WriteInt64(psLine->ulliEntries) && pcFile->WriteInt64(psLine->ulliInstructions) && pcFile->WriteInt64(psLine->ulliCycles) && pcFile->WriteInt64(psLine->ulliRuntimeCycles);
	}
	bResult = bResult && pcFile->WriteInt32((uint32)masCallers.NumElements());
	for (ui = 0; bResult && (ui < masCallers.NumElements()); ui++)
	{
		psCaller = masCallers.Get(ui);
		bResult = pcFile->WriteInt32(psCaller->uiFunction) && pcFile->WriteInt32(psCaller->uiLine) && pcFile->WriteInt64(psCaller->ulliCalls) && pcFile->WriteInt64(psCaller->ulliCycles);
	}
	bResult = bResult && pcFile->WriteInt32((uint32)masNodes.NumElements());
	for (ui = 0; bResult && (ui < masNodes.NumElements()); ui++)
	{
		psNode = masNodes.Get(ui);
		bResult = pcFile->WriteInt32(psNode->uiFunction) && pcFile->WriteInt32(psNode->iParent) && pcFile->WriteInt64(psNode->ulliCalls) && pcFile->WriteInt64(psNode->ulliCycles) && pcFile->WriteInt64(psNode->ulliOwnCycles);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// As Write wrote it, in place of what is here.  False if it is cut short,
// too big, or a node's parent isn't before it.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfileCounts::Read(CFileReader* pcFile)
{
	SAsmProfileFunctionCounts*		psFunction;
	SAsmLineProfile*				psLine;
	SAsmProfileCaller*				psCaller;
	SAsmProfileNode*				psNode;
	uint32							uiCount;
	uint32							ui;
	bool							bResult;

	masFunctions.ReInit();
	masLines.ReInit();
	masCallers.ReInit();
	masNodes.ReInit();
	bResult = pcFile->ReadInt64(&mulliCycles) && pcFile->ReadInt32(&uiCount) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psFunction = masFunctions.Add();
		bResult = pcFile->ReadInt64(&psFunction->ulliCalls) && pcFile->ReadInt64(&psFunction->ulliDirectPage) && pcFile->ReadInt64(&psFunction->ulliTotalCycles) && pcFile->ReadInt32(&psFunction->uiRecursive);
	}
	bResult = bResult && pcFile->ReadInt32(&uiCount) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psLine = masLines.Add();
		bResult = pcFile->ReadInt64(&psLine->ulliEntries) && pcFile->ReadInt64(&psLine->ulliInstructions) && pcFile->ReadInt64(&psLine->ulliCycles) && pcFile->ReadInt64(&psLine->ulliRuntimeCycles);
	}
	bResult = bResult && pcFile->ReadInt32(&uiCount) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psCaller = masCallers.Add();
		psCaller->iNext = -1;
		bResult = pcFile->ReadInt32(&psCaller->uiFunction) && pcFile->ReadInt32(&psCaller->uiLine) && pcFile->ReadInt64(&psCaller->ulliCalls) && pcFile->ReadInt64(&psCaller->ulliCycles);
	}
	bResult = bResult && pcFile->ReadInt32(&uiCount) && (uiCount >= 1) && (uiCount <= ASM_PROFILE_MOST_ITEMS);
	for (ui = 0; bResult && (ui < uiCount); ui++)
	{
		psNode = masNodes.Add();
		memset(psNode, 0, sizeof(SAsmProfileNode));
		psNode->iFirstChild = -1;
		psNode->iNext = -1;
		psNode->iLastFound = -1;
		bResult = pcFile->ReadInt32(&psNode->uiFunction) && pcFile->ReadInt32(&psNode->iParent) && pcFile->ReadInt64(&psNode->ulliCalls) && pcFile->ReadInt64(&psNode->ulliCycles) && pcFile->ReadInt64(&psNode->ulliOwnCycles);
		bResult = bResult && ((ui == 0) ? (psNode->iParent == -1) : ((psNode->iParent >= 0) && ((uint32)psNode->iParent < ui)));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the counts are of pcProgram: as many functions and lines, and
// every caller's and node's function and line one of its.
//
//////////////////////////////////////////////////////////////////////////
bool CAsmProfileCounts::Fits(CAsmProfileProgram* pcProgram)
{
	SAsmProfileCaller*		psCaller;
	SAsmProfileNode*		psNode;
	size					ui;

	if ((masFunctions.NumElements() != pcProgram->masFunctions.NumElements()) || (masLines.NumElements() != pcProgram->masLines.NumElements()) || (masNodes.NumElements() == 0))
	{
		return false;
	}
	for (ui = 0; ui < masCallers.NumElements(); ui++)
	{
		psCaller = masCallers.Get(ui);
		if ((psCaller->uiFunction >= masFunctions.NumElements()) || (psCaller->uiLine >= masLines.NumElements()))
		{
			return false;
		}
	}
	for (ui = 1; ui < masNodes.NumElements(); ui++)
	{
		psNode = masNodes.Get(ui);
		if ((psNode->uiFunction >= masFunctions.NumElements()) || (psNode->iParent < 0) || ((size)psNode->iParent >= ui))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Ready to count a run of pcProgram into pcCounts (made for it: Init with
// its functions and lines).
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounter::Init(CAsmProfileProgram* pcProgram, CAsmProfileCounts* pcCounts)
{
	SAsmProfileRange*		psFunction;
	SAsmProfileEntry*		psEntry;
	SAsmProfileLineStart*	psLine;
	uint32					uiStart;
	uint32					uiEnd;
	uint32					uiAddress;
	uint32*					puiBank;
	size					ui;

	mpcProgram = pcProgram;
	mpcCounts = pcCounts;

	mauiStarts = (uint8*)malloc(ASM_PROFILE_ADDRESSES);
	memset(mauiStarts, 0, ASM_PROFILE_ADDRESSES);
	for (ui = 0; ui < pcProgram->masFunctions.NumElements(); ui++)
	{
		psFunction = pcProgram->masFunctions.Get(ui);
		mauiStarts[psFunction->uiStart & (ASM_PROFILE_ADDRESSES - 1)] = ASM_PROFILE_START;
	}
	for (ui = 0; ui < pcProgram->masEntries.NumElements(); ui++)
	{
		psEntry = pcProgram->masEntries.Get(ui);
		mauiStarts[psEntry->uiAddress & (ASM_PROFILE_ADDRESSES - 1)] = (uint8)psEntry->uiKind;
	}

	//Each address's line: the lines' code runs from their address to the next line's.
	memset(mapuiBanks, 0, sizeof(mapuiBanks));
	for (ui = 0; ui < pcProgram->masLines.NumElements(); ui++)
	{
		psLine = pcProgram->masLines.Get(ui);
		uiStart = psLine->uiAddress & (ASM_PROFILE_ADDRESSES - 1);
		uiEnd = (ui + 1 < pcProgram->masLines.NumElements()) ? (pcProgram->masLines.Get(ui + 1)->uiAddress & (ASM_PROFILE_ADDRESSES - 1)) : uiStart;
		for (uiAddress = uiStart; psLine->uiCounted && (uiAddress < uiEnd); uiAddress++)
		{
			puiBank = mapuiBanks[uiAddress / ASM_PROFILE_BANK_SIZE];
			if (!puiBank)
			{
				puiBank = (uint32*)malloc(ASM_PROFILE_BANK_SIZE * sizeof(uint32));
				memset(puiBank, 0xFF, ASM_PROFILE_BANK_SIZE * sizeof(uint32));
				mapuiBanks[uiAddress / ASM_PROFILE_BANK_SIZE] = puiBank;
			}
			puiBank[uiAddress % ASM_PROFILE_BANK_SIZE] = (uint32)ui;
		}
	}

	mauiDirectPageOwners = (uint32*)malloc(0x10000 * sizeof(uint32));
	memset(mauiDirectPageOwners, 0xFF, 0x10000 * sizeof(uint32));
	masCalls.Init();
	maiFirstCallers.Init();
	maiFirstCallers.GrowToAtLeastNumElements(pcProgram->masFunctions.NumElements() + 1, true, -1);
	mbPreviousCall = true;
	muiPreviousAddress = ASM_PROFILE_ADDRESSES;
	muiLastLine = ASM_PROFILE_NO_LINE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounter::Kill(void)
{
	size	ui;

	maiFirstCallers.Kill();
	for (ui = 0; ui < ASM_PROFILE_BANKS; ui++)
	{
		if (mapuiBanks[ui])
		{
			free(mapuiBanks[ui]);
		}
	}
	masCalls.Kill();
	free(mauiDirectPageOwners);
	free(mauiStarts);
}


//////////////////////////////////////////////////////////////////////////
//
// The function (its index in the program) whose code uiAddress is in, or
// ASM_PROFILE_NO_FUNCTION.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmProfileCounter::Find(uint32 uiAddress)
{
	return mpcProgram->Find(uiAddress);
}


//////////////////////////////////////////////////////////////////////////
//
// The call tree's node for calls of uiFunction from uiParent's, added if
// there is none.  The last found is tried first, as a function's calls of
// another often come together.
//
//////////////////////////////////////////////////////////////////////////
uint32 CAsmProfileCounter::TreeChild(uint32 uiParent, uint32 uiFunction)
{
	CArrayTemplate<SAsmProfileNode>*	pasNodes;
	SAsmProfileNode*					psParent;
	SAsmProfileNode*					psNode;
	int32								iChild;
	uint32								uiNode;

	pasNodes = &mpcCounts->masNodes;
	psParent = pasNodes->Get(uiParent);
	if ((psParent->iLastFound >= 0) && (pasNodes->Get((size)psParent->iLastFound)->uiFunction == uiFunction))
	{
		return (uint32)psParent->iLastFound;
	}
	for (iChild = psParent->iFirstChild; iChild >= 0; iChild = psNode->iNext)
	{
		psNode = pasNodes->Get((size)iChild);
		if (psNode->uiFunction == uiFunction)
		{
			psParent->iLastFound = iChild;
			return (uint32)iChild;
		}
	}
	uiNode = (uint32)pasNodes->NumElements();
	psNode = pasNodes->Add();
	memset(psNode, 0, sizeof(SAsmProfileNode));
	psNode->uiFunction = uiFunction;
	psNode->iParent = (int32)uiParent;
	psNode->iFirstChild = -1;
	psNode->iLastFound = -1;
	psParent = pasNodes->Get(uiParent);
	psNode->iNext = psParent->iFirstChild;
	psParent->iFirstChild = (int32)uiNode;
	psParent->iLastFound = (int32)uiNode;
	return uiNode;
}


//////////////////////////////////////////////////////////////////////////
//
// A call is over: its cycles go to its function's and its call tree
// node's (EndCallTotals) and to its function's call site (the line it was
// called from).
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounter::EndCall(SAsmProfileCall* psCall)
{
	SAsmProfileCaller*		psCaller;
	int32					iCaller;
	int32*					piFirst;

	EndCallTotals(psCall);
	if (psCall->uiCallerLine == ASM_PROFILE_NO_LINE)
	{
		return;
	}
	piFirst = maiFirstCallers.Get(psCall->uiFunction);
	psCaller = NULL;  //Always set below; the compiler can't see that a loop that ends with iCaller >= 0 set it.
	for (iCaller = *piFirst; iCaller >= 0; iCaller = psCaller->iNext)
	{
		psCaller = mpcCounts->masCallers.Get((size)iCaller);
		if (psCaller->uiLine == psCall->uiCallerLine)
		{
			break;
		}
	}
	if (iCaller < 0)
	{
		psCaller = mpcCounts->masCallers.Add();
		psCaller->uiFunction = psCall->uiFunction;
		psCaller->uiLine = psCall->uiCallerLine;
		psCaller->iNext = *piFirst;
		psCaller->ulliCalls = 0;
		psCaller->ulliCycles = 0;
		*piFirst = (int32)(mpcCounts->masCallers.NumElements() - 1);
	}
	psCaller->ulliCalls++;
	psCaller->ulliCycles += mpcCounts->mulliCycles - psCall->ulliStart;
}


//////////////////////////////////////////////////////////////////////////
//
// A call is over, or the run is with it still running: its cycles, with
// everything it called, go to its function's and its node's, unless it was
// made while its function was already running (they are in the call it
// was made in).
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounter::EndCallTotals(SAsmProfileCall* psCall)
{
	uint64	ulliCycles;

	if (psCall->bOuter)
	{
		ulliCycles = mpcCounts->mulliCycles - psCall->ulliStart;
		mpcCounts->masFunctions.Get(psCall->uiFunction)->ulliTotalCycles += ulliCycles;
		mpcCounts->masNodes.Get(psCall->uiNode)->ulliCycles += ulliCycles;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Counts one instruction run (psStep).  A call is getting to the start of
// a function by a call or a jump; the calls being run are kept by S, so
// those entered below S are over after a return, and before a call at or
// above where they were entered.  An access through the frame register
// (the W65C816's direct page; the 65C64 has none) is counted for the
// function that last set it to its value (tcd): runtime routines run on
// their caller's frame.  Each instruction's cycles go to its source line
// (a line of no code's, a runtime routine's, to the last line run).  Each
// call is a node of the call tree, under its caller's, or the node it is
// already running in if it is; each instruction's cycles are the own
// cycles of the node of the call it is run in.  A step outside the
// program's code range, if it has one, isn't counted (the kernal round a
// driver): a call from it starts a call of the program's, and code of no
// line run after it isn't the last line's (that line didn't call it).
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounter::Record(SAsmProfileStep* psStep)
{
	SAsmProfileCall*				psCall;
	SAsmProfileCall*				psRunning;
	SAsmProfileFunctionCounts*		psFunction;
	SAsmLineProfile*				psLine;
	uint32							uiAddress;
	uint32							uiFunction;
	uint32							uiOwner;
	uint32							uiLine;
	uint32							uiNode;
	uint32*							puiBank;
	size							ui;

	uiAddress = psStep->uiAddress & (ASM_PROFILE_ADDRESSES - 1);
	if ((mpcProgram->msCode.uiEnd != 0) && ((uiAddress < mpcProgram->msCode.uiStart) || (uiAddress >= mpcProgram->msCode.uiEnd)))
	{
		mbPreviousCall = psStep->bCall;
		muiPreviousAddress = ASM_PROFILE_ADDRESSES;
		muiLastLine = ASM_PROFILE_NO_LINE;
		return;
	}
	//A register entry called by its function's stack argument stub (before it) is the same call.
	if (mauiStarts[uiAddress] && mbPreviousCall &&
		!((mauiStarts[uiAddress] == ASM_PROFILE_REGISTER_ENTRY) && (muiPreviousAddress < uiAddress) && (Find(muiPreviousAddress) == Find(uiAddress))))
	{
		//A call: those that have returned are above S.
		while ((masCalls.NumElements() > 0) && (masCalls.Tail()->uiS <= psStep->uiS))
		{
			EndCall(masCalls.Tail());
			masCalls.RemoveTail();
		}
		uiFunction = Find(uiAddress);
		psFunction = mpcCounts->masFunctions.Get(uiFunction);
		psFunction->ulliCalls++;
		psRunning = NULL;
		for (ui = 0; ui < masCalls.NumElements(); ui++)
		{
			if (masCalls.Get(ui)->uiFunction == uiFunction)
			{
				psFunction->uiRecursive = 1;
				psRunning = masCalls.Get(ui);
				break;
			}
		}
		if (psRunning)
		{
			uiNode = psRunning->uiNode;
		}
		else
		{
			uiNode = TreeChild((masCalls.NumElements() > 0) ? masCalls.Tail()->uiNode : 0, uiFunction);
		}
		mpcCounts->masNodes.Get(uiNode)->ulliCalls++;
		psCall = masCalls.Add();
		psCall->uiS = psStep->uiS;
		psCall->uiFunction = uiFunction;
		psCall->ulliStart = mpcCounts->mulliCycles;
		psCall->uiCallerLine = muiLastLine;
		psCall->uiNode = uiNode;
		psCall->bOuter = (psRunning == NULL);
	}
	if (psStep->bFrameOperand)
	{
		uiOwner = mauiDirectPageOwners[psStep->uiFrame];
		if (uiOwner == ASM_PROFILE_NO_FUNCTION)
		{
			uiOwner = Find(uiAddress);
		}
		if (uiOwner != ASM_PROFILE_NO_FUNCTION)
		{
			mpcCounts->masFunctions.Get(uiOwner)->ulliDirectPage++;
		}
	}
	mbPreviousCall = psStep->bCall;
	puiBank = mapuiBanks[uiAddress / ASM_PROFILE_BANK_SIZE];
	uiLine = puiBank ? puiBank[uiAddress % ASM_PROFILE_BANK_SIZE] : ASM_PROFILE_NO_LINE;
	if (uiLine != ASM_PROFILE_NO_LINE)
	{
		psLine = mpcCounts->masLines.Get(uiLine);
		psLine->ulliInstructions++;
		if (uiAddress == (mpcProgram->masLines.Get(uiLine)->uiAddress & (ASM_PROFILE_ADDRESSES - 1)))
		{
			psLine->ulliEntries++;
		}
		psLine->ulliCycles += psStep->uiCycles;
		muiLastLine = uiLine;
	}
	else if (muiLastLine != ASM_PROFILE_NO_LINE)
	{
		//Code with no line (a runtime routine) is the last line's.
		mpcCounts->masLines.Get(muiLastLine)->ulliRuntimeCycles += psStep->uiCycles;
	}
	mpcCounts->masNodes.Get((masCalls.NumElements() > 0) ? masCalls.Tail()->uiNode : 0)->ulliOwnCycles += psStep->uiCycles;
	mpcCounts->mulliCycles += psStep->uiCycles;
	muiPreviousAddress = uiAddress;
	if (psStep->bReturn)
	{
		//A return: the calls entered below S now are over.
		while ((masCalls.NumElements() > 0) && (masCalls.Tail()->uiS < psStep->uiSAfter))
		{
			EndCall(masCalls.Tail());
			masCalls.RemoveTail();
		}
	}
	if (psStep->bSetsFrame)
	{
		//tcd: this function's frame.
		mauiDirectPageOwners[psStep->uiFrameAfter] = Find(uiAddress);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The run is over: calls still running (the program stopped in them) give
// their cycles so far to their functions' and their nodes' totals, not to
// their call sites.
//
//////////////////////////////////////////////////////////////////////////
void CAsmProfileCounter::End(void)
{
	size	ui;

	for (ui = masCalls.NumElements(); ui > 0; ui--)
	{
		EndCallTotals(masCalls.Get(ui - 1));
	}
	masCalls.ReInit();
}
