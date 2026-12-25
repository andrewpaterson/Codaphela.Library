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
#ifndef __ARRAY_CHARS_H__
#define __ARRAY_CHARS_H__
#include "ArrayTemplate.h"
#include "Chars.h"


class CRandom;
//The strings are counted with size, but together they can pass 64KB (CChars are 20 bytes on the W65C816).
typedef CArrayLargeTemplate<CChars>	__CArrayChars;
//A list of strings: an array of CChars, each its own allocation; not a set.
//Design page: Docs/libraries/baselib/strings.md
class CArrayChars
{
public:
	__CArrayChars	mcArray;
	bool			mbFaked;

	void		_Init(void);
	void		Init(void);
	void		Init(CMallocator* pcMalloc);
	void		Init(const char* szFirst, ...);
	void		Init(CArrayChars* pasz);
	void		Fake(void);
	void		ReInit(void);
	void		Kill(void);

	size		NumElements(void) const;
	CChars*		Add(CChars cChars);
	CChars*		Add(CChars* pcChars);
	CChars*		Add(const char* szString);
	CChars*		Add(void);
	CChars*		Add(const char* szString, size iStartInclusive, size iEndExclusive);
	CChars*		Add(const char* szText, char* szLastCharInclusive);
	CChars*		AddLength(size uiLength);
	CChars*		AddIfUnique(const char* szString);
	CChars*		AddIfUnique(CChars cChars);
	void		AddList(const char* sz, ...);
	CChars*		InsertIntoSorted(char* szText, char* szLastCharInclusive);
	CChars*		InsertIntoSorted(CChars* psz);
	void		Remove(CChars* pcChars);
	void		Remove(const char* szString);
	void		Remove(size iIndex);
	bool		RemoveTail(void);
	CChars*		Get(size iIndex);
	CChars*		Tail(void);
	char*		GetText(size iIndex);
	size		GetIndex(const char* szStart, size iLen);
	size		GetIndex(const char* szStart);
	size		GetIndex(CChars* psz);
	size		GetIndexIgnoreCase(const char* szText, size uiStart = 0);
	size		GetSubStringIndex(const char* szStart);
	size		FindInSorted(const char* szString, bool bCaseSensitive = true);
	size		FindInSorted(CChars* pszString, bool bCaseSensitive = true);
	void		Copy(CArrayChars* pcSource);
	bool		Equals(CArrayChars* pcOther);
	bool		Write(CFileWriter* pcFile);
	bool		Read(CFileReader* pcFile);
	bool		Contains(const char* szText);
	bool		Contains(CChars* psz);
	bool		ContainsIgnoreCase(const char* szText);
	bool		ContainsSubString(const char* szText);
	void		QuickSort(bool bCaseSensitive = true);
	void		BubbleSort(bool bCaseSensitive = true);
	void		Shuffle(CRandom* pcRandom = NULL);
	bool		Split(const char* szString, char cSplitter);
	size		GetLongestChars(void);
	char		GetCharAt(size x, size y);
	void		Finalise(void);
	void		Print(CChars* psz);
	void		Join(CChars* pszDest, const char* szSeparator, const char* szLastSeparator = NULL);
	void		Dump(void);

protected:
	void			AddArguments(const char* sz, va_list vaMarker);
	CMallocator*	StringMallocator(void);
	void			InitChars(CChars* pszChars, const char* szText, size uiLength);
	CChars*			KeepAdded(CChars* pcChars, bool bEmpty);
	CChars*			KeepInserted(lsize iIndex, size uiLength);
};


#endif // __ARRAY_CHARS_H__

