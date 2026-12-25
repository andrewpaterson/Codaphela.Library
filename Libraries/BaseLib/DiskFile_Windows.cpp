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
#include <io.h>
#include "WindowsHeaders.h"
#include "IntegerHelper.h"
#include "FileUtil.h"
#include "ConstructorCall.h"
#include "PointerRemapper.h"
#include "DiskFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SetHandle(CDiskFile* pcDiskFile, HANDLE hFile)
{
	pcDiskFile->SetFile(&hFile, sizeof(HANDLE));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsHandle(CDiskFile* pcDiskFile, HANDLE hFile)
{
	return pcDiskFile->IsFile(&hFile, sizeof(HANDLE));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
HANDLE GetHandle(CDiskFile* pcDiskFile)
{
	HANDLE	hFile;
	void*	pvFile;

	pvFile = pcDiskFile->GetFile();
	memcpy(&hFile, pvFile, sizeof(HANDLE));

	return hFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiskFile::Init(const char* szFilename)
{
	CAbstractFile::Init();
	SetHandle(this, INVALID_HANDLE_VALUE);
	mszFilename.Init(szFilename);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiskFile::Init(CChars szFilename)
{
	CAbstractFile::Init();

	SetHandle(this, INVALID_HANDLE_VALUE);
	mszFilename.Init(szFilename);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiskFile::Kill(void)
{
	//Release the operating system's file even if it was not closed, as happens when the process ends.
	if (IsOpen())
	{
		Close();
	}
	mszFilename.Kill();
	SetHandle(this, INVALID_HANDLE_VALUE);
}


//////////////////////////////////////////////////////////////////////////
//
// The file's first byte is locked, which needn't be there.
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Lock(void)
{
	return IsOpen() && LockFile(GetHandle(this), 0, 0, 1, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiskFile::SetFile(void* pvFile, size uiSize)
{
	if (uiSize <= 8)
	{
		memcpy(mauiFile, pvFile, uiSize);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::IsFile(void* pvFile, size uiSize)
{
	if (uiSize <= 8)
	{
		return memcmp(mauiFile, pvFile, uiSize) == 0;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CDiskFile::GetFile(void)
{
	return mauiFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
HANDLE CreateWindowsFile(char* szName, uint32 uiRights, uint32 uiShare, uint32 uiCreation)
{
	HANDLE	hFile;

	hFile = CreateFile(szName,
		uiRights,
		uiShare,
		NULL,
		uiCreation,
		FILE_ATTRIBUTE_NORMAL,
		NULL);
	return hFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Open(EFileMode eMode)
{
	HANDLE hFile;

	if (!IsHandle(this, INVALID_HANDLE_VALUE))
	{
		Close();
	}

	if (eMode == EFM_Read)
	{
		hFile = CreateWindowsFile(mszFilename.Text(), GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING);
	}
	else if (eMode == EFM_Read_Create)
	{
		hFile = CreateWindowsFile(mszFilename.Text(), GENERIC_READ, FILE_SHARE_READ, OPEN_ALWAYS);
	}
	else if (eMode == EFM_Write_Create)
	{
		hFile = CreateWindowsFile(mszFilename.Text(), GENERIC_WRITE, FILE_SHARE_READ, OPEN_ALWAYS);
	}
	else if (eMode == EFM_Write_Replace)
	{
		hFile = CreateWindowsFile(mszFilename.Text(), GENERIC_WRITE, FILE_SHARE_READ, CREATE_ALWAYS);
	}
	else if (eMode == EFM_ReadWrite)
	{
		hFile = CreateWindowsFile(mszFilename.Text(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_EXISTING);
	}
	else if (eMode == EFM_ReadWrite_Create)
	{
		hFile = CreateWindowsFile(mszFilename.Text(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, OPEN_ALWAYS);
	}
	else
	{
		hFile = INVALID_HANDLE_VALUE;
	}

	SetHandle(this, hFile);

	return hFile != INVALID_HANDLE_VALUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Close(void)
{
	bool	bResult;
	HANDLE	hFile;

	if (IsHandle(this, INVALID_HANDLE_VALUE))
	{
		return false;
	}

	hFile = GetHandle(this);
	bResult = CloseHandle(hFile);
	if (bResult)
	{
		SetHandle(this, INVALID_HANDLE_VALUE);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDiskFile::Read(void* pvBuffer, lsize iSize, lsize iCount)
{
	bool	bResult;
	lsize	iByteLength;
	lsize	iTotal;
	DWORD	uiPartLength;
	DWORD	uiReadLength;

	if (iSize == 0)
	{
		return 0;
	}

	if (IsOpen())
	{
		//One call reads at most 4GB, and may read less than it was asked for.
		iByteLength = iSize * iCount;
		iTotal = 0;
		do
		{
			uiPartLength = (iByteLength - iTotal <= MAX_UINT32) ? (DWORD)(iByteLength - iTotal) : MAX_UINT32;
			bResult = ReadFile(GetHandle(this), RemapSinglePointer(pvBuffer, iTotal), uiPartLength, &uiReadLength, NULL) && (uiReadLength != 0);
			if (bResult)
			{
				iTotal += uiReadLength;
			}
		}
		while (bResult && (iTotal < iByteLength));
		return iTotal / iSize;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Seek(filePos iOffset, EFileSeekOrigin eSeekOrigin)
{
	LARGE_INTEGER	sOffset;
	DWORD			uiMethod;

	if (!IsOpen())
	{
		return false;
	}

	if (eSeekOrigin == EFSO_SET)
	{
		uiMethod = FILE_BEGIN;
	}
	else if (eSeekOrigin == EFSO_CURRENT)
	{
		uiMethod = FILE_CURRENT;
	}
	else if (eSeekOrigin == EFSO_END)
	{
		uiMethod = FILE_END;
	}
	else
	{
		return false;
	}
	sOffset.QuadPart = iOffset;
	return SetFilePointerEx(GetHandle(this), sOffset, NULL, uiMethod) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CDiskFile::Write(const void* pvBuffer, lsize iSize, lsize iCount)
{
	DWORD	uiWritten;
	bool	bResult;
	lsize	iByteLength;
	lsize	iTotal;
	DWORD	uiPartLength;

	if (IsOpen() && (iSize != 0) && (iCount != 0))
	{
		//One call writes at most 4GB, and may write less than it was asked for.
		iByteLength = iSize * iCount;
		iTotal = 0;
		do
		{
			uiPartLength = (iByteLength - iTotal <= MAX_UINT32) ? (DWORD)(iByteLength - iTotal) : MAX_UINT32;
			bResult = WriteFile(GetHandle(this), RemapSinglePointer(pvBuffer, iTotal), uiPartLength, &uiWritten, NULL) && (uiWritten != 0);
			if (bResult)
			{
				iTotal += uiWritten;
			}
		}
		while (bResult && (iTotal < iByteLength));
		return iTotal / iSize;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CDiskFile::Tell(void)
{
	LARGE_INTEGER	sNone;
	LARGE_INTEGER	sPosition;

	sNone.QuadPart = 0;
	if (IsOpen() && SetFilePointerEx(GetHandle(this), sNone, &sPosition, FILE_CURRENT))
	{
		return sPosition.QuadPart;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::IsOpen(void)
{
	return !IsHandle(this, INVALID_HANDLE_VALUE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CDiskFile::Size(void)
{
	LARGE_INTEGER	sSize;

	if (IsOpen() && GetFileSizeEx(GetHandle(this), &sSize))
	{
		return sSize.QuadPart;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Truncate(filePos iSize)
{
	return Seek(iSize, EFSO_SET) && SetEndOfFile(GetHandle(this));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Flush(void)
{
	if (IsOpen())
	{
		return FlushFileBuffers(GetHandle(this)) != 0;
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CDiskFile::Delete(void)
{
	CFileUtil	cFileUtil;

	if (IsOpen())
	{
		return false;
	}

	return cFileUtil.Delete(mszFilename.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDiskFile::GetFilename(void) const
{
	if (!mszFilename.Empty())
	{
		return mszFilename.Text();
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CDiskFile* DiskFile(const char* szName)
{
	CDiskFile* pcDiskFile;

	pcDiskFile = NewMalloc<CDiskFile>();
	if (pcDiskFile == NULL)
	{
		return NULL;
	}
	pcDiskFile->Init(szName);
	pcDiskFile->mbBasicFileMustFree = true;
	return pcDiskFile;
}

#endif //_WIN32

