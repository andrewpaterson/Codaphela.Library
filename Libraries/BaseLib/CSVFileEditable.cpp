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
#include "CSVFileEditable.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCSVRowEditable::Init(void)
{
	aszData.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCSVRowEditable::Kill(void)
{
	aszData.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCSVRowEditable::Dump(void)
{
	size		i;
	CChars		szString;
	CChars		szLeft;
	CChars*		pszString;
	size		uiNumElements;

	szString.Init();
	uiNumElements = aszData.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pszString = aszData.Get(i);
		szLeft.Init();
		szLeft.LeftAlign(*pszString, ' ', 15);
		szString.Append(szLeft);
		szLeft.Kill();
		if (i != aszData.NumElements()-1)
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
size SCSVRowEditable::IndexOf(char* szString)
{
	size	i;
	CChars*	pcString;
	size	uiNumElements;

	uiNumElements = aszData.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		pcString = aszData.Get(i);
		if (pcString->Equals(szString))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size SCSVRowEditable::NumCells(void) const
{
	return aszData.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CChars* SCSVRowEditable::Get(size iIndex)
{
	return aszData.Get(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileEditable::Init(char cSeparator)
{
	CCSVFile::Init(cSeparator);
	masCSVRows.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileEditable::Kill(void)
{
	size				i;
	SCSVRowEditable*	psCSVRow;
	size				uiNumElements;

	uiNumElements = masCSVRows.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psCSVRow = masCSVRows.Get(i);
		psCSVRow->Kill();
	}
	masCSVRows.Kill();

	CCSVFile::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFileEditable::ReadLine(void)
{
	SCSVRowEditable*	psCSVRow;
	bool				bResult;

	psCSVRow = masCSVRows.Add();
	if (psCSVRow == NULL)
	{
		return false;
	}
	psCSVRow->Init();

	bResult = ReadLine(-1, psCSVRow);
	if (!bResult)
	{
		psCSVRow->Kill();
		masCSVRows.RemoveTail();
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFileEditable::ReadLine(CChars* pszString)
{
	return CCSVFile::ReadLine(pszString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFileEditable::ReadLine(filePos iFileOffset, SCSVRowEditable* psCSVRow)
{
	CChars	cString;
	bool	bResult;

	if (iFileOffset != -1)
	{
		mcFile.Seek(iFileOffset, EFSO_SET);
	}

	cString.Init();
	bResult = ReadLine(&cString);
	if (bResult)
	{
		cString.Split(&psCSVRow->aszData, mcSeparator);
		cString.Kill();
		return true;
	}
	cString.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFileEditable::ReadAllLines(void)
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
void CCSVFileEditable::Dump(void)
{
	size				i;
	SCSVRowEditable*	psCSVRow;
	size				uiNumElements;

	uiNumElements = masCSVRows.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psCSVRow = masCSVRows.Get(i);
		psCSVRow->Dump();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCSVFileEditable::NumRows(void) const
{
	return masCSVRows.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCSVRowEditable* CCSVFileEditable::Get(size iRowNum)
{
	return masCSVRows.Get(iRowNum);
}

