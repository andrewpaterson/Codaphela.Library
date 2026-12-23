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
#ifndef __NAME_MATCHER_H__
#define __NAME_MATCHER_H__
#include "Chars.h"


//The most pieces of a name a match highlights, and the longest pattern and name matched.
#define NAME_MATCHER_RANGES		16
#define NAME_MATCHER_PATTERN	64
#define NAME_MATCHER_NAME		512


//A run of a name's characters a pattern matched, to be highlighted.
struct SNameMatchRange
{
	uint16	uiStart;
	uint16	uiLength;
};


//How well a name matched a pattern, and the runs of it to highlight.
struct SNameMatch
{
	int32				iScore;
	size				uiNumRanges;
	SNameMatchRange		asRanges[NAME_MATCHER_RANGES];
};


//Matches names against a few typed letters, and scores the matches.
//Design page: Docs/libraries/baselib/strings.md
//Facility: Text
class CNameMatcher
{
protected:
	CChars	mszPattern;

public:
	void		Init(const char* szPattern);
	void		Kill(void);

	bool		IsEmpty(void) const;
	const char*	GetPattern(void) const;
	bool		Match(const char* szName, SNameMatch* psDest);
	bool		Match(const char* szName, size uiLength, const char* szPattern, size uiPatternLength, SNameMatch* psDest);
	bool		MatchPath(const char* szPath, SNameMatch* psDest);

protected:
	bool		Find(const char* szName, size uiLength, const char* szPattern, size uiPatternLength, size uiPattern, size uiName, bool bAnywhere, size* auiMatched, uint8* auiFailed);
	int32		Score(const char* szName, size uiLength, const char* szPattern, size uiPatternLength, size* auiMatched, SNameMatch* psDest);
};


bool IsNameWordStart(const char* szName, size uiPosition);


#endif // __NAME_MATCHER_H__

