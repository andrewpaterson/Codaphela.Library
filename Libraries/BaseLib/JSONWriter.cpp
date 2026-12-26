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

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "UTF8.h"
#include "JSONWriter.h"


//U+FFFD, the replacement character, in UTF-8.
#define JSON_REPLACEMENT	"\xEF\xBF\xBD"


static const char	gszJSONHexDigits[] = "0123456789abcdef";


//////////////////////////////////////////////////////////////////////////
//
// What is written is appended to pszDest.
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::Init(CChars* pszDest)
{
	mpszDest = pszDest;
	muiStart = pszDest->Length();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::Kill(void)
{
	mpszDest = NULL;
	muiStart = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// What comes before a value: a comma unless it is the first of its object
// or array (or of the text), and its name.  A string ends with its quote,
// so a text that ends with a bracket or a colon has just started one.
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::StartValue(const char* szName)
{
	char	cLast;

	if (mpszDest->Length() > muiStart)
	{
		cLast = *mpszDest->Text(mpszDest->Length() - 1);
		if ((cLast != '{') && (cLast != '[') && (cLast != ':'))
		{
			mpszDest->Append(',');
		}
	}
	if (szName != NULL)
	{
		AppendString(szName, strlen(szName));
		mpszDest->Append(':');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szText's uiLength bytes in quotes, escaped.
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::AppendString(const char* szText, size uiLength)
{
	CUTF8			cUTF8;
	size			i;
	size			uiCharacter;
	unsigned char	c;

	mpszDest->Append('"');
	for (i = 0; i < uiLength; i += uiCharacter)
	{
		uiCharacter = 1;
		c = (unsigned char)szText[i];
		if ((c == '"') || (c == '\\'))
		{
			mpszDest->Append('\\')->Append((char)c);
		}
		else if (c == '\n')
		{
			mpszDest->Append("\\n");
		}
		else if (c == '\t')
		{
			mpszDest->Append("\\t");
		}
		else if (c < 0x20)
		{
			mpszDest->Append("\\u00")->Append(gszJSONHexDigits[c >> 4])->Append(gszJSONHexDigits[c & 0xF]);
		}
		else if (c < 0x80)
		{
			mpszDest->Append((char)c);
		}
		else
		{
			//Read as one character: it is passed only if it is valid.
			cUTF8.Init((uint8*)&szText[i], uiLength - i);
			cUTF8.GetCodePointUint32();
			if (cUTF8.GetPosition() > 0)
			{
				uiCharacter = cUTF8.GetPosition();
				mpszDest->Append(&szText[i], uiCharacter);
			}
			else
			{
				mpszDest->Append(JSON_REPLACEMENT);
			}
			cUTF8.Kill();
		}
	}
	mpszDest->Append('"');
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::StartObject(const char* szName)
{
	StartValue(szName);
	mpszDest->Append('{');
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::StartArray(const char* szName)
{
	StartValue(szName);
	mpszDest->Append('[');
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::WriteString(const char* szName, const char* szValue)
{
	WriteString(szName, szValue, strlen(szValue));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::WriteString(const char* szName, const char* szValue, size uiLength)
{
	StartValue(szName);
	AppendString(szValue, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::WriteInt(const char* szName, int64 iValue)
{
	StartValue(szName);
	mpszDest->Append(iValue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::WriteBool(const char* szName, bool bValue)
{
	StartValue(szName);
	mpszDest->Append(bValue ? "true" : "false");
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::WriteNull(const char* szName)
{
	StartValue(szName);
	mpszDest->Append("null");
}


//////////////////////////////////////////////////////////////////////////
//
// A value that is JSON already, such as a number read from another
// document.
//
//////////////////////////////////////////////////////////////////////////
void CJSONWriter::WriteWritten(const char* szName, const char* szJSON)
{
	StartValue(szName);
	mpszDest->Append(szJSON);
}


void CJSONWriter::EndObject(void) { mpszDest->Append('}'); }
void CJSONWriter::EndArray(void) { mpszDest->Append(']'); }

