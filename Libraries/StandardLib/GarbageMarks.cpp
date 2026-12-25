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
#include <string.h>
#include "GarbageMarks.h"


#define GARBAGE_MARK_BITS	2
#define GARBAGE_MARK_MASK	((uint32)3)
#define GARBAGE_LOW_BITS	((uint32)0x55555555)	//The low bit of each mark in a word.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageMarks::Init(CMallocator* pcMalloc)
{
	mpcMalloc = pcMalloc;
	mmPages.Init(pcMalloc);
	miLastPage = -1;
	mpuiLastPage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGarbageMarks::Kill(void)
{
	size	i;

	for (i = 0; i < mmPages.NumElements(); i++)
	{
		mpcMalloc->Free(*mmPages.GetValue(i));
	}
	mmPages.Kill();
	miLastPage = -1;
	mpuiLastPage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The page's marks, NULL if none of its indices has been marked.
//
//////////////////////////////////////////////////////////////////////////
uint32* CGarbageMarks::GetPage(int64 iPage)
{
	uint32**	ppuiPage;

	if (iPage != miLastPage)
	{
		ppuiPage = mmPages.Get(iPage);
		miLastPage = iPage;
		mpuiLastPage = (ppuiPage != NULL) ? *ppuiPage : NULL;
	}
	return mpuiLastPage;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL, with nothing changed, if there is no memory for it.
//
//////////////////////////////////////////////////////////////////////////
uint32* CGarbageMarks::AddPage(int64 iPage)
{
	uint32*	puiPage;

	puiPage = (uint32*)mpcMalloc->Malloc(GARBAGE_PAGE_WORDS * sizeof(uint32));
	if (puiPage == NULL)
	{
		return NULL;
	}
	memset(puiPage, 0, GARBAGE_PAGE_WORDS * sizeof(uint32));
	if (!mmPages.Put(iPage, &puiPage))
	{
		mpcMalloc->Free(puiPage);
		return NULL;
	}
	miLastPage = iPage;
	mpuiLastPage = puiPage;
	return puiPage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EGarbageMark CGarbageMarks::Get(OIndex oi)
{
	uint32*	puiPage;
	size	uiMark;

	puiPage = GetPage(oi / GARBAGE_PAGE_MARKS);
	if (puiPage == NULL)
	{
		return GM_Unreached;
	}
	uiMark = (size)(oi % GARBAGE_PAGE_MARKS);
	return (EGarbageMark)((puiPage[uiMark / GARBAGE_MARKS_PER_WORD] >> ((uiMark % GARBAGE_MARKS_PER_WORD) * GARBAGE_MARK_BITS)) & GARBAGE_MARK_MASK);
}


//////////////////////////////////////////////////////////////////////////
//
// oi isn't negative.  False if there is no memory for its page.
//
//////////////////////////////////////////////////////////////////////////
bool CGarbageMarks::Set(OIndex oi, EGarbageMark eMark)
{
	uint32*	puiPage;
	uint32*	puiWord;
	size	uiMark;
	size	uiShift;

	puiPage = GetPage(oi / GARBAGE_PAGE_MARKS);
	if (puiPage == NULL)
	{
		puiPage = AddPage(oi / GARBAGE_PAGE_MARKS);
		if (puiPage == NULL)
		{
			return false;
		}
	}
	uiMark = (size)(oi % GARBAGE_PAGE_MARKS);
	uiShift = (uiMark % GARBAGE_MARKS_PER_WORD) * GARBAGE_MARK_BITS;
	puiWord = &puiPage[uiMark / GARBAGE_MARKS_PER_WORD];
	*puiWord = (*puiWord & ~(GARBAGE_MARK_MASK << uiShift)) | ((uint32)eMark << uiShift);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The next index marked eMark, which isn't GM_Unreached, and the iterator
// moved past it; INVALID_O_INDEX once the last page is done.
//
//////////////////////////////////////////////////////////////////////////
OIndex CGarbageMarks::FindNext(SGarbageMarkIterator* psIter, EGarbageMark eMark)
{
	uint32*	puiPage;
	uint32	uiPattern;
	uint32	uiDiffers;
	size	uiMark;

	//A word holds eMark where it is the same as a word of nothing else.
	uiPattern = GARBAGE_LOW_BITS * (uint32)eMark;
	for (; psIter->uiPage < mmPages.NumElements(); psIter->uiPage++)
	{
		puiPage = *mmPages.GetValue(psIter->uiPage);
		while (psIter->uiMark < GARBAGE_PAGE_MARKS)
		{
			uiMark = psIter->uiMark % GARBAGE_MARKS_PER_WORD;
			uiDiffers = puiPage[psIter->uiMark / GARBAGE_MARKS_PER_WORD] ^ uiPattern;
			uiDiffers = (uiDiffers | (uiDiffers >> 1)) & GARBAGE_LOW_BITS;
			if (uiDiffers == GARBAGE_LOW_BITS)
			{
				psIter->uiMark += GARBAGE_MARKS_PER_WORD - uiMark;
				continue;
			}
			psIter->uiMark++;
			if (((uiDiffers >> (uiMark * GARBAGE_MARK_BITS)) & 1) == 0)
			{
				return *mmPages.GetKey(psIter->uiPage) * GARBAGE_PAGE_MARKS + (OIndex)(psIter->uiMark - 1);
			}
		}
		psIter->uiMark = 0;
	}
	return INVALID_O_INDEX;
}


//////////////////////////////////////////////////////////////////////////
//
// The memory of the pages, without the map that finds them.
//
//////////////////////////////////////////////////////////////////////////
lsize CGarbageMarks::NumBytes(void)
{
	return (lsize)mmPages.NumElements() * GARBAGE_PAGE_WORDS * sizeof(uint32);
}

