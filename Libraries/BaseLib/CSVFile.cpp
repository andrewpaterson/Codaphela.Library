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
#include "IntegerHelper.h"
#include "CSVFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFile::Init(char cSeparator)
{
	mcFile.Init(NULL);
	miFileSize = 0;
	mcSeparator = cSeparator;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFile::Kill(void)
{
	mcFile.Kill();
	miFileSize = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFile::Open(CAbstractFile* pcFile)
{
	mcFile.Init(pcFile);
	mcFile.Open(EFM_Read);
	miFileSize = mcFile.GetFileLength();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCSVFile::Close(void)
{
	mcFile.Close();
}


//////////////////////////////////////////////////////////////////////////
//
// The next line that isn't empty, however long, without its line end.  False at the
// end of the file.
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFile::ReadLine(CChars* pszString)
{
	char	szPart[CSV_FILE_LINE_BUFFER_LENGTH];
	size	uiLength;
	bool	bLineEnd;
	bool	bDoneAnything;

	bDoneAnything = false;
	while (ReadPart(szPart, &uiLength, &bLineEnd))
	{
		if (uiLength != 0)
		{
			pszString->Append(szPart, uiLength);
			bDoneAnything = true;
		}
		if (bLineEnd && bDoneAnything)
		{
			break;
		}
	}
	return bDoneAnything;
}


//////////////////////////////////////////////////////////////////////////
//
// As above into a buffer of iMaxLength.  A line longer than iMaxLength - 1 is cut
// short, the rest of it still read past.
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFile::ReadLine(char* szBuffer, size iMaxLength)
{
	char	szPart[CSV_FILE_LINE_BUFFER_LENGTH];
	size	uiLength;
	size	uiPosition;
	bool	bLineEnd;
	bool	bDoneAnything;

	if (iMaxLength == 0)
	{
		return false;
	}

	bDoneAnything = false;
	uiPosition = 0;
	while (ReadPart(szPart, &uiLength, &bLineEnd))
	{
		if (uiLength != 0)
		{
			bDoneAnything = true;
			if (uiLength > iMaxLength - 1 - uiPosition)
			{
				uiLength = iMaxLength - 1 - uiPosition;
			}
			memcpy(&szBuffer[uiPosition], szPart, uiLength);
			uiPosition += uiLength;
		}
		if (bLineEnd && bDoneAnything)
		{
			break;
		}
	}

	if (!bDoneAnything)
	{
		return false;
	}
	szBuffer[uiPosition] = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As much of the line as CSV_FILE_LINE_BUFFER_LENGTH characters hold, not zero
// terminated.  *pbLineEnd is whether the line ends there, its line end read past.
// False at the end of the file.
//
//////////////////////////////////////////////////////////////////////////
bool CCSVFile::ReadPart(char* szPart, size* puiLength, bool* pbLineEnd)
{
	filePos		iPosition;
	size		uiBytesRead;
	size		uiLength;
	lsize		uiNewLine;

	iPosition = mcFile.GetFilePos();
	//noinspection SupersededCall: ReadData fails when there are fewer bytes than asked for, as at the end of a file.
	uiBytesRead = mcFile.Read(szPart, 1, CSV_FILE_LINE_BUFFER_LENGTH);
	if (uiBytesRead == 0)
	{
		return false;
	}

	uiNewLine = FindFirstByte((uint8*)szPart, '\n', uiBytesRead);
	if (uiNewLine != ARRAY_LARGE_ELEMENT_NOT_FOUND)
	{
		uiLength = (size)uiNewLine;
		mcFile.Seek(iPosition + (filePos)uiLength + 1, EFSO_SET);
		if ((uiLength != 0) && (szPart[uiLength - 1] == '\r'))
		{
			uiLength--;
		}
		*pbLineEnd = true;
	}
	else
	{
		uiLength = uiBytesRead;
		*pbLineEnd = uiBytesRead < CSV_FILE_LINE_BUFFER_LENGTH;
		if (!*pbLineEnd && (szPart[uiLength - 1] == '\r'))
		{
			//Its line feed may be the next character: it is read again with it.
			uiLength--;
			mcFile.Seek(iPosition + (filePos)uiLength, EFSO_SET);
		}
	}
	*puiLength = uiLength;
	return true;
}

