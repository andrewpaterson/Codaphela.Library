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
#ifndef __TEXT_EDITING_H__
#define __TEXT_EDITING_H__
#include "ArrayChars.h"
#include "TextDocument.h"


//What happened to a text's undo history (CTextEditingView::UndoChanged).
enum ETextUndoChange
{
	TUC_Kept,	//An edit was kept: the text went from state uiIdBefore to the new state uiIdAfter.
	TUC_Merged,	//An edit was kept as part of the one before (typing a word): state uiIdBefore became uiIdAfter.
	TUC_Undone,	//The text went back from state uiIdBefore to uiIdAfter.
	TUC_Redone,	//The text went forward from state uiIdBefore to uiIdAfter.
};


struct STextUndoChange
{
	ETextUndoChange	eChange;
	size			uiIdBefore;
	size			uiIdAfter;
};


//Where up and down move the caret: a row or a page of rows.
enum ETextEditingMove
{
	TEM_RowUp,
	TEM_RowDown,
	TEM_PageUp,
	TEM_PageDown,
};


//Where the keys move a box selection's caret corner (CTextEditing::BoxSelectUp ...).
enum ETextBoxMove
{
	TBM_RowUp,
	TBM_RowDown,
	TBM_Left,
	TBM_Right,
	TBM_RowStart,
	TBM_RowEnd,
};


//What shows a text being edited (a CTextEditing): the rows its text is laid out in, and what it does when the caret
//moves or the text is edited.  Rows are numbered from 0, and x and y are the view's.  A position at the start of a
//wrapped row can be drawn at the end of the row above (bRowEnd).  A view with no rows (HasRows false, no text laid out
//yet) is asked nothing about them.
//Design page: Docs/libraries/baselib/text-editing.md
class CTextEditingView
{
public:
	virtual bool	HasRows(void) = 0;
	virtual size	NumRows(void) = 0;
	virtual size	FindRow(size uiPosition, bool bRowEnd) = 0;
	virtual size	GetRowStart(size uiRow) = 0;
	virtual size	GetRowEnd(size uiRow, bool* pbRowEnd) = 0;
	virtual size	FindRowAt(int32 y) = 0;
	virtual size	FindPositionInRow(size uiRow, int32 x, bool* pbRowEnd) = 0;
	virtual int32	GetPositionX(size uiPosition, bool bRowEnd) = 0;
	virtual size	ScrollPage(size uiRow, bool bDown) = 0;

	virtual void	MarksChanged(void) = 0;
	virtual void	ShowCaret(void) = 0;
	virtual void	TextEdited(void) = 0;
	virtual void	UndoChanged(STextUndoChange* psChange) = 0;
};


//A caret and where its selection started, MAX_SIZE for nothing selected.
struct STextSelection
{
	size	uiAnchor;
	size	uiCaret;
};


typedef CArrayTemplate<STextSelection>	CArrayTextSelection;


//A box (column) selection's corners, each a row and an x of the view: where it started and where its caret is.
struct STextBox
{
	size	uiAnchorRow;
	int32	iAnchorX;
	size	uiCaretRow;
	int32	iCaretX;

	void	Init(void);
	size	TopRow(void);
	size	BottomRow(void);
	size	NumRows(void);
	int32	Left(void);
	int32	Right(void);
	bool	HasWidth(void) const;
};


//More ranges Extend Selection can grow a selection to than the text's own (CTextEditing::SetSelectionRanges): a
//parse's syntax, say.  AddSelectionRanges adds those around uiStart to uiEnd, or all it has; the ones that aren't
//around the selection, or are no bigger, aren't used.
class CTextSelectionRanges
{
public:
	virtual void	AddSelectionRanges(size uiStart, size uiEnd, CArrayTextRange* pasDest) = 0;
};


