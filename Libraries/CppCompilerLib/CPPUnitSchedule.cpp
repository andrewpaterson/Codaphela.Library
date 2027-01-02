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
	mcStored.Init();
	mbReadStored = false;
	mapcLibraryUnits.Init();
	muiCompiles = 0;
	muiReused = 0;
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
	size	ui;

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
	for (ui = 0; ui < mapcLibraryUnits.NumElements(); ui++)
	{
		mapcLibraryUnits.GetPtr(ui)->Kill();
		free(mapcLibraryUnits.GetPtr(ui));
	}
	mapcLibraryUnits.Kill();
	mcStored.Kill();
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
// adds them) given to the report rather than kept for FinishUnit.  Not
// bCompiled, it is as an earlier build compiled it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ReportUnit(SCPP65CompiledUnit* psUnit, bool bFirst, bool bCompiled)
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
	sReport.bCompiled = bCompiled;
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
// How many times a unit was compiled, the first time or again: none that
// was as an earlier build compiled it (SetUnitsDirectory,
// SetLibraryDirectory).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumCompiles(void) const
{
	return muiCompiles;
}


//////////////////////////////////////////////////////////////////////////
//
// How many units weren't compiled at all, their objects being an earlier
// build's (SetUnitsDirectory, SetLibraryDirectory).
//
//////////////////////////////////////////////////////////////////////////
size CCPPUnitSchedule::NumReused(void) const
{
	return muiReused;
}


