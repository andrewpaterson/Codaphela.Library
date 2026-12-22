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
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "KicadSchemParser.h"
#include "KicadPathVariables.h"
#include "KicadSymbolLibraries.h"


//////////////////////////////////////////////////////////////////////////
//
// The variables must outlive the libraries.
//
//////////////////////////////////////////////////////////////////////////
void CKicadSymbolLibraries::Init(CKicadPathVariables* pcVariables)
{
	mpcVariables = pcVariables;
	mszGlobalTable.Init();
	maszTablesAsked.Init();
	maszTablesRead.Init();
	maszEntryTables.Init();
	maszEntryNames.Init();
	maszEntryPaths.Init();
	maszLibraryFiles.Init();
	mapcLibraries.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The symbols GetSymbol gave are the libraries', and go with them.
//
//////////////////////////////////////////////////////////////////////////
void CKicadSymbolLibraries::Kill(void)
{
	size				i;
	CKicadSchemFile*	pcLibrary;

	for (i = 0; i < mapcLibraries.NumElements(); i++)
	{
		pcLibrary = mapcLibraries.GetPtr(i);
		SafeKill(pcLibrary);
	}
	mapcLibraries.Kill();
	maszLibraryFiles.Kill();
	maszEntryPaths.Kill();
	maszEntryNames.Kill();
	maszEntryTables.Kill();
	maszTablesRead.Kill();
	maszTablesAsked.Kill();
	mszGlobalTable.Kill();
	mpcVariables = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The sym-lib-table of KiCad's settings directory (see
// CKicadPathVariables::GetSettingsDirectory) as the global table.  False
// if there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSymbolLibraries::LoadGlobalTable(void)
{
	CChars		szFileName;
	CFileUtil	cFileUtil;
	bool		bResult;

	bResult = false;
	if (mpcVariables->GetSettingsDirectory(&szFileName))
	{
		cFileUtil.AppendToPath(&szFileName, KICAD_SYMBOL_LIBRARY_TABLE);
		bResult = LoadGlobalTable(szFileName.Text());
	}
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The file as the global table, in place of any before it.  False, and
// no global table, if it isn't there or isn't a table.
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSymbolLibraries::LoadGlobalTable(const char* szFileName)
{
	CFileUtil	cFileUtil;

	mszGlobalTable.Set(szFileName);
	cFileUtil.FullPath(&mszGlobalTable);
	if (!LoadTable(mszGlobalTable.Text()))
	{
		mszGlobalTable.Clear();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The table's file read, the first time it's asked for.  False if it
// isn't there or isn't a table, then and after.
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSymbolLibraries::LoadTable(const char* szFileName)
{
	CTextFile	cFile;
	CFileUtil	cFileUtil;
	bool		bResult;

	if (maszTablesAsked.GetIndex(szFileName) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return maszTablesRead.GetIndex(szFileName) != ARRAY_ELEMENT_NOT_FOUND;
	}
	maszTablesAsked.Add(szFileName);
	if (!cFileUtil.Exists(szFileName))
	{
		return false;
	}

	cFile.Init();
	bResult = cFile.Read(szFileName);
	if (bResult)
	{
		cFile.PassifyNewlines();
		bResult = ReadTable(cFile.Text(), szFileName);
	}
	cFile.Kill();
	if (bResult)
	{
		maszTablesRead.Add(szFileName);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A table's text, its entries added as the table szFileName's:
// (sym_lib_table (version 7) (lib (name "HCP65") (type "KiCad") (uri
// "${_658_COMPUTER_}/Kicad/Symbols/HCP65.kicad_sym") (options "") (descr
// "")) ...).  The text must not contain carriage returns.  False if it
// isn't a table.
//
//////////////////////////////////////////////////////////////////////////
bool CKicadSymbolLibraries::ReadTable(char* szText, const char* szFileName)
{
	CKicadSchemParser		cParser;
	CKicadSchemExpressions	cExpressions;
	CKicadSchemExpression*	pcRoot;
	CKicadSchemExpression*	pcLibrary;
	ETristate				tResult;
	size					i;
	const char*				szName;
	const char*				szType;
	const char*				szPath;

	cExpressions.Init();
	if (!cParser.Init(szText, strlen(szText), (char*)szFileName, &cExpressions))
	{
		cParser.Kill();
		cExpressions.Kill();
		return false;
	}
	tResult = cParser.Parse();
	cParser.Kill();
	pcRoot = (tResult == TRITRUE) ? cExpressions.GetRoot() : NULL;
	if ((pcRoot == NULL) || !pcRoot->Is("sym_lib_table"))
	{
		cExpressions.Kill();
		return gcLogger.Error2(__METHOD__, " [", szFileName, "] isn't a KiCad symbol library table.", NULL);
	}

	for (i = 0; i < pcRoot->NumChildren(); i++)
	{
		pcLibrary = pcRoot->GetChild(i);
		if (!pcLibrary->Is("lib") || (pcLibrary->FindChild("disabled") != NULL) || pcLibrary->ContainsSymbol("disabled"))
		{
			continue;
		}
		szName = pcLibrary->GetChildText("name");
		szType = pcLibrary->GetChildText("type");
		szPath = pcLibrary->GetChildText("uri");
		if (StrEmpty(szName) || StrEmpty(szPath) || (szType == NULL) || (StringCompare(szType, "KiCad") != 0))
		{
			continue;
		}
		if (FindEntry(szFileName, szName) == ARRAY_ELEMENT_NOT_FOUND)
		{
			maszEntryTables.Add(szFileName);
			maszEntryNames.Add(szName);
			maszEntryPaths.Add(szPath);
		}
	}
	cExpressions.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The table's entry for the library, ARRAY_ELEMENT_NOT_FOUND for none.
//
//////////////////////////////////////////////////////////////////////////
size CKicadSymbolLibraries::FindEntry(const char* szTable, const char* szName)
{
	size	i;

	for (i = 0; i < maszEntryNames.NumElements(); i++)
	{
		if ((StringCompare(maszEntryNames.GetText(i), szName) == 0) && (StringCompare(maszEntryTables.GetText(i), szTable) == 0))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// The entry's library, read from its file the first time.  NULL, and why
// in peFound, if it can't be.
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemFile* CKicadSymbolLibraries::GetLibrary(size uiEntry, EKicadSymbolLibraryFound* peFound)
{
	CChars				szPath;
	CChars				szFile;
	CChars				szTableFile;
	CChars				szTableDirectory;
	CFileUtil			cFileUtil;
	size				uiLibrary;
	CKicadSchemFile*	pcLibrary;
	bool				bExists;

	//A project's own directory, in its table.
	szTableFile.Init();
	szTableDirectory.Init();
	cFileUtil.SplitPath(maszEntryTables.GetText(uiEntry), &szTableFile, &szTableDirectory);
	szPath.Init(maszEntryPaths.GetText(uiEntry));
	szPath.Replace("${KIPRJMOD}", szTableDirectory.Text());
	szTableDirectory.Kill();
	szTableFile.Kill();

	if (!mpcVariables->HasVariables(szPath.Text()) || !mpcVariables->Resolve(szPath.Text(), maszEntryTables.GetText(uiEntry), &szFile))
	{
		szPath.Kill();
		*peFound = KSLF_PathNotSet;
		return NULL;
	}
	szPath.Kill();

	uiLibrary = maszLibraryFiles.GetIndex(szFile.Text());
	if (uiLibrary != ARRAY_ELEMENT_NOT_FOUND)
	{
		pcLibrary = mapcLibraries.GetPtr(uiLibrary);
		*peFound = (pcLibrary != NULL) ? KSLF_Found : (cFileUtil.Exists(szFile.Text()) ? KSLF_NotRead : KSLF_NoFile);
		szFile.Kill();
		return pcLibrary;
	}

	bExists = cFileUtil.Exists(szFile.Text());
	pcLibrary = NULL;
	if (bExists)
	{
		pcLibrary = NewMalloc<CKicadSchemFile>();
		pcLibrary->Init();
		if (!pcLibrary->Load(szFile.Text()) || !pcLibrary->IsLibrary())
		{
			gcLogger.Error2(__METHOD__, " [", szFile.Text(), "] isn't a KiCad symbol library.", NULL);
			SafeKill(pcLibrary);
			pcLibrary = NULL;
		}
	}
	maszLibraryFiles.Add(szFile.Text());
	mapcLibraries.Add(pcLibrary);
	szFile.Kill();
	*peFound = (pcLibrary != NULL) ? KSLF_Found : (bExists ? KSLF_NotRead : KSLF_NoFile);
	return pcLibrary;
}


//////////////////////////////////////////////////////////////////////////
//
// The library's symbol with the id ("HCP65:Audio_Clock"), for a symbol
// drawn in the schematic szDrawnIn, whose directory's table comes before
// the global one; NULL for the global table alone.  The symbol is the
// library's.  NULL if it isn't found, and why in peFound (which may be
// NULL).
//
//////////////////////////////////////////////////////////////////////////
CKicadSchemLibSymbol* CKicadSymbolLibraries::GetSymbol(const char* szLibraryId, const char* szDrawnIn, EKicadSymbolLibraryFound* peFound)
{
	EKicadSymbolLibraryFound	eFound;
	const char*					szColon;
	CChars						szLibrary;
	CChars						szFile;
	CChars						szTable;
	CFileUtil					cFileUtil;
	size						uiEntry;
	CKicadSchemFile*			pcLibrary;
	CKicadSchemLibSymbol*		pcSymbol;

	if (peFound == NULL)
	{
		peFound = &eFound;
	}
	szColon = (szLibraryId != NULL) ? strchr(szLibraryId, ':') : NULL;
	if ((szColon == NULL) || (szColon == szLibraryId))
	{
		*peFound = KSLF_NoLibraryName;
		return NULL;
	}
	szLibrary.Init(szLibraryId, 0, (size)(szColon - szLibraryId));

	uiEntry = ARRAY_ELEMENT_NOT_FOUND;
	if (szDrawnIn != NULL)
	{
		szFile.Init();
		szTable.Init();
		cFileUtil.SplitPath(szDrawnIn, &szFile, &szTable);
		cFileUtil.AppendToPath(&szTable, KICAD_SYMBOL_LIBRARY_TABLE);
		cFileUtil.FullPath(&szTable);
		if (LoadTable(szTable.Text()))
		{
			uiEntry = FindEntry(szTable.Text(), szLibrary.Text());
		}
		szTable.Kill();
		szFile.Kill();
	}
	if ((uiEntry == ARRAY_ELEMENT_NOT_FOUND) && !mszGlobalTable.Empty())
	{
		uiEntry = FindEntry(mszGlobalTable.Text(), szLibrary.Text());
	}
	szLibrary.Kill();
	if (uiEntry == ARRAY_ELEMENT_NOT_FOUND)
	{
		*peFound = KSLF_NotInTable;
		return NULL;
	}

	pcLibrary = GetLibrary(uiEntry, peFound);
	if (pcLibrary == NULL)
	{
		return NULL;
	}
	pcSymbol = pcLibrary->GetLibSymbol(szColon + 1);
	*peFound = (pcSymbol != NULL) ? KSLF_Found : KSLF_NoSymbol;
	return pcSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKicadSymbolLibraries::GetGlobalTable(void) const { return mszGlobalTable.Text(); }
size CKicadSymbolLibraries::NumEntries(void) const { return maszEntryNames.NumElements(); }
size CKicadSymbolLibraries::NumLibrariesRead(void) const { return maszLibraryFiles.NumElements(); }

