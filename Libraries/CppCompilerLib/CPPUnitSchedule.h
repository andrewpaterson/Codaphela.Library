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
#ifndef __C_P_P_UNIT_SCHEDULE_H__
#define __C_P_P_UNIT_SCHEDULE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/Jobs.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/ConditionVariable.h"
#include "AssemblerLib/AsmObject.h"
#include "IRImports.h"
#include "CPPHeaderIndex.h"
#include "CPP65UnitWorkspace.h"
#include "CPPCompileStatistics.h"
#include "CPPBuild.h"
#include "CPPProgramLinker.h"
#include "CPPStoredUnits.h"
#include "CPPLibraryUnits.h"


class CProject;
class CTranslationUnit;


//How many times a unit is generated again before its turn, having missed a function exported while it inlined
//(after that it only waits for its turn).
#define CPP65_STALE_ATTEMPTS	3


class CCPPUnitSchedule;
class CCPPUnitCompiler;


//Whether a unit is compiled again (after the first pass, on the W65C816).
enum ECPP65CompileAgain
{
	CPP65CA_No,
	CPP65CA_Yes,			//A function it calls has been exported.
	CPP65CA_IfExported,		//If a unit compiled again before it exports a function it calls.
};


//Where a unit waiting for its turn without a thread (CIRImports::Arrive) is: generated up to its turn (it goes on in
//it, CCPPUnitCompiler::Continue), deciding whether it is compiled again (CCPPUnitSchedule::CompileUnitAgain),
//preprocessed, to replay what it exported in an earlier build (CCPPUnitCompiler::Replay), or only exporting what it did
//in this one (CCPPUnitSchedule::ReplayTurn).  Compiled again, it may have that from an earlier build too (ReplayAgain).
enum ECPP65UnitStage
{
	CPP65US_Generating,
	CPP65US_Deciding,
	CPP65US_Stored,
	CPP65US_StoredAgain,
	CPP65US_Replaying,
};


//Where a compile of a unit that an earlier build did is looked for, in this order.
enum ECPP65UnitKept
{
	CPP65UK_Program,	//What the program's last build kept (SetUnitsDirectory).
	CPP65UK_Library,	//What its library has, from any program's build (SetLibraryDirectory).
	CPP65UK_None,		//It is compiled.
};


//A translation unit compiled by CompileUnits: its object, and the functions it calls that no unit had exported
//when it was compiled (it is compiled again if one is exported later).  What compiling it gives (its errors,
//warnings and counts) is kept with it until it is added to the builder's, in the units' order.
struct SCPP65CompiledUnit
{
	CCPPUnitSchedule*	pcSchedule;
	CTranslationUnit*	pcFile;
	CAsmObject*			pcObject;
	CArrayChars			aszMissing;
	CArrayChars			aszTested;		//The functions it calls by name and tests for an exception (CCPPUnit::GetTestedCallees).
	CArrayChars			aszLayouts;		//The classes it laid out (CCPPUnit::GetLayouts), with SetLayoutsFile.
	ECPP65CompileAgain	eAgain;
	size				uiTurn;			//Its turn with the imports (CIRImports::BeginTurn).
	bool				bResult;
	CChars				szErrors;
	CChars				szWarnings;
	CSpillStore*		pcSpillStore;	//The builder's index tree (SetSpillDirectory), or cSpillStore.
	CMemorySpillStore	cSpillStore;
	size				uiLazySkipped;
	size				uiLazyLoaded;
	size				uiLazyRead;
	CCPPCompileStatistics	cStatistics;	//What compiling it was counted and timed in, until it is added to the builder's (FinishUnit).
	CCPPUnitCompiler*	pcCompiler;		//While it is being compiled.
	ECPP65UnitStage		eStage;			//While it waits for its turn.
	CCPPLibraryUnits*	pcLibraryUnits;	//Its library's units, if they are kept (SetLibraryDirectory); NULL if not.
	CChars				szListing;		//Where its listing is written (CCPPBuild::GetListingPath), empty if none are.
	bool				bOwnListing;	//No other unit's is written there.
	SCPPStoredUnit*		psStored;		//With SetUnitsDirectory, what compiling it gave, for the next build...
	SCPPStoredUnit*		psBefore;		//...and what the program's last build kept of it, NULL for nothing...
	SCPPStoredUnit*		psLibrary;		//...and what its library has, once that is looked for.  What is used of either is moved to psStored.
	bool				bLibraryRead;	//It has been.
	ECPP65UnitKept		eKept;			//Which of them may be used for the compile it is at.
	int					iCompile;		//Which compile of it this is (CPP_COMPILE_FIRST, or AGAIN).
	size				uiCompiled;		//How many times it was compiled, not taken from either.
	bool				bHasObject;		//Its object is there, compiled or read: one to be compiled again isn't read.
	bool				bNewObject;		//It isn't the one the program's last build kept.
	bool				bObjectWritten;	//It is in its file in the program's folder, where it is linked from (PutObject).
};


