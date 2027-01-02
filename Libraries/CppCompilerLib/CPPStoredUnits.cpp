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


//Changed when what the file has, or what it means, changes.
#define CPP_STORED_UNITS_MAGIC		"CPPStoredUnits 1"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredUnit::Init(void)
{
	szName.Init();
	ulliKey = 0;
	ulliBefore = 0;
	szFunctions.Init();
	szWarnings.Init();
	aszMissing.Init();
	aszTested.Init();
	aszLayouts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCPPStoredUnit::Kill(void)
{
	aszLayouts.Kill();
	aszTested.Kill();
	aszMissing.Kill();
	szWarnings.Kill();
	szFunctions.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SCPPStoredUnit::Write(CFileWriter* pcFile)
{
	return szName.WriteString(pcFile) && pcFile->WriteInt64(ulliKey) && pcFile->WriteInt64(ulliBefore) && szFunctions.WriteString(pcFile) && szWarnings.WriteString(pcFile) &&
		aszMissing.Write(pcFile) && aszTested.Write(pcFile) && aszLayouts.Write(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Into this, initialised.
//
//////////////////////////////////////////////////////////////////////////
bool SCPPStoredUnit::Read(CFileReader* pcFile)
{
	//A text is read into one that isn't initialised, an array into one that is.
	szWarnings.Kill();
	szFunctions.Kill();
	szName.Kill();
	return szName.ReadString(pcFile) && pcFile->ReadInt64(&ulliKey) && pcFile->ReadInt64(&ulliBefore) && szFunctions.ReadString(pcFile) && szWarnings.ReadString(pcFile) &&
		aszMissing.Read(pcFile) && aszTested.Read(pcFile) && aszLayouts.Read(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::Init(void)
{
	mapsUnits.Init();
	mmNames.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::Kill(void)
{
	size			ui;
	SCPPStoredUnit*	psUnit;

	for (ui = 0; ui < mapsUnits.NumElements(); ui++)
	{
		psUnit = mapsUnits.GetPtr(ui);
		psUnit->Kill();
		free(psUnit);
	}
	mmNames.Kill();
	mapsUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPStoredUnits::ReInit(void)
{
	Kill();
	Init();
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
// The unit added with the name szName, NULL if none was.
//
//////////////////////////////////////////////////////////////////////////
SCPPStoredUnit* CCPPStoredUnits::Get(const char* szName)
{
	size*	puiIndex;

	puiIndex = mmNames.Get(szName);
	return puiIndex ? mapsUnits.GetPtr(*puiIndex) : NULL;
}


size CCPPStoredUnits::NumUnits(void) const { return mapsUnits.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The units Write wrote to szFile.  None, and false, if it isn't there, isn't
// whole or was made with something else than szMadeWith.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::Read(const char* szFile, const char* szMadeWith)
{
	CFileBasic		cFile;
	CFileBasic		cMemory;
	CArrayLargeChar	acBytes;
	uint64			ulliHash;
	lsize			uiLength;
	bool			bResult;
	CFileUtil		cFileUtil;

	ReInit();
	if (!cFileUtil.Exists(szFile))
	{
		return false;
	}
	cFile.Init(DiskFile(szFile));
	if (!cFile.Open(EFM_Read))
	{
		cFile.Kill();
		return false;
	}
	acBytes.Init();
	uiLength = (lsize)cFile.Size();
	bResult = (uiLength > sizeof(uint64)) && cFile.ReadInt64(&ulliHash);
	if (bResult)
	{
		uiLength -= sizeof(uint64);
		acBytes.Resize(uiLength);
		bResult = (acBytes.NumElements() == uiLength) && cFile.ReadData(acBytes.GetData(), uiLength);
		bResult = bResult && (FNVHash64(acBytes.GetData(), uiLength) == ulliHash);
	}
	cFile.Close();
	cFile.Kill();

	if (bResult)
	{
		cMemory.Init(MemoryFile(acBytes.GetData(), uiLength));
		bResult = cMemory.Open(EFM_Read) && ReadUnits(&cMemory, szMadeWith);
		cMemory.Close();
		cMemory.Kill();
	}
	acBytes.Kill();
	if (!bResult)
	{
		ReInit();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::ReadUnits(CFileReader* pcFile, const char* szMadeWith)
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
	bResult = szText.ReadString(pcFile) && szText.Equals(szMadeWith);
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
// Writes the units to szFile, in place of what it had: a hash of the rest,
// what it is, what it was made with, and each unit.
// False, with no file left, if it couldn't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::Write(const char* szFile, const char* szMadeWith)
{
	CFileBasic		cFile;
	CMemoryFile*	pcMemoryFile;
	CFileBasic		cMemory;
	CFileUtil		cFileUtil;
	uint64			ulliHash;
	lsize			uiLength;
	bool			bResult;

	pcMemoryFile = MemoryFile();
	cMemory.Init(pcMemoryFile);
	bResult = cMemory.Open(EFM_Write_Replace) && WriteUnits(&cMemory, szMadeWith);
	if (bResult)
	{
		uiLength = pcMemoryFile->GetBufferSize();
		ulliHash = FNVHash64(pcMemoryFile->GetBufferPointer(), uiLength);
		cFile.Init(DiskFile(szFile));
		bResult = cFile.Open(EFM_Write_Replace);
		if (bResult)
		{
			bResult = cFile.WriteInt64(ulliHash) && cFile.WriteData(pcMemoryFile->GetBufferPointer(), uiLength);
			bResult &= cFile.Close();
		}
		cFile.Kill();
		if (!bResult)
		{
			cFileUtil.Delete(szFile);
		}
	}
	cMemory.Close();
	cMemory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPStoredUnits::WriteUnits(CFileWriter* pcFile, const char* szMadeWith)
{
	CChars	szText;
	bool	bResult;
	size	ui;

	szText.Init(CPP_STORED_UNITS_MAGIC);
	bResult = szText.WriteString(pcFile);
	szText.Set(szMadeWith);
	bResult = bResult && szText.WriteString(pcFile) && pcFile->WriteInt32((uint32)mapsUnits.NumElements());
	szText.Kill();
	for (ui = 0; bResult && (ui < mapsUnits.NumElements()); ui++)
	{
		bResult = mapsUnits.GetPtr(ui)->Write(pcFile);
	}
	return bResult;
}
