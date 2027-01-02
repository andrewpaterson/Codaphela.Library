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
#include "BaseLib/HashSetString.h"
#include "IRModule.h"
#include "NameSet.h"
#include "IRImportsTurn.h"


//How a unit arrives at its turn (CIRImports::Arrive).
enum EIRArrival
{
	IRA_Turn,		//It is the unit's turn: it goes on.
	IRA_Parked,		//It waits, without a thread: it is resumed (IRImportsResume) in its turn, or when it is stale.
	IRA_Stale,		//A function it looked for and didn't find has been exported, or it can't replay: it does its work (again) first.
};


//Resumes a parked unit (pvUnit, given to Arrive): in its turn, or (bStale) to do its work again before its turn.
typedef void (*IRImportsResume)(void* pvContext, void* pvUnit, bool bStale);


//A unit waiting for its turn (CIRImports::Arrive).
struct SIRParkedUnit
{
	size		uiTurn;
	void*		pvUnit;
	CNameSet*	pcNotFound;		//The functions it looked for and didn't find, NULL if it isn't resumed when one is exported.
	SIRImportsTurn*	psReplay;	//It waits to replay this, and is resumed stale if that changes; NULL if it doesn't.
};


typedef CArrayTemplate<SIRParkedUnit> CArrayIRParkedUnits;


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
//What a unit took and gave in its turn can be recorded (Record) and kept for a later build, where the unit, if it hasn't
//changed and would take the same (IsAsFound), gives the same (Replay) without being compiled.  The imports are then as
//they would be if it had been.  One waiting to do so is resumed early, stale, as soon as a unit before it has given
//something else than it took (ResumeChanged): a guess where a function isn't exported any more, as another unit may yet
//export it.  It is made to compile such units side by side; IsAsFound, in the unit's turn, decides.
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
	//noinspection LockConsistency: as mcModule.
	CArrayTemplate<uint64>	maulliHashes;	//Each function's hash, by its symbol (GetFunctionHash).
	//noinspection LockConsistency: a unit's turn, which one thread has at a time, is what changes it.
	SIRImportsTurn*		mpsRecord;		//What the unit whose turn it is exports is added to it (Record), NULL for nowhere...
	//noinspection LockConsistency: as mpsRecord.
	SIRImportsTurn*		mpsBefore;		//...and what it took and gave in the build before, NULL if that isn't known.
	//noinspection LockConsistency: holding mcMutex, but for ResetTurns, before the units start; IsAsFound reads it only for MayBeAsFound, which does.
	CHashSetString<>	mcLost;			//The functions units compiled in this build export no more.

public:
	void			Init(size uiMaxInstructions);
	void			Kill(void);

	void			ResetTurns(void);
	void			BeginTurn(size uiTurn);
	void			EndTurn(size uiTurn);
	void			BeginRead(void);
	void			EndRead(void);
	bool			Missed(CIRImportsUse* pcUse);
	void			SetResume(IRImportsResume fResume, void* pvContext);
	EIRArrival		Arrive(size uiTurn, void* pvUnit, CArrayChars* paszNotFound, SIRImportsTurn* psReplay = NULL);
	size			NumMissed(void) const;
	size			NumStale(void) const;
	size			NumParked(void) const;
	void			SetForceMisses(bool bForceMisses);

	void			Record(SIRImportsTurn* psRecord, SIRImportsTurn* psBefore);
	bool			IsAsFound(SIRImportsTurn* psTurn, bool bInTurn = true);
	bool			Replay(SIRImportsTurn* psTurn);
	void			Restart(void);

	bool			Export(CIRModule* pcModule, CIRFunction* pcFunction);
	CIRFunction*	Find(const char* szName);
	uint64			GetFunctionHash(CIRFunction* pcFunction);
	size			NumFunctions(void) const;
	CIRModule*		GetModule(void);

protected:
	bool			IsExportable(CIRModule* pcModule, CIRFunction* pcFunction);
	bool			ParseFunction(const char* szText, const char* szName, uint64 ulliHash);
	void			RecordKnown(CIRModule* pcModule);
	void			ResumeChanged(void);
	bool			MayBeAsFound(SIRImportsTurn* psTurn);
	void			ResumeStale(CArrayIRParkedUnits* pasStale);
	bool			AnyFound(CArrayChars* paszNames);
	void			ResumeStale(const char* szName);
	void			KillParked(SIRParkedUnit* psParked);
	bool			IsLocalSymbol(CIRModule* pcModule, SIRReference sValue);
	bool			IsLocalSymbol(CIRModule* pcModule, uint32 uiSymbol);
};


#endif // __I_R_IMPORTS_H__
