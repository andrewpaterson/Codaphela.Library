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
#include "TextFile.h"
#include "DiskFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CTextFile* CTextFile::Init(void)
{
	mcText.Init();
	mszFilename.Init();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextFile::Init(const char* szText)
{
	mcText.Init(szText);
	mszFilename.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextFile::Kill(void)
{
	mcText.Kill();
	KillExceptBuffer();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextFile::KillExceptBuffer(void)
{
	mszFilename.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CNaiveFile's, for a file read as text: the two classes share no base.
bool CTextFile::Read(const char* szFilename)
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
bool CTextFile::Read(CAbstractFile* pcAbstractFile)
{
	CFileBasic	cFile;
	bool		bResult;

	if (!pcAbstractFile)
	{
		return false;
	}

	cFile.Init(pcAbstractFile);
	bResult = Read(&cFile);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The file is left closed, and is still the caller's to kill.
//
//////////////////////////////////////////////////////////////////////////
bool CTextFile::Read(CFileBasic* pcFile)
{
	filePos		iSize;
	bool		bResult;

	if (!pcFile->Open(EFM_Read))
	{
		return false;
	}

	//The file must fit in memory and be read completely.
	iSize = pcFile->Size();
	bResult = (iSize >= 0) && ((filePos)(lsize)iSize == iSize);
	if (bResult)
	{
		mcText.SetLength((lsize)iSize);
		bResult = mcText.Length() == (lsize)iSize;
	}
	if (bResult && (iSize != 0))
	{
		bResult = pcFile->ReadData(mcText.Text(), (lsize)iSize);
	}
	pcFile->Close();
	if (!bResult)
	{
		mcText.Clear();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextFile::Write(const char* szFilename)
{
	CFileBasic	cFile;
	bool		bResult;

	if (szFilename)
	{
		mszFilename.Kill();
		mszFilename.Init(szFilename);
		cFile.Init(DiskFile(szFilename));
		if (cFile.Open(EFM_Write_Replace))
		{
			bResult = cFile.WriteData(mcText.Text(), mcText.Length());
			bResult &= cFile.Close();
			cFile.Kill();
			return bResult;
		}
		cFile.Kill();
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CTextFile::Text(void)
{
	return mcText.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CTextFile::Text(lsize iOffset)
{
	return mcText.Text(iOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextFile::Length(void) const
{
	return mcText.Length();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextFile::PassifyNewlines(void)
{
	mcText.PassifyNewlines();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextFile::Dump(void)
{
	mcText.Dump();
}

