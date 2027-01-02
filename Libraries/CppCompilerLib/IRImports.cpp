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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FNVHash.h"
#include "IRPrinter.h"
#include "IRParser.h"
#include "IRInliner.h"
#include "IRImports.h"


//////////////////////////////////////////////////////////////////////////
//
// Functions of up to uiMaxInstructions instructions are kept (the most the
// inliner takes, CIRInliner's loop limit).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Init(size uiMaxInstructions)
{
	mcModule.Init();
	mcModule.AddDefaultSpace();
	muiMaxInstructions = uiMaxInstructions;
	mcMutex.Init();
	mcTurnChanged.Init();
	muiTurn = 0;
	mcModuleLock.Init();
	muiMissed = 0;
	muiStale = 0;
	muiParked = 0;
	mbForceMisses = false;
	masParked.Init();
	mfResume = NULL;
	mpvResumeContext = NULL;
	muiForcedTurn = SIZE_MAX;
	mbRecording = false;
	mszExported.Init();
	mulliBefore = FNV_HASH64_START;
	masTurns.Init();
	mbReplaying = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masTurns.NumElements(); ui++)
	{
		masTurns.Get(ui)->szFunctions.Kill();
	}
	masTurns.Kill();
	mszExported.Kill();
	masParked.Kill();
	mcModuleLock.Kill();
	mcTurnChanged.Kill();
	mcMutex.Kill();
	mcModule.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first unit compiled next has turn 0.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::ResetTurns(void)
{
	mcMutex.Lock();
	muiTurn = 0;
	muiForcedTurn = SIZE_MAX;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for turn uiTurn: the units before it have ended theirs.  Compiled one after another, it is uiTurn's turn
// already.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::BeginTurn(size uiTurn)
{
	mcMutex.Lock();
	while (muiTurn < uiTurn)
	{
		mcTurnChanged.Wait(&mcMutex);
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Ends turn uiTurn (waiting for it first): the next unit's begins (it is resumed if it was parked, Arrive).  A unit
// ends its turn when it has exported its functions, and again when it has finished (it may have stopped before it
// took its turn); the second time does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::EndTurn(size uiTurn)
{
	void*			pvNext;
	SIRParkedUnit	sNext;
	SIRParkedUnit*	psParked;
	SIRImportsTurn*	psTurn;
	size			ui;

	mcMutex.Lock();
	while (muiTurn < uiTurn)
	{
		mcTurnChanged.Wait(&mcMutex);
	}
	pvNext = NULL;
	if (muiTurn == uiTurn)
	{
		if (mbRecording)
		{
			psTurn = masTurns.Add();
			psTurn->ulliBefore = mulliBefore;
			psTurn->szFunctions.Init(mszExported.Text());
			mulliBefore = FNVHash64(mszExported.Text(), mszExported.Length(), mulliBefore);
			mszExported.Clear();
		}
		muiTurn++;
		mcTurnChanged.WakeAll();

		//The next unit, if it is parked, has its turn.
		for (ui = 0; ui < masParked.NumElements(); ui++)
		{
			psParked = masParked.Get(ui);
			if (psParked->uiTurn == muiTurn)
			{
				sNext = *psParked;
				pvNext = sNext.pvUnit;
				masParked.RemoveAt(ui);
				break;
			}
		}
	}
	mcMutex.Unlock();

	if (pvNext)
	{
		KillParked(&sNext);
		mfResume(mpvResumeContext, pvNext, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Functions are found (and read) before the unit's turn, while the unit
// whose turn it is may export: between BeginRead and EndRead they don't
// change.  In its turn a unit needn't (only it exports).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::BeginRead(void)
{
	mcModuleLock.LockShared();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::EndRead(void)
{
	mcModuleLock.UnlockShared();
}


//////////////////////////////////////////////////////////////////////////
//
// In a unit's turn: whether a function named in paszNotFound, which the
// unit looked for before its turn and didn't find, has been exported since
// (the unit must do its work again, in its turn).  With SetForceMisses each
// turn misses the first time it asks.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::Missed(CArrayChars* paszNotFound)
{
	size	ui;
	bool	bMissed;

	bMissed = false;
	if (mbForceMisses && (muiForcedTurn != muiTurn))
	{
		muiForcedTurn = muiTurn;
		bMissed = true;
	}
	for (ui = 0; (ui < paszNotFound->NumElements()) && !bMissed; ui++)
	{
		bMissed = Find(paszNotFound->GetText(ui)) != NULL;
	}
	if (bMissed)
	{
		muiMissed++;
	}
	return bMissed;
}


//////////////////////////////////////////////////////////////////////////
//
// Arriving units are resumed by fResume (with pvContext): it mustn't wait
// for the unit (it gives it to another thread, or runs it).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::SetResume(IRImportsResume fResume, void* pvContext)
{
	mfResume = fResume;
	mpvResumeContext = pvContext;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function named in paszNames has been exported.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::AnyFound(CArrayChars* paszNames)
{
	size	ui;
	bool	bFound;

	bFound = false;
	BeginRead();
	for (ui = 0; (ui < paszNames->NumElements()) && !bFound; ui++)
	{
		bFound = Find(paszNames->GetText(ui)) != NULL;
	}
	EndRead();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The unit pvUnit arrives at turn uiTurn.  IRA_Turn if it is its turn (it
// goes on).  Otherwise it is parked (IRA_Parked: the caller lets it go, and
// the resume function gets it later), unless a function named in
// paszNotFound (which it looked for and didn't find, NULL for none to
// watch) has been exported already (IRA_Stale).  Parked, it is resumed in
// its turn, or as stale as soon as one of them is exported.  Only one of
// those resumes it.  With bReplay the unit arrives to replay its functions
// (Replay), and is stale if that has been given up (StopReplaying).
//
//////////////////////////////////////////////////////////////////////////
EIRArrival CIRImports::Arrive(size uiTurn, void* pvUnit, CArrayChars* paszNotFound, bool bReplay)
{
	SIRParkedUnit*	psParked;
	CNameSet*		pcNotFound;
	size			ui;
	EIRArrival		eArrival;

	pcNotFound = NULL;
	if (paszNotFound && (paszNotFound->NumElements() > 0))
	{
		pcNotFound = NewMalloc<CNameSet>();
		pcNotFound->Init();
		for (ui = 0; ui < paszNotFound->NumElements(); ui++)
		{
			pcNotFound->Add(paszNotFound->GetText(ui), paszNotFound->Get(ui)->Length());
		}
	}

	//Checked and parked together: an export after the check tells the parked unit (CIRImports::Exported waits for
	//the mutex), one before is found.  Once parked another thread may resume it (and free paszNotFound).
	mcMutex.Lock();
	eArrival = IRA_Parked;
	if (bReplay && !mbReplaying)
	{
		eArrival = IRA_Stale;
	}
	else if (muiTurn >= uiTurn)
	{
		eArrival = IRA_Turn;
	}
	else if (pcNotFound && AnyFound(paszNotFound))
	{
		muiStale++;
		eArrival = IRA_Stale;
	}
	else
	{
		muiParked++;
		psParked = masParked.Add();
		psParked->uiTurn = uiTurn;
		psParked->pvUnit = pvUnit;
		psParked->pcNotFound = pcNotFound;
		psParked->bReplay = bReplay;
	}
	mcMutex.Unlock();

	if ((eArrival != IRA_Parked) && pcNotFound)
	{
		pcNotFound->Kill();
		free(pcNotFound);
	}
	return eArrival;
}


//////////////////////////////////////////////////////////////////////////
//
// szName was exported: the parked units that looked for it and didn't find
// it are resumed, stale.  With NULL those waiting to replay their functions
// are (StopReplaying).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::ResumeStale(const char* szName)
{
	size				ui;
	SIRParkedUnit*		psParked;
	CArrayIRParkedUnits	asStale;
	size				uiLength;
	bool				bStale;

	uiLength = szName ? strlen(szName) : 0;
	asStale.Init();
	mcMutex.Lock();
	for (ui = masParked.NumElements(); ui > 0; ui--)
	{
		psParked = masParked.Get(ui - 1);
		bStale = szName ? (psParked->pcNotFound && psParked->pcNotFound->Contains(szName, uiLength)) : psParked->bReplay;
		if (bStale)
		{
			asStale.Add(psParked);
			masParked.RemoveAt(ui - 1);
			muiStale += szName ? 1 : 0;
		}
	}
	mcMutex.Unlock();

	for (ui = 0; ui < asStale.NumElements(); ui++)
	{
		psParked = asStale.Get(ui);
		KillParked(psParked);
		mfResume(mpvResumeContext, psParked->pvUnit, true);
	}
	asStale.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// psParked is no longer parked: the names it waited for are freed.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::KillParked(SIRParkedUnit* psParked)
{
	if (psParked->pcNotFound)
	{
		psParked->pcNotFound->Kill();
		free(psParked->pcNotFound);
		psParked->pcNotFound = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each turn's exports are recorded from now on (GetTurn).  Called before the
// first turn.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Record(void)
{
	mbRecording = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The turns from now on aren't recorded; those that were stay.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::StopRecording(void)
{
	mbRecording = false;
}


//////////////////////////////////////////////////////////////////////////
//
// What turn uiTurn exported, once it has ended.
//
//////////////////////////////////////////////////////////////////////////
SIRImportsTurn* CIRImports::GetTurn(size uiTurn)
{
	return masTurns.Get(uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// In a unit's turn, with Record: whether the turns before it exported what
// they had when a turn was recorded with ulliBefore.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::IsAsBefore(uint64 ulliBefore) const
{
	return mulliBefore == ulliBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// In a unit's turn: exports the functions a turn recorded (GetTurn's
// szFunctions), as exporting them one by one (Export) did.  False if
// they couldn't be read: the imports may then have some of them.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::Replay(const char* szFunctions)
{
	CIRParser		cParser;
	CCPPErrors		cErrors;
	CIRFunction*	pcFunction;
	bool			bResult;
	size			uiFirst;
	size			uiEnd;
	size			ui;

	if (StrEmpty(szFunctions))
	{
		return true;
	}
	mcModuleLock.Lock();
	uiFirst = mcModule.NumFunctions();
	cErrors.Init();
	cParser.Init(&mcModule, &cErrors, "imports");
	bResult = cParser.Parse(szFunctions);
	cParser.Kill();
	cErrors.Kill();
	uiEnd = mcModule.NumFunctions();
	mcModuleLock.Unlock();

	if (mbRecording)
	{
		mszExported.Append(szFunctions);
	}
	for (ui = uiFirst; ui < uiEnd; ui++)
	{
		pcFunction = mcModule.GetFunction(ui);
		ResumeStale(mcModule.GetSymbolName(pcFunction->muiSymbol));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A unit in its turn found that the functions exported before it aren't those
// it was recorded with (IsAsBefore), so no unit after it will find them so
// either: those waiting to replay theirs are resumed now, stale, to be
// compiled, and those that arrive later are stale at once.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::StopReplaying(void)
{
	mcMutex.Lock();
	mbReplaying = false;
	mcMutex.Unlock();
	ResumeStale(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is exported, and the first turn is next (no unit is compiling).
// The turns recorded stay, to be replayed.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Restart(void)
{
	mcModule.Kill();
	mcModule.Init();
	mcModule.AddDefaultSpace();
	ResetTurns();
}


//////////////////////////////////////////////////////////////////////////
//
// How many times units found they had missed a function before their turn
// (Arrive).
//
//////////////////////////////////////////////////////////////////////////
size CIRImports::NumStale(void) const
{
	return muiStale;
}


//////////////////////////////////////////////////////////////////////////
//
// How many times a unit waited for its turn without a thread (Arrive).
//
//////////////////////////////////////////////////////////////////////////
size CIRImports::NumParked(void) const
{
	return muiParked;
}


//////////////////////////////////////////////////////////////////////////
//
// How many times a unit's turn found it had missed a function (Missed).
//
//////////////////////////////////////////////////////////////////////////
size CIRImports::NumMissed(void) const
{
	return muiMissed;
}


//////////////////////////////////////////////////////////////////////////
//
// For testing: every unit's turn takes it as having missed a function once
// (the unit does its work again in its turn).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::SetForceMisses(bool bForceMisses)
{
	mbForceMisses = bForceMisses;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether sValue is a symbol local to pcModule's unit (a static global or
// function, a static local, a string's label): another unit can't name it.
// The front end marks those it doesn't define as IR (CIRModule::SetLocal).
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::IsLocalSymbol(CIRModule* pcModule, SIRReference sValue)
{
	return sValue.IsSymbol() && IsLocalSymbol(pcModule, sValue.Index());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcModule's symbol uiSymbol is local to its unit (as above).
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::IsLocalSymbol(CIRModule* pcModule, uint32 uiSymbol)
{
	CIRGlobal*		pcGlobal;
	CIRFunction*	pcFunction;

	if (pcModule->IsLocal(uiSymbol))
	{
		return true;
	}
	pcGlobal = pcModule->FindGlobal(uiSymbol);
	pcFunction = pcModule->FindFunction(uiSymbol);
	return (pcGlobal && (pcGlobal->muiAttributes & IRA_Local)) || (pcFunction && (pcFunction->muiAttributes & IRA_Local));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's body can be copied to another unit: it has one, is
// small, has external linkage and names no symbol local to pcModule's unit.
// The functions it calls are the same symbols in any unit (a call of a
// forwarder inlined is a call of what it forwards to).
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::IsExportable(CIRModule* pcModule, CIRFunction* pcFunction)
{
	CIRBlock*		pcBlock;
	SIRInstruction*	psInstruction;
	SIRPhi*			psPhi;
	size			ui;
	size			uiIndex;
	size			uiArgument;

	if ((pcFunction->NumBlocks() == 0) || (pcFunction->muiAttributes & (IRA_Local | IRA_Weak | IRA_Variadic)) ||
		(CIRInliner::NumInstructions(pcFunction) > muiMaxInstructions))
	{
		return false;
	}
	for (ui = 0; ui < pcFunction->NumBlocks(); ui++)
	{
		pcBlock = pcFunction->GetBlock(ui);
		for (uiIndex = 0; uiIndex < pcBlock->masInstructions.NumElements(); uiIndex++)
		{
			psInstruction = pcBlock->masInstructions.Get(uiIndex);
			if (IsLocalSymbol(pcModule, psInstruction->asArguments[0]) || IsLocalSymbol(pcModule, psInstruction->asArguments[1]))
			{
				return false;
			}
		}
		for (uiIndex = 0; uiIndex < pcBlock->masPhis.NumElements(); uiIndex++)
		{
			psPhi = pcBlock->masPhis.Get(uiIndex);
			for (uiArgument = 0; uiArgument < psPhi->asArguments.NumElements(); uiArgument++)
			{
				if (IsLocalSymbol(pcModule, psPhi->asArguments.Get(uiArgument)->sValue))
				{
					return false;
				}
			}
		}
		if (IsLocalSymbol(pcModule, pcBlock->msJump.sArgument))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies pcFunction (of pcModule) in, through its text, if it can be
// inlined in other units and isn't in already.  True if it was copied.
// Only in the unit's turn (units reading before theirs wait for it).
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::Export(CIRModule* pcModule, CIRFunction* pcFunction)
{
	CChars		szText;
	CIRPrinter	cPrinter;
	CIRParser	cParser;
	CCPPErrors	cErrors;
	bool		bResult;
	size		ui;
	int			iSymbol;
	uint8		uiKnown;

	if (!IsExportable(pcModule, pcFunction) || Find(pcModule->GetSymbolName(pcFunction->muiSymbol)))
	{
		return false;
	}
	szText.Init();
	cPrinter.Init(pcModule, &szText);
	cPrinter.PrintFunction(pcFunction);
	cPrinter.Kill();
	mcModuleLock.Lock();
	cErrors.Init();
	cParser.Init(&mcModule, &cErrors, "imports");
	bResult = cParser.Parse(szText.Text());
	cParser.Kill();
	cErrors.Kill();
	if (mbRecording)
	{
		mszExported.Append(szText.Text());
	}
	szText.Kill();

	//What goes with the function's symbols into this module (IRSA_Carried): its restrict symbols stay restrict, the
	//functions it calls in registers are called in them, those that write nothing (itself too) still write nothing,
	//and those that never throw still don't.  Not what is known of the unit's local symbols: another unit's symbol
	//of the name (a static function of the same name, or an external one) is another thing, and a mark once here
	//stays (CopySymbolAttributes adds).
	for (ui = 0; ui < pcModule->maszSymbols.NumElements(); ui++)
	{
		iSymbol = ((pcModule->GetSymbolAttributes((uint32)ui) & IRSA_Carried) && !IsLocalSymbol(pcModule, (uint32)ui)) ? mcModule.FindSymbol(pcModule->GetSymbolName((uint32)ui)) : -1;
		if (iSymbol >= 0)
		{
			uiKnown = mcModule.GetSymbolAttributes((uint32)iSymbol);
			mcModule.CopySymbolAttributes((uint32)iSymbol, pcModule, (uint32)ui, IRSA_Carried);
			if (mbRecording)
			{
				RecordAttributes((uint32)iSymbol, uiKnown);
			}
		}
	}
	mcModuleLock.Unlock();
	if (bResult)
	{
		ResumeStale(pcModule->GetSymbolName(pcFunction->muiSymbol));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What exporting a function made known of the symbol uiSymbol, which had the
// attributes uiKnown, is recorded after it as the IR text's lines for
// them ("nowrites @name").
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::RecordAttributes(uint32 uiSymbol, uint8 uiKnown)
{
	uint8	uiAdded;
	size	ui;

	uiAdded = (uint8)(mcModule.GetSymbolAttributes(uiSymbol) & ~uiKnown);
	for (ui = 0; ui < IRSA_NumWritten; ui++)
	{
		if (uiAdded & gasIRSymbolAttributeNames[ui].uiAttribute)
		{
			mszExported.Append(gasIRSymbolAttributeNames[ui].szName);
			mszExported.Append(" @");
			mszExported.Append(mcModule.GetSymbolName(uiSymbol));
			mszExported.AppendNewLine();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function named szName, NULL when no unit exported it.
//
//////////////////////////////////////////////////////////////////////////
CIRFunction* CIRImports::Find(const char* szName)
{
	int				iSymbol;
	CIRFunction*	pcFunction;

	iSymbol = mcModule.FindSymbol(szName);
	if (iSymbol < 0)
	{
		return NULL;
	}
	pcFunction = mcModule.FindFunction((uint32)iSymbol);
	return (pcFunction && (pcFunction->NumBlocks() != 0)) ? pcFunction : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIRImports::NumFunctions(void) const
{
	return mcModule.NumFunctions();
}


//////////////////////////////////////////////////////////////////////////
//
// The module the functions were copied into (their symbols' names are
// pcModule's: CIRInliner maps them to the caller's).
//
//////////////////////////////////////////////////////////////////////////
CIRModule* CIRImports::GetModule(void)
{
	return &mcModule;
}