//The caret, the selection and the edits of a text document, as IntelliJ's editor has them, shown by a view.  Positions
//are bytes of the UTF8 text, always at the start of a character, and the caret and selection follow the document's
//edits.  Up, down, home and end work on the view's rows, so on wrapped lines too; up and down keep the caret's x and
//home is smart, it goes to the first character that isn't a space and then to the start of the line, and a second home
//or end on a wrapped row goes to the ends of the line.  Tab types a tab, or with a selection over more than one line
//indents its lines with one; back tab removes a tab, or a tab's worth of spaces, from them.  Enter starts the new
//line with the indent of the line it leaves, and so do Enter at Line Start and at Line End; in code (SetBraceIndent)
//a line after one that ends with "{" has a tab more, a "}" typed on a line of its own goes under the line of the "{"
//it closes, and Enter between a "{" and its "}" puts the "}" on a line of its own after the new one.  Lines move up
//and down over the line beside them (MoveLines).  With the text's comment marks given (SetComments) lines are
//commented out with its line mark, at their indent, and uncommented (CommentLines), and the selection is made a
//comment with its block marks or stops being one (ToggleBlockComment).  A text that isn't
//editable can still be navigated, selected and copied from.  A single line text (SetSingleLine) gets no line feeds:
//enters do nothing, line breaks pasted become spaces, and cutting with nothing selected cuts nothing.
//
//Extend Selection, as IntelliJ's, grows the selection to the smallest range around it that is bigger: the word, inside
//quotes then with them, inside brackets then with them, the line without its indent, whole lines, a comment, the whole
//text, and the ranges a CTextSelectionRanges adds.  Shrink Selection goes back through the selections it grew from,
//until the selection is changed any other way or the text is edited.
//
//A box (column) selection, as Visual Studio's, is the rows between its anchor's and its caret's, each from the box's
//left x to its right x (BoxSelect, BoxSelectUp ...): a row shorter than the left edge has an empty range at its end.
//Typing, tab, backspace, delete, paste and cut act on every row's range as one edit; a box with no width is a caret on
//every row.  Copy gives the rows' ranges joined by line feeds; pasting as many lines as the box has rows puts one on
//each, any other text goes on every row.  While there is a box nothing else is selected and the caret is its caret
//corner.  What a box copies is a block: pasted back at a plain caret with PasteBlock its lines go in as a column from
//the caret down, each at the caret's column of its line (a shorter line is filled out with spaces, and lines are
//added past the text's end).  The commands that work on whole lines (back tab, delete line, duplicate, cut line) work on the lines of the
//box's rows: the box becomes a selection of them first.  Moving the caret any other way, clearing the selection, or
//any other edit (enter, deleting a word, undo) ends it, the caret at its caret corner.
//
//Each edit begins with the caret and selection as they are (BeginEdit, for undo to put back), changes the document and
//ends (EditDone): it is kept in the document's history, the view is told what was kept (UndoChanged) and that the text
//was edited (TextEdited).  An edit that didn't change the text (backspace at its start) isn't kept or told.
//Design page: Docs/libraries/baselib/text-editing.md
class CTextEditing : public CTextDocumentListener
{
protected:
	CTextDocument*		mpcDocument;  //Not held.
	CTextNavigation*	mpcNavigation;  //The document's.
	CTextEditingView*	mpcView;  //Not held.
	size				muiCaret;
	size				muiAnchor;  //Where the selection started, MAX_SIZE for no selection.
	bool				mbCaretAtRowEnd;  //A caret at the start of a wrapped row is drawn at the end of the row above.
	int32				miUpDownX;  //Where up and down try to keep the caret, -1 until they are used.
	size				muiTabWidth;  //In spaces.
	bool				mbEditable;
	bool				mbSingleLine;
	bool				mbEdited;  //The document changed since the edit began.
	CTextSelectionRanges*	mpcSelectionRanges;  //Not held: more ranges to extend to, NULL for none.
	CArrayTextSelection	masShrinks;  //The selections Extend grew from, the last last.
	STextSelection		msExtended;  //The selection Extend or Shrink last left; the shrinks are for it only.
	bool				mbBox;  //A box is selected (see BoxSelect).
	STextBox			msBox;  //Its corners, while mbBox.
	bool				mbBoxEditing;  //The box's own edit is changing the document: it doesn't end the box.
	bool				mbBraceIndent;  //Enter and "}" indent by the braces round them, as code is.
	const char*			mszLineComment;  //What comments a line out ("//"); NULL for a text with no comments.  Not held.
	const char*			mszBlockOpen;  //What a comment in a line starts with ("/*") and ends with; NULL for none.  Not held.
	const char*			mszBlockClose;

public:
	void		Init(CTextDocument* pcDocument, CTextEditingView* pcView);
	void		Kill(void);

