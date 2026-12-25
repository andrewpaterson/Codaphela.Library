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
#include "ArrayElementNotFound.h"
#include "ArraySize.h"
#include "StringHelper.h"
#include "UndoLog.h"


//////////////////////////////////////////////////////////////////////////
//
// Group numbers start at 0, a step's uiUndone at 1.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Init(size uiMaximum)
{
	masSteps.Init();
	muiNextGroup = 0;
	muiGroupDepth = 0;
	muiOpenGroup = 0;
	muiUndoCount = 0;
	muiMaximum = (uiMaximum > 0) ? uiMaximum : 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Kill(void)
{
	Clear();
	masSteps.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets every step.  An open group stays open.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Clear(void)
{
	size	i;

	for (i = 0; i < masSteps.NumElements(); i++)
	{
		masSteps.Get(i)->szContent.Kill();
		masSteps.Get(i)->szRenamed.Kill();
		masSteps.Get(i)->szDocument.Kill();
	}
	masSteps.RemoveRange(0, masSteps.NumElements());
	muiUndoCount = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The edits until the matching EndGroup are one group.  Groups nest: the
// outermost is the group.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::BeginGroup(void)
{
	if (muiGroupDepth == 0)
	{
		muiOpenGroup = TakeGroup();
	}
	muiGroupDepth++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::EndGroup(void)
{
	if (muiGroupDepth > 0)
	{
		muiGroupDepth--;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szDocument was edited from state uiIdBefore to uiIdAfter.  Its undone
// steps can't be redone any more.  The oldest step is dropped past the
// maximum.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Kept(const char* szDocument, size uiIdBefore, size uiIdAfter)
{
	DropUndone(szDocument);
	AddStep(szDocument, uiIdBefore, uiIdAfter);
}


//////////////////////////////////////////////////////////////////////////
//
// szOldDocument was renamed szNewDocument (its file was): a step of its
// own, in the open group if there is one, which the log's user undoes by
// renaming it back.  The documents' edits are kept under the new name by
// RenameDocument, which the user calls too.  Undone steps of either
// name can't be redone any more.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Renamed(const char* szOldDocument, const char* szNewDocument)
{
	SUndoLogStep*	psStep;

	DropUndone(szOldDocument);
	DropUndone(szNewDocument);
	psStep = AddStep(szOldDocument, 0, 0);
	psStep->szRenamed.Set(szNewDocument);
	psStep->bRename = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A document was made, beside another (a file made for what a
// refactoring moved to it, beside the file it came from): a step of its
// own, in the open group with the edits made with it.  Undoing it is for
// the log's user, who takes the document away and keeps its text in the
// step; redoing it makes it again.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Created(const char* szDocument, const char* szBeside)
{
	SUndoLogStep*	psStep;

	DropUndone(szDocument);
	psStep = AddStep(szDocument, 0, 0);
	psStep->szRenamed.Set(szBeside);
	psStep->bCreated = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A document was taken away (a file deleted), with the text it had and
// the document it was beside: a step of its own, in the open group.
// Undoing it is for the log's user, who makes the document again with
// the text; redoing it takes it away again.  Its edits are forgotten, as
// a closed document's are.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Deleted(const char* szDocument, const char* szBeside, const char* szContent)
{
	SUndoLogStep*	psStep;

	DropUndone(szDocument);
	RemoveDocument(szDocument);
	psStep = AddStep(szDocument, 0, 0);
	psStep->szRenamed.Set(szBeside);
	psStep->szContent.Set(szContent);
	psStep->bDeleted = true;
}


//////////////////////////////////////////////////////////////////////////
//
// szDocument's undone steps, and undone renames from or to it, dropped:
// a new step of it means they can't be redone.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::DropUndone(const char* szDocument)
{
	SUndoLogStep*	psStep;
	size			i;

	for (i = masSteps.NumElements(); i > 0; i--)
	{
		psStep = masSteps.Get(i - 1);
		if ((psStep->uiUndone != 0) && ((StringCompare(psStep->szDocument.Text(), szDocument) == 0) || (psStep->bRename && (StringCompare(psStep->szRenamed.Text(), szDocument) == 0))))
		{
			RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next group's number.  A 16 bit size comes round after 65,535 of them:
// MAX_SIZE is left out, as it means no group.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::TakeGroup(void)
{
	size	uiGroup;

	uiGroup = muiNextGroup;
	muiNextGroup = (uiGroup == MAX_SIZE - 1) ? 0 : uiGroup + 1;
	return uiGroup;
}


//////////////////////////////////////////////////////////////////////////
//
// A step added, in the open group or a group of its own.  The oldest
// step is dropped past the maximum (the step added is never dropped: the
// maximum is at least one).
//
//////////////////////////////////////////////////////////////////////////
SUndoLogStep* CUndoLog::AddStep(const char* szDocument, size uiIdBefore, size uiIdAfter)
{
	SUndoLogStep*	psStep;

	psStep = masSteps.Add();
	psStep->szDocument.Init(szDocument);
	psStep->szRenamed.Init();
	psStep->szContent.Init();
	psStep->bCreated = false;
	psStep->bDeleted = false;
	psStep->uiIdBefore = uiIdBefore;
	psStep->uiIdAfter = uiIdAfter;
	psStep->uiUndone = 0;
	psStep->bRename = false;
	if (muiGroupDepth > 0)
	{
		psStep->uiGroup = muiOpenGroup;
	}
	else
	{
		psStep->uiGroup = TakeGroup();
	}

	while (masSteps.NumElements() > muiMaximum)
	{
		RemoveAt(0);
	}
	return masSteps.Tail();
}


//////////////////////////////////////////////////////////////////////////
//
// szDocument's last edit, which left it in state uiIdBefore, was merged
// with the next (typing), leaving it in state uiIdAfter.  If it isn't
// logged (it was dropped) neither is the merged edit: the document has no
// state uiIdBefore any more for an undo of it to go back to.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::Merged(const char* szDocument, size uiIdBefore, size uiIdAfter)
{
	size	uiIndex;

	uiIndex = FindStep(szDocument, MAX_SIZE, uiIdBefore, false);
	if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
	{
		masSteps.Get(uiIndex)->uiIdAfter = uiIdAfter;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szDocument's own undo went from state uiIdBefore back to uiIdAfter.
// The step is marked undone.  Returns its group, MAX_SIZE if it isn't
// logged.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::Undone(const char* szDocument, size uiIdBefore, size uiIdAfter)
{
	size	uiIndex;

	uiIndex = FindStep(szDocument, uiIdAfter, uiIdBefore, false);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return MarkSteps(szDocument, uiIdBefore, uiIdAfter, false);
	}
	MarkUndone(uiIndex);
	return masSteps.Get(uiIndex)->uiGroup;
}


//////////////////////////////////////////////////////////////////////////
//
// szDocument's own redo went from state uiIdBefore forward to uiIdAfter.
// The step is marked done again.  Returns its group, MAX_SIZE if it isn't
// logged.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::Redone(const char* szDocument, size uiIdBefore, size uiIdAfter)
{
	size	uiIndex;

	uiIndex = FindStep(szDocument, uiIdBefore, uiIdAfter, true);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		return MarkSteps(szDocument, uiIdBefore, uiIdAfter, true);
	}
	MarkRedone(uiIndex);
	return masSteps.Get(uiIndex)->uiGroup;
}


//////////////////////////////////////////////////////////////////////////
//
// szDocument went from state uiIdFrom to uiIdTo over several edits at
// once: each is marked undone, or done again if bRedo.  They are followed
// from one state to the next; if that doesn't come to uiIdTo none is
// marked.  Returns the last one's group, MAX_SIZE for none.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::MarkSteps(const char* szDocument, size uiIdFrom, size uiIdTo, bool bRedo)
{
	CArraySize		auiSteps;
	SUndoLogStep*	psStep;
	size			uiGroup;
	size			uiId;
	size			i;

	auiSteps.Init();
	uiId = uiIdFrom;
	for (i = 0; (i < masSteps.NumElements()) && (uiId != uiIdTo); i++)
	{
		//Undone from the newest back, done again from the oldest on.
		psStep = masSteps.Get(bRedo ? i : (masSteps.NumElements() - 1 - i));
		if (!psStep->bRename && !psStep->bCreated && !psStep->bDeleted && ((psStep->uiUndone != 0) == bRedo) && ((bRedo ? psStep->uiIdBefore : psStep->uiIdAfter) == uiId) && (StringCompare(psStep->szDocument.Text(), szDocument) == 0))
		{
			uiId = bRedo ? psStep->uiIdAfter : psStep->uiIdBefore;
			auiSteps.Add(bRedo ? i : (masSteps.NumElements() - 1 - i));
		}
	}

	uiGroup = MAX_SIZE;
	if (uiId == uiIdTo)
	{
		for (i = 0; i < auiSteps.NumElements(); i++)
		{
			if (bRedo)
			{
				MarkRedone(auiSteps.GetValue(i));
			}
			else
			{
				MarkUndone(auiSteps.GetValue(i));
			}
			uiGroup = masSteps.Get(auiSteps.GetValue(i))->uiGroup;
		}
	}
	auiSteps.Kill();
	return uiGroup;
}


//////////////////////////////////////////////////////////////////////////
//
// The document is called szNewDocument now (its file was renamed): its
// edits are kept under its new name.  Renames are left as they were.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::RenameDocument(const char* szOldDocument, const char* szNewDocument)
{
	size	i;

	for (i = 0; i < masSteps.NumElements(); i++)
	{
		if (!masSteps.Get(i)->bRename && (StringCompare(masSteps.Get(i)->szDocument.Text(), szOldDocument) == 0))
		{
			masSteps.Get(i)->szDocument.Set(szNewDocument);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The document closed, its undo stack with it: its edits are forgotten.
// A rename isn't the document's, it is undone on the disk: it stays.
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::RemoveDocument(const char* szDocument)
{
	size	i;

	for (i = masSteps.NumElements(); i > 0; i--)
	{
		if (!masSteps.Get(i - 1)->bRename && !masSteps.Get(i - 1)->bCreated && !masSteps.Get(i - 1)->bDeleted && (StringCompare(masSteps.Get(i - 1)->szDocument.Text(), szDocument) == 0))
		{
			RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The group of the newest step not undone, MAX_SIZE if every step is.
// Its steps not undone are undone newest first.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::FindUndoGroup(void)
{
	size	i;

	for (i = masSteps.NumElements(); i > 0; i--)
	{
		if (masSteps.Get(i - 1)->uiUndone == 0)
		{
			return masSteps.Get(i - 1)->uiGroup;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// The group of the step undone last, MAX_SIZE if none is undone.  Its
// undone steps are redone oldest first.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::FindRedoGroup(void)
{
	size			i;
	size			uiLatest;
	SUndoLogStep*	psStep;
	size			uiGroup;

	uiLatest = 0;
	uiGroup = MAX_SIZE;
	for (i = 0; i < masSteps.NumElements(); i++)
	{
		psStep = masSteps.Get(i);
		if (psStep->uiUndone > uiLatest)
		{
			uiLatest = psStep->uiUndone;
			uiGroup = psStep->uiGroup;
		}
	}
	return uiGroup;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::MarkUndone(size uiIndex)
{
	muiUndoCount++;
	masSteps.Get(uiIndex)->uiUndone = muiUndoCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::MarkRedone(size uiIndex)
{
	masSteps.Get(uiIndex)->uiUndone = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The newest step of szDocument from uiIdBefore (any, MAX_SIZE) to
// uiIdAfter, undone or not.
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::FindStep(const char* szDocument, size uiIdBefore, size uiIdAfter, bool bUndone)
{
	size			i;
	SUndoLogStep*	psStep;

	for (i = masSteps.NumElements(); i > 0; i--)
	{
		psStep = masSteps.Get(i - 1);
		if (!psStep->bRename && !psStep->bCreated && !psStep->bDeleted && (psStep->uiIdAfter == uiIdAfter) && ((uiIdBefore == MAX_SIZE) || (psStep->uiIdBefore == uiIdBefore)) &&
			((psStep->uiUndone != 0) == bUndone) && (StringCompare(psStep->szDocument.Text(), szDocument) == 0))
		{
			return i - 1;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUndoLog::RemoveAt(size uiIndex)
{
	masSteps.Get(uiIndex)->szContent.Kill();
	masSteps.Get(uiIndex)->szRenamed.Kill();
	masSteps.Get(uiIndex)->szDocument.Kill();
	masSteps.RemoveAt(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CUndoLog::NumSteps(void) const { return masSteps.NumElements(); }
SUndoLogStep* CUndoLog::Get(size uiIndex) { return masSteps.Get(uiIndex); }
bool CUndoLog::IsUndone(size uiIndex) { return masSteps.Get(uiIndex)->uiUndone != 0; }
bool CUndoLog::IsRename(size uiIndex) { return masSteps.Get(uiIndex)->bRename; }
bool CUndoLog::IsCreated(size uiIndex) { return masSteps.Get(uiIndex)->bCreated; }
bool CUndoLog::IsDeleted(size uiIndex) { return masSteps.Get(uiIndex)->bDeleted; }

