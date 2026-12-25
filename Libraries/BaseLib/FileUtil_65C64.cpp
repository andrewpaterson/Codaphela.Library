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
#ifdef __LIBC65__
#include <string.h>
#include <host.h>
#include "Logger.h"
#include "FileUtil.h"
#include "StringHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::CurrentDirectory(CChars* szDest)
{
	char	szTemp[MAX_PATH];
	size	uiLength;

	if (HostCurrentDirectory(szTemp, MAX_PATH) <= 0)
	{
		return false;
	}
	uiLength = szDest->Length();
	szDest->Append(szTemp);
	FixSeparators(szDest);
	return szDest->Length() != uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The 65C64 has no user, so no home folder.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::HomeDirectory(CChars* szDest)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Its files are the host's, which it doesn't list the roots of.
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::FindRootDirectories(CArrayChars* paszRoots)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Nor a desktop.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::DesktopDirectory(CChars* szDest)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::MakeDir(const char* szPathName)
{
	return HostMakeDir(szPathName) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RemoveDir(const char* szPathName)
{
	CChars	sz;
	bool	bResult;

	if (StrEmpty(szPathName))
	{
		//It would be taken as the current folder.
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  The path is empty.", NULL);
	}

	if (!InitPath(&sz, szPathName) || !FullPath(&sz))
	{
		//A part of the path would be another folder's.
		sz.Kill();
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  Could not make the full path of [", szPathName, "].", NULL);
	}
	if (IsRootPath(&sz))
	{
		sz.Kill();
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  Tried to delete root directory.", NULL);
	}

	bResult = RecurseRemoveDir(sz.Text());
	sz.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The host removes the directory and everything in it.  A directory that does not exist is already removed.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RecurseRemoveDir(const char* szPathName)
{
	return HostRemoveDir(szPathName) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RecurseCopyDir(const char* szSource, const char* szDest)
{
	CChars			szSourceTemp;
	CChars			szDestTemp;
	char			szName[MAX_PATH];
	uint32			uiIndex;
	int				iKind;
	bool			bResult;

	if (!HostIsDirectory(szSource))
	{
		return gcLogger.Error2(__METHOD__, " Could not read directory [", szSource, "].", NULL);
	}

	bResult = true;
	for (uiIndex = 0; bResult; uiIndex++)
	{
		iKind = HostFindFile(szSource, uiIndex, szName, MAX_PATH);
		if (iKind == HOST_FIND_NONE)
		{
			break;
		}
		szSourceTemp.Init();
		szDestTemp.Init();
		bResult = InitPathIn(&szSourceTemp, szSource, szName) && InitPathIn(&szDestTemp, szDest, szName) &&
			CopyDirEntry(szSourceTemp.Text(), szDestTemp.Text(), iKind == HOST_FIND_DIRECTORY);
		szSourceTemp.Kill();
		szDestTemp.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsDirectory(const char* szPathName)
{
	return HostIsDirectory(szPathName) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two names come to the same full path.  A link's name is another file's
// here.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsSameFile(const char* szFilename1, const char* szFilename2)
{
	CChars	sz1;
	CChars	sz2;
	bool	bResult;

	//Copy would empty a file taken for another, so without memory for their paths they are taken to be the same.
	sz1.Init();
	sz2.Init();
	bResult = !InitPath(&sz1, szFilename1) || !FullPath(&sz1) || !InitPath(&sz2, szFilename2) || !FullPath(&sz2) ||
		(StringInsensitiveCompare(sz1.Text(), sz2.Text()) == 0);
	sz2.Kill();
	sz1.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Creates the file.  One that exists keeps its contents, and its time too, as
// the kernal has no call that changes only the time.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Touch(const char* szFilename)
{
	return IsDirectory(szFilename) ? false : (HostExists(szFilename) || HostTouch(szFilename));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::SyncFile(const char* szFilename)
{
	return HostExists(szFilename) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::SyncDirectory(const char* szDirectory)
{
	return HostIsDirectory(szDirectory) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A file that does not exist is already deleted.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Delete(const char* szFilename)
{
	return HostDelete(szFilename) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The file szOld given the name szNew, a file of that name replaced.  A
// host whose rename won't replace a file has it deleted first, so that
// isn't one step: a failure between leaves szOld, under its own name.
// When szNew is szOld's own file, under the same name or another case of
// it, that would delete it: it goes through a third name.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Rename(const char* szOld, const char* szNew)
{
	CChars	szBetween;
	bool	bResult;

	if (HostRename(szOld, szNew) != 0)
	{
		return true;
	}
	if ((HostExists(szOld) == 0) || (HostExists(szNew) == 0))
	{
		return false;
	}
	if (IsSameFile(szOld, szNew))
	{
		bResult = InitFilenameWithEnd(&szBetween, szNew, ".ren") && (HostRename(szOld, szBetween.Text()) != 0);
		if (bResult && (HostRename(szBetween.Text(), szNew) == 0))
		{
			HostRename(szBetween.Text(), szOld);
			bResult = false;
		}
		szBetween.Kill();
		return bResult;
	}
	if (HostDelete(szNew) == 0)
	{
		return false;
	}
	return HostRename(szOld, szNew) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Exists(const char* szFilename)
{
	return HostExists(szFilename) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// -1 for a directory or a file that does not exist.
//
//////////////////////////////////////////////////////////////////////////
filePos CFileUtil::Size(const char* szFilename)
{
	CChars	sz;
	filePos	iSize;

	sz.Init(szFilename);
	FullPath(&sz);
	iSize = HostFileSize(sz.Text());
	sz.Kill();
	return iSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsAbsolutePath(const char* szPathName)
{
	//The paths are the host's: /home/... on Linux, C:\... on Windows.
	return (szPathName[0] == '/') || (szPathName[0] == '\\') || ((szPathName[0] != 0) && (szPathName[1] == ':'));
}


//////////////////////////////////////////////////////////////////////////
//
// The drive of a Windows host's path (D:/...), as Windows' own: a path
// keeps its drive and its root's separator as it's collapsed, so D:/ is
// a root.  0 for a Linux host's path or a relative one.
//
//////////////////////////////////////////////////////////////////////////
char CFileUtil::GetDriveLetter(const char* szPathName)
{
	if ((szPathName[0] != '\0') && (szPathName[1] == ':'))
	{
		return szPathName[0];
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The host gives the entries in the order NTFS returns them, without "." and "..".
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::FindFiles(const char* szInDirectory, bool bDirs, const char* szInName, const char* szExtension, CArrayChars* paszFiles, bool bHidden)
{
	CChars			szTemp;
	CChars			szDirectory;
	char			szName[MAX_PATH];
	uint32			uiIndex;
	int				iKind;
	bool			bValid;
	bool			bResult;

	if (!InitPath(&szDirectory, szInDirectory) || !FullPath(&szDirectory) || !HostIsDirectory(szDirectory.Text()))
	{
		szDirectory.Kill();
		return false;
	}

	bResult = true;
	for (uiIndex = 0;; uiIndex++)
	{
		iKind = HostFindFile(szDirectory.Text(), uiIndex, szName, MAX_PATH);
		if (iKind == HOST_FIND_NONE)
		{
			break;
		}

		//Dot files are hidden.
		if ((szName[0] == '.') && !bHidden)
		{
			continue;
		}

		bValid = IsFindMatch(szName, iKind == HOST_FIND_DIRECTORY, bDirs, szInName, szExtension);
		if (bValid)
		{
			bResult &= InitPathIn(&szTemp, szDirectory.Text(), szName) && AddPath(paszFiles, &szTemp);
			szTemp.Kill();
		}
	}
	szDirectory.Kill();
	return bResult;
}


#endif // __LIBC65__

