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
#ifndef __STRING_HELPER_H__
#define __STRING_HELPER_H__
#include <string.h>
#include "PrimitiveTypes.h"
#include "ArrayElementNotFound.h"


//A list of texts' count when it ends with a NULL and isn't counted (FindStringInList and the rest).
#define STRING_LIST_TO_NULL	MAX_SIZE


int			StringCompare(const char* sz1, const char* sz2);
int			StringInsensitiveCompare(const char* sz1, const char* sz2);
const char*	StrIStr(const char* sz1, const char* sz2);

//Which of a list of texts a text is: its index, or ARRAY_ELEMENT_NOT_FOUND.  Use these, not a loop of compares, for
//"is this word one of these" and for a name's enumerator.  The list has uiCount texts (a NULL among them is passed
//over), or ends with a NULL.  A table is a list whose texts are a field of an array's structs: pszFirst is the first
//struct's field and uiStride the struct's size (FindStringInTable(sz, &gasRows[0].szName, sizeof(gasRows[0]))).
size		FindStringInList(const char* szText, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL);
size		FindStringInList(const char* szText, size uiLength, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL);  //szText's first uiLength characters are the text.
size		FindStringInListIgnoreCase(const char* szText, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL);
size		FindPrefixInList(const char* szText, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL);  //The first of the list that szText starts with.
size		FindSuffixInList(const char* szText, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL);  //The first of the list that szText ends with.
size		FindStringInTable(const char* szText, const char* const* pszFirst, size uiStride, size uiCount = STRING_LIST_TO_NULL);
size		FindStringInTable(const char* szText, size uiLength, const char* const* pszFirst, size uiStride, size uiCount = STRING_LIST_TO_NULL);
inline bool	IsStringInList(const char* szText, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL) { return FindStringInList(szText, aszList, uiCount) != ARRAY_ELEMENT_NOT_FOUND; }  //Whether szText is one of the list's.
inline bool	IsStringInList(const char* szText, size uiLength, const char* const* aszList, size uiCount = STRING_LIST_TO_NULL) { return FindStringInList(szText, uiLength, aszList, uiCount) != ARRAY_ELEMENT_NOT_FOUND; }
int			MemICmp(const void* pv1, const void* pv2, size iLength);
int			MemICmpLarge(const void* pv1, const void* pv2, lsize iLength);
int			MemCmp(const void* pv1, size iLen1, const void* pv2, size iLen2);
#if defined(__W65C816__)
void		MemSwp(const void* pv1, const void* pv2, size uiLength) noexcept;  //Libc65's stringW65C816_16.asm.
void		MemSwp32(const void* pv1, const void* pv2, lsize uiLength) noexcept;  //Libc65's stringW65C816.asm, past 64KB.
#else
void		MemSwp(const void* pv1, const void* pv2, lsize uiLength) noexcept;
inline void	MemSwp32(const void* pv1, const void* pv2, lsize uiLength) noexcept { MemSwp(pv1, pv2, uiLength); }  //As Memory32.h's.
#endif // __W65C816__
char*		StrRev(char* szString);
char*		StrRev(char* szString, size iLength);
const char*	FindChar(const char* szString, char c, bool bReverse = false);
size		FindCharIndex(char chr, const char* str, size index);
const char*	SkipBlanks(const char* szString);  //Past the spaces and tabs at szString.
size		SkipBlanks(const char* szString, size uiPos, size uiEnd);  //The first index from uiPos that isn't a space or tab, uiEnd at most.
size		SkipBlanksBack(const char* szString, size uiPos, size uiStart);  //Back from uiPos over the spaces and tabs before it, to uiStart at most.
const char*	ReadDecimal(const char* szString, size* puiValue);  //The decimal digits at szString as *puiValue (0 for none): past them.
size		ReadDecimal(const char* szString, size uiPos, size uiEnd, size* puiValue);  //As ReadDecimal, from uiPos and before uiEnd.

