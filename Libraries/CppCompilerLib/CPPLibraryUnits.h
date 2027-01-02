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
#ifndef __C_P_P_LIBRARY_UNITS_H__
#define __C_P_P_LIBRARY_UNITS_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayUint8.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "AssemblerLib/AsmObject.h"
#include "CPPUnitFiles.h"


class CLibrary;
struct SCPPStoredUnit;


//A project library's units as builds have compiled them, kept in a folder beside the library for every program that has
//the library (CCPPUnitSchedule::SetLibraryDirectory).  Units compiled with other options or defines are other code, so each
//set of those has a folder in it.  The folder is all made by one compiler, which a file in it names: the first build by
//another empties it.  A unit has three files: its object, its listing, and a record (SCPPStoredUnit) with the hashes of
//those two.  Several programs may be built at once: files that don't belong together, or aren't whole, don't have the
//hashes, and aren't used.
class CCPPLibraryUnits
{
protected:
	CChars			mszLibrary;		//Its name.
	CChars			mszDirectory;	//Its sets' folder...
	CCPPUnitFiles	mcFiles;		//...and the one of its units' set in this build (SetOptions).
	CChars			mszMadeWith;	//The compiler of this build.
	bool			mbReadable;		//The folder is made by it.

public:
	void			Init(const char* szLibrary, const char* szDirectory);
	void			Kill(void);
	bool			IsOf(CLibrary* pcLibrary);
	void			SetOptions(uint64 ulliOptions, const char* szMadeWith);
	void			MakeDirectory(void);

	SCPPStoredUnit*	Read(const char* szUnit, uint64 ulliKey);
	bool			ReadObject(SCPPStoredUnit* psUnit, CAsmObject* pcObject);
	bool			ReadListing(SCPPStoredUnit* psUnit, const char* szListing);
	bool			Write(SCPPStoredUnit* psUnit, const char* szObject, const char* szListing);

protected:
	bool			WriteObject(SCPPStoredUnit* psUnit, const char* szObject);
	void			MadeWithPath(CChars* pszDest);
	uint64			MadeWithHash(void);
	bool			ReadRecord(CArrayUint8* pacRecord, SCPPStoredUnit* psUnit);
	bool			WriteListing(SCPPStoredUnit* psUnit, const char* szListing);
	bool			WriteRecord(SCPPStoredUnit* psUnit);
};


typedef CArrayTemplatePtr<CCPPLibraryUnits>	CArrayCPPLibraryUnits;


#endif // __C_P_P_LIBRARY_UNITS_H__
