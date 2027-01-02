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
#include "BaseLib/FileBasic.h"
#include "BaseLib/DiskFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FNVHash.h"
#include "BaseLib/PointerFunctions.h"
#include "CPPUnitFiles.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitFiles::Init(void)
{
	mszDirectory.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitFiles::Kill(void)
{
	mszDirectory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitFiles::SetDirectory(const char* szDirectory)
{
	mszDirectory.Set(szDirectory);
}


const char* CCPPUnitFiles::GetDirectory(void) const { return mszDirectory.Text(); }
bool CCPPUnitFiles::HasDirectory(void) const { return !mszDirectory.Empty(); }


//////////////////////////////////////////////////////////////////////////
//
// Before its files are written.  False if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitFiles::MakeDirectory(void)
{
	CFileUtil	cFileUtil;

	return cFileUtil.TouchDir(mszDirectory.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// The unit szUnit's file with the extension szExtension: named after its
// source, for a person, and a hash of its whole name, as two units' sources
// can have one name.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitFiles::GetPath(const char* szUnit, const char* szExtension, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFile;

	szFile.Init(FindPathFileName(szUnit));
	cFileUtil.RemoveExtension(&szFile);
	szFile.Append('-')->AppendHex(FNVHash64(szUnit, strlen(szUnit)), 16)->Append('.')->Append(szExtension);
	pszDest->Append(mszDirectory);
	cFileUtil.AppendToPath(pszDest, szFile.Text());
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// szUnit's object, from its file into pcObject, which is empty.  With bUse it
// stays in the file (CAsmObject::UseFile), which must then be left as it is
// until the program is linked.  False if the file isn't there or hasn't the
// hash ulliHash.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitFiles::ReadObject(const char* szUnit, uint64 ulliHash, CAsmObject* pcObject, bool bUse)
{
	CChars	szPath;
	void*	pvBytes;
	size	uiLength;
	bool	bResult;

	szPath.Init();
	GetPath(szUnit, CPP_UNIT_FILES_OBJECT, &szPath);
	pvBytes = ReadHashed(szPath.Text(), ulliHash, &uiLength);
	bResult = pvBytes && (bUse ? pcObject->UseFile(szPath.Text()) : pcObject->ReadBytes(pvBytes, uiLength));
	SafeFree(pvBytes);
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes szUnit's object, its bytes pacBytes (CAsmObject::WriteBytes), in
// place of the one there, and gives their hash.  Several threads may, but
// each its own unit's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitFiles::WriteObject(const char* szUnit, CArrayUint8* pacBytes, uint64* pulliHash)
{
	CChars	szPath;
	bool	bResult;

	szPath.Init();
	GetPath(szUnit, CPP_UNIT_FILES_OBJECT, &szPath);
	bResult = Write(szPath.Text(), pacBytes->GetData(), pacBytes->NumElements());
	szPath.Kill();
	*pulliHash = FNVHash64(pacBytes->GetData(), pacBytes->NumElements());
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitFiles::DeleteOthers(CHashSetString<>* pcKept)
{
	DeleteOthers(mszDirectory.Text(), pcKept);
}


//////////////////////////////////////////////////////////////////////////
//
// The file's bytes, for the caller to free.  NULL if it isn't there or its
// bytes haven't the hash ulliHash.
//
//////////////////////////////////////////////////////////////////////////
void* CCPPUnitFiles::ReadHashed(const char* szPath, uint64 ulliHash, size* puiLength)
{
	CFileUtil	cFileUtil;
	void*		pvBytes;

	pvBytes = cFileUtil.Exists(szPath) ? cFileUtil.ReadAll(szPath, puiLength) : NULL;
	if (pvBytes && (FNVHash64(pvBytes, *puiLength) != ulliHash))
	{
		free(pvBytes);
		pvBytes = NULL;
	}
	return pvBytes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitFiles::Write(const char* szPath, void* pvBytes, size uiLength)
{
	CFileBasic	cFile;
	bool		bResult;

	cFile.Init(DiskFile(szPath));
	bResult = cFile.Open(EFM_Write_Replace);
	if (bResult)
	{
		bResult = cFile.WriteData(pvBytes, uiLength);
		bResult &= cFile.Close();
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What CCPPCheckedFile::Write wrote, into pacDest.  False if the file isn't there or
// isn't whole.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPUnitFiles::ReadChecked(const char* szPath, CArrayUint8* pacDest)
{
	CFileUtil	cFileUtil;
	CFileBasic	cFile;
	uint64		ulliHash;
	filePos		iLength;
	bool		bResult;

	if (!cFileUtil.Exists(szPath))
	{
		return false;
	}
	cFile.Init(DiskFile(szPath));
	bResult = cFile.Open(EFM_Read);
	if (bResult)
	{
		iLength = cFile.Size() - (filePos)sizeof(uint64);
		bResult = (iLength > 0) && cFile.ReadData(&ulliHash, sizeof(uint64));
		if (bResult)
		{
			pacDest->SetUsedElements((size)iLength);
			bResult = cFile.ReadData(pacDest->GetData(), (size)iLength) && (FNVHash64(pacDest->GetData(), (size)iLength) == ulliHash);
		}
		cFile.Close();
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the files in szDirectory, not those in folders in it, whose names
// aren't in pcKept.
//
//////////////////////////////////////////////////////////////////////////
void CCPPUnitFiles::DeleteOthers(const char* szDirectory, CHashSetString<>* pcKept)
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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheckedFile::Init(void)
{
	mpcContents = MemoryFile();
	mcMemory.Init(mpcContents);
	mbOpen = mcMemory.Open(EFM_Write_Replace);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheckedFile::Kill(void)
{
	mcMemory.Close();
	mcMemory.Kill();
}


CFileWriter* CCPPCheckedFile::GetWriter(void) { return &mcMemory; }


//////////////////////////////////////////////////////////////////////////
//
// Writes what was written to GetWriter to the file szPath, in place of the
// one there.  False, with no file left, if it couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheckedFile::Write(const char* szPath)
{
	CFileBasic	cFile;
	CFileUtil	cFileUtil;
	uint64		ulliHash;
	lsize		uiLength;
	bool		bResult;

	if (!mbOpen)
	{
		return false;
	}
	uiLength = mpcContents->GetBufferSize();
	ulliHash = FNVHash64(mpcContents->GetBufferPointer(), uiLength);
	cFile.Init(DiskFile(szPath));
	bResult = cFile.Open(EFM_Write_Replace);
	if (bResult)
	{
		bResult = cFile.WriteData(&ulliHash, sizeof(uint64)) && cFile.WriteData(mpcContents->GetBufferPointer(), uiLength);
		bResult &= cFile.Close();
		if (!bResult)
		{
			cFileUtil.Delete(szPath);
		}
	}
	cFile.Kill();
	return bResult;
}
