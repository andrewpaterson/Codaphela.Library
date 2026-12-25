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
#include <stdlib.h>
#include <string.h>
#include "PointerFunctions.h"
#include "Newline.h"
#include "Memory32.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static lsize CountNewlineCharacter(const char* szString, lsize uiLen, char c)
{
	lsize	i;
	lsize	uiCount;

	uiCount = 0;
	for (i = 0; i < uiLen; i++)
	{
		if (szString[i] == c)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CountCarriageReturns(const char* szString, lsize uiLen)
{
	return CountNewlineCharacter(szString, uiLen, '\r');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CountLineFeeds(char* szString, lsize uiLen)
{
	return CountNewlineCharacter(szString, uiLen, '\n');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CountNewLines(char* szString, lsize uiLen)
{
	lsize	iCarriageReturns;
	lsize	iLineFeeds;

	iCarriageReturns = CountCarriageReturns(szString, uiLen);
	iLineFeeds = CountLineFeeds(szString, uiLen);

	if (iLineFeeds == 0)
	{
		iLineFeeds = iCarriageReturns;
	}
	if (iCarriageReturns == 0)
	{
		iCarriageReturns = iLineFeeds;
	}

	if (iLineFeeds != iCarriageReturns)
	{
		//There is no file format where /r and /n are not balanced.
		return MAX_LSIZE;
	}
	return iCarriageReturns;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes every line of szString end in a line feed alone, in place: carriage
// returns with a line feed after them go, any other becomes a line feed.  Returns
// the new length, or MAX_LSIZE if there were none.
//
//////////////////////////////////////////////////////////////////////////
lsize PassifyNewlines(char* szString)
{
	lsize	uiPos;
	lsize	uiEnd;
	lsize	uiDest;

	uiPos = 0;
	while ((szString[uiPos] != '\0') && (szString[uiPos] != '\r'))
	{
		uiPos++;
	}
	if (szString[uiPos] == '\0')
	{
		return MAX_LSIZE;
	}

	uiDest = uiPos;
	while (szString[uiPos] != '\0')
	{
		if (szString[uiPos] != '\r')
		{
			szString[uiDest] = szString[uiPos];
			uiDest++;
			uiPos++;
			continue;
		}

		uiEnd = uiPos;
		while (szString[uiEnd] == '\r')
		{
			uiEnd++;
		}
		if (szString[uiEnd] != '\n')
		{
			memset32(&szString[uiDest], '\n', uiEnd - uiPos);
			uiDest += uiEnd - uiPos;
		}
		uiPos = uiEnd;
	}
	szString[uiDest] = '\0';
	return uiDest;
}
