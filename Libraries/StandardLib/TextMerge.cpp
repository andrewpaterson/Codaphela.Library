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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::Kill(void)
{
	lsize	ui;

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
// A line a change: what it is, then its rows in the base, on each side
// with what the side did and what has been done with it, and in the
// result.  Rows are counted from zero, the last not included.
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
		psz->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextMerge::PrintSide(CChars* psz, const char* szName, STextMergeChange* psChange, ETextMergeSide eSide)
{
	static const char*	aszKinds[] = { "unchanged", "inserted", "deleted", "modified" };
	static const char*	aszStates[] = { "", " waiting", " taken", " ignored" };
	ETextMergeText		eText;

	eText = GetTextMergeText(eSide);
	psz->Append("; ")->Append(szName)->Append(' ')->Append((uint64)psChange->auiStart[eText])->Append('-')->Append((uint64)psChange->auiEnd[eText]);
	psz->Append(' ')->Append(aszKinds[psChange->aeKind[eSide]])->Append(aszStates[psChange->aeState[eSide]]);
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

