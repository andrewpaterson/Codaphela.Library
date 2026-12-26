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
#include <ctype.h>
#include <math.h>
#include "PointerFunctions.h"
#include "DataTypes.h"
#include "EscapeCodes.h"
#include "ArrayElementNotFound.h"
#include "Memory32.h"
#include "StringHelper.h"


//StringHasAt and StringHasAtIgnoreCase are called at every place a text is looked for in another, so a copy in each
//caller is quicker.  On the 65C64 it made a program that looks for texts up to 2KB bigger for no fewer cycles.
#if defined(__LIBC65__) && !defined(__W65C816__)
#define STRING_HAS_AT_INLINE	NO_INLINE
#else
#define STRING_HAS_AT_INLINE
#endif // __LIBC65__ && !__W65C816__


char	gszDigits[17] = { "0123456789abcdef" };
char	gszEmptyString[4] = { '\0', '\0', '\0', '\0' };


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each comparison looks for NULL itself, to be one call.
int StringCompare(const char* sz1, const char* sz2)
{
	int	s1;
	int	s2;

	if ((sz1 == NULL) && (sz2 == NULL))
	{
		return 0;
	}

	if (sz1 == NULL)
	{
		return -1;
	}
	if (sz2 == NULL)
	{
		return 1;
	}

	do
	{
		s1 = *sz1++;
		s2 = *sz2++;
		if (s1 == 0)
			break;
	}
	while (s1 == s2);

	return (s1 < s2) ? -1 : (s1 > s2);
}


////////////////////////////////////////////////////////////////////////////////////
//
// How szText is one of a list's texts (FindStringIn's eMatch).
//
////////////////////////////////////////////////////////////////////////////////////
enum EStringListMatch
{
	SLM_Same,
	SLM_SameIgnoringCase,
	SLM_Prefix,
	SLM_Suffix,
};