typedef CArrayTemplatePtr<SCPP65CompiledUnit>	CArrayCPP65CompiledUnits;


//A unit that has finished compiling, with the errors and warnings it had, as soon as it has (SetUnitReports).
struct SCPP65UnitReport
{
	CChars	szName;		//The unit's file name, without its directory.
	CChars	szErrors;
	CChars	szWarnings;
	bool	bAgain;		//A unit compiled a second time; it was reported the first time too.
	bool	bCompiled;	//False if it wasn't: an earlier build's was used (SetUnitsDirectory, SetLibraryDirectory).
};


typedef CArrayTemplate<SCPP65UnitReport>	CArrayCPP65UnitReports;


//Compiles a project's units (CCPP65Builder has one): each into its object (pcProgram's, CCPPProgramLinker::
//AddUnitObject), preprocessed just before it is compiled and its tokens and source freed after, several at once on
//the jobs (SetJobs).  What they share is used as if they were compiled one after another: a header is tokenised by the
//first to include it; their objects are added in order; the W65C816's small functions are found and exported in each
//unit's turn (the imports, CIRImports), a unit waiting for its turn without a thread; the header declarations they
//parse can't change what any of them is compiled to (the header index); and their errors and warnings are added in
//order at the end.  A unit that called one of those functions before it was exported is compiled again after them
//all, in another turn.  With a folder to keep them in (SetUnitsDirectory) the units' objects are kept for the next build,
//with what each took from the imports and gave them: one that hasn't changed, and would take the same, isn't compiled but
//gives the same in its turn (CIRImports::Replay), and its object is read.  A library's units are kept beside the library
//too (SetLibraryDirectory), for the first build of another program that has it.  Each unit is compiled by a
//CCPPUnitCompiler, with a workspace from those the units share.
class CCPPUnitSchedule
{
friend class CCPPUnitCompiler;
protected:
	CCPPBuild*						mpcBuild;				//What the units are built for and how.
	CCPPProgramLinker*				mpcProgram;				//Where their objects go.
	CProject*						mpcProject;				//The units.
	CChars*							mpszErrors;				//Their errors and warnings, added in order...
	CChars*							mpszWarnings;
	CCPPCompileStatistics*			mpcStatistics;			//...and their counts and times.
	CIRImports						mcImports;				//The units' small functions, for inlining in the others.
	CSpillStore*					mpcSpillStore;			//Where the units' functions' code waits to be assembled (SetSpillDirectory).
	CMemorySpillStore				mcMemorySpillStore;
	CIndexTreeSpillStore			mcIndexTreeSpillStore;
	CCPPHeaderIndex					mcHeaderIndex;			//The header declarations the units have parsed.
	size							muiLazySkipped;			//The units' header declarations left unparsed (CCPPBuild::SetLazyHeaders)...
	size							muiLazyLoaded;			//...and loaded when used...
	//noinspection LockConsistency: added to once the units' jobs are waited for (FinishUnit), and asked for after that.
	size							muiLazyRead;			//...of them read as parsed before, not parsed again.
	CJobs*							mpcJobs;				//What compiles the units (SetJobs), or NULL for one at a time.
	CJobs*							mpcUnitJobs;			//What CompileUnits is compiling the units with (units waiting for their turns are resumed on it).
	CMutex							mcCompilingMutex;
	CConditionVariable				mcCompiledCondition;
	size							muiCompiling;			//Units given to mpcJobs that haven't finished.
	size							muiUnitsFinished;		//Units that have finished compiling (NumUnitsFinished).
	CArrayTemplatePtr<CCPP65UnitWorkspace>	mapcWorkspaces;	//Those no unit is being compiled with (TakeWorkspace).
	size							muiCompiledAgain;		//Units compiled a second time.
	//noinspection LockConsistency: read before the units' threads start, and changed again once they have finished; each takes its own unit.
	CCPPStoredUnits					mcStored;				//What the last build kept of the units, and then what this one keeps (SetUnitsDirectory).
	//noinspection LockConsistency: set before the units' threads start, and not changed while they run.
	bool							mbReadStored;			//What earlier builds kept is used.
	//noinspection LockConsistency: as mcStored.
	CArrayCPPLibraryUnits			mapcLibraryUnits;		//The libraries whose units are kept for every program (SetLibraryDirectory).
	size							muiCompiles;			//Times a unit was compiled...
	size							muiReused;				//...and units that weren't at all.
	bool							mbUnitReports;			//Each unit is reported as it finishes (SetUnitReports).
	int32							miCancelled;			//Cancel was called (atomic): no more units are started.
	CArrayCPP65UnitReports			masUnitReports;			//Those not taken yet (TakeUnitReports), under mcCompilingMutex.

public:
	void					Init(CCPPBuild* pcBuild, CCPPProgramLinker* pcProgram, CProject* pcProject, CChars* pszErrors, CChars* pszWarnings, CCPPCompileStatistics* pcStatistics);
	void					Kill(void);

