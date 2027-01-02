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
#ifndef __I_R_IMPORTS_TURN_H__
#define __I_R_IMPORTS_TURN_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashMapString.h"
#include "NameValues.h"


//What a unit being compiled has taken from the imports (CIRImports), filled in by the inliner as it looks for functions
//(CIRInliner::SetImports).
class CIRImportsUse
{
public:
	CArrayChars				maszNotFound;	//Every function it looked for and didn't find...
	CHashMapString<uint64>	mmFound;		//...and those it found, with their hashes (CIRImports::GetFunctionHash).
	CHashMapString<uint8>	mmMarks;		//What was known (IRSA_Carried) of each symbol it took with a function, when it first took it.

public:
	void	Init(void);
	void	Kill(void);
};


//A function a unit exported.
struct SIRImportsFunction
{
	//noinspection LockConsistency: the unit's, whose turn fills it in; it is written once every unit has finished.
	CChars		szName;
	//noinspection LockConsistency: as szName.
	CLargeChars	szText;		//As IR text.
	//noinspection LockConsistency: as szName.
	uint64		ulliHash;	//Of the text.
};


typedef CArrayTemplate<SIRImportsFunction>	CArrayIRImportsFunctions;


//What a unit took from the imports and gave them in its turn, kept for a later build.  The same unit compiled in a turn
//where it would take the same (CIRImports::IsAsFound) is compiled to the same code and gives the same (Replay).
struct SIRImportsTurn
{
	CNameValues					cFound;			//As CIRImportsUse's, when its turn came.
	CNameValues					cNotFound;
	CNameValues					cMarks;
	//noinspection LockConsistency: the unit's, whose turn fills it in; it is written once every unit has finished.
	CArrayIRImportsFunctions	asExported;		//The functions it exported...
	CNameValues					cPresent;		//...those it would have, but another unit had already...
	//noinspection LockConsistency: as asExported.
	CNameValues					cKnown;			//...and what it knew of every symbol that isn't its own, which goes with them.

	void	Init(void);
	void	Kill(void);
	void	ReInit(void);
	void	Took(CIRImportsUse* pcUse);
	bool	GivesAs(SIRImportsTurn* psOther);
	bool	Write(CFileWriter* pcFile);
	bool	Read(CFileReader* pcFile);
};


#endif // __I_R_IMPORTS_TURN_H__