	void		Reset(void);
	void		SetEditable(bool bEditable);
	bool		IsEditable(void) const;
	void		SetTabWidth(size uiTabWidth);
	size		GetTabWidth(void) const;
	void		SetSingleLine(bool bSingleLine);
	bool		IsSingleLine(void) const;
	void		SetBraceIndent(bool bBraceIndent);
	bool		IsBraceIndent(void) const;
	void		SetComments(const char* szLine, const char* szBlockOpen, const char* szBlockClose);
	CTextNavigation*	GetNavigation(void) const;
	CTextEditingView*	GetView(void) const;

	size		GetCaretPosition(void) const;
	size		GetAnchorPosition(void) const;
	bool		IsCaretAtRowEnd(void) const;
	size		GetCaretRow(void) const;
	int32		GetCaretX(void) const;
	void		SetCaretPosition(size uiPosition);
	void		MoveCaret(size uiPosition, bool bSelect, bool bRowEnd = false, bool bKeepUpDown = false);
	bool		IsSelected(void) const;
	bool		GetSelection(size* puiStart, size* puiEnd);
	void		AnchorSelection(void);
	void		Select(size uiStart, size uiEnd);
	bool		FindPositionAt(int32 x, int32 y, size* puiPosition, bool* pbRowEnd);
	bool		FindCharacterAt(int32 x, int32 y, size* puiPosition);
	bool		IsSelectedAt(int32 x, int32 y);
	bool		MoveCaretTo(int32 x, int32 y, bool bSelect);

	void		Up(void);
	void		Down(void);
	void		Left(void);
	void		Right(void);
	void		WordLeft(void);
	void		WordRight(void);
	void		Home(void);
	void		End(void);
	void		DocumentHome(void);
	void		DocumentEnd(void);
	void		PageUp(void);
	void		PageDown(void);
	void		SelectUp(void);
	void		SelectDown(void);
	void		SelectLeft(void);
	void		SelectRight(void);
	void		SelectWordLeft(void);
	void		SelectWordRight(void);
	void		SelectHome(void);
	void		SelectEnd(void);
	void		SelectDocumentHome(void);
	void		SelectDocumentEnd(void);
	void		SelectPageUp(void);
	void		SelectPageDown(void);
	void		ExtendSelection(void);
	void		ShrinkSelection(void);
	void		MatchingBracket(void);
	void		BlockStart(void);
	void		BlockEnd(void);
	void		SelectBlockStart(void);
	void		SelectBlockEnd(void);
	void		SetSelectionRanges(CTextSelectionRanges* pcRanges);

	void		BoxSelect(size uiAnchorRow, int32 iAnchorX, size uiCaretRow, int32 iCaretX);
	void		BoxSelectUp(void);
	void		BoxSelectDown(void);
	void		BoxSelectLeft(void);
	void		BoxSelectRight(void);
	void		BoxSelectHome(void);
	void		BoxSelectEnd(void);
	void		MoveBoxCaret(size uiRow, int32 x);
	bool		IsBox(void) const;
	STextBox*	GetBox(void);
	void		GetBoxRanges(CArrayTextRange* pasDest);
	void		SelectAll(void);
	void		ClearSelection(void);

