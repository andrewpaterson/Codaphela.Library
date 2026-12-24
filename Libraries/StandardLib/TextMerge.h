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
#ifndef __TEXT_MERGE_H__
#define __TEXT_MERGE_H__
#include "BaseLib/TextEditing.h"
#include "BaseLib/UndoStack.h"
#include "TextComparison.h"
#include "TextRows.h"


//The three texts of a merge.
enum ETextMergeText : uint8
{
	TMT_Left,
	TMT_Base,
	TMT_Right
};

#define TEXT_MERGE_TEXTS	3


//The two sides that changed the base.
enum ETextMergeSide : uint8
{
	TMS_Left,
	TMS_Right
};

#define TEXT_MERGE_SIDES	2


//What a side did to a change's rows of the base.
enum ETextMergeKind : uint8
{
	TMK_Unchanged,
	TMK_Inserted,
	TMK_Deleted,
	TMK_Modified
};


//A pane of a merge's view: the result is between the two sides.
enum ETextMergePane : uint8
{
	TMP_Left,
	TMP_Result,
	TMP_Right
};


//What has been done with a side of a change.  A side that left the base's rows alone has nothing to be done.
enum ETextMergeState : uint8
{
	TMA_Nothing,
	TMA_Waiting,
	TMA_Taken,
	TMA_Ignored
};


//What of a change isn't fixed when its merge is made: its rows in the result, what has been done with each side, and
//whether its rows in the result have been edited by hand (they may not be the base's any more).  It is what is kept of
//a change for each state of the result's undo history.
struct STextMergeChangeState
{
	lsize			uiResultStart;
	lsize			uiResultEnd;
	ETextMergeState	aeState[TEXT_MERGE_SIDES];
	bool			bEdited;
};

typedef CArrayLargeTemplate<STextMergeChangeState>	CArrayTextMergeChangeState;


//One change of a merge: rows of the base that a side changed, or both did.  Its rows on the left, in the base and on
//the right are [auiStart, auiEnd) by ETextMergeText, and its rows in the result [uiResultStart, uiResultEnd); any of
//them can be no rows (a point).  Each side has what it did to the base's rows and what has been done with it.
//
//It is a conflict if the two sides changed the rows differently, and bSame if they changed them alike; otherwise one
//side changed them.  It is resolved when no side is waiting.
struct STextMergeChange : public STextMergeChangeState
{
	lsize			auiStart[TEXT_MERGE_TEXTS];
	lsize			auiEnd[TEXT_MERGE_TEXTS];
	ETextMergeKind	aeKind[TEXT_MERGE_SIDES];
	bool			bConflict;
	bool			bSame;

	bool	IsResolved(void) const;
	bool	IsWaiting(ETextMergeSide eSide) const;
	lsize	NumRows(ETextMergeText eText) const;
	lsize	NumResultRows(void) const;
};

typedef CArrayLargeTemplate<STextMergeChange>	CArrayTextMergeChange;


//A state of the result's undo history that the merge's changes are kept for.
struct STextMergeKeptState
{
	size	uiId;
	lsize	uiResultRows;
};

typedef CArrayTemplate<STextMergeKeptState>	CArrayTextMergeKeptState;

#define TEXT_MERGE_KEPT_STATES	UNDO_STACK_MAXIMUM	//No more are kept than a text's history keeps.


//An edit of a merge's result: its rows [uiStartRow, uiEndRow) become the uiNumRows rows szRows is, joined with line
//feeds.  No rows for no rows is nothing to do (IsNothing).  Apply makes the edit in a text of rows; GetReplacement
//says what to replace in a text document, a text area's, to make it there.
class CTextMergeEdit
{
public:
	lsize		uiStartRow;
	lsize		uiEndRow;
	lsize		uiNumRows;
	CLargeChars	szRows;

	void	Init(void);
	void	Kill(void);
	void	Set(lsize uiStart, lsize uiEnd, CTextRows* pcRows, lsize uiFromRow, lsize uiToRow);
	void	SetText(lsize uiStart, lsize uiEnd, const char* szText, lsize uiLength);
	bool	IsNothing(void) const;
	void	Apply(CTextRows* pcResult);
	bool	GetReplacement(CTextDocument* pcDocument, STextRange* psRange, CChars* pszText);
};


ETextMergeText	GetTextMergeText(ETextMergeSide eSide);
ETextMergeSide	GetOtherTextMergeSide(ETextMergeSide eSide);


