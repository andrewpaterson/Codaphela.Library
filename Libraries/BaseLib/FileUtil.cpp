/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include "Logger.h"
#include "FileUtil.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "Define.h"
#include "StringHelper.h"
#include "FileBasic.h"
#include "FileCopier.h"
#include "ArrayChars.h"
#include "DiskFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::MakeDirs(bool bRemoveFirst, const char* szPathName, ...)
{
	va_list		vaMarker;
	char*		pc;

	pc = (char*)szPathName;

	va_start(vaMarker, szPathName);
	while (pc != NULL)
	{
		if (bRemoveFirst)
		{
			RemoveDir(pc);
		}
		if (!TouchDir(pc, false) && !IsDirectory(pc))
		{
			va_end(vaMarker);
			return false;
		}

		pc = va_arg(vaMarker, char*);
	}
	va_end(vaMarker);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RemoveDirs(const char* szPathName, ...)
{
	va_list		vaMarker;
	char*		pc;
	bool		bResult;

	pc = (char*)szPathName;

	bResult = true;
	va_start(vaMarker, szPathName);
	while (pc != NULL)
	{
		bResult &= RemoveDir(pc);

		pc = va_arg(vaMarker, char*);
	}
	va_end(vaMarker);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a path, taken from a folder, names that folder or something below it.
// Either separator separates here, whatever the platform's: the path may be a
// stranger's.  Links on the disk aren't followed.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsPathBelow(const char* szPathName)
{
	const char*		pcStart;
	const char*		pcEnd;
	size			uiDepth;

	if (IsPathSeparator(szPathName[0]) || ((szPathName[0] != '\0') && (szPathName[1] == ':')))
	{
		return false;
	}

	uiDepth = 0;
	pcStart = szPathName;
	for (;;)
	{
		pcEnd = pcStart;
		while ((*pcEnd != '\0') && !IsPathSeparator(*pcEnd))
		{
			pcEnd++;
		}

		if ((pcEnd - pcStart == 2) && (pcStart[0] == '.') && (pcStart[1] == '.'))
		{
			if (uiDepth == 0)
			{
				return false;
			}
			uiDepth--;
		}
		else if ((pcEnd != pcStart) && !((pcEnd - pcStart == 1) && (pcStart[0] == '.')))
		{
			uiDepth++;
		}

		if (*pcEnd == '\0')
		{
			return true;
		}
		pcStart = pcEnd + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::FullPath(CChars* pszPathName)
{
	CChars	szTemp;
	size	uiLength;
	bool	bResult;

	if (pszPathName->Empty())
	{
		return CurrentDirectory(pszPathName) && CollapsePath(pszPathName);
	}
	if (IsAbsolutePath(pszPathName->Text()))
	{
		return CollapsePath(pszPathName);
	}

	szTemp.Init();
	bResult = CurrentDirectory(&szTemp);
	if (bResult)
	{
		//A part that there is no memory for would leave the path of another folder.
		uiLength = szTemp.Length() + 1 + pszPathName->Length();
		szTemp.Append(FILE_SEPARATOR);
		szTemp.Append(pszPathName);
		bResult = (szTemp.Length() == uiLength);
		if (bResult)
		{
			pszPathName->Set(szTemp);
			bResult = (pszPathName->Length() == uiLength);
		}
	}
	szTemp.Kill();
	if (!bResult)
	{
		return false;
	}
	FixSeparators(pszPathName);
	return CollapsePath(pszPathName);
}



////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsRootDirectory(const char* szPathName)
{
	CChars	sz;
	bool	bRoot;

	bRoot = InitPath(&sz, szPathName) && FullPath(&sz) && IsRootPath(&sz);
	sz.Kill();
	return bRoot;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a full path (FullPath) is a root's: its one separator ends it.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsRootPath(CChars* pszPathName)
{
	return pszPathName->EndsWith(FILE_SEPARATOR[0]) && (pszPathName->Occurrences(FILE_SEPARATOR[0]) == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// pszDest made a copy of szPathName.  False if there is no memory for it:
// it is then empty, which mustn't be taken for a path.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::InitPath(CChars* pszDest, const char* szPathName)
{
	pszDest->Init(szPathName);
	return !pszDest->Empty() || StrEmpty(szPathName);
}


//////////////////////////////////////////////////////////////////////////
//
// pszDest made the path of szName in the folder szDirectory.  False if
// there is no memory for the whole of it: it is then another path.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::InitPathIn(CChars* pszDest, const char* szDirectory, const char* szName)
{
	return InitPath(pszDest, szDirectory) && AppendToPath(pszDest, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// A copy of pszPathName added to paszPaths.  False, and nothing added, if
// there is no memory for it.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::AddPath(CArrayChars* paszPaths, CChars* pszPathName)
{
	CChars*	pszAdded;

	pszAdded = paszPaths->Add(pszPathName);
	if (pszAdded == NULL)
	{
		return false;
	}
	if (pszAdded->Length() != pszPathName->Length())
	{
		paszPaths->Remove(paszPaths->NumElements() - 1);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pszDest made szFilename with szEnd after it.  False if there is no
// memory for the whole of it: it may then be the name of the file itself.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::InitFilenameWithEnd(CChars* pszDest, const char* szFilename, const char* szEnd)
{
	pszDest->Init(szFilename);
	pszDest->Append(szEnd);
	return pszDest->Length() == StrLen(szFilename) + StrLen(szEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// The whole of szFilename read into memory (malloc'd: free it), its size
// in puiSize.  NULL if it can't be read or is too big for a size; an
// empty file is a buffer of no bytes.
//
//////////////////////////////////////////////////////////////////////////
void* CFileUtil::ReadAll(const char* szFilename, size* puiSize)
{
	CDiskFile	cFile;
	filePos		iSize;
	void*		pvData;

	*puiSize = 0;
	cFile.Init(szFilename);
	if (!cFile.Open(EFM_Read))
	{
		cFile.Kill();
		return NULL;
	}
	iSize = cFile.Size();
	if ((iSize < 0) || ((uint64)iSize >= (uint64)MAX_SIZE))
	{
		cFile.Close();
		cFile.Kill();
		return NULL;
	}
	pvData = malloc((size)iSize + 1);
	if ((pvData != NULL) && (iSize > 0) && (cFile.Read(pvData, (lsize)iSize, 1) != 1))
	{
		free(pvData);
		pvData = NULL;
	}
	cFile.Close();
	cFile.Kill();
	if (pvData != NULL)
	{
		*puiSize = (size)iSize;
	}
	return pvData;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::CompareSize(const char* szFilename1, const char* szFilename2)
{
	return Compare(szFilename1, szFilename2, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::CopyDir(const char* szSource, const char* szDest)
{
	CChars	szFullSource;
	CChars	szFullDest;
	bool	bInside;
	bool	bPaths;

	if (!IsDirectory(szSource))
	{
		return gcLogger.Error2(__METHOD__, " Source [", szSource, "] is not a directory.", NULL);
	}

	//Copying a directory into itself would never finish.
	szFullSource.Init();
	szFullDest.Init();
	bPaths = InitPath(&szFullSource, szSource) && FullPath(&szFullSource) && InitPath(&szFullDest, szDest) && FullPath(&szFullDest);
#ifdef LINUX_GNU
	bInside = szFullDest.Equals(szFullSource.Text());
	bPaths = bPaths && (szFullSource.EndsWith(FILE_SEPARATOR) || (szFullSource.Append(FILE_SEPARATOR)->EndsWith(FILE_SEPARATOR)));  //A root folder's does.
	bInside |= szFullDest.StartsWith(szFullSource.Text());
#else // Names there are the same whatever their case.
	bInside = szFullDest.EqualsIgnoreCase(szFullSource.Text());
	bPaths = bPaths && (szFullSource.EndsWith(FILE_SEPARATOR) || (szFullSource.Append(FILE_SEPARATOR)->EndsWith(FILE_SEPARATOR)));  //A root folder's does.
	bInside |= szFullDest.StartsWithIgnoreCase(szFullSource.Text());
#endif // LINUX_GNU
	szFullSource.Kill();
	szFullDest.Kill();
	if (!bPaths)
	{
		return gcLogger.Error2(__METHOD__, " Could not make the full paths of [", szSource, "] and [", szDest, "].", NULL);
	}
	if (bInside)
	{
		return gcLogger.Error2(__METHOD__, " Destination [", szDest, "] is inside source [", szSource, "].", NULL);
	}

	TouchDir(szDest, false);
	if (!IsDirectory(szDest))
	{
		return gcLogger.Error2(__METHOD__, " Could not create destination directory [", szDest, "].", NULL);
	}
	return RecurseCopyDir(szSource, szDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::CopyDirEntry(const char* szSource, const char* szDest, bool bDirectory)
{
	if (bDirectory)
	{
		MakeDir(szDest);
		if (!IsDirectory(szDest))
		{
			return gcLogger.Error2(__METHOD__, " Could not create directory [", szDest, "].", NULL);
		}
		return RecurseCopyDir(szSource, szDest);
	}
	else
	{
		if (!Copy(szSource, szDest))
		{
			return gcLogger.Error2(__METHOD__, " Could not copy file [", szSource, "] to [", szDest, "].", NULL);
		}
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::SyncParentDirectory(const char* szFilename)
{
	CChars	szDirectory;
	bool	bResult;

	bResult = InitPath(&szDirectory, szFilename);
	if (bResult)
	{
		RemoveLastFromPath(&szDirectory);
		bResult = SyncDirectory(szDirectory.Empty() ? "." : szDirectory.Text());
	}
	szDirectory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Compare(const char* szFilename1, const char* szFilename2)
{
	return Compare(szFilename1, szFilename2, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Compare(const char* szFilename1, const char* szFilename2, bool bSizeOnly)
{
	CFileBasic	cPrimary;
	CFileBasic	cBackup;
	bool		bPrimary;
	bool		bBackup;
	filePos		iRemaining;
	lsize		iChunk;
	lsize		uiBlockSize;
	void*		pvPrimary;
	void*		pvBackup;
	bool		bResult;

	cPrimary.Init(DiskFile(szFilename1));
	bPrimary = cPrimary.Open(EFM_Read);
	cBackup.Init(DiskFile(szFilename2));
	bBackup = cBackup.Open(EFM_Read);

	//Two files that do not exist are the same.  One that exists and one that does not are different.
	if (!bPrimary || !bBackup)
	{
		bResult = (bPrimary == bBackup);
	}
	else
	{
		iRemaining = cPrimary.GetFileLength();
		bResult = (iRemaining == cBackup.GetFileLength());
		if (bResult && !bSizeOnly)
		{
			//Smaller blocks if there is no memory for these: the HCP65 may not have 2 MB free.
			uiBlockSize = (iRemaining > FILE_BLOCK_SIZE) ? FILE_BLOCK_SIZE : (lsize)iRemaining;
			for (;;)
			{
				pvPrimary = malloc32(uiBlockSize + 1);
				pvBackup = malloc32(uiBlockSize + 1);
				if ((pvPrimary && pvBackup) || (uiBlockSize < 1024))
				{
					break;
				}
				SafeFree(pvPrimary);
				SafeFree(pvBackup);
				uiBlockSize /= 2;
			}
			bResult = pvPrimary && pvBackup;
			while (bResult && (iRemaining > 0))
			{
				iChunk = (iRemaining > (filePos)uiBlockSize) ? uiBlockSize : (lsize)iRemaining;
				bResult = cPrimary.ReadData(pvPrimary, iChunk) && cBackup.ReadData(pvBackup, iChunk);
				bResult = bResult && (memcmp(pvPrimary, pvBackup, iChunk) == 0);
				iRemaining -= iChunk;
			}
			SafeFree(pvPrimary);
			SafeFree(pvBackup);
		}
	}

	if (bPrimary)
	{
		cPrimary.Close();
	}
	if (bBackup)
	{
		cBackup.Close();
	}
	cPrimary.Kill();
	cBackup.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Copy(const char* szSource, const char* szDest)
{
	CFileCopier	cCopier;
	bool		bReplaced;

	if (!Exists(szSource))
	{
		return false;
	}
	if (IsSameFile(szSource, szDest))
	{
		//Opening the destination would empty the source.
		return gcLogger.Error2(__METHOD__, " Cannot copy file [", szSource, "] onto itself.", NULL);
	}
	if (!cCopier.Copy(DiskFile(szSource), DiskFile(szDest), &bReplaced))
	{
		//Do not leave a partial copy behind, nor delete a file the copy never opened.
		if (bReplaced)
		{
			Delete(szDest);
		}
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A full path as one from a full directory, "../Flash/Audio.bin".  Left as
// it is when they have nothing in common, as on two drives.
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::RelativePath(CChars* pszPathName, const char* szDirectory)
{
	CArrayChars	aszPath;
	CArrayChars	aszDirectory;
	size		uiSame;
	size		i;
	bool		bSame;

	aszPath.Init();
	SplitPath(pszPathName->Text(), &aszPath);
	aszDirectory.Init();
	SplitPath(szDirectory, &aszDirectory);
	while ((aszDirectory.NumElements() > 1) && aszDirectory.Tail()->Empty())
	{
		aszDirectory.RemoveTail();		//After a separator at its end.
	}
	bSame = true;
	for (uiSame = 0; bSame && (uiSame < aszPath.NumElements()) && (uiSame < aszDirectory.NumElements()); )
	{
#ifdef _WIN32
		bSame = (StringInsensitiveCompare(aszPath.GetText(uiSame), aszDirectory.GetText(uiSame)) == 0);
#else
		bSame = (StringCompare(aszPath.GetText(uiSame), aszDirectory.GetText(uiSame)) == 0);
#endif
		if (bSame)
		{
			uiSame++;
		}
	}
	if (uiSame != 0)
	{
		pszPathName->Clear();
		for (i = uiSame; i < aszDirectory.NumElements(); i++)
		{
			AppendToPath(pszPathName, "..");
		}
		for (i = uiSame; i < aszPath.NumElements(); i++)
		{
			AppendToPath(pszPathName, aszPath.GetText(i));
		}
	}
	aszDirectory.Kill();
	aszPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::FixSeparators(CChars* pszPathName)
{
	//You really need to make this function less retarded.
	pszPathName->Replace(OTHER_OS_FILE_SEPARATOR[0],  FILE_SEPARATOR[0]);
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::SplitPath(const char* szPathName, CChars* pszDestFilename, CChars* pszDestDirectory)
{
	size	iIndex;
	CChars	szTemp;

	//Does not append a trailing separator.
	if (szPathName)
	{
		szTemp.Init(szPathName);
		FixSeparators(&szTemp);
		iIndex = FindLastSeparator(szTemp.Text());
		if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
		{
			//The separator is the root's name.
			pszDestDirectory->Append(szTemp.Text(), (iIndex == 0) ? 1 : iIndex);
			pszDestFilename->AppendSubString(szTemp.Text(), iIndex + 1, szTemp.Length());
		}
		else
		{
			pszDestFilename->Append(szTemp.Text());
		}
		szTemp.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::SplitPath(const char* szPathName, CArrayChars* paszComponents)
{
	CChars	sz;
	bool	bAbsolute;

	sz.Init(szPathName);

	FixSeparators(&sz);

	sz.Split(paszComponents, FILE_SEPARATOR[0]);

	bAbsolute = IsAbsolutePath(sz.Text());
	if (bAbsolute)
	{
		if (paszComponents->NumElements() > 0)
		{
			paszComponents->Get(0)->Append(FILE_SEPARATOR[0]);
			if (paszComponents->NumElements() > 1)
			{
				paszComponents->Get(0)->Append(paszComponents->Get(1));
				paszComponents->Remove(1);
			}
		}
	}

	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::GetFileName(CChars* pszDest, const char* szPathName)
{
	size	iIndex;
	size	iLength;

	if (StrEmpty(szPathName))
	{
		return;
	}

	iLength = StrLen(szPathName);
	iIndex = FindLastSeparator(szPathName);
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		pszDest->AppendSubString(&szPathName[iIndex + 1], &szPathName[iLength]);
	}
	else
	{
		pszDest->Append(szPathName);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The path with its "." and ".." taken out and its doubled separators
// made one.  A Windows network path (\\server\share\...) keeps the two
// separators it starts with: as one it would name a folder on the current
// drive.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::CollapsePath(CChars* pszPathName)
{
	char*	szText;
	size	uiLength;
	size	uiRead;
	size	uiEnd;
	size	uiWrite;
	size	uiStart;
	size	uiPart;
	bool	bNetwork;
	bool	bLeadingSeparator;
	bool	bRelative;
	bool	bUp;
	bool	bAfterUp;

	uiLength = pszPathName->Length();
	if (uiLength == 0)
	{
		return true;
	}

	szText = pszPathName->Text();
	bNetwork = (FILE_SEPARATOR[0] == '\\') && (szText[0] == '\\') && (szText[1] == '\\');
	uiRead = (GetDriveLetter(szText) != '\0') ? 2 : 0;
	if (uiRead == uiLength)
	{
		//Only a drive's letter: its root.
		pszPathName->Append(FILE_SEPARATOR);
		return pszPathName->Length() != uiLength;
	}

	//A path from the root has nothing above it to go up to.  In any other, a ".." with nothing before it to take away stays.
	bLeadingSeparator = (szText[uiRead] == FILE_SEPARATOR[0]);
	bRelative = !bLeadingSeparator && (uiRead == 0);

	//The parts are moved down over those taken out, so what is written is never past what is read.
	uiStart = uiRead + (bLeadingSeparator ? (bNetwork ? 2 : 1) : 0);
	uiWrite = uiStart;
	while (uiRead < uiLength)
	{
		uiEnd = uiRead;
		while ((uiEnd < uiLength) && (szText[uiEnd] != FILE_SEPARATOR[0]))
		{
			uiEnd++;
		}
		uiPart = uiEnd - uiRead;
		bUp = (uiPart == 2) && (szText[uiRead] == '.') && (szText[uiRead + 1] == '.');
		if ((uiPart == 0) || ((uiPart == 1) && (szText[uiRead] == '.')))
		{
		}
		else
		{
			bAfterUp = (uiWrite - uiStart >= 2) && (szText[uiWrite - 1] == '.') && (szText[uiWrite - 2] == '.') &&
				((uiWrite - uiStart == 2) || (szText[uiWrite - 3] == FILE_SEPARATOR[0]));
			if (bUp && (uiWrite != uiStart) && !bAfterUp)
			{
				//The part before it goes, and the separator before that.
				do
				{
					uiWrite--;
				}
				while ((uiWrite != uiStart) && (szText[uiWrite] != FILE_SEPARATOR[0]));
			}
			else if (!bUp || bRelative)
			{
				if (uiWrite != uiStart)
				{
					szText[uiWrite] = FILE_SEPARATOR[0];
					uiWrite++;
				}
				memmove(&szText[uiWrite], &szText[uiRead], uiPart);
				uiWrite += uiPart;
			}
		}
		uiRead = uiEnd + 1;
	}
	pszPathName->SetLength(uiWrite);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::RemoveLastSeparator(CChars* pszPathName)
{
	if (pszPathName->EndsWith(FILE_SEPARATOR))
	{
		pszPathName->RemoveFromEnd(1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::AppendToPath(CChars* pszPathName, const char* szItem)
{
	size	uiOldLength;
	size	uiLength;

	if (StrEmpty(szItem))
	{
		return true;
	}

	uiOldLength = pszPathName->Length();
	uiLength = uiOldLength + StrLen(szItem);
	if ((uiOldLength != 0) && (!pszPathName->EndsWith(FILE_SEPARATOR)))
	{
		pszPathName->Append(FILE_SEPARATOR);
		uiLength++;
	}
	pszPathName->Append(szItem);
	if (pszPathName->Length() != uiLength)
	{
		//What there was no memory for isn't there: neither is the rest.
		pszPathName->RemoveEnd(uiOldLength);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::PrependToPath(CChars* pszPathName, const char* szItem)
{
	CChars			szTemp;
	bool			bLeadingSeparator;
	char			cDriveLetter;

	if (StrEmpty(szItem))
	{
		return;
	}

	cDriveLetter = GetDriveLetter(pszPathName->Text());

	if (cDriveLetter != '\0')
	{
		szTemp.Init(pszPathName->Text(), 2);
	}
	else
	{
		szTemp.Init(pszPathName->Text());
	}

	bLeadingSeparator = false;
	if (szTemp.StartsWith(FILE_SEPARATOR))
	{
		szTemp.RemoveCharacter(0);
		bLeadingSeparator = true;
	}

	pszPathName->Clear();
	if (cDriveLetter != '\0')
	{
		pszPathName->Append(cDriveLetter);
		pszPathName->Append(':');
	}

	if (bLeadingSeparator)
	{
		pszPathName->Append(FILE_SEPARATOR);
	}

	pszPathName->Append(szItem);
	pszPathName->Append(FILE_SEPARATOR);
	pszPathName->Append(&szTemp);

	szTemp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::RemoveLastFromPath(CChars* pszPathName)
{
	size	iLastIndex;
	size	iFirstIndex;

	iLastIndex = FindLastSeparator(pszPathName->Text());
	if (IsAbsolutePath(pszPathName->Text()))
	{
		iFirstIndex = FindFirstSeparator(pszPathName->Text());
		if (iFirstIndex != iLastIndex)
		{
			pszPathName->RemoveEnd(iLastIndex);
		}
		else
		{
			pszPathName->RemoveEnd(iLastIndex + 1);
		}
	}
	else
	{
		if (iLastIndex != ARRAY_ELEMENT_NOT_FOUND)
		{
			pszPathName->RemoveEnd(iLastIndex);
		}
		else
		{
			pszPathName->Clear();
		}
	}
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
void CFileUtil::RemoveExtension(CChars* pszPathName)
{
	size	iIndex;

	iIndex = FindExtension(pszPathName->Text());
	if (iIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		pszPathName->RemoveEnd(iIndex);
	}
}



////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
void CFileUtil::RemovePath(CChars* pszPathName)
{
	size	iIndex;

	if (pszPathName == NULL)
	{
		return;
	}

	if (pszPathName->Empty())
	{
		return;
	}

	iIndex = FindLastSeparator(pszPathName->Text());
	if (iIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}

	pszPathName->RemoveFromStart(iIndex + 1);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsExtension(const char* szFilename, const char* szExtension, bool bIgnoreCase)
{
	size	iExtension;
	CChars	sz1;

	iExtension = FindExtension(szFilename);
	if (iExtension != ARRAY_ELEMENT_NOT_FOUND)
	{
		if (bIgnoreCase)
		{
			return StringInsensitiveCompare(&szFilename[iExtension + 1], szExtension) == 0;
		}
		sz1.Fake((char*)&szFilename[iExtension + 1]);
		return sz1.Equals(szExtension);
	}
	else
	{
		return StrEmpty(szExtension);
	}
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
size CFileUtil::FindExtension(const char* szString)
{
	const char*	szExtension;
	const char*	szSeparator;

	szExtension = FindChar(szString, '.', true);
	if (szExtension)
	{
		szSeparator = FindChar(szString, FILE_SEPARATOR[0], true);
		if (szSeparator)
		{
			if (szSeparator > szExtension)
			{
				return ARRAY_ELEMENT_NOT_FOUND;
			}
		}
		return szExtension - szString;
	}
	else
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
size CFileUtil::FindLastSeparator(const char* szString)
{
	const char*	sz;

	sz = FindChar(szString, FILE_SEPARATOR[0], true);
	if (sz)
	{
		return sz - szString;
	}
	else
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
size CFileUtil::FindFirstSeparator(const char* szString)
{
	const char*	sz;

	sz = FindChar(szString, FILE_SEPARATOR[0], false);
	if (sz)
	{
		return sz - szString;
	}
	else
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RecurseFindFiles(const char* szDirectory, const char* szInName, const char* szExtension, CArrayChars* paszFiles, bool bHidden)
{
	CChars*			szDir;
	size			i;
	CArrayChars		aszDirs;
	bool			bDirectories;
	bool			bFiles;
	size			uiNumElements;

	aszDirs.Init();
	bDirectories = FindFiles(szDirectory, true, NULL, NULL, &aszDirs, bHidden);

	uiNumElements = aszDirs.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		szDir = aszDirs.Get(i);
		RecurseFindFiles(szDir->Text(), szInName, szExtension, paszFiles, bHidden);
	}
	aszDirs.Kill();

	bFiles = FindFiles(szDirectory, false, szInName, szExtension, paszFiles, bHidden);
	return bFiles && bDirectories;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::FindFilesWithNameContaining(const char* szPathName, const char* szFilename, CArrayChars* paszFiles, bool bIncludeSubDirs, bool bHidden)
{
	if (bIncludeSubDirs)
	{
		RecurseFindFiles(szPathName, szFilename, NULL, paszFiles, bHidden);
	}
	else
	{
		FindFiles(szPathName, false, szFilename, NULL, paszFiles, bHidden);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::FindFilesWithExtension(const char* szPathName, const char* szExtension, CArrayChars* paszFiles, bool bIncludeSubDirs, bool bHidden)
{
	if (bIncludeSubDirs)
	{
		RecurseFindFiles(szPathName, NULL, szExtension, paszFiles, bHidden);
	}
	else
	{
		FindFiles(szPathName, false, NULL, szExtension, paszFiles, bHidden);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::FindAllDirectories(const char* szPathName, CArrayChars* paszFiles, bool bHidden)
{
	FindFiles(szPathName, true, NULL, NULL, paszFiles, bHidden);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::FindAllFiles(const char* szPathName, CArrayChars* paszFiles, bool bIncludeSubDirs, bool bHidden)
{
	if (bIncludeSubDirs)
	{
		return RecurseFindFiles(szPathName, NULL, NULL, paszFiles, bHidden);
	}
	else
	{
		return FindFiles(szPathName, false, NULL, NULL, paszFiles, bHidden);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::MakeNameFromDirectory(CChars* pszName, CChars* pszFilename, CChars* pszDirectory)
{
	size	iToRemove;
	CChars	szDirectory;
	bool	bResult;

	bResult = InitPath(pszName, pszFilename->Text()) && FullPath(pszName);
	bResult &= InitPath(&szDirectory, pszDirectory->Text()) && FullPath(&szDirectory);
	if (!bResult)
	{
		szDirectory.Kill();
		pszName->Clear();
		return false;
	}

	iToRemove = szDirectory.Length();
	szDirectory.Kill();
	if (pszName->GetChar(iToRemove) == FILE_SEPARATOR[0])
	{
		iToRemove++;
	}
	pszName->RemoveFromStart(iToRemove);
	pszName->Replace(FILE_SEPARATOR[0], '/');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::TouchDir(const char* szDirectory, bool bLastIsFilename)
{
	CChars	szPath;
	char*	szText;
	char	cNext;
	size	i;
	size	uiLength;
	bool	bResult;

	if (!InitPath(&szPath, szDirectory))
	{
		szPath.Kill();
		return false;
	}

	//Most calls are for a directory that already exists.  One stat is much cheaper than collapsing and making every part of the path.
	if (bLastIsFilename)
	{
		RemoveLastFromPath(&szPath);
	}
	if (!szPath.Empty() && IsDirectory(szPath.Text()))
	{
		//Nothing was made, the same result as MakeDir on the existing last directory.
		szPath.Kill();
		return false;
	}
	szPath.Kill();

	if (!InitPath(&szPath, szDirectory) || !CollapsePath(&szPath))
	{
		szPath.Kill();
		return false;
	}
	if (bLastIsFilename)
	{
		RemoveLastFromPath(&szPath);
	}
	uiLength = szPath.Length();
	if ((uiLength == 0) || (IsAbsolutePath(szPath.Text()) && (uiLength == ((GetDriveLetter(szPath.Text()) != '\0') ? 3 : 1))))
	{
		//Nothing, or a root.
		szPath.Kill();
		return false;
	}

	//Each directory's path is the text up to a separator, or the whole of it.
	FixSeparators(&szPath);
	szText = szPath.Text();
	bResult = false;
	for (i = 1; i <= uiLength; i++)
	{
		cNext = szText[i];
		if ((cNext == FILE_SEPARATOR[0]) || (cNext == '\0'))
		{
			szText[i] = '\0';
			bResult = MakeDir(szText);
			szText[i] = cNext;
		}
	}
	szPath.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a directory entry named szName is one FindFiles wants: directories (bDirectories) or files.  Its name
// without its extension must contain szInName (ignoring case) and a file's extension must be szExtension ("" for no
// extension), when they are not NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsFindMatch(const char* szName, bool bDirectory, bool bDirectories, const char* szInName, const char* szExtension)
{
	CChars	szTemp;
	CChars	szFake;
	size	uiFileExtension;
	bool	bValid;

	if (bDirectory != bDirectories)
	{
		return false;
	}

	bValid = true;
	if (!bDirectory && (szExtension != NULL))
	{
		szFake.Fake(szName);
		uiFileExtension = FindExtension(szFake.Text());
		if (uiFileExtension != ARRAY_ELEMENT_NOT_FOUND)
		{
			//noinspection HelperBypassed: IsSamePath is the HCP65 IDE's, and these are extensions.
			bValid = (StringCompare(szFake.Text(uiFileExtension + 1), szExtension) == 0);
		}
		else
		{
			//A file without an extension only matches no extension.
			bValid = szExtension[0] == 0;
		}
	}
	if (bValid && (szInName != NULL))
	{
		szTemp.Init(szName);
		RemoveExtension(&szTemp);
		bValid = szTemp.ContainsIgnoreCase(szInName);
		szTemp.Kill();
	}
	return bValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The order NTFS lists directory entries in: names compared upper cased.
//
//////////////////////////////////////////////////////////////////////////
int CompareFileNamesNTFS(const char* szName1, const char* szName2)
{
	const unsigned char*	ps1;
	const unsigned char*	ps2;
	int						c1;
	int						c2;

	ps1 = (const unsigned char*)szName1;
	ps2 = (const unsigned char*)szName2;
	do
	{
		c1 = toupper(*ps1++);
		c2 = toupper(*ps2++);
	}
	while ((c1 == c2) && (c1 != 0));
	return c1 - c2;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether c separates a path's directories: '/' or '\', on every
// platform.
//
//////////////////////////////////////////////////////////////////////////
bool IsPathSeparator(char c)
{
	return (c == '/') || (c == '\\');
}


//////////////////////////////////////////////////////////////////////////
//
// A path's last separator of either kind, NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
const char* FindLastPathSeparator(const char* szPathName)
{
	const char*	szSeparator;

	szSeparator = NULL;
	if (szPathName)
	{
		for (; *szPathName != '\0'; szPathName++)
		{
			if (IsPathSeparator(*szPathName))
			{
				szSeparator = szPathName;
			}
		}
	}
	return szSeparator;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of a path's file: what follows its last separator, the path
// itself if it has none (empty if the path ends with one).
//
//////////////////////////////////////////////////////////////////////////
const char* FindPathFileName(const char* szPathName)
{
	const char*	szSeparator;

	szSeparator = FindLastPathSeparator(szPathName);
	return szSeparator ? szSeparator + 1 : szPathName;
}


//////////////////////////////////////////////////////////////////////////
//
// The extension of a path's file, from its '.': the last '.' of the
// file's name, NULL if the name has none.  A '.' in a directory's name
// isn't one, and a name that starts with its only '.' (.gitignore) is
// all extension.
//
//////////////////////////////////////////////////////////////////////////
const char* FindPathExtension(const char* szPathName)
{
	const char*	szExtension;

	szExtension = NULL;
	if (szPathName)
	{
		for (szPathName = FindPathFileName(szPathName); *szPathName != '\0'; szPathName++)
		{
			if (*szPathName == '.')
			{
				szExtension = szPathName;
			}
		}
	}
	return szExtension;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a path's file's name ends without its extension (FindPathExtension):
// at the extension's '.', or at the path's end if it has none.  From
// FindPathFileName to it is the name's stem ("Main" of "src/Main.cpp").
//
//////////////////////////////////////////////////////////////////////////
const char* FindPathStemEnd(const char* szPathName)
{
	const char*	szExtension;

	if (szPathName == NULL)
	{
		return NULL;
	}
	szExtension = FindPathExtension(szPathName);
	return szExtension ? szExtension : szPathName + strlen(szPathName);
}