//////////////////////////////////////////////////////////////////////////
//
// The units' objects are kept in the folder szDirectory (made if it isn't
// there), with what each was compiled from, for the next build to take from
// there (CCPPStoredUnits): a unit that hasn't changed, and would find the
// same functions of other units to inline, isn't compiled.  What is built
// is the same.  What is there is used only by a build given the same
// szMadeWith, which says what the units' keys (UnitKey) don't: which
// compiler this is, and which profile it uses; and not at all without
// bRead.  NULL, or an empty szMadeWith, for none.  Set it before compiling.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::SetUnitsDirectory(const char* szDirectory, const char* szMadeWith, bool bRead)
{
	mcStored.SetDirectory((szDirectory && !StrEmpty(szMadeWith)) ? szDirectory : "", szMadeWith ? szMadeWith : "");
	mbReadStored = bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// With SetUnitsDirectory, the units of the library szLibrary are kept in the
// folder szDirectory too, for every program that has the library
// (CCPPLibraryUnits).  A unit there is used if compiling it in this program
// would give the same code, as one from the program's last build is, so what
// is built is the same.  Not for a program compiled with a profile of its
// own: its units are only its own.  The folder is emptied by a build with
// another szMadeWith, so it is for what always has the same one: programs
// that may take turns, as hcp65build and the IDE, each have their own.  Set
// it before compiling.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::SetLibraryDirectory(const char* szLibrary, const char* szDirectory)
{
	CCPPLibraryUnits*	pcUnits;

	pcUnits = NewMalloc<CCPPLibraryUnits>();
	pcUnits->Init(szLibrary, szDirectory);
	mapcLibraryUnits.Add(pcUnits);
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
// With SetUnitsDirectory one whose compile would give what it did in an
// earlier build gives that in its turn instead (ReplayCompile).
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
	CHashSetString<>			cSameListings;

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
		mcStored.MakeDirectory();
		OpenLibraryUnits();
	}
	if (ReusesUnits())
	{
		mcStored.Read();
		DeleteOtherListings();
	}
	cSameListings.Init();
	FindSameListings(&cSameListings);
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
		psUnit->bOwnListing = !cSameListings.HasKey(pcFile->ShortName());
		psUnit->pcLibraryUnits = (KeepsUnits() && psUnit->bOwnListing) ? FindLibraryUnits(pcFile->GetLibrary()) : NULL;
		uiTurn++;
		apsUnits.Add(psUnit);
		psUnit->pcObject = mpcProgram->AddUnitObject(psUnit->pcFile);
		RunUnit(pcJobs, CompileUnitJob, psUnit, uiMaxCompiling);
	}
	cSameListings.Kill();
	pcJobs->Wait();
	for (ui = 0; ui < apsUnits.NumElements(); ui++)
	{
		psUnit = *apsUnits.Get(ui);
		FinishUnit(psUnit, true);
		bResult &= psUnit->bResult;
	}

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
				psUnit->iCompile = CPP_COMPILE_AGAIN;
				psUnit->eKept = CPP65UK_Program;
				RunUnit(pcJobs, CompileUnitAgainJob, psUnit, uiMaxCompiling);
			}
		}
		pcJobs->Wait();
		for (ui = 0; ui < apsUnits.NumElements(); ui++)
		{
			psUnit = *apsUnits.Get(ui);
			if (psUnit->eAgain == CPP65CA_Yes)
			{
				if (psUnit->uiCompiled > 1)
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
			WriteStored(&apsUnits, pcJobs, uiMaxCompiling);
		}
	}

	for (ui = 0; ui < apsUnits.NumElements(); ui++)
	{
		psUnit = *apsUnits.Get(ui);

		//What it tests, and that its object is C++'s, for CheckTested.
		mpcProgram->AddCompiled(psUnit->pcObject, &psUnit->aszTested);
		mpcBuild->AddLayouts(&psUnit->aszLayouts);
		muiCompiles += psUnit->uiCompiled;
		muiReused += (psUnit->uiCompiled == 0) ? 1 : 0;
		psUnit->aszLayouts.Kill();
		psUnit->aszTested.Kill();
		psUnit->aszMissing.Kill();
		psUnit->szWarnings.Kill();
		psUnit->szErrors.Kill();
		ForgetStored(&psUnit->psLibrary);
		ForgetStored(&psUnit->psBefore);
		ForgetStored(&psUnit->psStored);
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
	psUnit->pcLibraryUnits = NULL;
	psUnit->bOwnListing = true;
	psUnit->psStored = NULL;
	psUnit->psBefore = NULL;
	psUnit->psLibrary = NULL;
	psUnit->bLibraryRead = false;
	psUnit->eKept = CPP65UK_Program;
	psUnit->iCompile = CPP_COMPILE_FIRST;
	psUnit->uiCompiled = 0;
	psUnit->bHasObject = false;
	psUnit->bNewObject = false;
	psUnit->bObjectWritten = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the units are kept for the next build (SetUnitsDirectory).  Not
// when something else is made, or printed, each time a unit is compiled.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::KeepsUnits(void)
{
	return mcStored.HasDirectory() && mpcBuild->GetTarget()->InlinesAcrossUnits() && !mpcBuild->HasCheckUnits() && !mpcBuild->HasDumpDirectory() && !mpcBuild->GetOptions()->mbPrintIR;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether units an earlier build compiled may be used (SetUnitsDirectory,
// SetLibraryDirectory),
// and their listings with them: who set the listings' directory then leaves
// what is in it, where it would have emptied it, as what is no such unit's
// is deleted (DeleteOtherListings).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::ReusesUnits(void)
{
	return KeepsUnits() && mbReadStored;
}


//////////////////////////////////////////////////////////////////////////
//
// Before the units are compiled, those the last build kept read: deletes
// the files in the listings' directory but for the listings of the
// project's units that were kept.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::DeleteOtherListings(void)
{
	CTranslationUnit*	pcFile;
	SProcessIter		sIter;
	CHashSetString<>	cKept;
	CChars				szName;
	CFileUtil			cFileUtil;

	if (!mpcBuild->HasListingDirectory())
	{
		return;
	}
	cKept.Init();
	for (pcFile = mpcProject->Start(&sIter, (char*)mpcBuild->GetTarget()->GetConfigurationName()); pcFile; pcFile = mpcProject->Iterate(&sIter))
	{
		szName.Init();
		UnitName(pcFile, &szName);
		if (mcStored.Has(szName.Text()))
		{
			szName.Clear();
			mpcBuild->ListingName(pcFile->ShortName(), &szName);
			cFileUtil.RemovePath(&szName);
			cKept.FindOrAddIndex(szName.Text());
		}
		szName.Kill();
	}
	CCPPUnitFiles::DeleteOthers(mpcBuild->GetListingDirectory(), &cKept);
	cKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a unit is kept by: its library (one source can be in two) and its file.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::UnitName(CTranslationUnit* pcFile, CChars* pszDest)
{
	pszDest->Append(pcFile->GetLibrary()->GetName());
	pszDest->Append('|');
	pszDest->Append(pcFile->FullName());
}


//////////////////////////////////////////////////////////////////////////
//
// The names two or more of the project's units have, without their
// directories: such units write the same listing, the last over the
// others'.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::FindSameListings(CHashSetString<>* pcSame)
{
	CTranslationUnit*	pcFile;
	SProcessIter		sIter;
	CHashSetString<>	cNames;

	cNames.Init();
	for (pcFile = mpcProject->Start(&sIter, (char*)mpcBuild->GetTarget()->GetConfigurationName()); pcFile; pcFile = mpcProject->Iterate(&sIter))
	{
		if (cNames.HasKey(pcFile->ShortName()))
		{
			pcSame->FindOrAddIndex(pcFile->ShortName());
		}
		cNames.FindOrAddIndex(pcFile->ShortName());
	}
	cNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The libraries' units kept for every program, for how this build compiles
// each library.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::OpenLibraryUnits(void)
{
	CTranslationUnit*	pcFile;
	CCPPLibraryUnits*	pcUnits;
	CLibrary*			pcLast;
	SProcessIter		sIter;

	pcLast = NULL;
	for (pcFile = mpcProject->Start(&sIter, (char*)mpcBuild->GetTarget()->GetConfigurationName()); pcFile; pcFile = mpcProject->Iterate(&sIter))
	{
		pcUnits = (pcFile->GetLibrary() != pcLast) ? FindLibraryUnits(pcFile->GetLibrary()) : NULL;
		pcLast = pcFile->GetLibrary();
		if (pcUnits)
		{
			pcUnits->SetOptions(LibraryKey(pcLast), mcStored.GetMadeWith());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if pcLibrary's aren't kept (SetLibraryDirectory).
//
//////////////////////////////////////////////////////////////////////////
CCPPLibraryUnits* CCPPUnitSchedule::FindLibraryUnits(CLibrary* pcLibrary)
{
	size	ui;

	for (ui = 0; ui < mapcLibraryUnits.NumElements(); ui++)
	{
		if (mapcLibraryUnits.GetPtr(ui)->IsOf(pcLibrary))
		{
			return mapcLibraryUnits.GetPtr(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of how pcLibrary's units are compiled, but for its defines: every
// option of the build their generators are given (CCPPUnitCompiler::
// InitGenerator).  The options are hashed as the bytes they are, so one
// added to them can't be left out; a byte between two of them that differs
// only costs a compile.
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPPUnitSchedule::OptionsKey(CLibrary* pcLibrary)
{
	uint64		ulliHash;
	const char*	szTarget;

	szTarget = mpcBuild->GetTarget()->GetConfigurationName();
	ulliHash = FNVHash64(szTarget, strlen(szTarget));
	ulliHash = FNVHash64(mpcBuild->LibraryOptions(pcLibrary), sizeof(CCPPCompileOptions), ulliHash);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasListingDirectory() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasLayouts() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasLineTable() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, mpcBuild->HasLazyHeaders() ? 1 : 0);
	ulliHash = FNVMix64(ulliHash, (mpcBuild->HasNoFloats() && (mpcProgram->GetLinkLibrary(pcLibrary) == NULL)) ? 1 : 0);
	return ulliHash;
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of how pcLibrary's units are compiled, its defines too: programs
// with another keep other units of it (CCPPLibraryUnits::SetOptions).
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPPUnitSchedule::LibraryKey(CLibrary* pcLibrary)
{
	CConfig*	pcConfig;
	CChars*		pszDefine;
	uint64		ulliHash;
	size		ui;

	ulliHash = OptionsKey(pcLibrary);
	pcConfig = pcLibrary->GetConfig((char*)mpcBuild->GetTarget()->GetConfigurationName());
	for (ui = 0; pcConfig && (ui < pcConfig->maszDefines.NumElements()); ui++)
	{
		//With its end, so that two of them aren't the same as one.
		pszDefine = pcConfig->maszDefines.Get(ui);
		ulliHash = FNVHash64(pszDefine->Text(), pszDefine->Length() + 1, ulliHash);
	}
	return ulliHash;
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of what decides how psUnit, preprocessed, is compiled, but for the
// functions exported before its turn: its tokens, and how its library is
// compiled (its defines are in the tokens).
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPPUnitSchedule::UnitKey(SCPP65CompiledUnit* psUnit)
{
	return FNVMix64(OptionsKey(psUnit->pcFile->GetLibrary()), psUnit->pcFile->GetTokens()->GetHash());
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit, preprocessed: what is kept of it in this build is begun, and what
// the program's last one kept of it found.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::FindStored(SCPP65CompiledUnit* psUnit)
{
	psUnit->psStored = NewMalloc<SCPPStoredUnit>();
	psUnit->psStored->Init();
	UnitName(psUnit->pcFile, &psUnit->psStored->szName);
	psUnit->psStored->ulliKey = UnitKey(psUnit);
	psUnit->psBefore = mcStored.Take(psUnit->psStored->szName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// If an earlier build did the compile psUnit is at, and it may give the same
// in this one, psUnit arrives at its turn to give that: in it
// (IRA_Turn) what was kept is used if it still can be (ReplayCompile), and
// before it (IRA_Parked) the unit waits, at eStage.  IRA_Stale if it is to be
// compiled.  With bNext what it waited for isn't what it would give
// now, and only what is kept elsewhere is looked at.
//
//////////////////////////////////////////////////////////////////////////
EIRArrival CCPPUnitSchedule::ArriveStored(SCPP65CompiledUnit* psUnit, ECPP65UnitStage eStage, bool bNext)
{
	SCPPStoredCompile*	psCompile;
	EIRArrival			eArrival;

	psCompile = bNext ? NextStoredCompile(psUnit) : StoredCompile(psUnit);
	while (psCompile)
	{
		psUnit->eStage = eStage;
		eArrival = mcImports.Arrive(psUnit->uiTurn, psUnit, NULL, &psCompile->sTurn);
		if (eArrival != IRA_Stale)
		{
			//Parked, it may be another thread's already.
			return eArrival;
		}
		psCompile = NextStoredCompile(psUnit);
	}
	return IRA_Stale;
}


//////////////////////////////////////////////////////////////////////////
//
// What is kept of psUnit where it is being looked for (eKept), NULL for
// nothing.  Its library's is read the first time.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredUnit* CCPPUnitSchedule::KeptUnit(SCPP65CompiledUnit* psUnit)
{
	if (psUnit->eKept == CPP65UK_Program)
	{
		return psUnit->psBefore;
	}
	if (psUnit->eKept == CPP65UK_None)
	{
		return NULL;
	}
	if (!psUnit->bLibraryRead)
	{
		psUnit->bLibraryRead = true;
		if (psUnit->pcLibraryUnits && mbReadStored)
		{
			psUnit->psLibrary = psUnit->pcLibraryUnits->Read(psUnit->psStored->szName.Text(), psUnit->psStored->ulliKey);
		}
	}
	return psUnit->psLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
// What an earlier build kept of the compile psUnit is at (iCompile), if it
// would give that again should it find in the imports what it did then
// (CIRImports::IsAsFound); NULL if none did.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredCompile* CCPPUnitSchedule::StoredCompile(SCPP65CompiledUnit* psUnit)
{
	SCPPStoredCompile*	psCompile;

	psCompile = ReadStoredCompile(psUnit);
	return psCompile ? psCompile : NextStoredCompile(psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// As StoredCompile, but only what is kept in the places after the one that
// was looked in last.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredCompile* CCPPUnitSchedule::NextStoredCompile(SCPP65CompiledUnit* psUnit)
{
	SCPPStoredCompile*	psCompile;

	psCompile = NULL;
	while (!psCompile && (psUnit->eKept != CPP65UK_None))
	{
		psUnit->eKept = (ECPP65UnitKept)(psUnit->eKept + 1);
		psCompile = ReadStoredCompile(psUnit);
	}
	return psCompile;
}


//////////////////////////////////////////////////////////////////////////
//
// The compile psUnit is at, where it is being looked for, NULL if it isn't
// there or is of other source.  The object is that of the unit's last
// compile: if that is this one it is read, as whether it can be is best
// known before the unit's turn.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredCompile* CCPPUnitSchedule::ReadStoredCompile(SCPP65CompiledUnit* psUnit)
{
	SCPPStoredUnit*	psKept;

	psKept = KeptUnit(psUnit);
	if (!psKept || (psKept->ulliKey != psUnit->psStored->ulliKey) || !psKept->apsCompiles[psUnit->iCompile])
	{
		return NULL;
	}
	if (((psUnit->iCompile == CPP_COMPILE_AGAIN) || !psKept->apsCompiles[CPP_COMPILE_AGAIN]) && !ReadKept(psUnit, psKept))
	{
		return NULL;
	}
	return psKept->apsCompiles[psUnit->iCompile];
}


//////////////////////////////////////////////////////////////////////////
//
// The unit's object, as psKept has it, and its listing where the program's
// are: one the program's last build kept is there already, and is linked
// from its file.  Its library's is in memory, as another program's build
// may write over that, until the unit's turn says it is used (PutObject).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::ReadKept(SCPP65CompiledUnit* psUnit, SCPPStoredUnit* psKept)
{
	CChars	szListing;
	bool	bResult;

	ClearObject(psUnit);
	if (psUnit->eKept == CPP65UK_Program)
	{
		return IsListingAsStored(psUnit) && mcStored.UseObject(psKept, psUnit->pcObject);
	}
	if (!psUnit->pcLibraryUnits->ReadObject(psKept, psUnit->pcObject))
	{
		return false;
	}
	bResult = true;
	if (mpcBuild->HasListingDirectory())
	{
		DeleteListing(psUnit);
		szListing.Init();
		mpcBuild->ListingName(psUnit->pcFile->ShortName(), &szListing);
		bResult = psUnit->pcLibraryUnits->ReadListing(psKept, szListing.Text());
		szListing.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit is being compiled, in its turn: where what that gives is kept,
// empty.  What it exports goes there too, and the units after it that took
// what it gave in the last build are resumed if it gives something else
// (CIRImports::ResumeChanged).  NULL if it isn't kept.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredCompile* CCPPUnitSchedule::PutCompile(SCPP65CompiledUnit* psUnit)
{
	SCPPStoredCompile*	psCompile;
	SCPPStoredCompile*	psBefore;

	if (!psUnit->psStored)
	{
		return NULL;
	}
	psCompile = psUnit->psStored->PutCompile(psUnit->iCompile);
	psBefore = psUnit->psBefore ? psUnit->psBefore->apsCompiles[psUnit->iCompile] : NULL;
	mcImports.Record(&psCompile->sTurn, psBefore ? &psBefore->sTurn : NULL);
	return psCompile;
}


//////////////////////////////////////////////////////////////////////////
//
// In psUnit's turn: gives the units after it, and the unit, what an earlier
// build kept of its compile (StoredCompile), and ends its turn.  False, with
// nothing done, if compiled now it would find something else in the imports
// than in any of those: it must be compiled.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::ReplayCompile(SCPP65CompiledUnit* psUnit)
{
	SCPPStoredUnit*		psKept;
	SCPPStoredCompile*	psCompile;
	size				ui;

	psCompile = KeptUnit(psUnit)->apsCompiles[psUnit->iCompile];
	while (!mcImports.IsAsFound(&psCompile->sTurn))
	{
		psCompile = NextStoredCompile(psUnit);
		if (!psCompile)
		{
			return false;
		}
	}
	psKept = KeptUnit(psUnit);
	if ((psKept != psUnit->psBefore) && psUnit->psBefore && psUnit->psBefore->apsCompiles[psUnit->iCompile])
	{
		//It may give something else than in the program's last build, which units waiting for their turns took.
		mcImports.Record(&psCompile->sTurn, &psUnit->psBefore->apsCompiles[psUnit->iCompile]->sTurn);
	}
	if (!mcImports.Replay(&psCompile->sTurn))
	{
		psUnit->szErrors.Append(psUnit->pcFile->ShortName());
		psUnit->szErrors.Append(": the functions kept from an earlier build could not be read back (rebuild all)");
		psUnit->szErrors.AppendNewLine();
		psUnit->bResult = false;
	}
	mcImports.EndTurn(psUnit->uiTurn);

	psUnit->bHasObject = (psUnit->iCompile == CPP_COMPILE_AGAIN) || !psKept->apsCompiles[CPP_COMPILE_AGAIN];
	psUnit->bNewObject = psKept != psUnit->psBefore;
	psUnit->psStored->TakeCompile(psKept, psUnit->iCompile);
	if (psUnit->iCompile == CPP_COMPILE_FIRST)
	{
		psUnit->aszMissing.Copy(&psCompile->aszMissing);
		psUnit->szWarnings.Append(psKept->szWarnings);
	}
	for (ui = 0; ui < psCompile->aszTested.NumElements(); ui++)
	{
		psUnit->aszTested.AddIfUnique(psCompile->aszTested.GetText(ui));
	}
	for (ui = 0; ui < psCompile->aszLayouts.NumElements(); ui++)
	{
		psUnit->aszLayouts.InsertIntoSorted(psCompile->aszLayouts.Get(ui));
	}
	if (psUnit->bHasObject && psUnit->bNewObject)
	{
		PutObject(psUnit);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit's object is empty, to be assembled or read into.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ClearObject(SCPP65CompiledUnit* psUnit)
{
	psUnit->pcObject->Kill();
	psUnit->pcObject->Init(psUnit->pcFile->ShortName());
	psUnit->bObjectWritten = false;
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit's object is made, and its turn over: with SetUnitsDirectory it is
// written now, and leaves memory (WriteObject).  Not yet if the unit may be
// compiled again and the program's last build kept what that gave, which it
// would be written over: then WriteStored writes it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::PutObject(SCPP65CompiledUnit* psUnit)
{
	if (!psUnit->psStored || !psUnit->bResult)
	{
		return;
	}
	if ((psUnit->iCompile == CPP_COMPILE_FIRST) && psUnit->psBefore && psUnit->psBefore->apsCompiles[CPP_COMPILE_AGAIN])
	{
		return;
	}
	WriteObject(psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes psUnit's object to its file in the program's folder, for the next
// build, and has the linker read it from there: only what it needs of it is in
// memory again.  False if it couldn't be written: it stays in memory.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::WriteObject(SCPP65CompiledUnit* psUnit)
{
	CArrayUint8	acObject;

	acObject.Init();
	if (psUnit->pcObject->WriteBytes(&acObject) && mcStored.WriteObject(psUnit->psStored, &acObject))
	{
		ClearObject(psUnit);
		psUnit->bObjectWritten = mcStored.UseObject(psUnit->psStored, psUnit->pcObject);
		if (!psUnit->bObjectWritten)
		{
			ClearObject(psUnit);
			psUnit->bResult &= psUnit->pcObject->ReadBytes(acObject.GetData(), acObject.NumElements());
		}
	}
	acObject.Kill();
	return psUnit->bObjectWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the unit's listing, if the build writes them, is the one the last
// build left.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitSchedule::IsListingAsStored(SCPP65CompiledUnit* psUnit)
{
	SFileStamp	sListing;

	ReadListingStamp(psUnit, &sListing);
	return sListing.Equals(&psUnit->psBefore->sListing);
}


//////////////////////////////////////////////////////////////////////////
//
// Missing if the build writes no listings, or the unit has none (it has no
// code).
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ReadListingStamp(SCPP65CompiledUnit* psUnit, SFileStamp* psDest)
{
	CChars	szPath;

	psDest->Init();
	if (mpcBuild->HasListingDirectory())
	{
		szPath.Init();
		mpcBuild->ListingName(psUnit->pcFile->ShortName(), &szPath);
		ReadFileStamp(szPath.Text(), psDest);
		szPath.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before the unit is compiled, or its listing copied from its library: the
// last build's listing of it is deleted, as it may have none now.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::DeleteListing(SCPP65CompiledUnit* psUnit)
{
	CFileUtil	cFileUtil;
	CChars		szPath;

	if (!ReusesUnits() || !mpcBuild->HasListingDirectory() || !psUnit->bOwnListing)
	{
		return;
	}
	szPath.Init();
	mpcBuild->ListingName(psUnit->pcFile->ShortName(), &szPath);
	if (cFileUtil.Exists(szPath.Text()))
	{
		cFileUtil.Delete(szPath.Text());
	}
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ForgetStored(SCPPStoredUnit** ppsStored)
{
	if (*ppsStored)
	{
		(*ppsStored)->Kill();
		free(*ppsStored);
		*ppsStored = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The units that gave what an earlier build kept of their first compile,
// as they were compiled again in it, and then weren't, as no unit exports
// a function they call any more, have no object.  They are compiled now as
// they would have been in the first pass: its turns are taken again from
// the first, each unit exporting what it did in it, and these compiled in
// theirs.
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
		if (!psUnit->bHasObject)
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
		psUnit->iCompile = CPP_COMPILE_FIRST;
		RunUnit(pcJobs, psUnit->bHasObject ? ReplayTurnJob : CompileReplayedJob, psUnit, uiMaxCompiling);
	}
	pcJobs->Wait();

	bResult = true;
	for (ui = 0; ui < uiEnd; ui++)
	{
		psUnit = *papsUnits->Get(ui);
		FinishUnit(psUnit, false);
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
	if (!mcImports.Replay(&psUnit->psStored->apsCompiles[CPP_COMPILE_FIRST]->sTurn))
	{
		psUnit->bResult = false;
	}
	mcImports.EndTurn(psUnit->uiTurn);
	UnitFinished();
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the units for the next build: writes the objects that are new to
// the program and weren't yet (PutObject), several at once, then the index
// of them all; and those compiled to their libraries' folders
// (WriteObjectJob).  What can't be written is only a slower build.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::WriteStored(CArrayCPP65CompiledUnits* papsUnits, CJobs* pcJobs, size uiMaxCompiling)
{
	SCPP65CompiledUnit*	psUnit;
	CCPPLibraryUnits*	pcLast;
	size				ui;

	pcLast = NULL;
	for (ui = 0; ui < papsUnits->NumElements(); ui++)
	{
		psUnit = *papsUnits->Get(ui);
		if ((psUnit->uiCompiled != 0) && psUnit->pcLibraryUnits && (psUnit->pcLibraryUnits != pcLast))
		{
			pcLast = psUnit->pcLibraryUnits;
			pcLast->MakeDirectory();
		}
	}
	for (ui = 0; ui < papsUnits->NumElements(); ui++)
	{
		psUnit = *papsUnits->Get(ui);
		if (psUnit->bNewObject || (psUnit->uiCompiled != 0))
		{
			RunUnit(pcJobs, WriteObjectJob, psUnit, uiMaxCompiling);
		}
		else
		{
			psUnit->psStored->ulliObject = psUnit->psBefore->ulliObject;
		}
	}
	pcJobs->Wait();

	mcStored.RemoveAll();
	for (ui = 0; ui < papsUnits->NumElements(); ui++)
	{
		psUnit = *papsUnits->Get(ui);
		if (psUnit->psStored)
		{
			ReadListingStamp(psUnit, &psUnit->psStored->sListing);
			mcStored.Add(psUnit->psStored);
			psUnit->psStored = NULL;
		}
	}
	mcStored.Write();
}


//////////////////////////////////////////////////////////////////////////
//
// A job: writes the unit's object for the next build if it isn't written yet, and if it was compiled
// in this one, the unit for the other programs that have its library.  One
// whose object can't be written isn't kept.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::WriteObjectJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;
	CCPPUnitSchedule*	pcSchedule;
	CChars				szObject;
	CChars				szListing;
	bool				bListing;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	pcSchedule = psUnit->pcSchedule;
	if (!psUnit->bObjectWritten && !pcSchedule->WriteObject(psUnit))
	{
		ForgetStored(&psUnit->psStored);
	}
	else if (psUnit->pcLibraryUnits && (psUnit->uiCompiled != 0))
	{
		szListing.Init();
		bListing = pcSchedule->mpcBuild->HasListingDirectory();
		if (bListing)
		{
			pcSchedule->mpcBuild->ListingName(psUnit->pcFile->ShortName(), &szListing);
		}
		szObject.Init();
		pcSchedule->mcStored.ObjectPath(psUnit->psStored, &szObject);
		psUnit->pcLibraryUnits->Write(psUnit->psStored, szObject.Text(), bListing ? szListing.Text() : NULL);
		szObject.Kill();
		szListing.Kill();
	}
	pcSchedule->UnitFinished();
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
// If an earlier build compiled it again too, and that would give the same, it
// waits for its turn to give that (ReplayAgain).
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

	CompileStoredAgain(psUnit, false);
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit, which is compiled again, waits for its turn to give what an earlier
// build kept of that (ArriveStored, which bNext is for), or is compiled.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::CompileStoredAgain(SCPP65CompiledUnit* psUnit, bool bNext)
{
	EIRArrival	eArrival;

	eArrival = ArriveStored(psUnit, CPP65US_StoredAgain, bNext);
	if (eArrival == IRA_Turn)
	{
		ReplayAgain(psUnit);
	}
	else if (eArrival == IRA_Stale)
	{
		CompileUnit(psUnit, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In psUnit's turn, to be compiled again: what the last build kept of that is
// used, or if it can't be it is compiled.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::ReplayAgain(SCPP65CompiledUnit* psUnit)
{
	if (!ReplayCompile(psUnit))
	{
		CompileUnit(psUnit, false);
		return;
	}
	ReportUnit(psUnit, false, false);
	UnitFinished();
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
	if (StoredCompile(psUnit))
	{
		ReplayAgain(psUnit);
	}
	else
	{
		CompileUnit(psUnit, false);
	}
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
// Restart), or what the last build kept of it is no longer what it would
// give (CIRImports::ResumeChanged), and it is compiled unless its library
// has it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitSchedule::RestartUnitJob(void* pvUnit)
{
	SCPP65CompiledUnit*	psUnit;

	psUnit = (SCPP65CompiledUnit*)pvUnit;
	if (psUnit->eStage == CPP65US_Stored)
	{
		psUnit->pcCompiler->CompileStored(true);
	}
	else if (psUnit->eStage == CPP65US_StoredAgain)
	{
		psUnit->pcSchedule->CompileStoredAgain(psUnit, true);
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
	else if (psUnit->eStage == CPP65US_StoredAgain)
	{
		ReplayAgain(psUnit);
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
