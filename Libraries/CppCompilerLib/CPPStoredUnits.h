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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/HashMapString.h"


//What compiling a unit the first time gave the units after it, kept for the next build: the small functions it
//exported, and what else of that compile the builder keeps when the unit is compiled again.
struct SCPPStoredUnit
{
	CChars		szName;			//The unit's (CCPPUnitSchedule::UnitName).
	uint64		ulliKey;		//A hash of the unit's source, as preprocessed, and how it was compiled (CCPPUnitSchedule::UnitKey).
	uint64		ulliBefore;		//A hash of everything exported before its turn (SIRImportsTurn).
	CLargeChars	szFunctions;	//What it exported in its turn (SIRImportsTurn).
	CChars		szWarnings;		//The warnings it had once preprocessed.
	CArrayChars	aszMissing;		//The functions it calls that weren't exported then (SCPP65CompiledUnit).
	CArrayChars	aszTested;
	CArrayChars	aszLayouts;

	void	Init(void);
	void	Kill(void);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
};


//The units compiled twice in a build, by name, and the file they are kept in for the next (CCPPUnitSchedule::
//SetUnitsFile).  The file is only used by what it was made with (szMadeWith: the compiler, and whatever else the units'
//keys don't have) and only if it is whole, which a hash of it says.
class CCPPStoredUnits
{
protected:
	CArrayTemplatePtr<SCPPStoredUnit>	mapsUnits;
	CHashMapString<size>				mmNames;	//Each one's index in mapsUnits.

public:
	void			Init(void);
	void			Kill(void);
	void			ReInit(void);
	bool			Read(const char* szFile, const char* szMadeWith);
	bool			Write(const char* szFile, const char* szMadeWith);
	void			Add(SCPPStoredUnit* psUnit);
	SCPPStoredUnit*	Get(const char* szName);
	size			NumUnits(void) const;

protected:
	bool			ReadUnits(CFileReader* pcFile, const char* szMadeWith);
	bool			WriteUnits(CFileWriter* pcFile, const char* szMadeWith);
};


#endif // __C_P_P_STORED_UNITS_H__
