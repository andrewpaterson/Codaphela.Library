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
#include <string.h>
#include "Timer.h"
#include "ArrayElementNotFound.h"
#include "StringHelper.h"
#include "TextUndo.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Init(void)
{
	mcStack.Init();
	mbEditStarted = false;
	muiEditCaret = 0;
	muiEditAnchor = MAX_SIZE;
	mbTyping = false;
	mbLastTyping = false;
	mcTyped = '\0';
	mcLastTyped = '\0';
	muiTypedAt = 0;
	muiTypedEnd = 0;
	miTypedTime = 0;
	miTypingPause = TEXT_UNDO_TYPING_PAUSE;
	mbLoading = false;
	masEditing.Init();
	masPlaces.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Kill(void)
{
	masPlaces.Kill();
	masEditing.Kill();
	mcStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit begins (typing, deleting, pasting ...): the caret and selection
// are noted as they are, before it moves them or changes the text, for
// undo to put back.  Not while an undo or redo is loading.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::BeginEdit(size uiCaret, size uiAnchor)
{
	if (!mbLoading)
	{
		mbEditStarted = true;
		muiEditCaret = uiCaret;
		muiEditAnchor = uiAnchor;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edit being made is c typed at uiAt (MAX_SIZE when it replaces a
// selection).
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Typed(char c, size uiAt)
{
	mbTyping = true;
	mcTyped = c;
	muiTypedAt = uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit being made has taken uiRemoved bytes out of the text at uiStart
// and put uiInserted in there.  A place it touches grows to have it, so
// masEditing stays in order with something unchanged between each two.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Changed(size uiStart, size uiRemoved, size uiInserted)
{
	STextUndoPlace*	psPlace;
	STextUndoPlace	sChanged;
	size			uiFirst;
	size			uiEnd;
	size			uiPlaceEnd;
	size			i;

	if (mbLoading)
	{
		return;
	}

	//Where it is in the text before the edit: as far past the place before it as it is now.
	uiEnd = uiStart + uiRemoved;
	sChanged.uiFrom = uiStart;
	sChanged.uiFromLength = uiRemoved;
	sChanged.uiTo = uiStart;
	sChanged.uiToLength = uiRemoved;
	sChanged.uiId = 0;
	for (uiFirst = 0; uiFirst < masEditing.NumElements(); uiFirst++)
	{
		psPlace = masEditing.Get(uiFirst);
		uiPlaceEnd = psPlace->uiTo + psPlace->uiToLength;
		if (uiPlaceEnd >= uiStart)
		{
			break;
		}
		sChanged.uiFrom = psPlace->uiFrom + psPlace->uiFromLength + (uiStart - uiPlaceEnd);
	}

	while (uiFirst < masEditing.NumElements())
	{
		psPlace = masEditing.Get(uiFirst);
		if (psPlace->uiTo > uiEnd)
		{
			break;
		}
		uiPlaceEnd = psPlace->uiTo + psPlace->uiToLength;
		if (psPlace->uiTo < sChanged.uiTo)
		{
			sChanged.uiTo = psPlace->uiTo;
			sChanged.uiFrom = psPlace->uiFrom;
		}
		if (uiPlaceEnd > uiEnd)
		{
			uiEnd = uiPlaceEnd;
		}
		sChanged.uiToLength = uiEnd - sChanged.uiTo;
		sChanged.uiFromLength = psPlace->uiFrom + psPlace->uiFromLength + (uiEnd - uiPlaceEnd) - sChanged.uiFrom;
		masEditing.RemoveAt(uiFirst, true);
	}
	sChanged.uiToLength = sChanged.uiToLength - uiRemoved + uiInserted;
	*masEditing.InsertAt(uiFirst) = sChanged;
	for (i = uiFirst + 1; i < masEditing.NumElements(); i++)
	{
		masEditing.Get(i)->uiTo = masEditing.Get(i)->uiTo - uiRemoved + uiInserted;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The text after an edit, with the caret and selection after it, is kept:
// a new state or, typing on, the state of the typing before it.  The edit
// is then over.
//
//////////////////////////////////////////////////////////////////////////
ETextUndoKeep CTextUndo::Keep(char* szText, size uiCaret, size uiAnchor)
{
	ETextUndoKeep	eKeep;
	int64			iNow;
	size			auiMarks[UNDO_STACK_MARKS];

	if (mbLoading)
	{
		DropEdit();
		return TUK_None;
	}
	if (!mbEditStarted)
	{
		muiEditCaret = uiCaret;
		muiEditAnchor = uiAnchor;
	}
	auiMarks[0] = muiEditCaret;
	auiMarks[1] = muiEditAnchor;
	auiMarks[2] = uiCaret;
	auiMarks[3] = uiAnchor;
	iNow = GetDebugTickCount();

	if (mcStack.NumSnapshots() == 0)
	{
		mcStack.Push(szText, false, auiMarks);
		eKeep = TUK_Started;
	}
	else if (MergesTyping(iNow))
	{
		//The merged edit's caret before is the first typing's.
		auiMarks[0] = mcStack.GetMarks(mcStack.GetCurrent())[0];
		auiMarks[1] = mcStack.GetMarks(mcStack.GetCurrent())[1];
		mcStack.ReplaceCurrent(szText, auiMarks);
		eKeep = TUK_Merged;
	}
	else
	{
		mcStack.Push(szText, false, auiMarks);
		KeepPlaces();
		eKeep = TUK_Pushed;
	}
	masEditing.ReInit();

	mbLastTyping = mbTyping;
	mcLastTyped = mcTyped;
	muiTypedEnd = uiCaret;
	if (mbTyping)
	{
		miTypedTime = iNow;
	}
	mbTyping = false;
	mbEditStarted = false;
	return eKeep;
}


//////////////////////////////////////////////////////////////////////////
//
// The text is kept as a new state though no edit changed it, for a change
// that isn't the text's: something its view holds beside it, which an undo
// to the state before then takes back alone.  It is no part of typing
// before it or after it.  An edit being made is dropped.
//
//////////////////////////////////////////////////////////////////////////
ETextUndoKeep CTextUndo::KeepState(char* szText, size uiCaret, size uiAnchor)
{
	DropEdit();
	return Keep(szText, uiCaret, uiAnchor);
}


//////////////////////////////////////////////////////////////////////////
//
// The current state is given the places the edit changed, if there is more
// than one: the one difference from the state before finds a single one.
// Those of states no longer in the history are dropped.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::KeepPlaces(void)
{
	STextUndoPlace*	psPlace;
	size			uiKept;
	size			uiId;
	size			i;
	bool			bKept;

	uiKept = 0;
	uiId = 0;
	bKept = false;
	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psPlace = masPlaces.Get(i);
		if ((i == 0) || (psPlace->uiId != uiId))
		{
			uiId = psPlace->uiId;
			bKept = mcStack.FindId(uiId) != ARRAY_ELEMENT_NOT_FOUND;
		}
		if (bKept)
		{
			*masPlaces.Get(uiKept) = *psPlace;
			uiKept++;
		}
	}
	while (masPlaces.NumElements() > uiKept)
	{
		masPlaces.RemoveTail();
	}

	for (i = 0; (masEditing.NumElements() > 1) && (i < masEditing.NumElements()); i++)
	{
		psPlace = masPlaces.Add();
		*psPlace = *masEditing.Get(i);
		psPlace->uiId = mcStack.GetCurrentId();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Typing goes on the state before it if that is the newest state and the
// typing before's (not the state the history starts with), the character
// is typed where the last left the caret, soon enough, and it isn't a new
// line or the space after a word.
//
//////////////////////////////////////////////////////////////////////////
bool CTextUndo::MergesTyping(int64 iNow)
{
	size	uiCurrent;

	uiCurrent = mcStack.GetCurrent();
	if ((uiCurrent == 0) || (uiCurrent != mcStack.NumSnapshots() - 1))
	{
		return false;
	}
	if (!mbTyping || !mbLastTyping || (muiTypedAt != muiTypedEnd) || ((iNow - miTypedTime) >= miTypingPause))
	{
		return false;
	}
	if ((mcTyped == '\n') || (mcTyped == '\r'))
	{
		return false;
	}
	return !((mcTyped == ' ') && (mcLastTyped != ' '));
}


//////////////////////////////////////////////////////////////////////////
//
// The edit being made isn't kept (the text didn't change, or can't).
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::DropEdit(void)
{
	mbTyping = false;
	mbEditStarted = false;
	masEditing.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The history is forgotten.  It starts again with szText, with the caret
// and selection it has, or is empty if szText is NULL.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Clear(char* szText, size uiCaret, size uiAnchor)
{
	mcStack.Clear();
	masPlaces.ReInit();
	mbLastTyping = false;
	DropEdit();
	if (szText)
	{
		Keep(szText, uiCaret, uiAnchor);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The state the text would go back to (FindUndo) or forward to
// (FindRedo), ARRAY_ELEMENT_NOT_FOUND if there is none.
//
//////////////////////////////////////////////////////////////////////////
size CTextUndo::FindUndo(void) { return mcStack.FindUndo(false); }
size CTextUndo::FindRedo(void) { return mcStack.FindRedo(false); }
size CTextUndo::FindId(size uiId) { return mcStack.FindId(uiId); }
size CTextUndo::GetCurrentId(void) { return mcStack.GetCurrentId(); }
void CTextUndo::SetTypingPause(int32 iMilliseconds) { miTypingPause = iMilliseconds; }
bool CTextUndo::IsEditStarted(void) const { return mbEditStarted; }


//////////////////////////////////////////////////////////////////////////
//
// Whether state uiIndex can be loaded: it is in the history and isn't
// the current state.
//
//////////////////////////////////////////////////////////////////////////
bool CTextUndo::CanLoad(size uiIndex)
{
	return (uiIndex != ARRAY_ELEMENT_NOT_FOUND) && (uiIndex < mcStack.NumSnapshots()) && (uiIndex != mcStack.GetCurrent());
}


//////////////////////////////////////////////////////////////////////////
//
// Loading state uiIndex undoes (it is before the current state) rather
// than redoes.
//
//////////////////////////////////////////////////////////////////////////
bool CTextUndo::IsUndo(size uiIndex)
{
	return uiIndex < mcStack.GetCurrent();
}


//////////////////////////////////////////////////////////////////////////
//
// State uiIndex's text, and where the caret and selection go: as they
// were before the first edit undone, or after the last edit redone, kept
// in the text.  The selection is MAX_SIZE if there is none.
//
//////////////////////////////////////////////////////////////////////////
char* CTextUndo::GetLoadText(size uiIndex, size* puiCaret, size* puiAnchor)
{
	char*	szText;
	size*	pauiMarks;
	size	uiLength;

	szText = mcStack.Get(uiIndex);
	uiLength = StrLen(szText);
	if (IsUndo(uiIndex))
	{
		pauiMarks = mcStack.GetMarks(uiIndex + 1);
		*puiCaret = pauiMarks[0];
		*puiAnchor = pauiMarks[1];
	}
	else
	{
		pauiMarks = mcStack.GetMarks(uiIndex);
		*puiCaret = pauiMarks[2];
		*puiAnchor = pauiMarks[3];
	}

	if (*puiCaret > uiLength)
	{
		*puiCaret = uiLength;
	}
	if ((*puiAnchor != MAX_SIZE) && ((*puiAnchor > uiLength) || (*puiAnchor == *puiCaret)))
	{
		*puiAnchor = MAX_SIZE;
	}
	return szText;
}


//////////////////////////////////////////////////////////////////////////
//
// Where szText, the editor's, changes to become szTarget, state uiIndex's:
// each place the edit between them changed, uiFrom in szText and uiTo in
// szTarget, in order.  One place, all that differs, if the state isn't next
// to the current one or the edit's places aren't kept.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::FindPlaces(size uiIndex, char* szText, size uiLength, char* szTarget, size uiTargetLength, CArrayTextUndoPlaces* pasDest)
{
	STextUndoPlace*	psPlace;
	size			uiPrefix;
	size			uiSuffix;
	size			i;

	if (!FindKeptPlaces(uiIndex, szText, uiLength, szTarget, uiTargetLength, pasDest))
	{
		pasDest->ReInit();
		psPlace = pasDest->Add();
		psPlace->uiFrom = 0;
		psPlace->uiFromLength = uiLength;
		psPlace->uiTo = 0;
		psPlace->uiToLength = uiTargetLength;
		psPlace->uiId = 0;
	}
	for (i = 0; i < pasDest->NumElements(); i++)
	{
		psPlace = pasDest->Get(i);
		FindDifference(&szText[psPlace->uiFrom], psPlace->uiFromLength, &szTarget[psPlace->uiTo], psPlace->uiToLength, &uiPrefix, &uiSuffix);
		psPlace->uiFrom += uiPrefix;
		psPlace->uiTo += uiPrefix;
		psPlace->uiFromLength -= uiPrefix + uiSuffix;
		psPlace->uiToLength -= uiPrefix + uiSuffix;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The places kept for the edit between the current state and uiIndex's, from
// szText to szTarget.  False if there are none, or if the text between them
// isn't the same in both (it was changed other than by an edit).
//
//////////////////////////////////////////////////////////////////////////
bool CTextUndo::FindKeptPlaces(size uiIndex, char* szText, size uiLength, char* szTarget, size uiTargetLength, CArrayTextUndoPlaces* pasDest)
{
	STextUndoPlace*	psKept;
	STextUndoPlace*	psPlace;
	size			uiCurrent;
	size			uiId;
	size			uiFrom;
	size			uiTo;
	size			uiSame;
	size			i;
	bool			bUndo;

	uiCurrent = mcStack.GetCurrent();
	bUndo = IsUndo(uiIndex);
	if ((uiIndex + 1 != uiCurrent) && (uiCurrent + 1 != uiIndex))
	{
		return false;
	}

	uiId = mcStack.GetId(bUndo ? uiCurrent : uiIndex);
	uiFrom = 0;
	uiTo = 0;
	for (i = 0; i < masPlaces.NumElements(); i++)
	{
		psKept = masPlaces.Get(i);
		if (psKept->uiId != uiId)
		{
			continue;
		}
		psPlace = pasDest->Add();
		psPlace->uiFrom = bUndo ? psKept->uiTo : psKept->uiFrom;
		psPlace->uiFromLength = bUndo ? psKept->uiToLength : psKept->uiFromLength;
		psPlace->uiTo = bUndo ? psKept->uiFrom : psKept->uiTo;
		psPlace->uiToLength = bUndo ? psKept->uiFromLength : psKept->uiToLength;
		psPlace->uiId = uiId;

		uiSame = psPlace->uiFrom - uiFrom;
		if ((psPlace->uiTo - uiTo != uiSame) || (psPlace->uiFrom + psPlace->uiFromLength > uiLength) || (psPlace->uiTo + psPlace->uiToLength > uiTargetLength) ||
			(memcmp(&szText[uiFrom], &szTarget[uiTo], uiSame) != 0))
		{
			return false;
		}
		uiFrom = psPlace->uiFrom + psPlace->uiFromLength;
		uiTo = psPlace->uiTo + psPlace->uiToLength;
	}
	uiSame = uiLength - uiFrom;
	return (pasDest->NumElements() > 0) && (uiTargetLength - uiTo == uiSame) && (memcmp(&szText[uiFrom], &szTarget[uiTo], uiSame) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the caret goes when state uiIndex is loaded (as GetLoadText says,
// without making its text): where the edit undone or redone was made.
//
//////////////////////////////////////////////////////////////////////////
size CTextUndo::GetLoadCaret(size uiIndex)
{
	return IsUndo(uiIndex) ? mcStack.GetMarks(uiIndex + 1)[0] : mcStack.GetMarks(uiIndex)[2];
}


//////////////////////////////////////////////////////////////////////////
//
// State uiIndex's text is the editor's: the history is at it, and edits
// aren't kept until Loaded.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Loading(size uiIndex)
{
	mcStack.MoveTo(uiIndex);
	mbLoading = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The load is done, the caret at uiCaret.  Typing after it starts a new
// edit.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::Loaded(size uiCaret)
{
	mbLoading = false;
	mbLastTyping = false;
	muiTypedEnd = uiCaret;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of szText's start (*puiPrefix) and end (*puiSuffix) szTarget
// has too, so only what is between changes.  The difference starts and
// ends on whole UTF-8 characters.
//
//////////////////////////////////////////////////////////////////////////
void CTextUndo::FindDifference(char* szText, size uiLength, char* szTarget, size uiTargetLength, size* puiPrefix, size* puiSuffix)
{
	size	uiPrefix;
	size	uiSuffix;

	uiPrefix = 0;
	while ((uiPrefix < uiLength) && (uiPrefix < uiTargetLength) && (szText[uiPrefix] == szTarget[uiPrefix]))
	{
		uiPrefix++;
	}
	uiSuffix = 0;
	while ((uiSuffix < uiLength - uiPrefix) && (uiSuffix < uiTargetLength - uiPrefix) && (szText[uiLength - 1 - uiSuffix] == szTarget[uiTargetLength - 1 - uiSuffix]))
	{
		uiSuffix++;
	}

	while ((uiPrefix > 0) && ((szTarget[uiPrefix] & 0xC0) == 0x80))
	{
		uiPrefix--;
	}
	while ((uiSuffix > 0) && ((szTarget[uiTargetLength - uiSuffix] & 0xC0) == 0x80))
	{
		uiSuffix--;
	}
	*puiPrefix = uiPrefix;
	*puiSuffix = uiSuffix;
}

