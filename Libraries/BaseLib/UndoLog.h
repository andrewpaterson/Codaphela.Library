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
#ifndef __UNDO_LOG_H__
#define __UNDO_LOG_H__
#include "Chars.h"
#include "ArrayTemplate.h"


//The most steps an undo log keeps; the oldest are dropped.
#define UNDO_LOG_MAXIMUM	1000


//An edit of one document, its undo stack's snapshot ids before and after it, the group it was made in and, if it has
//been undone, when (the log's count of undos when it was, 0 if it hasn't been).  Or a document renamed (a file
//renamed): szDocument its old name and szRenamed its new one, its ids 0; the log's user renames it back to undo it.
//Or a document made (a file made for what was moved to it): szDocument its name and szRenamed the document it was
//made beside, its ids 0; the log's user takes it away to undo it, keeping its text here (szContent), and makes it
//again with that text to redo it.  It stays in the log when its document is closed.  Or a document taken away (a
//file deleted with the class that was all it had): the same the other way round, its text kept from the start; the
//log's user makes it again to undo it and takes it away to redo it.
struct SUndoLogStep
{
	CChars	szDocument;
	CChars	szRenamed;		//Empty for an edit.
	CChars	szContent;		//A document made: its text, while its making is undone.
	size	uiIdBefore;
	size	uiIdAfter;
	size	uiGroup;
	size	uiUndone;
	bool	bRename;
	bool	bCreated;
	bool	bDeleted;
};


typedef CArrayTemplate<SUndoLogStep>	CArrayUndoLogStep;


//The edits of many documents, each with its own undo stack (CUndoStack), in the order they were made: an undo across
//them all, like IntelliJ's global undo.  The log only records; the editor undoes each document's step with its own
//undo stack (going to the step's uiIdBefore, or back to its uiIdAfter for a redo) and tells the log.
//
//The edits made between BeginGroup and EndGroup, of any number of documents (a reload of every changed file, a rename),
//are one group: undoing or redoing one of them undoes or redoes them all.  Every other edit is a group of its own.
//
//FindUndoGroup is the group of the newest edit not undone; FindRedoGroup the group undone last.  Undoing a document's
//edit with its own undo is told with Undone, which finds the step and returns its group, so the rest of the group can
//be undone too.  A new edit of a document drops its undone steps, they can't be redone any more.
//Design page: Docs/libraries/baselib/text-editing.md
class CUndoLog
{
protected:
	CArrayUndoLogStep	masSteps;
	size				muiNextGroup;
	size				muiGroupDepth;  //BeginGroup less EndGroup calls.
	size				muiOpenGroup;  //The group edits go into while muiGroupDepth isn't 0.
	size				muiUndoCount;
	size				muiMaximum;

public:
	void			Init(size uiMaximum = UNDO_LOG_MAXIMUM);
	void			Kill(void);

	void			Clear(void);
	void			BeginGroup(void);
	void			EndGroup(void);

	void			Kept(const char* szDocument, size uiIdBefore, size uiIdAfter);
	void			Merged(const char* szDocument, size uiIdBefore, size uiIdAfter);
	void			Renamed(const char* szOldDocument, const char* szNewDocument);
	void			Created(const char* szDocument, const char* szBeside);
	void			Deleted(const char* szDocument, const char* szBeside, const char* szContent);
	size			Undone(const char* szDocument, size uiIdBefore, size uiIdAfter);
	size			Redone(const char* szDocument, size uiIdBefore, size uiIdAfter);
	void			RemoveDocument(const char* szDocument);
	void			RenameDocument(const char* szOldDocument, const char* szNewDocument);

	size			FindUndoGroup(void);
	size			FindRedoGroup(void);
	void			MarkUndone(size uiIndex);
	void			MarkRedone(size uiIndex);

	size			NumSteps(void) const;
	SUndoLogStep*	Get(size uiIndex);
	bool			IsUndone(size uiIndex);
	bool			IsRename(size uiIndex);
	bool			IsCreated(size uiIndex);
	bool			IsDeleted(size uiIndex);

protected:
	size			FindStep(const char* szDocument, size uiIdBefore, size uiIdAfter, bool bUndone);
	void			RemoveAt(size uiIndex);
	SUndoLogStep*	AddStep(const char* szDocument, size uiIdBefore, size uiIdAfter);
	void			DropUndone(const char* szDocument);
};


#endif // __UNDO_LOG_H__

