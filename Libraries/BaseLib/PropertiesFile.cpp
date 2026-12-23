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
	CTextParser		cParser;
	size			iLen;
	CChars			szValue;
	CChars			szProperty;
	ETristate		tResult;
	const char*		szStartOfProperty;
	const char*		szStartOfValue;

	cFile.Init();
	if (!cFile.Read(mszName.Text()))
	{
		cFile.Kill();
		return false;
	}

	cFile.mcText.PassifyNewlines();

	cParser.Init(cFile.mcText.Text(), cFile.mcText.Length());

	for (;;)
	{
		szProperty.Init();
		szValue.Init();

		//The name is taken from the text: GetIdentifier would copy it into a buffer whose size it isn't given.
		cParser.SkipWhitespace();
		szStartOfProperty = cParser.mszParserPos;
		tResult = cParser.GetIdentifier(NULL, &iLen, false);
		if (tResult == TRITRUE)
		{
			szProperty.Append(szStartOfProperty, iLen);
		}
		else if (tResult == TRIERROR)
		{
			szProperty.Kill();
			szValue.Kill();
			break;
		}

		tResult = cParser.GetExactCharacter('=');
		if (tResult == TRITRUE)
		{
			cParser.SkipWhitespace();
			szStartOfValue = cParser.mszParserPos;
			tResult = cParser.FindEndOfLine();

			if (tResult == TRITRUE)
			{
				if (szStartOfValue < cParser.mszParserPos)
				{
					szValue.AppendSubString(szStartOfValue, cParser.mszParserPos);
				}
				if (szProperty.Length() > 0)
				{
					mcProperties.Put(szProperty.Text(), szValue.Text());
				}
			}
			else
			{
				szProperty.Kill();
				szValue.Kill();
				break;
			}
		}
		else
		{
			if (szProperty.Length() > 0)
			{
				mcProperties.Put(szProperty.Text(), "");
			}
		}
		szProperty.Kill();
		szValue.Kill();
	}

	cParser.Kill();
	cFile.Kill();
	return true;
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

