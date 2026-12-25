#include "BaseLib/ArrayChars.h"
#include "BaseLib/TextEditing.h"
#include "TestLib/Assert.h"
#include "TestLib/TextEditingTest.h"


#define TEST_TEXT_EDITING_NO_PAUSE		0x7FFFFFFF	//Typing never pauses long enough to start a new edit.


//A document, its editing and the editing's view, set up together.
struct STestTextEditing
{
	CTextDocument			cDocument;
	CTestTextEditingView	cView;
	CTextEditing			cEditing;

	void		Init(const char* szText)
	{
		cDocument.Init(szText);
		cDocument.GetUndo()->SetTypingPause(TEST_TEXT_EDITING_NO_PAUSE);
		cView.Init(&cDocument);
		cEditing.Init(&cDocument, &cView);
		cEditing.ClearUndo();
	}

	void		Kill(void)
	{
		cEditing.Kill();
		cView.Kill();
		cDocument.Kill();
	}

	const char*	Text(void) { return cDocument.Text(); }
	size		Caret(void) { return cEditing.GetCaretPosition(); }
};


//////////////////////////////////////////////////////////////////////////
//
// Typing inserts, or overwrites up to the end of a line; backspace and
// delete take out the characters around the caret.  The view is told of
// each edit and each move.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingTyping(void)
{
	STestTextEditing	s;

	s.Init("");
	s.cEditing.Printable('H', true);
	s.cEditing.Printable('i', true);
	AssertString("Hi", s.Text());
	AssertSize(2, s.Caret());
	AssertInt(2, s.cView.miTextEdited);

	s.cEditing.Left();
	s.cEditing.Printable('x', true);
	AssertString("Hxi", s.Text());
	AssertSize(2, s.Caret());

	s.cEditing.Printable('y', false);
	AssertString("Hxy", s.Text());

	//Overwriting at the end of a line inserts.
	s.cEditing.Enter();
	s.cEditing.Printable('z', true);
	s.cEditing.Left();
	s.cEditing.Left();
	s.cEditing.Printable('w', false);
	AssertString("Hxyw\nz", s.Text());

	s.cEditing.Backspace();
	AssertString("Hxy\nz", s.Text());
	AssertSize(3, s.Caret());
	s.cEditing.Delete();
	AssertString("Hxyz", s.Text());
	s.cEditing.DocumentHome();
	s.cEditing.Delete();
	s.cEditing.Backspace();
	AssertString("xyz", s.Text());
	AssertSize(0, s.Caret());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Left, right, words, smart home, end, the ends of the text.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingMoving(void)
{
	STestTextEditing	s;
	int					iMarks;
	size				uiPosition;
	bool				bRowEnd;

	s.Init("one two\n    three");

	s.cEditing.WordRight();
	AssertSize(3, s.Caret());
	s.cEditing.WordRight();
	AssertSize(4, s.Caret());
	s.cEditing.End();
	AssertSize(7, s.Caret());
	s.cEditing.WordLeft();
	AssertSize(4, s.Caret());

	//Home goes to the first character that isn't a space, then the start of the line, and back.
	s.cEditing.DocumentEnd();
	AssertSize(17, s.Caret());
	s.cEditing.Home();
	AssertSize(12, s.Caret());
	s.cEditing.Home();
	AssertSize(8, s.Caret());
	s.cEditing.Home();
	AssertSize(12, s.Caret());

	iMarks = s.cView.miMarksChanged;
	s.cEditing.Right();
	AssertInt(iMarks + 1, s.cView.miMarksChanged);
	AssertSize(13, s.Caret());

	s.cEditing.SetCaretPosition(100);
	AssertSize(17, s.Caret());
	AssertInt(0, s.cView.miTextEdited);

	//Where a pointer puts the caret: the row y is in or nearest, the column nearest x.
	AssertTrue(s.cEditing.FindPositionAt(2, 0, &uiPosition, &bRowEnd));
	AssertSize(2, uiPosition);
	AssertFalse(bRowEnd);
	s.cEditing.FindPositionAt(100, 1, &uiPosition, &bRowEnd);
	AssertSize(17, uiPosition);
	s.cEditing.FindPositionAt(5, -3, &uiPosition, &bRowEnd);
	AssertSize(5, uiPosition);
	s.cEditing.FindPositionAt(1, 9, &uiPosition, &bRowEnd);
	AssertSize(9, uiPosition);

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Up and down keep the x they started at; up from the first row goes to
// the start, down from the last to the end.  Pages are the view's.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingUpDown(void)
{
	STestTextEditing	s;

	s.Init("abcdef\nab\nabcdef\n1\n2\n3\n4");
	s.cEditing.SetCaretPosition(5);
	s.cEditing.Down();
	AssertSize(9, s.Caret());
	s.cEditing.Down();
	AssertSize(15, s.Caret());
	s.cEditing.Up();
	s.cEditing.Up();
	AssertSize(5, s.Caret());
	s.cEditing.Up();
	AssertSize(0, s.Caret());

	//A move that isn't up or down starts the x again.
	s.cEditing.SetCaretPosition(1);
	s.cEditing.Down();
	AssertSize(8, s.Caret());

	s.cEditing.PageDown();
	AssertSize(20, s.Caret());
	s.cEditing.PageDown();
	AssertSize(24, s.Caret());
	s.cEditing.Down();
	AssertSize(24, s.Caret());

	//A page up or down from the first or last row doesn't move.
	s.cEditing.PageDown();
	AssertSize(24, s.Caret());
	s.cEditing.SelectPageUp();
	AssertSize(18, s.Caret());
	AssertTrue(s.cEditing.IsSelected());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The selection is from where it started to the caret.  Copy, cut and
// paste; typing replaces the selection.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingSelection(void)
{
	STestTextEditing	s;
	size				uiStart;
	size				uiEnd;
	CChars				sz;

	sz.Init();
	s.Init("hello big world");

	AssertFalse(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(0, uiStart);
	AssertSize(0, uiEnd);

	s.cEditing.SetCaretPosition(9);
	s.cEditing.SelectWordLeft();
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(6, uiStart);
	AssertSize(9, uiEnd);
	s.cEditing.Copy(&sz);
	AssertString("big", sz.Text());

	s.cEditing.Printable('X', true);
	AssertString("hello X world", s.Text());
	AssertFalse(s.cEditing.IsSelected());

	s.cEditing.SetCaretPosition(9);
	s.cEditing.ExtendSelection();
	s.cEditing.GetSelection(&uiStart, &uiEnd);
	AssertSize(8, uiStart);
	AssertSize(13, uiEnd);
	sz.Clear();
	s.cEditing.Cut(&sz);
	AssertString("world", sz.Text());
	AssertString("hello X ", s.Text());

	s.cEditing.Paste((char*)"a\r\nb\rc");
	AssertString("hello X a\nb\nc", s.Text());
	AssertSize(13, s.Caret());

	s.cEditing.SelectAll();
	s.cEditing.GetSelection(&uiStart, &uiEnd);
	AssertSize(0, uiStart);
	AssertSize(13, uiEnd);
	s.cEditing.ClearSelection();
	AssertFalse(s.cEditing.IsSelected());

	//Selecting backwards keeps where it started.
	s.cEditing.SetCaretPosition(5);
	s.cEditing.SelectLeft();
	s.cEditing.SelectLeft();
	s.cEditing.GetSelection(&uiStart, &uiEnd);
	AssertSize(3, uiStart);
	AssertSize(5, uiEnd);
	AssertSize(3, s.Caret());

	s.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The character under the pointer, as a double click finds it, is the one
// x is over, not the gap nearest x: x on a character's right half is on
// it, not on the next.  Left of a row is its first character; past its
// end there is none.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingCharacterAt(void)
{
	STestTextEditing	s;
	size				uiPosition;

	s.Init("ab\n\ncd");
	s.cView.miColumnWidth = 10;

	AssertTrue(s.cEditing.FindCharacterAt(2, 0, &uiPosition));
	AssertSize(0, uiPosition);
	AssertTrue(s.cEditing.FindCharacterAt(8, 0, &uiPosition));
	AssertSize(0, uiPosition);
	AssertTrue(s.cEditing.FindCharacterAt(10, 0, &uiPosition));
	AssertSize(1, uiPosition);
	AssertTrue(s.cEditing.FindCharacterAt(17, 0, &uiPosition));
	AssertSize(1, uiPosition);
	AssertTrue(s.cEditing.FindCharacterAt(-5, 0, &uiPosition));
	AssertSize(0, uiPosition);

	AssertFalse(s.cEditing.FindCharacterAt(20, 0, &uiPosition));
	AssertSize(2, uiPosition);
	AssertFalse(s.cEditing.FindCharacterAt(55, 0, &uiPosition));
	AssertSize(2, uiPosition);
	AssertFalse(s.cEditing.FindCharacterAt(3, 1, &uiPosition));
	AssertSize(3, uiPosition);

	AssertTrue(s.cEditing.FindCharacterAt(16, 2, &uiPosition));
	AssertSize(5, uiPosition);
	AssertTrue(s.cEditing.FindCharacterAt(16, 9, &uiPosition));
	AssertSize(5, uiPosition);
	AssertFalse(s.cEditing.FindCharacterAt(26, 2, &uiPosition));
	AssertSize(6, uiPosition);

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Tab types a tab; over more than one line it indents the lines that
// have anything on them with one, and back tab takes a tab, or a tab's
// worth of spaces, off them.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingTabs(void)
{
	STestTextEditing	s;
	size				uiStart;
	size				uiEnd;

	s.Init("a\nb\nc");
	s.cEditing.SetCaretPosition(1);
	s.cEditing.Tab(true);
	AssertString("a\t\nb\nc", s.Text());
	AssertSize(2, s.Caret());

	//It replaces a selection in one line.
	s.cEditing.Select(0, 2);
	s.cEditing.Tab(true);
	AssertString("\t\nb\nc", s.Text());
	s.cEditing.ReplaceText("a\t\nb\n\nc");

	//Over lines: a tab at the start of each but the empty one, and the selection still starts where it did.
	s.cEditing.Select(0, 7);
	s.cEditing.Tab(true);
	AssertString("\ta\t\n\tb\n\n\tc", s.Text());
	s.cEditing.GetSelection(&uiStart, &uiEnd);
	AssertSize(0, uiStart);
	AssertSize(10, uiEnd);

	s.cEditing.BackTab();
	AssertString("a\t\nb\n\nc", s.Text());

	//Back tab without a selection, on the caret's line: a tab is taken off whole, and spaces up to a tab's worth.
	s.cEditing.SetCaretPosition(0);
	s.cEditing.BackTab();
	AssertString("a\t\nb\n\nc", s.Text());
	s.cEditing.ReplaceText("\tc\n      d");
	s.cEditing.SetCaretPosition(1);
	s.cEditing.BackTab();
	AssertString("c\n      d", s.Text());
	s.cEditing.SetTabWidth(4);
	s.cEditing.DocumentEnd();
	s.cEditing.BackTab();
	AssertString("c\n  d", s.Text());
	s.cEditing.BackTab();
	AssertString("c\nd", s.Text());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Enter starts the new line with the indent of the line it leaves, and
// so do Enter at Line Start and at Line End.  In code a line after a "{"
// has a tab more, Enter between a "{" and its "}" puts the "}" on a line
// of its own, and a "}" typed on a line of its own goes under the line
// of the "{" it closes.  Each is one undo.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingIndent(void)
{
	STestTextEditing	s;

	//The indent is the tabs and spaces the line starts with, as they are.
	s.Init("\tone\n  \ttwo");
	s.cEditing.SetCaretPosition(4);
	s.cEditing.Enter();
	AssertString("\tone\n\t\n  \ttwo", s.Text());
	AssertSize(6, s.Caret());
	s.cEditing.DocumentEnd();
	s.cEditing.Enter();
	AssertString("\tone\n\t\n  \ttwo\n  \t", s.Text());
	AssertTrue(s.cEditing.Undo());
	AssertString("\tone\n\t\n  \ttwo", s.Text());

	//In the middle of a line what is after the caret goes down with the indent before it; in the indent, only what
	//is before the caret is the new line's.
	s.cEditing.ReplaceText("\t\tab");
	s.cEditing.SetCaretPosition(3);
	s.cEditing.Enter();
	AssertString("\t\ta\n\t\tb", s.Text());
	AssertSize(6, s.Caret());
	s.cEditing.ReplaceText("\t\tab");
	s.cEditing.SetCaretPosition(1);
	s.cEditing.Enter();
	AssertString("\t\n\t\tab", s.Text());
	AssertSize(3, s.Caret());

	//It replaces a selection, indented as the line the selection starts on.
	s.cEditing.ReplaceText("\tab\ncd");
	s.cEditing.Select(2, 5);
	s.cEditing.Enter();
	AssertString("\ta\n\td", s.Text());

	//Enter at Line End and at Line Start: a line after or before the caret's, with its indent.
	s.cEditing.ReplaceText("\tone\ntwo");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.EndEnter();
	AssertString("\tone\n\t\ntwo", s.Text());
	AssertSize(6, s.Caret());
	s.cEditing.ReplaceText("\tone\ntwo");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.HomeEnter();
	AssertString("\t\n\tone\ntwo", s.Text());
	AssertSize(1, s.Caret());

	//A brace means nothing to a text that isn't code.
	s.cEditing.ReplaceText("\tif (b) {");
	s.cEditing.DocumentEnd();
	s.cEditing.Enter();
	AssertString("\tif (b) {\n\t", s.Text());
	AssertFalse(s.cEditing.IsBraceIndent());

	//In code: a tab more after a "{", spaces after it or not, by Enter and by Enter at Line End.
	s.cEditing.SetBraceIndent(true);
	AssertTrue(s.cEditing.IsBraceIndent());
	s.cEditing.ReplaceText("\tif (b)\n\t{ ");
	s.cEditing.DocumentEnd();
	s.cEditing.Enter();
	AssertString("\tif (b)\n\t{ \n\t\t", s.Text());
	s.cEditing.ReplaceText("\t{\nx");
	s.cEditing.SetCaretPosition(1);
	s.cEditing.EndEnter();
	AssertString("\t{\n\t\t\nx", s.Text());
	AssertSize(5, s.Caret());

	//Between a "{" and its "}": the "}" goes on its own line, under the "{"'s, and the caret is on the line between.
	s.cEditing.ReplaceText("\tvoid F() {}");
	s.cEditing.SetCaretPosition(11);
	s.cEditing.Enter();
	AssertString("\tvoid F() {\n\t\t\n\t}", s.Text());
	AssertSize(14, s.Caret());
	AssertTrue(s.cEditing.Undo());
	AssertString("\tvoid F() {}", s.Text());

	//A "}" typed on a line of its own goes under the line of the "{" it closes, however that is indented.
	s.cEditing.ReplaceText("\tif (b)\n\t{\n\t\tx();\n\t\t");
	s.cEditing.DocumentEnd();
	s.cEditing.Printable('}', true);
	AssertString("\tif (b)\n\t{\n\t\tx();\n\t}", s.Text());
	AssertSize(20, s.Caret());
	s.cEditing.ReplaceText("  {\n\t\t\t");
	s.cEditing.DocumentEnd();
	s.cEditing.Printable('}', true);
	AssertString("  {\n  }", s.Text());

	//One after something else on its line, or that closes nothing, stays where it is typed.
	s.cEditing.ReplaceText("\t{\n\t\tx();");
	s.cEditing.DocumentEnd();
	s.cEditing.Printable('}', true);
	AssertString("\t{\n\t\tx();}", s.Text());
	s.cEditing.ReplaceText("\t\t");
	s.cEditing.DocumentEnd();
	s.cEditing.Printable('}', true);
	AssertString("\t\t}", s.Text());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The caret's line, or the selected lines, change places with the line
// before or after them, and the caret and selection go with them; not
// past the text's ends.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingMoveLines(void)
{
	STestTextEditing	s;
	size				uiStart;
	size				uiEnd;

	s.Init("one\ntwo\nthree\nfour");
	s.cEditing.SetCaretPosition(5);
	s.cEditing.MoveLines(true);
	AssertString("one\nthree\ntwo\nfour", s.Text());
	AssertSize(11, s.Caret());
	s.cEditing.MoveLines(true);
	AssertString("one\nthree\nfour\ntwo", s.Text());
	AssertSize(16, s.Caret());

	//The last line goes no further down; one undo takes a move back.
	s.cEditing.MoveLines(true);
	AssertString("one\nthree\nfour\ntwo", s.Text());
	AssertTrue(s.cEditing.Undo());
	AssertString("one\nthree\ntwo\nfour", s.Text());

	s.cEditing.SetCaretPosition(4);
	s.cEditing.MoveLines(false);
	AssertString("three\none\ntwo\nfour", s.Text());
	AssertSize(0, s.Caret());
	s.cEditing.MoveLines(false);
	AssertString("three\none\ntwo\nfour", s.Text());

	//A selection's lines move together and stay selected; one that ends at a line's start doesn't take that line.
	s.cEditing.Select(7, 12);
	s.cEditing.MoveLines(true);
	AssertString("three\nfour\none\ntwo", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(12, uiStart);
	AssertSize(17, uiEnd);
	s.cEditing.Select(11, 15);
	s.cEditing.MoveLines(false);
	AssertString("three\none\nfour\ntwo", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(6, uiStart);
	AssertSize(10, uiEnd);

	//A text of one line has nowhere to move it.
	s.cEditing.ReplaceText("only");
	s.cEditing.MoveLines(true);
	s.cEditing.MoveLines(false);
	AssertString("only", s.Text());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With the text's comment marks: the caret's line or the selected lines
// are commented out, the mark at their least indent, or uncommented; and
// the selection is made a block comment or stops being one.  A text
// without marks has neither.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingComments(void)
{
	STestTextEditing	s;
	size				uiStart;
	size				uiEnd;

	s.Init("\tone\n\t\ttwo\n\n\tthree");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.CommentLines(true);
	s.cEditing.Select(0, 4);
	s.cEditing.ToggleBlockComment();
	AssertString("\tone\n\t\ttwo\n\n\tthree", s.Text());

	//A line with nothing selected: the mark at its indent, and the caret stays in what it was in.
	s.cEditing.SetComments("//", "/*", "*/");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.CommentLines(true);
	AssertString("\t//one\n\t\ttwo\n\n\tthree", s.Text());
	AssertSize(4, s.Caret());
	AssertTrue(s.cEditing.Undo());
	AssertString("\tone\n\t\ttwo\n\n\tthree", s.Text());

	//Selected lines: the marks in one column, the least indented line's; the empty line left; the selection still
	//over the lines.  A line commented again has a second mark.
	s.cEditing.Select(0, 18);
	s.cEditing.CommentLines(true);
	AssertString("\t//one\n\t//\ttwo\n\n\t//three", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(0, uiStart);
	AssertSize(24, uiEnd);
	s.cEditing.CommentLines(true);
	AssertString("\t////one\n\t////\ttwo\n\n\t////three", s.Text());
	s.cEditing.CommentLines(false);
	AssertString("\t//one\n\t//\ttwo\n\n\t//three", s.Text());

	//Uncommenting takes one mark off each line that starts with it, after its indent, and leaves the others.
	s.cEditing.ReplaceText("//one\n\t//two\nthree\n\t\t// four");
	s.cEditing.Select(0, 27);
	s.cEditing.CommentLines(false);
	AssertString("one\n\ttwo\nthree\n\t\t four", s.Text());
	AssertTrue(s.cEditing.Undo());
	AssertString("//one\n\t//two\nthree\n\t\t// four", s.Text());

	//A selection that starts at the start of a line with no indent still does, with the mark inside it.
	s.cEditing.ReplaceText("one\ntwo");
	s.cEditing.Select(0, 7);
	s.cEditing.CommentLines(true);
	AssertString("//one\n//two", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(0, uiStart);
	AssertSize(11, uiEnd);

	//A block comment round the selection, which stays selected; again takes it off.
	s.cEditing.ReplaceText("a = b + c;");
	s.cEditing.Select(4, 9);
	s.cEditing.ToggleBlockComment();
	AssertString("a = /*b + c*/;", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(4, uiStart);
	AssertSize(13, uiEnd);
	s.cEditing.ToggleBlockComment();
	AssertString("a = b + c;", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(4, uiStart);
	AssertSize(9, uiEnd);

	//With nothing selected the marks go in at the caret, which is between them.
	s.cEditing.SetCaretPosition(4);
	s.cEditing.ToggleBlockComment();
	AssertString("a = /**/b + c;", s.Text());
	AssertSize(6, s.Caret());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Duplicate, delete line, cut line and the enters that start lines.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingLines(void)
{
	STestTextEditing	s;
	CChars				sz;

	sz.Init();
	s.Init("one\ntwo\nthree");

	s.cEditing.SetCaretPosition(5);
	s.cEditing.Duplicate();
	AssertString("one\ntwo\ntwo\nthree", s.Text());
	AssertSize(9, s.Caret());

	s.cEditing.Select(0, 2);
	s.cEditing.Duplicate();
	AssertString("onone\ntwo\ntwo\nthree", s.Text());

	s.cEditing.SetCaretPosition(8);
	s.cEditing.DeleteLine();
	AssertString("onone\ntwo\nthree", s.Text());
	AssertSize(8, s.Caret());

	//The last line takes the line feed before it.
	s.cEditing.DocumentEnd();
	s.cEditing.DeleteLine();
	AssertString("onone\ntwo", s.Text());

	s.cEditing.SetCaretPosition(1);
	s.cEditing.CutLine(&sz);
	AssertString("onone\n", sz.Text());
	AssertString("two", s.Text());
	AssertSize(1, s.Caret());

	s.cEditing.EndEnter();
	AssertString("two\n", s.Text());
	AssertSize(4, s.Caret());
	s.cEditing.SetCaretPosition(2);
	s.cEditing.HomeEnter();
	AssertString("\ntwo\n", s.Text());
	AssertSize(0, s.Caret());

	s.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Edits are kept in the document's history and the view told what was
// kept, undone or redone.  Undo puts the caret and selection back.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingUndo(void)
{
	CArrayChars		aszTexts;
	STestTextEditing	s;
	STextRange			asRanges[2];
	size				uiId;

	s.Init("x y");

	s.cEditing.DocumentEnd();
	s.cEditing.Printable('a', true);
	s.cEditing.Printable('b', true);
	AssertString("x yab", s.Text());
	AssertSize(2, s.cView.maiUndoChanges.NumElements());
	AssertInt(TUC_Kept, s.cView.maiUndoChanges.GetValue(0));
	AssertInt(TUC_Merged, s.cView.maiUndoChanges.GetValue(1));
	uiId = s.cView.muiLastIdAfter;

	AssertTrue(s.cEditing.Undo());
	AssertString("x y", s.Text());
	AssertSize(3, s.Caret());
	AssertInt(TUC_Undone, s.cView.maiUndoChanges.GetValue(2));
	AssertTrue(s.cEditing.Redo());
	AssertString("x yab", s.Text());
	AssertSize(5, s.Caret());
	AssertInt(TUC_Redone, s.cView.maiUndoChanges.GetValue(3));

	//Replacing ranges is one edit.
	asRanges[0].uiStart = 0;
	asRanges[0].uiEnd = 1;
	asRanges[1].uiStart = 2;
	asRanges[1].uiEnd = 5;
	AssertTrue(s.cEditing.ReplaceRanges(asRanges, 2, "zz"));
	AssertString("zz zz", s.Text());
	asRanges[0].uiStart = 2;
	AssertFalse(s.cEditing.ReplaceRanges(asRanges, 2, "q"));
	asRanges[0].uiStart = 0;
	asRanges[0].uiEnd = 6;
	AssertFalse(s.cEditing.ReplaceRanges(asRanges, 1, "q"));

	AssertTrue(s.cEditing.UndoTo(uiId));
	AssertString("x yab", s.Text());

	//Each range its own text, as one edit too: a text for each, or nothing is replaced.
	asRanges[0].uiStart = 0;
	asRanges[0].uiEnd = 1;
	asRanges[1].uiStart = 2;
	asRanges[1].uiEnd = 5;
	aszTexts.Init();
	aszTexts.Add("first");
	AssertFalse(s.cEditing.ReplaceRanges(asRanges, 2, &aszTexts));
	AssertString("x yab", s.Text());
	aszTexts.Add("");
	AssertTrue(s.cEditing.ReplaceRanges(asRanges, 2, &aszTexts));
	AssertString("first ", s.Text());
	aszTexts.Kill();
	AssertTrue(s.cEditing.Undo());
	AssertString("x yab", s.Text());

	AssertTrue(s.cEditing.Undo());
	AssertFalse(s.cEditing.Undo());
	AssertString("x y", s.Text());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Moving or copying a range to another place is one edit: the text there
// is selected after, and one undo puts the text and the selection back.
// Into the range itself, or at its ends, nothing is moved.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingMoveText(void)
{
	STestTextEditing	s;
	size				uiStart;
	size				uiEnd;

	//one 0, two 4, three 8, end 13.
	s.Init("one two three");

	//Right, to the end.
	s.cEditing.Select(4, 7);
	AssertTrue(s.cEditing.MoveText(4, 7, 13, false));
	AssertString("one  threetwo", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(10, uiStart);
	AssertSize(13, uiEnd);
	AssertSize(13, s.Caret());
	AssertInt(1, s.cView.miTextEdited);
	AssertTrue(s.cEditing.Undo());
	AssertString("one two three", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(4, uiStart);
	AssertSize(7, uiEnd);
	AssertSize(7, s.Caret());
	AssertTrue(s.cEditing.Redo());
	AssertString("one  threetwo", s.Text());
	AssertTrue(s.cEditing.Undo());

	//Right, just past the range's end.
	AssertTrue(s.cEditing.MoveText(4, 7, 8, false));
	AssertString("one  twothree", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(5, uiStart);
	AssertSize(8, uiEnd);
	AssertTrue(s.cEditing.Undo());

	//Left, to the start.
	AssertTrue(s.cEditing.MoveText(8, 13, 0, false));
	AssertString("threeone two ", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(0, uiStart);
	AssertSize(5, uiEnd);
	AssertSize(5, s.Caret());
	AssertTrue(s.cEditing.Undo());
	AssertString("one two three", s.Text());

	//Copied, the range stays.
	AssertTrue(s.cEditing.MoveText(4, 7, 0, true));
	AssertString("twoone two three", s.Text());
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(0, uiStart);
	AssertSize(3, uiEnd);
	AssertTrue(s.cEditing.Undo());
	AssertString("one two three", s.Text());
	AssertTrue(s.cEditing.MoveText(4, 7, 13, true));
	AssertString("one two threetwo", s.Text());
	AssertTrue(s.cEditing.Undo());

	//Into itself, empty, or past the end: nothing.
	s.cView.miTextEdited = 0;
	s.cEditing.Select(4, 7);
	AssertFalse(s.cEditing.MoveText(4, 7, 4, false));
	AssertFalse(s.cEditing.MoveText(4, 7, 5, false));
	AssertFalse(s.cEditing.MoveText(4, 7, 7, true));
	AssertFalse(s.cEditing.MoveText(4, 4, 0, false));
	AssertFalse(s.cEditing.MoveText(4, 14, 0, false));
	AssertFalse(s.cEditing.MoveText(4, 7, 14, false));
	AssertString("one two three", s.Text());
	AssertInt(0, s.cView.miTextEdited);
	AssertTrue(s.cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(4, uiStart);
	AssertSize(7, uiEnd);

	//Not editable.
	s.cEditing.SetEditable(false);
	AssertFalse(s.cEditing.MoveText(4, 7, 0, false));
	AssertString("one two three", s.Text());

	s.Kill();
}


//The syntax a parse might add: a call's range.
class CTestSelectionRanges : public CTextSelectionRanges
{
public:
	void	AddSelectionRanges(size uiStart, size uiEnd, CArrayTextRange* pasDest) override
	{
		STextRange*	psRange;

		psRange = pasDest->Add();
		psRange->uiStart = 31;
		psRange->uiEnd = 38;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Extends the selection and asserts what it became.
//
//////////////////////////////////////////////////////////////////////////
void AssertTextEditingExtends(STestTextEditing* ps, size uiExpectedStart, size uiExpectedEnd)
{
	size	uiStart;
	size	uiEnd;

	ps->cEditing.ExtendSelection();
	AssertTrue(ps->cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(uiExpectedStart, uiStart);
	AssertSize(uiExpectedEnd, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Shrinks the selection and asserts what it became.
//
//////////////////////////////////////////////////////////////////////////
void AssertTextEditingShrinks(STestTextEditing* ps, size uiExpectedStart, size uiExpectedEnd)
{
	size	uiStart;
	size	uiEnd;

	ps->cEditing.ShrinkSelection();
	AssertTrue(ps->cEditing.GetSelection(&uiStart, &uiEnd));
	AssertSize(uiExpectedStart, uiStart);
	AssertSize(uiExpectedEnd, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Extend Selection grows to the smallest range around the selection that
// is bigger: the word, brackets' inside then the brackets, the line
// without its indent, the line, quotes, comments, whole lines, the whole
// text, and ranges added.  Shrink goes back through them, until the
// selection changes another way or the text is edited.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingExtendSelection(void)
{
	STestTextEditing		s;
	CTestSelectionRanges	cRanges;
	STextRange				sAtEnd;

	//f 4, ( 5, "b c" 13..18, ) 18, // note 20..27, LF 27, { 28, LF 29, tab 30, g 31, ( 32, x 33, [ 34, i 35, ] 36, ) 37,
	//; 38, LF 39, } 40, LF 41, /* one 42..48, LF 48, two */ 49..55, end 56..59.
	s.Init("int f(int a, \"b c\") // note\n{\n\tg(x[i]);\n}\n/* one\ntwo */ end");

	s.cEditing.SetCaretPosition(35);
	AssertTextEditingExtends(&s, 35, 36);
	AssertTextEditingExtends(&s, 34, 37);
	AssertTextEditingExtends(&s, 33, 37);
	AssertTextEditingExtends(&s, 32, 38);
	AssertTextEditingExtends(&s, 31, 39);
	AssertTextEditingExtends(&s, 30, 40);
	AssertTextEditingExtends(&s, 29, 40);
	AssertTextEditingExtends(&s, 28, 40);
	AssertTextEditingExtends(&s, 28, 41);
	AssertTextEditingExtends(&s, 28, 42);
	AssertTextEditingExtends(&s, 0, 59);
	AssertTextEditingExtends(&s, 0, 59);

	AssertTextEditingShrinks(&s, 28, 42);
	AssertTextEditingShrinks(&s, 28, 41);
	AssertTextEditingShrinks(&s, 28, 40);
	AssertTextEditingShrinks(&s, 29, 40);
	AssertTextEditingShrinks(&s, 30, 40);
	AssertTextEditingShrinks(&s, 31, 39);
	AssertTextEditingShrinks(&s, 32, 38);
	AssertTextEditingShrinks(&s, 33, 37);
	AssertTextEditingShrinks(&s, 34, 37);
	AssertTextEditingShrinks(&s, 35, 36);
	s.cEditing.ShrinkSelection();
	AssertFalse(s.cEditing.IsSelected());
	AssertSize(35, s.Caret());
	s.cEditing.ShrinkSelection();
	AssertFalse(s.cEditing.IsSelected());

	//Quotes, then the brackets, the line without its indent and the line with its line feed.
	s.cEditing.SetCaretPosition(14);
	AssertTextEditingExtends(&s, 14, 15);
	AssertTextEditingExtends(&s, 14, 17);
	AssertTextEditingExtends(&s, 13, 18);
	AssertTextEditingExtends(&s, 6, 18);
	AssertTextEditingExtends(&s, 5, 19);
	AssertTextEditingExtends(&s, 0, 27);
	AssertTextEditingExtends(&s, 0, 28);

	//A comment is its own range.
	s.cEditing.SetCaretPosition(24);
	AssertTextEditingExtends(&s, 23, 27);
	AssertTextEditingExtends(&s, 20, 27);
	AssertTextEditingExtends(&s, 0, 27);
	s.cEditing.SetCaretPosition(46);
	AssertTextEditingExtends(&s, 45, 48);
	AssertTextEditingExtends(&s, 42, 48);
	AssertTextEditingExtends(&s, 42, 49);
	AssertTextEditingExtends(&s, 42, 55);
	AssertTextEditingExtends(&s, 42, 59);

	//Ranges added are grown to too.
	s.cEditing.SetSelectionRanges(&cRanges);
	s.cEditing.Select(32, 38);
	AssertTextEditingExtends(&s, 31, 38);
	AssertTextEditingExtends(&s, 31, 39);
	s.cEditing.SetSelectionRanges(NULL);

	//Changed another way, or the text edited, the shrinks are forgotten.
	s.cEditing.SetCaretPosition(35);
	AssertTextEditingExtends(&s, 35, 36);
	AssertTextEditingExtends(&s, 34, 37);
	s.cEditing.SelectRight();
	AssertTextEditingShrinks(&s, 34, 38);
	s.cEditing.SetCaretPosition(35);
	AssertTextEditingExtends(&s, 35, 36);
	AssertTextEditingExtends(&s, 34, 37);
	s.cEditing.SelectRight();
	AssertTextEditingExtends(&s, 32, 38);
	AssertTextEditingShrinks(&s, 34, 38);
	AssertTextEditingShrinks(&s, 34, 38);
	s.cEditing.SetCaretPosition(35);
	AssertTextEditingExtends(&s, 35, 36);
	AssertTextEditingExtends(&s, 34, 37);
	sAtEnd.uiStart = 59;
	sAtEnd.uiEnd = 59;
	AssertTrue(s.cEditing.ReplaceRanges(&sAtEnd, 1, "!"));
	AssertTextEditingShrinks(&s, 34, 37);

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box selection: each row from the box's left x to its right, a short
// row's range empty at its end.  Typing, backspace, delete, tab, paste
// and cut act on every row as one edit, the box left with no width;
// copy joins the rows' ranges with line feeds.  Moving the caret another
// way, clearing the selection or undoing ends it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingBox(void)
{
	STestTextEditing	s;
	CChars				sz;
	size				auiBox[] = { 1, 4, 8, 9, 11, 14 };
	size				auiShort[] = { 4, 6, 9, 9, 14, 16 };
	size				auiCaret[] = { 1, 1, 8, 8 };
	size				auiNarrow[] = { 1, 2, 8, 9 };
	size				auiFromSelection[] = { 1, 3, 8, 9 };

	//abcdef 0..6, LF 6, ab 7..9, LF 9, abcdefgh 10..18.  The view's x is a row's column.
	sz.Init();
	s.Init("abcdef\nab\nabcdefgh");

	//Columns 1 to 4 of rows 0 to 2: the short row's is its b.
	s.cEditing.BoxSelect(0, 1, 2, 4);
	AssertTextEditingBox(&s.cEditing, 3, auiBox);
	AssertFalse(s.cEditing.IsSelected());
	AssertSize(14, s.Caret());
	AssertSize(0, s.cEditing.GetBox()->TopRow());
	AssertSize(2, s.cEditing.GetBox()->BottomRow());
	AssertInt((int32)1, s.cEditing.GetBox()->Left());
	AssertInt((int32)4, s.cEditing.GetBox()->Right());
	s.cEditing.Copy(&sz);
	AssertString("bcd\nb\nbcd", sz.Text());

	//Typed on every row, as one edit; the box is then a caret on every row after it.
	s.cEditing.Printable('X', true);
	AssertString("aXef\naX\naXefgh", s.Text());
	AssertInt((int32)2, s.cEditing.GetBox()->Left());
	AssertInt((int32)2, s.cEditing.GetBox()->Right());
	s.cEditing.Printable('Y', true);
	AssertString("aXYef\naXY\naXYefgh", s.Text());
	s.cEditing.Backspace();
	AssertString("aXef\naX\naXefgh", s.Text());
	AssertInt((int32)2, s.cEditing.GetBox()->Left());

	//Delete takes the character after each, but not the short row's line feed.
	s.cEditing.Delete();
	AssertString("aXf\naX\naXfgh", s.Text());
	AssertTrue(s.cEditing.IsBox());

	//Undo puts the text back as it was before the delete and ends the box.
	AssertTrue(s.cEditing.Undo());
	AssertString("aXef\naX\naXefgh", s.Text());
	AssertFalse(s.cEditing.IsBox());

	//Pasted: as many lines as rows, one on each; anything else on every row.
	s.cEditing.BoxSelect(0, 0, 2, 0);
	s.cEditing.Paste((char*)"1\n2\n3\n");
	AssertString("1aXef\n2aX\n3aXefgh", s.Text());
	s.cEditing.Paste((char*)"Z");
	AssertString("1ZaXef\n2ZaX\n3ZaXefgh", s.Text());
	s.cEditing.Paste((char*)"p\nq");
	AssertString("1Zp\nqaXef\n2Zp\nqaX\n3Zp\nqaXefgh", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertSize(23, s.Caret());

	//A box past a short row: its range is empty at its end, and what is typed goes there.
	s.cEditing.ReplaceText("abcdef\nab\nabcdefgh");
	s.cEditing.BoxSelect(0, 4, 2, 6);
	AssertTextEditingBox(&s.cEditing, 3, auiShort);
	s.cEditing.Printable('-', true);
	AssertString("abcd-\nab-\nabcd-gh", s.Text());

	//The caret's row short: the box goes after what was typed on a row that reaches it.
	s.cEditing.ReplaceText("abcdef\nab\nabcdefgh");
	s.cEditing.BoxSelect(2, 4, 1, 6);
	s.cEditing.Printable('-', true);
	AssertString("abcdef\nab-\nabcd-gh", s.Text());
	AssertInt((int32)5, s.cEditing.GetBox()->Left());
	AssertInt((int32)5, s.cEditing.GetBox()->Right());

	//Backspace with no width: a row that doesn't reach the box keeps its characters, and rows don't join.
	s.cEditing.ReplaceText("abcdef\nab\nabcdefgh");
	s.cEditing.BoxSelect(0, 5, 2, 5);
	s.cEditing.Backspace();
	AssertString("abcdf\nab\nabcdfgh", s.Text());
	s.cEditing.BoxSelect(1, 0, 2, 0);
	s.cEditing.Backspace();
	AssertString("abcdf\nab\nabcdfgh", s.Text());

	//Backspace on a box with width deletes the ranges; a reset ends the box.
	s.cEditing.ReplaceText("abcdef\nab\nabcdefgh");
	s.cEditing.BoxSelect(0, 1, 2, 3);
	s.cEditing.Backspace();
	AssertString("adef\na\nadefgh", s.Text());
	s.cEditing.Reset();
	AssertFalse(s.cEditing.IsBox());

	//Cut copies the rows and leaves a caret on each; tab types a tab on each.
	s.cEditing.ReplaceText("abcdef\nab\nabcdefgh");
	s.cEditing.BoxSelect(0, 1, 2, 3);
	sz.Clear();
	s.cEditing.Cut(&sz);
	AssertString("bc\nb\nbc", sz.Text());
	AssertString("adef\na\nadefgh", s.Text());
	s.cEditing.Tab(true);
	AssertString("a\tdef\na\t\na\tdefgh", s.Text());

	//Moved with the box keys from the caret: down, right, left, end and home on the caret's row.
	s.cEditing.ReplaceText("abcdef\nab\nabcdefgh");
	s.cEditing.SetCaretPosition(1);
	s.cEditing.BoxSelectDown();
	AssertTextEditingBox(&s.cEditing, 2, auiCaret);
	s.cEditing.BoxSelectRight();
	AssertTextEditingBox(&s.cEditing, 2, auiNarrow);
	s.cEditing.BoxSelectRight();
	AssertInt((int32)2, s.cEditing.GetBox()->Right());
	s.cEditing.BoxSelectLeft();
	s.cEditing.BoxSelectLeft();
	s.cEditing.BoxSelectLeft();
	AssertInt((int32)0, s.cEditing.GetBox()->Left());
	AssertInt((int32)1, s.cEditing.GetBox()->Right());
	s.cEditing.BoxSelectEnd();
	AssertInt((int32)2, s.cEditing.GetBox()->Right());
	s.cEditing.BoxSelectHome();
	s.cEditing.BoxSelectUp();
	s.cEditing.BoxSelectUp();
	AssertSize(0, s.cEditing.GetBox()->TopRow());
	AssertSize(0, s.cEditing.GetBox()->BottomRow());
	AssertInt((int32)0, s.cEditing.GetBox()->Left());
	AssertInt((int32)1, s.cEditing.GetBox()->Right());

	//From a selection, the box's anchor is the selection's.
	s.cEditing.Select(1, 3);
	s.cEditing.BoxSelectDown();
	AssertTextEditingBox(&s.cEditing, 2, auiFromSelection);

	//Another move, or clearing the selection, ends it with the caret where it was.
	s.cEditing.Left();
	AssertFalse(s.cEditing.IsBox());
	AssertSize(8, s.Caret());
	s.cEditing.BoxSelect(0, 1, 1, 2);
	s.cEditing.ClearSelection();
	AssertFalse(s.cEditing.IsBox());
	AssertSize(9, s.Caret());

	//Not editable: copied from, not changed.
	s.cEditing.SetEditable(false);
	s.cEditing.BoxSelect(0, 1, 1, 2);
	s.cEditing.Printable('Q', true);
	AssertString("abcdef\nab\nabcdefgh", s.Text());
	sz.Clear();
	s.cEditing.Copy(&sz);
	AssertString("b\nb", sz.Text());

	//The caret corner goes where a drag takes it: a row past the last is the last.
	s.cEditing.MoveBoxCaret(9, 3);
	AssertSize(0, s.cEditing.GetBox()->TopRow());
	AssertSize(2, s.cEditing.GetBox()->BottomRow());
	AssertSize(3, s.cEditing.GetBox()->NumRows());
	AssertInt((int32)1, s.cEditing.GetBox()->Left());
	AssertInt((int32)3, s.cEditing.GetBox()->Right());
	AssertTrue(s.cEditing.GetBox()->HasWidth());
	AssertSize(13, s.Caret());

	//Without a box, one starts at the caret.
	s.cEditing.SetCaretPosition(7);
	AssertFalse(s.cEditing.IsBox());
	s.cEditing.MoveBoxCaret(0, 0);
	AssertTrue(s.cEditing.IsBox());
	AssertSize(0, s.cEditing.GetBox()->TopRow());
	AssertSize(1, s.cEditing.GetBox()->BottomRow());
	AssertFalse(s.cEditing.GetBox()->HasWidth());
	AssertSize(0, s.Caret());

	sz.Kill();
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The commands that work on whole lines work on the lines of a box's
// rows; the other edits end the box and are made at its caret corner.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingBoxLines(void)
{
	STestTextEditing	s;
	CChars				sz;

	//Back tab outdents every row's line.
	s.Init("  ab\n  cd\nef");
	s.cEditing.BoxSelect(0, 3, 1, 4);
	s.cEditing.BackTab();
	AssertString("ab\ncd\nef", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertTrue(s.cEditing.Undo());
	AssertString("  ab\n  cd\nef", s.Text());

	//Not editable, nothing changes and the box stays.
	s.cEditing.SetEditable(false);
	s.cEditing.BoxSelect(0, 3, 1, 4);
	s.cEditing.BackTab();
	s.cEditing.DeleteLine();
	s.cEditing.Enter();
	AssertString("  ab\n  cd\nef", s.Text());
	AssertTrue(s.cEditing.IsBox());
	s.Kill();

	//Delete line takes them all.
	s.Init("ab\ncd\nef");
	s.cEditing.BoxSelect(0, 0, 1, 1);
	s.cEditing.DeleteLine();
	AssertString("ef", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertTrue(s.cEditing.Undo());

	//Duplicate copies them above themselves.
	s.cEditing.BoxSelect(1, 1, 0, 1);
	s.cEditing.Duplicate();
	AssertString("ab\ncd\nab\ncd\nef", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertTrue(s.cEditing.Undo());

	//Cut line cuts them with their line feeds.
	sz.Init();
	s.cEditing.BoxSelect(0, 1, 1, 1);
	s.cEditing.CutLine(&sz);
	AssertString("ab\ncd\n", sz.Text());
	AssertString("ef", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertTrue(s.cEditing.Undo());
	sz.Kill();

	//Enter and deleting a word end the box and are made at its caret corner.
	s.cEditing.BoxSelect(0, 1, 1, 1);
	s.cEditing.Enter();
	AssertString("ab\nc\nd\nef", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertFalse(s.cEditing.IsSelected());
	AssertSize(5, s.Caret());
	AssertTrue(s.cEditing.Undo());
	s.cEditing.BoxSelect(0, 1, 1, 1);
	s.cEditing.DeleteWordRemainingRight();
	AssertString("ab\nc\nef", s.Text());
	AssertFalse(s.cEditing.IsBox());
	AssertSize(4, s.Caret());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block, the rows a box selection copied, pasted at a caret goes in as
// a column: each line at the caret's column of the next line down, short
// lines filled out with spaces and lines added past the text's end.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingPasteBlock(void)
{
	STestTextEditing	s;

	//abcdef 0..6, ab 7..9, abcdefgh 10..18: at column 2 of the first line.
	s.Init("abcdef\nab\nabcdefgh");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.PasteBlock((char*)"X\nY\nZ");
	AssertString("abXcdef\nabY\nabZcdefgh", s.Text());
	AssertSize(15, s.Caret());
	AssertFalse(s.cEditing.IsSelected());

	//One edit.
	AssertTrue(s.cEditing.Undo());
	AssertString("abcdef\nab\nabcdefgh", s.Text());
	AssertSize(2, s.Caret());

	//A line that doesn't reach the column is filled out to it; a line feed ending the block isn't another row.
	s.cEditing.SetCaretPosition(4);
	s.cEditing.PasteBlock((char*)"12\n34\n");
	AssertString("abcd12ef\nab  34\nabcdefgh", s.Text());
	AssertSize(15, s.Caret());
	AssertTrue(s.cEditing.Undo());

	//Past the last line, lines are added.
	s.cEditing.SetCaretPosition(11);
	s.cEditing.PasteBlock((char*)"X\nY\nZ");
	AssertString("abcdef\nab\naXbcdefgh\n Y\n Z", s.Text());
	AssertTrue(s.cEditing.Undo());

	//Over a selection: it goes first, and the column is where it started.
	s.cEditing.Select(1, 3);
	s.cEditing.PasteBlock((char*)"-\n+");
	AssertString("a-def\na+b\nabcdefgh", s.Text());
	AssertTrue(s.cEditing.Undo());
	AssertString("abcdef\nab\nabcdefgh", s.Text());

	//In a box it is pasted as any text is: a line to each row.
	s.cEditing.BoxSelect(0, 1, 1, 1);
	s.cEditing.PasteBlock((char*)"X\nY");
	AssertString("aXbcdef\naYb\nabcdefgh", s.Text());
	AssertTrue(s.cEditing.IsBox());
	AssertTrue(s.cEditing.Undo());

	//Nothing, or a text that can't be edited: nothing.
	s.cEditing.SetCaretPosition(0);
	s.cEditing.PasteBlock((char*)"");
	s.cEditing.PasteBlock(NULL);
	s.cEditing.SetEditable(false);
	s.cEditing.PasteBlock((char*)"X\nY");
	AssertString("abcdef\nab\nabcdefgh", s.Text());
	s.Kill();

	//A single line text takes it as it takes any paste: on its one line.
	s.Init("ab");
	s.cEditing.SetSingleLine(true);
	s.cEditing.SetCaretPosition(1);
	s.cEditing.PasteBlock((char*)"X\nY");
	AssertString("aX Yb", s.Text());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text that isn't editable can be moved in, selected and copied from,
// and cut copies what it would cut, but nothing changes it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingNotEditable(void)
{
	STestTextEditing	s;
	CChars				sz;

	sz.Init();
	s.Init("read\nonly");
	s.cEditing.SetEditable(false);
	AssertFalse(s.cEditing.IsEditable());

	s.cEditing.Printable('x', true);
	s.cEditing.Enter();
	s.cEditing.Delete();
	s.cEditing.Paste((char*)"y");
	s.cEditing.DeleteLine();
	AssertString("read\nonly", s.Text());
	AssertInt(0, s.cView.miTextEdited);

	s.cEditing.SetCaretPosition(6);
	s.cEditing.Cut(&sz);
	AssertString("only", sz.Text());
	s.cEditing.SelectAll();
	sz.Clear();
	s.cEditing.Cut(&sz);
	AssertString("read\nonly", sz.Text());
	AssertString("read\nonly", s.Text());
	AssertFalse(s.cDocument.CanUndo());

	s.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The caret and selection follow edits made to the document by others.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingFollowsDocument(void)
{
	STestTextEditing	s;
	size				uiStart;
	size				uiEnd;

	s.Init("0123456789");
	s.cEditing.Select(4, 6);
	s.cDocument.Insert(0, "ab");
	s.cEditing.GetSelection(&uiStart, &uiEnd);
	AssertSize(6, uiStart);
	AssertSize(8, uiEnd);

	s.cDocument.Remove(7, 10);
	s.cEditing.GetSelection(&uiStart, &uiEnd);
	AssertSize(6, uiStart);
	AssertSize(7, uiEnd);
	AssertSize(7, s.Caret());

	s.cDocument.Remove(0, 9);
	AssertFalse(s.cEditing.IsSelected());
	AssertSize(0, s.Caret());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit that changes nothing isn't kept, counted or told as an edit.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingNothingChanged(void)
{
	STestTextEditing	s;

	s.Init("ab");
	s.cEditing.Backspace();
	s.cEditing.DocumentEnd();
	s.cEditing.Delete();
	s.cEditing.DeleteWordRemainingRight();
	s.cEditing.Paste((char*)"");
	AssertInt(0, s.cView.miTextEdited);
	AssertSize(0, s.cView.maiUndoChanges.NumElements());
	AssertSize(0, s.cDocument.GetChangeCount());
	AssertFalse(s.cDocument.CanUndo());

	//The edit after it keeps the caret from its own start.
	s.cEditing.Backspace();
	AssertString("a", s.Text());
	AssertInt(1, s.cView.miTextEdited);
	AssertTrue(s.cEditing.Undo());
	AssertString("ab", s.Text());
	AssertSize(2, s.Caret());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A single line text gets no line feeds: enters do nothing, line breaks
// pasted become spaces, and cut and duplicate need a selection.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingSingleLine(void)
{
	STestTextEditing	s;
	CChars				sz;

	sz.Init();
	s.Init("one");
	s.cEditing.SetSingleLine(true);
	AssertTrue(s.cEditing.IsSingleLine());

	s.cEditing.DocumentEnd();
	s.cEditing.Enter();
	s.cEditing.HomeEnter();
	s.cEditing.EndEnter();
	s.cEditing.Duplicate();
	s.cEditing.Cut(&sz);
	AssertString("one", s.Text());
	AssertString("", sz.Text());
	AssertInt(0, s.cView.miTextEdited);

	s.cEditing.Paste((char*)" a\r\nb\rc\nd");
	AssertString("one a b c d", s.Text());
	s.cEditing.ReplaceText("x\ny");
	AssertString("x y", s.Text());

	s.cEditing.SelectAll();
	s.cEditing.Duplicate();
	AssertString("x yx y", s.Text());

	s.Kill();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Replacing all of the text is one edit with the caret at the end; the
// same text again is no edit.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingReplaceText(void)
{
	STestTextEditing	s;

	s.Init("old\ntext");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.ReplaceText("new\r\ntext");
	AssertString("new\ntext", s.Text());
	AssertSize(8, s.Caret());
	AssertInt(1, s.cView.miTextEdited);

	s.cEditing.ReplaceText("new\ntext");
	AssertInt(1, s.cView.miTextEdited);
	AssertSize(8, s.Caret());

	AssertTrue(s.cEditing.Undo());
	AssertString("old\ntext", s.Text());
	AssertSize(2, s.Caret());
	AssertFalse(s.cEditing.Undo());

	s.cEditing.SetEditable(false);
	s.cEditing.ReplaceText("x");
	AssertString("old\ntext", s.Text());

	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A caret or a selection put inside a character goes to its start; a
// range or a move that would cut one is refused.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingInsideCharacter(void)
{
	STestTextEditing	s;
	STextRange			asRanges[2];

	s.Init("a\xC3\xA9" "b");
	s.cEditing.SetCaretPosition(2);
	AssertSize(1, s.Caret());
	s.cEditing.Backspace();
	AssertString("\xC3\xA9" "b", s.Text());
	AssertTrue(s.cEditing.Undo());

	s.cEditing.Select(2, 4);
	AssertTrue(s.cEditing.IsSelected());
	AssertSize(4, s.Caret());
	s.cEditing.Backspace();
	AssertString("a", s.Text());
	AssertTrue(s.cEditing.Undo());
	s.cEditing.Select(0, 2);
	s.cEditing.Backspace();
	AssertString("\xC3\xA9" "b", s.Text());
	AssertTrue(s.cEditing.Undo());
	AssertString("a\xC3\xA9" "b", s.Text());

	asRanges[0].uiStart = 0;
	asRanges[0].uiEnd = 1;
	asRanges[1].uiStart = 2;
	asRanges[1].uiEnd = 3;
	AssertFalse(s.cEditing.ReplaceRanges(asRanges, 2, "x"));
	asRanges[1].uiStart = 1;
	asRanges[1].uiEnd = 2;
	AssertFalse(s.cEditing.ReplaceRanges(asRanges, 2, "x"));
	AssertFalse(s.cEditing.MoveText(0, 2, 4, false));
	AssertFalse(s.cEditing.MoveText(2, 3, 0, false));
	AssertFalse(s.cEditing.MoveText(3, 4, 2, true));
	AssertString("a\xC3\xA9" "b", s.Text());
	asRanges[1].uiEnd = 3;
	AssertTrue(s.cEditing.ReplaceRanges(asRanges, 2, "x"));
	AssertString("xxb", s.Text());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A history nothing started starts with the text and the caret from before
// the first edit, so that edit is undone like any other.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingHistoryNotStarted(void)
{
	CTextDocument			cDocument;
	CTestTextEditingView	cView;
	CTextEditing			cEditing;

	cDocument.Init("one");
	cView.Init(&cDocument);
	cEditing.Init(&cDocument, &cView);
	AssertFalse(cEditing.Undo());
	cEditing.SetCaretPosition(1);
	cEditing.Printable('x', true);
	AssertString("oxne", cDocument.Text());
	AssertTrue(cDocument.CanUndo());
	AssertTrue(cEditing.Undo());
	AssertString("one", cDocument.Text());
	AssertSize(1, cEditing.GetCaretPosition());
	AssertFalse(cEditing.Undo());
	AssertTrue(cEditing.Redo());
	AssertString("oxne", cDocument.Text());

	cEditing.Kill();
	cView.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A view that keeps what it was last told of the history, the state
// before with the state after.
//
//////////////////////////////////////////////////////////////////////////
class CTestTextEditingUndoView : public CTestTextEditingView
{
public:
	STextUndoChange	msLast;

	void	UndoChanged(STextUndoChange* psChange) override
	{
		CTestTextEditingView::UndoChanged(psChange);
		msLast = *psChange;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A state kept for a change that isn't the text's (something the view
// holds beside the text): the view is told a state was kept, as for an
// edit, and an undo goes back over it alone, changing no text.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingKeepState(void)
{
	CTextDocument				cDocument;
	CTestTextEditingUndoView	cView;
	CTextEditing				cEditing;
	size						uiFirst;
	size						uiKept;
	size						uiTyped;
	size						uiLast;
	size						uiCaret;
	size						i;

	cDocument.Init("x y");
	cDocument.GetUndo()->SetTypingPause(TEST_TEXT_EDITING_NO_PAUSE);
	cView.Init(&cDocument);
	cEditing.Init(&cDocument, &cView);
	cEditing.ClearUndo();
	uiFirst = cDocument.GetUndo()->GetCurrentId();

	//The view is told a state was kept, with the ids before and after, and not that the text was edited.
	cEditing.SetCaretPosition(1);
	AssertTrue(cEditing.KeepState());
	uiKept = cDocument.GetUndo()->GetCurrentId();
	AssertTrue(uiKept != uiFirst);
	AssertSize(1, cView.maiUndoChanges.NumElements());
	AssertInt(TUC_Kept, cView.msLast.eChange);
	AssertSize(uiFirst, cView.msLast.uiIdBefore);
	AssertSize(uiKept, cView.msLast.uiIdAfter);
	AssertInt(0, cView.miTextEdited);
	AssertSize(0, cDocument.GetChangeCount());
	AssertString("x y", cDocument.Text());

	//The next undo is where the caret was when it was kept, and undoes it alone: no text changes, the view is
	//told, and the caret is put back.
	cEditing.DocumentEnd();
	AssertTrue(cEditing.GetUndoCaret(false, &uiCaret));
	AssertSize(1, uiCaret);
	AssertTrue(cEditing.Undo());
	AssertString("x y", cDocument.Text());
	AssertSize(1, cEditing.GetCaretPosition());
	AssertInt(TUC_Undone, cView.msLast.eChange);
	AssertSize(uiKept, cView.msLast.uiIdBefore);
	AssertSize(uiFirst, cView.msLast.uiIdAfter);
	AssertInt(0, cView.miTextEdited);
	AssertSize(0, cDocument.GetChangeCount());
	AssertFalse(cEditing.Undo());

	//Redone alone.
	cEditing.DocumentEnd();
	AssertTrue(cEditing.GetUndoCaret(true, &uiCaret));
	AssertSize(1, uiCaret);
	AssertTrue(cEditing.Redo());
	AssertString("x y", cDocument.Text());
	AssertSize(1, cEditing.GetCaretPosition());
	AssertInt(TUC_Redone, cView.msLast.eChange);
	AssertSize(uiFirst, cView.msLast.uiIdBefore);
	AssertSize(uiKept, cView.msLast.uiIdAfter);
	AssertFalse(cEditing.Redo());
	AssertSize(3, cView.maiUndoChanges.NumElements());

	//Typing before it and after it are two edits, though the second is typed where the first left the caret.
	cEditing.DocumentEnd();
	cEditing.Printable('a', true);
	cEditing.Printable('b', true);
	AssertInt(TUC_Merged, cView.msLast.eChange);
	uiTyped = cView.msLast.uiIdAfter;
	AssertTrue(cEditing.KeepState());
	AssertInt(TUC_Kept, cView.msLast.eChange);
	AssertSize(uiTyped, cView.msLast.uiIdBefore);
	cEditing.Printable('c', true);
	AssertInt(TUC_Kept, cView.msLast.eChange);
	cEditing.Printable('d', true);
	AssertInt(TUC_Merged, cView.msLast.eChange);
	uiLast = cView.msLast.uiIdAfter;
	AssertString("x yabcd", cDocument.Text());
	AssertSize(4, cDocument.GetChangeCount());

	//Undone one at a time: "cd", the state, "ab", and the first state kept.
	AssertTrue(cEditing.Undo());
	AssertString("x yab", cDocument.Text());
	AssertSize(5, cEditing.GetCaretPosition());
	AssertTrue(cEditing.Undo());
	AssertString("x yab", cDocument.Text());
	AssertSize(uiTyped, cView.msLast.uiIdAfter);
	AssertTrue(cEditing.Undo());
	AssertString("x y", cDocument.Text());
	AssertSize(uiKept, cView.msLast.uiIdAfter);
	AssertTrue(cEditing.Undo());
	AssertSize(uiFirst, cView.msLast.uiIdAfter);
	AssertFalse(cEditing.Undo());

	//To a state by its id, over the states kept between, there and back.
	AssertTrue(cEditing.UndoTo(uiLast));
	AssertString("x yabcd", cDocument.Text());
	AssertInt(TUC_Redone, cView.msLast.eChange);
	AssertSize(uiFirst, cView.msLast.uiIdBefore);
	AssertSize(uiLast, cView.msLast.uiIdAfter);
	AssertTrue(cEditing.UndoTo(uiKept));
	AssertString("x y", cDocument.Text());
	AssertInt(TUC_Undone, cView.msLast.eChange);
	AssertSize(uiKept, cView.msLast.uiIdAfter);
	AssertFalse(cEditing.UndoTo(uiKept));

	//Kept after an undo it drops what could be redone, as an edit does.
	AssertTrue(cEditing.KeepState());
	AssertSize(uiKept, cView.msLast.uiIdBefore);
	AssertFalse(cEditing.Redo());
	AssertFalse(cEditing.UndoTo(uiLast));

	//The history keeps no more states than it does of edits.
	for (i = 0; i < UNDO_STACK_MAXIMUM + 3; i++)
	{
		AssertTrue(cEditing.KeepState());
	}
	i = 0;
	while (cEditing.Undo())
	{
		i++;
	}
	AssertSize(UNDO_STACK_MAXIMUM - 1, i);
	AssertString("x y", cDocument.Text());

	cEditing.Kill();
	cView.Kill();
	cDocument.Kill();

	//A history that hasn't been started is, with the text as it is, so the state can be undone.
	cDocument.Init("q");
	cView.Init(&cDocument);
	cEditing.Init(&cDocument, &cView);
	AssertSize(0, cDocument.GetUndo()->GetCurrentId());
	AssertTrue(cEditing.KeepState());
	AssertInt(TUC_Kept, cView.msLast.eChange);
	AssertTrue(cView.msLast.uiIdBefore != 0);
	AssertSize(cDocument.GetUndo()->GetCurrentId(), cView.msLast.uiIdAfter);
	AssertTrue(cEditing.Undo());
	AssertSize(cView.msLast.uiIdAfter, cDocument.GetUndo()->GetCurrentId());
	AssertFalse(cEditing.Undo());

	//A document that keeps no history keeps no state, and the view is told nothing.
	cDocument.SetUndoable(false);
	cEditing.ClearUndo();
	AssertFalse(cEditing.KeepState());
	AssertSize(2, cView.maiUndoChanges.NumElements());
	AssertFalse(cDocument.GetUndo()->IsEditStarted());

	cEditing.Kill();
	cView.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A last line shorter than the line mark isn't one that has it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingUncommentShortLine(void)
{
	STestTextEditing	s;

	s.Init("REM a\nR");
	s.cEditing.SetComments("REM", NULL, NULL);
	s.cEditing.SelectAll();
	s.cEditing.CommentLines(false);
	AssertString(" a\nR", s.Text());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Lines selected with their line feed, moved to the end of a text that has none there, stay selected and the caret stays\nin the text.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingMoveLinesToEnd(void)
{
	STestTextEditing	s;

	s.Init("a\nb");
	s.cEditing.Select(0, 2);
	s.cEditing.MoveLines(true);
	AssertString("b\na", s.Text());
	AssertSize(3, s.Caret());
	AssertSize(2, s.cEditing.GetAnchorPosition());
	s.cEditing.Printable('x', true);
	AssertString("b\nx", s.Text());
	AssertTrue(s.cEditing.Undo());

	s.cEditing.ReplaceText("a\nb");
	s.cEditing.Select(2, 0);
	s.cEditing.MoveLines(true);
	AssertSize(2, s.Caret());
	AssertSize(3, s.cEditing.GetAnchorPosition());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An anchor left at the caret, by a selection made and taken back, doesn't become a selection when an edit moves the\ncaret.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingAnchorAtCaret(void)
{
	STestTextEditing	s;
	CChars				sz;

	s.Init("a = b");
	s.cEditing.SetComments("//", "/*", "*/");
	s.cEditing.SetCaretPosition(4);
	s.cEditing.SelectRight();
	s.cEditing.SelectLeft();
	s.cEditing.ToggleBlockComment();
	AssertString("a = /**/b", s.Text());
	AssertFalse(s.cEditing.IsSelected());
	s.cEditing.Printable('x', true);
	AssertString("a = /*x*/b", s.Text());

	sz.Init();
	s.cEditing.ReplaceText("one\nthree");
	s.cEditing.SetCaretPosition(2);
	s.cEditing.SelectRight();
	s.cEditing.SelectLeft();
	s.cEditing.CutLine(&sz);
	AssertString("one\n", sz.Text());
	AssertFalse(s.cEditing.IsSelected());
	AssertSize(2, s.Caret());
	sz.Kill();

	s.cEditing.ReplaceText("one");
	s.cEditing.SetCaretPosition(0);
	s.cEditing.SelectRight();
	s.cEditing.SelectLeft();
	s.cEditing.CommentLines(true);
	AssertString("//one", s.Text());
	AssertFalse(s.cEditing.IsSelected());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The spaces between a "{" and its "}" go when the "}" goes on its own line, in the one edit.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingEnterBraceSpaces(void)
{
	STestTextEditing	s;

	s.Init("\tif (a) { \t }");
	s.cEditing.SetBraceIndent(true);
	s.cEditing.SetCaretPosition(9);
	s.cEditing.Enter();
	AssertString("\tif (a) {\n\t\t\n\t}", s.Text());
	AssertSize(12, s.Caret());
	AssertTrue(s.cEditing.Undo());
	AssertString("\tif (a) { \t }", s.Text());

	//Not a "}": the spaces stay.
	s.cEditing.ReplaceText("{  a}");
	s.cEditing.SetCaretPosition(1);
	s.cEditing.Enter();
	AssertString("{\n\t  a}", s.Text());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A view of a one line text that wraps after every five characters.
//
//////////////////////////////////////////////////////////////////////////
class CTestTextEditingWrapView : public CTestTextEditingView
{
public:
	size	NumRows(void) override { return (size)((mpcDocument->Length() + 4) / 5); }
	size	GetRowStart(size uiRow) override { return (size)(uiRow * 5); }
	int32	GetPositionX(size uiPosition, bool bRowEnd) override { return (int32)uiPosition - (int32)FindRow(uiPosition, bRowEnd) * 5; }

	size	FindRow(size uiPosition, bool bRowEnd) override
	{
		if ((uiPosition > 0) && (uiPosition % 5 == 0) && (bRowEnd || (uiPosition == mpcDocument->Length())))
		{
			return (size)(uiPosition / 5 - 1);
		}
		return (size)(uiPosition / 5);
	}

	size	GetRowEnd(size uiRow, bool* pbRowEnd) override
	{
		*pbRowEnd = (uiRow + 1 < NumRows());
		return *pbRowEnd ? (size)((uiRow + 1) * 5) : mpcDocument->Length();
	}

	size	FindPositionInRow(size uiRow, int32 x, bool* pbRowEnd) override
	{
		size	uiPosition;
		size	uiEnd;

		uiEnd = GetRowEnd(uiRow, pbRowEnd);
		uiPosition = (size)(uiRow * 5 + x);
		if (uiPosition >= uiEnd)
		{
			return uiEnd;
		}
		*pbRowEnd = false;
		return uiPosition;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A box's corner goes right to a wrapped row's end and stays there, not to the next row's start.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingBoxWrapped(void)
{
	CTextDocument				cDocument;
	CTestTextEditingWrapView	cView;
	CTextEditing				cEditing;

	cDocument.Init("abcdefghijkl");
	cView.Init(&cDocument);
	cEditing.Init(&cDocument, &cView);
	cEditing.BoxSelect(0, 1, 1, 3);
	AssertInt((int32)3, cEditing.GetBox()->iCaretX);
	cEditing.BoxSelectRight();
	AssertInt((int32)4, cEditing.GetBox()->iCaretX);
	cEditing.BoxSelectRight();
	AssertInt((int32)5, cEditing.GetBox()->iCaretX);
	cEditing.BoxSelectRight();
	AssertInt((int32)5, cEditing.GetBox()->iCaretX);
	cEditing.BoxSelectLeft();
	AssertInt((int32)4, cEditing.GetBox()->iCaretX);
	cEditing.BoxSelectEnd();
	AssertInt((int32)5, cEditing.GetBox()->iCaretX);
	cEditing.Kill();
	cView.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An undo to a state with the same text ends a box too, and leaves the caret where the state had it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingUndoEndsBox(void)
{
	STestTextEditing	s;

	s.Init("ab\ncd");
	AssertTrue(s.cEditing.KeepState());
	s.cEditing.BoxSelect(0, 0, 1, 1);
	AssertTrue(s.cEditing.IsBox());
	AssertTrue(s.cEditing.Undo());
	AssertFalse(s.cEditing.IsBox());
	AssertSize(0, s.Caret());
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A view that changes the text when it is told the text is "one".
//
//////////////////////////////////////////////////////////////////////////
class CTestTextEditingEditingView : public CTestTextEditingView
{
public:
	CTextEditing*	mpcEditing;

	void	TextEdited(void) override
	{
		CTestTextEditingView::TextEdited();
		if (StringCompare(mpcDocument->Text(), "one") == 0)
		{
			mpcEditing->ReplaceText("ONE");
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// An edit the view makes when it is told of an undo is kept, after the state undone to.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingEditWhenTold(void)
{
	CTextDocument				cDocument;
	CTestTextEditingEditingView	cView;
	CTextEditing				cEditing;

	cDocument.Init("one");
	cView.Init(&cDocument);
	cView.mpcEditing = &cEditing;
	cEditing.Init(&cDocument, &cView);
	cEditing.ClearUndo();
	cEditing.ReplaceText("two");
	AssertTrue(cEditing.Undo());
	AssertString("ONE", cDocument.Text());
	AssertFalse(cEditing.Redo());
	cEditing.ReplaceText("three");
	AssertTrue(cEditing.Undo());
	AssertString("ONE", cDocument.Text());
	cEditing.Kill();
	cView.Kill();
	cDocument.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A replaced text is told to the view as an edit, with no caret shown before it; the same text only moves the caret.
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditingReplaceTextView(void)
{
	STestTextEditing	s;

	s.Init("one");
	s.cEditing.SetCaretPosition(0);
	s.cView.miTextEdited = 0;
	s.cView.miCaretShown = 0;
	s.cEditing.ReplaceText("longer than that");
	AssertString("longer than that", s.Text());
	AssertSize(16, s.Caret());
	AssertInt(1, s.cView.miTextEdited);
	AssertInt(0, s.cView.miCaretShown);

	s.cEditing.SetCaretPosition(3);
	s.cView.miCaretShown = 0;
	s.cEditing.ReplaceText("longer than that");
	AssertSize(16, s.Caret());
	AssertInt(1, s.cView.miTextEdited);
	AssertInt(1, s.cView.miCaretShown);
	s.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextEditing(void)
{
	BeginTests();

	TestTextEditingTyping();
	TestTextEditingMoving();
	TestTextEditingUpDown();
	TestTextEditingSelection();
	TestTextEditingCharacterAt();
	TestTextEditingTabs();
	TestTextEditingIndent();
	TestTextEditingMoveLines();
	TestTextEditingComments();
	TestTextEditingLines();
	TestTextEditingUndo();
	TestTextEditingKeepState();
	TestTextEditingMoveText();
	TestTextEditingExtendSelection();
	TestTextEditingBox();
	TestTextEditingBoxLines();
	TestTextEditingPasteBlock();
	TestTextEditingNotEditable();
	TestTextEditingFollowsDocument();
	TestTextEditingNothingChanged();
	TestTextEditingSingleLine();
	TestTextEditingReplaceText();
	TestTextEditingInsideCharacter();
	TestTextEditingHistoryNotStarted();
	TestTextEditingUncommentShortLine();
	TestTextEditingMoveLinesToEnd();
	TestTextEditingAnchorAtCaret();
	TestTextEditingEnterBraceSpaces();
	TestTextEditingBoxWrapped();
	TestTextEditingUndoEndsBox();
	TestTextEditingEditWhenTold();
	TestTextEditingReplaceTextView();

	TestStatistics();
}

