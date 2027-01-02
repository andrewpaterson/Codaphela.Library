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
#include "BaseLib/DiskFile.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FNVHash.h"
#include "CPPStoredUnits.h"


//Changed when what the index has, or what it means, changes.
#define CPP_STORED_UNITS_MAGIC		"CPPStoredUnits 2"
#define CPP_STORED_UNITS_INDEX		"Units"
#define CPP_STORED_UNITS_OBJECT		"o65"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredCompile::Init(void)
{
	sTurn.Init();
	aszMissing.Init();
	aszTested.Init();
	aszLayouts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredCompile::Kill(void)
{
	aszLayouts.Kill();
	aszTested.Kill();
	aszMissing.Kill();
	sTurn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredCompile::ReInit(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SCPPStoredCompile::Write(CFileWriter* pcFile)
{
	return sTurn.Write(pcFile) && aszMissing.Write(pcFile) && aszTested.Write(pcFile) && aszLayouts.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Into this, initialised.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPStoredCompile::Read(CFileReader* pcFile)
{
	return sTurn.Read(pcFile) && aszMissing.Read(pcFile) && aszTested.Read(pcFile) && aszLayouts.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredUnit::Init(void)
{
	int	i;

	szName.Init();
	ulliKey = 0;
	szWarnings.Init();
	for (i = 0; i < CPP_NUM_COMPILES; i++)
	{
		apsCompiles[i] = NULL;
	}
	ulliObject = 0;
	sListing.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredUnit::Kill(void)
{
	int	i;

	for (i = 0; i < CPP_NUM_COMPILES; i++)
	{
		if (apsCompiles[i])
		{
			apsCompiles[i]->Kill();
			free(apsCompiles[i]);
			apsCompiles[i] = NULL;
		}
	}
	szWarnings.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where what the unit's compile iCompile (CPP_COMPILE_) gives goes: empty.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredCompile* SCPPStoredUnit::PutCompile(int iCompile)
{
	if (apsCompiles[iCompile])
	{
		apsCompiles[iCompile]->ReInit();
	}
	else
	{
		apsCompiles[iCompile] = NewMalloc<SCPPStoredCompile>();
		apsCompiles[iCompile]->Init();
	}
	return apsCompiles[iCompile];
}


//////////////////////////////////////////////////////////////////////////
//
// psFrom's compile iCompile, which it has, is this one's instead.
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredUnit::TakeCompile(SCPPStoredUnit* psFrom, int iCompile)
{
	apsCompiles[iCompile] = psFrom->apsCompiles[iCompile];
	psFrom->apsCompiles[iCompile] = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SCPPStoredUnit::Write(CFileWriter* pcFile)
{
	int		i;
	bool	bResult;

	bResult = szName.WriteString(pcFile) && pcFile->WriteInt64(ulliKey) && szWarnings.WriteString(pcFile) && pcFile->WriteInt64(ulliObject) &&
		pcFile->WriteInt64(sListing.iSize) && pcFile->WriteInt64(sListing.iWritten);
	for (i = 0; bResult && (i < CPP_NUM_COMPILES); i++)
	{
		bResult = pcFile->WriteBool(apsCompiles[i] != NULL) && (!apsCompiles[i] || apsCompiles[i]->Write(pcFile));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Into this, initialised.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPStoredUnit::Read(CFileReader* pcFile)
{
	int		i;
	bool	bResult;
	bool	bCompile;

	//A text is read into one that isn't initialised.
	szWarnings.Kill();
	szName.Kill();
	bResult = szName.ReadString(pcFile) && pcFile->ReadInt64(&ulliKey) && szWarnings.ReadString(pcFile) && pcFile->ReadInt64(&ulliObject) &&
		pcFile->ReadInt64(&sListing.iSize) && pcFile->ReadInt64(&sListing.iWritten);
	for (i = 0; bResult && (i < CPP_NUM_COMPILES); i++)
	{
		bResult = pcFile->ReadBool(&bCompile) && (!bCompile || PutCompile(i)->Read(pcFile));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::Init(void)
{
	mszDirectory.Init();
	mszMadeWith.Init();
	mapsUnits.Init();
	mmNames.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::Kill(void)
{
	KillUnits();
	mszMadeWith.Kill();
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each unit there is, and where they are.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::KillUnits(void)
{
	size			ui;
	SCPPStoredUnit*	psUnit;

	for (ui = 0; ui < mapsUnits.NumElements(); ui++)
	{
		psUnit = mapsUnits.GetPtr(ui);
		if (psUnit)
		{
			psUnit->Kill();
			free(psUnit);
		}
	}
	mmNames.Kill();
	mapsUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::SetDirectory(const char* szDirectory, const char* szMadeWith)
{
	mszDirectory.Set(szDirectory);
	mszMadeWith.Set(szMadeWith);
}


bool CCPPStoredUnits::HasDirectory(void) { return !mszDirectory.Empty(); }


//////////////////////////////////////////////////////////////////////////
//
// Before its files are written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::MakeDirectory(void)
{
	CFileUtil	cFileUtil;

	cFileUtil.TouchDir(mszDirectory.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// Frees the units, but leaves their files: then those of a new build are
// added.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::RemoveAll(void)
{
	KillUnits();
	mapsUnits.Init();
	mmNames.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds psUnit (allocated with NewMalloc), which this then owns, by its name.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::Add(SCPPStoredUnit* psUnit)
{
	size	uiIndex;

	uiIndex = mapsUnits.NumElements();
	mapsUnits.Add(psUnit);
	mmNames.Put(psUnit->szName.Text(), &uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::Has(const char* szName)
{
	return mmNames.HasKey(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The unit with the name szName, which is the caller's from then on (the
// object's file stays); NULL if there is none.  Several threads may take
// units, but each its own.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredUnit* CCPPStoredUnits::Take(const char* szName)
{
	size*			puiIndex;
	SCPPStoredUnit*	psUnit;

	puiIndex = mmNames.Get(szName);
	if (!puiIndex)
	{
		return NULL;
	}
	psUnit = mapsUnits.GetPtr(*puiIndex);
	mapsUnits.SetPtr(*puiIndex, NULL);
	return psUnit;
}


size CCPPStoredUnits::NumUnits(void) const { return mapsUnits.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::IndexPath(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Append(mszDirectory);
	cFileUtil.AppendToPath(pszDest, CPP_STORED_UNITS_INDEX);
}


//////////////////////////////////////////////////////////////////////////
//
// The file of psUnit's object: named after its source, for a person, and a
// hash of its whole name, as two units' sources can have one name.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::ObjectPath(SCPPStoredUnit* psUnit, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFile;

	szFile.Init(psUnit->szName);
	cFileUtil.RemovePath(&szFile);
	cFileUtil.RemoveExtension(&szFile);
	szFile.Append('-')->AppendHex(FNVHash64(psUnit->szName.Text(), psUnit->szName.Length()), 16)->Append('.')->Append(CPP_STORED_UNITS_OBJECT);
	pszDest->Append(mszDirectory);
	cFileUtil.AppendToPath(pszDest, szFile.Text());
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// psUnit's object, from its file into pcObject, which is empty.  False if
// the file isn't the one the index was written with.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::ReadObject(SCPPStoredUnit* psUnit, CAsmObject* pcObject)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	void*		pvBytes;
	size		uiLength;
	bool		bResult;

	szPath.Init();
	ObjectPath(psUnit, &szPath);
	pvBytes = cFileUtil.ReadAll(szPath.Text(), &uiLength);
	szPath.Kill();
	bResult = pvBytes && (FNVHash64(pvBytes, uiLength) == psUnit->ulliObject) && pcObject->ReadBytes(pvBytes, uiLength);
	SafeFree(pvBytes);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes pcObject to the file of psUnit's object, in place of the one there,
// and keeps its hash with the unit.  Several threads may, but each its own
// unit's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::WriteObject(SCPPStoredUnit* psUnit, CAsmObject* pcObject)
{
	CArrayUint8	acBytes;
	CChars		szPath;
	CFileBasic	cFile;
	bool		bResult;

	acBytes.Init();
	bResult = pcObject->WriteBytes(&acBytes);
	if (bResult)
	{
		szPath.Init();
		ObjectPath(psUnit, &szPath);
		cFile.Init(DiskFile(szPath.Text()));
		bResult = cFile.Open(EFM_Write_Replace);
		if (bResult)
		{
			bResult = cFile.WriteData(acBytes.GetData(), acBytes.NumElements());
			bResult &= cFile.Close();
		}
		cFile.Kill();
		szPath.Kill();
		psUnit->ulliObject = FNVHash64(acBytes.GetData(), acBytes.NumElements());
	}
	acBytes.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The units Write wrote to the folder's index.  None, and false, if it isn't
// there, isn't whole or was made with something else.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::Read(void)
{
	CFileUtil	cFileUtil;
	CFileBasic	cMemory;
	CChars		szPath;
	uint8*		puiBytes;
	uint64		ulliHash;
	size		uiLength;
	bool		bResult;

	szPath.Init();
	IndexPath(&szPath);
	puiBytes = cFileUtil.Exists(szPath.Text()) ? (uint8*)cFileUtil.ReadAll(szPath.Text(), &uiLength) : NULL;
	szPath.Kill();
	if (!puiBytes)
	{
		return false;
	}
	bResult = uiLength > sizeof(uint64);
	if (bResult)
	{
		memcpy(&ulliHash, puiBytes, sizeof(uint64));
		uiLength -= sizeof(uint64);
		bResult = FNVHash64(puiBytes + sizeof(uint64), uiLength) == ulliHash;
	}
	if (bResult)
	{
		cMemory.Init(MemoryFile(puiBytes + sizeof(uint64), uiLength));
		bResult = cMemory.Open(EFM_Read) && ReadUnits(&cMemory);
		cMemory.Close();
		cMemory.Kill();
	}
	free(puiBytes);
	if (!bResult)
	{
		RemoveAll();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::ReadUnits(CFileReader* pcFile)
{
	CChars			szText;
	SCPPStoredUnit*	psUnit;
	uint32			uiUnits;
	uint32			ui;
	bool			bResult;

	bResult = szText.ReadString(pcFile) && szText.Equals(CPP_STORED_UNITS_MAGIC);
	szText.Kill();
	if (!bResult)
	{
		return false;
	}
	bResult = szText.ReadString(pcFile) && szText.Equals(mszMadeWith);
	szText.Kill();
	bResult = bResult && pcFile->ReadInt32(&uiUnits);
	for (ui = 0; bResult && (ui < uiUnits); ui++)
	{
		psUnit = NewMalloc<SCPPStoredUnit>();
		psUnit->Init();
		bResult = psUnit->Read(pcFile);
		if (bResult)
		{
			Add(psUnit);
		}
		else
		{
			psUnit->Kill();
			free(psUnit);
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the index, once every unit's object is written, in place of the one
// there: a hash of the rest, what it is, what it was made with, and each
// unit.  Objects of units there are no more are deleted.  False, with no
// index left, if it couldn't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::Write(void)
{
	CFileBasic		cFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cMemory;
	CFileUtil		cFileUtil;
	CChars			szPath;
	uint64			ulliHash;
	lsize			uiLength;
	bool			bResult;

	pcMemoryFile = MemoryFile();
	cMemory.Init(pcMemoryFile);
	bResult = cMemory.Open(EFM_Write_Replace) && WriteUnits(&cMemory);
	if (bResult)
	{
		uiLength = pcMemoryFile->GetBufferSize();
		ulliHash = FNVHash64(pcMemoryFile->GetBufferPointer(), uiLength);
		szPath.Init();
		IndexPath(&szPath);
		cFile.Init(DiskFile(szPath.Text()));
		bResult = cFile.Open(EFM_Write_Replace);
		if (bResult)
		{
			bResult = cFile.WriteData(&ulliHash, sizeof(uint64)) && cFile.WriteData(pcMemoryFile->GetBufferPointer(), uiLength);
			bResult &= cFile.Close();
		}
		cFile.Kill();
		if (!bResult)
		{
			cFileUtil.Delete(szPath.Text());
		}
		szPath.Kill();
	}
	cMemory.Close();
	cMemory.Kill();
	DeleteOtherObjects();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::WriteUnits(CFileWriter* pcFile)
{
	CChars	szText;
	bool	bResult;
	size	ui;

	szText.Init(CPP_STORED_UNITS_MAGIC);
	bResult = szText.WriteString(pcFile) && mszMadeWith.WriteString(pcFile) && pcFile->WriteInt32((uint32)mapsUnits.NumElements());
	szText.Kill();
	for (ui = 0; bResult && (ui < mapsUnits.NumElements()); ui++)
	{
		bResult = mapsUnits.GetPtr(ui)->Write(pcFile);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the folder's objects that are no unit's here.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::DeleteOtherObjects(void)
{
	CFileUtil			cFileUtil;
	CHashSetString<>	cKept;
	CChars				szPath;
	size				ui;

	cKept.Init();
	cKept.FindOrAddIndex(CPP_STORED_UNITS_INDEX);
	for (ui = 0; ui < mapsUnits.NumElements(); ui++)
	{
		szPath.Init();
		ObjectPath(mapsUnits.GetPtr(ui), &szPath);
		cFileUtil.RemovePath(&szPath);
		cKept.FindOrAddIndex(szPath.Text());
		szPath.Kill();
	}
	DeleteOtherFiles(mszDirectory.Text(), &cKept);
	cKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the files in szDirectory, not those in folders in it, whose names
// aren't in pcKept.
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::DeleteOtherFiles(const char* szDirectory, CHashSetString<>* pcKept)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	size		ui;

	aszFiles.Init();
	cFileUtil.FindAllFiles(szDirectory, &aszFiles);
	for (ui = 0; ui < aszFiles.NumElements(); ui++)
	{
		if (!pcKept->HasKey(FindPathFileName(aszFiles.GetText(ui))))
		{
			cFileUtil.Delete(aszFiles.GetText(ui));
		}
	}
	aszFiles.Kill();
}
