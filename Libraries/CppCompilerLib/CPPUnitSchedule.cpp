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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/FNVHash.h"
#include "Project.h"
#include "CPPUnitCompiler.h"
#include "CPPUnitSchedule.h"


//////////////////////////////////////////////////////////////////////////
//
// The project pcProject's units compiled for pcBuild, into pcProgram's
// objects; their errors and warnings added to pszErrors and pszWarnings,
// their counts and times to pcStatistics.
//
//////////////////////////////////////////////////////////////////////////
//noinspection MemberNotInitialised: SetSpillDirectory makes it and points mpcSpillStore at it, which whatever uses it asks for first.
void CCPPUnitSchedule::Init(CCPPBuild* pcBuild, CCPPProgramLinker* pcProgram, CProject* pcProject, CChars* pszErrors, CChars* pszWarnings, CCPPCompileStatistics* pcStatistics)
{
	mpcBuild = pcBuild;
	mpcProgram = pcProgram;
	mpcProject = pcProject;
	mpszErrors = pszErrors;
	mpszWarnings = pszWarnings;
	mpcStatistics = pcStatistics;
	mcImports.Init(IR_IMPORT_INSTRUCTIONS);
	mcImports.SetResume(ResumeUnit, this);
	mpcUnitJobs = NULL;
	mcMemorySpillStore.Init();
	mpcSpillStore = &mcMemorySpillStore;
	mcHeaderIndex.Init();
	muiLazySkipped = 0;
	muiLazyLoaded = 0;
	muiLazyRead = 0;
	mpcJobs = NULL;
	mcCompilingMutex.Init();
	mcCompiledCondition.Init();
	muiCompiling = 0;
	muiUnitsFinished = 0;
	muiCompiledAgain = 0;
	mszUnitsFile.Init();
	mszUnitsMadeWith.Init();
	mcStored.Init();
	muiReplayed = 0;
	mapcWorkspaces.Init();
	mbUnitReports = false;
	masUnitReports.Init();
	miCancelled = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::Kill(void)
{
	if (mpcSpillStore == &mcIndexTreeSpillStore)
	{
		mcIndexTreeSpillStore.Kill();
	}
	KillWorkspaces();
	mapcWorkspaces.Kill();
	KillUnitReports(&masUnitReports);
	mcCompiledCondition.Kill();
	mcCompilingMutex.Kill();
	mcMemorySpillStore.Kill();
	mcHeaderIndex.Kill();
	mcStored.Kill();
	mszUnitsMadeWith.Kill();
	mszUnitsFile.Kill();
	mcImports.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The project's units are compiled by pcJobs: several at once by ThreadLib's
// CWorkerThreadJobs (the builder doesn't own them).  What is built is the
// same as without (though NumLazySkipped and NumLazyLoaded depend on how
// the units overlap).  NULL compiles them one at a time, as do jobs of one
// thread and a spill directory (SetSpillDirectory).  Set it before
// compiling.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::SetJobs(CJobs* pcJobs)
{
	mpcJobs = pcJobs;
}


//////////////////////////////////////////////////////////////////////////
//
// Each unit is reported as soon as it has finished compiling, with its
// errors and warnings (TakeUnitReports), so they can be shown while the
// others compile.  Its errors and warnings are then only in its report,
// not in GetErrors and GetWarnings, which keep what isn't a unit's (the
// link's, say).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::SetUnitReports(bool bUnitReports)
{
	mbUnitReports = bUnitReports;
}


//////////////////////////////////////////////////////////////////////////
//
// The units reported since the last time, in the order they finished,
// added to pasDest (KillUnitReports frees them).  Safe while Compile runs
// on another thread.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::TakeUnitReports(CArrayCPP65UnitReports* pasDest)
{
	size	i;

	mcCompilingMutex.Lock();
	for (i = 0; i < masUnitReports.NumElements(); i++)
	{
		pasDest->Add(masUnitReports.Get(i));
	}
	masUnitReports.ReInit();
	mcCompilingMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::KillUnitReports(CArrayCPP65UnitReports* pasReports)
{
	size				i;
	SCPP65UnitReport*	psReport;

	for (i = 0; i < pasReports->NumElements(); i++)
	{
		psReport = pasReports->Get(i);
		psReport->szWarnings.Kill();
		psReport->szErrors.Kill();
		psReport->szName.Kill();
	}
	pasReports->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit has finished compiling: with SetUnitReports it is reported, its
// errors and warnings (only the first time it is compiled, as FinishUnit
// adds them) given to the report rather than kept for FinishUnit.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ReportUnit(SCPP65CompiledUnit* psUnit, bool bFirst)
{
	SCPP65UnitReport	sReport;

	if (!mbUnitReports)
	{
		return;
	}
	sReport.szName.Init(psUnit->pcFile->ShortName());
	sReport.szErrors.Init(psUnit->szErrors);
	sReport.szWarnings.Init();
	if (bFirst)
	{
		sReport.szWarnings.Append(psUnit->szWarnings);
	}
	sReport.bAgain = !bFirst;
	psUnit->szErrors.ReInit();
	psUnit->szWarnings.ReInit();

	mcCompilingMutex.Lock();
	masUnitReports.Add(&sReport);
	mcCompilingMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumLazySkipped(void) const
{
	return muiLazySkipped;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumLazyLoaded(void) const
{
	return muiLazyLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the lazy declarations loaded were read as parsed before (in
// an earlier unit), not parsed again.
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumLazyRead(void) const
{
	return muiLazyRead;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the W65C816's units were compiled again because a function
// they call was exported after they were compiled (CompileUnits).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumCompiledAgain(void) const
{
	return muiCompiledAgain;
}


//////////////////////////////////////////////////////////////////////////
//
// How many units were compiled once where they would have been compiled again,
// having exported what an earlier build kept of them (SetUnitsFile).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumReplayed(void) const
{
	return muiReplayed;
}


//////////////////////////////////////////////////////////////////////////
//
// What the units compiled twice exported the first time is kept in szFile, for
// the next build to take from there (CCPPStoredUnits): a unit that hasn't
// changed, with the same functions exported before it, is then only
// compiled the second time.  What is built is the same.  The file is used
// only by a build given the same szMadeWith, which says what the units'
// keys (UnitKey) don't: which compiler this is, and which profile it uses.
// NULL, or an empty szMadeWith, for none.  Set it before compiling.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::SetUnitsFile(const char* szFile, const char* szMadeWith)
{
	mszUnitsFile.Set((szFile && !StrEmpty(szMadeWith)) ? szFile : "");
	mszUnitsMadeWith.Set(szMadeWith ? szMadeWith : "");
}


//////////////////////////////////////////////////////////////////////////
//
// How many times a unit, inlining before its turn, missed a
// function another unit exported meanwhile, and was generated again in its
// turn (CIRImports::Missed).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumImportsMissed(void) const
{
	return mcImports.NumMissed();
}


//////////////////////////////////////////////////////////////////////////
//
// How many times a unit found before its turn that it had missed
// a function another unit exported while it inlined, and was generated
// again then (CIRImports::Arrive).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumImportsStale(void) const
{
	return mcImports.NumStale();
}


//////////////////////////////////////////////////////////////////////////
//
// How many times a unit waited for its turn without a thread (CIRImports::
// Arrive).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumImportsParked(void) const
{
	return mcImports.NumParked();
}


//////////////////////////////////////////////////////////////////////////
//
// For testing: every unit is generated twice, as if it missed an
// imported function the first time.  The code is the same.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::SetForceImportsMissed(bool bForce)
{
	mcImports.SetForceMisses(bForce);
}


//////////////////////////////////////////////////////////////////////////
//
// Each unit's functions' code waits to be assembled in an evicting index
// tree in szDirectory (made, and removed by Kill), with at most uiCacheSize
// bytes of it in memory, instead of all in memory.  The code is the same.
// NULL for memory.  Set it before compiling.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::SetSpillDirectory(const char* szDirectory, lsize uiCacheSize)
{
	if (mpcSpillStore == &mcIndexTreeSpillStore)
	{
		mcIndexTreeSpillStore.Kill();
	}
	mpcSpillStore = &mcMemorySpillStore;
	if (StrEmpty(szDirectory))
	{
		return true;
	}
	if (!mcIndexTreeSpillStore.Init(szDirectory, uiCacheSize))
	{
		mpszErrors->Append("Can't make the spill directory ");
		mpszErrors->Append(szDirectory);
		mpszErrors->AppendNewLine();
		return false;
	}
	mpcSpillStore = &mcIndexTreeSpillStore;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Compiles the project's units, each into an object (of its library when it
// is linked as one).  Each unit is preprocessed just before it is compiled,
// and its tokens and source freed after, so only the units being compiled
// are kept (headers stay tokenised for the units after).
//
// The units are preprocessed and compiled by the jobs (SetJobs), several at
// once.  What they share is used as if they were compiled one after
// another: a header is tokenised by the first to include it (CCPPPreprocessor::
// TokeniseFile); their objects are added in order, here; the W65C816's
// small functions are found and exported in each unit's turn (mcImports);
// the header declarations they parse can't change what any of them is
// compiled to (mcHeaderIndex); and their errors and warnings are added in
// order at the end.  A unit that called one of those functions
// before it was exported is compiled again after them all, in another turn.
// With SetUnitsFile one whose first compile would give what it did in an
// earlier build exports that in its turn instead (CCPPUnitCompiler::Replay).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::CompileUnits(size uiUnits)
{
	CTranslationUnit*			pcFile;
	SProcessIter				sIter;
	CArrayCPP65CompiledUnits	apsUnits;
	SCPP65CompiledUnit*			psUnit;
	CSerialJobs					cSerialJobs;
	CJobs*						pcJobs;
	size						uiMaxCompiling;
	size						uiTurn;
	size						ui;
	bool						bResult;
	CFileUtil					cFileUtil;

	if (uiUnits == 0)
	{
		return true;
	}

	mpcProject->CreatePost();
	if (mpcBuild->HasListingDirectory())
	{
		cFileUtil.TouchDir(mpcBuild->GetListingDirectory());
	}
	pcJobs = UnitJobs(&cSerialJobs);
	mpcUnitJobs = pcJobs;
	uiMaxCompiling = (size)pcJobs->NumThreads() * 2;
	mcImports.ResetTurns();
	if (KeepsUnits())
	{
		mcImports.Record();
		mcStored.Read(mszUnitsFile.Text(), mszUnitsMadeWith.Text());
	}
	bResult = true;
	uiTurn = 0;
	apsUnits.Init();
	for (pcFile = mpcProject->Start(&sIter, (char*)mpcBuild->GetTarget()->GetConfigurationName()); pcFile; pcFile = mpcProject->Iterate(&sIter))
	{
		if (IsCancelled())
		{
			//The units started are the first ones, so none of them waits for the turn of one that isn't.
			break;
		}
		psUnit = NewMalloc<SCPP65CompiledUnit>();
		StartUnit(psUnit, pcFile, uiTurn, mpcSpillStore != &mcIndexTreeSpillStore);
		uiTurn++;
		apsUnits.Add(psUnit);
		psUnit->pcObject = mpcProgram->AddUnitObject(psUnit->pcFile);
		RunUnit(pcJobs, CompileUnitJob, psUnit, uiMaxCompiling);
	}
	pcJobs->Wait();
	for (ui = 0; ui < apsUnits.NumElements(); ui++)
	{
		psUnit = *apsUnits.Get(ui);
		FinishUnit(psUnit, true);
		bResult &= psUnit->bResult;
	}
	mcImports.StopRecording();

	//The units that call functions exported after they were compiled, compiled again in order.  A unit decides in its
	//turn if it calls only functions not yet exported (a unit before it may export one).
	if (bResult && !IsCancelled() && mpcBuild->GetTarget()->InlinesAcrossUnits())
	{
		for (ui = 0; ui < apsUnits.NumElements(); ui++)
		{
			psUnit = *apsUnits.Get(ui);
			if (psUnit->aszMissing.NumElements() == 0)
			{
				psUnit->eAgain = CPP65CA_No;
			}
			else
			{
				psUnit->eAgain = CalleeExported(psUnit) ? CPP65CA_Yes : CPP65CA_IfExported;
				RecordUnit(psUnit);
			}
		}
		for (ui = 0; ui < apsUnits.NumElements(); ui++)
		{
			psUnit = *apsUnits.Get(ui);
			if (psUnit->eAgain != CPP65CA_No)
			{
				psUnit->uiTurn = uiTurn;
				uiTurn++;
				psUnit->bResult = true;
				RunUnit(pcJobs, CompileUnitAgainJob, psUnit, uiMaxCompiling);
			}
		}
		pcJobs->Wait();
		for (ui = 0; ui < apsUnits.NumElements(); ui++)
		{
			psUnit = *apsUnits.Get(ui);
			if (psUnit->eAgain == CPP65CA_Yes)
			{
				if (psUnit->bReplayed)
				{
					muiReplayed++;
				}
				else
				{
					muiCompiledAgain++;
				}
				FinishUnit(psUnit, false);
				bResult &= psUnit->bResult;
			}
		}
		if (bResult && !IsCancelled())
		{
			bResult = CompileReplayed(&apsUnits, pcJobs, uiMaxCompiling);
		}
		if (bResult && !IsCancelled() && KeepsUnits())
		{
			WriteUnitsFile(&apsUnits);
		}
	}

	for (ui = 0; ui < apsUnits.NumElements(); ui++)
	{
		psUnit = *apsUnits.Get(ui);

		//What it tests, and that its object is C++'s, for CheckTested.
		mpcProgram->AddCompiled(psUnit->pcObject, &psUnit->aszTested);
		mpcBuild->AddLayouts(&psUnit->aszLayouts);
		psUnit->aszLayouts.Kill();
		psUnit->aszTested.Kill();
		psUnit->aszMissing.Kill();
		psUnit->szWarnings.Kill();
		psUnit->szErrors.Kill();
		ForgetUnit(psUnit);
		free(psUnit);
	}
	KillWorkspaces();
	mpcUnitJobs = NULL;
	if (IsCancelled())
	{
		//Only some units were compiled: nothing is written from them.
		apsUnits.Kill();
		return false;
	}
	bResult &= mpcBuild->WriteLayouts(mpszErrors);

	if (apsUnits.NumElements() != uiUnits)
	{
		mpszErrors->Append("Only ")->Append((int)apsUnits.NumElements())->Append(" of the ")->Append((int)uiUnits)->Append(" translation units were compiled.\n");
		bResult = false;
	}
	apsUnits.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What compiles the units: mpcJobs, or pcSerialJobs to compile them one at a
// time (without SetJobs, with an index tree to spill to, or while the IR
// front end is being debugged).
//
//////////////////////////////////////////////////////////////////////////
CJobs* CCPPUnitSchedule::UnitJobs(CSerialJobs* pcSerialJobs)
{
	if (!mpcJobs || (mpcJobs->NumThreads() <= 1))
	{
		return pcSerialJobs;
	}
	if ((mpcSpillStore == &mcIndexTreeSpillStore) || mpcBuild->GetOptions()->mbPrintIR || (mpcBuild->GetOptions()->muiFunctionLimit != CPP_NO_FUNCTION_LIMIT))
	{
		return pcSerialJobs;
	}

	//Built before the units, which only look them up.
	mpcBuild->GetTarget()->PrepareForThreads();
	return mpcJobs;
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit compiles pcFile in its turn uiTurn, with its own spill store or
// the builder's index tree.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::StartUnit(SCPP65CompiledUnit* psUnit, CTranslationUnit* pcFile, size uiTurn, bool bOwnSpillStore)
{
	psUnit->pcSchedule = this;
	psUnit->pcFile = pcFile;
	psUnit->pcObject = NULL;
	psUnit->aszMissing.Init();
	psUnit->aszTested.Init();
	psUnit->aszLayouts.Init();
	psUnit->eAgain = CPP65CA_No;
	psUnit->uiTurn = uiTurn;
	psUnit->bResult = true;
	psUnit->szErrors.Init();
	psUnit->szWarnings.Init();
	psUnit->pcSpillStore = bOwnSpillStore ? &psUnit->cSpillStore : mpcSpillStore;
	psUnit->uiLazySkipped = 0;
	psUnit->uiLazyLoaded = 0;
	psUnit->uiLazyRead = 0;
	psUnit->cStatistics.Init();
	psUnit->cStatistics.SetTimes(mpcStatistics->IsTimed());
	psUnit->pcCompiler = NULL;
	psUnit->eStage = CPP65US_Generating;
	psUnit->psStored = NULL;
	psUnit->bReplayed = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the units compiled twice are kept for the next build (SetUnitsFile).
// Not when something is made, or printed, for each time a unit is compiled.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::KeepsUnits(void)
{
	return !mszUnitsFile.Empty() && mpcBuild->GetTarget()->InlinesAcrossUnits() && !mpcBuild->HasCheckUnits() && !mpcBuild->HasDumpDirectory() && !mpcBuild->GetOptions()->mbPrintIR;
}


//////////////////////////////////////////////////////////////////////////
//
// What a unit is kept by: its library (one source can be in two) and its file.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::UnitName(SCPP65CompiledUnit* psUnit, CChars* pszDest)
{
	pszDest->Append(psUnit->pcFile->GetLibrary()->GetName());
	pszDest->Append('|');
	pszDest->Append(psUnit->pcFile->FullName());
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of what decides how psUnit, preprocessed, is compiled, but for the
// functions exported before its turn: its tokens, and every option of the
// build its generator is given (CCPPUnitCompiler::InitGenerator).  The
// options are hashed as the bytes they are, so one added to them can't be
// left out; a byte between two of them that differs only costs a compile.
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPPUnitSchedule::UnitKey(SCPP65CompiledUnit* psUnit)
{
	uint64		ulliHash;
	const char*	szTarget;

	szTarget = mpcBuild->GetTarget()->GetConfigurationName();
	ulliHash = psUnit->pcFile->GetTokens()->GetHash();
	ulliHash = FNVHash64(szTarget, strlen(szTarget), ulliHash);
	ulliHash = FNVHash64(mpcBuild->LibraryOptions(psUnit->pcFile->GetLibrary()), sizeof(CCPPCompileOptions), ulliHash);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasListingDirectory() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasLayouts() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasLineTable() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasLazyHeaders() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, (mpcBuild->HasNoFloats() && (mpcProgram->GetLinkLibrary(psUnit->pcFile->GetLibrary()) == NULL)) ? 1 : 0);
	return ulliHash;
}


//////////////////////////////////////////////////////////////////////////
//
// What an earlier build kept of psUnit, if compiling it, preprocessed, would
// give that again should the functions exported before its turn be the
// same; NULL if not.  What is kept of it in this build is begun.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredUnit* CCPPUnitSchedule::FindStored(SCPP65CompiledUnit* psUnit)
{
	SCPPStoredUnit*	psStored;

	ForgetUnit(psUnit);
	psUnit->psStored = NewMalloc<SCPPStoredUnit>();
	psUnit->psStored->Init();
	UnitName(psUnit, &psUnit->psStored->szName);
	psUnit->psStored->ulliKey = UnitKey(psUnit);
	psStored = mcStored.Get(psUnit->psStored->szName.Text());
	return (psStored && (psStored->ulliKey == psUnit->psStored->ulliKey)) ? psStored : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// After the first pass, psUnit may be compiled again: what its first compile
// gave is kept with it, before compiling it again replaces that.  (Its
// warnings were kept as it finished.)
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::RecordUnit(SCPP65CompiledUnit* psUnit)
{
	SIRImportsTurn*	psTurn;

	if (!psUnit->psStored)
	{
		return;
	}
	psTurn = mcImports.GetTurn(psUnit->uiTurn);
	psUnit->psStored->ulliBefore = psTurn->ulliBefore;
	psUnit->psStored->szFunctions.Set(psTurn->szFunctions);
	psUnit->psStored->aszMissing.Copy(&psUnit->aszMissing);
	psUnit->psStored->aszTested.Copy(&psUnit->aszTested);
	psUnit->psStored->aszLayouts.Copy(&psUnit->aszLayouts);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ForgetUnit(SCPP65CompiledUnit* psUnit)
{
	if (psUnit->psStored)
	{
		psUnit->psStored->Kill();
		free(psUnit->psStored);
		psUnit->psStored = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The units that replayed an earlier build's functions and then weren't
// compiled again, as no unit exports a function they call any more, have
// no object.  They are compiled now as they would have been in the first
// pass: its turns are taken again from the first, each unit exporting what
// it did in it, and these compiled in theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::CompileReplayed(CArrayCPP65CompiledUnits* papsUnits, CJobs* pcJobs, size uiMaxCompiling)
{
	SCPP65CompiledUnit*	psUnit;
	size				uiEnd;
	size				ui;
	bool				bResult;

	uiEnd = 0;
	for (ui = 0; ui < papsUnits->NumElements(); ui++)
	{
		psUnit = *papsUnits->Get(ui);
		if (psUnit->bReplayed && (psUnit->eAgain == CPP65CA_No))
		{
			uiEnd = ui + 1;
		}
	}
	if (uiEnd == 0)
	{
		return true;
	}

	mcImports.Restart();
	for (ui = 0; ui < uiEnd; ui++)
	{
		psUnit = *papsUnits->Get(ui);
		psUnit->uiTurn = ui;
		RunUnit(pcJobs, (psUnit->bReplayed && (psUnit->eAgain == CPP65CA_No)) ? CompileReplayedJob : ReplayTurnJob, psUnit, uiMaxCompiling);
	}
	pcJobs->Wait();

	bResult = true;
	for (ui = 0; ui < uiEnd; ui++)
	{
		psUnit = *papsUnits->Get(ui);
		if (psUnit->bReplayed && (psUnit->eAgain == CPP65CA_No))
		{
			FinishUnit(psUnit, false);
		}
		bResult &= psUnit->bResult;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A job: compiles a unit that has only replayed its functions, in its turn.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::CompileReplayedJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	psUnit->pcSchedule->CompileUnit(psUnit, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A job: the unit exports what it did in the first pass (ReplayTurn).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ReplayTurnJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	psUnit->pcSchedule->ReplayTurn(psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit, whose object is made, exports what it did in the first pass, in its
// turn (till then it waits without a thread, CIRImports::Arrive).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ReplayTurn(SCPP65CompiledUnit* psUnit)
{
	psUnit->eStage = CPP65US_Replaying;
	if (mcImports.Arrive(psUnit->uiTurn, psUnit, NULL) == IRA_Turn)
	{
		FinishReplayTurn(psUnit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::FinishReplayTurn(SCPP65CompiledUnit* psUnit)
{
	if (!mcImports.Replay(mcImports.GetTurn(psUnit->uiTurn)->szFunctions.Text()))
	{
		psUnit->bResult = false;
	}
	mcImports.EndTurn(psUnit->uiTurn);
	UnitFinished();
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the units compiled again, with what their first compiles gave, for
// the next build.  One that can't be written is only a slower build.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::WriteUnitsFile(CArrayCPP65CompiledUnits* papsUnits)
{
	SCPP65CompiledUnit*	psUnit;
	size				ui;

	mcStored.ReInit();
	for (ui = 0; ui < papsUnits->NumElements(); ui++)
	{
		psUnit = *papsUnits->Get(ui);
		if (psUnit->psStored && (psUnit->eAgain == CPP65CA_Yes))
		{
			mcStored.Add(psUnit->psStored);
			psUnit->psStored = NULL;
		}
	}
	mcStored.Write(mszUnitsFile.Text(), mszUnitsMadeWith.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// Gives psUnit to the jobs to compile (fJob), once fewer than
// uiMaxCompiling units are compiling (each keeps its file's tokens).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::RunUnit(CJobs* pcJobs, JobFunction fJob, SCPP65CompiledUnit* psUnit, size uiMaxCompiling)
{
	mcCompilingMutex.Lock();
	while (muiCompiling >= uiMaxCompiling)
	{
		mcCompiledCondition.Wait(&mcCompilingMutex);
	}
	muiCompiling++;
	mcCompilingMutex.Unlock();

	pcJobs->Run(fJob, psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function psUnit calls, that wasn't found to inline, has been
// exported since.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::CalleeExported(SCPP65CompiledUnit* psUnit)
{
	size	ui;

	for (ui = 0; ui < psUnit->aszMissing.NumElements(); ui++)
	{
		if (mcImports.Find(psUnit->aszMissing.GetText(ui)) != NULL)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds what compiling the unit gave to the builder's: its errors, and its
// warnings if bWarnings (the first time it is compiled).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::FinishUnit(SCPP65CompiledUnit* psUnit, bool bWarnings)
{
	mpszErrors->Append(psUnit->szErrors);
	if (bWarnings)
	{
		mpszWarnings->Append(psUnit->szWarnings);
	}
	psUnit->szErrors.ReInit();
	psUnit->szWarnings.ReInit();
	muiLazySkipped += psUnit->uiLazySkipped;
	muiLazyLoaded += psUnit->uiLazyLoaded;
	muiLazyRead += psUnit->uiLazyRead;
	psUnit->uiLazySkipped = 0;
	psUnit->uiLazyLoaded = 0;
	psUnit->uiLazyRead = 0;
	mpcStatistics->Add(&psUnit->cStatistics);
	psUnit->cStatistics.Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// A job: compiles the unit (CompileUnit).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::CompileUnitJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	psUnit->pcSchedule->CompileUnit(psUnit, true);
}


//////////////////////////////////////////////////////////////////////////
//
// A job: compiles the unit again (CompileUnitAgain).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::CompileUnitAgainJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	psUnit->pcSchedule->CompileUnitAgain(psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Compiles psUnit into its object again, if it is to be (eAgain).  If it
// calls only functions that weren't exported after the first pass, it
// decides in its turn, when the units before it have exported theirs
// (DecideAgain; till then it waits without a thread, CIRImports::Arrive).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::CompileUnitAgain(SCPP65CompiledUnit* psUnit)
{
	if (psUnit->eAgain == CPP65CA_IfExported)
	{
		psUnit->eStage = CPP65US_Deciding;
		if (mcImports.Arrive(psUnit->uiTurn, psUnit, NULL) == IRA_Turn)
		{
			DecideAgain(psUnit);
		}
		return;
	}
	CompileUnit(psUnit, false);
}


//////////////////////////////////////////////////////////////////////////
//
// In psUnit's turn: it is compiled again (in that turn, which it keeps) if
// a unit before it has exported a function it calls, otherwise its object
// is as it was (eAgain is No).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::DecideAgain(SCPP65CompiledUnit* psUnit)
{
	if (!CalleeExported(psUnit))
	{
		mcImports.EndTurn(psUnit->uiTurn);
		psUnit->eAgain = CPP65CA_No;
		UnitFinished();
		return;
	}
	psUnit->eAgain = CPP65CA_Yes;
	CompileUnit(psUnit, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A workspace for compiling a unit (CCPP65UnitWorkspace): one another
// unit has finished with, or a new one.  Units compiled at the same time
// have their own.
//
//////////////////////////////////////////////////////////////////////////
CCPP65UnitWorkspace* CCPPUnitSchedule::TakeWorkspace(void)
{
	CCPP65UnitWorkspace*	pcWorkspace;

	mcCompilingMutex.Lock();
	pcWorkspace = mapcWorkspaces.IsNotEmpty() ? mapcWorkspaces.Pop() : NULL;
	mcCompilingMutex.Unlock();

	if (!pcWorkspace)
	{
		pcWorkspace = NewMalloc<CCPP65UnitWorkspace>();
		pcWorkspace->Init();
	}
	pcWorkspace->Begin();
	return pcWorkspace;
}


//////////////////////////////////////////////////////////////////////////
//
// The unit compiled with pcWorkspace has finished with it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::GiveBackWorkspace(CCPP65UnitWorkspace* pcWorkspace)
{
	mcCompilingMutex.Lock();
	mapcWorkspaces.Push(pcWorkspace);
	mcCompilingMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The workspaces' memory is freed (no unit is compiling).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::KillWorkspaces(void)
{
	size					i;
	CCPP65UnitWorkspace*	pcWorkspace;

	for (i = 0; i < mapcWorkspaces.NumElements(); i++)
	{
		pcWorkspace = *mapcWorkspaces.Get(i);
		pcWorkspace->Kill();
		free(pcWorkspace);
	}
	mapcWorkspaces.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A unit given to the jobs has finished (muiCompiling).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::UnitFinished(void)
{
	mcCompilingMutex.Lock();
	muiCompiling--;
	muiUnitsFinished++;
	mcCompiledCondition.WakeAll();
	mcCompilingMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// From any thread, while CompileUnits runs: no more units are started,
// those compiling finish, none is compiled again, and CompileUnits returns
// false without writing the layouts.  The units compiled are the first
// ones, each whole (its listing too).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::Cancel(void)
{
	AtomicStore(&miCancelled, 1);
}


bool CCPPUnitSchedule::IsCancelled(void) { return AtomicLoad(&miCancelled) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// How many times a unit has finished compiling, for showing progress from
// another thread while Compile runs.  A unit compiled again counts
// twice, so it can pass NumUnitsToCompile.
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumUnitsFinished(void)
{
	size	uiFinished;

	mcCompilingMutex.Lock();
	uiFinished = muiUnitsFinished;
	mcCompilingMutex.Unlock();
	return uiFinished;
}


//////////////////////////////////////////////////////////////////////////
//
// CIRImports' resume function: a unit that waited for its turn is given to
// the jobs, to go on in its turn or (bStale) to be generated again.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ResumeUnit(void* pvSchedule, void* pvUnit, bool bStale)
{
	CCPPUnitSchedule*	pcSchedule;

	pcSchedule = (CCPPUnitSchedule*)pvSchedule;
	pcSchedule->mpcUnitJobs->Run(bStale ? RestartUnitJob : ResumeUnitJob, pvUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// A job: the unit goes on in its turn (Resume).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ResumeUnitJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	psUnit->pcSchedule->Resume(psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// A job: the unit is generated again before its turn (CCPPUnitCompiler::
// Restart), or compiled, as it can't replay its functions
// (CIRImports::StopReplaying).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::RestartUnitJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	if (psUnit->eStage == CPP65US_Stored)
	{
		psUnit->pcCompiler->CompileTokens();
	}
	else
	{
		psUnit->pcCompiler->Restart();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In psUnit's turn, after it waited for it: it goes on where it was
// (eStage): deciding whether it is compiled again, replaying its functions,
// or generating.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::Resume(SCPP65CompiledUnit* psUnit)
{
	if (psUnit->eStage == CPP65US_Deciding)
	{
		DecideAgain(psUnit);
	}
	else if (psUnit->eStage == CPP65US_Stored)
	{
		psUnit->pcCompiler->Replay();
	}
	else if (psUnit->eStage == CPP65US_Replaying)
	{
		FinishReplayTurn(psUnit);
	}
	else
	{
		psUnit->pcCompiler->Continue();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Preprocesses and compiles psUnit's file into its object (a
// CCPPUnitCompiler), then frees the file's tokens and source.  Its errors and warnings go to the unit's (the
// preprocessor's only if bReport; compiled again, its object is made
// again), the functions it calls that weren't found for inlining to its
// aszMissing.  The unit is counted as compiling (muiCompiling) until it has
// finished.  On the W65C816 it may wait for its turn with the imports
// without holding the thread (StartGenerating): the rest is done later.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::CompileUnit(SCPP65CompiledUnit* psUnit, bool bReport)
{
	CCPPUnitCompiler*	pcCompiler;

	if (!bReport)
	{
		psUnit->aszMissing.ReInit();
		psUnit->pcObject->Kill();
		psUnit->pcObject->Init(psUnit->pcFile->ShortName());
	}

	pcCompiler = NewMalloc<CCPPUnitCompiler>();
	psUnit->pcCompiler = pcCompiler;
	pcCompiler->Init(this, psUnit, bReport);
	pcCompiler->Compile();
}


//////////////////////////////////////////////////////////////////////////
//
// pcCompiler has finished compiling its unit: it is freed, and the unit
// counted as finished (UnitFinished).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::Compiled(CCPPUnitCompiler* pcCompiler)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = pcCompiler->GetUnit();
	free(pcCompiler);
	psUnit->pcCompiler = NULL;
	UnitFinished();
}