//A merge of three texts, with no window: the left and the right, which each changed the base, and the changes between
//them in the base's order (CTextMergeProducer makes them).  The result is the base to begin with, and each change
//knows its rows in it.
//
//The merge doesn't hold the result's text.  What is done to a change (Take, Ignore, ResolveUsing) gives the one edit
//to make in the result, which whatever holds the text makes: a text area, so that it is one undo step like any other,
//or a CTextRows (CTextMergeEdit::Apply).  The result always has a row: when every row is replaced by none, one empty
//row is left, after the changes.
//
//The result is edited by hand too.  The merge is told each edit as a text document's listeners are (Edited) and moves
//its changes' rows in the result: an edit above a change moves it, one inside it grows or shrinks it, and a change
//whose rows are all taken out is a point, which rows put in at it go above.  An edit the merge gave isn't told to it.
//
//For each state of the result's undo history the merge keeps what has been done with each change and its rows in the
//result (KeepFirstState, then UndoChanged as the text's view is told of its history).  An undo or a redo puts back
//what was kept for the state it lands on, so a change taken and undone is waiting again.
//
//TransferRow maps a row of one pane of a view to the row it lines up with in another.
//
//A simple conflict is one whose two sides changed different words of its rows.  ResolveSimple puts both sides' words
//in and resolves it with no choice made, if its rows in the result are still the base's and neither side has been
//taken or ignored.
//Design page: Docs/libraries/standardlib/text-diff.md
class CTextMerge
{
friend class CTextMergeProducer;
protected:
	CTextRows				macTexts[TEXT_MERGE_TEXTS];
	CArrayTextMergeChange		masChanges;
	lsize						muiResultRows;
	CArrayTextMergeKeptState	masKeptStates;	//In the history's order, the oldest first.
	CArrayTextMergeChangeState	masKeptChanges;	//Every change for each of masKeptStates, in its order.
	CTextComparison				mcWords;		//Compares a conflict's words.
	CArrayDiffRange				macLeftWords;	//The words the left changed in a conflict's rows of the base, as text offsets.
	CArrayDiffRange				macRightWords;

public:
	void				Init(void);
	void				Kill(void);

	CTextRows*			GetText(ETextMergeText eText);
	lsize				NumChanges(void) const;
	STextMergeChange*	GetChange(lsize uiChange);
	lsize				NumResultRows(void) const;
	lsize				NumConflicts(void);
	lsize				NumUnresolved(void);
	lsize				NumUnresolvedConflicts(void);

	bool				Take(lsize uiChange, ETextMergeSide eSide, CTextMergeEdit* pcEdit);
	bool				Ignore(lsize uiChange, ETextMergeSide eSide);
	bool				ResolveUsing(lsize uiChange, ETextMergeSide eSide, CTextMergeEdit* pcEdit);
	bool				FindNonConflicting(lsize uiFrom, bool bLeft, bool bRight, lsize* puiChange, ETextMergeSide* peSide);

	bool				IsSimple(lsize uiChange);
	bool				FindSimple(lsize uiFrom, lsize* puiChange);
	bool				ResolveSimple(lsize uiChange, CTextMergeEdit* pcEdit);

	void				Edited(STextDocumentChange* psChange);
	void				RowEdited(lsize uiRow);
	void				RowsInserted(lsize uiRow, lsize uiNumRows, bool bRowStart);
	void				RowsRemoved(lsize uiRow, lsize uiNumRows, bool bWholeRows);

	void				KeepFirstState(size uiId);
	void				UndoChanged(STextUndoChange* psChange);
	size				NumKeptStates(void);
	bool				IsStateKept(size uiId);

	float64				TransferRow(ETextMergePane eFrom, ETextMergePane eTo, float64 fRow);
	void				GetPaneRows(STextMergeChange* psChange, ETextMergePane ePane, lsize* puiStart, lsize* puiEnd);

	void				Print(CChars* psz);
	void				Dump(void);

protected:
	void				SetTexts(const char* szLeft, lsize uiLeftLength, const char* szBase, lsize uiBaseLength, const char* szRight, lsize uiRightLength);
	STextMergeChange*	AddChange(lsize uiBaseStart, lsize uiBaseEnd, lsize uiLeftStart, lsize uiLeftEnd, lsize uiRightStart, lsize uiRightEnd);
	lsize				CountChanges(bool bConflicts, bool bUnresolved);
	void				ResultRowsChanged(lsize uiChange, lsize uiNumBefore, lsize uiNumAfter);
	lsize				CountRemovedBefore(lsize uiFirst, lsize uiNumRows, lsize uiRow);
	void				PrintSide(CChars* psz, const char* szName, STextMergeChange* psChange, ETextMergeSide eSide);
	size				FindKeptState(size uiId);
	void				KeepStateAt(size uiIndex, size uiId);
	void				ForgetStatesFrom(size uiIndex);
	void				PutBackState(size uiId);
	float64				TransferBetween(ETextMergePane eFrom, ETextMergePane eTo, float64 fRow);
	lsize				FindChangeEndingAfter(ETextMergePane ePane, float64 fRow);
	bool				CanBeSimple(STextMergeChange* psChange);
	bool				MergeWords(STextMergeChange* psChange, CLargeChars* pszMerged);
};


#endif // __TEXT_MERGE_H__

