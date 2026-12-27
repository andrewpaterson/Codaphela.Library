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
#include "IRBackend.h"
#include "IRTailCalls.h"


//////////////////////////////////////////////////////////////////////////
//
// piLabels is the counter labels are numbered from (the generator's).
// Function sections have no options until a back end sets them.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::InitBackend(CIRModule* pcModule, int* piLabels, CMallocator* pcMallocator)
{
	mpcOptions = GetDefaultCPPCompileOptions();
	mpcModule = pcModule;
	mpiLabels = piLabels;
	mpcFunction = NULL;
	mpszOut = NULL;
	muiSource = 0;
	mbSourceMarkers = false;
	mcMarkers.Init();
	mcDebugPlaces.Init();
	mbDebugPlaces = false;
	maszDebugPlaces.Init();
	masDebugValues.Init();
	mpcErrors = NULL;
	mbResult = true;
	mbPastLimit = false;
	maiBlockLabels.Init();
	maszRuntime.Init(pcMallocator);
	mbTailCalls = false;
	maszTailCallees.Init(pcMallocator);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::Kill(void)
{
	maszTailCallees.Kill();
	maszRuntime.Kill();
	maiBlockLabels.Kill();
	masDebugValues.Kill();
	maszDebugPlaces.Kill();
	mcDebugPlaces.Kill();
	mcMarkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before a function is written: whether it may end in tail calls, allowed
// (CCPPCompileOptions::mbTailCalls, never for a debugger, and bAllowed: the
// back end's own switch, the W65C816's mbW65C816TailCalls) and with no
// address in its frame seen outside it (CIRTailCalls::FrameEscapes: a callee
// could reach the frame, which a tail call takes away first), and none noted yet.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::BeginTailCalls(CIRFunction* pcFunction, bool bAllowed)
{
	mbTailCalls = bAllowed && mpcOptions->mbTailCalls && !mpcOptions->mbDebuggable && !CIRTailCalls::FrameEscapes(pcFunction);
	maszTailCallees.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The call at uiCall in pcBlock, just written as a call of szCallee (its
// label as the call names it), pushing iPushed bytes, is noted when the
// function may end in tail calls (BeginTailCalls), nothing was pushed for
// it (the caller would have to remove it after) and the IR has it in tail
// position (CIRTailCalls::IsTailCall).  The back end's last look at the
// code makes such a call a jump where it is followed by nothing but the
// function's exit.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::NoteTailCall(CIRBlock* pcBlock, size uiCall, int32 iPushed, const char* szCallee)
{
	if (!mbTailCalls || (iPushed != 0) || IsTailCallee(szCallee, StrLen(szCallee)))
	{
		return;
	}
	if (CIRTailCalls::IsTailCall(mpcModule, mpcFunction, pcBlock, uiCall, mpcOptions->mbExceptions))
	{
		maszTailCallees.Add(szCallee);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call of szCallee (uiLength characters) was noted in tail
// position (NoteTailCall).
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::IsTailCallee(const char* szCallee, size uiLength)
{
	size	ui;
	CChars*	psz;

	for (ui = 0; ui < maszTailCallees.NumElements(); ui++)
	{
		psz = maszTailCallees.Get(ui);
		if ((psz->Length() == uiLength) && (strncmp(psz->Text(), szCallee, uiLength) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The runtime routines the functions written called (UseRuntime), for the
// generator to link or write.
//
//////////////////////////////////////////////////////////////////////////
CArrayChars* CIRBackend::GetRuntime(void)
{
	return &maszRuntime;
}


//////////////////////////////////////////////////////////////////////////
//
// Notes that the code calls the runtime routine szName (once each), for
// GetRuntime.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::UseRuntime(const char* szName)
{
	maszRuntime.AddIfUnique((char*)szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The comparison a block's brif branches on when it is the block's last
// instruction (a back end branches on it without making the i1 when the
// brif is its only use), else NULL.
//
//////////////////////////////////////////////////////////////////////////
SIRInstruction* CIRBackend::BranchComparison(CIRBlock* pcBlock)
{
	SIRInstruction*		psLast;
	const SIROpcode*	psOpcode;

	if ((pcBlock->msJump.uiKind != IRJ_Branch) || (pcBlock->masInstructions.NumElements() == 0))
	{
		return NULL;
	}
	psLast = pcBlock->masInstructions.Tail();
	psOpcode = GetIROpcode(psLast->uiOpcode);
	if (psOpcode && (psOpcode->uiResult == IRRS_I1) && psLast->sResult.IsTemporary() && psLast->sResult.Equals(pcBlock->msJump.sArgument))
	{
		return psLast;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The order the phis' copies on a jump (pasCopies) are written in, as one
// parallel copy (pasSteps): a copy is written once no copy still to be
// written reads its destination (CopyOverlaps); when only cycles are left,
// the value in the first copy's destination is saved and the copies that
// read it read the saved value.  The copies are used up.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::ParallelCopy(CArrayIRCopies* pasCopies, CArrayIRCopySteps* pasSteps)
{
	size			ui;
	size			uiOther;
	SIRCopy*		psCopy;
	SIRCopy*		psOther;
	SIRCopyStep*	psStep;
	SIRReference	sCycle;
	bool			bBlocked;
	bool			bProgress;
	bool			bLeft;

	pasSteps->FakeSetUsedElements(0);
	for (;;)
	{
		bProgress = false;
		bLeft = false;
		for (ui = 0; ui < pasCopies->NumElements(); ui++)
		{
			psCopy = pasCopies->Get(ui);
			if (psCopy->sSource.IsNone())
			{
				continue;
			}
			bLeft = true;

			//A copy to where its value is already changes nothing, and goes in its turn.
			bBlocked = false;
			for (uiOther = 0; !CopySamePlace(psCopy->sSource, psCopy->sDestination) && (uiOther < pasCopies->NumElements()); uiOther++)
			{
				psOther = pasCopies->Get(uiOther);
				if ((uiOther != ui) && !psOther->bSaved && !psOther->sSource.IsNone() && CopyOverlaps(psOther->sSource, psCopy->sDestination))
				{
					bBlocked = true;
					break;
				}
			}
			if (!bBlocked)
			{
				psStep = pasSteps->Add();
				psStep->bSave = false;
				psStep->sDestination = psCopy->sDestination;
				psStep->sSource = psCopy->sSource;
				psStep->sType = psCopy->sType;
				psStep->bSaved = psCopy->bSaved;
				psCopy->sSource = IRNone();
				bProgress = true;
			}
		}
		if (!bLeft)
		{
			return;
		}
		if (!bProgress)
		{
			//Only cycles: the value in the first copy's destination is saved.
			psCopy = NULL;
			for (ui = 0; ui < pasCopies->NumElements(); ui++)
			{
				psCopy = pasCopies->Get(ui);
				if (!psCopy->sSource.IsNone())
				{
					break;
				}
			}
			if ((psCopy == NULL) || psCopy->sSource.IsNone())
			{
				Error("Phi copies have no cycle to break.");
				return;
			}
			sCycle = IRNone();
			for (uiOther = 0; uiOther < pasCopies->NumElements(); uiOther++)
			{
				psOther = pasCopies->Get(uiOther);
				if (!psOther->sSource.IsNone() && CopyOverlaps(psOther->sSource, psCopy->sDestination))
				{
					if (sCycle.IsNone())
					{
						sCycle = psOther->sSource;
						psStep = pasSteps->Add();
						psStep->bSave = true;
						psStep->sDestination = IRNone();
						psStep->sSource = sCycle;
						psStep->sType = psOther->sType;
						psStep->bSaved = false;
					}
					if (CopySamePlace(psOther->sSource, sCycle))
					{
						psOther->bSaved = true;
					}
					else
					{
						Error("Phi copies overlap.");
						return;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every function (each a text section of its own) and global (a data
// section) of the module, for the target's assembler (AssembleObject).
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::GenerateModule(CChars* pszDest, CCPPErrors* pcErrors)
{
	size			ui;
	CIRFunction*	pcFunction;
	char*			szName;
	bool			bResult;

	bResult = true;
	for (ui = 0; ui < mpcModule->NumFunctions(); ui++)
	{
		pcFunction = mpcModule->GetFunction(ui);
		szName = mpcModule->GetSymbolName(pcFunction->muiSymbol);
		pszDest->Append("\t\t.section text.");
		pszDest->Append(szName);
		pszDest->AppendNewLine();
		Binding(szName, pcFunction->muiAttributes, pszDest);
		bResult &= GenerateFunction(pcFunction, szName, pszDest, pcErrors);
	}
	for (ui = 0; ui < mpcModule->NumGlobals(); ui++)
	{
		GenerateGlobal(mpcModule->GetGlobal(ui), pszDest);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// .global or .weak, or nothing for the unit's own label.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::Binding(const char* szName, uint32 uiAttributes, CChars* pszDest)
{
	if (uiAttributes & IRA_Local)
	{
		return;
	}
	pszDest->Append((uiAttributes & IRA_Weak) ? "\t\t.weak " : "\t\t.global ");
	pszDest->Append(szName);
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// A global's data section, alignment, binding, label and items.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::GenerateGlobal(CIRGlobal* pcGlobal, CChars* pszDest)
{
	size			ui;
	size			uiByte;
	SIRDataItem*	psItem;
	char*			szName;
	int				iBytes;

	szName = mpcModule->GetSymbolName(pcGlobal->muiSymbol);
	pszDest->Append("\t\t.section data.");
	pszDest->Append(szName);
	pszDest->AppendNewLine();
	if (pcGlobal->muiAlign > 1)
	{
		pszDest->Append("\t\t.align ");
		pszDest->Append(pcGlobal->muiAlign);
		pszDest->AppendNewLine();
	}
	Binding(szName, pcGlobal->muiAttributes, pszDest);
	pszDest->Append(szName);
	pszDest->Append(':');
	pszDest->AppendNewLine();

	for (ui = 0; ui < pcGlobal->masItems.NumElements(); ui++)
	{
		psItem = pcGlobal->masItems.Get(ui);
		switch (psItem->uiKind)
		{
		case IRDK_Value:
		case IRDK_Symbol:
			iBytes = mpcModule->GetSize(psItem->sType);
			pszDest->Append((iBytes == 1) ? "\t\t.byte " : (iBytes == 2) ? "\t\t.word " : (iBytes == 4) ? "\t\t.long " : "\t\t.quad ");
			if (psItem->uiKind == IRDK_Symbol)
			{
				pszDest->Append(mpcModule->GetSymbolName((uint32)psItem->ulliValue));
				if (psItem->lliOffset != 0)
				{
					pszDest->Append(psItem->lliOffset > 0 ? " + " : " - ");
					pszDest->Append(psItem->lliOffset > 0 ? psItem->lliOffset : -psItem->lliOffset);
				}
			}
			else
			{
				pszDest->Append(IRSignExtend(psItem->sType, psItem->ulliValue));
			}
			pszDest->AppendNewLine();
			break;
		case IRDK_Bytes:
			for (uiByte = 0; uiByte < psItem->uiLength; uiByte++)
			{
				pszDest->Append(((uiByte % 16) == 0) ? "\t\t.byte " : ", ");
				pszDest->Append((int32)*pcGlobal->macBytes.Get(psItem->uiStart + uiByte));
				if (((uiByte % 16) == 15) || (uiByte + 1 == psItem->uiLength))
				{
					pszDest->AppendNewLine();
				}
			}
			break;
		case IRDK_Zero:
			if (psItem->ulliValue > 0)
			{
				pszDest->Append("\t\t.space ");
				pszDest->Append(psItem->ulliValue);
				pszDest->AppendNewLine();
			}
			break;
		}
	}
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// An error in the function being written ("@name: message"); the
// function's result is false.  Returns false.
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::Error(const char* szMessage, const char* szDetail)
{
	CChars	szError;

	szError.Init("@");
	szError.Append(mpcModule->GetSymbolName(mpcFunction->muiSymbol));
	szError.Append(": ");
	szError.Append(szMessage);
	if (mpcErrors)
	{
		mpcErrors->Add(NULL, -1, -1, -1, szError.Text(), szDetail);
	}
	szError.Kill();
	mbResult = false;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The function being written is past a limit of the target's (its frame is
// too big): the message says all there is to say, as the C++ isn't at fault
// and nor is what the back end can write.  The function's result is false.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::PastLimit(const char* szMessage, const char* szDetail)
{
	if (mpcErrors)
	{
		mpcErrors->Add(NULL, -1, -1, -1, szMessage, szDetail);
	}
	mbPastLimit = true;
	mbResult = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function GenerateFunction refused since Init is past a limit of
// the target's (PastLimit).
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::IsPastLimit(void) const
{
	return mbPastLimit;
}


//////////////////////////////////////////////////////////////////////////
//
// The marker line (IR_SOURCE_MARKER) before the code of an instruction or
// a jump with uiSource (0 for none) when it isn't the last one's.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::Source(uint32 uiSource)
{
	CChars	szMarker;

	if (!mbSourceMarkers || (uiSource == 0) || (uiSource == muiSource))
	{
		return;
	}
	muiSource = uiSource;
	szMarker.Init();
	szMarker.Append(IR_SOURCE_MARKER);
	szMarker.Append((int64)muiSource);
	MarkerLine(szMarker.Text());
	szMarker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A marker line (Source's, DebugPlaceMarker's) before the line written
// next: one of its markers (CIRLineMarkers::TakePending).
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::MarkerLine(const char* szMarker)
{
	mcMarkers.Add(szMarker);
}


//////////////////////////////////////////////////////////////////////////
//
// Before the function's blocks are written (in their order, numbered):
// place markers (DebugPlaces) are written if it has debug value markers.
// pcLiveness is the back end's of the function, if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::BeginDebugPlaces(CIRDominators* pcDominators, CIRLiveness* pcLiveness)
{
	size			ui;
	SIRReference	sNone;

	mbDebugPlaces = mcDebugPlaces.Begin(mpcFunction, pcDominators, pcLiveness);
	maszDebugPlaces.ReInit();
	masDebugValues.ReInit();
	sNone = IRNone();
	for (ui = 0; mbDebugPlaces && (ui < mcDebugPlaces.NumSlots()); ui++)
	{
		maszDebugPlaces.Add("none");
		masDebugValues.Add(&sNone);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before the code written for pcBlock's instructions from uiInstruction
// to uiLast (its jump when it is the number of instructions; a back end
// fuses some into the one they feed): a place
// marker (IR_PLACE_MARKER) for each variable whose place isn't what the
// last marker for it in the text said (a block's start says them all, as
// its predecessors' ends may be anywhere): the home of the value it holds
// while that is live through the code (DebugPlace), a constant's value,
// else none.  A value's place is the same wherever it is: it is only
// worked out when the variable's value isn't the one it last had.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::DebugPlaces(CIRBlock* pcBlock, size uiInstruction, size uiLast)
{
	CChars			szPlace;
	SIRReference	sValue;
	SIRReference*	psLast;
	size			ui;

	if (!mbDebugPlaces)
	{
		return;
	}
	mcDebugPlaces.Move(pcBlock, uiInstruction, uiLast);
	szPlace.Init();
	for (ui = 0; ui < mcDebugPlaces.NumSlots(); ui++)
	{
		sValue = mcDebugPlaces.Value(ui);
		psLast = masDebugValues.Get(ui);
		if (sValue.Equals(*psLast))
		{
			continue;
		}
		*psLast = sValue;
		szPlace.Clear();
		if (sValue.IsConstant())
		{
			szPlace.Append("value, ")->Append((int64)mpcFunction->GetConstant(sValue)->ulliBits);
		}
		else if (sValue.IsNone() || !DebugPlace(sValue, &szPlace))
		{
			szPlace.Set("none");
		}
		DebugPlaceMarker(ui, szPlace.Text());
	}
	szPlace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// After the function's blocks, or where an epilogue takes its frame
// apart: its variables are nowhere from here on (until the next block's
// start says where they are).
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::EndDebugPlaces(void)
{
	size	ui;

	for (ui = 0; mbDebugPlaces && (ui < maszDebugPlaces.NumElements()); ui++)
	{
		DebugPlaceMarker(ui, "none");
		*masDebugValues.Get(ui) = IRNone();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A place marker for variable uiSlot unless the last one said szPlace.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::DebugPlaceMarker(size uiSlot, const char* szPlace)
{
	if (maszDebugPlaces.Get(uiSlot)->Equals(szPlace))
	{
		return;
	}
	CChars	szMarker;

	maszDebugPlaces.Get(uiSlot)->Set(szPlace);
	szMarker.Init();
	szMarker.Append(IR_PLACE_MARKER)->Append((int64)uiSlot)->Append(' ')->Append(szPlace);
	MarkerLine(szMarker.Text());
	szMarker.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the temporary sValue is kept, for a debugger, as a .drange says
// it: "frame, 5" (the function's base + 5), "register, X", "address,
// 128"; or for the address of a place in the frame, its value:
// "frameaddress, 5".  False if it isn't kept anywhere a debugger can read
// (in A only, folded into an address), or the back end doesn't describe
// places.
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::DebugPlace(SIRReference sValue, CChars* pszPlace)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Source writes markers (for a listing): they are taken out while
// the text passes run, so the code is the same as without them.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::SetSourceMarkers(bool bSourceMarkers)
{
	mbSourceMarkers = bSourceMarkers;
}


//////////////////////////////////////////////////////////////////////////
//
// How the code is to be written where there is a choice (the defaults for
// NULL).  After Init.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::SetOptions(CCPPCompileOptions* pcOptions)
{
	mpcOptions = pcOptions ? pcOptions : GetDefaultCPPCompileOptions();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call of sCallee passes its arguments in registers: a symbol the
// front end marked (CIRModule::SetRegisterCall), unless every argument is
// to be pushed (CCPPCompileOptions::mbRegisterArguments).
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::IsRegisterCall(SIRReference sCallee)
{
	return mpcOptions->mbRegisterArguments && sCallee.IsSymbol() && mpcModule->IsRegisterCall(sCallee.Index());
}


//////////////////////////////////////////////////////////////////////////
//
// The register arguments' fixed rule (W65C816.txt, CPP65Generator.txt): the
// arguments in order (the hidden result pointer first) each take the next
// of the target's iRegisters registers when all their units fit and they
// have no more than iMostUnits, else they are pushed; a later, smaller one
// may still fit.  Sets each one's iRegister and returns the registers used
// (always from the first).
//
//////////////////////////////////////////////////////////////////////////
int CIRBackend::AssignRegisters(CArrayIRRegisterArguments* pasArguments, int iRegisters, int iMostUnits)
{
	size					ui;
	int						iNext;
	SIRRegisterArgument*	psArgument;

	iNext = 0;
	for (ui = 0; ui < pasArguments->NumElements(); ui++)
	{
		psArgument = pasArguments->Get(ui);
		if ((psArgument->iUnits > 0) && (psArgument->iUnits <= iMostUnits) && (iNext + psArgument->iUnits <= iRegisters))
		{
			psArgument->iRegister = iNext;
			iNext += psArgument->iUnits;
		}
		else
		{
			psArgument->iRegister = -1;
		}
	}
	return iNext;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends a register function's label suffix: a dot, then for each unit of
// each argument in order (the hidden result pointer's first) the letter of
// the register it is in (szLetters, a register each: "axy") or s when it is
// pushed, without the pushed units at the end.  Nothing when no unit is in
// a register.  C++ names have no dot, so it can't clash: _Add__Fii.ax,
// _Fill__FPcic.axy.  A caller and a definition that don't agree on it don't
// link.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::AppendRegisterSuffix(CChars* psz, CArrayIRRegisterArguments* pasArguments, const char* szLetters)
{
	size					ui;
	size					uiStart;
	size					uiEnd;
	int						i;
	SIRRegisterArgument*	psArgument;

	uiStart = psz->Length();
	uiEnd = uiStart;
	psz->Append('.');
	for (ui = 0; ui < pasArguments->NumElements(); ui++)
	{
		psArgument = pasArguments->Get(ui);
		for (i = 0; i < psArgument->iUnits; i++)
		{
			if (psArgument->iRegister >= 0)
			{
				psz->Append(szLetters[psArgument->iRegister + i]);
				uiEnd = psz->Length();
			}
			else
			{
				psz->Append('s');
			}
		}
	}
	psz->SetLength(uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// szLabel, a label in the function's code, is where it is entered too, as
// a function of its own for a debugger (.dfunction): a register function's
// body, which its stub may call.
//
//////////////////////////////////////////////////////////////////////////
void CIRWrittenFunction::AddEntry(const char* szLabel)
{
	maszEntries.Add(szLabel);
}


size CIRWrittenFunction::NumEntries(void) const { return maszEntries.NumElements(); }
const char* CIRWrittenFunction::GetEntry(size uiIndex) { return maszEntries.GetText(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The name of the variable psInstruction is the slot of, NULL if it isn't
// one: a slot, or the argaddr of a parameter read where it was passed.
// Only a variable's slot is named (the front end's NameVariableSlots), and
// it keeps its name only while it is the variable's alone, Debug (kept) or
// Release: a pass that changes what it holds forgets the name
// (CIRFunction::ForgetTemporaryName), and a promoted slot or argaddr is
// gone.  A debugger reads it, so the back end leaves its stores.
//
//////////////////////////////////////////////////////////////////////////
char* CIRBackend::VariableSlotName(SIRInstruction* psInstruction)
{
	if ((psInstruction->uiOpcode != IRO_Slot) && (psInstruction->uiOpcode != IRO_ArgAddress))
	{
		return NULL;
	}
	return mpcFunction->GetTemporaryName(psInstruction->sResult);
}


//////////////////////////////////////////////////////////////////////////
//
// Each variable's slot's place (from the frame register, VariableSlotPlace)
// in what is kept about the function, for a debugger.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::AddVariableSlots(CIRWrittenFunction* pcWritten)
{
	size			uiBlock;
	size			uiInstruction;
	CIRBlock*		pcBlock;
	SIRInstruction*	psInstruction;
	char*			szName;

	for (uiBlock = 0; uiBlock < mpcFunction->NumBlocks(); uiBlock++)
	{
		pcBlock = mpcFunction->GetBlock(uiBlock);
		for (uiInstruction = 0; uiInstruction < pcBlock->masInstructions.NumElements(); uiInstruction++)
		{
			psInstruction = pcBlock->masInstructions.Get(uiInstruction);
			szName = VariableSlotName(psInstruction);
			if (szName)
			{
				pcWritten->AddSlot(szName, VariableSlotPlace(psInstruction));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What FinishFunction needs of the function GenerateFunction just wrote: a
// new record the caller kills and frees, or NULL when the back end keeps
// nothing.
//
//////////////////////////////////////////////////////////////////////////
CIRWrittenFunction* CIRBackend::TakeWritten(void)
{
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// After every function of the unit is written, and whatever was to be inlined
// is: a last look at a function's code (pszCode, as GenerateFunction wrote it
// for szLabel), with what TakeWritten gave for it (NULL if nothing).
// bRecursive: the function may call itself.  pcProfile: the measured functions
// of an earlier run, or NULL.  It is called on a back end that isn't
// initialised.  Nothing, unless the back end has something to do.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::FinishFunction(CChars* pszCode, const char* szLabel, CIRWrittenFunction* pcWritten, bool bRecursive, CAsmProfile* pcProfile)
{

}


//////////////////////////////////////////////////////////////////////////
//
// For a debugger, after FinishFunction: a .dframe where the function's
// frame is made (the end of its prologue), saying how its frame address is
// found (Assembler65Lib's EAsmDebugFrame), the registers it saved
// (.dsaved) and what its variables are from (.dbase).  Nothing, unless
// the back end describes its frames.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::DescribeFrame(CChars* pszCode, const char* szLabel, CIRWrittenFunction* pcWritten)
{

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRWrittenFunction::Init(void)
{
	maszSlots.Init();
	maiSlotOffsets.Init();
	maszEntries.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRWrittenFunction::Kill(void)
{
	maszEntries.Kill();
	maiSlotOffsets.Kill();
	maszSlots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The variable's slot szName is at iOffset from the function's frame
// register (D on the W65C816, V on the 65C64).
//
//////////////////////////////////////////////////////////////////////////
void CIRWrittenFunction::AddSlot(const char* szName, int32 iOffset)
{
	maszSlots.Add(szName);
	maiSlotOffsets.Add(&iOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the variable's slot szName is; false if the function kept none of
// the name (it was optimised away).
//
//////////////////////////////////////////////////////////////////////////
bool CIRWrittenFunction::FindSlot(const char* szName, int32* piOffset)
{
	size	ui;

	for (ui = 0; ui < maszSlots.NumElements(); ui++)
	{
		if (maszSlots.Get(ui)->Equals(szName))
		{
			*piOffset = *maiSlotOffsets.Get(ui);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The next label number from the shared counter.
//
//////////////////////////////////////////////////////////////////////////
int32 CIRBackend::NewLabel(void)
{
	(*mpiLabels)++;
	return *mpiLabels;
}


//////////////////////////////////////////////////////////////////////////
//
// A label line, "L" and its number.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::Label(int32 iLabel)
{
	mpszOut->Append('L');
	mpszOut->Append(iLabel);
	mpszOut->Append(':');
	mpszOut->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The soft float runtime's routine (Libc65's softfloat.cpp) for a float
// operation, conversion or compare, without the label's "_": SoftFloat or
// SoftDouble (the float's type), then Add, Subtract, Multiply, Divide,
// Compare, ToDouble or ToFloat, or From or To an Int, Unsigned, LongLong or
// UnsignedLongLong (an integer narrower than 32 bits is an Int).  sFrom is
// the operand's type.  Both back ends call these.
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::AppendSoftFloatName(CChars* psz, SIRInstruction* psInstruction, SIRType sFrom)
{
	SIRType	sTo;
	SIRType	sInteger;
	bool	bSigned;

	sTo = psInstruction->sType;
	switch (psInstruction->uiOpcode)
	{
	case IRO_FAdd:	psz->Append(sTo.Is(IRTK_F64) ? "SoftDoubleAdd" : "SoftFloatAdd");				return;
	case IRO_FSub:	psz->Append(sTo.Is(IRTK_F64) ? "SoftDoubleSubtract" : "SoftFloatSubtract");	return;
	case IRO_FMul:	psz->Append(sTo.Is(IRTK_F64) ? "SoftDoubleMultiply" : "SoftFloatMultiply");	return;
	case IRO_FDiv:	psz->Append(sTo.Is(IRTK_F64) ? "SoftDoubleDivide" : "SoftFloatDivide");		return;
	case IRO_FExt:
	case IRO_FTrunc:
		psz->Append(sTo.Is(IRTK_F64) ? "SoftFloatToDouble" : "SoftDoubleToFloat");
		return;
	case IRO_SIToF:
	case IRO_UIToF:
		bSigned = psInstruction->uiOpcode == IRO_SIToF;
		sInteger = sFrom;
		psz->Append(sTo.Is(IRTK_F64) ? "SoftDoubleFrom" : "SoftFloatFrom");
		break;
	case IRO_FToSI:
	case IRO_FToUI:
		bSigned = psInstruction->uiOpcode == IRO_FToSI;
		sInteger = sTo;
		psz->Append(sFrom.Is(IRTK_F64) ? "SoftDoubleTo" : "SoftFloatTo");
		break;
	default:
		//A compare: of the operands' type.
		psz->Append(sFrom.Is(IRTK_F64) ? "SoftDoubleCompare" : "SoftFloatCompare");
		return;
	}
	if (sInteger.Is(IRTK_I64))
	{
		psz->Append(bSigned ? "LongLong" : "UnsignedLongLong");
	}
	else
	{
		psz->Append((bSigned || (sInteger.IntegerBits() < 32)) ? "Int" : "Unsigned");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The soft float compare's results (-1, 0 or 1, or 2 when either is a NaN)
// that make the comparison uiOpcode true, in aiValues (one, or two in a
// row), or false when *pbNot (fne and fordered).  Returns how many.
//
//////////////////////////////////////////////////////////////////////////
int CIRBackend::FloatCompareValues(uint16 uiOpcode, int* aiValues, bool* pbNot)
{
	*pbNot = (uiOpcode == IRO_FNe) || (uiOpcode == IRO_FOrdered);
	switch (uiOpcode)
	{
	case IRO_FEq:
	case IRO_FNe:		aiValues[0] = 0;							return 1;
	case IRO_FLt:		aiValues[0] = -1;							return 1;
	case IRO_FGt:		aiValues[0] = 1;							return 1;
	case IRO_FLe:		aiValues[0] = -1;	aiValues[1] = 0;		return 2;
	case IRO_FGe:		aiValues[0] = 0;	aiValues[1] = 1;		return 2;
	default:			aiValues[0] = 2;							return 1;	//fordered and funordered: a NaN.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two comparisons have the same two operands, in either order (eq
// and ne give the same either way round).
//
//////////////////////////////////////////////////////////////////////////
bool CIRBackend::SameOperands(SIRInstruction* psFirst, SIRInstruction* psSecond)
{
	return (psFirst->asArguments[0].Equals(psSecond->asArguments[0]) && psFirst->asArguments[1].Equals(psSecond->asArguments[1])) ||
		   (psFirst->asArguments[0].Equals(psSecond->asArguments[1]) && psFirst->asArguments[1].Equals(psSecond->asArguments[0]));
}


//////////////////////////////////////////////////////////////////////////
//
// The signed digits of ulliMultiplier (iBits wide): its non-adjacent form,
// digits of +1 and -1 never two next to each other, lowest first, their
// places in aiPlaces and signs in aiSigns.  Digits past the top bit are 0.
// Returns how many, or -1 for more than IR_MAX_MULTIPLY_DIGITS.
//
//////////////////////////////////////////////////////////////////////////
int CIRBackend::SignedDigits(uint64 ulliMultiplier, int iBits, int* aiPlaces, int* aiSigns)
{
	int		iDigits;
	int		iPlace;

	iDigits = 0;
	for (iPlace = 0; (ulliMultiplier != 0) && (iPlace < iBits); iPlace++)
	{
		if (ulliMultiplier & 1)
		{
			if (iDigits == IR_MAX_MULTIPLY_DIGITS)
			{
				return -1;
			}
			aiPlaces[iDigits] = iPlace;
			aiSigns[iDigits] = ((ulliMultiplier & 3) == 3) ? -1 : 1;
			ulliMultiplier = (aiSigns[iDigits] < 0) ? ulliMultiplier + 1 : ulliMultiplier - 1;
			iDigits++;
		}
		ulliMultiplier >>= 1;
	}
	return iDigits;
}


//////////////////////////////////////////////////////////////////////////
//
// A mul by a constant (either side) is written as shifts and adds when the
// target says they cost less (ShiftAddCost against MultiplyCost): x times
// the constant's signed digits (SignedDigits, top first) Horner's way:
// acc = x (or -x), then for each digit acc = (acc << the gap) + x (or - x),
// and the last acc << the lowest digit's place.  Multiplies by powers of 2,
// 0 and 1 were already made shifts by the optimiser (FoldConstants).
//
//////////////////////////////////////////////////////////////////////////
void CIRBackend::ExpandMultiplies(void)
{
	CIRBlock*		pcBlock;
	SIRInstruction*	psInstruction;
	SIRReference	sValue;
	SIRReference	sAcc;
	SIRType			sType;
	uint64			ulliConstant;
	int				aiPlaces[IR_MAX_MULTIPLY_DIGITS];
	int				aiSigns[IR_MAX_MULTIPLY_DIGITS];
	int				iDigits;
	int				i;
	size			ui;
	size			uiIndex;
	bool			bDone;

	for (ui = 0; ui < mpcFunction->NumBlocks(); ui++)
	{
		pcBlock = mpcFunction->GetBlock(ui);
		for (uiIndex = 0; uiIndex < pcBlock->masInstructions.NumElements(); uiIndex++)
		{
			psInstruction = pcBlock->masInstructions.Get(uiIndex);
			sType = psInstruction->sType;
			if ((psInstruction->uiOpcode != IRO_Mul) || !psInstruction->sResult.IsTemporary() || !sType.IsInteger() || sType.Is(IRTK_I1) ||
				(psInstruction->asArguments[0].IsConstant() == psInstruction->asArguments[1].IsConstant()))
			{
				continue;
			}
			i = psInstruction->asArguments[0].IsConstant() ? 0 : 1;
			ulliConstant = IRTruncate(sType, mpcFunction->GetConstant(psInstruction->asArguments[i])->ulliBits);
			sValue = psInstruction->asArguments[1 - i];

			iDigits = SignedDigits(ulliConstant, sType.IntegerBits(), aiPlaces, aiSigns);
			if ((iDigits < 2) || (ShiftAddCost(sType, aiPlaces, aiSigns, iDigits) >= MultiplyCost(sType, ulliConstant)))
			{
				continue;
			}

			//The new instructions go before the mul, which becomes the last of them (keeping its result).
			sAcc = sValue;
			if (aiSigns[iDigits - 1] < 0)
			{
				sAcc = InsertBefore(pcBlock, &uiIndex, IRO_Neg, sType, sAcc, IRNone());
			}
			bDone = false;
			for (i = iDigits - 1; i > 0; i--)
			{
				sAcc = InsertBefore(pcBlock, &uiIndex, IRO_Shl, sType, sAcc, mpcFunction->AddInteger(sType, aiPlaces[i] - aiPlaces[i - 1]));
				if ((i == 1) && (aiPlaces[0] == 0))
				{
					//The last digit is at bit 0: its add is the mul's place.
					psInstruction = pcBlock->masInstructions.Get(uiIndex);
					psInstruction->uiOpcode = (aiSigns[0] > 0) ? IRO_Add : IRO_Sub;
					psInstruction->asArguments[0] = sAcc;
					psInstruction->asArguments[1] = sValue;
					bDone = true;
					break;
				}
				sAcc = InsertBefore(pcBlock, &uiIndex, (aiSigns[i - 1] > 0) ? IRO_Add : IRO_Sub, sType, sAcc, sValue);
			}
			if (!bDone)
			{
				//acc << the lowest digit's place is the mul's place.
				psInstruction = pcBlock->masInstructions.Get(uiIndex);
				psInstruction->uiOpcode = IRO_Shl;
				psInstruction->asArguments[0] = sAcc;
				psInstruction->asArguments[1] = mpcFunction->AddInteger(sType, aiPlaces[0]);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A new instruction before pcBlock's instruction *puiIndex, which moves up
// one (*puiIndex follows it).  Returns its result.
//
//////////////////////////////////////////////////////////////////////////
SIRReference CIRBackend::InsertBefore(CIRBlock* pcBlock, size* puiIndex, uint16 uiOpcode, SIRType sType, SIRReference sFirst, SIRReference sSecond)
{
	SIRInstruction	sMoved;
	SIRReference	sResult;
	size			uiLast;

	sResult = mpcFunction->Add(pcBlock, uiOpcode, sType, sFirst, sSecond);
	uiLast = pcBlock->masInstructions.NumElements() - 1;
	sMoved = *pcBlock->masInstructions.Get(uiLast);
	pcBlock->RemoveInstruction(uiLast);
	pcBlock->InsertInstruction(&sMoved, *puiIndex);
	(*puiIndex)++;
	return sResult;
}

