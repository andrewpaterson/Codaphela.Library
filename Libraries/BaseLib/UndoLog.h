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


//One step of an undo log: an edit, a rename, or a document made or removed.
struct SUndoLogStep
{
	CChars	szDocument;
	CChars	szRenamed;		//A rename's new name, or the document one made or removed was beside.  Empty for an edit.
	CChars	szContent;		//The text of a document removed, or of one made while its making is undone.
	size	uiIdBefore;
	size	uiIdAfter;
	size	uiGroup;
	size	uiUndone;
	bool	bRename;
	bool	bCreated;
	bool	bDeleted;
};


typedef CArrayTemplate<SUndoLogStep>	CArrayUndoLogStep;


//The edits of many documents in the order they were made, in groups.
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
	size			MarkSteps(const char* szDocument, size uiIdFrom, size uiIdTo, bool bRedo);
	void			RemoveAt(size uiIndex);
	size			TakeGroup(void);
	SUndoLogStep*	AddStep(const char* szDocument, size uiIdBefore, size uiIdAfter);
	void			DropUndone(const char* szDocument);
};


#endif // __UNDO_LOG_H__

