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
#include <stdio.h>
#include "SourceFile.h"
#include "CPPUnit.h"
#include "IRInliner.h"
#include "IRInterprocedural.h"
#include "IROptimiser.h"
#include "CPP65IRFrontEnd.h"
#include "CPPNameCharacters.h"
#include "CPP65DebugWriter.h"
#include "BaseLib/FNVHash.h"
#include "AssemblerLib/AsmProfile.h"


//The IR front end's work over a whole unit: inlining and the passes before it (InlineUnit, CIRInterprocedural), writing
//each function's code in the generator's (AddSpecialised, RemoveSpecialised, FinishUnit), and the inlining profile.


//////////////////////////////////////////////////////////////////////////
//
// After the generator has written every function of the unit: small
// functions are inlined into the functions written as IR (callees, which
// are written after their callers, first), which are optimised and
// generated again, and each function's code replaces its marker in the
// generator's code.  A function that then fails keeps the code Body
// generated (and isn't inlined into others).  Functions of other units are
// inlined too when the generator has imports (CCPPUnit::SetImports),
// and the unit's small functions are added to them at the end.
//
// The functions are inlined (InlineUnit) before the unit's turn with the
// imports, with those exported so far.  In its turn (FinishUnit) it checks
// none it didn't find has been exported since: if one has, it returns
// false, keeping its turn, and the unit must be generated again
// (CCPPUnit::MissedImports).
//
//////////////////////////////////////////////////////////////////////////
void CCPP65IRFrontEnd::InlineUnit(void)
{
	CIRInliner			cInliner;
	CIRInterprocedural	cInterprocedural;
	CChars				szCode;
	SCPP65IRWritten*	psWritten;
	size				ui;
	SIRInlineLimits		sLimits;
	CIRWrittenFunction*	pcWritten;
	int					iRound;
	bool				bResult;

	//The inliner's and optimiser's instructions have no source of their own.
	mcModule.muiSource = 0;
	mpcUnit->GetTarget()->GetInlineLimits(&sLimits, mpcUnit->GetOptions());
	cInliner.Init(&mcModule, sLimits.uiInstructions, sLimits.uiLoopInstructions, sLimits.uiCalls);
	cInliner.SetForwardersJump(sLimits.bForwardersJump);
	//Other units' functions are found before the unit's turn, and checked in it (CIRImports::Missed).
	cInliner.SetImports(mpcUnit->GetImports(), &maszMissing, &maszNotImported);
	mpcProfiledCaller = NULL;
	if (InliningProfile())
	{
		cInliner.SetProfile(this, sLimits.uiHotInstructions);
	}
	cInterprocedural.Init(&mcModule, this);
	if (mpcUnit->GetOptions()->Inlines() && mpcUnit->GetOptions()->mbOptimise)
	{
		cInterprocedural.SpecialiseConstantArguments();
		cInterprocedural.RemoveDeadArguments();
		cInterprocedural.MarkNoWrites();
		if (mpcUnit->GetOptions()->mbExceptions)
		{
			//Only a program built with exceptions has a test after a call to fold away.
			cInterprocedural.MarkNoThrow();
		}
	}
	for (ui = masWritten.NumElements(); mpcUnit->GetOptions()->Inlines() && (ui > 0); ui--)
	{
		psWritten = masWritten.Get(ui - 1);
		if (!psWritten->pcFunction)
		{
			continue;
		}
		if (cInliner.InlineCalls(psWritten->pcFunction))
		{
			//Optimising can make an indirect call direct (a function pointer argument, a vtable entry), which is then
			//inlined too.
			for (iRound = 0; iRound < IR65_INLINE_ROUNDS; iRound++)
			{
				cInterprocedural.Optimise(psWritten->pcFunction);
				if ((iRound + 1 == IR65_INLINE_ROUNDS) || !cInliner.InlineCalls(psWritten->pcFunction))
				{
					break;
				}
			}
		}
		else if (cInterprocedural.CallsNoWrites(ui - 1) || cInterprocedural.TestsNoThrow(ui - 1))
		{
			//What is in memory is still known after its calls to functions that write nothing (MarkNoWrites), and the tests
			//after its calls to functions that never throw fold away (MarkNoThrow).
			cInterprocedural.Optimise(psWritten->pcFunction);
		}
		else if (!cInterprocedural.IsChanged(ui - 1))
		{
			continue;
		}
		if (mpcUnit->GetOptions()->mbPrintIR)
		{
			fprintf(stderr, "Inlined\n");
			PrintIR(psWritten->pcFunction);
		}
		//IR that stops verifying once inlined keeps the code written before (a pass's mistake, recorded for finding it),
		//unless that code calls what the unit's functions were (KeptCodeStale).
		bResult = VerifyIR(psWritten->pcFunction, __FILE__, __LINE__);
		szCode.Init();
		pcWritten = NULL;
		if (bResult)
		{
			mcModule.Begin(CPPCP_BackEnd);
			bResult = GenerateCode(psWritten->pcFunction, psWritten->szLabel.Text(), &szCode, &pcWritten);
			mcModule.End(CPPCP_BackEnd);
		}
		if (bResult)
		{
			//What the back end kept is the new code's (a function that fails keeps its old code, and what was kept for it).
			FreeWritten(psWritten);
			psWritten->pcBackend = pcWritten;
			if (!CCPP65Assembly::PutCode(mpcUnit->GetSpillStore(), mpcUnit->GetSpillUnit(), ui - 1, szCode.Text(), szCode.Length(), &psWritten->uiPieces))
			{
				CodeLost(psWritten);
			}
		}
		else
		{
			if (cInterprocedural.IsChanged(ui - 1))
			{
				KeptCodeStale(psWritten);
			}
			mcModule.RemoveFunction(psWritten->pcFunction);
			psWritten->pcFunction = NULL;
		}
		szCode.Kill();
	}
	cInterprocedural.Kill();
	cInliner.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function whose IR failed after inlining, whose code written before
// can't be kept: the unit's functions it calls changed since
// (CIRInterprocedural::IsChanged: RemoveDeadArguments took a parameter, or
// a call went to a specialised copy), so that code wouldn't link (a static
// function's register entry gone) or would pass arguments the callee no
// longer takes (DifferentialFindings.txt finding 8).  The function is
// refused for the pass's mistake, as it is before inlining.
//
//////////////////////////////////////////////////////////////////////////
void CCPP65IRFrontEnd::KeptCodeStale(SCPP65IRWritten* psWritten)
{
	CChars	szMessage;

	szMessage.Init("This function uses C++ the ");
	szMessage.Append(mpcUnit->GetTarget()->GetConfigurationName());
	szMessage.Append(" compiler doesn't support yet");
	AppendUnsupported(&szMessage);
	mpcDiagnostics->Error(psWritten->pcDefinition, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A function whose code the unit's spill store didn't keep or give back, or
// there was no memory to read it into: an error, since the store may still
// have the code it had before.
//
//////////////////////////////////////////////////////////////////////////
void CCPP65IRFrontEnd::CodeLost(SCPP65IRWritten* psWritten)
{
	mpcDiagnostics->Error(psWritten->pcDefinition, "The function's code could not be stored or read back (out of memory, or the spill store failed)");
}


//////////////////////////////////////////////////////////////////////////
//
// After InlineUnit, in the unit's turn (it waits for it, if the builder
// hasn't, CIRImports::Arrive): the unit's small functions are exported,
// and each function's code is finished.  False, with the turn kept, if the
// unit missed a function exported since it inlined.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::FinishUnit(void)
{
	CChars				szCode;
	CArrayChars			aszRanges;
	SCPP65IRWritten*	psWritten;
	bool				bDescribed;
	size				ui;

	//In its turn the unit has found what it would have, as if the units were compiled one after another, unless a
	//function it didn't find was exported since.
	if (mpcUnit->GetImports())
	{
		mpcUnit->GetImports()->BeginTurn(mpcUnit->GetImportsTurn());
		if (mpcUnit->GetImports()->Missed(&maszNotImported))
		{
			return false;
		}
	}

	//The unit's small functions, as finished, for the units compiled after it.
	for (ui = 0; mpcUnit->GetImports() && (ui < masWritten.NumElements()); ui++)
	{
		psWritten = masWritten.Get(ui);
		if (psWritten->pcFunction)
		{
			mpcUnit->GetImports()->Export(&mcModule, psWritten->pcFunction);
		}
	}
	if (mpcUnit->GetImports())
	{
		mpcUnit->GetImports()->EndTurn(mpcUnit->GetImportsTurn());
	}

	//Each function's code is finished: the back end has a last look at it now that the unit's calls are known
	//(CIRBackend::FinishFunction: the W65C816's frames worth it are put on a page), then the source markers become
	//comments or .line directives.  The generator's code keeps the markers (the code stays
	//in the spill store until the unit is assembled, CCPP65Assembly).
	mpcUnit->GetCodePieces()->Kill();
	mpcUnit->GetCodePieces()->Init();
	for (ui = 0; ui < masWritten.NumElements(); ui++)
	{
		psWritten = masWritten.Get(ui);
		szCode.Init();
		if (!CCPP65Assembly::GetCode(mpcUnit->GetSpillStore(), mpcUnit->GetSpillUnit(), ui, psWritten->uiPieces, &szCode))
		{
			CodeLost(psWritten);
			FreeWritten(psWritten);
			mpcUnit->GetCodePieces()->Add(&psWritten->uiPieces);
			szCode.Kill();
			continue;
		}
		if (mpcBackend)
		{
			mpcBackend->FinishFunction(&szCode, psWritten->szLabel.Text(), psWritten->pcBackend, !psWritten->pcFunction || CIRInterprocedural::IsRecursive(&mcModule, psWritten->pcFunction), FrameProfile(psWritten));
		}
		aszRanges.Init();
		DebugRanges(&szCode, mpcUnit->HasLineTable(), &aszRanges);
		bDescribed = false;
		if (mpcBackend && mpcUnit->HasLineTable())
		{
			mpcBackend->DescribeFrame(&szCode, psWritten->szLabel.Text(), psWritten->pcBackend);
			bDescribed = CCPP65DebugWriter::DescribeFunction(&szCode, psWritten->szLabel.Text(), psWritten->szName.Text(), psWritten->iResult, psWritten->pcBackend);
			if (bDescribed)
			{
				DescribeVariables(&szCode, psWritten, &aszRanges);
			}
		}
		aszRanges.Kill();
		FreeWritten(psWritten);
		SourceComments(&szCode, psWritten->pcFunction, mpcUnit->HasListing(), mpcUnit->HasLineTable(), bDescribed);
		if (mpcUnit->HasLineTable())
		{
			szCode.Append("\t\t.fingerprint \"");
			szCode.Append(psWritten->szLabel);
			szCode.Append("\", ");
			szCode.Append((int64)psWritten->uiFingerprint);
			szCode.Append(", ");
			szCode.Append(mpcUnit->GetCompileTime());
			szCode.AppendNewLine();
		}
		if (mpcUnit->GetOptions()->mbPrintIR)
		{
			fprintf(stderr, "%s\n", szCode.Text());
		}
		if (!CCPP65Assembly::PutCode(mpcUnit->GetSpillStore(), mpcUnit->GetSpillUnit(), ui, szCode.Text(), szCode.Length(), &psWritten->uiPieces))
		{
			CodeLost(psWritten);
		}
		mpcUnit->GetCodePieces()->Add(&psWritten->uiPieces);
		szCode.Kill();
	}
	mbCodeGiven = true;

	//The types the unit's variables have, described once each.
	if (mpcUnit->HasLineTable())
	{
		mpcUnit->GetDebugWriter()->AppendTypes(mpcUnit->GetCode());
	}

	//A runtime routine the unit calls only if the program has it (a deleting destructor's operator delete, in a
	//program that may never delete) is a weak name, unless something else in the unit needs it.
	for (ui = 0; ui < maszUnitWeak.NumElements(); ui++)
	{
		if (mpcUnit->GetRuntimeCalls()->GetIndex(maszUnitWeak.GetText(ui)) == ARRAY_ELEMENT_NOT_FOUND)
		{
			mpcUnit->GetCode()->Append("\t\t.weak ")->Append(maszUnitWeak.GetText(ui))->AppendNewLine();
		}
	}
	maszUnitWeak.ReInit();

	for (ui = 0; ui < masWritten.NumElements(); ui++)
	{
		KillWritten(masWritten.Get(ui));
	}
	masWritten.ReInit();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A function added by CIRInterprocedural (a copy of the function uiFunction
// for a constant): written after the function (its marker straight after the
// function's), in a section of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCPP65IRFrontEnd::AddSpecialised(size uiFunction, CIRFunction* pcCopy)
{
	SCPP65IRWritten*	psWritten;
	CChars				szName;
	CChars				szMarker;
	size				uiMarker;
	size				uiMarkerLength;

	szName.Init(mcModule.GetSymbolName(pcCopy->muiSymbol));
	szMarker.Init(masWritten.Get(uiFunction)->szName);
	psWritten = masWritten.Add();
	psWritten->pcFunction = pcCopy;
	psWritten->szLabel.Init(szName.Text());
	psWritten->szName.Init(szMarker);
	psWritten->iResult = masWritten.Get(uiFunction)->iResult;
	szMarker.Kill();
	psWritten->uiPieces = 0;
	psWritten->pcBackend = NULL;
	psWritten->pcDefinition = masWritten.Get(uiFunction)->pcDefinition;
	psWritten->uiFingerprint = 0;
	CopyVariables(psWritten, masWritten.Get(uiFunction));

	szMarker.Init(IR65_FRONT_END_MARKER);
	szMarker.Append((int)uiFunction);
	szMarker.Append(IR65_FRONT_END_MARKER);
	uiMarker = mpcUnit->GetCode()->Find(0, szMarker.Text());
	uiMarkerLength = szMarker.Length();
	szMarker.Kill();
	szMarker.Init();
	CCPPUnitData::AppendSection(&szMarker, "text", &szName, NULL);
	szMarker.Append(IR65_FRONT_END_MARKER);
	szMarker.Append((int)(masWritten.NumElements() - 1));
	szMarker.Append(IR65_FRONT_END_MARKER);
	if (uiMarker != ARRAY_ELEMENT_NOT_FOUND)
	{
		mpcUnit->GetCode()->Insert(uiMarker + uiMarkerLength, szMarker.Text());
	}
	else
	{
		mpcUnit->GetCode()->Append(szMarker);
	}
	szMarker.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szLabel is named in szText (not as the start of a longer name).
//
//////////////////////////////////////////////////////////////////////////
static bool IRLabelNamed(const char* szText, const char* szLabel)
{
	const char*	szAt;
	size		uiLength;
	char		c;

	uiLength = strlen(szLabel);
	for (szAt = strstr(szText, szLabel); szAt; szAt = strstr(szAt + 1, szLabel))
	{
		c = szAt[uiLength];
		if (!IsCPPNameCharacter(c) && (c != '.'))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing in the IR calls the function now: it goes, with its section line,
// unless the generator's code names it otherwise (a table of functions).
// True if it went.
//
//////////////////////////////////////////////////////////////////////////
bool CCPP65IRFrontEnd::RemoveSpecialised(size uiFunction)
{
	SCPP65IRWritten*	psWritten;
	CChars				szSection;
	size				uiMarker;
	size				uiSectionLength;
	bool				bNamed;

	psWritten = masWritten.Get(uiFunction);
	szSection.Init();
	CCPPUnitData::AppendSection(&szSection, "text", &psWritten->szLabel, NULL);
	uiSectionLength = szSection.Length();
	szSection.Append(IR65_FRONT_END_MARKER);
	szSection.Append((int)uiFunction);
	szSection.Append(IR65_FRONT_END_MARKER);
	uiMarker = mpcUnit->GetCode()->Find(0, szSection.Text());
	if (uiMarker != ARRAY_ELEMENT_NOT_FOUND)
	{
		mpcUnit->GetCode()->Remove(uiMarker, uiMarker + uiSectionLength);
	}
	bNamed = IRLabelNamed(mpcUnit->GetCode()->Text(), psWritten->szLabel.Text());
	if (bNamed)
	{
		if (uiMarker != ARRAY_ELEMENT_NOT_FOUND)
		{
			szSection.SetLength(uiSectionLength);
			mpcUnit->GetCode()->Insert(uiMarker, szSection.Text());
		}
	}
	else
	{
		mcModule.RemoveFunction(psWritten->pcFunction);
		psWritten->pcFunction = NULL;
		CCPP65Assembly::PutCode(mpcUnit->GetSpillStore(), mpcUnit->GetSpillUnit(), uiFunction, "", 0, &psWritten->uiPieces);
	}
	szSection.Kill();
	return !bNamed;
}


//////////////////////////////////////////////////////////////////////////
//
// The unit's functions, for CIRInterprocedural: those written, in order.
//
//////////////////////////////////////////////////////////////////////////
size CCPP65IRFrontEnd::NumUnitFunctions(void)
{
	return masWritten.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CIRFunction* CCPP65IRFrontEnd::GetUnitFunction(size uiFunction)
{
	return masWritten.Get(uiFunction)->pcFunction;
}


//////////////////////////////////////////////////////////////////////////
//
// A hash (32 bit FNV-1a) of the function's IR as printed: the same code
// gives the same hash in every build.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCPP65IRFrontEnd::Fingerprint(CIRFunction* pcFunction)
{
	CChars			szText;
	uint32			uiHash;

	szText.Init();
	PrintFunction(pcFunction, &szText, false);
	uiHash = FNVHash32(szText.Text(), szText.Length());
	szText.Kill();
	return uiHash;
}


//////////////////////////////////////////////////////////////////////////
//
// The profile the back end is to finish the function with (its frame on a
// page when measured to be worth it), NULL for none.  A profile that
// measured other code (another fingerprint: the function changed since)
// isn't used for it, so its frame is estimated as without one.
//
//////////////////////////////////////////////////////////////////////////
CAsmProfile* CCPP65IRFrontEnd::FrameProfile(SCPP65IRWritten* psWritten)
{
	CAsmProfile*			pcProfile;
	SAsmFunctionProfile*	psFunction;

	pcProfile = mpcUnit->GetFrameProfile();
	if (!pcProfile || (psWritten->uiFingerprint == 0))
	{
		return pcProfile;
	}
	psFunction = pcProfile->Get(psWritten->szLabel.Text());
	if (psFunction && (psFunction->uiHash != 0) && (psFunction->uiHash != psWritten->uiFingerprint))
	{
		return NULL;
	}
	return pcProfile;
}


//////////////////////////////////////////////////////////////////////////
//
// The profile the inliner is guided by: the generator's, for a target that
// is guided by one (CCPPTarget::UsesProfile).  NULL for none.
//
//////////////////////////////////////////////////////////////////////////
CAsmProfile* CCPP65IRFrontEnd::InliningProfile(void)
{
	return mpcUnit->GetTarget()->UsesProfile() ? mpcUnit->GetFrameProfile() : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The cycles of the profiled run (CIRInlineProfile).
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPP65IRFrontEnd::ProfileCycles(void)
{
	return InliningProfile() ? InliningProfile()->NumCycles() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How often the profiled run made the call (CIRInlineProfile): how often
// its source line's code was entered in the caller, when the profile has
// the caller as it is now (the same fingerprint), or else (the caller
// wasn't run, or the call is in code inlined from another function) in
// every function.  IR_INLINE_UNKNOWN when the caller's profile is of other
// code or the call has no source line.
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPP65IRFrontEnd::CallCount(CIRFunction* pcCaller, SIRInstruction* psCall)
{
	CAsmProfile*			pcProfile;
	SAsmFunctionProfile*	psFunction;
	SAsmLineProfile*		psLine;
	SCPP65IRWritten*		psWritten;
	CSourceFile*			pcFile;
	const char*				szLabel;
	int						iLine;
	size					ui;
	uint64					ulliCount;
	uint64					ulliEntered;
	uint32					uiToken;

	pcProfile = InliningProfile();
	uiToken = pcCaller->SourceToken(psCall->uiSource);
	if (!pcProfile || (uiToken == 0) || !SourceLine((int)uiToken - 1, &pcFile, &iLine))
	{
		return IR_INLINE_UNKNOWN;
	}
	szLabel = mcModule.GetSymbolName(pcCaller->muiSymbol);
	psFunction = pcProfile->Get(szLabel);
	if (pcCaller != mpcProfiledCaller)
	{
		//The caller's fingerprint (when it was written) against the profile's.
		mpcProfiledCaller = pcCaller;
		mbProfiledCaller = false;
		for (ui = 0; psFunction && (ui < masWritten.NumElements()); ui++)
		{
			psWritten = masWritten.Get(ui);
			if (psWritten->pcFunction == pcCaller)
			{
				mbProfiledCaller = (psFunction->uiHash == 0) || (psFunction->uiHash == psWritten->uiFingerprint);
				break;
			}
		}
	}
	if (psFunction && !mbProfiledCaller)
	{
		return IR_INLINE_UNKNOWN;
	}
	psLine = psFunction ? pcProfile->GetLine(szLabel, pcFile->FullName(), (uint32)iLine + 1) : NULL;
	if (psLine)
	{
		ulliCount = psLine->ulliEntries;
	}
	else
	{
		ulliCount = pcProfile->LineEntries(pcFile->FullName(), (uint32)iLine + 1);
	}
	if (psFunction && (ulliCount == 0))
	{
		//A call the profiled build inlined left its line no code: its callee's lines ran in the caller instead.  (A
		//call that stayed a call has its own count, even when another call of the callee there was inlined.)
		ulliEntered = InlinedEntries(pcProfile, szLabel, psCall);
		ulliCount = (ulliEntered > ulliCount) ? ulliEntered : ulliCount;
	}
	return ulliCount;
}


//////////////////////////////////////////////////////////////////////////
//
// How often the code of psCall's callee (a function of this unit) ran in
// the function szLabel, as the most entries of any of its entry block's
// source lines there: how often the profiled build entered a copy of it
// that it inlined there (the entry block's first line may be another
// function's, inlined into the callee).  0 if not known.
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPP65IRFrontEnd::InlinedEntries(CAsmProfile* pcProfile, const char* szLabel, SIRInstruction* psCall)
{
	CIRFunction*			pcCallee;
	CIRBlock*				pcEntry;
	SAsmLineProfile*		psLine;
	CSourceFile*			pcFile;
	uint32					uiSource;
	uint64					ulliMost;
	int						iLine;
	size					ui;

	if ((psCall->uiOpcode != IRO_Call) || !psCall->asArguments[0].IsSymbol())
	{
		return 0;
	}
	pcCallee = mcModule.FindFunction(psCall->asArguments[0].Index());
	if (!pcCallee || (pcCallee->NumBlocks() == 0))
	{
		return 0;
	}
	pcEntry = pcCallee->GetBlock(0);
	ulliMost = 0;
	for (ui = 0; ui <= pcEntry->masInstructions.NumElements(); ui++)
	{
		uiSource = pcCallee->SourceToken((ui < pcEntry->masInstructions.NumElements()) ? pcEntry->masInstructions.Get(ui)->uiSource : pcEntry->msJump.uiSource);
		if ((uiSource != 0) && SourceLine((int)uiSource - 1, &pcFile, &iLine))
		{
			psLine = pcProfile->GetLine(szLabel, pcFile->FullName(), (uint32)iLine + 1);
			if (psLine && (psLine->ulliEntries > ulliMost))
			{
				ulliMost = psLine->ulliEntries;
			}
		}
	}
	return ulliMost;
}
