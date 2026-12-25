/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __GARBAGE_MARKS_H__
#define __GARBAGE_MARKS_H__
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "BaseLib/IndexedGeneral.h"
#include "BaseLib/Mallocator.h"


//What a garbage collection knows of a record.
enum EGarbageMark
{
	GM_NoRecord,  //The store has none of this index.
	GM_Unreached,  //Nothing alive is known to point at it: once all that is alive is read, it is garbage.
	GM_Reached,  //Something alive points at it, and what it points at isn't known yet.
	GM_Read,  //Alive, and what it points at is reached.
};


//Two bits an index, 16 indices a word: a page is 4 KB and covers 16,384 indices.
#define GARBAGE_MARKS_PER_WORD	16
#define GARBAGE_PAGE_WORDS		1024
#define GARBAGE_PAGE_MARKS		(GARBAGE_PAGE_WORDS * GARBAGE_MARKS_PER_WORD)


//A page as it is in a marks file: its indices are from iPage * GARBAGE_PAGE_MARKS on.
struct SGarbagePage
{
	int64	iPage;
	uint32	auiMarks[GARBAGE_PAGE_WORDS];

	bool	FindNext(size* puiMark, EGarbageMark eMark);
};


//Where a walk of the marks is (CGarbageMarks::FindNext).  Pages are walked in the order they were made, so marking as it
//goes neither moves it nor hides a page from it.
struct SGarbageMarkIterator
{
	size	uiPage;
	size	uiMark;  //In the page.

	void Init(void) { uiPage = 0; uiMark = 0; }
};


//A garbage collection's mark for each index of a store, kept in pages made as their indices are first marked: a gap in
//the numbering takes no memory.
class CGarbageMarks
{
protected:
	CMallocator*					mpcMalloc;
	CHashMapLongTemplate<uint32*>	mmPages;  //By index over GARBAGE_PAGE_MARKS.
	int64							miLastPage;  //The page last looked for, as indices near each other are marked together,
	uint32*							mpuiLastPage;  //and its marks, NULL if there is no such page.

public:
	void			Init(CMallocator* pcMalloc);
	void			Kill(void);

	EGarbageMark	Get(OIndex oi);
	bool			Set(OIndex oi, EGarbageMark eMark);
	OIndex			FindNext(SGarbageMarkIterator* psIter, EGarbageMark eMark);

	size			NumPages(void);
	void			CopyPage(size uiPage, SGarbagePage* psPage);
	lsize			NumBytes(void);

protected:
	uint32*			GetPage(int64 iPage);
	uint32*			AddPage(int64 iPage);
};


#endif // __GARBAGE_MARKS_H__