	void		Printable(char c, bool bInsert);
	void		Tab(bool bInsert);
	void		BackTab(void);
	void		Enter(void);
	void		HomeEnter(void);
	void		EndEnter(void);
	void		Delete(void);
	void		Backspace(void);
	void		DeleteWordRemainingRight(void);
	void		DeleteWordRemainingLeft(void);
	void		DeleteLine(void);
	void		Duplicate(void);
	void		MoveLines(bool bDown);
	void		CommentLines(bool bComment);
	void		ToggleBlockComment(void);
	void		Cut(CChars* pszDest);
	void		CutLine(CChars* pszDest);
	void		Copy(CChars* pszDest);
	void		Paste(const char* szSource);
	void		PasteBlock(char* szSource);
	bool		ReplaceRanges(STextRange* asRanges, size uiNumRanges, const char* szText);
	bool		ReplaceRanges(STextRange* asRanges, size uiNumRanges, CArrayChars* paszTexts);
	bool		ReplaceRanges(STextRange* asRanges, size uiNumRanges, CArrayChars* paszTexts, const char* szText);
	bool		MoveText(size uiStart, size uiEnd, size uiTo, bool bCopy);
	void		ReplaceText(const char* szText);
	void		MakeInsertable(CChars* pszText);

	bool		Undo(void);
	bool		Redo(void);
	bool		UndoTo(size uiId);
	bool		GetUndoCaret(bool bRedo, size* puiCaret);
	void		ClearUndo(void);

	void		DocumentChanged(STextDocumentChange* psChange) override;

protected:
	void		MoveUpDown(ETextEditingMove eMove, bool bSelect);
	void		MoveHome(bool bSelect);
	void		MoveEnd(bool bSelect);
	bool		FindExtension(size uiStart, size uiEnd, STextRange* psDest);
	void		MoveToBlock(bool bEnd, bool bSelect);
	void		AddTextRanges(size uiStart, size uiEnd, CArrayTextRange* pasDest);
	void		GetAnchorAndCaret(STextSelection* psDest);
	bool		IsExtended(void);
	bool		StartBox(void);
	void		MoveBoxCorner(ETextBoxMove eMove);
	void		PlaceBoxCaret(void);
	void		EndBox(void);
	void		SelectBoxLines(void);
	bool		IsBoxRowReached(size uiRow);
	size		FindBoxReferenceRow(void);
	void		TypeInBox(const char* szText);
	void		DeleteInBox(bool bBackwards);
	void		PasteInBox(const char* szSource);
	void		CopyBox(CChars* pszDest);
	void		ReplaceBoxRanges(CArrayTextRange* pasRanges, CArrayChars* paszTexts, const char* szText);

	void		InsertText(size uiPosition, const char* szText);
	void		RemoveText(size uiStart, size uiEnd);
	void		ReplaceSelection(const char* szText);
	void		ReplaceEachRange(STextRange* asRanges, size uiNumRanges, CArrayChars* paszTexts, const char* szText);
	bool		DeleteSelection(void);
	void		FindLines(size uiStart, size uiEnd, CArrayTextLineStart* pauiLineStarts);
	void		IndentLines(size uiStart, size uiEnd);
	void		OutdentLines(size uiStart, size uiEnd);
	void		AppendIndent(size uiPosition, CChars* pszDest);
	bool		IsBraceBefore(size uiPosition);
	void		AlignClosingBrace(void);
	void		FindLinesSelected(size* puiStart, size* puiEnd);
	void		KeepSelectionStart(size uiStart, bool bAnchorFirst);

	void		BeginEdit(void);
	bool		BeginEditIfEditable(void);
	void		EditDone(void);
	void		KeepEdit(void);
	bool		LoadUndo(size uiIndex);
	void		UndoChanged(ETextUndoChange eChange, size uiIdBefore, size uiIdAfter);
};


#endif // __TEXT_EDITING_H__