//Whether c is a letter or '_' (IsAsciiNameStart), or a letter, a digit or '_' (IsAsciiNameCharacter): where a name
//starts and what it goes on with, in ASCII.  Use these, not the ranges written out.  CppCompilerLib's IsCPPNameStart
//and IsCPPNameCharacter count UTF-8's bytes (0x80 and up) too; CTextNavigation::IsWordChar is IsAsciiNameCharacter
//and those bytes.
inline bool	IsAsciiNameStart(char c) { return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_'); }
inline bool	IsAsciiNameCharacter(char c) { return IsAsciiNameStart(c) || ((c >= '0') && (c <= '9')); }

//Whether c is white space as C's isspace and a regular expression's \s have it in ASCII: a space, a tab, a new line,
//a carriage return, a form feed or a vertical tab.  CTextNavigation::IsWhitespace is the first four only.
inline bool	IsAsciiSpace(char c) { return (c == ' ') || (c == '\t') || (c == '\n') || (c == '\r') || (c == '\f') || (c == '\v'); }

//Whether szText has szWord as a whole word, no name's character (IsAsciiNameCharacter) just before or after it
//("virtual", not in "virtualScale"), or starts with it as one ("operator" in "operator+" and "operator int", not in
//"operatorTwice").  An empty word is never found.  strstr and strncmp find "const" in "constant"; CTextSearch is for
//a word found without case, or one pattern looked for again and again.
bool		ContainsWholeWord(const char* szText, const char* szWord);
bool		StartsWithWholeWord(const char* szText, const char* szWord);

//Whether szText starts with szStart, any text after it (a line's keyword: "+++ b/", "# branch.oid ").
bool		StringStartsWith(const char* szText, const char* szStart);

char		ToLower(char c);
char		ToUpper(char c);

//Whether szString is in szText, which is uiLength characters, at iStart.  An empty szString is at every index before
//uiLength, and at 0 of an empty text.  The string classes' SubStringEquals.  COUNT is size or lsize.
template<class COUNT>
bool StringHasAt(const char* szText, COUNT uiLength, COUNT iStart, const char* szString);

//As StringHasAt whatever the case of the letters, but an empty szString is at every index, past the end too.
template<class COUNT>
bool StringHasAtIgnoreCase(const char* szText, COUNT uiLength, COUNT iStart, const char* szString);

//How many bytes two texts both start with and, of the rest, how many they both end with.  Either can stop inside a
//UTF-8 character.
void		FindCommonEnds(const char* sz1, size uiLength1, const char* sz2, size uiLength2, size* puiPrefix, size* puiSuffix);

//The line uiAt is on and how many bytes into it, both from 0: of the end of szText if that comes first.
void		FindLineColumn(const char* szText, size uiAt, size* puiLine, size* puiColumn);

char*		StrCpySafe(char* szDest, const char* szSource, size iDestLength, size* piSourceLength = NULL);
char*		StrCatSafe(char* szDest, const char* szSource, size iDestLength, size* piSourceLength = NULL);
char*		StrCpy(char* szDest, const char* szString, const char* szLastCharInclusive);
void		StrCpySafeStripSurroundingSpaces(char* szDest, char* szSource, size uiMaxLength);
char*		ToLower(char* szString);
char*		ToUpper(char* szString);
size		StrPrintable(const char* szString);
size		StrPrintable(const char* szString, size iLength);
size		StrLen(const char* szString);  //A natural length: MAX_SIZE when szString is that long or longer.  strlen is a size_t.
size		StrLen(const char* szString, const char* szLastCharInclusive);
bool		StrEmpty(const char* szString);
bool		StrFills(const char* szString, size uiSize);
const char*	GetListSeparator(size uiIndex, size uiCount);  //What goes before item uiIndex of uiCount in "a, b and c": nothing, ", " or " and ".
char*		NullToEmpty(const char* szString);
char		GetHexChar(size ui4Bit);
size		GetCharHex(char cHexChar);  //A hexadecimal digit's value, either case; MAX_SIZE for a character that isn't one.
size		NumberOfDigits(size uiNumber);
char*		NextString(const char* szCurrent);

char*		ByteToString(char* szDest, size iDestLength, int8 iValue, uint16 uiBase = 10);
char*		ByteToString(char* szDest, size iDestLength, uint8 uiValue, uint16 uiBase = 10);
char*		ShortToString(char* szDest, size iDestLength, int16 iValue, uint16 uiBase = 10);
char*		ShortToString(char* szDest, size iDestLength, uint16 uiValue, uint16 uiBase = 10);
char*		IntToString(char* szDest, size iDestLength, int32 iValue, uint16 uiBase = 10);
char*		IntToString(char* szDest, size iDestLength, uint32 uiValue, uint16 uiBase = 10);
#ifdef __W65C816__
//An int is 16 bits on the W65C816: ints match these exactly (the 32 bit ones would all need a conversion, so none
//would be chosen).
char*		IntToString(char* szDest, size iDestLength, int16 iValue, uint16 iBase = 10);
char*		IntToString(char* szDest, size iDestLength, uint16 iValue, uint16 iBase = 10);
#endif // __W65C816__
char*		SizeToString(char* szDest, size iDestLength, size iValue, uint16 uiBase = 10);
char*		LongToString(char* szDest, size iDestLength, int64 lliValue, uint16 uiBase = 10);
char*		LongToString(char* szDest, size iDestLength, uint64 ulliValue, uint16 uiBase = 10);
char*		FlagsToString(char* szDest, size iDestLength, int8 iFlags);
char*		FlagsToString(char* szDest, size iDestLength, uint8 uiFlags);
char*		FlagsToString(char* szDest, size iDestLength, int16 iFlags);
char*		FlagsToString(char* szDest, size iDestLength, uint16 uiFlags);
char*		FlagsToString(char* szDest, size iDestLength, int32 iFlags);
char*		FlagsToString(char* szDest, size iDestLength, uint32 uiFlags);
char*		CharToString(char* szDest, size iDestLength, char c);
char*		CharToString(char* szDest, size iDestLength, uint8 c);
char*		CharToString(char* szDest, size iDestLength, char16 c);
char*		BoolToString(char* szDest, size iDestLength, bool b);

#define UTF8_MAX_BYTES	4

size		EncodeUTF8(uint32 uiCharacter, char* szDest);	//The bytes of a character, no terminator; how many.

extern char gszDigits[17];
extern char	gszEmptyString[4];


#endif // __STRING_HELPER_H__

