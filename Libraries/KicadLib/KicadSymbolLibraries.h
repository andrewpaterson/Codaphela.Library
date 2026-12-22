/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela KicadLib

Codaphela KicadLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela KicadLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela KicadLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __KICAD_SYMBOL_LIBRARIES_H__
#define __KICAD_SYMBOL_LIBRARIES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "KicadSchemFile.h"


class CKicadPathVariables;


//The name of a symbol library table's file, in a project's directory and in KiCad's settings directory.
#define KICAD_SYMBOL_LIBRARY_TABLE	"sym-lib-table"


//What CKicadSymbolLibraries::GetSymbol found.
enum EKicadSymbolLibraryFound
{
	KSLF_Found,
	KSLF_NoLibraryName,  //The symbol's id names no library ("R", not "Device:R").
	KSLF_NotInTable,  //No table has the library.
	KSLF_PathNotSet,  //The library's path uses a variable that isn't set, as KiCad's own libraries' do.
	KSLF_NoFile,  //The library's file doesn't exist.
	KSLF_NotRead,  //The library's file couldn't be read as a symbol library.
	KSLF_NoSymbol,  //The library hasn't the symbol.
};


//KiCad's symbol libraries, found as KiCad finds them.  A symbol's library id ("HCP65:Audio_Clock") names its library
//before the colon, and a symbol library table gives that name a file: the table beside the schematic the symbol is
//drawn in (its project's sym-lib-table), and then the one in KiCad's settings directory (the global one,
//LoadGlobalTable).  A table's entries that aren't KiCad's own format ("Legacy", "Table"), or are disabled, are left
//out.
//
//A project's table is read the first time a symbol drawn in its directory is asked for, and a library the first time
//one of its symbols is; both are kept until Kill.  A library whose file is missing or can't be read is asked for once.
//
//An entry whose path uses a variable that isn't set is passed over without an error (KSLF_PathNotSet): KiCad's own
//libraries are at ${KICAD10_SYMBOL_DIR}, which KiCad knows without its being set anywhere.  In a project's table
//${KIPRJMOD} is the table's directory.
class CKicadSymbolLibraries
{
protected:
	CKicadPathVariables*				mpcVariables;
	CChars								mszGlobalTable;  //The global table's file, empty for none.
	CArrayChars							maszTablesAsked;  //Every table file asked for,
	CArrayChars							maszTablesRead;  //and those that were there and were tables.
	CArrayChars							maszEntryTables;  //Each entry's table's file,
	CArrayChars							maszEntryNames;  //its library's name
	CArrayChars							maszEntryPaths;  //and its library's path as the table has it.
	CArrayChars							maszLibraryFiles;  //Every library file asked for,
	CArrayTemplatePtr<CKicadSchemFile>	mapcLibraries;  //and the library read from it, NULL if it couldn't be.

public:
	void					Init(CKicadPathVariables* pcVariables);
	void					Kill(void);

	bool					LoadGlobalTable(void);
	bool					LoadGlobalTable(const char* szFileName);
	bool					ReadTable(char* szText, const char* szFileName);

	CKicadSchemLibSymbol*	GetSymbol(const char* szLibraryId, const char* szDrawnIn, EKicadSymbolLibraryFound* peFound);

	const char*				GetGlobalTable(void) const;
	size					NumEntries(void) const;
	size					NumLibrariesRead(void) const;

protected:
	bool					LoadTable(const char* szFileName);
	size					FindEntry(const char* szTable, const char* szName);
	CKicadSchemFile*		GetLibrary(size uiEntry, EKicadSymbolLibraryFound* peFound);
};


#endif // __KICAD_SYMBOL_LIBRARIES_H__

