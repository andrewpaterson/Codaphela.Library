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
#include "NaiveFile.h"
#include "PointerFunctions.h"
#include "DiskFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNaiveFile::CNaiveFile()
{
	mpvMem = NULL;
	miSize = 0;
	mszFilename._Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNaiveFile* CNaiveFile::Init(void)
{
	mpvMem = NULL;
	miSize = 0;
	mszFilename.Init();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNaiveFile* CNaiveFile::Init(void* pvMem, size iSize)
{
	Init();
	Set(pvMem, iSize);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNaiveFile::Kill(void)
{
	SafeFree(mpvMem);
	KillExceptBuffer();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNaiveFile::KillExceptBuffer(void)
{
	miSize = 0;
	mszFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNaiveFile::Read(const char* szFilename)
{
	CDiskFile*	pcDiskFile;

	if (szFilename)
	{
		mszFilename.Kill();
		mszFilename.Init(szFilename);
		pcDiskFile = DiskFile(szFilename);
		return Read(pcDiskFile);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNaiveFile::Read(CAbstractFile* pcAbstractFile)
{
	CFileBasic	cFile;
	bool		bResult;

	if (pcAbstractFile)
	{
		cFile.Init(pcAbstractFile);
		if (cFile.Open(EFM_Read))
		{
			//The file must fit in memory and be read completely.
			miSize = cFile.Size();
			SafeFree(mpvMem);
			bResult = (miSize >= 0) && ((filePos)(lsize)miSize == miSize);
			if (bResult && (miSize != 0))
			{
				mpvMem = malloc((lsize)miSize);
				bResult = (mpvMem != NULL) && cFile.ReadData(mpvMem, (lsize)miSize);
			}
			cFile.Close();
			cFile.Kill();

			if (!bResult)
			{
				SafeFree(mpvMem);
				miSize = 0;
			}
			return bResult;
		}
		cFile.Kill();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Init and Read together: a file that could not be read is logged, and
// leaves nothing to Kill.
//
//////////////////////////////////////////////////////////////////////////
bool CNaiveFile::InitRead(const char* szFilename)
{
	Init();
	if (Read(szFilename))
	{
		return true;
	}
	Kill();
	return gcLogger.Error2(__METHOD__, " Could not read [", szFilename, "].", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNaiveFile::Write(const char* szFilename)
{
	CFileBasic	cFile;
	bool		bResult;

	if (szFilename == NULL)
	{
		return false;
	}

	mszFilename.Kill();
	mszFilename.Init(szFilename);
	cFile.Init(DiskFile(szFilename));
	bResult = cFile.Open(EFM_Write_Replace);
	if (bResult)
	{
		bResult = cFile.WriteData(mpvMem, (lsize)miSize);
		if (!cFile.Close())
		{
			bResult = false;
		}
	}
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CNaiveFile::Get(void)
{
	return mpvMem;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void* CNaiveFile::Get(int iOffset)
{
	return RemapSinglePointer(mpvMem, iOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNaiveFile::Set(void* pvMem, size iSize)
{
	SafeFree(mpvMem);
	mpvMem = malloc(iSize);
	miSize = iSize;
	memcpy(mpvMem, pvMem, (lsize)miSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CNaiveFile::Size(void)
{
	return miSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
filePos CNaiveFile::Length(void) const
{
	return miSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CNaiveFile::Compare(void* pvOther, size iSize)
{
	if (miSize < (filePos)iSize)
	{
		return -1;
	}
	if (miSize > (filePos)iSize)
	{
		return 1;
	}
	if (iSize == 0)
	{
		return 0;
	}
	if (!pvOther || !mpvMem)
	{
		return -1;
	}

	return memcmp(mpvMem, pvOther, iSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CompareFileToMemory(const char* szFilename, void* pvMem, size iSize)
{
	CNaiveFile	cNaiveFile;
	int			iResult;

	cNaiveFile.Init();
	if (!cNaiveFile.Read(szFilename))
	{
		cNaiveFile.Kill();
		return -1;
	}
	iResult = cNaiveFile.Compare(pvMem, iSize);
	cNaiveFile.Kill();
	return iResult;
}

