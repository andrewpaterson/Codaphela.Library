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
#ifndef __I_R_IMPORTS_H__
#define __I_R_IMPORTS_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/SharedMutex.h"
#include "BaseLib/ConditionVariable.h"
#include "IRModule.h"
#include "NameSet.h"


//How a unit arrives at its turn (CIRImports::Arrive).
enum EIRArrival
{
	IRA_Turn,		//It is the unit's turn: it goes on.
	IRA_Parked,		//It waits, without a thread: it is resumed (IRImportsResume) in its turn, or when it is stale.
	IRA_Stale,		//A function it looked for and didn't find has been exported: it does its work again first.
};


//Resumes a parked unit (pvUnit, given to Arrive): in its turn, or (bStale) to do its work again before its turn.
typedef void (*IRImportsResume)(void* pvContext, void* pvUnit, bool bStale);


//A unit waiting for its turn (CIRImports::Arrive).
struct SIRParkedUnit
{
	size		uiTurn;
	void*		pvUnit;
	CNameSet*	pcNotFound;		//The functions it looked for and didn't find, NULL if it isn't resumed when one is exported.
	bool		bReplay;		//It waits to replay its functions (Replay), and is resumed stale if it can't (StopReplaying).
};


typedef CArrayTemplate<SIRParkedUnit> CArrayIRParkedUnits;


//What a unit's turn exported (CIRImports::Record).
struct SIRImportsTurn
{
	//noinspection LockConsistency: written as its turn ends; read once the units have all finished (CJobs::Wait).
	uint64		ulliBefore;		//A hash of everything exported before the turn (IsAsBefore).
	//noinspection LockConsistency: as ulliBefore.
	CLargeChars	szFunctions;	//The functions, and what became known of their symbols, as IR text (Replay).
};


typedef CArrayTemplate<SIRImportsTurn> CArrayIRImportsTurns;


//Functions other translation units may inline (CIRInliner::SetImports): a copy, in its own module, of each small
//function with external linkage (not local, weak or variadic) that refers to no symbol local to its unit (globals,
//the functions it calls and the like may be named: they are the same symbols in any unit, and the inliner maps them
//by name, with whether they are restrict or called in registers).  Units add their functions after they are optimised (Export); a unit compiled before a function it
//calls was exported can be compiled again (the builder's CompileUnits).
//
//Units compiled at the same time take turns (BeginTurn, EndTurn): each exports functions only in its own turn, its
//place in the order the units are compiled, so it is as if they were compiled one after another.  A unit may find
//functions before its turn (between BeginRead and EndRead), keeping the names it didn't find: in its turn, if none
//of them has been exported since (Missed), it found what it would have in its turn (an exported function never
//changes).  Otherwise it does its work again, in its turn.
//
//A unit that arrives before its turn (Arrive) doesn't hold a thread waiting: it is parked, and resumed (SetResume's
//function) when the turn before it ends, or as soon as a function it didn't find is exported (it does its work again
//then, so it misses fewer in its turn).
//
//What each turn exports can be recorded (Record) and kept for a later build, where a unit that hasn't changed, in a
//turn with the same functions exported before it (IsAsBefore), replays them (Replay) without being compiled.  The
//imports are then as they would be if it had been.
//The biggest function a unit exports for the others to inline.
#define IR_IMPORT_INSTRUCTIONS	32


class CIRImports
{
protected:
	//noinspection LockConsistency: changed only in a unit's turn, which one thread has at a time, and holding mcModuleLock.
	CIRModule			mcModule;
	size				muiMaxInstructions;
	CMutex				mcMutex;
	CConditionVariable	mcTurnChanged;
	//noinspection LockConsistency: Missed reads it in its own unit's turn, when no other thread moves it on.
	size				muiTurn;		//The unit whose turn it is.
	CSharedMutex		mcModuleLock;	//Held shared by units finding functions before their turn, exclusive to export.
	size				muiMissed;		//Turns a unit missed a function exported after it looked (Missed).
	size				muiStale;		//Units that found they had missed one before their turn (Arrive).
	size				muiParked;		//Units that waited for their turn without a thread (Arrive).
	CArrayIRParkedUnits	masParked;		//Units waiting for their turns (Arrive).
	IRImportsResume		mfResume;
	void*				mpvResumeContext;
	bool				mbForceMisses;	//Every unit misses once (SetForceMisses), for testing.
	//noinspection LockConsistency: reset before the units start; Missed reads it in its own unit's turn, when no other thread moves it on.
	size				muiForcedTurn;	//The turn last made to miss.
	//noinspection LockConsistency: changed only when no unit is compiling: before the first turn and after the last.
	bool				mbRecording;	//Each turn's functions are recorded (Record).
	//noinspection LockConsistency: a unit's turn, which one thread has at a time, is what changes it.
	CLargeChars			mszExported;	//What the turn has exported so far, recorded.
	//noinspection LockConsistency: as mszExported.
	uint64				mulliBefore;	//A hash of what the turns before it exported.
	//noinspection LockConsistency: added to holding mcMutex; read once the units have all finished (CJobs::Wait), and not changed after.
	CArrayIRImportsTurns	masTurns;	//What each turn that has ended exported.
	bool				mbReplaying;	//Units may replay their functions: none has found others exported before it (StopReplaying).

public:
	void			Init(size uiMaxInstructions);
	void			Kill(void);

	void			ResetTurns(void);
	void			BeginTurn(size uiTurn);
	void			EndTurn(size uiTurn);
	void			BeginRead(void);
	void			EndRead(void);
	bool			Missed(CArrayChars* paszNotFound);
	void			SetResume(IRImportsResume fResume, void* pvContext);
	EIRArrival		Arrive(size uiTurn, void* pvUnit, CArrayChars* paszNotFound, bool bReplay = false);
	size			NumMissed(void) const;
	size			NumStale(void) const;
	size			NumParked(void) const;
	void			SetForceMisses(bool bForceMisses);

	void			Record(void);
	void			StopRecording(void);
	SIRImportsTurn*	GetTurn(size uiTurn);
	bool			IsAsBefore(uint64 ulliBefore) const;
	bool			Replay(const char* szFunctions);
	void			StopReplaying(void);
	void			Restart(void);

	bool			Export(CIRModule* pcModule, CIRFunction* pcFunction);
	CIRFunction*	Find(const char* szName);
	size			NumFunctions(void) const;
	CIRModule*		GetModule(void);

protected:
	bool			IsExportable(CIRModule* pcModule, CIRFunction* pcFunction);
	void			RecordAttributes(uint32 uiSymbol, uint8 uiKnown);
	bool			AnyFound(CArrayChars* paszNames);
	void			ResumeStale(const char* szName);
	void			KillParked(SIRParkedUnit* psParked);
	bool			IsLocalSymbol(CIRModule* pcModule, SIRReference sValue);
	bool			IsLocalSymbol(CIRModule* pcModule, uint32 uiSymbol);
};


#endif // __I_R_IMPORTS_H__
