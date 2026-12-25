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
#include <string.h>
#include "SystemAllocator.h"
#include "GlobalMemory.h"
#include "StringHelper.h"
#include "FileWriter.h"
#include "FileReader.h"
#include "DebugOutput.h"
#include "CharsImmutable.h"
#include "Chars.h"
#include "ErrorTypes.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Init(const char* sz)
{
	Init(sz, &gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Init(const char* sz, CMallocator* pcMalloc)
{
	size	uiLength;

	uiLength = StrLen(sz);

	if (uiLength >= MAX_EMBEDDED_CHARS)
	{
		mbMallocated = true;
		muString.sStringAlloc.pcMalloc = pcMalloc;
		muString.sStringAlloc.szString = (char*)pcMalloc->Malloc(uiLength + 1);
		muString.sStringAlloc.uiLength = uiLength;
		if (muString.sStringAlloc.szString == NULL)
		{
			Init();
			return;
		}
		memcpy(muString.sStringAlloc.szString, sz, uiLength + 1);
	}
	else
	{
		mbMallocated = false;
		memcpy(muString.sz, sz, uiLength + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Init(const char* sz, size uiLength)
{
	Init(sz, uiLength, &gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Init(const char* sz, size uiLength, CMallocator* pcMalloc)
{
	if (uiLength >= MAX_EMBEDDED_CHARS)
	{
		mbMallocated = true;
		muString.sStringAlloc.pcMalloc = pcMalloc;
		muString.sStringAlloc.szString = (char*)pcMalloc->Malloc(uiLength + 1);
		muString.sStringAlloc.uiLength = uiLength;
		if (muString.sStringAlloc.szString == NULL)
		{
			Init();
			return;
		}
		memcpy(muString.sStringAlloc.szString, sz, uiLength);
		muString.sStringAlloc.szString[uiLength] = '\0';
	}
	else
	{
		mbMallocated = false;
		memcpy(muString.sz, sz, uiLength);
		muString.sz[uiLength] = '\0';
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::_Init(void)
{
	//_Init() just exists to make converting from CChars easier.
	Init();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Init(void)
{
	mbMallocated = false;
	memset(muString.sz, 0, MAX_EMBEDDED_CHARS);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::InitLength(size uiLength, CMallocator* pcMalloc)
{
	mbMallocated = true;

	muString.sStringAlloc.pcMalloc = pcMalloc;
	muString.sStringAlloc.szString = (char*)pcMalloc->Malloc(uiLength + 1);
	muString.sStringAlloc.uiLength = uiLength;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::InitLength(size uiLength)
{
	InitLength(uiLength, &gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Kill(void)
{
	if (mbMallocated)
	{
		muString.sStringAlloc.pcMalloc->Free(muString.sStringAlloc.szString);
		mbMallocated = false;
	}
	muString.sz[0] = '\0';
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
char* CCharsImmutable::Text(void)
{
	return (char*)((const CCharsImmutable*)this)->Text();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
const char* CCharsImmutable::Text(void) const
{
	if (mbMallocated)
	{
		return muString.sStringAlloc.szString;
	}
	else
	{
		return muString.sz;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
size CCharsImmutable::Length(void) const
{
	if (mbMallocated)
	{
		return muString.sStringAlloc.uiLength;
	}
	else
	{
		return StrLen(muString.sz);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Set(const char* sz)
{
	CMallocator*	pcMalloc;

	//A text held in the object doesn't say which mallocator it was given.
	pcMalloc = &gcSystemAllocator;
	if (mbMallocated)
	{
		pcMalloc = muString.sStringAlloc.pcMalloc;
		pcMalloc->Free(muString.sStringAlloc.szString);
		mbMallocated = false;
	}

	Init(sz, pcMalloc);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::Empty(void) const
{
	if (Length() == 0)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CCharsImmutable::Dump(void) const
{
	EngineOutput(Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::Equals(const char* szString) const
{
	if (szString)
	{
		if (StringCompare(Text(), szString) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::Equals(const char* szString, size uiLen) const
{
	if (uiLen == Length())
	{
		if (memcmp(Text(), szString, uiLen) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::Equals(CChars* pszString) const
{
	return Equals(pszString->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::EqualsIgnoreCase(const char* szString) const
{
	if (StringInsensitiveCompare(Text(), szString) == 0)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::EqualsIgnoreCase(CChars* pszString) const
{
	return EqualsIgnoreCase(pszString->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: CCharsBase's, for a text that can't change: the two classes share no base.
bool CCharsImmutable::Contains(const char* szString) const
{
	const char*	pc;

	if (!szString)
	{
		return false;
	}

	pc = strstr(Text(), szString);
	if (pc)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::ContainsIgnoreCase(const char* szString) const
{
	const char*	pc;

	pc = StrIStr(Text(), szString);
	if (pc)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::Contains(char c) const
{
	return Find(0, c) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::EndsWith(const char* szString) const
{
	size	uiLen;

	if (szString == NULL)
	{
		return false;
	}

	if (StrEmpty(szString))
	{
		return true;
	}

	uiLen = StrLen(szString);
	if (uiLen > Length())
	{
		return false;
	}

	return SubStringEquals(Length() - uiLen, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::EndsWith(char c) const
{
	size		iLength;

	iLength = Length();
	if (iLength != 0)
	{
		if (Text()[iLength - 1] == c)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::EndsWithIgnoreCase(const char* szString) const
{
	size	uiLen;

	if (szString == NULL)
	{
		return false;
	}

	uiLen = StrLen(szString);
	if (uiLen > Length())
	{
		return false;
	}

	return SubStringEqualsIgnoreCase(Length() - StrLen(szString), szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::StartsWith(const char* szString) const
{
	if (szString == NULL)
	{
		return false;
	}

	return SubStringEquals(0, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::StartsWithIgnoreCase(const char* szString) const
{
	if (szString == NULL)
	{
		return false;
	}

	return SubStringEqualsIgnoreCase(0, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::StartsWith(char c) const
{
	size		iLength;

	iLength = Length();
	if (iLength != 0)
	{
		if (Text()[0] == c)
		{
			return true;
		}
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCharsImmutable::FindFromEnd(const char* szString) const
{
	size iOtherLen;

	iOtherLen = StrLen(szString);
	return FindFromEnd(Length() - iOtherLen, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCharsImmutable::FindFromEnd(size iIndex, const char* szString) const
{
	size	i;

	if (iIndex > Length())
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	i = iIndex + 1;
	do
	{
		i--;
		if (SubStringEquals(i, szString))
		{
			return i;
		}
	}
	while (i != 0);
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCharsImmutable::FindFromEnd(char c) const
{
	if (Length() == 0)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	return FindFromEnd(Length() - 1, c);

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCharsImmutable::FindFromEnd(size iIndex, char c) const
{
	size		i;
	const char*	szText;

	//An index past the end starts at the last character.
	szText = Text();
	i = (iIndex < Length()) ? iIndex + 1 : Length();
	while (i != 0)
	{
		i--;
		if (szText[i] == c)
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
size CCharsImmutable::Find(const char* szString) const
{
	return Find(0, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCharsImmutable::Find(size iIndex, const char* szString) const
{
	size	iOtherLen;
	size	i;
	size	uiLen;
	size	iDiff;

	uiLen = Length();
	if (iIndex > uiLen)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	iOtherLen = StrLen(szString);
	if (iOtherLen > uiLen - iIndex)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	iDiff = uiLen - iOtherLen;
	for (i = iIndex; i <= iDiff; i++)
	{
		if (SubStringEquals(i, szString))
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
size CCharsImmutable::Find(size iIndex, char c) const
{
	size		i;
	size		uiLen;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	for (i = iIndex; i < uiLen; i++)
	{
		if (szText[i] == c)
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
size CCharsImmutable::Find(char c) const
{
	return Find(0, c);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::WriteString(CFileWriter* pcWriter) const
{
	bool	bResult;
	size	iStrLen;

	iStrLen = Length() + 1;
	bResult = pcWriter->WriteSize(iStrLen);
	ReturnOnFalse(bResult);

	//Whether there is a mallocator goes by the length, which is all ReadString has: InitLength allocates a short text too.
	if (iStrLen > MAX_EMBEDDED_CHARS)
	{
		bResult = WriteMallocator(pcWriter, muString.sStringAlloc.pcMalloc);
		ReturnOnFalse(bResult);
	}
	return pcWriter->WriteData(Text(), iStrLen);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::ReadString(CFileReader* pcReader)
{
	size			uiLength;
	bool			bResult;
	CMallocator*	pcMalloc;
	CArrayChar		acText;

	bResult = pcReader->ReadStringLength(&uiLength);
	ReturnOnFalse(bResult);

	pcMalloc = &gcSystemAllocator;
	if (uiLength > MAX_EMBEDDED_CHARS)
	{
		pcMalloc = ReadMallocator(pcReader);
		if (pcMalloc == NULL)
		{
			return false;
		}
	}

	//The length is the file's, and counts the zero at the text's end, which must be there.
	acText.Init();
	bResult = (uiLength != 0) && acText.ReadElements(pcReader, uiLength) && (*acText.Tail() == '\0');
	if (bResult)
	{
		Init(acText.GetData(), uiLength - 1, pcMalloc);
		bResult = Length() == uiLength - 1;
	}
	acText.Kill();
	if (!bResult)
	{
		Init();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::SubStringEquals(size iStart, const char* szString) const
{
	size		i;
	size		j;
	size		uiLen;
	size		iSubLen;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	if (uiLen == 0)
	{
		iSubLen = StrLen(szString);
		if (iSubLen != 0)
		{
			return false;
		}
		else
		{
			return iStart == 0;
		}
	}

	if (iStart >= uiLen)
	{
		return false;
	}

	for (i = iStart, j = 0; i < uiLen; i++, j++)
	{
		if (szString[j] != 0)
		{
			if (szText[i] != szString[j])
			{
				return false;
			}
		}
		else
		{
			break;
		}
	}

	//The text ran out first: szString is longer than what's left of it.
	return szString[j] == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCharsImmutable::SubStringEqualsIgnoreCase(size iStart, const char* szString) const
{
	size	i;
	size	j;
	size	uiLen;
	size	c1;
	size	c2;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	for (i = iStart, j = 0; i < uiLen; i++, j++)
	{
		if (szString[j] != 0)
		{
			c1 = ToLower(szText[i]);
			c2 = ToLower(szString[j]);
			if (c1 != c2)
			{
				return false;
			}
		}
		else
		{
			break;
		}
	}

	//The text ran out first: szString is longer than what's left of it.
	return szString[j] == 0;
}