////////////////////////////////////////////////////////////////////////////////////
//
// The index of the first text of a list that szText (its first uiLength
// characters) is, starts with or ends with, or ARRAY_ELEMENT_NOT_FOUND.
// The texts are uiStride bytes apart from pszFirst on (a list of texts'
// is a pointer's size; a table's is its struct's), uiCount of them with
// the NULLs passed over, or to the first NULL (STRING_LIST_TO_NULL).
//
////////////////////////////////////////////////////////////////////////////////////
static size FindStringIn(const char* szText, size uiLength, const char* const* pszFirst, size uiStride, size uiCount, EStringListMatch eMatch)
{
	size				i;
	const char*			szEntry;
	size				uiEntry;
	bool				bFound;

	if (szText == NULL)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	for (i = 0; i < uiCount; i++)
	{
		szEntry = *(const char* const*)((const char*)pszFirst + (i * uiStride));
		if (szEntry == NULL)
		{
			if (uiCount == STRING_LIST_TO_NULL)
			{
				break;
			}
			continue;
		}

		uiEntry = StrLen(szEntry);
		if (eMatch == SLM_Same)
		{
			bFound = (uiEntry == uiLength) && (memcmp(szEntry, szText, uiLength) == 0);
		}
		else if (eMatch == SLM_SameIgnoringCase)
		{
			bFound = (uiEntry == uiLength) && (MemICmp(szEntry, szText, uiLength) == 0);
		}
		else if (eMatch == SLM_Prefix)
		{
			bFound = (uiEntry <= uiLength) && (memcmp(szEntry, szText, uiEntry) == 0);
		}
		else
		{
			bFound = (uiEntry <= uiLength) && (memcmp(szEntry, szText + (uiLength - uiEntry), uiEntry) == 0);
		}
		if (bFound)
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


////////////////////////////////////////////////////////////////////////////////////
//
// Which of a list's texts szText is.
//
////////////////////////////////////////////////////////////////////////////////////
size FindStringInList(const char* szText, const char* const* aszList, size uiCount)
{
	return FindStringIn(szText, szText ? StrLen(szText) : 0, aszList, sizeof(const char*), uiCount, SLM_Same);
}


////////////////////////////////////////////////////////////////////////////////////
//
// Which of a list's texts szText's first uiLength characters are.
//
////////////////////////////////////////////////////////////////////////////////////
size FindStringInList(const char* szText, size uiLength, const char* const* aszList, size uiCount)
{
	return FindStringIn(szText, uiLength, aszList, sizeof(const char*), uiCount, SLM_Same);
}


////////////////////////////////////////////////////////////////////////////////////
//
// Which of a list's texts szText is, whatever the case of its letters.
//
////////////////////////////////////////////////////////////////////////////////////
size FindStringInListIgnoreCase(const char* szText, const char* const* aszList, size uiCount)
{
	return FindStringIn(szText, szText ? StrLen(szText) : 0, aszList, sizeof(const char*), uiCount, SLM_SameIgnoringCase);
}


////////////////////////////////////////////////////////////////////////////////////
//
// The first of a list's texts that szText starts with.
//
////////////////////////////////////////////////////////////////////////////////////
size FindPrefixInList(const char* szText, const char* const* aszList, size uiCount)
{
	return FindStringIn(szText, szText ? StrLen(szText) : 0, aszList, sizeof(const char*), uiCount, SLM_Prefix);
}


////////////////////////////////////////////////////////////////////////////////////
//
// Whether szText has szWord as a whole word: no name's character just
// before or after it ("virtual", not in "virtualScale").  An empty word
// is never found.
//
////////////////////////////////////////////////////////////////////////////////////
bool ContainsWholeWord(const char* szText, const char* szWord)
{
	const char*	szAt;
	size		uiLength;

	uiLength = strlen(szWord);
	if (uiLength == 0)
	{
		return false;
	}
	for (szAt = strstr(szText, szWord); szAt != NULL; szAt = strstr(szAt + 1, szWord))
	{
		if (((szAt == szText) || !IsAsciiNameCharacter(szAt[-1])) && !IsAsciiNameCharacter(szAt[uiLength]))
		{
			return true;
		}
	}
	return false;
}


////////////////////////////////////////////////////////////////////////////////////
//
// Whether szText starts with szWord as a whole word ("operator" in
// "operator+" and "operator int", not in "operatorTwice").  An empty word
// is never found.
//
////////////////////////////////////////////////////////////////////////////////////
bool StartsWithWholeWord(const char* szText, const char* szWord)
{
	size	uiLength;

	uiLength = strlen(szWord);
	return (uiLength > 0) && (strncmp(szText, szWord, uiLength) == 0) && !IsAsciiNameCharacter(szText[uiLength]);
}


////////////////////////////////////////////////////////////////////////////////////
//
// Whether szText starts with szStart (always, for an empty szStart).
//
////////////////////////////////////////////////////////////////////////////////////
bool StringStartsWith(const char* szText, const char* szStart)
{
	return strncmp(szText, szStart, strlen(szStart)) == 0;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
template<class COUNT>
STRING_HAS_AT_INLINE bool StringHasAt(const char* szText, COUNT uiLength, COUNT iStart, const char* szString)
{
	COUNT	i;
	COUNT	j;

	if (iStart >= uiLength)
	{
		return (iStart == 0) && (szString[0] == 0);
	}

	for (i = iStart, j = 0; szString[j] != 0; i++, j++)
	{
		if ((i >= uiLength) || (szText[i] != szString[j]))
		{
			return false;
		}
	}
	return true;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
template<class COUNT>
STRING_HAS_AT_INLINE bool StringHasAtIgnoreCase(const char* szText, COUNT uiLength, COUNT iStart, const char* szString)
{
	COUNT	i;
	COUNT	j;

	for (i = iStart, j = 0; szString[j] != 0; i++, j++)
	{
		if ((i >= uiLength) || (ToLower(szText[i]) != ToLower(szString[j])))
		{
			return false;
		}
	}
	return true;
}


//Every type of count there is.
template bool StringHasAt<size>(const char* szText, size uiLength, size iStart, const char* szString);
template bool StringHasAtIgnoreCase<size>(const char* szText, size uiLength, size iStart, const char* szString);
#ifndef SIZE_IS_LSIZE
template bool StringHasAt<lsize>(const char* szText, lsize uiLength, lsize iStart, const char* szString);
template bool StringHasAtIgnoreCase<lsize>(const char* szText, lsize uiLength, lsize iStart, const char* szString);
#endif // SIZE_IS_LSIZE


////////////////////////////////////////////////////////////////////////////////////
//
// The prefix is counted first, so the bytes it has aren't counted again in the suffix.
//
////////////////////////////////////////////////////////////////////////////////////
void FindCommonEnds(const char* sz1, size uiLength1, const char* sz2, size uiLength2, size* puiPrefix, size* puiSuffix)
{
	size	uiPrefix;
	size	uiSuffix;

	uiPrefix = 0;
	while ((uiPrefix < uiLength1) && (uiPrefix < uiLength2) && (sz1[uiPrefix] == sz2[uiPrefix]))
	{
		uiPrefix++;
	}
	uiSuffix = 0;
	while ((uiSuffix < uiLength1 - uiPrefix) && (uiSuffix < uiLength2 - uiPrefix) && (sz1[uiLength1 - 1 - uiSuffix] == sz2[uiLength2 - 1 - uiSuffix]))
	{
		uiSuffix++;
	}
	*puiPrefix = uiPrefix;
	*puiSuffix = uiSuffix;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
void FindLineColumn(const char* szText, size uiAt, size* puiLine, size* puiColumn)
{
	size	uiLine;
	size	uiLineStart;
	size	i;

	uiLine = 0;
	uiLineStart = 0;
	for (i = 0; (i < uiAt) && (szText[i] != '\0'); i++)
	{
		if (szText[i] == '\n')
		{
			uiLine++;
			uiLineStart = i + 1;
		}
	}
	*puiLine = uiLine;
	*puiColumn = i - uiLineStart;
}


////////////////////////////////////////////////////////////////////////////////////
//
// The first of a list's texts that szText ends with.
//
////////////////////////////////////////////////////////////////////////////////////
size FindSuffixInList(const char* szText, const char* const* aszList, size uiCount)
{
	return FindStringIn(szText, szText ? StrLen(szText) : 0, aszList, sizeof(const char*), uiCount, SLM_Suffix);
}


////////////////////////////////////////////////////////////////////////////////////
//
// Which row of a table has szText as its text: pszFirst is the first row's
// text field and uiStride a row's size.
//
////////////////////////////////////////////////////////////////////////////////////
size FindStringInTable(const char* szText, const char* const* pszFirst, size uiStride, size uiCount)
{
	return FindStringIn(szText, szText ? StrLen(szText) : 0, pszFirst, uiStride, uiCount, SLM_Same);
}


////////////////////////////////////////////////////////////////////////////////////
//
// Which row of a table has szText's first uiLength characters as its text.
//
////////////////////////////////////////////////////////////////////////////////////
size FindStringInTable(const char* szText, size uiLength, const char* const* pszFirst, size uiStride, size uiCount)
{
	return FindStringIn(szText, uiLength, pszFirst, uiStride, uiCount, SLM_Same);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each comparison looks for NULL itself, to be one call.
int StringInsensitiveCompare(const char* sz1, const char* sz2)
{
	int	s1;
	int	s2;

	if ((sz1 == NULL) && (sz2 == NULL))
	{
		return 0;
	}

	if (sz1 == NULL)
	{
		return -1;
	}
	if (sz2 == NULL)
	{
		return 1;
	}

	do
	{
		s1 = *sz1++;
		s2 = *sz2++;
		if (s1 == 0)
			break;
		s1 = ToLower(s1);
		s2 = ToLower(s2);
	}
	while (s1 == s2);

	return (s1 < s2) ? -1 : (s1 > s2);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each comparison looks for NULL itself, to be one call.
int MemICmp(const void* pv1, const void* pv2, size iLength)
{
	size	i;
	uint8	c1;
	uint8	c2;

	if ((pv1 == NULL) && (pv2 == NULL))
	{
		return 0;
	}

	if (pv1 == NULL)
	{
		return -1;
	}
	if (pv2 == NULL)
	{
		return 1;
	}


	if (iLength == 0)
	{
		return 0;
	}

	for (i = 0; i < iLength; i++)
	{
		c1 = (uint8)ToLower(((char*)pv1)[i]);
		c2 = (uint8)ToLower(((char*)pv2)[i]);

		if (c1 != c2)
		{
			return (c1 < c2) ? -1 : 1;
		}
	}

	return 0;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
int MemCmp(const void* pv1, size iLen1, const void* pv2, size iLen2)
{
	size	iSize;
	int		iResult;

	iSize = iLen1;
	if (iSize == iLen2)
	{
		iResult = memcmp(pv1, pv2, iSize);
	}
	else if (iSize < iLen2)
	{
		iResult = memcmp(pv1, pv2, iSize);
		if (iResult == 0)
		{
			iResult = -1;
		}
	}
	else
	{
		iSize = iLen2;
		iResult = memcmp(pv1, pv2, iSize);
		if (iResult == 0)
		{
			iResult = 1;
		}
	}

	if (iResult < -1)
	{
		iResult = -1;
	}
	else if (iResult > 1)
	{
		iResult = 1;
	}
	return iResult;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
#ifndef __W65C816__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MemSwp(const void* pv1, const void* pv2, lsize uiLength) noexcept
{
	lsize	i;
	lsize	iIntLength;
	int		iTemp;
	lsize	iRemainder;
	char	cTemp;
	lsize	iCharIndex;

	iIntLength = uiLength / sizeof(int);
	iRemainder = uiLength % sizeof(int);
	for (i = 0; i < iIntLength; i++)
	{
		iTemp = ((int*)pv1)[i];
		((int*)pv1)[i] = ((int*)pv2)[i];
		((int*)pv2)[i] = iTemp;
	}

	iCharIndex = iIntLength * sizeof(int);
	for (i = 0; i < iRemainder; i++)
	{
		cTemp = ((char*)pv1)[iCharIndex + i];
		((char*)pv1)[iCharIndex + i] = ((char*)pv2)[iCharIndex + i];
		((char*)pv2)[iCharIndex + i] = cTemp;
	}
}
#endif // __W65C816__ (Libc65's stringW65C816.asm and stringW65C816_16.asm have it)


//////////////////////////////////////////////////////////////////////////
//
// uiValue's digits in iBase (2 to 16), after a '-' if bNegative, in
// szDest: truncated to iDestLength (its end included), the most
// significant digits kept, as StrCpySafe truncates.  A base that can't be
// is an empty string.
//
//////////////////////////////////////////////////////////////////////////
template<class U>
static char* UnsignedToString(char* szDest, size iDestLength, U uiValue, bool bNegative, uint16 uiBase)
{
	char	szDigits[sizeof(U) * 8 + 2];  //Base 2's digits, a sign and the end.
	size	iPos;

	if ((uiBase < 2) || (uiBase > 16))
	{
		return StrCpySafe(szDest, "", iDestLength);
	}

	iPos = sizeof(szDigits) - 1;
	szDigits[iPos] = '\0';
	do
	{
		iPos--;
		szDigits[iPos] = gszDigits[uiValue % uiBase];
		uiValue /= uiBase;
	}
	while (uiValue != 0);
	if (bNegative)
	{
		iPos--;
		szDigits[iPos] = '-';
	}
	return StrCpySafe(szDest, &szDigits[iPos], iDestLength);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* ByteToString(char* szDest, size iDestLength, int8 iValue, uint16 uiBase)
{
	return ShortToString(szDest, iDestLength, (int16)iValue, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* ByteToString(char* szDest, size iDestLength, uint8 uiValue, uint16 uiBase)
{
	return ShortToString(szDest, iDestLength, (uint16)uiValue, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* ShortToString(char* szDest, size iDestLength, int16 iValue, uint16 uiBase)
{
	if (uiBase != 10)
	{
		return ShortToString(szDest, iDestLength, (uint16)iValue, uiBase);
	}
	return UnsignedToString(szDest, iDestLength, (iValue < 0) ? (uint16)(0 - (uint16)iValue) : (uint16)iValue, iValue < 0, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* ShortToString(char* szDest, size iDestLength, uint16 uiValue, uint16 uiBase)
{
	return UnsignedToString(szDest, iDestLength, uiValue, false, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* IntToString(char* szDest, size iDestLength, int32 iValue, uint16 uiBase)
{
	if (uiBase != 10)
	{
		return IntToString(szDest, iDestLength, (uint32)iValue, uiBase);
	}
	return UnsignedToString(szDest, iDestLength, (iValue < 0) ? (uint32)0 - (uint32)iValue : (uint32)iValue, iValue < 0, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* IntToString(char* szDest, size iDestLength, uint32 uiValue, uint16 uiBase)
{
	return UnsignedToString(szDest, iDestLength, uiValue, false, uiBase);
}


#ifdef __W65C816__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToString(char* szDest, size iDestLength, int16 iValue, uint16 iBase)
{
	return IntToString(szDest, iDestLength, (int32)iValue, iBase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* IntToString(char* szDest, size iDestLength, uint16 iValue, uint16 iBase)
{
	return IntToString(szDest, iDestLength, (uint32)iValue, iBase);
}
#endif // __W65C816__


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* SizeToString(char* szDest, size iDestLength, size iValue, uint16 uiBase)
{
	if (sizeof(size) == 2)
	{
		return ShortToString(szDest, iDestLength, (uint16)iValue, uiBase);
	}
	else if (sizeof(size) == 4)
	{
		return IntToString(szDest, iDestLength, (uint32)iValue, uiBase);
	}
	else if (sizeof(size) == 8)
	{
		return LongToString(szDest, iDestLength, (uint64)iValue, uiBase);
	}
	return NULL;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* LongToString(char* szDest, size iDestLength, uint64 ulliValue, uint16 uiBase)
{
	return UnsignedToString(szDest, iDestLength, ulliValue, false, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* LongToString(char* szDest, size iDestLength, int64 lliValue, uint16 uiBase)
{
	if (uiBase != 10)
	{
		return LongToString(szDest, iDestLength, (uint64)lliValue, uiBase);
	}
	return UnsignedToString(szDest, iDestLength, (lliValue < 0) ? (uint64)0 - (uint64)lliValue : (uint64)lliValue, lliValue < 0, uiBase);
}


////////////////////////////////////////////////////////////////////////////////////
//
// MemICmp for more bytes than a size counts, a natural run at a time.
//
////////////////////////////////////////////////////////////////////////////////////
int MemICmpLarge(const void* pv1, const void* pv2, lsize iLength)
{
	size	iRun;
	int		iResult;

	if ((pv1 == NULL) || (pv2 == NULL))
	{
		return MemICmp(pv1, pv2, 0);
	}

	do
	{
		iRun = (iLength > 0x8000) ? 0x8000 : (size)iLength;
		iResult = MemICmp(pv1, pv2, iRun);
		if (iResult != 0)
		{
			return iResult;
		}
		pv1 = &((const uint8*)pv1)[iRun];
		pv2 = &((const uint8*)pv2)[iRun];
		iLength -= iRun;
	}
	while (iLength != 0);
	return 0;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* StrRev(char* szString, size iLength)
{
	size	i;
	size	j;
	char	c;

	if (iLength <= 1)
	{
		return szString;
	}


	for (i = 0, j = iLength - 1; i < iLength / 2; i++, j--)
	{
		c = szString[j];
		szString[j] = szString[i];
		szString[i] = c;
	}
	return szString;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
char* StrRev(char* szString)
{
	size iLength;

	iLength = StrLen(szString);
	return StrRev(szString, iLength);
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
const char* StrIStr(const char* sz1, const char* sz2)
{
	lsize	iS1Len;
	lsize	iS2Len;
	lsize	iSearchCount;
	lsize	i;

	if ((sz1 == NULL) || (sz2 == NULL))
	{
		return NULL;
	}

	iS1Len = strlen32(sz1);
	iS2Len = strlen32(sz2);

	if (iS2Len == 0)
	{
		//As strstr.
		return sz1;
	}

	if (iS2Len > iS1Len)
	{
		//If the SearchFor string is longer than the string we're searching in then we can't find it.
		return NULL;
	}

	iSearchCount = iS1Len - iS2Len;

	for (i = 0; i <= iSearchCount; i++)
	{
		if (MemICmpLarge(sz2, &sz1[i], iS2Len) == 0)
		{
			return &sz1[i];
		}
	}
	return NULL;
}


////////////////////////////////////////////////////////////////////////////////////
//
//
////////////////////////////////////////////////////////////////////////////////////
const char* FindChar(const char* szString, char c, bool bReverse)
{
	lsize	iLen;
	lsize	i;

	if (szString)
	{
		if (bReverse)
		{
			iLen = strlen32(szString);
			if (iLen == 0)
			{
				return NULL;
			}

			i = iLen;
			do
			{
				i--;
				if (szString[i] == c)
				{
					return &szString[i];
				}
			}
			while (i != 0);
		}
		else
		{
			//Forwards stops at the first c without measuring the string first (a search per line of a long text
			//would go over the rest of the text each time).
			for (; *szString != '\0'; szString++)
			{
				if (*szString == c)
				{
					return szString;
				}
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size FindCharIndex(char chr, const char* str, size index)
{
	size i;

	i = 0;
	str = &str[index];
	while (str[i] != '\0')
	{
		if (str[i] == chr)
		{
			return i;
		}
		i++;
	}

	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// A blank is a space or a tab.
//
//////////////////////////////////////////////////////////////////////////
const char* SkipBlanks(const char* szString)
{
	while ((*szString == ' ') || (*szString == '\t'))
	{
		szString++;
	}
	return szString;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size SkipBlanks(const char* szString, size uiPos, size uiEnd)
{
	while ((uiPos < uiEnd) && ((szString[uiPos] == ' ') || (szString[uiPos] == '\t')))
	{
		uiPos++;
	}
	return uiPos;
}


//////////////////////////////////////////////////////////////////////////
//
// The index after the last character before uiPos that isn't a blank,
// uiStart if there is none from uiStart: the end of a line's text
// without its trailing blanks.
//
//////////////////////////////////////////////////////////////////////////
size SkipBlanksBack(const char* szString, size uiPos, size uiStart)
{
	while ((uiPos > uiStart) && ((szString[uiPos - 1] == ' ') || (szString[uiPos - 1] == '\t')))
	{
		uiPos--;
	}
	return uiPos;
}


//////////////////////////////////////////////////////////////////////////
//
// No sign and no check for overflow: the digits' value, wrapped as a
// size wraps.
//
//////////////////////////////////////////////////////////////////////////
const char* ReadDecimal(const char* szString, size* puiValue)
{
	size	uiValue;

	uiValue = 0;
	while ((*szString >= '0') && (*szString <= '9'))
	{
		uiValue = uiValue * 10 + (size)(*szString - '0');
		szString++;
	}
	*puiValue = uiValue;
	return szString;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size ReadDecimal(const char* szString, size uiPos, size uiEnd, size* puiValue)
{
	size	uiValue;

	uiValue = 0;
	while ((uiPos < uiEnd) && (szString[uiPos] >= '0') && (szString[uiPos] <= '9'))
	{
		uiValue = uiValue * 10 + (size)(szString[uiPos] - '0');
		uiPos++;
	}
	*puiValue = uiValue;
	return uiPos;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void StrCpySafeStripSurroundingSpaces(char* szDest, char* szSource, size uiMaxLength)
{
	lsize	uiSourceLength;
	lsize	uiLeadSpaces;
	lsize	uiLastChar;
	lsize	i;
	char*	szFirstCharOfDest;

	uiLeadSpaces = 0;
	uiLastChar = 0;
	szFirstCharOfDest = szDest;

	uiSourceLength = strlen32(szSource);

	for (i = 0; i < uiSourceLength && szSource[i] == ' '; i++)
	{
		uiLeadSpaces++;
	}

	if (uiSourceLength == uiLeadSpaces)
	{
		*szDest = '\0';
		return;
	}

	uiLastChar = uiSourceLength;
	do	uiLastChar--;
	while (uiLastChar != 0 && (szSource[uiLastChar] == ' '));

	for (i = uiLeadSpaces; i <= uiLastChar; i++)
	{
		*szDest++ = szSource[i];
		if (!uiMaxLength--)
		{
			*szFirstCharOfDest = '\0';
			return;
		}
	}

	*szDest = '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* StrCpySafe(char* szDest, const char* szSource, size iDestLength, size* piSourceLength)
{
	size iLen;

	iLen = StrLen(szSource);
	SafeAssign(piSourceLength, iLen);

	if (iDestLength == 0)
	{
		return szDest;
	}

	if (iLen >= iDestLength)
	{
		iLen = iDestLength - 1;
	}
	memcpy(szDest, szSource, iLen);
	szDest[iLen] = 0;

	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* StrCatSafe(char* szDest, const char* szSource, size iDestLength, size* piSourceLength)
{
	size	iLen;
	char*	pcEnd;
	size	iDestLen;
	size	iRemaining;

	iLen = StrLen(szSource);
	SafeAssign(piSourceLength, iLen);

	if (iDestLength == 0)
	{
		return szDest;
	}

	pcEnd = (char*)memchr(szDest, 0, iDestLength);
	if (pcEnd == NULL)
	{
		szDest[iDestLength - 1] = 0;
		return szDest;
	}

	iDestLen = pcEnd - szDest;
	iRemaining = iDestLength - iDestLen;
	if (iLen >= iRemaining)
	{
		iLen = iRemaining - 1;
	}
	memcpy(pcEnd, szSource, iLen);
	pcEnd[iLen] = 0;

	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ToLower(char* szString)
{
	lsize	iLen;
	lsize	i;

	if (szString)
	{
		iLen = strlen32(szString);
		for (i = 0; i < iLen; i++)
		{
			szString[i] = ToLower(szString[i]);
		}
	}
	return szString;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* ToUpper(char* szString)
{
	lsize	iLen;
	lsize	i;

	if (szString)
	{
		iLen = strlen32(szString);
		for (i = 0; i < iLen; i++)
		{
			szString[i] = ToUpper(szString[i]);
		}
	}
	return szString;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char ToLower(char c)
{
	if ((c >= 'A') && (c <= 'Z'))
	{
		return c + 'a' - 'A';
	}
	return c;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char ToUpper(char c)
{
	if ((c >= 'a') && (c <= 'z'))
	{
		return c + 'A' - 'a';
	}
	return c;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size StrPrintable(const char* szString)
{
	size	i;
	uint8	c;
	size	iPrintable;

	if (StrEmpty(szString))
	{
		return 0;
	}

	iPrintable = 0;
	for (i = 0; ; i++)
	{
		c = szString[i];
		if ((c >= 32) && (c <= 126))
		{
			iPrintable++;
		}
		else if (c == '\0')
		{
			break;
		}
	}

	return iPrintable;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size StrPrintable(const char* szString, size iLength)
{
	size	i;
	uint8	c;
	size	iPrintable;

	iPrintable = 0;
	for (i = 0; i < iLength; i++)
	{
		c = szString[i];
		if ((c >= 32) && (c <= 126))
		{
			iPrintable++;
		}
	}

	return iPrintable;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size StrLen(const char* szString)
{
	size_t	uiLength;

	//On the W65C816 size is size_t, and strlen is MAX_SIZE when szString is that long or longer.
	uiLength = strlen(szString);
	return (uiLength >= MAX_SIZE) ? MAX_SIZE : (size)uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size StrLen(const char* szString, const char* szLastCharInclusive)
{
	if (szLastCharInclusive)
	{
		if (szLastCharInclusive < szString)
		{
			return 0;
		}
		return (size)(szLastCharInclusive - szString + 1);
	}
	else
	{
		return StrLen(szString);
	}

}


//////////////////////////////////////////////////////////////////////////
//
//////////////////////////////////////////////////////////////////////////
//
// Whether the uiSize bytes are a text and its zero: the last is zero and
// none before it is.
//
//////////////////////////////////////////////////////////////////////////
bool StrFills(const char* szString, size uiSize)
{
	return (uiSize != 0) && (memchr(szString, 0, uiSize) == &szString[uiSize - 1]);
}


//
//////////////////////////////////////////////////////////////////////////
bool StrEmpty(const char* szString)
{
	if (szString)
	{
		return *szString == 0;
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What goes before item uiIndex of a list of uiCount written as English
// writes one, "a, b and c": nothing before the first, " and " before the
// last, ", " before the others.  For a list whose items are made as they
// are appended; CArrayChars::Join joins a whole array so.
//
//////////////////////////////////////////////////////////////////////////
const char* GetListSeparator(size uiIndex, size uiCount)
{
	if (uiIndex == 0)
	{
		return "";
	}
	return (uiIndex + 1 == uiCount) ? " and " : ", ";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* NullToEmpty(const char* szString)
{
	if (szString == NULL)
	{
		return gszEmptyString;
	}
	else
	{
		return (char*)szString;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* StrCpy(char* szDest, const char* szString, const char* szLastCharInclusive)
{
	size	uiLength;

	uiLength = StrLen(szString, szLastCharInclusive);
	memcpy(szDest, szString, uiLength);
	szDest[uiLength] = '\0';

	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char GetHexChar(size ui4Bit)
{
	if (ui4Bit < 10)
	{
		return '0' + (char)ui4Bit;
	}
	else if (ui4Bit < 16)
	{
		return 'a' + (char)ui4Bit - 10;
	}
	else
	{
		return '?';
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A hexadecimal digit's value, in either case: MAX_SIZE for a character
// that isn't one.
//
//////////////////////////////////////////////////////////////////////////
size GetCharHex(char cHexChar)
{
	if (cHexChar >= '0' && cHexChar <= '9')
	{
		return cHexChar - '0';
	}
	else if (cHexChar >= 'a' && cHexChar <= 'f')
	{
		return cHexChar - 'a' + 10;
	}
	else if (cHexChar >= 'A' && cHexChar <= 'F')
	{
		return cHexChar - 'A' + 10;
	}
	else
	{
		return MAX_SIZE;
	}
}


#define INCREMENT_INDEX_BREAK_ON_MAX(INDEX, MAX) INDEX++; if (INDEX == MAX) { break; }
#define INDEX_RETURN_ON_MAX(INDEX, MAX, DEST) if (INDEX >= MAX) { DEST[iDestLength - 1] = '\0';  return DEST; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, uint8* puiMem, size iByteCount)
{
	size	iIndex;
	uint8	iBit;
	size	i;
	size	iByte;
	size	iBitIndex;
	uint8	iBitMask;
	bool	bAppendedSpace;

	if ((iDestLength == 0) || (iByteCount > 16))
	{
		return szDest;
	}

	iIndex = 0;
	iByte = iByteCount - 1;
	iBitIndex = 0;
	iBitMask = 0x80;
	for (i = 0; i < iDestLength; i++)
	{
		iBit = iBitMask & puiMem[iByte];
		if (iBit)
		{
			szDest[iIndex] = '1';
			INCREMENT_INDEX_BREAK_ON_MAX(iIndex, iDestLength);
		}
		else
		{
			szDest[iIndex] = '0';
			INCREMENT_INDEX_BREAK_ON_MAX(iIndex, iDestLength);
		}

		iBitIndex++;
		iBitMask >>= 1;
		bAppendedSpace = false;
		if (iBitIndex == 8)
		{
			iBitMask = 0x80;
			iBitIndex = 0;
			iByte--;
			szDest[iIndex] = ' ';
			bAppendedSpace = true;
			INCREMENT_INDEX_BREAK_ON_MAX(iIndex, iDestLength);

			if (iByte == ARRAY_ELEMENT_NOT_FOUND)
			{
				break;
			}
		}
	}


	if ((iIndex == iDestLength) || (bAppendedSpace))
	{
		iIndex--;
	}
	szDest[iIndex] = '\0';

	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, int32 iFlags)
{
	return FlagsToString(szDest, iDestLength, (uint8*)&iFlags, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, int16 iFlags)
{
	return FlagsToString(szDest, iDestLength, (uint8*)&iFlags, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, int8 iFlags)
{
	return FlagsToString(szDest, iDestLength, (uint8*)&iFlags, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, uint32 uiFlags)
{
	return FlagsToString(szDest, iDestLength, (uint8*)&uiFlags, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, uint16 uiFlags)
{
	return FlagsToString(szDest, iDestLength, (uint8*)&uiFlags, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FlagsToString(char* szDest, size iDestLength, uint8 uiFlags)
{
	return FlagsToString(szDest, iDestLength, (uint8*)&uiFlags, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CharToString(char* szDest, size iDestLength, char c)
{
	return CharToString(szDest, iDestLength, (uint8)c);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CharToString(char* szDest, size iDestLength, uint8 c)
{
	char		sz[10];
	size		iIndex;
	size		iLength;

	if (iDestLength == 0)
	{
		return szDest;
	}

	iIndex = 0;
	szDest[iIndex] = '\'';
	iIndex++;
	INDEX_RETURN_ON_MAX(iIndex, iDestLength, szDest);

	GetEscapeString(c, sz);
	StrCpySafe(&szDest[iIndex], sz, iDestLength - iIndex, &iLength);

	iIndex += iLength;
	INDEX_RETURN_ON_MAX(iIndex, iDestLength, szDest);

	szDest[iIndex] = '\'';
	iIndex++;
	INDEX_RETURN_ON_MAX(iIndex, iDestLength, szDest);

	szDest[iIndex] = '\0';
	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CharToString(char* szDest, size iDestLength, char16 c)
{
	char	sz[10];
	size	iIndex;
	size	iLength;

	if (iDestLength == 0)
	{
		return szDest;
	}

	iIndex = 0;
	szDest[iIndex] = '\'';
	iIndex++;
	INDEX_RETURN_ON_MAX(iIndex, iDestLength, szDest);

	GetEscapeString(c, sz);
	StrCpySafe(&szDest[iIndex], sz, iDestLength - iIndex, &iLength);

	iIndex += iLength;
	INDEX_RETURN_ON_MAX(iIndex, iDestLength, szDest);

	szDest[iIndex] = '\'';
	iIndex++;
	INDEX_RETURN_ON_MAX(iIndex, iDestLength, szDest);

	szDest[iIndex] = '\0';
	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* BoolToString(char* szDest, size iDestLength, bool b)
{
	if (b)
	{
		StrCpySafe(szDest, "true", iDestLength);
	}
	else
	{
		StrCpySafe(szDest, "false", iDestLength);
	}
	return szDest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size NumberOfDigits(size uiNumber)
{
	size	uiNumDigits;

	uiNumDigits = 1;
	while (uiNumber >= 10)
	{
		uiNumber /= 10;
		uiNumDigits++;
	}
	return uiNumDigits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* NextString(const char* szCurrent)
{
	size	uiLength;

	uiLength = StrLen(szCurrent);
	return (char*)&szCurrent[uiLength + 1];
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the UTF-8 bytes of the character uiCharacter to szDest (room
// for UTF8_MAX_BYTES, no zero after them) and returns how many.
//
//////////////////////////////////////////////////////////////////////////
size EncodeUTF8(uint32 uiCharacter, char* szDest)
{
	size	uiBytes;
	size	i;

	if (uiCharacter < 0x80)
	{
		szDest[0] = (char)uiCharacter;
		return 1;
	}

	//The first byte has as many high bits set as there are bytes; the rest hold 6 bits each under 10.
	uiBytes = (uiCharacter < 0x800) ? 2 : (uiCharacter < 0x10000) ? 3 : 4;
	for (i = uiBytes - 1; i > 0; i--)
	{
		szDest[i] = (char)(0x80 | (uiCharacter & 0x3F));
		uiCharacter >>= 6;
	}
	szDest[0] = (char)((0xF0 << (4 - uiBytes)) | uiCharacter);
	return uiBytes;
}

