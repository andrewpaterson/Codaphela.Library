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
#include "TextMerge.h"


//By ETextMergeKind and ETextMergeState, as CTextMerge::Print writes them.
static const char*	gaszTextMergeKinds[] = { "unchanged", "inserted", "deleted", "modified" };
static const char*	gaszTextMergeStates[] = { "", " waiting", " taken", " ignored" };


//////////////////////////////////////////////////////////////////////////
//
// Bytes of a text, which may be none.
//
//////////////////////////////////////////////////////////////////////////
static void AppendTextMergeBytes(CLargeChars* pszDest, const char* szBytes, lsize uiLength)
{
	if (uiLength > 0)
	{
		pszDest->Append(szBytes, uiLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool STextMergeChange::IsResolved(void) const
{
	return (aeState[TMS_Left] != TMA_Waiting) && (aeState[TMS_Right] != TMA_Waiting);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool STextMergeChange::IsWaiting(ETextMergeSide eSide) const
{
	return aeState[eSide] == TMA_Waiting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize STextMergeChange::NumRows(ETextMergeText eText) const
{
	return auiEnd[eText] - auiStart[eText];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize STextMergeChange::NumResultRows(void) const
{
	return uiResultEnd - uiResultStart;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETextMergeText GetTextMergeText(ETextMergeSide eSide)
{
	return (eSide == TMS_Left) ? TMT_Left : TMT_Right;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETextMergeSide GetOtherTextMergeSide(ETextMergeSide eSide)
{
	return (eSide == TMS_Left) ? TMS_Right : TMS_Left;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing to do.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeEdit::Init(void)
{
	uiStartRow = 0;
	uiEndRow = 0;
	uiNumRows = 0;
	szRows.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeEdit::Kill(void)
{
	szRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The result's rows [uiStart, uiEnd) become pcRows' rows [uiFromRow,
// uiToRow).
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeEdit::Set(lsize uiStart, lsize uiEnd, CTextRows* pcRows, lsize uiFromRow, lsize uiToRow)
{
	uiStartRow = uiStart;
	uiEndRow = uiEnd;
	uiNumRows = uiToRow - uiFromRow;
	szRows.ReInit();
	pcRows->AppendRows(&szRows, uiFromRow, uiToRow);
}


//////////////////////////////////////////////////////////////////////////
//
// The result's rows [uiStart, uiEnd) become the rows szText is: one
// more than it has line feeds.
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeEdit::SetText(lsize uiStart, lsize uiEnd, const char* szText, lsize uiLength)
{
	lsize	ui;

	uiStartRow = uiStart;
	uiEndRow = uiEnd;
	uiNumRows = 1;
	for (ui = 0; ui < uiLength; ui++)
	{
		if (szText[ui] == '\n')
		{
			uiNumRows++;
		}
	}
	szRows.ReInit();
	AppendTextMergeBytes(&szRows, szText, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextMergeEdit::IsNothing(void) const
{
	return (uiEndRow == uiStartRow) && (uiNumRows == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMergeEdit::Apply(CTextRows* pcResult)
{
	pcResult->ReplaceRows(uiStartRow, uiEndRow, szRows.Text(), szRows.Length(), uiNumRows);
}


//////////////////////////////////////////////////////////////////////////
//
// What to replace in a text document to make the edit there, as
// CTextRows::ReplaceRows makes it: the bytes psRange is become pszText,
// which is appended to.  Rows put in between rows take a line feed with
// them, and rows taken out take one out.  False if there is nothing to
// do.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMergeEdit::GetReplacement(CTextDocument* pcDocument, STextRange* psRange, CChars* pszText)
{
	size	uiNumOld;
	size	uiStart;
	size	uiEnd;

	if (IsNothing())
	{
		return false;
	}

	uiNumOld = pcDocument->NumLines();
	uiStart = (size)uiStartRow;
	uiEnd = (size)uiEndRow;
	if (uiEnd > uiStart)
	{
		if (uiNumRows > 0)
		{
			psRange->uiStart = pcDocument->GetLineStart(uiStart);
			psRange->uiEnd = pcDocument->GetLineEnd(uiEnd - 1);
		}
		else if (uiEnd < uiNumOld)
		{
			psRange->uiStart = pcDocument->GetLineStart(uiStart);
			psRange->uiEnd = pcDocument->GetLineStart(uiEnd);
		}
		else
		{
			psRange->uiStart = (uiStart > 0) ? pcDocument->GetLineEnd(uiStart - 1) : 0;
			psRange->uiEnd = pcDocument->Length();
		}
		pszText->Append(szRows.Text(), (size)szRows.Length());
	}
	else if (uiStart < uiNumOld)
	{
		psRange->uiStart = pcDocument->GetLineStart(uiStart);
		psRange->uiEnd = psRange->uiStart;
		pszText->Append(szRows.Text(), (size)szRows.Length());
		pszText->Append('\n');
	}
	else
	{
		psRange->uiStart = pcDocument->Length();
		psRange->uiEnd = psRange->uiStart;
		pszText->Append('\n');
		pszText->Append(szRows.Text(), (size)szRows.Length());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Three empty texts, with no changes between them.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::Init(void)
{
	lsize	ui;

	for (ui = 0; ui < TEXT_MERGE_TEXTS; ui++)
	{
		macTexts[ui].Init();
	}
	masChanges.Init();
	muiResultRows = 1;
	masKeptStates.Init();
	masKeptChanges.Init();
	mcWords.Init(TDW_Default, TDH_Words);
	macLeftWords.Init();
	macRightWords.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::Kill(void)
{
	lsize	ui;

	macRightWords.Kill();
	macLeftWords.Kill();
	mcWords.Kill();
	masKeptChanges.Kill();
	masKeptStates.Kill();
	masChanges.Kill();
	for (ui = 0; ui < TEXT_MERGE_TEXTS; ui++)
	{
		macTexts[ui].Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// New texts, with no changes yet: the result is the base.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::SetTexts(const char* szLeft, lsize uiLeftLength, const char* szBase, lsize uiBaseLength, const char* szRight, lsize uiRightLength)
{
	macTexts[TMT_Left].Set(szLeft, uiLeftLength);
	macTexts[TMT_Base].Set(szBase, uiBaseLength);
	macTexts[TMT_Right].Set(szRight, uiRightLength);
	masChanges.ReInit();
	muiResultRows = macTexts[TMT_Base].NumRows();
	masKeptStates.ReInit();
	masKeptChanges.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A change after those there are, its rows in the result the base's, with
// nothing said of its sides yet.
//
//////////////////////////////////////////////////////////////////////////
STextMergeChange* CTextMerge::AddChange(lsize uiBaseStart, lsize uiBaseEnd, lsize uiLeftStart, lsize uiLeftEnd, lsize uiRightStart, lsize uiRightEnd)
{
	STextMergeChange*	psChange;

	psChange = masChanges.Add();
	psChange->auiStart[TMT_Left] = uiLeftStart;
	psChange->auiEnd[TMT_Left] = uiLeftEnd;
	psChange->auiStart[TMT_Base] = uiBaseStart;
	psChange->auiEnd[TMT_Base] = uiBaseEnd;
	psChange->auiStart[TMT_Right] = uiRightStart;
	psChange->auiEnd[TMT_Right] = uiRightEnd;
	psChange->uiResultStart = uiBaseStart;
	psChange->uiResultEnd = uiBaseEnd;
	psChange->aeKind[TMS_Left] = TMK_Unchanged;
	psChange->aeKind[TMS_Right] = TMK_Unchanged;
	psChange->aeState[TMS_Left] = TMA_Nothing;
	psChange->aeState[TMS_Right] = TMA_Nothing;
	psChange->bConflict = false;
	psChange->bSame = false;
	psChange->bEdited = false;
	return psChange;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CTextRows* CTextMerge::GetText(ETextMergeText eText)
{
	return &macTexts[eText];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::NumChanges(void) const
{
	return masChanges.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
STextMergeChange* CTextMerge::GetChange(lsize uiChange)
{
	return masChanges.Get(uiChange);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::NumResultRows(void) const
{
	return muiResultRows;
}


//////////////////////////////////////////////////////////////////////////
//
// How many changes are conflicts, resolved or not.
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::NumConflicts(void)
{
	return CountChanges(true, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::NumUnresolved(void)
{
	return CountChanges(false, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::NumUnresolvedConflicts(void)
{
	return CountChanges(true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// How many changes there are, of the conflicts only or of the unresolved
// only if asked.
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::CountChanges(bool bConflicts, bool bUnresolved)
{
	lsize				uiChange;
	lsize				uiCount;
	STextMergeChange*	psChange;

	uiCount = 0;
	for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
	{
		psChange = masChanges.Get(uiChange);
		if ((!bConflicts || psChange->bConflict) && (!bUnresolved || !psChange->IsResolved()))
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes a waiting side of a change: pcEdit is the edit to make in the
// result.  The change's rows in the result become the side's rows,
// whatever is there; but in a conflict whose other side was taken already
// the side's rows go in after the change's rows, so both are kept.  A
// change both sides made alike is taken once, for both.  False, with
// nothing done, if the side isn't waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::Take(lsize uiChange, ETextMergeSide eSide, CTextMergeEdit* pcEdit)
{
	STextMergeChange*	psChange;
	ETextMergeSide		eOther;
	ETextMergeText		eText;
	lsize				uiNumBefore;

	psChange = masChanges.Get(uiChange);
	if (!psChange->IsWaiting(eSide))
	{
		return false;
	}

	eOther = GetOtherTextMergeSide(eSide);
	eText = GetTextMergeText(eSide);
	uiNumBefore = psChange->NumResultRows();
	if (psChange->bConflict && (psChange->aeState[eOther] == TMA_Taken))
	{
		pcEdit->Set(psChange->uiResultEnd, psChange->uiResultEnd, &macTexts[eText], psChange->auiStart[eText], psChange->auiEnd[eText]);
		ResultRowsChanged(uiChange, uiNumBefore, uiNumBefore + pcEdit->uiNumRows);
	}
	else
	{
		pcEdit->Set(psChange->uiResultStart, psChange->uiResultEnd, &macTexts[eText], psChange->auiStart[eText], psChange->auiEnd[eText]);
		ResultRowsChanged(uiChange, uiNumBefore, pcEdit->uiNumRows);
	}

	psChange->aeState[eSide] = TMA_Taken;
	if (psChange->bSame)
	{
		psChange->aeState[eOther] = TMA_Taken;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Ignores a waiting side of a change; nothing in the result changes.  A
// change both sides made alike is ignored for both.  False, with nothing
// done, if the side isn't waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::Ignore(lsize uiChange, ETextMergeSide eSide)
{
	STextMergeChange*	psChange;

	psChange = masChanges.Get(uiChange);
	if (!psChange->IsWaiting(eSide))
	{
		return false;
	}
	psChange->aeState[eSide] = TMA_Ignored;
	if (psChange->bSame)
	{
		psChange->aeState[GetOtherTextMergeSide(eSide)] = TMA_Ignored;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Resolves a change using a side: takes it if it is waiting, and ignores
// the other side if that is.  pcEdit is the edit to make in the result,
// which may be nothing.  False if neither side was waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::ResolveUsing(lsize uiChange, ETextMergeSide eSide, CTextMergeEdit* pcEdit)
{
	bool	bTaken;
	bool	bIgnored;

	pcEdit->Set(0, 0, &macTexts[TMT_Base], 0, 0);
	bTaken = Take(uiChange, eSide, pcEdit);
	bIgnored = Ignore(uiChange, GetOtherTextMergeSide(eSide));
	return bTaken || bIgnored;
}


//////////////////////////////////////////////////////////////////////////
//
// The first change at or after uiFrom that isn't a conflict and has a
// side waiting among those asked for, and that side.  False if there is
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::FindNonConflicting(lsize uiFrom, bool bLeft, bool bRight, lsize* puiChange, ETextMergeSide* peSide)
{
	lsize				uiChange;
	STextMergeChange*	psChange;

	for (uiChange = uiFrom; uiChange < masChanges.NumElements(); uiChange++)
	{
		psChange = masChanges.Get(uiChange);
		if (psChange->bConflict)
		{
			continue;
		}
		if (bLeft && psChange->IsWaiting(TMS_Left))
		{
			*puiChange = uiChange;
			*peSide = TMS_Left;
			return true;
		}
		if (bRight && psChange->IsWaiting(TMS_Right))
		{
			*puiChange = uiChange;
			*peSide = TMS_Right;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A change's rows in the result are uiNumAfter where they were
// uiNumBefore: the changes after it move, and the result is that much
// longer or shorter.  A result left with no rows has one empty row.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::ResultRowsChanged(lsize uiChange, lsize uiNumBefore, lsize uiNumAfter)
{
	STextMergeChange*	psChange;
	lsize				ui;

	psChange = masChanges.Get(uiChange);
	psChange->uiResultEnd = psChange->uiResultStart + uiNumAfter;
	for (ui = uiChange + 1; ui < masChanges.NumElements(); ui++)
	{
		psChange = masChanges.Get(ui);
		psChange->uiResultStart = psChange->uiResultStart + uiNumAfter - uiNumBefore;
		psChange->uiResultEnd = psChange->uiResultEnd + uiNumAfter - uiNumBefore;
	}
	muiResultRows = muiResultRows + uiNumAfter - uiNumBefore;
	if (muiResultRows == 0)
	{
		muiResultRows = 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a change is a conflict ResolveSimple would resolve.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::IsSimple(lsize uiChange)
{
	CLargeChars	szMerged;
	bool		bSimple;

	szMerged.Init();
	bSimple = MergeWords(masChanges.Get(uiChange), &szMerged);
	szMerged.Kill();
	return bSimple;
}


//////////////////////////////////////////////////////////////////////////
//
// The first change at or after uiFrom that ResolveSimple would resolve.
// False if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::FindSimple(lsize uiFrom, lsize* puiChange)
{
	lsize	uiChange;

	for (uiChange = uiFrom; uiChange < masChanges.NumElements(); uiChange++)
	{
		if (IsSimple(uiChange))
		{
			*puiChange = uiChange;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Resolves a simple conflict with no choice made: its rows in the result
// become the base's rows with the words each side changed, and both sides
// are taken.  pcEdit is the edit to make in the result.  False, with
// nothing done, if the change isn't a conflict that can be resolved so.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::ResolveSimple(lsize uiChange, CTextMergeEdit* pcEdit)
{
	STextMergeChange*	psChange;
	CLargeChars			szMerged;
	bool				bSimple;

	psChange = masChanges.Get(uiChange);
	szMerged.Init();
	bSimple = MergeWords(psChange, &szMerged);
	if (bSimple)
	{
		pcEdit->SetText(psChange->uiResultStart, psChange->uiResultEnd, szMerged.Text(), szMerged.Length());
		ResultRowsChanged(uiChange, psChange->NumResultRows(), pcEdit->uiNumRows);
		psChange->aeState[TMS_Left] = TMA_Taken;
		psChange->aeState[TMS_Right] = TMA_Taken;
	}
	szMerged.Kill();
	return bSimple;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a change could be resolved as a simple conflict: a conflict
// with both sides waiting, whose rows in the result are still the base's,
// and with rows in all three texts (a side that took every row out, or put
// rows in where there were none, changed no words).  Its rows are no
// longer than a block the diff compares by word.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::CanBeSimple(STextMergeChange* psChange)
{
	lsize	uiText;
	lsize	uiLength;

	if (!psChange->bConflict || !psChange->IsWaiting(TMS_Left) || !psChange->IsWaiting(TMS_Right) || psChange->bEdited)
	{
		return false;
	}
	if (psChange->NumResultRows() != psChange->NumRows(TMT_Base))
	{
		return false;
	}
	for (uiText = 0; uiText < TEXT_MERGE_TEXTS; uiText++)
	{
		if (psChange->auiEnd[uiText] == psChange->auiStart[uiText])
		{
			return false;
		}
		uiLength = macTexts[uiText].GetRowEnd(psChange->auiEnd[uiText] - 1) - macTexts[uiText].GetRowStart(psChange->auiStart[uiText]);
		if (uiLength > TEXT_DIFF_MAX_REFINE_LENGTH)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Appends to pszMerged a conflict's rows of the base with the words each
// side changed, if it is a simple conflict: the base's rows are compared
// with each side's by words, and no word of the base is changed by both
// sides, nor do a change of one side and a change of the other touch.
// False if it isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::MergeWords(STextMergeChange* psChange, CLargeChars* pszMerged)
{
	char*		aszTexts[TEXT_MERGE_TEXTS];
	lsize		auiLengths[TEXT_MERGE_TEXTS];
	lsize		uiText;
	lsize		uiLeft;
	lsize		uiRight;
	lsize		uiDone;
	SDiffRange*	psWords;
	SDiffRange*	psOther;
	bool		bLeft;

	if (!CanBeSimple(psChange))
	{
		return false;
	}

	for (uiText = 0; uiText < TEXT_MERGE_TEXTS; uiText++)
	{
		aszTexts[uiText] = macTexts[uiText].GetRow(psChange->auiStart[uiText]);
		auiLengths[uiText] = macTexts[uiText].GetRowEnd(psChange->auiEnd[uiText] - 1) - macTexts[uiText].GetRowStart(psChange->auiStart[uiText]);
	}
	macLeftWords.ReInit();
	macRightWords.ReInit();
	mcWords.CompareWords(aszTexts[TMT_Base], auiLengths[TMT_Base], aszTexts[TMT_Left], auiLengths[TMT_Left], &macLeftWords);
	mcWords.CompareWords(aszTexts[TMT_Base], auiLengths[TMT_Base], aszTexts[TMT_Right], auiLengths[TMT_Right], &macRightWords);

	uiLeft = 0;
	uiRight = 0;
	uiDone = 0;
	while ((uiLeft < macLeftWords.NumElements()) || (uiRight < macRightWords.NumElements()))
	{
		//The next change in the base, and the other side's next, which it mustn't reach.
		bLeft = (uiRight == macRightWords.NumElements()) || ((uiLeft < macLeftWords.NumElements()) && (macLeftWords.Get(uiLeft)->uiStart1 <= macRightWords.Get(uiRight)->uiStart1));
		if (bLeft)
		{
			psWords = macLeftWords.Get(uiLeft);
			psOther = (uiRight < macRightWords.NumElements()) ? macRightWords.Get(uiRight) : NULL;
			uiLeft++;
		}
		else
		{
			psWords = macRightWords.Get(uiRight);
			psOther = (uiLeft < macLeftWords.NumElements()) ? macLeftWords.Get(uiLeft) : NULL;
			uiRight++;
		}
		if (psOther && (psWords->uiEnd1 >= psOther->uiStart1))
		{
			return false;
		}

		AppendTextMergeBytes(pszMerged, &aszTexts[TMT_Base][uiDone], psWords->uiStart1 - uiDone);
		AppendTextMergeBytes(pszMerged, &aszTexts[bLeft ? TMT_Left : TMT_Right][psWords->uiStart2], psWords->uiEnd2 - psWords->uiStart2);
		uiDone = psWords->uiEnd1;
	}
	AppendTextMergeBytes(pszMerged, &aszTexts[TMT_Base][uiDone], auiLengths[TMT_Base] - uiDone);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the result made by hand, as a text document's listeners are
// told it.  Text put in or taken out with no line feed in it edits a row;
// with line feeds it puts rows in or takes them out.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::Edited(STextDocumentChange* psChange)
{
	if (psChange->uiLines == 0)
	{
		RowEdited(psChange->uiLine);
	}
	else if (psChange->eChange == TDC_Inserted)
	{
		RowsInserted(psChange->uiLine, psChange->uiLines, psChange->bLineStart);
	}
	else
	{
		RowsRemoved(psChange->uiLine, psChange->uiLines, psChange->bLineStart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A row of the result was typed in: a change it is a row of has been
// edited.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::RowEdited(lsize uiRow)
{
	lsize				uiChange;
	STextMergeChange*	psChange;

	for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
	{
		psChange = masChanges.Get(uiChange);
		if ((psChange->uiResultStart <= uiRow) && (uiRow < psChange->uiResultEnd))
		{
			psChange->bEdited = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Rows were put in the result by hand: uiNumRows of them, before row
// uiRow if bRowStart (text put in at its start) and after it if not (the
// row was split).  A change below them moves down, and one they are inside
// grows.  Rows put in at a change's first row, or at a point, go above it.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::RowsInserted(lsize uiRow, lsize uiNumRows, bool bRowStart)
{
	lsize				uiChange;
	STextMergeChange*	psChange;
	bool				bAbove;

	for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
	{
		psChange = masChanges.Get(uiChange);
		bAbove = bRowStart ? (uiRow <= psChange->uiResultStart) : (uiRow < psChange->uiResultStart);
		if (bAbove)
		{
			psChange->uiResultStart += uiNumRows;
			psChange->uiResultEnd += uiNumRows;
		}
		else if (uiRow < psChange->uiResultEnd)
		{
			psChange->uiResultEnd += uiNumRows;
			psChange->bEdited = true;
		}
	}
	muiResultRows += uiNumRows;
}


//////////////////////////////////////////////////////////////////////////
//
// Rows were taken out of the result by hand: the uiNumRows rows from
// uiRow if bWholeRows, and those after uiRow if not (they were joined to
// it).  A change below them moves up, and one loses its rows among them:
// with none left it is a point.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::RowsRemoved(lsize uiRow, lsize uiNumRows, bool bWholeRows)
{
	lsize				uiChange;
	STextMergeChange*	psChange;
	lsize				uiFirst;
	lsize				uiBeforeStart;
	lsize				uiBeforeEnd;

	uiFirst = bWholeRows ? uiRow : uiRow + 1;
	for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
	{
		psChange = masChanges.Get(uiChange);
		uiBeforeStart = CountRemovedBefore(uiFirst, uiNumRows, psChange->uiResultStart);
		uiBeforeEnd = CountRemovedBefore(uiFirst, uiNumRows, psChange->uiResultEnd);
		if ((uiBeforeEnd > uiBeforeStart) || (!bWholeRows && (psChange->uiResultStart <= uiRow) && (uiRow < psChange->uiResultEnd)))
		{
			psChange->bEdited = true;
		}
		psChange->uiResultStart -= uiBeforeStart;
		psChange->uiResultEnd -= uiBeforeEnd;
	}
	muiResultRows = (muiResultRows > uiNumRows) ? muiResultRows - uiNumRows : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the uiNumRows rows from uiFirst are before row uiRow.
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::CountRemovedBefore(lsize uiFirst, lsize uiNumRows, lsize uiRow)
{
	if (uiRow <= uiFirst)
	{
		return 0;
	}
	return (uiRow - uiFirst < uiNumRows) ? uiRow - uiFirst : uiNumRows;
}


//////////////////////////////////////////////////////////////////////////
//
// The result's history starts: every state kept is forgotten, and the
// changes are kept, as they are, for the history's first state.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::KeepFirstState(size uiId)
{
	ForgetStatesFrom(0);
	KeepStateAt(0, uiId);
}


//////////////////////////////////////////////////////////////////////////
//
// What happened to the result's undo history, as its view is told it,
// after the edits it made in the text were told to Edited.
//
// An edit kept is a new state after the one before it: the states that
// were after that one (undone, and now gone from the history) are
// forgotten, and the changes are kept as they are for the new one.  An
// edit merged into the one before gives that state its new number, and
// the changes are kept again for it.  An undo or a redo puts back what was
// kept for the state it lands on, over whatever its own edits moved.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::UndoChanged(STextUndoChange* psChange)
{
	size	uiIndex;

	if (psChange->eChange == TUC_Kept)
	{
		uiIndex = FindKeptState(psChange->uiIdBefore);
		uiIndex = (uiIndex == masKeptStates.NumElements()) ? uiIndex : uiIndex + 1;
		ForgetStatesFrom(uiIndex);
		if (uiIndex == TEXT_MERGE_KEPT_STATES)
		{
			//The oldest goes, as the history's does.
			masKeptStates.RemoveAt(0, true);
			masKeptChanges.RemoveRange(0, masChanges.NumElements(), true);
			uiIndex--;
		}
		KeepStateAt(uiIndex, psChange->uiIdAfter);
	}
	else if (psChange->eChange == TUC_Merged)
	{
		uiIndex = FindKeptState(psChange->uiIdBefore);
		ForgetStatesFrom((uiIndex == masKeptStates.NumElements()) ? uiIndex : uiIndex + 1);
		KeepStateAt(uiIndex, psChange->uiIdAfter);
	}
	else
	{
		PutBackState(psChange->uiIdAfter);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the state kept for uiId, or how many are kept if none
// is.
//
//////////////////////////////////////////////////////////////////////////
size CTextMerge::FindKeptState(size uiId)
{
	size	uiIndex;

	for (uiIndex = 0; uiIndex < masKeptStates.NumElements(); uiIndex++)
	{
		if (masKeptStates.Get(uiIndex)->uiId == uiId)
		{
			return uiIndex;
		}
	}
	return masKeptStates.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The changes are kept as they are as the state at uiIndex, which is one
// there is or the one after the last.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::KeepStateAt(size uiIndex, size uiId)
{
	STextMergeKeptState*	psState;
	lsize					uiChange;

	if (uiIndex == masKeptStates.NumElements())
	{
		masKeptStates.Add();
		masKeptChanges.Resize(masKeptChanges.NumElements() + masChanges.NumElements());
	}
	psState = masKeptStates.Get(uiIndex);
	psState->uiId = uiId;
	psState->uiResultRows = muiResultRows;
	for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
	{
		*masKeptChanges.Get((lsize)uiIndex * masChanges.NumElements() + uiChange) = *(STextMergeChangeState*)masChanges.Get(uiChange);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::ForgetStatesFrom(size uiIndex)
{
	if (uiIndex < masKeptStates.NumElements())
	{
		masKeptStates.Resize(uiIndex);
		masKeptChanges.Resize((lsize)uiIndex * masChanges.NumElements());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The changes are as they were kept for the state uiId.  Nothing is done
// if none is kept for it.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::PutBackState(size uiId)
{
	size	uiIndex;
	lsize	uiChange;

	uiIndex = FindKeptState(uiId);
	if (uiIndex < masKeptStates.NumElements())
	{
		muiResultRows = masKeptStates.Get(uiIndex)->uiResultRows;
		for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
		{
			*(STextMergeChangeState*)masChanges.Get(uiChange) = *masKeptChanges.Get((lsize)uiIndex * masChanges.NumElements() + uiChange);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CTextMerge::NumKeptStates(void)
{
	return masKeptStates.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextMerge::IsStateKept(size uiId)
{
	return FindKeptState(uiId) != masKeptStates.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// A change's rows in a pane of a view: on a side, or in the result.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::GetPaneRows(STextMergeChange* psChange, ETextMergePane ePane, lsize* puiStart, lsize* puiEnd)
{
	if (ePane == TMP_Result)
	{
		*puiStart = psChange->uiResultStart;
		*puiEnd = psChange->uiResultEnd;
	}
	else
	{
		*puiStart = psChange->auiStart[(ePane == TMP_Left) ? TMT_Left : TMT_Right];
		*puiEnd = psChange->auiEnd[(ePane == TMP_Left) ? TMT_Left : TMT_Right];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The row of pane eTo that the row fRow of pane eFrom lines up with, to
// scroll one with another.  Rows are fractional.  Between the changes rows
// map one to one; inside a change a row maps across it in proportion, and
// a change with no rows in eFrom is a point whose rows in eTo are passed
// over.  A side maps to the other side through the result, so the three
// panes agree.
//
//////////////////////////////////////////////////////////////////////////
float64 CTextMerge::TransferRow(ETextMergePane eFrom, ETextMergePane eTo, float64 fRow)
{
	if (eFrom == eTo)
	{
		return fRow;
	}
	if ((eFrom != TMP_Result) && (eTo != TMP_Result))
	{
		return TransferBetween(TMP_Result, eTo, TransferBetween(eFrom, TMP_Result, fRow));
	}
	return TransferBetween(eFrom, eTo, fRow);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CTextMerge::TransferBetween(ETextMergePane eFrom, ETextMergePane eTo, float64 fRow)
{
	STextMergeChange*	psChange;
	lsize				uiChange;
	lsize				uiFromStart;
	lsize				uiFromEnd;
	lsize				uiToStart;
	lsize				uiToEnd;
	bool				bAfter;

	if (masChanges.NumElements() == 0)
	{
		return fRow;
	}

	//The change fRow is before or in, or the last one, which it is after.
	uiChange = FindChangeEndingAfter(eFrom, fRow);
	bAfter = (uiChange == masChanges.NumElements());
	psChange = masChanges.Get(bAfter ? uiChange - 1 : uiChange);
	GetPaneRows(psChange, eFrom, &uiFromStart, &uiFromEnd);
	GetPaneRows(psChange, eTo, &uiToStart, &uiToEnd);
	if (bAfter)
	{
		return fRow + ((float64)uiToEnd - (float64)uiFromEnd);
	}
	if (fRow < (float64)uiFromStart)
	{
		//In the rows before the change, which are the same in both.
		return fRow + ((float64)uiToStart - (float64)uiFromStart);
	}
	return (float64)uiToStart + (fRow - (float64)uiFromStart) * (float64)(uiToEnd - uiToStart) / (float64)(uiFromEnd - uiFromStart);
}


//////////////////////////////////////////////////////////////////////////
//
// The first change that ends, in pane ePane, after fRow: fRow is before
// it or in it.  NumChanges if none does.  The changes are in order in
// every pane, so it is a binary search.
//
//////////////////////////////////////////////////////////////////////////
lsize CTextMerge::FindChangeEndingAfter(ETextMergePane ePane, float64 fRow)
{
	lsize	uiRow;
	lsize	uiLow;
	lsize	uiHigh;
	lsize	uiMiddle;
	lsize	uiStart;
	lsize	uiEnd;

	if (fRow < 0)
	{
		return 0;
	}
	uiRow = (lsize)fRow;
	uiLow = 0;
	uiHigh = masChanges.NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = uiLow + (uiHigh - uiLow) / 2;
		GetPaneRows(masChanges.Get(uiMiddle), ePane, &uiStart, &uiEnd);
		if (uiEnd > uiRow)
		{
			uiHigh = uiMiddle;
		}
		else
		{
			uiLow = uiMiddle + 1;
		}
	}
	return uiLow;
}


//////////////////////////////////////////////////////////////////////////
//
// A line a change: what it is, then its rows in the base, on each side
// with what the side did and what has been done with it, and in the
// result, "edited" if those were edited by hand.  Rows are counted from
// zero, the last not included.
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::Print(CChars* psz)
{
	lsize				uiChange;
	STextMergeChange*	psChange;

	for (uiChange = 0; uiChange < masChanges.NumElements(); uiChange++)
	{
		psChange = masChanges.Get(uiChange);
		psz->Append(psChange->bConflict ? "conflict" : (psChange->bSame ? "same" : "change"));
		psz->Append(" base ")->Append((uint64)psChange->auiStart[TMT_Base])->Append('-')->Append((uint64)psChange->auiEnd[TMT_Base]);
		PrintSide(psz, "left", psChange, TMS_Left);
		PrintSide(psz, "right", psChange, TMS_Right);
		psz->Append("; result ")->Append((uint64)psChange->uiResultStart)->Append('-')->Append((uint64)psChange->uiResultEnd);
		if (psChange->bEdited)
		{
			psz->Append(" edited");
		}
		psz->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::PrintSide(CChars* psz, const char* szName, STextMergeChange* psChange, ETextMergeSide eSide)
{
	ETextMergeText	eText;

	eText = GetTextMergeText(eSide);
	psz->Append("; ")->Append(szName)->Append(' ')->Append((uint64)psChange->auiStart[eText])->Append('-')->Append((uint64)psChange->auiEnd[eText]);
	psz->Append(' ')->Append(gaszTextMergeKinds[psChange->aeKind[eSide]])->Append(gaszTextMergeStates[psChange->aeState[eSide]]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}

