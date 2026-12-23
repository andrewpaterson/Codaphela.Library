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
#ifndef __UNDO_STACK_H__
#define __UNDO_STACK_H__
#include "Chars.h"
#include "QueueTemplate.h"
#include "ArrayTemplate.h"


//The most snapshots an undo stack keeps; the oldest are dropped.
#define UNDO_STACK_MAXIMUM	100

//The numbers kept with each snapshot for whoever pushed it (a text's caret and selection before and after the edit).
#define UNDO_STACK_MARKS	4


//One saved state of an undo stack, kept as how it differs from the next.
struct SUndoSnapshot
{
	CChars	szMiddle;
	size	uiPrefix;
	size	uiSuffix;
	bool	bSelectionOnly;
	size	uiId;
	size	auiMarks[UNDO_STACK_MARKS];
};


typedef CQueueTemplate<SUndoSnapshot>	CQueueUndoSnapshot;


//The states saved after each change, oldest first, and the current one.
//Design page: Docs/libraries/baselib/text-editing.md
class CUndoStack
{
protected:
	CQueueUndoSnapshot	masSnapshots;
	CChars				mszNewest;	//The newest snapshot's state, whole.
	CChars				mszGot;		//The state Get last made.
	size				muiCurrent;
	size				muiMaximum;
	size				muiNextId;

public:
	void	Init(size uiMaximum = UNDO_STACK_MAXIMUM);
	void	Kill(void);

	void	Clear(void);
	void	Push(const char* szData, bool bSelectionOnly, size* pauiMarks = NULL);
	void	ReplaceCurrent(char* szData, size* pauiMarks = NULL);
	size	FindUndo(bool bStep);
	size	FindRedo(bool bStep);
	char*	Get(size uiIndex);
	void	MoveTo(size uiIndex);
	size	FindId(size uiId);

	size	NumSnapshots(void) const;
	size	GetCurrent(void) const;
	size	GetCurrentId(void);
	size	GetId(size uiIndex);
	size*	GetMarks(size uiIndex);
	bool	IsSelectionOnly(size uiIndex);

protected:
	void	MakeCurrentNewest(void);
	void	SetDifference(SUndoSnapshot* psSnapshot, char* szState, const char* szNext);
	void	RemoveFrom(size uiIndex);
	void	RemoveFirst(void);
	void	SetMarks(SUndoSnapshot* psSnapshot, size* pauiMarks);
};


#endif // __UNDO_STACK_H__

