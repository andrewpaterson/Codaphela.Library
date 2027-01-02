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
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FNVHash.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/TextFile.h"
#include "Library.h"
#include "CPPBuild.h"
#include "CPPStoredUnits.h"
#include "CPPLibraryUnits.h"


//Changed when what a record has, or what it means, changes.
#define CPP_LIBRARY_UNITS_MAGIC		"CPPLibraryUnits 1"
#define CPP_LIBRARY_UNITS_MADE_WITH	"MadeWith"
#define CPP_LIBRARY_UNITS_RECORD	"unit"
#define CPP_LIBRARY_UNITS_LISTING	"lst"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPLibraryUnits::Init(const char* szLibrary, const char* szDirectory)
{
	mszLibrary.Init(szLibrary);
	mszDirectory.Init(szDirectory);
	mcFiles.Init();
	mszMadeWith.Init();
	mbReadable = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPLibraryUnits::Kill(void)
{
	mszMadeWith.Kill();
	mcFiles.Kill();
	mszDirectory.Kill();
	mszLibrary.Kill();
}


bool CCPPLibraryUnits::IsOf(CLibrary* pcLibrary) { return mszLibrary.Equals(pcLibrary->GetName()); }


//////////////////////////////////////////////////////////////////////////
//
// The library's units are compiled with the options and defines that hash to
// ulliOptions, by the compiler szMadeWith, in this build.
//
//////////////////////////////////////////////////////////////////////////
void CCPPLibraryUnits::SetOptions(uint64 ulliOptions, const char* szMadeWith)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szPath;

	szPath.Init(mszDirectory);
	szPath.Append(FILE_SEPARATOR)->AppendHex(ulliOptions, 16);
	mcFiles.SetDirectory(szPath.Text());

	mszMadeWith.Set(CPP_LIBRARY_UNITS_MAGIC);
	mszMadeWith.Append(' ')->Append(szMadeWith);
	szPath.Clear();
	MadeWithPath(&szPath);
	mbReadable = false;
	if (cFileUtil.Exists(szPath.Text()))
	{
		cFile.Init();
		mbReadable = cFile.Read(szPath.Text()) && mszMadeWith.Equals(cFile.Text());
		cFile.Kill();
	}
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Before its units are written: what another compiler made is removed, every
// set of it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPLibraryUnits::MakeDirectory(void)
{
	CFileUtil	cFileUtil;
	CTextFile	cFile;
	CChars		szPath;

	if (!mbReadable && cFileUtil.IsDirectory(mszDirectory.Text()))
	{
		cFileUtil.RemoveDir(mszDirectory.Text());
	}
	if (mcFiles.MakeDirectory() && !mbReadable)
	{
		szPath.Init();
		MadeWithPath(&szPath);
		cFile.Init(mszMadeWith.Text());
		mbReadable = cFile.Write(szPath.Text());
		cFile.Kill();
		szPath.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPLibraryUnits::MadeWithPath(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Append(mszDirectory);
	cFileUtil.AppendToPath(pszDest, CPP_LIBRARY_UNITS_MADE_WITH);
}


//////////////////////////////////////////////////////////////////////////
//
// This build's compiler, as a unit's record has it.
//
//////////////////////////////////////////////////////////////////////////
uint64 CCPPLibraryUnits::MadeWithHash(void) { return FNVHash64(mszMadeWith.Text(), mszMadeWith.Length()); }


//////////////////////////////////////////////////////////////////////////
//
// The unit szUnit, if it was last compiled from the same source (ulliKey,
// CCPPUnitSchedule::UnitKey), for the caller to free; else NULL.  Several
// threads may read units.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredUnit* CCPPLibraryUnits::Read(const char* szUnit, uint64 ulliKey)
{
	SCPPStoredUnit*	psUnit;
	CArrayUint8		acRecord;
	CChars			szPath;

	if (!mbReadable)
	{
		return NULL;
	}
	psUnit = NULL;
	szPath.Init();
	mcFiles.GetPath(szUnit, CPP_LIBRARY_UNITS_RECORD, &szPath);
	acRecord.Init();
	if (CCPPUnitFiles::ReadChecked(szPath.Text(), &acRecord))
	{
		psUnit = NewMalloc<SCPPStoredUnit>();
		psUnit->Init();
		if (!ReadRecord(&acRecord, psUnit) || (psUnit->ulliKey != ulliKey) || !psUnit->szName.Equals(szUnit))
		{
			psUnit->Kill();
			free(psUnit);
			psUnit = NULL;
		}
	}
	acRecord.Kill();
	szPath.Kill();
	return psUnit;
}


//////////////////////////////////////////////////////////////////////////
//
// Into psUnit, initialised.  False if another compiler wrote it, since this
// build found the folder to be this one's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::ReadRecord(CArrayUint8* pacRecord, SCPPStoredUnit* psUnit)
{
	CFileBasic	cMemory;
	uint64		ulliMadeWith;
	bool		bResult;

	cMemory.Init(MemoryFile(pacRecord->GetData(), pacRecord->NumElements()));
	bResult = cMemory.Open(EFM_Read) && cMemory.ReadInt64(&ulliMadeWith) && (ulliMadeWith == MadeWithHash()) && psUnit->Read(&cMemory);
	cMemory.Close();
	cMemory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit's object (Read) into pcObject, which is empty.  False if its file
// isn't the one the record was written with.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::ReadObject(SCPPStoredUnit* psUnit, CAsmObject* pcObject)
{
	return mcFiles.ReadObject(psUnit->szName.Text(), psUnit->ulliObject, pcObject, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Copies psUnit's listing (Read) to the file szListing, if it has one.  False
// if it couldn't, or its file isn't the one the record was written with.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::ReadListing(SCPPStoredUnit* psUnit, const char* szListing)
{
	CChars	szPath;
	void*	pvBytes;
	size	uiLength;
	bool	bResult;

	if (psUnit->ulliListing == 0)
	{
		return true;
	}
	szPath.Init();
	mcFiles.GetPath(psUnit->szName.Text(), CPP_LIBRARY_UNITS_LISTING, &szPath);
	pvBytes = CCPPUnitFiles::ReadHashed(szPath.Text(), psUnit->ulliListing, &uiLength);
	szPath.Kill();
	bResult = pvBytes && CCPPBuild::MakeListingDirectory(szListing) && CCPPUnitFiles::Write(szListing, pvBytes, uiLength);
	SafeFree(pvBytes);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes psUnit, a copy of its object, the file szObject, and one of its
// listing, szListing, if it is there (NULL for no listings).  The record is
// last, with the others' hashes.  False if it couldn't: the unit isn't used
// then.  Several threads may, but each its own unit.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::Write(SCPPStoredUnit* psUnit, const char* szObject, const char* szListing)
{
	return mbReadable && WriteObject(psUnit, szObject) && WriteListing(psUnit, szListing) && WriteRecord(psUnit);
}


//////////////////////////////////////////////////////////////////////////
//
// False if szObject isn't the file psUnit's object was written to.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::WriteObject(SCPPStoredUnit* psUnit, const char* szObject)
{
	CChars	szPath;
	void*	pvBytes;
	size	uiLength;
	bool	bResult;

	pvBytes = CCPPUnitFiles::ReadHashed(szObject, psUnit->ulliObject, &uiLength);
	if (!pvBytes)
	{
		return false;
	}
	szPath.Init();
	mcFiles.GetPath(psUnit->szName.Text(), CPP_UNIT_FILES_OBJECT, &szPath);
	bResult = CCPPUnitFiles::Write(szPath.Text(), pvBytes, uiLength);
	szPath.Kill();
	free(pvBytes);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::WriteListing(SCPPStoredUnit* psUnit, const char* szListing)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	void*		pvBytes;
	size		uiLength;
	bool		bResult;

	psUnit->ulliListing = 0;
	if (!szListing || !cFileUtil.Exists(szListing))
	{
		return true;
	}
	pvBytes = cFileUtil.ReadAll(szListing, &uiLength);
	if (!pvBytes)
	{
		return false;
	}
	psUnit->ulliListing = FNVHash64(pvBytes, uiLength);
	szPath.Init();
	mcFiles.GetPath(psUnit->szName.Text(), CPP_LIBRARY_UNITS_LISTING, &szPath);
	bResult = CCPPUnitFiles::Write(szPath.Text(), pvBytes, uiLength);
	szPath.Kill();
	free(pvBytes);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPLibraryUnits::WriteRecord(SCPPStoredUnit* psUnit)
{
	CCPPCheckedFile	cFile;
	CChars			szPath;
	bool			bResult;

	szPath.Init();
	mcFiles.GetPath(psUnit->szName.Text(), CPP_LIBRARY_UNITS_RECORD, &szPath);
	cFile.Init();
	bResult = cFile.GetWriter()->WriteInt64(MadeWithHash()) && psUnit->Write(cFile.GetWriter()) && cFile.Write(szPath.Text());
	cFile.Kill();
	szPath.Kill();
	return bResult;
}

