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
#include "BaseLib/StringHelper.h"
#include "TextMergeProducer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STextMergeRows::Init(lsize uiBaseStart, lsize uiBaseEnd, lsize uiLeftStart, lsize uiLeftEnd, lsize uiRightStart, lsize uiRightEnd)
{
	auiStart[TMT_Left] = uiLeftStart;
	auiEnd[TMT_Left] = uiLeftEnd;
	auiStart[TMT_Base] = uiBaseStart;
	auiEnd[TMT_Base] = uiBaseEnd;
	auiStart[TMT_Right] = uiRightStart;
	auiEnd[TMT_Right] = uiRightEnd;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize STextMergeRows::NumRows(ETextMergeText eText) const
{
	return auiEnd[eText] - auiStart[eText];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::Init(void)
{
	mcComparison.Init(TDW_Default, TDH_Lines);
	macLeft.Init();
	macRight.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::Kill(void)
{
	macRight.Kill();
	macLeft.Kill();
	mcComparison.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::Produce(CTextMerge* pcMerge, const char* szLeft, const char* szBase, const char* szRight)
{
	Produce(pcMerge, szLeft, (lsize)StrLen(szLeft), szBase, (lsize)StrLen(szBase), szRight, (lsize)StrLen(szRight));
}


//////////////////////////////////////////////////////////////////////////
//
// The merge is given the texts (copied) and its changes; anything it had
// is gone, and its result is the base again.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::Produce(CTextMerge* pcMerge, const char* szLeft, lsize uiLeftLength, const char* szBase, lsize uiBaseLength, const char* szRight, lsize uiRightLength)
{
	CTextRows*	pcBase;

	pcMerge->SetTexts(szLeft, uiLeftLength, szBase, uiBaseLength, szRight, uiRightLength);
	pcBase = pcMerge->GetText(TMT_Base);

	macLeft.ReInit();
	macRight.ReInit();
	mcComparison.CompareRows(pcBase, pcMerge->GetText(TMT_Left), &macLeft);
	mcComparison.CompareRows(pcBase, pcMerge->GetText(TMT_Right), &macRight);
	Slide(&macLeft, pcBase, pcMerge->GetText(TMT_Left));
	Slide(&macRight, pcBase, pcMerge->GetText(TMT_Right));
	Join(pcMerge);
}


//////////////////////////////////////////////////////////////////////////
//
// Each block that only puts rows in or only takes rows out is moved down
// while the row it would leave behind equals the row it would take in, and
// a row is left between it and the next block.  Rows put in among rows
// like them are then the same block whichever side put them in.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::Slide(CArrayDiffRange* pacBlocks, CTextRows* pcBase, CTextRows* pcSide)
{
	lsize		uiBlock;
	lsize		uiLimit;
	SDiffRange*	psBlock;

	for (uiBlock = 0; uiBlock < pacBlocks->NumElements(); uiBlock++)
	{
		psBlock = pacBlocks->Get(uiBlock);
		if ((psBlock->Length1() != 0) && (psBlock->Length2() != 0))
		{
			continue;
		}

		uiLimit = (uiBlock + 1 < pacBlocks->NumElements()) ? pacBlocks->Get(uiBlock + 1)->uiStart1 - 1 : pcBase->NumRows();
		while ((psBlock->uiEnd1 < uiLimit) && (psBlock->uiEnd2 < pcSide->NumRows()) && IsSameRow(pcBase, psBlock->uiStart1, pcSide, psBlock->uiStart2))
		{
			psBlock->uiStart1++;
			psBlock->uiEnd1++;
			psBlock->uiStart2++;
			psBlock->uiEnd2++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a row of the base and a row of a side are the same to the
// comparison: the same bytes, and both the last row or neither
// (CTextComparison::CompareRows).
//
//////////////////////////////////////////////////////////////////////////
bool CTextMergeProducer::IsSameRow(CTextRows* pcBase, lsize uiBaseRow, CTextRows* pcSide, lsize uiSideRow)
{
	if ((uiBaseRow + 1 == pcBase->NumRows()) != (uiSideRow + 1 == pcSide->NumRows()))
	{
		return false;
	}
	return pcBase->RowsEqual(uiBaseRow, uiBaseRow + 1, pcSide, uiSideRow, uiSideRow + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The two lists of blocks are gone through in the base's order.  A block,
// with every block of either side that overlaps or touches what has been
// gathered of the base, is one change.  A side's rows of a change are the
// base's rows moved by what that side's blocks before it put in and took
// out.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::Join(CTextMerge* pcMerge)
{
	lsize			uiLeft;
	lsize			uiRight;
	int64			iLeftMoved;
	int64			iRightMoved;
	int64			iLeftBefore;
	int64			iRightBefore;
	lsize			uiBaseStart;
	lsize			uiBaseEnd;
	SDiffRange*		psBlock;
	STextMergeRows	sRows;
	bool			bLeft;
	bool			bRight;
	bool			bGathered;

	uiLeft = 0;
	uiRight = 0;
	iLeftMoved = 0;
	iRightMoved = 0;
	while ((uiLeft < macLeft.NumElements()) || (uiRight < macRight.NumElements()))
	{
		iLeftBefore = iLeftMoved;
		iRightBefore = iRightMoved;
		bLeft = false;
		bRight = false;
		if ((uiRight == macRight.NumElements()) || ((uiLeft < macLeft.NumElements()) && (macLeft.Get(uiLeft)->uiStart1 <= macRight.Get(uiRight)->uiStart1)))
		{
			uiBaseStart = macLeft.Get(uiLeft)->uiStart1;
		}
		else
		{
			uiBaseStart = macRight.Get(uiRight)->uiStart1;
		}
		uiBaseEnd = uiBaseStart;

		do
		{
			bGathered = false;
			if ((uiLeft < macLeft.NumElements()) && (macLeft.Get(uiLeft)->uiStart1 <= uiBaseEnd))
			{
				psBlock = macLeft.Get(uiLeft);
				uiBaseEnd = (psBlock->uiEnd1 > uiBaseEnd) ? psBlock->uiEnd1 : uiBaseEnd;
				iLeftMoved += (int64)psBlock->Length2() - (int64)psBlock->Length1();
				uiLeft++;
				bLeft = true;
				bGathered = true;
			}
			if ((uiRight < macRight.NumElements()) && (macRight.Get(uiRight)->uiStart1 <= uiBaseEnd))
			{
				psBlock = macRight.Get(uiRight);
				uiBaseEnd = (psBlock->uiEnd1 > uiBaseEnd) ? psBlock->uiEnd1 : uiBaseEnd;
				iRightMoved += (int64)psBlock->Length2() - (int64)psBlock->Length1();
				uiRight++;
				bRight = true;
				bGathered = true;
			}
		}
		while (bGathered);

		sRows.Init(uiBaseStart, uiBaseEnd, (lsize)((int64)uiBaseStart + iLeftBefore), (lsize)((int64)uiBaseEnd + iLeftMoved), (lsize)((int64)uiBaseStart + iRightBefore), (lsize)((int64)uiBaseEnd + iRightMoved));
		AddJoined(pcMerge, &sRows, bLeft, bRight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A change one side made, one both made alike, or a conflict.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::AddJoined(CTextMerge* pcMerge, STextMergeRows* psRows, bool bLeft, bool bRight)
{
	if (!(bLeft && bRight))
	{
		AddSided(pcMerge, psRows, bLeft, bRight);
	}
	else if (pcMerge->GetText(TMT_Left)->RowsEqual(psRows->auiStart[TMT_Left], psRows->auiEnd[TMT_Left], pcMerge->GetText(TMT_Right), psRows->auiStart[TMT_Right], psRows->auiEnd[TMT_Right]))
	{
		AddSided(pcMerge, psRows, true, true)->bSame = true;
	}
	else
	{
		AddConflict(pcMerge, psRows);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A conflict whose two sides both have rows is narrowed by the rows they
// begin with alike and the rows they end with alike: those are changes
// both sides made, of as many of the base's rows as there are for them,
// and what is between them is the conflict, whatever of the base is left
// for it.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::AddConflict(CTextMerge* pcMerge, STextMergeRows* psRows)
{
	CTextRows*		pcLeft;
	CTextRows*		pcRight;
	STextMergeRows	sRows;
	lsize			uiShorter;
	lsize			uiBegin;
	lsize			uiEnd;
	lsize			uiBaseBegin;
	lsize			uiBaseEnd;

	pcLeft = pcMerge->GetText(TMT_Left);
	pcRight = pcMerge->GetText(TMT_Right);
	uiShorter = (psRows->NumRows(TMT_Left) < psRows->NumRows(TMT_Right)) ? psRows->NumRows(TMT_Left) : psRows->NumRows(TMT_Right);
	uiBegin = 0;
	while ((uiBegin < uiShorter) && pcLeft->RowsEqual(psRows->auiStart[TMT_Left] + uiBegin, psRows->auiStart[TMT_Left] + uiBegin + 1, pcRight, psRows->auiStart[TMT_Right] + uiBegin, psRows->auiStart[TMT_Right] + uiBegin + 1))
	{
		uiBegin++;
	}
	uiEnd = 0;
	while ((uiEnd < uiShorter - uiBegin) && pcLeft->RowsEqual(psRows->auiEnd[TMT_Left] - uiEnd - 1, psRows->auiEnd[TMT_Left] - uiEnd, pcRight, psRows->auiEnd[TMT_Right] - uiEnd - 1, psRows->auiEnd[TMT_Right] - uiEnd))
	{
		uiEnd++;
	}
	uiBaseBegin = (uiBegin < psRows->NumRows(TMT_Base)) ? uiBegin : psRows->NumRows(TMT_Base);
	uiBaseEnd = (uiEnd < psRows->NumRows(TMT_Base) - uiBaseBegin) ? uiEnd : psRows->NumRows(TMT_Base) - uiBaseBegin;

	if (uiBegin > 0)
	{
		sRows.Init(psRows->auiStart[TMT_Base], psRows->auiStart[TMT_Base] + uiBaseBegin, psRows->auiStart[TMT_Left], psRows->auiStart[TMT_Left] + uiBegin, psRows->auiStart[TMT_Right], psRows->auiStart[TMT_Right] + uiBegin);
		AddSame(pcMerge, &sRows);
	}
	sRows.Init(psRows->auiStart[TMT_Base] + uiBaseBegin, psRows->auiEnd[TMT_Base] - uiBaseEnd, psRows->auiStart[TMT_Left] + uiBegin, psRows->auiEnd[TMT_Left] - uiEnd, psRows->auiStart[TMT_Right] + uiBegin, psRows->auiEnd[TMT_Right] - uiEnd);
	AddSided(pcMerge, &sRows, true, true)->bConflict = true;
	if (uiEnd > 0)
	{
		sRows.Init(psRows->auiEnd[TMT_Base] - uiBaseEnd, psRows->auiEnd[TMT_Base], psRows->auiEnd[TMT_Left] - uiEnd, psRows->auiEnd[TMT_Left], psRows->auiEnd[TMT_Right] - uiEnd, psRows->auiEnd[TMT_Right]);
		AddSame(pcMerge, &sRows);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rows both sides have alike, cut from a conflict: a change both made,
// unless they are the base's rows too.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeProducer::AddSame(CTextMerge* pcMerge, STextMergeRows* psRows)
{
	if (!pcMerge->GetText(TMT_Left)->RowsEqual(psRows->auiStart[TMT_Left], psRows->auiEnd[TMT_Left], pcMerge->GetText(TMT_Base), psRows->auiStart[TMT_Base], psRows->auiEnd[TMT_Base]))
	{
		AddSided(pcMerge, psRows, true, true)->bSame = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A change with each side that changed waiting.
//
//////////////////////////////////////////////////////////////////////////
STextMergeChange* CTextMergeProducer::AddSided(CTextMerge* pcMerge, STextMergeRows* psRows, bool bLeft, bool bRight)
{
	STextMergeChange*	psChange;

	psChange = pcMerge->AddChange(psRows->auiStart[TMT_Base], psRows->auiEnd[TMT_Base], psRows->auiStart[TMT_Left], psRows->auiEnd[TMT_Left], psRows->auiStart[TMT_Right], psRows->auiEnd[TMT_Right]);
	if (bLeft)
	{
		psChange->aeKind[TMS_Left] = GetKind(psRows->NumRows(TMT_Base), psRows->NumRows(TMT_Left));
		psChange->aeState[TMS_Left] = TMA_Waiting;
	}
	if (bRight)
	{
		psChange->aeKind[TMS_Right] = GetKind(psRows->NumRows(TMT_Base), psRows->NumRows(TMT_Right));
		psChange->aeState[TMS_Right] = TMA_Waiting;
	}
	return psChange;
}


//////////////////////////////////////////////////////////////////////////
//
// What a side that changed uiBaseRows rows into uiSideRows did.
//
//////////////////////////////////////////////////////////////////////////
ETextMergeKind CTextMergeProducer::GetKind(lsize uiBaseRows, lsize uiSideRows)
{
	if (uiSideRows == 0)
	{
		return TMK_Deleted;
	}
	if (uiBaseRows == 0)
	{
		return TMK_Inserted;
	}
	return TMK_Modified;
}

