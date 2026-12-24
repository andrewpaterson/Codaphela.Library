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
#ifdef _WIN32
#include <stdio.h>
#include <string.h>
#include "WindowsHeaders.h"
#include <shlobj.h>
#include "Logger.h"
#include "FilePosition.h"
#include "FileUtil.h"
#include "StringHelper.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::MakeDir(const char* szPathName)
{
	return CreateDirectory(szPathName, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RemoveDir(const char* szPathName)
{
	WIN32_FIND_DATA		sFindData;
	CChars				szFindName;
	CChars				szTemp;
	HANDLE				hFindHandle;
	bool				bContinue;
	CChars				szDirectory;
	bool				bDeleted;

	if (IsRootDirectory(szPathName))
	{
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  Tried to delete root directory.", NULL);
	}

	szDirectory.Init(szPathName);
	RemoveLastSeparator(&szDirectory);

	szFindName.Init(szPathName);
	AppendToPath(&szFindName, "*.*");

	hFindHandle = FindFirstFile(szFindName.Text(), &sFindData);
	bContinue = (hFindHandle != INVALID_HANDLE_VALUE);
	bDeleted = true;
	while (bContinue)
	{
		if ((sFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (sFindData.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
			((sFindData.dwReserved0 == IO_REPARSE_TAG_SYMLINK) || (sFindData.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT)))
		{
			//A link to a directory: only the link goes, as on Linux.
			szTemp.Init(szDirectory);
			AppendToPath(&szTemp, sFindData.cFileName);
			bDeleted &= (RemoveDirectory(szTemp.Text()) != 0);
			szTemp.Kill();
		}
		else if (sFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			if (!((StringCompare(sFindData.cFileName, ".") == 0) || (StringCompare(sFindData.cFileName, "..") == 0)))
			{
				szTemp.Init(szDirectory);
				AppendToPath(&szTemp, sFindData.cFileName);
				RemoveDir(szTemp.Text());
				szTemp.Kill();
			}
		}
		else
		{
			szTemp.Init(szPathName);
			AppendToPath(&szTemp, sFindData.cFileName);
			if (sFindData.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
			{
				//Read-only files are removed too (git makes its objects read-only), as Linux removes them.
				SetFileAttributes(szTemp.Text(), sFindData.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);
			}
			bDeleted &= (bool)DeleteFile(szTemp.Text());
			szTemp.Kill();
		}
		bContinue = FindNextFile(hFindHandle, &sFindData);
	}
	FindClose(hFindHandle);
	RemoveDirectory(szDirectory.Text());

	szDirectory.Kill();
	szFindName.Kill();
	return bDeleted;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::RecurseCopyDir(const char* szSource, const char* szDest)
{
	WIN32_FIND_DATA		sFindData;
	CChars				szFindName;
	CChars				szSourceTemp;
	CChars				szDestTemp;
	HANDLE				hFindHandle;
	bool				bContinue;
	bool				bResult;
	bool				bDirectory;
	CChars				szSourceDirectory;
	CChars				szDestDirectory;

	szSourceDirectory.Init(szSource);
	RemoveLastSeparator(&szSourceDirectory);
	szDestDirectory.Init(szDest);
	RemoveLastSeparator(&szDestDirectory);

	szFindName.Init(szSourceDirectory);
	AppendToPath(&szFindName, "*.*");

	bResult = true;
	hFindHandle = FindFirstFile(szFindName.Text(), &sFindData);
	if (hFindHandle == INVALID_HANDLE_VALUE)
	{
		bResult = gcLogger.Error2(__METHOD__, " Could not read directory [", szSourceDirectory.Text(), "].", NULL);
	}
	bContinue = bResult;
	while (bContinue)
	{
		bDirectory = (sFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		if (!((StringCompare(sFindData.cFileName, ".") == 0) || (StringCompare(sFindData.cFileName, "..") == 0)))
		{
			szSourceTemp.Init(szSourceDirectory);
			szDestTemp.Init(szDestDirectory);

			AppendToPath(&szSourceTemp, sFindData.cFileName);
			AppendToPath(&szDestTemp, sFindData.cFileName);

			bResult = CopyDirEntry(szSourceTemp.Text(), szDestTemp.Text(), bDirectory);

			szSourceTemp.Kill();
			szDestTemp.Kill();
		}
		bContinue = bResult && FindNextFile(hFindHandle, &sFindData);
	}
	if (hFindHandle != INVALID_HANDLE_VALUE)
	{
		FindClose(hFindHandle);
	}

	szSourceDirectory.Kill();
	szDestDirectory.Kill();
	szFindName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsDirectory(const char* szPathName)
{
	DWORD	dwAttributes;

	dwAttributes = GetFileAttributes(szPathName);
	return (dwAttributes != INVALID_FILE_ATTRIBUTES) && ((dwAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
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

	sz1.Init(szFilename1);
	FullPath(&sz1);
	sz2.Init(szFilename2);
	FullPath(&sz2);
	bResult = (StringInsensitiveCompare(sz1.Text(), sz2.Text()) == 0);
	sz2.Kill();
	sz1.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Touch(const char* szFilename)
{
	HANDLE		h;
	FILETIME	sNow;

	//Creates the file.  One that exists keeps its contents and is given the time now.
	h = CreateFile(szFilename, FILE_WRITE_ATTRIBUTES, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (h != INVALID_HANDLE_VALUE)
	{
		GetSystemTimeAsFileTime(&sNow);
		SetFileTime(h, NULL, NULL, &sNow);
		CloseHandle(h);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::SyncFile(const char* szFilename)
{
	HANDLE	h;
	bool	bResult;

	h = CreateFile(szFilename, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (h == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	bResult = FlushFileBuffers(h);
	CloseHandle(h);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes files created, deleted or renamed in the directory survive a
// power loss, as Linux's fsync of the directory does: FlushFileBuffers on
// the directory itself, opened as one (FILE_FLAG_BACKUP_SEMANTICS) for
// writing.  NTFS does it (tried 2026-12-07; opened only for reading it
// is refused), though FlushFileBuffers is documented for files and
// volumes.  A file system that won't is left to its own journal, as
// before: the directory is synced if it is there.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::SyncDirectory(const char* szDirectory)
{
	HANDLE	hDirectory;
	bool	bFlushed;

	hDirectory = CreateFile(szDirectory, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
	if (hDirectory == INVALID_HANDLE_VALUE)
	{
		return Exists(szDirectory);
	}
	bFlushed = FlushFileBuffers(hDirectory) != 0;
	CloseHandle(hDirectory);
	return bFlushed || Exists(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Delete(const char* szFilename)
{
	if (Exists(szFilename))
	{
		return DeleteFile(szFilename);
	}
	else
	{
		return true;
	}
}

//////////////////////////////////////////////////////////////////////////
//
// The file szOld given the name szNew, in one step: a file of that name
// is replaced, and a failure leaves both as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Rename(const char* szOld, const char* szNew)
{
	return MoveFileEx(szOld, szNew, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::Exists(const char* szFilename)
{
	return PathFileExists(szFilename);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CFileUtil::Size(const char*szFilename)
{
	HANDLE		h;
	filePos		iSize;

	h = CreateFile(szFilename, STANDARD_RIGHTS_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (h != INVALID_HANDLE_VALUE)
	{
		GetFileSizeEx(h, (PLARGE_INTEGER)&iSize);
		CloseHandle(h);
		return iSize;
	}

	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::IsAbsolutePath(const char* szPathName)
{
	const char*	szPos;
	char		cDrive;

	szPos = FindChar(szPathName, FILE_SEPARATOR[0]);
	if (szPos == szPathName)
	{
		return true;
	}
	else
	{
		cDrive = GetDriveLetter(szPathName);
		if (cDrive != '\0')
		{
			return true;
		}
		else
		{
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char CFileUtil::GetDriveLetter(const char* szPathName)
{
	int		i;
	char	c;
	char	cDrive;

	cDrive = 0;
	for (i = 0;; i++)
	{
		c = szPathName[i];
		if (c == '\0')
		{
			return 0;
		}

		if (i == 1)
		{
			if (c == ':')
			{
				return cDrive;
			}
			else
			{
				return 0;
			}
		}

		cDrive = c;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::CurrentDirectory(CChars* szDest)
{
	char	szTemp[MAX_PATH];

	//Does not append a trailing separator.
	GetCurrentDirectory(MAX_PATH, szTemp);
	szDest->Append(szTemp);
}


//////////////////////////////////////////////////////////////////////////
//
// The user's home folder.  False, and nothing appended, if it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::HomeDirectory(CChars* szDest)
{
	char	szTemp[MAX_PATH];
	DWORD	uiLength;

	uiLength = GetEnvironmentVariableA("USERPROFILE", szTemp, MAX_PATH);
	if ((uiLength == 0) || (uiLength >= MAX_PATH))
	{
		return false;
	}
	szDest->Append(szTemp);
	return true;
}


#ifdef _MSC_VER
#pragma comment(lib, "shell32.lib")
#endif


//////////////////////////////////////////////////////////////////////////
//
// Every drive's root, "C:\" and so on, in letter order, whether or not
// there's anything in it (an empty card reader is listed).
//
//////////////////////////////////////////////////////////////////////////
void CFileUtil::FindRootDirectories(CArrayChars* paszRoots)
{
	char	szDrives[512];
	char*	szDrive;
	DWORD	uiLength;

	uiLength = GetLogicalDriveStringsA(sizeof(szDrives) - 1, szDrives);
	if ((uiLength == 0) || (uiLength >= sizeof(szDrives) - 1))
	{
		return;
	}
	for (szDrive = szDrives; *szDrive != 0; szDrive += strlen(szDrive) + 1)
	{
		paszRoots->Add(szDrive);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The user's desktop folder, where Windows has it (it may have been moved,
// into OneDrive say).  False, and nothing appended, if it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::DesktopDirectory(CChars* szDest)
{
	char	szTemp[MAX_PATH];

	if (SHGetFolderPathA(NULL, CSIDL_DESKTOPDIRECTORY, NULL, SHGFP_TYPE_CURRENT, szTemp) != S_OK)
	{
		return false;
	}
	szDest->Append(szTemp);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::FindFiles(const char*szInDirectory, bool bDirs, const char*szInName, const char*szExtension, CArrayChars* paszFiles, bool bHidden)
{
	WIN32_FIND_DATA		sFindData;
	CChars				szFindName;
	CChars				szTemp;
	HANDLE				hFindHandle;
	bool				bContinue;
	bool				bValid;
	CChars				szDirectory;

	szDirectory.Init(szInDirectory);
	FullPath(&szDirectory);
	szFindName.Init(szDirectory);
	AppendToPath(&szFindName, "*.*");

	hFindHandle = FindFirstFile(szFindName.Text(), &sFindData);
	bContinue = (hFindHandle != INVALID_HANDLE_VALUE);

	if (!bContinue)
	{
		szDirectory.Kill();
		szFindName.Kill();
		return false;
	}

	while (bContinue)
	{
		if (!(sFindData.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) || bHidden)
		{
			bValid = IsFindMatch(sFindData.cFileName, (sFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0, bDirs, szInName, szExtension);
		}
		else
		{
			bValid = false;
		}

		if (bValid)
		{
			if (!((StringCompare(sFindData.cFileName, ".") == 0) || (StringCompare(sFindData.cFileName, "..") == 0)))
			{
				szTemp.Init(szDirectory);
				AppendToPath(&szTemp, sFindData.cFileName);
				paszFiles->Add(szTemp.Text());
				szTemp.Kill();
			}
		}

		bContinue = FindNextFile(hFindHandle, &sFindData);
	}
	FindClose(hFindHandle);

	szDirectory.Kill();
	szFindName.Kill();
	return true;
}


#endif //_WIN32