	void					SetJobs(CJobs* pcJobs);
	void					SetUnitReports(bool bUnitReports);
	void					TakeUnitReports(CArrayCPP65UnitReports* pasDest);
	static void				KillUnitReports(CArrayCPP65UnitReports* pasReports);
	bool					SetSpillDirectory(const char* szDirectory, lsize uiCacheSize);
	void					SetUnitsDirectory(const char* szDirectory, const char* szMadeWith, bool bRead = true);
	void					SetLibraryDirectory(const char* szLibrary, const char* szDirectory);
	void					SetForceImportsMissed(bool bForce);
	size					NumLazySkipped(void) const;
	size					NumLazyLoaded(void) const;
	size					NumLazyRead(void) const;
	size					NumCompiledAgain(void) const;
	bool					ReusesUnits(void);
	size					NumCompiles(void) const;
	size					NumReused(void) const;
	size					NumImportsMissed(void) const;
	size					NumImportsStale(void) const;
	size					NumImportsParked(void) const;
	size					NumUnitsFinished(void);

	bool					CompileUnits(size uiUnits);
	void					Cancel(void);
	bool					IsCancelled(void);

protected:
	CJobs*					UnitJobs(CSerialJobs* pcSerialJobs);
	void					StartUnit(SCPP65CompiledUnit* psUnit, CTranslationUnit* pcFile, size uiTurn, bool bOwnSpillStore);
	void					RunUnit(CJobs* pcJobs, JobFunction fJob, SCPP65CompiledUnit* psUnit, size uiMaxCompiling);
	void					FinishUnit(SCPP65CompiledUnit* psUnit, bool bWarnings);
	bool					CalleeExported(SCPP65CompiledUnit* psUnit);
	void					CompileUnit(SCPP65CompiledUnit* psUnit, bool bReport);
	void					CompileUnitAgain(SCPP65CompiledUnit* psUnit);
	void					DecideAgain(SCPP65CompiledUnit* psUnit);
	void					Compiled(CCPPUnitCompiler* pcCompiler);
	void					Resume(SCPP65CompiledUnit* psUnit);
	static void				ResumeUnit(void* pvSchedule, void* pvUnit, bool bStale);
	static void				ResumeUnitJob(void* pvUnit);
	static void				RestartUnitJob(void* pvUnit);
	void					UnitFinished(void);
	bool					KeepsUnits(void);
	void					DeleteOtherListings(void);
	void					UnitName(CTranslationUnit* pcFile, CChars* pszDest);
	void					FindSameListings(CHashSetString<>* pcSame);
	void					OpenLibraryUnits(void);
	CCPPLibraryUnits*		FindLibraryUnits(CLibrary* pcLibrary);
	uint64					OptionsKey(CLibrary* pcLibrary);
	uint64					LibraryKey(CLibrary* pcLibrary);
	uint64					UnitKey(SCPP65CompiledUnit* psUnit);
	void					FindStored(SCPP65CompiledUnit* psUnit);
	EIRArrival				ArriveStored(SCPP65CompiledUnit* psUnit, ECPP65UnitStage eStage, bool bNext);
	SCPPStoredUnit*			KeptUnit(SCPP65CompiledUnit* psUnit);
	SCPPStoredCompile*		StoredCompile(SCPP65CompiledUnit* psUnit);
	SCPPStoredCompile*		NextStoredCompile(SCPP65CompiledUnit* psUnit);
	SCPPStoredCompile*		ReadStoredCompile(SCPP65CompiledUnit* psUnit);
	bool					ReadKept(SCPP65CompiledUnit* psUnit, SCPPStoredUnit* psKept);
	SCPPStoredCompile*		PutCompile(SCPP65CompiledUnit* psUnit);
	bool					ReplayCompile(SCPP65CompiledUnit* psUnit);
	void					CompileStoredAgain(SCPP65CompiledUnit* psUnit, bool bNext);
	void					ReplayAgain(SCPP65CompiledUnit* psUnit);
	static void				ClearObject(SCPP65CompiledUnit* psUnit);
	void					PutObject(SCPP65CompiledUnit* psUnit);
	bool					WriteObject(SCPP65CompiledUnit* psUnit);
	bool					IsListingAsStored(SCPP65CompiledUnit* psUnit);
	void					ReadListingStamp(SCPP65CompiledUnit* psUnit, SFileStamp* psDest);
	void					DeleteListing(SCPP65CompiledUnit* psUnit);
	static void				ForgetStored(SCPPStoredUnit** ppsStored);
	bool					CompileReplayed(CArrayCPP65CompiledUnits* papsUnits, CJobs* pcJobs, size uiMaxCompiling);
	void					WriteStored(CArrayCPP65CompiledUnits* papsUnits, CJobs* pcJobs, size uiMaxCompiling);
	static void				WriteObjectJob(void* pvUnit);
	void					ReplayTurn(SCPP65CompiledUnit* psUnit);
	void					FinishReplayTurn(SCPP65CompiledUnit* psUnit);
	static void				ReplayTurnJob(void* pvUnit);
	static void				CompileReplayedJob(void* pvUnit);
	void					ReportUnit(SCPP65CompiledUnit* psUnit, bool bFirst, bool bCompiled);
	CCPP65UnitWorkspace*	TakeWorkspace(void);
	void					GiveBackWorkspace(CCPP65UnitWorkspace* pcWorkspace);
	void					KillWorkspaces(void);
	static void				CompileUnitJob(void* pvUnit);
	static void				CompileUnitAgainJob(void* pvUnit);
};


#endif // __C_P_P_UNIT_SCHEDULE_H__
