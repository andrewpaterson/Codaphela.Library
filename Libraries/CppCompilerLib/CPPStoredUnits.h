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
#ifndef __C_P_P_STORED_UNITS_H__
#define __C_P_P_STORED_UNITS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/DirectoryWatcher.h"
#include "CPPUnitFiles.h"
#include "IRImportsTurn.h"


//What compiling a unit gave, the first time or when it was compiled again, but for its object.
struct SCPPStoredCompile
{
	SIRImportsTurn	sTurn;			//What it took from the imports and gave them.
	CArrayChars		aszMissing;		//The functions it calls that weren't exported then (SCPP65CompiledUnit).
	CArrayChars		aszTested;
	CArrayChars		aszLayouts;

	void	Init(void);
	void	Kill(void);
	void	ReInit(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
};


//Which of a unit's compiles (SCPPStoredUnit::apsCompiles).
#define CPP_COMPILE_FIRST	0
#define CPP_COMPILE_AGAIN	1
#define CPP_NUM_COMPILES	2


//What a build gave of a unit, kept for the next.  Its object is the last compile's, in a file of its own.
struct SCPPStoredUnit
{
	CChars				szName;			//The unit's (CCPPUnitSchedule::UnitName).
	uint64				ulliKey;		//A hash of the unit's source, as preprocessed, and how it was compiled (CCPPUnitSchedule::UnitKey).
	CChars				szWarnings;		//The warnings it had once preprocessed.
	SCPPStoredCompile*	apsCompiles[CPP_NUM_COMPILES];	//NULL for one that wasn't done.
	uint64				ulliObject;		//A hash of the object's file.
	SFileStamp			sListing;		//Its listing's, as the build left it.
	uint64				ulliListing;	//A hash of its library's copy of its listing (CCPPLibraryUnits), 0 if it has none.

	void				Init(void);
	void				Kill(void);
	SCPPStoredCompile*	PutCompile(int iCompile);
	void				TakeCompile(SCPPStoredUnit* psFrom, int iCompile);
	bool				Write(CFileWriter* pcFile);
	bool				Read(CFileReader* pcFile);
};


//What a build keeps of its units for the next (CCPPUnitSchedule::SetUnitsDirectory), in a folder: a file of each unit's
//object, and one of the rest, the index.  The index is only used by what it was made with (szMadeWith: the compiler, and
//whatever else the units' keys don't have) and only if it is whole, which a hash of it says.  It has a hash of each
//object's file too, and is written after them: what a build stopped half way, or anything else, left there isn't used.
class CCPPStoredUnits
{
protected:
	CCPPUnitFiles						mcFiles;		//With no folder nothing is kept.
	CChars								mszMadeWith;
	CArrayTemplatePtr<SCPPStoredUnit>	mapsUnits;		//NULL for one that was taken.
	CHashMapString<size>				mmNames;		//Each one's index in mapsUnits.

public:
	void			Init(void);
	void			Kill(void);
	void			SetDirectory(const char* szDirectory, const char* szMadeWith);
	bool			HasDirectory(void);
	const char*		GetMadeWith(void) const;
	void			MakeDirectory(void);

	bool			Read(void);
	bool			Write(void);
	void			RemoveAll(void);
	void			Add(SCPPStoredUnit* psUnit);
	bool			Has(const char* szName);
	SCPPStoredUnit*	Take(const char* szName);
	size			NumUnits(void) const;

	bool			UseObject(SCPPStoredUnit* psUnit, CAsmObject* pcObject);
	bool			WriteObject(SCPPStoredUnit* psUnit, CArrayUint8* pacBytes);
	void			ObjectPath(SCPPStoredUnit* psUnit, CChars* pszDest);

protected:
	void			KillUnits(void);
	void			IndexPath(CChars* pszDest);
	bool			ReadUnits(CFileReader* pcFile);
	bool			WriteUnits(CFileWriter* pcFile);
	void			DeleteOtherObjects(void);
};


#endif // __C_P_P_STORED_UNITS_H__
