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
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TEXT_MERGE_PRODUCER_H__
#define __TEXT_MERGE_PRODUCER_H__
#include "TextComparison.h"
#include "TextMerge.h"


//Rows [auiStart, auiEnd) of each of a merge's texts, by ETextMergeText.
struct STextMergeRows
{
	lsize	auiStart[TEXT_MERGE_TEXTS];
	lsize	auiEnd[TEXT_MERGE_TEXTS];

	void	Init(lsize uiBaseStart, lsize uiBaseEnd, lsize uiLeftStart, lsize uiLeftEnd, lsize uiRightStart, lsize uiRightEnd);
	lsize	NumRows(ETextMergeText eText) const;
};


//Makes a merge from its three texts.  The base's rows are compared with the left's and with the right's, byte for
//byte and the important rows first (CTextComparison::CompareRows).  A block of either list that could be at several
//places among rows alike is put at one the rows around it decide, beside a blank row where it can be (Slide), so that
//one insertion among rows alike is found at the same place in both.  The two lists are then joined into the merge's
//changes, in the base's order: blocks of the two sides that overlap or touch in the base are one change.
//
//A joined change whose left rows and right rows are the same is one both sides made.  One both changed differently is
//a conflict, narrowed by the rows its two sides begin and end with alike, which are changes both made.
//
//A text is given with its length, as a file's bytes are, or as a string; a missing one (a file both sides added has
//no base, and one a side deleted hasn't that side) is given as the empty text.
class CTextMergeProducer
{
protected:
	CTextComparison	mcComparison;
	CArrayDiffRange	macLeft;	//The base against the left: a range's first side is the base.
	CArrayDiffRange	macRight;

public:
	void	Init(void);
	void	Kill(void);

	void	Produce(CTextMerge* pcMerge, const char* szLeft, const char* szBase, const char* szRight);
	void	Produce(CTextMerge* pcMerge, const char* szLeft, lsize uiLeftLength, const char* szBase, lsize uiBaseLength, const char* szRight, lsize uiRightLength);

protected:
	void	Slide(CArrayDiffRange* pacBlocks, CTextRows* pcBase, CTextRows* pcSide);
	lsize	CountRowsUp(SDiffRange* psBlock, lsize uiLimit, CTextRows* pcBase, CTextRows* pcSide);
	lsize	FindBounded(CTextRows* pcText, lsize uiStart, lsize uiEnd, lsize uiUp);
	bool	IsBounded(CTextRows* pcText, lsize uiStart, lsize uiEnd, bool bInside, lsize uiMoreThan);
	bool	IsImportantRow(CTextRows* pcText, lsize uiRow, lsize uiMoreThan);
	bool	IsSameRow(CTextRows* pcBase, lsize uiBaseRow, CTextRows* pcSide, lsize uiSideRow);
	void	Join(CTextMerge* pcMerge);
	void	AddJoined(CTextMerge* pcMerge, STextMergeRows* psRows, bool bLeft, bool bRight);
	void	AddConflict(CTextMerge* pcMerge, STextMergeRows* psRows);
	void	AddSame(CTextMerge* pcMerge, STextMergeRows* psRows);
	STextMergeChange*	AddSided(CTextMerge* pcMerge, STextMergeRows* psRows, bool bLeft, bool bRight);
	ETextMergeKind	GetKind(lsize uiBaseRows, lsize uiSideRows);
};


#endif // __TEXT_MERGE_PRODUCER_H__

