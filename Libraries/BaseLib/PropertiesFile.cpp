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
#include "TextNavigation.h"
#include "TextParser.h"
#include "PropertiesFile.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropertiesFile::Init(const char* szFilename)
{
	mszName.Init(szFilename);
	mcProperties.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropertiesFile::Kill(void)
{
	mcProperties.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CPropertiesFile::Get(const char* szProperty)
{
	return mcProperties.Get(szProperty);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropertiesFile::Set(const char* szProperty, const char* szValue)
{
	mcProperties.Put(szProperty, szValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPropertiesFile::Read(void)
{
	CTextFile		cFile;
	const char*		szText;
	lsize			uiLength;
	lsize			uiStart;
	lsize			uiEnd;
	bool			bRead;

	cFile.Init();
	if (!cFile.Read(mszName.Text()))
	{
		cFile.Kill();
		return false;
	}

	cFile.mcText.PassifyNewlines();

	szText = cFile.mcText.Text();
	uiLength = cFile.mcText.Length();
	bRead = true;
	for (uiStart = 0; uiStart < uiLength; uiStart = uiEnd + 1)
	{
		uiEnd = uiStart;
		while ((uiEnd < uiLength) && (szText[uiEnd] != '\n'))
		{
			uiEnd++;
		}
		if (uiEnd - uiStart < MAX_SIZE)
		{
			ReadLine(&szText[uiStart], (size)(uiEnd - uiStart));
		}
		else
		{
			bRead = false;
		}
	}

	cFile.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// Sets the property a line of the file gives.  A line that isn't a name, or a
// name, '=' and a value, gives none.
//
//////////////////////////////////////////////////////////////////////////
void CPropertiesFile::ReadLine(const char* szLine, size uiLength)
{
	CTextParser		cParser;
	CChars			szProperty;
	CChars			szValue;
	size			iLen;
	const char*		szStart;
	const char*		szEnd;

	cParser.Init(szLine, uiLength);

	//The name is taken from the text, so it can be of any length.
	cParser.SkipWhitespace();
	szStart = cParser.mszParserPos;
	if (cParser.GetIdentifier(NULL, 0, &iLen, false) == TRITRUE)
	{
		szProperty.Init();
		szProperty.Append(szStart, iLen);
		cParser.SkipWhitespace();
		if (cParser.IsOutside())
		{
			mcProperties.Put(szProperty.Text(), "");
		}
		else if (cParser.GetExactCharacter('=', false) == TRITRUE)
		{
			//Only spaces and tabs are skipped before the value: it may start with what is a comment elsewhere.
			szStart = cParser.mszParserPos;
			szEnd = szLine + uiLength;
			while ((szStart < szEnd) && CTextNavigation::IsSpaceOrTab(*szStart))
			{
				szStart++;
			}
			szValue.Init();
			szValue.Append(szStart, (size)(szEnd - szStart));
			mcProperties.Put(szProperty.Text(), szValue.Text());
			szValue.Kill();
		}
		szProperty.Kill();
	}
	cParser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPropertiesFile::Write(void)
{
	CTextFile		cFile;
	char*			szProperty;
	char*			szValue;
	SMapIterator	sIter;
	bool			bResult;

	cFile.Init();

	mcProperties.Pack();
	bResult = mcProperties.StartIteration(&sIter, (void**)&szProperty, NULL, (void**)&szValue, NULL);
	while (bResult)
	{
		cFile.mcText.Append(szProperty);

		if (!StrEmpty(szValue))
		{
			cFile.mcText.Append(" = ");
			cFile.mcText.Append(szValue);
		}
		cFile.mcText.AppendNewLine();
		bResult = mcProperties.Iterate(&sIter, (void**)&szProperty, NULL, (void**)&szValue, NULL);
	}

	if (!cFile.Write(mszName.Text()))
	{
		cFile.Kill();
		return false;
	}
	cFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPropertiesFile::NumProperties(void)
{
	return mcProperties.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropertiesFile::Print(CChars* pszDest)
{
	char*			szProperty;
	char*			szValue;
	SMapIterator	sIter;
	bool			bResult;

	mcProperties.Pack();
	bResult = mcProperties.StartIteration(&sIter, (void**)&szProperty, NULL, (void**)&szValue, NULL);
	while (bResult)
	{
		pszDest->Append(szProperty);

		if (!StrEmpty(szValue))
		{
			pszDest->Append(" = ");
			pszDest->Append(szValue);
		}
		pszDest->AppendNewLine();
		bResult = mcProperties.Iterate(&sIter, (void**)&szProperty, NULL, (void**)&szValue, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropertiesFile::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}

