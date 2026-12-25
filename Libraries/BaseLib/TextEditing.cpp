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
#include "TextEditing.h"


//////////////////////////////////////////////////////////////////////////
//
// The editing listens to pcDocument so its caret and selection follow
// the document's edits.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Init(CTextDocument* pcDocument, CTextEditingView* pcView)
{
	mpcDocument = pcDocument;
	mpcNavigation = pcDocument->GetNavigation();
	mpcView = pcView;
	muiCaret = 0;
	muiAnchor = MAX_SIZE;
	mbCaretAtRowEnd = false;
	miUpDownX = -1;
	muiTabWidth = 4;
	mbEditable = true;
	mbSingleLine = false;
	mbBraceIndent = false;
	mszLineComment = NULL;
	mszBlockOpen = NULL;
	mszBlockClose = NULL;
	mbEdited = false;
	mpcSelectionRanges = NULL;
	masShrinks.Init();
	msExtended.uiAnchor = MAX_SIZE;
	msExtended.uiCaret = MAX_SIZE;
	mbBox = false;
	msBox.Init();
	mbBoxEditing = false;
	mpcDocument->AddListener(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Kill(void)
{
	mpcDocument->RemoveListener(this);
	masShrinks.Kill();
	mpcDocument = NULL;
	mpcNavigation = NULL;
	mpcView = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The caret goes to the start with nothing selected, as for a text just
// set.  The view isn't told.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Reset(void)
{
	muiCaret = 0;
	muiAnchor = MAX_SIZE;
	mbBox = false;
	mbCaretAtRowEnd = false;
	miUpDownX = -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A text that isn't editable can still be navigated, selected and copied
// from.  Its document keeps no history.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetEditable(bool bEditable)
{
	mbEditable = bEditable;
	mpcDocument->SetUndoable(bEditable);
	ClearUndo();
}


//////////////////////////////////////////////////////////////////////////
//
// How many spaces apart the tab stops are, at least 1.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetTabWidth(size uiTabWidth)
{
	muiTabWidth = (uiTabWidth < 1) ? 1 : uiTabWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// Code: Enter and a "}" indent by the braces round them (Enter, EndEnter,
// AlignClosingBrace).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetBraceIndent(bool bBraceIndent) { mbBraceIndent = bBraceIndent; }
bool CTextEditing::IsBraceIndent(void) const { return mbBraceIndent; }


//////////////////////////////////////////////////////////////////////////
//
// What the text's comments are written with: what comments a line out
// ("//"), and what a comment in a line starts and ends with ("/*" and
// "*/").  NULL for what it hasn't.  They aren't copied: literals.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetComments(const char* szLine, const char* szBlockOpen, const char* szBlockClose)
{
	mszLineComment = szLine;
	mszBlockOpen = szBlockOpen;
	mszBlockClose = szBlockClose;
}


//////////////////////////////////////////////////////////////////////////
//
// A single line text gets no line feeds (see MakeInsertable).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetSingleLine(bool bSingleLine)
{
	mbSingleLine = bSingleLine;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::IsEditable(void) const { return mbEditable; }
bool CTextEditing::IsSingleLine(void) const { return mbSingleLine; }
size CTextEditing::GetTabWidth(void) const { return muiTabWidth; }
size CTextEditing::GetCaretPosition(void) const { return muiCaret; }
size CTextEditing::GetAnchorPosition(void) const { return IsSelected() ? muiAnchor : muiCaret; }  //Where the selection started, the caret if nothing is selected.
size CTextEditing::GetCaretRow(void) const { return mpcView->FindRow(muiCaret, mbCaretAtRowEnd); }  //Only when the view has rows.
int32 CTextEditing::GetCaretX(void) const { return mpcView->GetPositionX(muiCaret, mbCaretAtRowEnd); }  //Only when the view has rows.
bool CTextEditing::IsSelected(void) const { return (muiAnchor != MAX_SIZE) && (muiAnchor != muiCaret); }


//////////////////////////////////////////////////////////////////////////
//
// uiPosition should be the start of a character; past the end it is the
// end.  Nothing is selected.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetCaretPosition(size uiPosition)
{
	MoveCaret(mpcNavigation->FindCharacterStart(uiPosition), false);
}


//////////////////////////////////////////////////////////////////////////
//
// Moving without selecting clears the selection.  Selecting starts one at
// the caret if there isn't one.  Up and down keep the x they started at.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveCaret(size uiPosition, bool bSelect, bool bRowEnd, bool bKeepUpDown)
{
	mbBox = false;
	if (bSelect)
	{
		AnchorSelection();
	}
	else
	{
		muiAnchor = MAX_SIZE;
	}

	muiCaret = uiPosition;
	mbCaretAtRowEnd = bRowEnd;
	if (!bKeepUpDown)
	{
		miUpDownX = -1;
	}
	mpcView->MarksChanged();
	mpcView->ShowCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// A selection starts at the caret, unless there is one, as for a shift
// press of the pointer.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::AnchorSelection(void)
{
	if (muiAnchor == MAX_SIZE)
	{
		muiAnchor = muiCaret;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Returns false if nothing is selected, then the start and end are the
// caret.  The start is before the end.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::GetSelection(size* puiStart, size* puiEnd)
{
	if (!IsSelected())
	{
		*puiStart = muiCaret;
		*puiEnd = muiCaret;
		return false;
	}
	if (muiAnchor < muiCaret)
	{
		*puiStart = muiAnchor;
		*puiEnd = muiCaret;
	}
	else
	{
		*puiStart = muiCaret;
		*puiEnd = muiAnchor;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Selects from uiStart to uiEnd with the caret at uiEnd.  The same start
// and end selects nothing.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Select(size uiStart, size uiEnd)
{
	muiAnchor = mpcNavigation->FindCharacterStart(uiStart);
	MoveCaret(mpcNavigation->FindCharacterStart(uiEnd), true);
}


//////////////////////////////////////////////////////////////////////////
//
// The document's, for finding words and lines in its text.
//
//////////////////////////////////////////////////////////////////////////
CTextNavigation* CTextEditing::GetNavigation(void) const { return mpcNavigation; }
CTextEditingView* CTextEditing::GetView(void) const { return mpcView; }  //What shows the text, for an input to ask it to show its caret.


//////////////////////////////////////////////////////////////////////////
//
// The position nearest x, y in the view, as a pointer puts the caret:
// on the row y is in, or the nearest row, the gap between characters
// nearest x.  False, and the start of the text, if the view has no rows.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::FindPositionAt(int32 x, int32 y, size* puiPosition, bool* pbRowEnd)
{
	*pbRowEnd = false;
	if (!mpcView->HasRows())
	{
		*puiPosition = 0;
		return false;
	}
	*puiPosition = mpcView->FindPositionInRow(mpcView->FindRowAt(y), x, pbRowEnd);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The character under x, y in the view, as a double click finds it: on
// the row y is in, or the nearest row, the character x is over, not the
// gap nearest it.  Left of the row it is the row's first.  Returns false
// past the row's end, or with no rows, with the position the gap nearest
// x, y.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::FindCharacterAt(int32 x, int32 y, size* puiPosition)
{
	size	uiRow;
	size	uiRowStart;
	size	uiRowEnd;
	size	uiGap;
	bool	bRowEnd;
	bool	bEndOfRow;

	if (!FindPositionAt(x, y, &uiGap, &bRowEnd))
	{
		*puiPosition = uiGap;
		return false;
	}

	uiRow = mpcView->FindRowAt(y);
	uiRowStart = mpcView->GetRowStart(uiRow);
	uiRowEnd = mpcView->GetRowEnd(uiRow, &bEndOfRow);
	*puiPosition = uiGap;
	if ((uiGap > uiRowStart) && (mpcView->GetPositionX(uiGap, bRowEnd) > x))
	{
		*puiPosition = mpcNavigation->PreviousPosition(uiGap);
		return true;
	}
	return uiGap < uiRowEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The character under x, y in the view is selected: a press there is on
// the selection.  The gap after the selection's last character isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::IsSelectedAt(int32 x, int32 y)
{
	size	uiStart;
	size	uiEnd;
	size	uiPosition;

	if (!GetSelection(&uiStart, &uiEnd) || !FindCharacterAt(x, y, &uiPosition))
	{
		return false;
	}
	return (uiPosition >= uiStart) && (uiPosition < uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// The caret goes to the position nearest x, y in the view, as a pointer
// puts it (FindPositionAt), selecting from where it was with bSelect.
// False if the view has no rows: it goes to the start of the text.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::MoveCaretTo(int32 x, int32 y, bool bSelect)
{
	size	uiPosition;
	bool	bRowEnd;
	bool	bRows;

	bRows = FindPositionAt(x, y, &uiPosition, &bRowEnd);
	MoveCaret(uiPosition, bSelect, bRowEnd);
	return bRows;
}


//////////////////////////////////////////////////////////////////////////
//
// Moving the caret.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Up(void) { MoveUpDown(TEM_RowUp, false); }
void CTextEditing::Down(void) { MoveUpDown(TEM_RowDown, false); }
void CTextEditing::Left(void) { MoveCaret(mpcNavigation->PreviousPosition(muiCaret), false); }
void CTextEditing::Right(void) { MoveCaret(mpcNavigation->NextPosition(muiCaret), false); }
void CTextEditing::WordLeft(void) { MoveCaret(mpcNavigation->FindWordLeft(muiCaret), false); }
void CTextEditing::WordRight(void) { MoveCaret(mpcNavigation->FindWordRight(muiCaret), false); }
void CTextEditing::Home(void) { MoveHome(false); }
void CTextEditing::End(void) { MoveEnd(false); }
void CTextEditing::DocumentHome(void) { MoveCaret(0, false); }
void CTextEditing::DocumentEnd(void) { MoveCaret(mpcDocument->Length(), false); }
void CTextEditing::PageUp(void) { MoveUpDown(TEM_PageUp, false); }
void CTextEditing::PageDown(void) { MoveUpDown(TEM_PageDown, false); }


//////////////////////////////////////////////////////////////////////////
//
// Selecting.  The selection is from where it started to the caret.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SelectUp(void) { MoveUpDown(TEM_RowUp, true); }
void CTextEditing::SelectDown(void) { MoveUpDown(TEM_RowDown, true); }
void CTextEditing::SelectLeft(void) { MoveCaret(mpcNavigation->PreviousPosition(muiCaret), true); }
void CTextEditing::SelectRight(void) { MoveCaret(mpcNavigation->NextPosition(muiCaret), true); }
void CTextEditing::SelectWordLeft(void) { MoveCaret(mpcNavigation->FindWordLeft(muiCaret), true); }
void CTextEditing::SelectWordRight(void) { MoveCaret(mpcNavigation->FindWordRight(muiCaret), true); }
void CTextEditing::SelectHome(void) { MoveHome(true); }
void CTextEditing::SelectEnd(void) { MoveEnd(true); }
void CTextEditing::SelectDocumentHome(void) { MoveCaret(0, true); }
void CTextEditing::SelectDocumentEnd(void) { MoveCaret(mpcDocument->Length(), true); }
void CTextEditing::SelectPageUp(void) { MoveUpDown(TEM_PageUp, true); }
void CTextEditing::SelectPageDown(void) { MoveUpDown(TEM_PageDown, true); }
void CTextEditing::SelectAll(void) { Select(0, mpcDocument->Length()); }


//////////////////////////////////////////////////////////////////////////
//
// As IntelliJ's Move Caret to Matching Brace: the caret goes to the
// bracket that pairs with the one it is before, or else the one it is
// after; or, beside no bracket, to the bracket that closes the nearest
// brackets it is in.  It is put before the bracket, so the same again
// goes back.  Beside no bracket and in none, nothing happens.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MatchingBracket(void)
{
	size	uiMatch;
	size	uiOpen;

	if (mpcNavigation->FindMatchingBracket(muiCaret, &uiMatch) ||
		((muiCaret > 0) && mpcNavigation->FindMatchingBracket(muiCaret - 1, &uiMatch)) ||
		mpcNavigation->FindBracketsAround(muiCaret, muiCaret, &uiOpen, &uiMatch))
	{
		MoveCaret(uiMatch, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As IntelliJ's Move Caret to Code Block Start and End, and those with
// Selection: the caret goes to before the { of the block it is in, or to
// after the } that closes it, selecting to there if asked.  From before a
// block's { the start is that of the block around it, and from after its
// } the end likewise, so the same again goes out a block.  In no block,
// nothing happens.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::BlockStart(void) { MoveToBlock(false, false); }
void CTextEditing::BlockEnd(void) { MoveToBlock(true, false); }
void CTextEditing::SelectBlockStart(void) { MoveToBlock(false, true); }
void CTextEditing::SelectBlockEnd(void) { MoveToBlock(true, true); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveToBlock(bool bEnd, bool bSelect)
{
	size	uiOpen;
	size	uiClose;

	if (mpcNavigation->FindBlockAround(muiCaret, &uiOpen, &uiClose))
	{
		MoveCaret(bEnd ? uiClose + 1 : uiOpen, bSelect);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The selection (or the caret) grows to the smallest range around it that
// is bigger (FindExtension), as IntelliJ's Extend Selection: the first
// from a caret is the word it is in or next to.  What it grew from is kept
// for ShrinkSelection.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ExtendSelection(void)
{
	size			uiStart;
	size			uiEnd;
	STextRange		sRange;
	STextSelection	sFrom;

	if (!IsExtended())
	{
		masShrinks.ReInit();
	}
	GetSelection(&uiStart, &uiEnd);
	if (!FindExtension(uiStart, uiEnd, &sRange))
	{
		return;
	}
	GetAnchorAndCaret(&sFrom);
	*masShrinks.Add() = sFrom;
	Select(sRange.uiStart, sRange.uiEnd);
	GetAnchorAndCaret(&msExtended);
}


//////////////////////////////////////////////////////////////////////////
//
// The selection goes back to what ExtendSelection grew it from, as long
// as it hasn't been changed any other way since and the text hasn't been
// edited.  Otherwise nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ShrinkSelection(void)
{
	STextSelection	sShrink;

	if (!IsExtended() || (masShrinks.NumElements() == 0))
	{
		masShrinks.ReInit();
		return;
	}
	masShrinks.Pop(&sShrink);
	if (sShrink.uiAnchor == MAX_SIZE)
	{
		MoveCaret(sShrink.uiCaret, false);
	}
	else
	{
		Select(sShrink.uiAnchor, sShrink.uiCaret);
	}
	GetAnchorAndCaret(&msExtended);
}


//////////////////////////////////////////////////////////////////////////
//
// pcRanges adds ranges Extend Selection can grow to, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SetSelectionRanges(CTextSelectionRanges* pcRanges)
{
	mpcSelectionRanges = pcRanges;
}


//////////////////////////////////////////////////////////////////////////
//
// The smallest of the text's ranges, and the ones added, that is around
// uiStart to uiEnd and bigger.  False if there is none: all the text is
// selected.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::FindExtension(size uiStart, size uiEnd, STextRange* psDest)
{
	CArrayTextRange	asRanges;
	STextRange*		psRange;
	size			i;
	bool			bFound;

	asRanges.Init();
	AddTextRanges(uiStart, uiEnd, &asRanges);
	if (mpcSelectionRanges)
	{
		mpcSelectionRanges->AddSelectionRanges(uiStart, uiEnd, &asRanges);
	}

	bFound = false;
	for (i = 0; i < asRanges.NumElements(); i++)
	{
		psRange = asRanges.Get(i);
		if ((psRange->uiStart <= uiStart) && (psRange->uiEnd >= uiEnd) && (psRange->uiEnd <= mpcDocument->Length()) && (psRange->uiEnd - psRange->uiStart > uiEnd - uiStart))
		{
			if (!bFound || (psRange->uiEnd - psRange->uiStart < psDest->uiEnd - psDest->uiStart))
			{
				*psDest = *psRange;
				bFound = true;
			}
		}
	}
	asRanges.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTextRange(CArrayTextRange* pasDest, size uiStart, size uiEnd)
{
	STextRange*	psRange;

	psRange = pasDest->Add();
	psRange->uiStart = uiStart;
	psRange->uiEnd = uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The text's own ranges around uiStart to uiEnd (FindExtension picks from
// them): its word, the inside of its quotes and the quotes with it, the
// inside of its brackets and the brackets with it, its line without the
// indent, its whole lines with their line feeds, its comment, and all the
// text.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::AddTextRanges(size uiStart, size uiEnd, CArrayTextRange* pasDest)
{
	STextRange	sRange;
	size		uiOpen;
	size		uiClose;
	size		uiLineStart;
	size		uiLastLine;

	if (mpcNavigation->FindWordOver(uiStart, uiEnd, &sRange.uiStart, &sRange.uiEnd))
	{
		AddTextRange(pasDest, sRange.uiStart, sRange.uiEnd);
	}
	if (mpcNavigation->FindQuotesAround(uiStart, uiEnd, &uiOpen, &uiClose))
	{
		AddTextRange(pasDest, uiOpen + 1, uiClose);
		AddTextRange(pasDest, uiOpen, uiClose + 1);
	}
	if (mpcNavigation->FindBracketsAround(uiStart, uiEnd, &uiOpen, &uiClose))
	{
		AddTextRange(pasDest, uiOpen + 1, uiClose);
		AddTextRange(pasDest, uiOpen, uiClose + 1);
	}

	//A selection that ends at a line's start ends on the line before.
	uiLineStart = mpcNavigation->FindLineStart(uiStart);
	uiLastLine = ((uiEnd > uiStart) && (mpcNavigation->FindLineStart(uiEnd) == uiEnd)) ? uiEnd - 1 : uiEnd;
	AddTextRange(pasDest, mpcNavigation->FindLineIndent(uiLineStart), mpcNavigation->FindLineEnd(uiStart));
	AddTextRange(pasDest, uiLineStart, mpcNavigation->NextPosition(mpcNavigation->FindLineEnd(uiLastLine)));

	if (mpcNavigation->FindCommentAround(uiStart, uiEnd, &sRange.uiStart, &sRange.uiEnd))
	{
		AddTextRange(pasDest, sRange.uiStart, sRange.uiEnd);
	}
	AddTextRange(pasDest, 0, mpcDocument->Length());
}


//////////////////////////////////////////////////////////////////////////
//
// The caret and where its selection started, MAX_SIZE for nothing
// selected.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::GetAnchorAndCaret(STextSelection* psDest)
{
	psDest->uiAnchor = IsSelected() ? muiAnchor : MAX_SIZE;
	psDest->uiCaret = muiCaret;
}


//////////////////////////////////////////////////////////////////////////
//
// The selection is as Extend or Shrink last left it, so the selections it
// grew from can still be gone back to.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::IsExtended(void)
{
	STextSelection	sNow;

	GetAnchorAndCaret(&sNow);
	return (sNow.uiAnchor == msExtended.uiAnchor) && (sNow.uiCaret == msExtended.uiCaret);
}


//////////////////////////////////////////////////////////////////////////
//
// A box's corners, and its rows and edges from them.
//
//////////////////////////////////////////////////////////////////////////
void STextBox::Init(void)
{
	uiAnchorRow = 0;
	iAnchorX = 0;
	uiCaretRow = 0;
	iCaretX = 0;
}


size STextBox::TopRow(void) { return (uiAnchorRow < uiCaretRow) ? uiAnchorRow : uiCaretRow; }
size STextBox::BottomRow(void) { return (uiAnchorRow < uiCaretRow) ? uiCaretRow : uiAnchorRow; }
size STextBox::NumRows(void) { return BottomRow() - TopRow() + 1; }
int32 STextBox::Left(void) { return (iAnchorX < iCaretX) ? iAnchorX : iCaretX; }
int32 STextBox::Right(void) { return (iAnchorX < iCaretX) ? iCaretX : iAnchorX; }
bool STextBox::HasWidth(void) const { return iAnchorX != iCaretX; }


//////////////////////////////////////////////////////////////////////////
//
// A box from row uiAnchorRow at x iAnchorX to row uiCaretRow at x iCaretX
// (the view's), the caret at the second.  Rows past the last are the
// last.  Nothing without rows.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::BoxSelect(size uiAnchorRow, int32 iAnchorX, size uiCaretRow, int32 iCaretX)
{
	size	uiLastRow;

	if (!mpcView->HasRows())
	{
		return;
	}
	uiLastRow = mpcView->NumRows() - 1;
	mbBox = true;
	msBox.uiAnchorRow = (uiAnchorRow < uiLastRow) ? uiAnchorRow : uiLastRow;
	msBox.iAnchorX = (iAnchorX > 0) ? iAnchorX : 0;
	MoveBoxCaret(uiCaretRow, iCaretX);
}


//////////////////////////////////////////////////////////////////////////
//
// The box's caret corner goes to row uiRow at x, as a drag moves it: a
// row past the last is the last.  Without a box one starts at the caret
// (StartBox).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveBoxCaret(size uiRow, int32 x)
{
	size	uiLastRow;

	if (StartBox())
	{
		uiLastRow = mpcView->NumRows() - 1;
		msBox.uiCaretRow = (uiRow < uiLastRow) ? uiRow : uiLastRow;
		msBox.iCaretX = (x > 0) ? x : 0;
		PlaceBoxCaret();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box's caret corner moves a row up or down, a character left or
// right along its row, or to its row's start or end, as Visual Studio's
// Shift+Alt keys move it.  Without a box one starts at the caret, or at a
// selection's anchor.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::BoxSelectUp(void) { MoveBoxCorner(TBM_RowUp); }
void CTextEditing::BoxSelectDown(void) { MoveBoxCorner(TBM_RowDown); }
void CTextEditing::BoxSelectLeft(void) { MoveBoxCorner(TBM_Left); }
void CTextEditing::BoxSelectRight(void) { MoveBoxCorner(TBM_Right); }
void CTextEditing::BoxSelectHome(void) { MoveBoxCorner(TBM_RowStart); }
void CTextEditing::BoxSelectEnd(void) { MoveBoxCorner(TBM_RowEnd); }


//////////////////////////////////////////////////////////////////////////
//
// The box's caret corner moves as eMove says, staying in the text: not
// above the first row or below the last, nor past its row's ends.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveBoxCorner(ETextBoxMove eMove)
{
	size	uiRow;
	size	uiPosition;
	size	uiRowEnd;
	bool	bRowEnd;
	bool	bAtRowEnd;

	if (!StartBox())
	{
		return;
	}

	uiRow = msBox.uiCaretRow;
	uiPosition = mpcView->FindPositionInRow(uiRow, msBox.iCaretX, &bRowEnd);
	uiRowEnd = mpcView->GetRowEnd(uiRow, &bAtRowEnd);
	switch (eMove)
	{
	case TBM_RowUp:
		if (uiRow > 0)
		{
			msBox.uiCaretRow--;
		}
		break;
	case TBM_RowDown:
		if (uiRow + 1 < mpcView->NumRows())
		{
			msBox.uiCaretRow++;
		}
		break;
	case TBM_Left:
		if (uiPosition > mpcView->GetRowStart(uiRow))
		{
			msBox.iCaretX = mpcView->GetPositionX(mpcNavigation->PreviousPosition(uiPosition), false);
		}
		break;
	case TBM_Right:
		if (uiPosition < uiRowEnd)
		{
			//At a wrapped row's end the position is the next row's start too.
			uiPosition = mpcNavigation->NextPosition(uiPosition);
			msBox.iCaretX = mpcView->GetPositionX(uiPosition, bAtRowEnd && (uiPosition == uiRowEnd));
		}
		break;
	case TBM_RowStart:
		msBox.iCaretX = mpcView->GetPositionX(mpcView->GetRowStart(uiRow), false);
		break;
	case TBM_RowEnd:
		msBox.iCaretX = mpcView->GetPositionX(uiRowEnd, bAtRowEnd);
		break;
	}
	PlaceBoxCaret();
}


bool CTextEditing::IsBox(void) const { return mbBox; }
STextBox* CTextEditing::GetBox(void) { return &msBox; }  //The box's corners, while there is a box.


//////////////////////////////////////////////////////////////////////////
//
// Each of the box's rows' ranges, top to bottom: its characters from the
// box's left x to its right x.  A row shorter than the left edge has an
// empty range at its end.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::GetBoxRanges(CArrayTextRange* pasDest)
{
	size		uiRow;
	bool		bRowEnd;
	STextRange*	psRange;

	if (!mbBox)
	{
		return;
	}
	for (uiRow = msBox.TopRow(); uiRow <= msBox.BottomRow(); uiRow++)
	{
		psRange = pasDest->Add();
		psRange->uiStart = mpcView->FindPositionInRow(uiRow, msBox.Left(), &bRowEnd);
		psRange->uiEnd = mpcView->FindPositionInRow(uiRow, msBox.Right(), &bRowEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box to move the caret corner of: the one there is, or a new one with
// both corners at the caret, or the anchor at a selection's anchor.
// False if the view has no rows.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::StartBox(void)
{
	bool	bAnchorRowEnd;

	if (!mpcView->HasRows())
	{
		return false;
	}
	if (mbBox)
	{
		return true;
	}
	bAnchorRowEnd = IsSelected() ? false : mbCaretAtRowEnd;
	msBox.uiAnchorRow = mpcView->FindRow(GetAnchorPosition(), bAnchorRowEnd);
	msBox.iAnchorX = mpcView->GetPositionX(GetAnchorPosition(), bAnchorRowEnd);
	msBox.uiCaretRow = mpcView->FindRow(muiCaret, mbCaretAtRowEnd);
	msBox.iCaretX = mpcView->GetPositionX(muiCaret, mbCaretAtRowEnd);
	mbBox = true;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The caret goes to the box's caret corner, nothing else selected, and
// the view is told.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::PlaceBoxCaret(void)
{
	bool	bRowEnd;

	muiAnchor = MAX_SIZE;
	muiCaret = mpcView->FindPositionInRow(msBox.uiCaretRow, msBox.iCaretX, &bRowEnd);
	mbCaretAtRowEnd = bRowEnd;
	miUpDownX = -1;
	mpcView->MarksChanged();
	mpcView->ShowCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// The box ends, the caret left at its caret corner and nothing selected:
// before an edit that is made at the caret alone.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::EndBox(void)
{
	if (mbBox)
	{
		mbBox = false;
		mpcView->MarksChanged();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box of a text that can be edited becomes a selection of its rows'
// whole lines, with the last one's line feed: before an edit that works
// on lines, which then works on the box's.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::SelectBoxLines(void)
{
	size	uiStart;
	size	uiEnd;

	if (mbBox && mbEditable)
	{
		uiStart = mpcNavigation->FindLineStart(mpcView->GetRowStart(msBox.TopRow()));
		uiEnd = mpcNavigation->NextPosition(mpcNavigation->FindLineEnd(mpcView->GetRowStart(msBox.BottomRow())));
		Select(uiStart, uiEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Row uiRow's text reaches the box's left edge: it has a position there,
// where what is typed in the box goes.  A shorter row's goes at its end.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::IsBoxRowReached(size uiRow)
{
	size	uiPosition;
	bool	bRowEnd;

	uiPosition = mpcView->FindPositionInRow(uiRow, msBox.Left(), &bRowEnd);
	return mpcView->GetPositionX(uiPosition, bRowEnd) == msBox.Left();
}


//////////////////////////////////////////////////////////////////////////
//
// The row (from the box's top) whose edit says where the box goes after
// it: the caret's row if it reaches the box's left edge, else the first
// that does, else the caret's.
//
//////////////////////////////////////////////////////////////////////////
size CTextEditing::FindBoxReferenceRow(void)
{
	size	uiRow;

	if (!IsBoxRowReached(msBox.uiCaretRow))
	{
		for (uiRow = msBox.TopRow(); uiRow <= msBox.BottomRow(); uiRow++)
		{
			if (IsBoxRowReached(uiRow))
			{
				return uiRow - msBox.TopRow();
			}
		}
	}
	return msBox.uiCaretRow - msBox.TopRow();
}


//////////////////////////////////////////////////////////////////////////
//
// szText replaces each of the box's rows' ranges.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::TypeInBox(const char* szText)
{
	CArrayTextRange	asRanges;

	asRanges.Init();
	GetBoxRanges(&asRanges);
	ReplaceBoxRanges(&asRanges, NULL, szText);
	asRanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Backspace or delete in the box: a box with width has its ranges
// deleted.  One without is a caret on every row: the character before it
// (bBackwards) or after it goes on each row that reaches the box, not
// joining lines.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::DeleteInBox(bool bBackwards)
{
	CArrayTextRange	asRanges;
	STextRange*		psRange;
	size			uiRow;
	size			i;
	bool			bRowEnd;

	asRanges.Init();
	GetBoxRanges(&asRanges);
	if (!msBox.HasWidth())
	{
		for (i = 0; i < asRanges.NumElements(); i++)
		{
			psRange = asRanges.Get(i);
			uiRow = msBox.TopRow() + i;
			if (!IsBoxRowReached(uiRow))
			{
				continue;
			}
			if (bBackwards && (psRange->uiStart > mpcView->GetRowStart(uiRow)))
			{
				psRange->uiStart = mpcNavigation->PreviousPosition(psRange->uiStart);
			}
			else if (!bBackwards && (psRange->uiEnd < mpcView->GetRowEnd(uiRow, &bRowEnd)))
			{
				psRange->uiEnd = mpcNavigation->NextPosition(psRange->uiEnd);
			}
		}
	}
	ReplaceBoxRanges(&asRanges, NULL, "");
	asRanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Pasting in the box: as many lines as it has rows go one to a row,
// anything else goes on every row.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::PasteInBox(const char* szSource)
{
	CArrayTextRange	asRanges;
	CArrayChars		aszLines;
	CChars			szText;
	CChars			szLines;
	bool			bLineToRow;

	if ((szSource == NULL) || (szSource[0] == '\0'))
	{
		return;
	}
	szText.Init(szSource);
	MakeInsertable(&szText);
	asRanges.Init();
	aszLines.Init();
	GetBoxRanges(&asRanges);
	bLineToRow = false;
	if (!mbSingleLine)
	{
		szLines.Init(szText.Text());
		if (szLines.EndsWith("\n"))
		{
			szLines.RemoveFromEnd(1);
		}
		szLines.Split(&aszLines, '\n');
		szLines.Kill();
		bLineToRow = aszLines.NumElements() == asRanges.NumElements();
	}
	ReplaceBoxRanges(&asRanges, bLineToRow ? &aszLines : NULL, szText.Text());
	aszLines.Kill();
	asRanges.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The box's rows' ranges appended to pszDest, joined by line feeds.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::CopyBox(CChars* pszDest)
{
	CArrayTextRange	asRanges;
	STextRange*		psRange;
	size			i;

	asRanges.Init();
	GetBoxRanges(&asRanges);
	for (i = 0; i < asRanges.NumElements(); i++)
	{
		psRange = asRanges.Get(i);
		if (i > 0)
		{
			pszDest->Append('\n');
		}
		pszDest->AppendSubString(mpcDocument->Text(), psRange->uiStart, psRange->uiEnd);
	}
	asRanges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the box's rows' ranges replaced by its text (paszTexts' for the
// row, or szText for every row with paszTexts NULL), as one edit: one
// undo puts them all back (and ends the box).  The box is left with no
// width, after the reference row's text (FindBoxReferenceRow).  Text with
// line feeds in moves the rows: the box ends, the caret after the last
// row's text.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ReplaceBoxRanges(CArrayTextRange* pasRanges, CArrayChars* paszTexts, const char* szText)
{
	STextRange*	psRange;
	size		i;
	size		uiShift;
	size		uiReferenceRow;
	size		uiReference;
	size		uiLast;
	size		uiLength;
	bool		bLineFeeds;
	const char*	szRow;

	if (!BeginEditIfEditable())
	{
		return;
	}

	//Where the reference row's and the last row's texts end once all are in.
	uiReferenceRow = FindBoxReferenceRow();
	bLineFeeds = false;
	uiShift = 0;
	uiReference = 0;
	uiLast = 0;
	for (i = 0; i < pasRanges->NumElements(); i++)
	{
		psRange = pasRanges->Get(i);
		szRow = paszTexts ? paszTexts->GetText(i) : szText;
		uiLength = (size)strlen(szRow);
		if (strchr(szRow, '\n'))
		{
			bLineFeeds = true;
		}
		uiLast = psRange->uiStart + uiShift + uiLength;
		if (i == uiReferenceRow)
		{
			uiReference = uiLast;
		}
		uiShift = uiShift + uiLength - (psRange->uiEnd - psRange->uiStart);
	}

	mbBoxEditing = true;
	ReplaceEachRange(pasRanges->GetData(), pasRanges->NumElements(), paszTexts, szText);
	mbBoxEditing = false;

	if (bLineFeeds)
	{
		mbBox = false;
		muiAnchor = MAX_SIZE;
		muiCaret = uiLast;
		EditDone();
		mpcView->ShowCaret();
		return;
	}
	muiCaret = uiReference;
	EditDone();
	msBox.iAnchorX = mpcView->GetPositionX(uiReference, false);
	msBox.iCaretX = msBox.iAnchorX;
	PlaceBoxCaret();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ClearSelection(void)
{
	muiAnchor = MAX_SIZE;
	mbBox = false;
	mpcView->MarksChanged();
}


//////////////////////////////////////////////////////////////////////////
//
// To the row above or below, or a page of rows, as near the x up and
// down started at as the row goes.  Up from the first row goes to the
// start of the text and down from the last to its end; a page up or down
// from them doesn't move.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveUpDown(ETextEditingMove eMove, bool bSelect)
{
	size	uiRow;
	size	uiPosition;
	bool	bRowEnd;
	bool	bDown;
	bool	bPage;
	bool	bAtEnd;

	if (!mpcView->HasRows())
	{
		return;
	}

	bDown = (eMove == TEM_RowDown) || (eMove == TEM_PageDown);
	bPage = (eMove == TEM_PageUp) || (eMove == TEM_PageDown);
	if (miUpDownX < 0)
	{
		miUpDownX = GetCaretX();
	}

	uiRow = GetCaretRow();
	bAtEnd = bDown ? (uiRow + 1 == mpcView->NumRows()) : (uiRow == 0);
	if (bAtEnd)
	{
		if (!bPage)
		{
			MoveCaret(bDown ? mpcDocument->Length() : 0, bSelect, false, true);
		}
		return;
	}

	if (bPage)
	{
		uiRow = mpcView->ScrollPage(uiRow, bDown);
	}
	else if (bDown)
	{
		uiRow++;
	}
	else
	{
		uiRow--;
	}

	uiPosition = mpcView->FindPositionInRow(uiRow, miUpDownX, &bRowEnd);
	MoveCaret(uiPosition, bSelect, bRowEnd, true);
}


//////////////////////////////////////////////////////////////////////////
//
// To the start of a wrapped row, then to the first character on the line
// that isn't a space, then to the start of the line, and back.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveHome(bool bSelect)
{
	size	uiLineStart;
	size	uiIndent;
	size	uiRowStart;

	uiLineStart = mpcNavigation->FindLineStart(muiCaret);
	if (mpcView->HasRows())
	{
		uiRowStart = mpcView->GetRowStart(GetCaretRow());
		if ((uiRowStart > uiLineStart) && ((uiRowStart != muiCaret) || mbCaretAtRowEnd))
		{
			MoveCaret(uiRowStart, bSelect);
			return;
		}
	}

	uiIndent = mpcNavigation->FindLineIndent(uiLineStart);
	MoveCaret(muiCaret == uiIndent ? uiLineStart : uiIndent, bSelect);
}


//////////////////////////////////////////////////////////////////////////
//
// To the end of a wrapped row, then to the end of the line.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveEnd(bool bSelect)
{
	size	uiRowEnd;
	bool	bRowEnd;

	if (mpcView->HasRows())
	{
		uiRowEnd = mpcView->GetRowEnd(GetCaretRow(), &bRowEnd);
		if (bRowEnd && !((muiCaret == uiRowEnd) && mbCaretAtRowEnd))
		{
			MoveCaret(uiRowEnd, bSelect, true);
			return;
		}
	}
	MoveCaret(mpcNavigation->FindLineEnd(muiCaret), bSelect);
}


//////////////////////////////////////////////////////////////////////////
//
// c replaces the selection.  Without one it is inserted, or with bInsert
// false it overwrites the character after the caret unless that ends the
// line.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Printable(char c, bool bInsert)
{
	char		sz[2];
	const char*	szText;

	sz[0] = c;
	sz[1] = '\0';
	if (mbBox)
	{
		TypeInBox(sz);
		return;
	}
	if (!BeginEditIfEditable())
	{
		return;
	}

	mpcDocument->GetUndo()->Typed(c, IsSelected() ? MAX_SIZE : muiCaret);
	szText = mpcDocument->Text();
	if (!IsSelected() && !bInsert && (muiCaret < mpcDocument->Length()) && (szText[muiCaret] != '\n') && (szText[muiCaret] != '\r'))
	{
		RemoveText(muiCaret, mpcNavigation->NextPosition(muiCaret));
	}
	ReplaceSelection(sz);
	if ((c == '}') && mbBraceIndent)
	{
		AlignClosingBrace();
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// In code, a "}" has just been typed before the caret: if it is the
// first thing on its line, the line's indent becomes that of the line
// the "{" it closes is on.  One that closes nothing is left where it is.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::AlignClosingBrace(void)
{
	CChars	szIndent;
	size	uiClose;
	size	uiOpen;
	size	uiLineStart;

	uiClose = muiCaret - 1;
	uiLineStart = mpcNavigation->FindLineStart(uiClose);
	if ((mpcNavigation->FindLineIndent(uiLineStart) != uiClose) || !mpcNavigation->FindOpeningBracket(uiClose, &uiOpen))
	{
		return;
	}
	szIndent.Init();
	AppendIndent(mpcNavigation->FindLineEnd(uiOpen), &szIndent);
	if (!szIndent.Equals(&mpcDocument->Text()[uiLineStart], uiClose - uiLineStart))
	{
		RemoveText(uiLineStart, uiClose);
		InsertText(uiLineStart, szIndent.Text());
		muiCaret = uiLineStart + szIndent.Length() + 1;
	}
	szIndent.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tab replaces the selection, or is inserted; in a box, on each of its
// rows.  A selection over more than one line has its lines indented
// instead.  bInsert is ignored, tabs never overwrite.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Tab(bool bInsert)
{
	size	uiStart;
	size	uiEnd;

	if (mbBox)
	{
		TypeInBox("\t");
		return;
	}
	if (!BeginEditIfEditable())
	{
		return;
	}

	GetSelection(&uiStart, &uiEnd);
	if (mpcNavigation->FindLineStart(uiStart) != mpcNavigation->FindLineStart(uiEnd))
	{
		IndentLines(uiStart, uiEnd);
	}
	else
	{
		ReplaceSelection("\t");
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Removes a tab, or a tab's worth of spaces, from the start of the lines
// the selection is over, or the caret's line.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::BackTab(void)
{
	size	uiStart;
	size	uiEnd;

	SelectBoxLines();
	if (!BeginEditIfEditable())
	{
		return;
	}

	GetSelection(&uiStart, &uiEnd);
	OutdentLines(uiStart, uiEnd);
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The spaces and tabs the line uiPosition is on starts with, as far as
// uiPosition, appended: what a line started from there is indented by.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::AppendIndent(size uiPosition, CChars* pszDest)
{
	size	uiLineStart;
	size	uiIndent;

	uiLineStart = mpcNavigation->FindLineStart(uiPosition);
	uiIndent = mpcNavigation->FindLineIndent(uiLineStart);
	if (uiIndent > uiPosition)
	{
		uiIndent = uiPosition;
	}
	pszDest->AppendSubString(mpcDocument->Text(), uiLineStart, uiIndent);
}


//////////////////////////////////////////////////////////////////////////
//
// In code: whether the last thing before uiPosition on its line, spaces
// and tabs aside, is a "{", so that what follows it is a level deeper.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::IsBraceBefore(size uiPosition)
{
	const char*	szText;
	size		uiLineStart;

	if (!mbBraceIndent)
	{
		return false;
	}
	szText = mpcDocument->Text();
	uiLineStart = mpcNavigation->FindLineStart(uiPosition);
	while ((uiPosition > uiLineStart) && CTextNavigation::IsSpaceOrTab(szText[uiPosition - 1]))
	{
		uiPosition--;
	}
	return (uiPosition > uiLineStart) && (szText[uiPosition - 1] == '{');
}


//////////////////////////////////////////////////////////////////////////
//
// A line feed replaces the selection, or is inserted, and the new line
// starts with the indent of the line it was typed on.  In code, a tab
// more after a "{"; and between a "{" and the "}" that follows it the "}"
// goes on a line of its own after the new one, under its "{"'s line.  Not
// in a single line text, nor are the other enters.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Enter(void)
{
	const char*	szText;
	CChars		szLine;
	CChars		szIndent;
	size		uiStart;
	size		uiEnd;
	size		uiCaret;
	size		uiSpaces;
	bool		bBrace;

	if (mbSingleLine || !BeginEditIfEditable())
	{
		return;
	}
	EndBox();

	GetSelection(&uiStart, &uiEnd);
	szIndent.Init();
	AppendIndent(uiStart, &szIndent);
	szLine.Init("\n");
	szLine.Append(szIndent);
	bBrace = IsBraceBefore(uiStart);
	if (bBrace)
	{
		szLine.Append('\t');
	}
	szText = mpcDocument->Text();
	uiSpaces = 0;
	while (CTextNavigation::IsSpaceOrTab(szText[uiEnd + uiSpaces]))
	{
		uiSpaces++;
	}
	bBrace = bBrace && (szText[uiEnd + uiSpaces] == '}');

	ReplaceSelection(szLine.Text());
	if (bBrace)
	{
		uiCaret = muiCaret;
		if (uiSpaces > 0)
		{
			RemoveText(uiCaret, uiCaret + uiSpaces);
		}
		szLine.Set("\n");
		szLine.Append(szIndent);
		InsertText(uiCaret, szLine.Text());
		muiCaret = uiCaret;
	}
	szLine.Kill();
	szIndent.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts a new line before the caret's line, with that line's indent,
// and the caret goes to it.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::HomeEnter(void)
{
	CChars	szLine;
	size	uiLineStart;

	if (mbSingleLine || !BeginEditIfEditable())
	{
		return;
	}
	EndBox();

	muiAnchor = MAX_SIZE;
	uiLineStart = mpcNavigation->FindLineStart(muiCaret);
	szLine.Init();
	AppendIndent(mpcNavigation->FindLineEnd(uiLineStart), &szLine);
	szLine.Append('\n');
	InsertText(uiLineStart, szLine.Text());
	muiCaret = uiLineStart + szLine.Length() - 1;
	szLine.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Starts a new line after the caret's line, with that line's indent (in
// code, a tab more after a "{"), and the caret goes to it.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::EndEnter(void)
{
	CChars	szLine;

	if (mbSingleLine || !BeginEditIfEditable())
	{
		return;
	}
	EndBox();

	muiAnchor = MAX_SIZE;
	muiCaret = mpcNavigation->FindLineEnd(muiCaret);
	szLine.Init("\n");
	AppendIndent(muiCaret, &szLine);
	if (IsBraceBefore(muiCaret))
	{
		szLine.Append('\t');
	}
	InsertText(muiCaret, szLine.Text());
	szLine.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the selection, or the character after the caret.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Delete(void)
{
	if (mbBox)
	{
		DeleteInBox(false);
		return;
	}
	if (!BeginEditIfEditable())
	{
		return;
	}

	if (!DeleteSelection())
	{
		RemoveText(muiCaret, mpcNavigation->NextPosition(muiCaret));
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the selection, or the character before the caret.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Backspace(void)
{
	if (mbBox)
	{
		DeleteInBox(true);
		return;
	}
	if (!BeginEditIfEditable())
	{
		return;
	}

	if (!DeleteSelection())
	{
		RemoveText(mpcNavigation->PreviousPosition(muiCaret), muiCaret);
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes from the caret to the end of the word, or the spaces, it is
// in.  A selection is deleted instead.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::DeleteWordRemainingRight(void)
{
	if (!BeginEditIfEditable())
	{
		return;
	}
	EndBox();

	if (!DeleteSelection())
	{
		RemoveText(muiCaret, mpcNavigation->FindWordRight(muiCaret));
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes from the start of the word, or the spaces, the caret is in to
// the caret.  A selection is deleted instead.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::DeleteWordRemainingLeft(void)
{
	if (!BeginEditIfEditable())
	{
		return;
	}
	EndBox();

	if (!DeleteSelection())
	{
		RemoveText(mpcNavigation->FindWordLeft(muiCaret), muiCaret);
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Deletes the lines the selection is over, or the caret's line, with
// their line feed.  The last line takes the line feed before it.  The
// caret stays as far along the line it is left on.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::DeleteLine(void)
{
	size	uiStart;
	size	uiEnd;
	size	uiColumn;

	SelectBoxLines();
	if (!BeginEditIfEditable())
	{
		return;
	}

	uiColumn = mpcNavigation->CountColumns(mpcNavigation->FindLineStart(muiCaret), muiCaret);
	FindLinesSelected(&uiStart, &uiEnd);
	if (uiEnd < mpcDocument->Length())
	{
		uiEnd = mpcNavigation->NextPosition(uiEnd);
	}
	else if (uiStart > 0)
	{
		uiStart = mpcNavigation->PreviousPosition(uiStart);
	}

	muiAnchor = MAX_SIZE;
	RemoveText(uiStart, uiEnd);
	muiCaret = mpcNavigation->FindColumn(mpcNavigation->FindLineStart(uiStart), uiColumn);
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection is copied in front of itself and the copy after it stays
// selected.  Without one the caret's line is copied above itself and the
// caret goes with the line below; a single line text's isn't.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Duplicate(void)
{
	size	uiStart;
	size	uiEnd;
	CChars	szCopy;

	SelectBoxLines();
	if (!BeginEditIfEditable())
	{
		return;
	}

	szCopy.Init();
	if (GetSelection(&uiStart, &uiEnd))
	{
		szCopy.AppendSubString(mpcDocument->Text(), uiStart, uiEnd);
	}
	else if (mbSingleLine)
	{
		szCopy.Kill();
		EditDone();
		return;
	}
	else
	{
		uiStart = mpcNavigation->FindLineStart(muiCaret);
		uiEnd = mpcNavigation->FindLineEnd(muiCaret);
		szCopy.AppendSubString(mpcDocument->Text(), uiStart, uiEnd);
		szCopy.Append('\n');
	}
	InsertText(uiStart, szCopy.Text());
	szCopy.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection is appended to pszDest and deleted.  Without one the
// caret's line is cut, but nothing of a single line text: all of it would
// go.  A text that isn't editable only copies what would be cut.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Cut(CChars* pszDest)
{
	if (mbBox)
	{
		CopyBox(pszDest);
		TypeInBox("");
		return;
	}
	BeginEdit();
	if (!IsSelected())
	{
		if (!mbSingleLine)
		{
			CutLine(pszDest);
		}
		return;
	}

	Copy(pszDest);
	if (mbEditable)
	{
		DeleteSelection();
		EditDone();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The caret's line, with its line feed, is appended to pszDest and
// deleted.  The caret stays as far along the line that moves up into its
// place.  With a selection only the selection is cut.  A text that isn't
// editable only copies what would be cut.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::CutLine(CChars* pszDest)
{
	size	uiLineStart;
	size	uiEnd;
	size	uiColumn;

	SelectBoxLines();
	BeginEdit();
	if (IsSelected())
	{
		Cut(pszDest);
		return;
	}

	uiLineStart = mpcNavigation->FindLineStart(muiCaret);
	uiColumn = mpcNavigation->CountColumns(uiLineStart, muiCaret);
	uiEnd = mpcNavigation->NextPosition(mpcNavigation->FindLineEnd(muiCaret));
	pszDest->AppendSubString(mpcDocument->Text(), uiLineStart, uiEnd);
	if (!mbEditable)
	{
		return;
	}
	RemoveText(uiLineStart, uiEnd);
	muiCaret = mpcNavigation->FindColumn(uiLineStart, uiColumn);
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection is appended to pszDest.  Without one nothing is copied.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Copy(CChars* pszDest)
{
	size	uiStart;
	size	uiEnd;

	if (mbBox)
	{
		CopyBox(pszDest);
	}
	else if (GetSelection(&uiStart, &uiEnd))
	{
		pszDest->AppendSubString(mpcDocument->Text(), uiStart, uiEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szSource replaces the selection, or is inserted, its line breaks made
// insertable (MakeInsertable).  Pasting nothing leaves a selection where
// it is.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::Paste(const char* szSource)
{
	CChars	szText;

	if (mbBox)
	{
		PasteInBox(szSource);
		return;
	}
	if (!BeginEditIfEditable() || (szSource == NULL) || (szSource[0] == '\0'))
	{
		return;
	}

	szText.Init(szSource);
	MakeInsertable(&szText);
	ReplaceSelection(szText.Text());
	szText.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// szSource, the rows a box selection copied, is pasted as a column: its
// first line goes in at the caret (over the selection, if there is one)
// and each line after it at the same column of the next line down.  A
// line that doesn't reach the column is filled out to it with spaces and
// lines are added after the text's last for the rows past it.  The caret
// is left after the last row's text.  It is one edit.  In a box, or in a
// single line text, it is pasted as Paste pastes it.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::PasteBlock(char* szSource)
{
	CChars		szText;
	CArrayChars	aszLines;
	CChars		szSpaces;
	size		uiLineStart;
	size		uiLineEnd;
	size		uiPosition;
	size		uiColumn;
	size		uiColumns;
	size		i;

	if (mbBox || mbSingleLine)
	{
		Paste(szSource);
		return;
	}
	if (!BeginEditIfEditable() || (szSource == NULL) || (szSource[0] == '\0'))
	{
		return;
	}

	szText.Init(szSource);
	MakeInsertable(&szText);
	if (szText.EndsWith("\n"))
	{
		szText.RemoveFromEnd(1);
	}
	aszLines.Init();
	szText.Split(&aszLines, '\n');
	DeleteSelection();
	muiAnchor = MAX_SIZE;

	uiLineStart = mpcNavigation->FindLineStart(muiCaret);
	uiColumn = mpcNavigation->CountColumns(uiLineStart, muiCaret);
	uiPosition = muiCaret;
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (i > 0)
		{
			//The next line down, added if the text ends here; the column there, filled out to if the line is short.
			uiLineEnd = mpcNavigation->FindLineEnd(uiLineStart);
			if (uiLineEnd >= mpcDocument->Length())
			{
				InsertText(mpcDocument->Length(), "\n");
			}
			uiLineStart = mpcNavigation->NextPosition(uiLineEnd);
			uiPosition = mpcNavigation->FindColumn(uiLineStart, uiColumn);
			uiColumns = mpcNavigation->CountColumns(uiLineStart, uiPosition);
			if (uiColumns < uiColumn)
			{
				szSpaces.Init();
				szSpaces.Append(' ', uiColumn - uiColumns);
				InsertText(uiPosition, szSpaces.Text());
				uiPosition += szSpaces.Length();
				szSpaces.Kill();
			}
		}
		InsertText(uiPosition, aszLines.GetText(i));
		uiPosition += aszLines.Get(i)->Length();
	}
	muiCaret = uiPosition;
	aszLines.Kill();
	szText.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The text from uiStart to uiEnd is moved to uiTo, or with bCopy copied
// there, as one edit: one undo puts it back, with the selection before
// it.  The text at uiTo is selected after, the caret at its end, as a
// dropped drag leaves it.  uiTo inside the text, or at either end of it,
// moves nothing.  False if nothing was moved: the text can't be edited, the
// range is empty, or one of the three is past the end or inside a code point.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::MoveText(size uiStart, size uiEnd, size uiTo, bool bCopy)
{
	CChars	szText;
	size	uiLength;

	if (!mbEditable || (uiEnd <= uiStart) || (uiEnd > mpcDocument->Length()) || (uiTo > mpcDocument->Length()) || ((uiTo >= uiStart) && (uiTo <= uiEnd)))
	{
		return false;
	}
	if (mpcNavigation->IsInsideCodePoint(uiStart) || mpcNavigation->IsInsideCodePoint(uiEnd) || mpcNavigation->IsInsideCodePoint(uiTo))
	{
		return false;
	}

	BeginEdit();
	uiLength = uiEnd - uiStart;
	szText.Init();
	szText.AppendSubString(mpcDocument->Text(), uiStart, uiEnd);
	InsertText(uiTo, szText.Text());
	szText.Kill();
	if (!bCopy)
	{
		if (uiTo < uiStart)
		{
			uiStart += uiLength;
			uiEnd += uiLength;
		}
		RemoveText(uiStart, uiEnd);
		if (uiTo > uiStart)
		{
			uiTo -= uiLength;
		}
	}
	muiAnchor = uiTo;
	muiCaret = uiTo + uiLength;
	EditDone();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the ranges, in order and not overlapping, becomes szText, as
// one edit: one undo puts them all back.  A rename's places in a file,
// say.  False if the text can't be edited or a range is out of order or
// past the end.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::ReplaceRanges(STextRange* asRanges, size uiNumRanges, const char* szText)
{
	return ReplaceRanges(asRanges, uiNumRanges, NULL, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Each range becomes its own text, paszTexts' at its index, as one edit:
// a find's matches replaced with what a regular expression's groups make
// of each.  False too if there isn't a text for each range.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::ReplaceRanges(STextRange* asRanges, size uiNumRanges, CArrayChars* paszTexts)
{
	if (paszTexts->NumElements() != uiNumRanges)
	{
		return false;
	}
	return ReplaceRanges(asRanges, uiNumRanges, paszTexts, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::ReplaceRanges(STextRange* asRanges, size uiNumRanges, CArrayChars* paszTexts, const char* szText)
{
	size	i;

	if (!mbEditable || (uiNumRanges == 0))
	{
		return false;
	}
	for (i = 0; i < uiNumRanges; i++)
	{
		if ((asRanges[i].uiStart > asRanges[i].uiEnd) || (asRanges[i].uiEnd > mpcDocument->Length()) || ((i > 0) && (asRanges[i].uiStart < asRanges[i - 1].uiEnd)))
		{
			return false;
		}
		if (mpcNavigation->IsInsideCodePoint(asRanges[i].uiStart) || mpcNavigation->IsInsideCodePoint(asRanges[i].uiEnd))
		{
			return false;
		}
	}

	BeginEdit();
	ReplaceEachRange(asRanges, uiNumRanges, paszTexts, szText);
	EditDone();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the ranges, in order and not overlapping, becomes its text:
// paszTexts' for the range, or szText for every range with paszTexts
// NULL.  From the last so each range's place is still where it was.
// Inside an edit.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ReplaceEachRange(STextRange* asRanges, size uiNumRanges, CArrayChars* paszTexts, const char* szText)
{
	size	i;

	for (i = uiNumRanges; i > 0; i--)
	{
		RemoveText(asRanges[i - 1].uiStart, asRanges[i - 1].uiEnd);
		InsertText(asRanges[i - 1].uiStart, paszTexts ? paszTexts->GetText(i - 1) : szText);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All of the text becomes szText, its line breaks made insertable
// (MakeInsertable), as one edit.  The caret goes to the end.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ReplaceText(const char* szText)
{
	CChars	szNew;

	if (!BeginEditIfEditable())
	{
		return;
	}

	szNew.Init(szText == NULL ? "" : szText);
	MakeInsertable(&szNew);
	if (!szNew.Equals(mpcDocument->Text()))
	{
		mbBox = false;
		muiAnchor = MAX_SIZE;
		RemoveText(0, mpcDocument->Length());
		InsertText(0, szNew.Text());
		muiCaret = mpcDocument->Length();
	}
	else
	{
		MoveCaret(mpcDocument->Length(), false);
	}
	szNew.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The caret, and the selection's start, at or after text put in move
// with it.  Inside text taken out they go to where it was.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::DocumentChanged(STextDocumentChange* psChange)
{
	size	uiLength;

	mbEdited = true;
	masShrinks.ReInit();
	if (!mbBoxEditing)
	{
		mbBox = false;
	}
	uiLength = psChange->Length();
	if (psChange->eChange == TDC_Inserted)
	{
		if (muiCaret >= psChange->uiStart)
		{
			muiCaret += uiLength;
		}
		if ((muiAnchor != MAX_SIZE) && (muiAnchor >= psChange->uiStart))
		{
			muiAnchor += uiLength;
		}
		return;
	}

	if (muiCaret >= psChange->uiEnd)
	{
		muiCaret -= uiLength;
	}
	else if (muiCaret > psChange->uiStart)
	{
		muiCaret = psChange->uiStart;
	}
	if (muiAnchor != MAX_SIZE)
	{
		if (muiAnchor >= psChange->uiEnd)
		{
			muiAnchor -= uiLength;
		}
		else if (muiAnchor > psChange->uiStart)
		{
			muiAnchor = psChange->uiStart;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All the edits' changes are made by InsertText and RemoveText.  The
// first change of an edit notes the caret and selection before it,
// unless the edit noted them as it began (BeginEdit).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::InsertText(size uiPosition, const char* szText)
{
	if (szText[0] == '\0')
	{
		return;
	}
	mpcDocument->StartEdit(muiCaret, muiAnchor);
	mpcDocument->Insert(uiPosition, szText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::RemoveText(size uiStart, size uiEnd)
{
	if (uiEnd <= uiStart)
	{
		return;
	}
	mpcDocument->StartEdit(muiCaret, muiAnchor);
	mpcDocument->Remove(uiStart, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// szText replaces the selection, or is inserted at the caret.  The caret
// is after it and nothing is selected.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ReplaceSelection(const char* szText)
{
	DeleteSelection();
	muiAnchor = MAX_SIZE;
	InsertText(muiCaret, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Text put in has line feeds for line breaks: carriage returns become
// line feeds, or go where they come before one.  A single line text has
// spaces for them instead.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MakeInsertable(CChars* pszText)
{
	if (mbSingleLine)
	{
		pszText->Replace("\r\n", " ");
		pszText->Replace('\r', ' ');
		pszText->Replace('\n', ' ');
	}
	else
	{
		pszText->Replace("\r\n", "\n");
		pszText->Replace('\r', '\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Returns false if nothing was selected.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::DeleteSelection(void)
{
	size	uiStart;
	size	uiEnd;

	if (!GetSelection(&uiStart, &uiEnd))
	{
		return false;
	}
	muiAnchor = MAX_SIZE;
	RemoveText(uiStart, uiEnd);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The starts of the lines from uiStart's to uiEnd's, but not uiEnd's if
// it is at its start and after uiStart.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::FindLines(size uiStart, size uiEnd, CArrayTextLineStart* pauiLineStarts)
{
	size	uiLine;

	uiLine = mpcNavigation->FindLineStart(uiStart);
	for (;;)
	{
		*pauiLineStarts->Add() = uiLine;
		uiLine = mpcNavigation->FindLineEnd(uiLine);
		if (uiLine >= mpcDocument->Length())
		{
			break;
		}
		uiLine = mpcNavigation->NextPosition(uiLine);
		if (uiLine >= uiEnd)
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Inserts a tab at the start of each line from uiStart's to uiEnd's
// (FindLines) that has anything on it.  A selection that started at the
// start of a line still does.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::IndentLines(size uiStart, size uiEnd)
{
	CArrayTextLineStart	auiLineStarts;
	size				uiLine;
	size				i;
	bool				bAnchorFirst;
	bool				bAtLineStart;

	auiLineStarts.Init();
	FindLines(uiStart, uiEnd, &auiLineStarts);
	bAtLineStart = (*auiLineStarts.Get(0) == uiStart);
	bAnchorFirst = (muiAnchor != MAX_SIZE) && (muiAnchor < muiCaret);
	i = auiLineStarts.NumElements();
	while (i > 0)
	{
		i--;
		uiLine = *auiLineStarts.Get(i);
		if (mpcNavigation->FindLineEnd(uiLine) > uiLine)
		{
			InsertText(uiLine, "\t");
		}
	}
	auiLineStarts.Kill();

	if (bAtLineStart)
	{
		KeepSelectionStart(uiStart, bAnchorFirst);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was put in at the start of the selection's first line pushed the
// selection's start along with it: it is put back at uiStart, the anchor
// if that was first (bAnchorFirst, as it was before the edit), else the
// caret.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::KeepSelectionStart(size uiStart, bool bAnchorFirst)
{
	if (bAnchorFirst)
	{
		muiAnchor = uiStart;
	}
	else if (muiAnchor != MAX_SIZE)
	{
		muiCaret = uiStart;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The whole lines the selection is over, or the caret's line: from the
// first's start to the last's end, before its line feed.  A selection
// that ends at the start of a line doesn't take that line.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::FindLinesSelected(size* puiStart, size* puiEnd)
{
	size	uiStart;
	size	uiEnd;
	bool	bSelected;

	bSelected = GetSelection(&uiStart, &uiEnd);
	uiStart = mpcNavigation->FindLineStart(uiStart);
	if (bSelected && (uiEnd > uiStart) && (mpcNavigation->FindLineStart(uiEnd) == uiEnd))
	{
		uiEnd = mpcNavigation->PreviousPosition(uiEnd);
	}
	*puiStart = uiStart;
	*puiEnd = mpcNavigation->FindLineEnd(uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// The selected lines, or the caret's line, change places with the line
// after them (bDown) or before them, and the caret and the selection go
// with them.  Nothing moves past the text's ends, nor in a single line
// text.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::MoveLines(bool bDown)
{
	CChars	szMoved;
	CChars	szBreak;
	size	uiStart;
	size	uiEnd;
	size	uiOtherStart;
	size	uiOtherEnd;
	size	uiCaret;
	size	uiAnchor;
	size	uiShift;

	SelectBoxLines();
	if (mbSingleLine || !BeginEditIfEditable())
	{
		return;
	}
	FindLinesSelected(&uiStart, &uiEnd);
	if (bDown ? (uiEnd >= mpcDocument->Length()) : (uiStart == 0))
	{
		EditDone();
		return;
	}

	//The line beside them, and what parts it from them: it is taken out and put back on their other side.
	uiCaret = muiCaret;
	uiAnchor = muiAnchor;
	szMoved.Init();
	szBreak.Init();
	if (bDown)
	{
		uiOtherStart = mpcNavigation->NextPosition(uiEnd);
		uiOtherEnd = mpcNavigation->FindLineEnd(uiOtherStart);
		szBreak.AppendSubString(mpcDocument->Text(), uiEnd, uiOtherStart);
		szMoved.AppendSubString(mpcDocument->Text(), uiOtherStart, uiOtherEnd);
		szMoved.Append(szBreak);
		RemoveText(uiEnd, uiOtherEnd);
		InsertText(uiStart, szMoved.Text());
		uiShift = szMoved.Length();
		muiCaret = uiCaret + uiShift;
		muiAnchor = (uiAnchor == MAX_SIZE) ? MAX_SIZE : uiAnchor + uiShift;

		//A selection with its last line's line feed: the text's last line needn't have one.
		if (muiCaret > mpcDocument->Length())
		{
			muiCaret = mpcDocument->Length();
		}
		if ((muiAnchor != MAX_SIZE) && (muiAnchor > mpcDocument->Length()))
		{
			muiAnchor = mpcDocument->Length();
		}
	}
	else
	{
		uiOtherEnd = mpcNavigation->PreviousPosition(uiStart);
		uiOtherStart = mpcNavigation->FindLineStart(uiOtherEnd);
		szBreak.AppendSubString(mpcDocument->Text(), uiOtherEnd, uiStart);
		szMoved.Append(szBreak);
		szMoved.AppendSubString(mpcDocument->Text(), uiOtherStart, uiOtherEnd);
		InsertText(uiEnd, szMoved.Text());
		RemoveText(uiOtherStart, uiStart);
		uiShift = uiStart - uiOtherStart;
		muiCaret = uiCaret - uiShift;
		muiAnchor = (uiAnchor == MAX_SIZE) ? MAX_SIZE : uiAnchor - uiShift;
	}
	szBreak.Kill();
	szMoved.Kill();
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The selected lines, or the caret's line, are commented out (bComment)
// with the text's line mark, put in one column: that of the least
// indented of them, so the marks line up under the code round them.  Or
// uncommented: the mark is taken off each of them that starts with it,
// after its indent.  Lines with nothing on them are left, and the
// selection stays over the lines.  Nothing in a text without a line mark
// (SetComments).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::CommentLines(bool bComment)
{
	CArrayTextLineStart	auiLineStarts;
	const char*			szText;
	size				uiMark;
	size				uiStart;
	size				uiEnd;
	size				uiLine;
	size				uiIndent;
	size				uiColumn;
	size				uiLeast;
	size				i;
	bool				bAnchorFirst;
	bool				bAtLineStart;

	if (mszLineComment == NULL)
	{
		return;
	}
	SelectBoxLines();
	if (!BeginEditIfEditable())
	{
		return;
	}
	uiMark = (size)strlen(mszLineComment);
	GetSelection(&uiStart, &uiEnd);
	auiLineStarts.Init();
	FindLines(uiStart, uiEnd, &auiLineStarts);
	bAtLineStart = (*auiLineStarts.Get(0) == uiStart);
	bAnchorFirst = (muiAnchor != MAX_SIZE) && (muiAnchor < muiCaret);

	//The column the marks go in: the least indent of the lines that have anything on them.
	uiLeast = MAX_SIZE;
	for (i = 0; i < auiLineStarts.NumElements(); i++)
	{
		uiLine = *auiLineStarts.Get(i);
		uiIndent = mpcNavigation->FindLineIndent(uiLine);
		uiColumn = mpcNavigation->CountColumns(uiLine, uiIndent);
		if ((uiIndent < mpcNavigation->FindLineEnd(uiLine)) && (uiColumn < uiLeast))
		{
			uiLeast = uiColumn;
		}
	}

	i = auiLineStarts.NumElements();
	while (i > 0)
	{
		i--;
		uiLine = *auiLineStarts.Get(i);
		uiIndent = mpcNavigation->FindLineIndent(uiLine);
		if (uiIndent == mpcNavigation->FindLineEnd(uiLine))
		{
			continue;
		}
		if (bComment)
		{
			InsertText(mpcNavigation->FindColumn(uiLine, uiLeast), mszLineComment);
		}
		else
		{
			szText = mpcDocument->Text();
			if ((mpcDocument->Length() - uiIndent >= uiMark) && (memcmp(&szText[uiIndent], mszLineComment, uiMark) == 0))
			{
				RemoveText(uiIndent, uiIndent + uiMark);
			}
		}
	}
	auiLineStarts.Kill();

	if (bAtLineStart && bComment)
	{
		KeepSelectionStart(uiStart, bAnchorFirst);
	}
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection is made a comment with the text's block marks round it;
// or, if it has them round it already, they are taken off.  It stays
// selected.  With nothing selected the marks are put in at the caret,
// which goes between them.  Nothing in a text without block marks
// (SetComments).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ToggleBlockComment(void)
{
	const char*	szText;
	size		uiOpen;
	size		uiClose;
	size		uiStart;
	size		uiEnd;
	bool		bAnchorFirst;

	if ((mszBlockOpen == NULL) || (mszBlockClose == NULL))
	{
		return;
	}
	if (!BeginEditIfEditable())
	{
		return;
	}
	EndBox();
	uiOpen = (size)strlen(mszBlockOpen);
	uiClose = (size)strlen(mszBlockClose);
	if (!GetSelection(&uiStart, &uiEnd))
	{
		InsertText(muiCaret, mszBlockOpen);
		uiStart = muiCaret;
		InsertText(uiStart, mszBlockClose);
		muiCaret = uiStart;
		EditDone();
		return;
	}

	bAnchorFirst = muiAnchor < muiCaret;
	szText = mpcDocument->Text();
	if ((uiEnd - uiStart >= uiOpen + uiClose) && (memcmp(&szText[uiStart], mszBlockOpen, uiOpen) == 0) && (memcmp(&szText[uiEnd - uiClose], mszBlockClose, uiClose) == 0))
	{
		RemoveText(uiEnd - uiClose, uiEnd);
		RemoveText(uiStart, uiStart + uiOpen);
		uiEnd -= uiOpen + uiClose;
	}
	else
	{
		InsertText(uiEnd, mszBlockClose);
		InsertText(uiStart, mszBlockOpen);
		uiEnd += uiOpen + uiClose;
	}
	muiAnchor = bAnchorFirst ? uiStart : uiEnd;
	muiCaret = bAnchorFirst ? uiEnd : uiStart;
	EditDone();
}


//////////////////////////////////////////////////////////////////////////
//
// Removes a tab, or up to a tab's worth of spaces, from the start of each
// line from uiStart's to uiEnd's (FindLines).
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::OutdentLines(size uiStart, size uiEnd)
{
	CArrayTextLineStart	auiLineStarts;
	size				uiLine;
	size				i;
	size				uiRemove;
	const char*			szText;

	auiLineStarts.Init();
	FindLines(uiStart, uiEnd, &auiLineStarts);
	i = auiLineStarts.NumElements();
	while (i > 0)
	{
		i--;
		uiLine = *auiLineStarts.Get(i);
		szText = mpcDocument->Text();
		uiRemove = 0;
		if (szText[uiLine] == '\t')
		{
			uiRemove = 1;
		}
		else
		{
			while ((uiRemove < muiTabWidth) && (szText[uiLine + uiRemove] == ' '))
			{
				uiRemove++;
			}
		}
		RemoveText(uiLine, uiLine + uiRemove);
	}
	auiLineStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit action begins (typing, deleting, pasting ...): the caret and
// selection are noted as they are, before it moves them or changes the
// text, for undo to put back.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::BeginEdit(void)
{
	mbEdited = false;
	mpcDocument->BeginEdit(muiCaret, muiAnchor);

	//An anchor at the caret selects nothing: left there, an edit that moves one of them would select what is between.
	if (muiAnchor == muiCaret)
	{
		muiAnchor = MAX_SIZE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edit begins (BeginEdit), and true if the text is editable; false if
// it isn't, and the edit does nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::BeginEditIfEditable(void)
{
	BeginEdit();
	return mbEditable;
}


//////////////////////////////////////////////////////////////////////////
//
// An edit has changed the text: it is kept and the view told the text was
// edited.  Up and down start again from the caret.  An edit that changed
// nothing is dropped; only the marks may have moved.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::EditDone(void)
{
	if (!mbEdited)
	{
		mpcDocument->GetUndo()->DropEdit();
		mpcView->MarksChanged();
		return;
	}

	mbEdited = false;
	KeepEdit();
	mbCaretAtRowEnd = false;
	miUpDownX = -1;
	mpcView->TextEdited();
}


//////////////////////////////////////////////////////////////////////////
//
// The edit is kept in the document's history: its text with the caret
// and selection from before it and after it.  Typing goes on the state
// of the typing before it, as one edit (see CTextUndo).  An undo or redo
// isn't kept.  The view is told what was kept.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::KeepEdit(void)
{
	ETextUndoKeep	eKeep;
	size			uiIdBefore;

	uiIdBefore = mpcDocument->GetUndo()->GetCurrentId();
	eKeep = mpcDocument->EndEdit(muiCaret, muiAnchor);
	if (eKeep == TUK_Merged)
	{
		UndoChanged(TUC_Merged, uiIdBefore, mpcDocument->GetUndo()->GetCurrentId());
	}
	else if (eKeep == TUK_Pushed)
	{
		UndoChanged(TUC_Kept, uiIdBefore, mpcDocument->GetUndo()->GetCurrentId());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::Undo(void) { return LoadUndo(mpcDocument->GetUndo()->FindUndo()); }
bool CTextEditing::Redo(void) { return LoadUndo(mpcDocument->GetUndo()->FindRedo()); }


//////////////////////////////////////////////////////////////////////////
//
// Undoes or redoes to the state with id uiId (STextUndoChange's
// uiIdAfter), as an undo history across texts does.  False if it isn't
// in the history or is the current state.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::UndoTo(size uiId) { return LoadUndo(mpcDocument->GetUndo()->FindId(uiId)); }


//////////////////////////////////////////////////////////////////////////
//
// Where the edit the next undo (or with bRedo, redo) would undo was made,
// kept to the text as it is now.  False if there's nothing to undo.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::GetUndoCaret(bool bRedo, size* puiCaret)
{
	CTextUndo*	pcUndo;
	size		uiIndex;

	pcUndo = mpcDocument->GetUndo();
	uiIndex = bRedo ? pcUndo->FindRedo() : pcUndo->FindUndo();
	if (!mpcDocument->IsUndoable() || !pcUndo->CanLoad(uiIndex))
	{
		return false;
	}
	*puiCaret = pcUndo->GetLoadCaret(uiIndex);
	if (*puiCaret > mpcDocument->Length())
	{
		*puiCaret = mpcDocument->Length();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The history starts again with the text, caret and selection as they
// are.
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::ClearUndo(void)
{
	mpcDocument->ClearUndo(muiCaret, muiAnchor);
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the text, the caret and the selection as they are as a new state
// of the history, though nothing changed the text: for a change of
// something the view holds beside the text, which an undo then takes
// back by itself.  The view is told a state was kept, as for an edit.
// False if none was: the document keeps no history, or an undo or redo
// is loading.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::KeepState(void)
{
	size	uiIdBefore;

	//A history that hasn't been started is, so the state before is one the view can be told of.
	BeginEdit();
	uiIdBefore = mpcDocument->GetUndo()->GetCurrentId();
	if (mpcDocument->KeepState(muiCaret, muiAnchor) != TUK_Pushed)
	{
		return false;
	}
	UndoChanged(TUC_Kept, uiIdBefore, mpcDocument->GetUndo()->GetCurrentId());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Changes the text to state uiIndex of the history, the caret and
// selection as they were: undone, as before the first edit undone;
// redone, as after the last edit redone.  The load is over before the view
// is told, so an edit the view makes when it is told is kept as any other.
//
//////////////////////////////////////////////////////////////////////////
bool CTextEditing::LoadUndo(size uiIndex)
{
	size	uiIdBefore;
	size	uiIdAfter;
	size	uiCaret;
	size	uiAnchor;
	bool	bUndo;
	bool	bEdited;

	if (!mpcDocument->IsUndoable() || !mpcDocument->GetUndo()->CanLoad(uiIndex))
	{
		return false;
	}
	bUndo = mpcDocument->GetUndo()->IsUndo(uiIndex);
	uiIdBefore = mpcDocument->GetUndo()->GetCurrentId();
	mpcDocument->Load(uiIndex, &uiCaret, &uiAnchor);

	//A state with the same text changes nothing in the document, which would end a box.
	muiCaret = uiCaret;
	muiAnchor = uiAnchor;
	mbBox = false;
	mbCaretAtRowEnd = false;
	miUpDownX = -1;

	bEdited = mbEdited;
	mbEdited = false;
	if (bEdited)
	{
		mpcDocument->EndEdit(muiCaret, muiAnchor);
	}
	else
	{
		mpcDocument->GetUndo()->DropEdit();
	}
	uiIdAfter = mpcDocument->GetUndo()->GetCurrentId();
	mpcDocument->GetUndo()->Loaded(muiCaret);

	if (bEdited)
	{
		mpcView->TextEdited();
	}
	else
	{
		mpcView->MarksChanged();
	}
	UndoChanged(bUndo ? TUC_Undone : TUC_Redone, uiIdBefore, uiIdAfter);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextEditing::UndoChanged(ETextUndoChange eChange, size uiIdBefore, size uiIdAfter)
{
	STextUndoChange	sChange;

	sChange.eChange = eChange;
	sChange.uiIdBefore = uiIdBefore;
	sChange.uiIdAfter = uiIdAfter;
	mpcView->UndoChanged(&sChange);
}

