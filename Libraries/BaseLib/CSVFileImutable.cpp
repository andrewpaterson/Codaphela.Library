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
#include "Numbers.h"
#include "CSVFileImutable.h"
#include "IntegerHelper.h"
#include "PointerRemapper.h"
#include "PointerFunctions.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCSVRowImmutable::Dump(void)
{
	size		i;
	CChars		szString;
	CChars		szLeft;
	char*		pszString;

	szString.Init();
	for (i = 0; i < miUsedElements; i++)
	{
		pszString = Get(i);
		szLeft.Init();
		szLeft.LeftAlign(pszString, ' ', 15);
		szString.Append(szLeft);
		szLeft.Kill();
		if (i != miUsedElements - 1)
		{
			szString.Append("| ");
		}
	}
	szString.AppendNewLine();
	szString.Dump();
	szString.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileImmutable::Init(char cSeparator)
{
	CCSVFile::Init(cSeparator);
	mapsCSVRows.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileImmutable::Kill(void)
{
	size				i;
	SCSVRowImmutable*	psCSVRow;
	size				uiNumElements;

	uiNumElements = mapsCSVRows.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psCSVRow = (SCSVRowImmutable*)mapsCSVRows.GetPtr(i);
		FreeRow(psCSVRow);
	}
	mapsCSVRows.Kill();

	CCSVFile::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCSVRowImmutable* CCSVFileImmutable::AllocateRow(char* szText)
{
	size				iLength;
	char				c;
	size				iNumSeparators;
	SCSVRowImmutable*	psCSVRow;
	size				iTotalSize;
	size				i;
	size				iSize;

	iNumSeparators = 0;

	for (iLength = 0;; iLength++)
	{
		c = szText[iLength];

		//Check for the end of the row.
		if ((c == 0) || (c == '\n') || (c == '\r'))
		{
			break;
		}
		else if (c == mcSeparator)
		{
			iNumSeparators++;
		}
	}

	//Allocate the heading size and the first char*, then the rest of the char pointers (iNumSeparators is the number
	//of fields -1), then allocate the string and lastly the terminating zero.
	iTotalSize = SCSVRowImmutable::TotalSize(iNumSeparators + 1, iLength);
	psCSVRow = (SCSVRowImmutable*)malloc(iTotalSize);
	if (psCSVRow == NULL)
	{
		return NULL;
	}
	psCSVRow->Init(iNumSeparators + 1, iLength);

	iSize = 0;
	for (i = 0;; i++)
	{
		c = szText[i];

		//Check for the end of the row.
		if ((c == 0) || (c == '\n') || (c == '\r'))
		{
			psCSVRow->Add(&szText[i - iSize], iSize);
			iSize = 0;
			break;
		}
		else if (c == mcSeparator)
		{
			psCSVRow->Add(&szText[i - iSize], iSize);
			iSize = 0;
			iNumSeparators++;
		}
		else
		{
			iSize++;
		}
	}

	return psCSVRow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileImmutable::FreeRow(SCSVRowImmutable* psCSVRow)
{
	SafeFree(psCSVRow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFileImmutable::ReadLine(void)
{
	SCSVRowImmutable*	psCSVRow;
	bool				bResult;
	filePos				iFilePos;

	iFilePos = mcFile.GetFilePos();
	bResult = ReadLine(-1, &psCSVRow);
	if (!bResult)
	{
		return false;
	}
	if (!mapsCSVRows.Add(psCSVRow, (int32)iFilePos))
	{
		FreeRow(psCSVRow);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFileImmutable::ReadLine(char* szString, int32 iMaxLength)
{
	return CCSVFile::ReadLine(szString, iMaxLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFileImmutable::ReadLine(filePos iFileOffset, SCSVRowImmutable** ppsCSVRow)
{
	CChars				szLine;
	bool				bResult;
	SCSVRowImmutable*	psCSVRow;

	if (iFileOffset != -1)
	{
		mcFile.Seek(iFileOffset, EFSO_SET);
	}

	//The line, however long, is on the heap; the row is allocated to its size.
	szLine.Init();
	bResult = CCSVFile::ReadLine(&szLine);
	if (bResult)
	{
		psCSVRow = AllocateRow(szLine.Text());
		if (psCSVRow != NULL)
		{
			*ppsCSVRow = psCSVRow;
		}
		else
		{
			bResult = false;
		}
	}
	szLine.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileImmutable::ReadAllLines(void)
{
	bool	bResult;

	do
	{
		bResult = ReadLine();
	}
	while (bResult);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileImmutable::Dump(void)
{
	size				i;
	SCSVRowImmutable*	psCSVRow;
	size				uiNumElements;

	uiNumElements = mapsCSVRows.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psCSVRow = (SCSVRowImmutable*)mapsCSVRows.GetPtr(i);
		psCSVRow->Dump();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCSVFileImmutable::NumRows(void) const
{
	return mapsCSVRows.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCSVRowImmutable* CCSVFileImmutable::Get(size iRowNum)
{
	return (SCSVRowImmutable*)mapsCSVRows.SafeGetPtr(iRowNum);
}

