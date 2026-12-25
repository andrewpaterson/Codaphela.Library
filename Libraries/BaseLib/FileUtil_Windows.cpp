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
#include <sddl.h>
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
// Whether what was found is a link to a directory (a symbolic link or a
// junction).  A cloud folder is a reparse point too, and no link.
//
//////////////////////////////////////////////////////////////////////////
static bool IsDirectoryLink(const WIN32_FIND_DATA* psFindData)
{
	return (psFindData->dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (psFindData->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
		((psFindData->dwReserved0 == IO_REPARSE_TAG_SYMLINK) || (psFindData->dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT));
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

	if (StrEmpty(szPathName))
	{
		//It would be taken as the current folder.
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  The path is empty.", NULL);
	}

	if (!InitPath(&szDirectory, szPathName) || !FullPath(&szDirectory))
	{
		//A part of the path would be another folder's.
		szDirectory.Kill();
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  Could not make the full path of [", szPathName, "].", NULL);
	}
	if (IsRootPath(&szDirectory))
	{
		szDirectory.Kill();
		return gcLogger.Error2(__METHOD__, " Aborting RemoveDir.  Tried to delete root directory.", NULL);
	}

	hFindHandle = FindFirstFile(szDirectory.Text(), &sFindData);
	if (hFindHandle != INVALID_HANDLE_VALUE)
	{
		FindClose(hFindHandle);
		if (IsDirectoryLink(&sFindData))
		{
			//Only the link goes: looking in it would find what is in the directory it points to.
			bDeleted = (RemoveDirectory(szDirectory.Text()) != 0);
			szDirectory.Kill();
			return bDeleted;
		}
	}

	if (!InitPathIn(&szFindName, szDirectory.Text(), "*.*"))
	{
		szFindName.Kill();
		szDirectory.Kill();
		return false;
	}

	hFindHandle = FindFirstFile(szFindName.Text(), &sFindData);
	bContinue = (hFindHandle != INVALID_HANDLE_VALUE);
	bDeleted = true;
	while (bContinue)
	{
		if (IsDirectoryLink(&sFindData))
		{
			//A link to a directory: only the link goes, as on Linux.
			bDeleted &= InitPathIn(&szTemp, szDirectory.Text(), sFindData.cFileName) && (RemoveDirectory(szTemp.Text()) != 0);
			szTemp.Kill();
		}
		else if (sFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			if (!((StringCompare(sFindData.cFileName, ".") == 0) || (StringCompare(sFindData.cFileName, "..") == 0)))
			{
				if (InitPathIn(&szTemp, szDirectory.Text(), sFindData.cFileName))
				{
					RemoveDir(szTemp.Text());
				}
				else
				{
					//There is no memory for its path, and a part of it is this directory's.
					bDeleted = false;
				}
				szTemp.Kill();
			}
		}
		else if (!InitPathIn(&szTemp, szDirectory.Text(), sFindData.cFileName))
		{
			bDeleted = false;
			szTemp.Kill();
		}
		else
		{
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

	bResult = true;
	hFindHandle = INVALID_HANDLE_VALUE;
	if (InitPathIn(&szFindName, szSource, "*.*"))
	{
		hFindHandle = FindFirstFile(szFindName.Text(), &sFindData);
	}
	if (hFindHandle == INVALID_HANDLE_VALUE)
	{
		bResult = gcLogger.Error2(__METHOD__, " Could not read directory [", szSource, "].", NULL);
	}
	bContinue = bResult;
	while (bContinue)
	{
		bDirectory = (sFindData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
		if (!((StringCompare(sFindData.cFileName, ".") == 0) || (StringCompare(sFindData.cFileName, "..") == 0)))
		{
			szSourceTemp.Init();
			szDestTemp.Init();
			bResult = InitPathIn(&szSourceTemp, szSource, sFindData.cFileName) && InitPathIn(&szDestTemp, szDest, sFindData.cFileName) &&
				CopyDirEntry(szSourceTemp.Text(), szDestTemp.Text(), bDirectory);

			szSourceTemp.Kill();
			szDestTemp.Kill();
		}
		bContinue = bResult && FindNextFile(hFindHandle, &sFindData);
	}
	if (hFindHandle != INVALID_HANDLE_VALUE)
	{
		FindClose(hFindHandle);
	}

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
// Who the process runs as, as text ("S-1-5-21-...").  Not the owner of
// the files it makes, which for an administrator can be the group.
//
//////////////////////////////////////////////////////////////////////////
static bool FindUserSid(CChars* pszDest)
{
	HANDLE		hToken;
	uint8		auiUser[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
	DWORD		uiLength;
	char*		szSid;
	bool		bResult;

	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &hToken))
	{
		return false;
	}
	bResult = false;
	if (GetTokenInformation(hToken, TokenUser, auiUser, sizeof(auiUser), &uiLength) && ConvertSidToStringSidA(((TOKEN_USER*)auiUser)->User.Sid, &szSid))
	{
		pszDest->Append(szSid);
		LocalFree(szSid);
		bResult = true;
	}
	CloseHandle(hToken);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A file with uiSize bytes of pvContents that only its user, and Windows
// itself, can read or write, whatever its folder allows, in place of any
// szFilename there was.  It is written beside it as szFilename.new and
// renamed, so another program reading it finds the old file or the whole
// of the new, and nothing is in it before it is private.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::WritePrivate(const char* szFilename, const void* pvContents, size uiSize)
{
	SECURITY_ATTRIBUTES		sAttributes;
	PSECURITY_DESCRIPTOR	pvDescriptor;
	CChars					szAccess;
	CChars					szUser;
	CChars					szNew;
	HANDLE					hFile;
	DWORD					uiWritten;
	bool					bResult;

	//A protected list (nothing from the folder) of two entries: the user and the system, each all of it.
	szUser.Init();
	if (!FindUserSid(&szUser))
	{
		szUser.Kill();
		return false;
	}
	szAccess.Init("D:P(A;;FA;;;");
	szAccess.Append(szUser)->Append(")(A;;FA;;;SY)");
	szUser.Kill();
	bResult = ConvertStringSecurityDescriptorToSecurityDescriptorA(szAccess.Text(), SDDL_REVISION_1, &pvDescriptor, NULL) != 0;
	szAccess.Kill();
	if (!bResult)
	{
		return false;
	}
	sAttributes.nLength = sizeof(sAttributes);
	sAttributes.lpSecurityDescriptor = pvDescriptor;
	sAttributes.bInheritHandle = FALSE;

	//The access is given to a file that is made, not to one that is there.
	if (!InitFilenameWithEnd(&szNew, szFilename, ".new"))
	{
		//What there is of the name may be szFilename, which mustn't be deleted.
		szNew.Kill();
		LocalFree(pvDescriptor);
		return false;
	}
	Delete(szNew.Text());
	hFile = CreateFileA(szNew.Text(), GENERIC_WRITE, 0, &sAttributes, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
	LocalFree(pvDescriptor);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		szNew.Kill();
		return false;
	}
	bResult = (uiSize <= MAXDWORD) && WriteFile(hFile, pvContents, (DWORD)uiSize, &uiWritten, NULL) && (uiWritten == (DWORD)uiSize);
	bResult = CloseHandle(hFile) && bResult;
	bResult = bResult && Rename(szNew.Text(), szFilename);
	if (!bResult)
	{
		Delete(szNew.Text());
	}
	szNew.Kill();
	return bResult;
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
bool CFileUtil::CurrentDirectory(CChars* szDest)
{
	char	szTemp[MAX_PATH];
	DWORD	uiResult;
	size	uiLength;

	//Does not append a trailing separator.
	uiResult = GetCurrentDirectory(MAX_PATH, szTemp);
	if ((uiResult == 0) || (uiResult >= MAX_PATH))
	{
		return false;
	}
	uiLength = szDest->Length();
	szDest->Append(szTemp);
	return szDest->Length() != uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The user's home folder.  False, and nothing appended, if it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CFileUtil::HomeDirectory(CChars* szDest)
{
	char	szTemp[MAX_PATH];
	size	uiOldLength;
	DWORD	uiLength;

	uiLength = GetEnvironmentVariableA("USERPROFILE", szTemp, MAX_PATH);
	if ((uiLength == 0) || (uiLength >= MAX_PATH))
	{
		return false;
	}
	uiOldLength = szDest->Length();
	szDest->Append(szTemp);
	return szDest->Length() != uiOldLength;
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
	size	uiOldLength;

	if (SHGetFolderPathA(NULL, CSIDL_DESKTOPDIRECTORY, NULL, SHGFP_TYPE_CURRENT, szTemp) != S_OK)
	{
		return false;
	}
	uiOldLength = szDest->Length();
	szDest->Append(szTemp);
	return szDest->Length() != uiOldLength;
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
	bool				bResult;
	CChars				szDirectory;

	szFindName.Init();
	hFindHandle = INVALID_HANDLE_VALUE;
	if (InitPath(&szDirectory, szInDirectory) && FullPath(&szDirectory) && InitPathIn(&szFindName, szDirectory.Text(), "*.*"))
	{
		hFindHandle = FindFirstFile(szFindName.Text(), &sFindData);
	}
	bContinue = (hFindHandle != INVALID_HANDLE_VALUE);

	if (!bContinue)
	{
		szDirectory.Kill();
		szFindName.Kill();
		return false;
	}

	bResult = true;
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
				bResult &= InitPathIn(&szTemp, szDirectory.Text(), sFindData.cFileName) && AddPath(paszFiles, &szTemp);
				szTemp.Kill();
			}
		}

		bContinue = FindNextFile(hFindHandle, &sFindData);
	}
	FindClose(hFindHandle);

	szDirectory.Kill();
	szFindName.Kill();
	return bResult;
}


#endif //_WIN32

