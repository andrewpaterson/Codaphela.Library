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
	maulliHashes.Init();
	mpsRecord = NULL;
	mpsBefore = NULL;
	mcLost.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Kill(void)
{
	mcLost.Kill();
	maulliHashes.Kill();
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
	mcLost.ReInit();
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
	size			ui;

	mcMutex.Lock();
	if ((muiTurn == uiTurn) && mpsRecord)
	{
		//Before the next turn starts, which may be that of one of them.
		mcMutex.Unlock();
		ResumeChanged();
		mcMutex.Lock();
	}
	while (muiTurn < uiTurn)
	{
		mcTurnChanged.Wait(&mcMutex);
	}
	pvNext = NULL;
	if (muiTurn == uiTurn)
	{
		mpsRecord = NULL;
		mpsBefore = NULL;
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
// In a unit's turn: whether a function the unit looked for before its turn
// and didn't find has been exported since, or more is known now of a symbol
// it took with one it did find (the unit must do its work again, in its
// turn).  With SetForceMisses each turn misses the first time it asks.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::Missed(CIRImportsUse* pcUse)
{
	size	ui;
	int		iSymbol;
	bool	bMissed;

	bMissed = false;
	if (mbForceMisses && (muiForcedTurn != muiTurn))
	{
		muiForcedTurn = muiTurn;
		bMissed = true;
	}
	for (ui = 0; (ui < pcUse->maszNotFound.NumElements()) && !bMissed; ui++)
	{
		bMissed = Find(pcUse->maszNotFound.GetText(ui)) != NULL;
	}
	for (ui = 0; (ui < pcUse->mmMarks.NumElements()) && !bMissed; ui++)
	{
		iSymbol = mcModule.FindSymbol(pcUse->mmMarks.GetKey(ui));
		bMissed = (iSymbol < 0) || ((mcModule.GetSymbolAttributes((uint32)iSymbol) & IRSA_Carried) != *pcUse->mmMarks.GetValue(ui));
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
// those resumes it.  A unit that arrives to replay psReplay is resumed
// stale when something it took is found to have changed (ResumeChanged),
// and is stale already if that has been; NULL for one that doesn't.
//
//////////////////////////////////////////////////////////////////////////
EIRArrival CIRImports::Arrive(size uiTurn, void* pvUnit, CArrayChars* paszNotFound, SIRImportsTurn* psReplay)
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
	if (muiTurn >= uiTurn)
	{
		eArrival = IRA_Turn;
	}
	else if ((pcNotFound && AnyFound(paszNotFound)) || (psReplay && !MayBeAsFound(psReplay)))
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
		psParked->psReplay = psReplay;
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
// it are resumed, stale.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::ResumeStale(const char* szName)
{
	size				ui;
	SIRParkedUnit*		psParked;
	CArrayIRParkedUnits	asStale;
	size				uiLength;

	uiLength = strlen(szName);
	asStale.Init();
	mcMutex.Lock();
	for (ui = masParked.NumElements(); ui > 0; ui--)
	{
		psParked = masParked.Get(ui - 1);
		if (psParked->pcNotFound && psParked->pcNotFound->Contains(szName, uiLength))
		{
			asStale.Add(psParked);
			masParked.RemoveAt(ui - 1);
			muiStale++;
		}
	}
	mcMutex.Unlock();
	ResumeStale(&asStale);
	asStale.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The units, no longer parked, are resumed as stale.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::ResumeStale(CArrayIRParkedUnits* pasStale)
{
	size	ui;

	for (ui = 0; ui < pasStale->NumElements(); ui++)
	{
		KillParked(pasStale->Get(ui));
		mfResume(mpvResumeContext, pasStale->Get(ui)->pvUnit, true);
	}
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
// At the end of the turn of a unit that was compiled, and is recorded: if
// it gave something else than in the build before (mpsBefore), the units
// parked to replay that can't any more are resumed, stale.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::ResumeChanged(void)
{
	CArrayIRParkedUnits	asStale;
	SIRParkedUnit*		psParked;
	const char*			szName;
	size				ui;

	if (mpsBefore && mpsRecord->GivesAs(mpsBefore))
	{
		return;
	}
	asStale.Init();
	mcMutex.Lock();
	for (ui = 0; mpsBefore && (ui < mpsBefore->asExported.NumElements()); ui++)
	{
		szName = mpsBefore->asExported.Get(ui)->szName.Text();
		if (!Find(szName))
		{
			mcLost.FindOrAddIndex(szName);
		}
	}
	for (ui = masParked.NumElements(); ui > 0; ui--)
	{
		psParked = masParked.Get(ui - 1);
		if (psParked->psReplay && !MayBeAsFound(psParked->psReplay))
		{
			asStale.Add(psParked);
			masParked.RemoveAt(ui - 1);
			muiStale++;
		}
	}
	mcMutex.Unlock();
	ResumeStale(&asStale);
	asStale.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a unit's turn: what it exports from now to the turn's end goes in
// psRecord.  psBefore is what was recorded of the unit in the build before,
// NULL if nothing was: units waiting to replay that took from it what
// has changed needn't wait for their turns (ResumeChanged).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Record(SIRImportsTurn* psRecord, SIRImportsTurn* psBefore)
{
	mpsRecord = psRecord;
	mpsBefore = psBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// In a unit's turn: whether compiled in it the unit would take from the
// imports what it took when psTurn was recorded, and would export the same
// functions but for those another unit has exported already.  Before its
// turn (not bInTurn) what the imports haven't yet may still come, unless it
// is a function that is lost (mcLost); what they have that the unit didn't
// find stays.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::IsAsFound(SIRImportsTurn* psTurn, bool bInTurn)
{
	CIRFunction*	pcFunction;
	const char*		szName;
	uint64			ulliValue;
	uint8			uiKnown;
	size			uiPosition;
	int				iSymbol;

	uiPosition = 0;
	while ((szName = psTurn->cFound.Next(&uiPosition, &ulliValue)) != NULL)
	{
		pcFunction = Find(szName);
		if (pcFunction ? (GetFunctionHash(pcFunction) != ulliValue) : (bInTurn || mcLost.HasKey(szName)))
		{
			return false;
		}
	}
	uiPosition = 0;
	while ((szName = psTurn->cNotFound.Next(&uiPosition)) != NULL)
	{
		if (Find(szName))
		{
			return false;
		}
	}
	uiPosition = 0;
	while ((szName = psTurn->cPresent.Next(&uiPosition)) != NULL)
	{
		if (!Find(szName) && (bInTurn || mcLost.HasKey(szName)))
		{
			return false;
		}
	}
	uiPosition = 0;
	while ((szName = psTurn->cMarks.Next(&uiPosition, &ulliValue)) != NULL)
	{
		iSymbol = mcModule.FindSymbol(szName);
		uiKnown = (iSymbol >= 0) ? (mcModule.GetSymbolAttributes((uint32)iSymbol) & IRSA_Carried) : (uint8)0;
		if (bInTurn ? ((iSymbol < 0) || (uiKnown != (uint8)ulliValue)) : ((uiKnown & ~(uint8)ulliValue) != 0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Before a unit's turn, holding mcMutex: whether psTurn may still be as the
// unit would find things in it (IsAsFound).
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::MayBeAsFound(SIRImportsTurn* psTurn)
{
	bool	bResult;

	BeginRead();
	bResult = IsAsFound(psTurn, false);
	EndRead();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// In a unit's turn: exports what psTurn recorded, as exporting its functions
// one by one (Export) would.  False if they couldn't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::Replay(SIRImportsTurn* psTurn)
{
	SIRImportsFunction*	psFunction;
	CArrayChars			aszExported;
	const char*			szName;
	uint64				ulliValue;
	size				uiPosition;
	size				ui;
	int					iSymbol;
	bool				bResult;

	bResult = true;
	aszExported.Init();
	mcModuleLock.Lock();
	for (ui = 0; bResult && (ui < psTurn->asExported.NumElements()); ui++)
	{
		psFunction = psTurn->asExported.Get(ui);
		if (!Find(psFunction->szName.Text()))
		{
			bResult = ParseFunction(psFunction->szText.Text(), psFunction->szName.Text(), psFunction->ulliHash);
			aszExported.Add(psFunction->szName.Text());
		}
	}
	uiPosition = 0;
	while (aszExported.NumElements() && ((szName = psTurn->cKnown.Next(&uiPosition, &ulliValue)) != NULL))
	{
		iSymbol = mcModule.FindSymbol(szName);
		if (iSymbol >= 0)
		{
			mcModule.SetSymbolAttributes((uint32)iSymbol, (uint8)ulliValue);
		}
	}
	mcModuleLock.Unlock();

	for (ui = 0; ui < aszExported.NumElements(); ui++)
	{
		ResumeStale(aszExported.GetText(ui));
	}
	aszExported.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is exported, and the first turn is next (no unit is compiling).
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::Restart(void)
{
	mcModule.Kill();
	mcModule.Init();
	mcModule.AddDefaultSpace();
	maulliHashes.ReInit();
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
	SIRImportsFunction*	psFunction;
	const char*			szName;
	CChars				szText;
	CIRPrinter			cPrinter;
	uint64				ulliHash;
	bool				bResult;
	size				ui;
	int					iSymbol;

	if (!IsExportable(pcModule, pcFunction))
	{
		return false;
	}
	szName = pcModule->GetSymbolName(pcFunction->muiSymbol);
	if (Find(szName))
	{
		if (mpsRecord)
		{
			mpsRecord->cPresent.Add(szName);
		}
		return false;
	}
	szText.Init();
	cPrinter.Init(pcModule, &szText);
	cPrinter.PrintFunction(pcFunction);
	cPrinter.Kill();
	ulliHash = FNVHash64(szText.Text(), szText.Length());
	mcModuleLock.Lock();
	bResult = ParseFunction(szText.Text(), szName, ulliHash);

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
			mcModule.CopySymbolAttributes((uint32)iSymbol, pcModule, (uint32)ui, IRSA_Carried);
		}
	}
	mcModuleLock.Unlock();
	if (mpsRecord)
	{
		if (mpsRecord->asExported.NumElements() == 0)
		{
			RecordKnown(pcModule);
		}
		psFunction = mpsRecord->asExported.Add();
		psFunction->szName.Init(szName);
		psFunction->szText.Init(szText.Text());
		psFunction->ulliHash = ulliHash;
	}
	szText.Kill();
	if (bResult)
	{
		ResumeStale(szName);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the function szText is the IR text of, named szName, with its hash
// (GetFunctionHash).  Holding mcModuleLock.
//
//////////////////////////////////////////////////////////////////////////
bool CIRImports::ParseFunction(const char* szText, const char* szName, uint64 ulliHash)
{
	CIRParser	cParser;
	CCPPErrors	cErrors;
	bool		bResult;
	size		uiHashes;
	int			iSymbol;

	cErrors.Init();
	cParser.Init(&mcModule, &cErrors, "imports");
	bResult = cParser.Parse(szText);
	cParser.Kill();
	cErrors.Kill();
	iSymbol = mcModule.FindSymbol(szName);
	if (iSymbol < 0)
	{
		return false;
	}
	uiHashes = maulliHashes.NumElements();
	if (uiHashes < mcModule.maszSymbols.NumElements())
	{
		maulliHashes.Resize(mcModule.maszSymbols.NumElements());
		memset(maulliHashes.Get(uiHashes), 0, (maulliHashes.NumElements() - uiHashes) * sizeof(uint64));
	}
	*maulliHashes.Get((size)iSymbol) = ulliHash;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What pcModule, the unit's, knows of every symbol that isn't the unit's own
// goes with each function it exports to those of them the imports have: all
// of it is recorded, as in another build the imports may have others.
//
//////////////////////////////////////////////////////////////////////////
void CIRImports::RecordKnown(CIRModule* pcModule)
{
	size	ui;
	uint8	uiKnown;

	for (ui = 0; ui < pcModule->maszSymbols.NumElements(); ui++)
	{
		uiKnown = pcModule->GetSymbolAttributes((uint32)ui) & IRSA_Carried;
		if (uiKnown && !IsLocalSymbol(pcModule, (uint32)ui))
		{
			mpsRecord->cKnown.Add(pcModule->GetSymbolName((uint32)ui), uiKnown);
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
// A hash of the exported function's text: another function of its name, in
// another build, has another.
//
//////////////////////////////////////////////////////////////////////////
uint64 CIRImports::GetFunctionHash(CIRFunction* pcFunction)
{
	return *maulliHashes.Get(pcFunction->muiSymbol);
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
