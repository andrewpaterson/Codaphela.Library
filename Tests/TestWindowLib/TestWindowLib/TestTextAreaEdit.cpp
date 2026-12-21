#include "BaseLib/GlobalMemory.h"
#include "StandardLib/Objects.h"
#include "SupportLib/GlyphListFontDraw.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/JewelTheme.h"
#include "InputLib/Input.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/TextField.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestWindow.h"
#include "ComponentInputTestDevices.h"
#include "TestLabel.h"
#include "TestTextArea.h"


int32 TextAreaWidth(Ptr<CFont> pFont, const char* szText);
void LayoutTextAreaText(Ptr<CTextLayout> pLayout, Ptr<CGlyphListFontDraw> pDraw, Ptr<CFont> pFont, const char* szText);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertTextAreaSelection(size uiExpectedStart, size uiExpectedEnd, Ptr<CTextArea> pTextArea)
{
	size	uiStart;
	size	uiEnd;

	AssertTrue(pTextArea->GetSelection(&uiStart, &uiEnd));
	AssertSize(uiExpectedStart, uiStart);
	AssertSize(uiExpectedEnd, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertTextAreaNoSelection(Ptr<CTextArea> pTextArea)
{
	size	uiStart;
	size	uiEnd;

	AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));
}


//////////////////////////////////////////////////////////////////////////
//
// A layout has a stop for each character, line feeds too, and one after
// the last, and knows its lines' stops.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditLayoutStops(void)
{
	{
		Ptr<CFont>					pFont;
		Ptr<CTextLayout>			pLayout;
		Ptr<CGlyphListFontDraw>		pDraw;
		STextLayoutStop*			psStop;
		STextLayoutLine*			psLine;

		pFont = ReadLabelFont();
		pLayout = OTMalloc<CTextLayout>();
		pDraw = OTMalloc<CGlyphListFontDraw>();

		LayoutTextAreaText(pLayout, pDraw, pFont, "ab\ncd");
		AssertSize(6, pLayout->NumStops());
		AssertSize(2, pLayout->NumLines());
		psStop = pLayout->GetStop(1);
		AssertInt(TextAreaWidth(pFont, "a"), psStop->x);
		AssertInt(TextAreaWidth(pFont, "b"), psStop->iWidth);
		psStop = pLayout->GetStop(2);
		AssertInt(TextAreaWidth(pFont, "ab"), psStop->x);
		AssertInt(0, psStop->iWidth);
		AssertSize(0, psStop->uiLine);
		psStop = pLayout->GetStop(3);
		AssertInt(0, psStop->x);
		AssertSize(1, psStop->uiLine);
		psStop = pLayout->GetStop(5);
		AssertInt(TextAreaWidth(pFont, "cd"), psStop->x);
		AssertSize(1, psStop->uiLine);
		psLine = pLayout->GetLine(0);
		AssertInt(0, psLine->iTop);
		AssertInt(24, psLine->iHeight);
		AssertSize(0, psLine->uiFirstStop);
		AssertSize(3, psLine->uiNumStops);
		psLine = pLayout->GetLine(1);
		AssertInt(24, psLine->iTop);
		AssertSize(3, psLine->uiFirstStop);
		AssertSize(3, psLine->uiNumStops);

		//The space before a wrapped word stays on the line above.
		pLayout->SetWidth(TextAreaWidth(pFont, "aaa bbb"));
		LayoutTextAreaText(pLayout, pDraw, pFont, "aaa bbb ccc");
		AssertSize(12, pLayout->NumStops());
		AssertSize(2, pLayout->NumLines());
		psStop = pLayout->GetStop(7);
		AssertInt(TextAreaWidth(pFont, "aaa bbb"), psStop->x);
		AssertSize(0, psStop->uiLine);
		psStop = pLayout->GetStop(8);
		AssertInt(0, psStop->x);
		AssertSize(1, psStop->uiLine);
		AssertSize(8, pLayout->GetLine(0)->uiNumStops);
		AssertSize(4, pLayout->GetLine(1)->uiNumStops);

		//An empty text still has a line and a stop.
		LayoutTextAreaText(pLayout, pDraw, pFont, "");
		AssertSize(1, pLayout->NumStops());
		AssertSize(1, pLayout->NumLines());

		pDraw = NULL;
		pLayout = NULL;
		pFont = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The caret moves by characters, words, lines and rows.  Up and down keep
// the caret's x.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditNavigation(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CFont>					pFont;
		Ptr<CTextArea>				pTextArea;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pFont = ReadLabelFont();
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pFont, "  abc def\nxy");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		AssertSize(0, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		AssertSize(1, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->End();
		AssertSize(9, pTextArea->GetCaretPosition());

		//Home goes to the first character that isn't a space, then the start of the line, and back.
		pTextArea->GetEditing()->Home();
		AssertSize(2, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Home();
		AssertSize(0, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Home();
		AssertSize(2, pTextArea->GetCaretPosition());

		pTextArea->GetEditing()->WordRight();
		AssertSize(5, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->WordRight();
		AssertSize(6, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->WordLeft();
		AssertSize(5, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->WordLeft();
		AssertSize(2, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->DocumentEnd();
		AssertSize(12, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->DocumentHome();
		AssertSize(0, pTextArea->GetCaretPosition());

		//Down onto a shorter line goes to its end; up goes back to the same x.
		pTextArea->SetCaretPosition(5);
		pTextArea->GetEditing()->Down();
		AssertSize(12, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Up();
		AssertSize(5, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Up();
		AssertSize(0, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Down();
		pTextArea->GetEditing()->Down();
		AssertSize(12, pTextArea->GetCaretPosition());

		//Characters of UTF8 are stepped over whole.
		pTextArea->SetText("a\xC3\xA9\xE2\x82\xAC" "b");
		pTextArea->GetEditing()->Right();
		AssertSize(1, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		AssertSize(3, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		AssertSize(6, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		AssertSize(7, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		AssertSize(7, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Left();
		pTextArea->GetEditing()->Left();
		AssertSize(3, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Left();
		AssertSize(1, pTextArea->GetCaretPosition());
		pTextArea->SetCaretPosition(6);
		pTextArea->GetEditing()->Backspace();
		AssertString("a\xC3\xA9" "b", pTextArea->GetText());
		AssertSize(3, pTextArea->GetCaretPosition());

		//A carriage return and line feed are one character, and the end of the line is before them.
		pTextArea->SetText("ab\r\ncd");
		pTextArea->GetEditing()->End();
		AssertSize(2, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		AssertSize(4, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Left();
		AssertSize(2, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Down();
		AssertSize(6, pTextArea->GetCaretPosition());

		//The pointer finds the nearest gap.
		pTextArea->SetText("ab\ncd");
		pTestWindow->Layout();
		AssertSize(0, pTextArea->FindPositionAt(-5, -5));
		AssertSize(2, pTextArea->FindPositionAt(1000, 5));
		AssertSize(3, pTextArea->FindPositionAt(0, 30));
		AssertSize(5, pTextArea->FindPositionAt(1000, 1000));
		AssertSize(1, pTextArea->FindPositionAt(TextAreaWidth(pFont, "a") + 1, 5));

		pTextArea = NULL;
		pFont = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Home, end, up and down work on the rows a wrapped line is in.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditWrapped(void)
{
	STestWindow		cWindow;
	Ptr<CFont>				pFont;
	int32					iWidth;

	pFont = ReadLabelFont();
	iWidth = TextAreaWidth(pFont, "aaa bbb");

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CInt32Rect					cCaret;

		cWindow.Init("Text Area Window", iWidth, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pFont, "aaa bbb ccc");
		pTextArea->SetWordWrap(true);
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		AssertInt(48, pTextArea->GetTextSize().y);

		//End goes to the end of the row, after its space; the caret is drawn on the row, not the next.
		pTextArea->GetEditing()->End();
		AssertSize(8, pTextArea->GetCaretPosition());
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(0, cCaret.GetTop());
		AssertInt(iWidth - 1, cCaret.GetLeft());

		//Again goes to the end of the line.
		pTextArea->GetEditing()->End();
		AssertSize(11, pTextArea->GetCaretPosition());
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(24, cCaret.GetTop());
		AssertInt(TextAreaWidth(pFont, "ccc"), cCaret.GetLeft());

		//Home goes to the start of the row, then the start of the line.
		pTextArea->GetEditing()->Home();
		AssertSize(8, pTextArea->GetCaretPosition());
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(24, cCaret.GetTop());
		AssertInt(0, cCaret.GetLeft());
		pTextArea->GetEditing()->Home();
		AssertSize(0, pTextArea->GetCaretPosition());

		//Up and down go between the rows.
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->Down();
		AssertSize(pTextArea->FindPositionAt(TextAreaWidth(pFont, "a"), 30), pTextArea->GetCaretPosition());
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(24, cCaret.GetTop());
		pTextArea->GetEditing()->Up();
		AssertSize(1, pTextArea->GetCaretPosition());

		//Past the end of a wrapped row is its end.
		AssertSize(8, pTextArea->FindPositionAt(1000, 5));
		AssertSize(8, pTextArea->FindPositionAt(0, 30));

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	pFont = NULL;
	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Typing, deleting, tabs, lines and the clipboard functions.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditModification(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CChars						sz;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abc");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		//Typing inserts, or overwrites.
		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->Printable('d', true);
		AssertString("abcd", pTextArea->GetText());
		AssertSize(4, pTextArea->GetTextLength());
		pTextArea->GetEditing()->Left();
		pTextArea->GetEditing()->Printable('X', false);
		AssertString("abcX", pTextArea->GetText());
		AssertSize(4, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Printable('Y', false);
		AssertString("abcXY", pTextArea->GetText());

		//Tab types a tab.
		pTextArea->GetEditing()->Enter();
		AssertString("abcXY\n", pTextArea->GetText());
		pTextArea->GetEditing()->Tab(true);
		pTextArea->GetEditing()->Printable('y', true);
		pTextArea->GetEditing()->Tab(true);
		AssertString("abcXY\n\ty\t", pTextArea->GetText());
		AssertSize(9, pTextArea->GetTextLength());
		AssertSize(9, pTextArea->GetCaretPosition());

		//Tab indents the lines of a selection over more than one, and back tab removes it.
		pTextArea->SetText("one\ntwo\nthree");
		pTextArea->Select(0, 6);
		pTextArea->GetEditing()->Tab(true);
		AssertString("\tone\n\ttwo\nthree", pTextArea->GetText());
		AssertTextAreaSelection(0, 8, pTextArea);
		pTextArea->GetEditing()->BackTab();
		AssertString("one\ntwo\nthree", pTextArea->GetText());
		AssertTextAreaSelection(0, 6, pTextArea);
		pTextArea->Select(4, 8);
		pTextArea->GetEditing()->Tab(true);
		AssertString("one\n\ttwo\nthree", pTextArea->GetText());
		pTextArea->SetCaretPosition(5);
		pTextArea->GetEditing()->BackTab();
		AssertString("one\ntwo\nthree", pTextArea->GetText());

		//A selection is replaced.
		pTextArea->Select(4, 7);
		pTextArea->GetEditing()->Printable('2', true);
		AssertString("one\n2\nthree", pTextArea->GetText());
		AssertTextAreaNoSelection(pTextArea);

		//Pasted carriage returns become line feeds.
		pTextArea->SetText("xy");
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->Paste((char*)"a\r\nb\rc");
		AssertString("xa\nb\ncy", pTextArea->GetText());
		AssertSize(6, pTextArea->GetCaretPosition());

		//Copy and cut the selection.
		pTextArea->SetText("hello world");
		pTextArea->Select(0, 5);
		sz.Init();
		pTextArea->GetEditing()->Copy(&sz);
		AssertString("hello", sz.Text());
		sz.Kill();
		sz.Init();
		pTextArea->GetEditing()->Cut(&sz);
		AssertString("hello", sz.Text());
		AssertString(" world", pTextArea->GetText());
		AssertSize(0, pTextArea->GetCaretPosition());
		sz.Kill();

		//Without a selection copy does nothing and cut cuts the line.
		pTextArea->SetText("l1\nl2\nl3");
		pTextArea->SetCaretPosition(4);
		sz.Init();
		pTextArea->GetEditing()->Copy(&sz);
		AssertString("", sz.Text());
		pTextArea->GetEditing()->Cut(&sz);
		AssertString("l2\n", sz.Text());
		AssertString("l1\nl3", pTextArea->GetText());
		AssertSize(4, pTextArea->GetCaretPosition());
		sz.Kill();

		//Duplicate a line or the selection.
		pTextArea->SetText("ab\ncd");
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->Duplicate();
		AssertString("ab\nab\ncd", pTextArea->GetText());
		AssertSize(4, pTextArea->GetCaretPosition());
		pTextArea->Select(6, 8);
		pTextArea->GetEditing()->Duplicate();
		AssertString("ab\nab\ncdcd", pTextArea->GetText());
		AssertTextAreaSelection(8, 10, pTextArea);

		//Delete lines.
		pTextArea->SetText("l1\nl2\nl3");
		pTextArea->SetCaretPosition(4);
		pTextArea->GetEditing()->DeleteLine();
		AssertString("l1\nl3", pTextArea->GetText());
		AssertSize(4, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->DeleteLine();
		AssertString("l1", pTextArea->GetText());
		AssertSize(2, pTextArea->GetCaretPosition());
		pTextArea->SetText("l1\nl2\nl3");
		pTextArea->Select(1, 6);
		pTextArea->GetEditing()->DeleteLine();
		AssertString("l3", pTextArea->GetText());

		//Delete the rest of a word.
		pTextArea->SetText("foo bar");
		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->DeleteWordRemainingLeft();
		AssertString("foo ", pTextArea->GetText());
		AssertSize(4, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->DocumentHome();
		pTextArea->GetEditing()->DeleteWordRemainingRight();
		AssertString(" ", pTextArea->GetText());
		AssertSize(0, pTextArea->GetCaretPosition());

		//New lines before and after the caret's line.
		pTextArea->SetText("ab");
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->HomeEnter();
		AssertString("\nab", pTextArea->GetText());
		AssertSize(0, pTextArea->GetCaretPosition());
		pTextArea->SetText("ab\ncd");
		pTextArea->GetEditing()->EndEnter();
		AssertString("ab\n\ncd", pTextArea->GetText());
		AssertSize(3, pTextArea->GetCaretPosition());

		//Delete and backspace remove the selection, or a character.
		pTextArea->SetText("abcd");
		pTextArea->Select(1, 3);
		pTextArea->GetEditing()->Delete();
		AssertString("ad", pTextArea->GetText());
		pTextArea->GetEditing()->Delete();
		AssertString("a", pTextArea->GetText());
		pTextArea->GetEditing()->Backspace();
		AssertString("", pTextArea->GetText());
		pTextArea->GetEditing()->Backspace();
		pTextArea->GetEditing()->Delete();
		AssertString("", pTextArea->GetText());

		//Select words and everything.
		pTextArea->SetText("foo bar_baz qux");
		pTextArea->SetCaretPosition(6);
		pTextArea->ExtendSelection();
		AssertTextAreaSelection(4, 11, pTextArea);
		pTextArea->SelectAll();
		AssertTextAreaSelection(0, 15, pTextArea);
		pTextArea->SetCaretPosition(4);
		pTextArea->GetEditing()->SelectRight();
		pTextArea->GetEditing()->SelectRight();
		AssertTextAreaSelection(4, 6, pTextArea);
		pTextArea->GetEditing()->SelectWordLeft();
		AssertTextAreaNoSelection(pTextArea);
		pTextArea->GetEditing()->SelectWordLeft();
		AssertTextAreaSelection(3, 4, pTextArea);
		pTextArea->GetEditing()->SelectDocumentEnd();
		AssertTextAreaSelection(4, 15, pTextArea);
		pTextArea->GetEditing()->Right();
		AssertTextAreaNoSelection(pTextArea);

		//A text area that isn't editable can still be selected and copied.
		pTextArea->SetEditable(false);
		pTextArea->SelectAll();
		pTextArea->GetEditing()->Printable('z', true);
		pTextArea->GetEditing()->Delete();
		pTextArea->GetEditing()->Paste((char*)"x");
		AssertString("foo bar_baz qux", pTextArea->GetText());
		sz.Init();
		pTextArea->GetEditing()->Cut(&sz);
		AssertString("foo bar_baz qux", sz.Text());
		AssertString("foo bar_baz qux", pTextArea->GetText());
		sz.Kill();
		AssertFalse(pTextArea->WantsEnter());

		//Cut and cut line copy what they would cut: the selection, or without one the caret's line.
		pTextArea->SetText("one\ntwo\n");
		pTextArea->SetCaretPosition(5);
		sz.Init();
		pTextArea->GetEditing()->Cut(&sz);
		AssertString("two\n", sz.Text());
		sz.Clear();
		pTextArea->GetEditing()->CutLine(&sz);
		AssertString("two\n", sz.Text());
		sz.Clear();
		pTextArea->Select(0, 2);
		pTextArea->GetEditing()->CutLine(&sz);
		AssertString("on", sz.Text());
		AssertString("one\ntwo\n", pTextArea->GetText());
		sz.Kill();

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Spans grow with text typed inside or at their end, move with text
// before them and go when their text does.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditSpans(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		ARGB32						sRed;
		ARGB32						sPlain;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abc");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		sRed = Set32BitColour((uint8)255, 0, 0);
		sPlain = pTextArea->GetColour();
		AssertTrue(pTextArea->AddSpan(1, 1, sRed));

		//Typed after the b it is red too.
		pTextArea->SetCaretPosition(2);
		pTextArea->GetEditing()->Printable('x', true);
		AssertString("abxc", pTextArea->GetText());
		AssertTrue(sRed == pTextArea->GetColourAt(1));
		AssertTrue(sRed == pTextArea->GetColourAt(2));
		AssertTrue(sPlain == pTextArea->GetColourAt(3));

		//Typed before the span it moves the span.
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->Printable('y', true);
		AssertString("aybxc", pTextArea->GetText());
		AssertTrue(sPlain == pTextArea->GetColourAt(1));
		AssertTrue(sRed == pTextArea->GetColourAt(2));
		AssertTrue(sRed == pTextArea->GetColourAt(3));

		//Deleting part shrinks it, deleting all removes it.
		pTextArea->Select(3, 5);
		pTextArea->GetEditing()->Delete();
		AssertString("ayb", pTextArea->GetText());
		AssertSize(1, pTextArea->NumSpans());
		AssertTrue(sRed == pTextArea->GetColourAt(2));
		pTextArea->GetEditing()->Backspace();
		AssertString("ay", pTextArea->GetText());
		AssertSize(0, pTextArea->NumSpans());

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In a scroll pane the caret is kept in view, a page is the view's height
// and pressing places the caret.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditScrollPane(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CScrollPane>			pScroll;
		Ptr<CTextArea>				pTextArea;
		CChars						szText;
		int32						i;
		CInt32Rect					cCaret;
		int32						iCaretTop;
		int32						iLeft;

		cWindow.Init("Text Area Window", 200, 100);
		pTestWindow = cWindow.pWindow;
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pScroll = OTMalloc<CScrollPane>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pScroll);

		//Twenty lines of "line N", 480 pixels high in a view 100 high.
		szText.Init();
		for (i = 0; i < 20; i++)
		{
			if (i > 0)
			{
				szText.Append('\n');
			}
			szText.Append("line ");
			szText.Append(i);
		}
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), szText.Text());
		szText.Kill();
		pScroll->SetContent(pTextArea);
		pTestWindow->Layout();
		AssertInt(0, pScroll->GetScrollPosition().y);
		AssertInt(380, pScroll->GetMaximumScrollPosition().y);

		//The end of the text is scrolled into view.
		pTextArea->GetEditing()->DocumentEnd();
		pTestWindow->Layout();
		AssertInt(380, pScroll->GetScrollPosition().y);
		pTextArea->GetCaretBounds(&cCaret);
		iCaretTop = pTextArea->GetPosition().y + cCaret.GetTop();
		AssertTrue(iCaretTop >= 0);
		AssertTrue(iCaretTop + cCaret.GetHeight() <= 100);

		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Layout();
		AssertInt(0, pScroll->GetScrollPosition().y);

		//Down past the view scrolls just enough.
		pTextArea->GetEditing()->Down();
		pTextArea->GetEditing()->Down();
		pTextArea->GetEditing()->Down();
		pTextArea->GetEditing()->Down();
		pTestWindow->Layout();
		AssertInt(5 * 24 - 100, pScroll->GetScrollPosition().y);

		//A page down moves the caret about a view's height and the view as far, so the caret stays in its place.
		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Layout();
		pTextArea->GetEditing()->PageDown();
		pTestWindow->Layout();
		AssertSize(28, pTextArea->GetCaretPosition());
		AssertInt(96, pScroll->GetScrollPosition().y);
		pTextArea->GetEditing()->PageUp();
		pTestWindow->Layout();
		AssertSize(0, pTextArea->GetCaretPosition());
		AssertInt(0, pScroll->GetScrollPosition().y);
		pTextArea->GetEditing()->SelectPageDown();
		pTestWindow->Layout();
		AssertTextAreaSelection(0, 28, pTextArea);

		//Line down scrolls without moving the caret.
		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Layout();
		pTextArea->LineDown();
		pTestWindow->Layout();
		AssertInt(24, pScroll->GetScrollPosition().y);
		AssertSize(0, pTextArea->GetCaretPosition());

		//Pressing on the third visible row, line 3, places the caret there.  Dragging selects.
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		AssertTrue(pTextArea->IsFocussed());
		iLeft = pTextArea->GetPosition().x + 1;
		pTestWindow->PointerMoved(iLeft, 2 * 24 + 5);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(3 * 7, pTextArea->GetCaretPosition());
		pTestWindow->PointerMoved(iLeft, 3 * 24 + 5);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTextAreaSelection(3 * 7, 4 * 7, pTextArea);
		AssertSize(4 * 7, pTextArea->GetCaretPosition());

		//A double click on line 3 selects its first word, a triple click the line with its line feed.  The press on
		//the first visible row is a single click, too far from the drag's.
		pTestWindow->PointerMoved(iLeft, 5);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTestWindow->PointerMoved(iLeft, 2 * 24 + 5);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(3 * 7, pTextArea->GetCaretPosition());
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTextAreaSelection(3 * 7, 3 * 7 + 4, pTextArea);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTextAreaSelection(3 * 7, 4 * 7, pTextArea);

		pTextArea = NULL;
		pScroll = NULL;
		pTheme = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//
// A fixed width font as tiles: the caret, the pointer and the text's size
// go by columns, tabs go to tab stops and a character the font hasn't got
// takes a column.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditTiles(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CFontFamily>			pFamily;
		Ptr<CTextArea>				pTextArea;
		Ptr<CFont>					pFont;
		CInt32Rect					cCaret;
		SInt32Vec2					sSize;
		int32						iCell;
		int32						iLine;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pFamily = CreateMonoTextAreaFamily(15.0f);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pFamily, "a\tb\ncd");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		pFont = pTextArea->GetFont();
		AssertTrue(pFont->IsFixedWidth());
		iCell = (int32)pFont->GetAverageWidth();
		iLine = pFont->GetLineHeight();

		//As sprites too the tab goes to column 4: b is at x 4 cells and the text is 5 columns wide.  Mid line it goes
		//to the next stop.
		pTextArea->SetCaretPosition(2);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(4 * iCell, cCaret.GetLeft());
		AssertInt(5 * iCell, pTextArea->GetTextSize().x);
		AssertInt(4 * iCell, pTextArea->GetTabPixels());
		pTextArea->SetText("abcde\tf");
		pTextArea->SetCaretPosition(6);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(8 * iCell, cCaret.GetLeft());
		pTextArea->SetTabWidth(2);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(6 * iCell, cCaret.GetLeft());
		pTextArea->SetTabWidth(4);
		pTextArea->SetText("a\tb\ncd");

		//Tiles are only used when they are asked for.
		AssertFalse(pTextArea->IsDrawnAsTiles());
		pTextArea->SetTiledText(true);
		AssertTrue(pTextArea->IsTiledText());
		AssertTrue(pTextArea->IsDrawnAsTiles());

		//The tab goes to column 4: b is at x 4 cells, the text is 5 columns wide and 2 lines high.
		pTextArea->SetCaretPosition(2);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(4 * iCell, cCaret.GetLeft());
		AssertInt(0, cCaret.GetTop());
		AssertInt(iLine, cCaret.GetHeight());
		pTextArea->SetCaretPosition(3);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(5 * iCell, cCaret.GetLeft());
		sSize = pTextArea->GetTextSize();
		AssertInt(5 * iCell, sSize.x);
		AssertInt(2 * iLine, sSize.y);

		//The pointer finds the gap nearest it; over the tab is either side of it.
		AssertSize(2, pTextArea->FindPositionAt(4 * iCell + 1, 1));
		AssertSize(1, pTextArea->FindPositionAt(iCell + 2, 1));
		AssertSize(5, pTextArea->FindPositionAt(iCell + 1, iLine + 1));
		AssertSize(6, pTextArea->FindPositionAt(1000, iLine + 1));

		//A bigger tab width moves b along.
		pTextArea->SetTabWidth(8);
		pTextArea->SetCaretPosition(2);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(8 * iCell, cCaret.GetLeft());
		pTextArea->SetTabWidth(4);

		//Down and up keep the column across a tab.
		pTextArea->SetText("\tx\nabcdefgh");
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->Down();
		AssertSize(3 + 4, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Right();
		pTextArea->GetEditing()->Up();
		AssertSize(2, pTextArea->GetCaretPosition());

		//A character the font hasn't got is a column, like the others.
		pTextArea->SetText("\xC3\xA9" "ab");
		pTextArea->SetCaretPosition(2);
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(iCell, cCaret.GetLeft());
		AssertInt(3 * iCell, pTextArea->GetTextSize().x);

		//Editing as tiles.
		pTextArea->SetText("ab");
		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->Printable('c', true);
		pTextArea->GetEditing()->Enter();
		pTextArea->GetEditing()->Printable('d', true);
		AssertString("abc\nd", pTextArea->GetText());
		pTextArea->GetCaretBounds(&cCaret);
		AssertInt(iCell, cCaret.GetLeft());
		AssertInt(iLine, cCaret.GetTop());
		AssertInt(3 * iCell, pTextArea->GetTextSize().x);
		AssertInt(2 * iLine, pTextArea->GetTextSize().y);
		pTextArea->GetEditing()->Backspace();
		pTextArea->GetEditing()->Backspace();
		AssertString("abc", pTextArea->GetText());
		AssertInt(iLine, pTextArea->GetTextSize().y);

		//Word wrap needs sprites; turning it off again goes back to tiles.
		pTextArea->SetWordWrap(true);
		AssertTrue(pTextArea->IsTiledText());
		AssertFalse(pTextArea->IsDrawnAsTiles());
		pTextArea->SetWordWrap(false);
		AssertTrue(pTextArea->IsDrawnAsTiles());

		//A font that isn't fixed width is drawn as sprites.
		pTextArea->SetFont(ReadLabelFont());
		AssertFalse(pTextArea->GetFont()->IsFixedWidth());
		AssertFalse(pTextArea->IsDrawnAsTiles());

		pFont = NULL;
		pTextArea = NULL;
		pFamily = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text area's line starts are those of its text.
//
//////////////////////////////////////////////////////////////////////////
void AssertTextAreaLineStarts(Ptr<CTextArea> pTextArea)
{
	const char*	szText;
	size		uiLength;
	size		uiPosition;
	size		uiLine;

	szText = pTextArea->GetText();
	uiLength = StrLen(szText);
	uiLine = 0;
	AssertSize(0, pTextArea->GetLineStart(0));
	for (uiPosition = 0; uiPosition < uiLength; uiPosition++)
	{
		AssertSize(uiLine, pTextArea->FindLine(uiPosition));
		if (szText[uiPosition] == '\n')
		{
			uiLine++;
			AssertSize(uiPosition + 1, pTextArea->GetLineStart(uiLine));
		}
	}
	AssertSize(uiLine + 1, pTextArea->NumLines());
	AssertSize(uiLength, pTextArea->GetLineStart(uiLine + 1));
}


//////////////////////////////////////////////////////////////////////////
//
// A layout leaves the gaps below their lines (counted by line feeds, not
// wrapped rows), the last line's too.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditLayoutGaps(void)
{
	{
		Ptr<CFont>					pFont;
		Ptr<CTextLayout>			pLayout;
		Ptr<CGlyphListFontDraw>		pDraw;
		CArrayTextLayoutGap			asGaps;
		STextLayoutGap*				psGap;

		pFont = ReadLabelFont();
		pLayout = OTMalloc<CTextLayout>();
		pDraw = OTMalloc<CGlyphListFontDraw>();

		asGaps.Init();
		psGap = asGaps.Add();
		psGap->uiLine = 0;
		psGap->iHeight = 10;
		psGap = asGaps.Add();
		psGap->uiLine = 2;
		psGap->iHeight = 7;
		pLayout->SetLineGaps(&asGaps);
		asGaps.Kill();

		LayoutTextAreaText(pLayout, pDraw, pFont, "ab\ncd\nef");
		AssertSize(3, pLayout->NumLines());
		AssertInt(0, pLayout->GetLine(0)->iTop);
		AssertInt(24 + 10, pLayout->GetLine(1)->iTop);
		AssertInt(24 + 10 + 24, pLayout->GetLine(2)->iTop);
		AssertInt(24 + 10 + 24 + 24 + 7, pLayout->GetSize().y);

		//Line 0 wraps onto two rows: its gap is under the second.
		pLayout->SetWidth(TextAreaWidth(pFont, "aaa bbb"));
		LayoutTextAreaText(pLayout, pDraw, pFont, "aaa bbb ccc\nd");
		AssertSize(3, pLayout->NumLines());
		AssertInt(24, pLayout->GetLine(1)->iTop);
		AssertInt(48 + 10, pLayout->GetLine(2)->iTop);

		//No gaps.
		pLayout->SetLineGaps(NULL);
		pLayout->SetWidth(-1);
		LayoutTextAreaText(pLayout, pDraw, pFont, "ab\ncd");
		AssertInt(24, pLayout->GetLine(1)->iTop);
		AssertInt(48, pLayout->GetSize().y);

		pDraw = NULL;
		pLayout = NULL;
		pFont = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Gaps below lines: the rows after are moved down, the caret and the
// pointer skip them, and they stay with their lines as text is edited.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditLineGaps(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CFont>					pFont;
		Ptr<CTextArea>				pTextArea;
		CInt32Rect					cRect;
		CChars						szCut;
		uint32						uiId;
		CArrayTextLayoutGap			asGaps;
		STextLayoutGap*				psGap;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pFont = ReadLabelFont();
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pFont, "ab\ncd\nef");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		//The lines, and which a position is on: a line feed is on the line it ends.
		AssertTextAreaLineStarts(pTextArea);
		AssertSize(3, pTextArea->NumLines());
		AssertSize(3, pTextArea->GetLineStart(1));
		AssertSize(0, pTextArea->FindLine(2));
		AssertSize(1, pTextArea->FindLine(3));
		AssertSize(2, pTextArea->FindLine(8));

		//A gap below line 0 moves the rows after it down.
		AssertFalse(pTextArea->SetLineGap(3, 10));
		AssertTrue(pTextArea->SetLineGap(0, 50));
		AssertInt(50, pTextArea->GetLineGap(0));
		AssertInt(0, pTextArea->GetLineGap(1));
		AssertTrue(pTextArea->GetLineBounds(0, &cRect));
		AssertInt(0, cRect.GetTop());
		AssertInt(24, cRect.GetBottom());
		AssertTrue(pTextArea->GetLineGapBounds(0, &cRect));
		AssertInt(24, cRect.GetTop());
		AssertInt(24 + 50, cRect.GetBottom());
		AssertFalse(pTextArea->GetLineGapBounds(1, &cRect));
		AssertTrue(pTextArea->GetLineBounds(1, &cRect));
		AssertInt(24 + 50, cRect.GetTop());
		AssertInt(3 * 24 + 50, pTextArea->GetTextSize().y);

		//The caret is drawn below the gap, and down goes over it.
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Down();
		AssertSize(3, pTextArea->GetCaretPosition());
		pTextArea->GetCaretBounds(&cRect);
		AssertInt(24 + 50, cRect.GetTop());
		pTextArea->GetEditing()->Up();
		AssertSize(0, pTextArea->GetCaretPosition());

		//The pointer in a gap is on the line above it.
		AssertSize(2, pTextArea->FindPositionAt(1000, 24 + 10));
		AssertSize(2, pTextArea->FindPositionAt(1000, 24 + 49));
		AssertSize(5, pTextArea->FindPositionAt(1000, 24 + 50));

		//The last line's gap is below the text.
		AssertTrue(pTextArea->SetLineGap(2, 7));
		AssertSize(2, pTextArea->NumLineGaps());
		AssertTrue(pTextArea->GetLineGapBounds(2, &cRect));
		AssertInt(3 * 24 + 50, cRect.GetTop());
		AssertInt(3 * 24 + 57, cRect.GetBottom());
		AssertInt(3 * 24 + 57, pTextArea->GetTextSize().y);

		//0 removes a gap; new text removes them all.
		AssertTrue(pTextArea->SetLineGap(0, 0));
		AssertSize(1, pTextArea->NumLineGaps());
		AssertTrue(pTextArea->GetLineGapBounds(2, &cRect));
		AssertInt(3 * 24, cRect.GetTop());
		pTextArea->SetText("ab\ncd\nef");
		AssertSize(0, pTextArea->NumLineGaps());
		AssertInt(3 * 24, pTextArea->GetTextSize().y);

		//A line feed at the end of a line leaves the gap under it; at its start the line and its gap go down.
		pTextArea->SetLineGap(1, 30);
		pTextArea->SetCaretPosition(5);
		pTextArea->GetEditing()->Enter();
		AssertString("ab\ncd\n\nef", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(30, pTextArea->GetLineGap(1));
		AssertSize(1, pTextArea->NumLineGaps());
		pTextArea->GetEditing()->Backspace();
		AssertString("ab\ncd\nef", pTextArea->GetText());
		AssertInt(30, pTextArea->GetLineGap(1));
		pTextArea->SetCaretPosition(3);
		pTextArea->GetEditing()->Enter();
		AssertString("ab\n\ncd\nef", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(0, pTextArea->GetLineGap(1));
		AssertInt(30, pTextArea->GetLineGap(2));
		AssertTrue(pTextArea->GetLineGapBounds(2, &cRect));
		AssertInt(3 * 24, cRect.GetTop());

		//Removing the empty line before it brings it back up.
		pTextArea->GetEditing()->Backspace();
		AssertString("ab\ncd\nef", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(30, pTextArea->GetLineGap(1));

		//Typing on the line keeps its gap.
		pTextArea->SetCaretPosition(4);
		pTextArea->GetEditing()->Printable('x', true);
		AssertString("ab\ncxd\nef", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(30, pTextArea->GetLineGap(1));

		//Deleting the line before it moves it up a line.
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->DeleteLine();
		AssertString("cxd\nef", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(30, pTextArea->GetLineGap(0));
		AssertSize(1, pTextArea->NumLineGaps());

		//Joining a line onto the one above loses its gap; the line above keeps its own.
		pTextArea->SetLineGap(1, 20);
		pTextArea->SetCaretPosition(3);
		pTextArea->GetEditing()->Delete();
		AssertString("cxdef", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(30, pTextArea->GetLineGap(0));
		AssertSize(1, pTextArea->NumLineGaps());

		//Cutting the line with a gap takes it with it.
		szCut.Init();
		pTextArea->SetText("x\ny\nz");
		pTextArea->SetLineGap(1, 10);
		pTextArea->SetCaretPosition(2);
		pTextArea->GetEditing()->CutLine(&szCut);
		AssertString("y\n", szCut.Text());
		AssertString("x\nz", pTextArea->GetText());
		AssertSize(0, pTextArea->NumLineGaps());
		szCut.Kill();

		//Pasting lines at the start of a line pushes it and its gap down.
		pTextArea->SetText("x\ny");
		pTextArea->SetLineGap(1, 10);
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Paste((char*)"1\n2\n");
		AssertString("1\n2\nx\ny", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(10, pTextArea->GetLineGap(3));
		AssertSize(1, pTextArea->NumLineGaps());

		//Deleting from inside one line to inside another loses the gaps of the lines after the first, and moves
		//the gaps below up.
		pTextArea->SetText("a\nb\nc\nd");
		pTextArea->SetLineGap(0, 5);
		pTextArea->SetLineGap(1, 6);
		pTextArea->SetLineGap(2, 7);
		pTextArea->SetLineGap(3, 8);
		pTextArea->Select(1, 5);
		pTextArea->GetEditing()->Delete();
		AssertString("a\nd", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertSize(2, pTextArea->NumLineGaps());
		AssertInt(5, pTextArea->GetLineGap(0));
		AssertInt(8, pTextArea->GetLineGap(1));

		//Indenting lines (no line feeds) moves no gaps.
		pTextArea->SelectAll();
		pTextArea->GetEditing()->Tab(true);
		AssertString("\ta\n\td", pTextArea->GetText());
		AssertTextAreaLineStarts(pTextArea);
		AssertInt(5, pTextArea->GetLineGap(0));
		AssertInt(8, pTextArea->GetLineGap(1));

		pTextArea->ClearLineGaps();
		AssertSize(0, pTextArea->NumLineGaps());
		AssertInt(2 * 24, pTextArea->GetTextSize().y);

		//A gap keeps its id through edits and changes of height, so its line can be found; a new gap gets a new id.
		//Lines ending in a carriage return and line feed.
		pTextArea->SetText("a\r\nb\r\nc");
		AssertTextAreaLineStarts(pTextArea);
		AssertSize(3, pTextArea->NumLines());
		AssertTrue(pTextArea->SetLineGap(1, 10));
		uiId = pTextArea->GetLineGapId(1);
		AssertTrue(uiId != 0);
		AssertInt(0, pTextArea->GetLineGapId(0));
		AssertTrue(pTextArea->SetLineGap(1, 20));
		AssertInt(uiId, pTextArea->GetLineGapId(1));
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Enter();
		AssertSize(2, pTextArea->FindLineGap(uiId));
		AssertTrue(pTextArea->GetLineGapBounds(2, &cRect));
		AssertInt(3 * 24, cRect.GetTop());
		AssertInt(3 * 24 + 20, cRect.GetBottom());
		AssertTrue(pTextArea->SetLineGap(0, 5));
		AssertTrue(pTextArea->GetLineGapId(0) > uiId);
		pTextArea->SetCaretPosition(pTextArea->GetLineStart(2));
		pTextArea->GetEditing()->DeleteLine();
		AssertString("\na\r\nc", pTextArea->GetText());
		AssertSize(MAX_SIZE, pTextArea->FindLineGap(uiId));
		AssertSize(1, pTextArea->NumLineGaps());

		//Copied gaps keep their ids; gaps of no height or past the last line are left out.  New ids are past the kept
		//ones'.
		asGaps.Init();
		psGap = asGaps.Add();
		psGap->uiLine = 0;
		psGap->iHeight = 7;
		psGap->uiId = 100;
		psGap = asGaps.Add();
		psGap->uiLine = 1;
		psGap->iHeight = 0;
		psGap->uiId = 101;
		psGap = asGaps.Add();
		psGap->uiLine = 9;
		psGap->iHeight = 3;
		psGap->uiId = 102;
		pTextArea->SetLineGaps(&asGaps);
		AssertSize(1, pTextArea->NumLineGaps());
		AssertInt(7, pTextArea->GetLineGap(0));
		AssertInt(100, pTextArea->GetLineGapId(0));
		AssertInt(3 * 24 + 7, pTextArea->GetTextSize().y);
		pTextArea->SetLineGaps(&asGaps);
		AssertSize(1, pTextArea->NumLineGaps());
		AssertTrue(pTextArea->SetLineGap(1, 4));
		AssertTrue(pTextArea->GetLineGapId(1) > 100);
		asGaps.Kill();

		//Empty text is a line, which can have a gap.
		pTextArea->SetText("");
		AssertSize(1, pTextArea->NumLines());
		AssertTrue(pTextArea->SetLineGap(0, 10));
		AssertInt(24 + 10, pTextArea->GetTextSize().y);
		AssertTrue(pTextArea->GetLineGapBounds(0, &cRect));
		AssertInt(24, cRect.GetTop());

		pTextArea = NULL;
		pFont = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A wrapped line's gap is under its last row.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditLineGapsWrapped(void)
{
	STestWindow		cWindow;
	Ptr<CFont>				pFont;
	int32					iWidth;

	pFont = ReadLabelFont();
	iWidth = TextAreaWidth(pFont, "aaa bbb");

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CInt32Rect					cRect;

		cWindow.Init("Text Area Window", iWidth, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pFont, "aaa bbb ccc\nd");
		pTextArea->SetWordWrap(true);
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		pTextArea->SetLineGap(0, 10);
		pTestWindow->Layout();
		AssertTrue(pTextArea->GetLineBounds(0, &cRect));
		AssertInt(0, cRect.GetTop());
		AssertInt(48, cRect.GetBottom());
		AssertTrue(pTextArea->GetLineGapBounds(0, &cRect));
		AssertInt(48, cRect.GetTop());
		AssertInt(58, cRect.GetBottom());
		AssertTrue(pTextArea->GetLineBounds(1, &cRect));
		AssertInt(58, cRect.GetTop());
		AssertInt(3 * 24 + 10, pTextArea->GetTextSize().y);

		//Down from the first row goes to the second, not over the gap.
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Down();
		AssertSize(8, pTextArea->GetCaretPosition());
		pTextArea->GetEditing()->Down();
		AssertSize(12, pTextArea->GetCaretPosition());

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	pFont = NULL;
	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// In tiles a gap is whole rows, at least as high as asked for.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditLineGapsTiles(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CFontFamily>			pFamily;
		Ptr<CTextArea>				pTextArea;
		CInt32Rect					cRect;
		int32						iLine;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pFamily = CreateMonoTextAreaFamily(15.0f);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), pFamily, "ab\ncd");
		pTextArea->SetTiledText(true);
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		AssertTrue(pTextArea->IsDrawnAsTiles());
		iLine = pTextArea->GetFont()->GetLineHeight();

		//A bit more than a row is two rows.
		pTextArea->SetLineGap(0, iLine + 1);
		AssertTrue(pTextArea->IsDrawnAsTiles());
		AssertInt(iLine + 1, pTextArea->GetLineGap(0));
		AssertTrue(pTextArea->GetLineGapBounds(0, &cRect));
		AssertInt(iLine, cRect.GetTop());
		AssertInt(3 * iLine, cRect.GetBottom());
		AssertInt(4 * iLine, pTextArea->GetTextSize().y);
		pTextArea->SetCaretPosition(4);
		pTextArea->GetCaretBounds(&cRect);
		AssertInt(3 * iLine, cRect.GetTop());
		AssertSize(4, pTextArea->FindPositionAt((int)pTextArea->GetFont()->GetAverageWidth() + 1, 3 * iLine + 1));
		AssertSize(1, pTextArea->FindPositionAt((int)pTextArea->GetFont()->GetAverageWidth() + 1, 2 * iLine));

		//Exactly a row is one; the last line's gap is rows below the text.
		pTextArea->SetLineGap(0, iLine);
		pTextArea->SetLineGap(1, 1);
		AssertTrue(pTextArea->GetLineBounds(1, &cRect));
		AssertInt(2 * iLine, cRect.GetTop());
		AssertTrue(pTextArea->GetLineGapBounds(1, &cRect));
		AssertInt(3 * iLine, cRect.GetTop());
		AssertInt(4 * iLine, cRect.GetBottom());
		AssertInt(4 * iLine, pTextArea->GetTextSize().y);

		pTextArea = NULL;
		pFamily = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Undo and redo: a word typed is one edit (with the space before it),
// moving the caret starts another, every other edit is one, and the caret
// goes after what changed.  A new edit drops what could be redone.  The
// undo id comes back to the text's when it is undone back to it.  Control
// Z and Y undo and redo.  A text area that isn't editable has no undo.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditUndo(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		size						uiLoaded;
		size						uiTyped;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abc");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		uiLoaded = pTextArea->GetUndoId();
		AssertFalse(pTextArea->CanUndo());
		AssertFalse(pTextArea->CanRedo());

		//A word typed, with its space, is one edit; the next word another.
		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->Printable(' ', true);
		pTextArea->GetEditing()->Printable('d', true);
		pTextArea->GetEditing()->Printable('e', true);
		pTextArea->GetEditing()->Printable('f', true);
		uiTyped = pTextArea->GetUndoId();
		AssertFalse(uiTyped == uiLoaded);
		pTextArea->GetEditing()->Printable(' ', true);
		pTextArea->GetEditing()->Printable('g', true);
		AssertString("abc def g", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def", pTextArea->GetText());
		AssertSize(7, pTextArea->GetCaretPosition());
		AssertSize(uiTyped, pTextArea->GetUndoId());
		AssertTrue(pTextArea->Undo());
		AssertString("abc", pTextArea->GetText());
		AssertSize(3, pTextArea->GetCaretPosition());
		AssertSize(uiLoaded, pTextArea->GetUndoId());
		AssertFalse(pTextArea->CanUndo());
		AssertFalse(pTextArea->Undo());

		//Redone, the caret after what came back.
		AssertTrue(pTextArea->Redo());
		AssertString("abc def", pTextArea->GetText());
		AssertSize(7, pTextArea->GetCaretPosition());
		AssertTrue(pTextArea->Redo());
		AssertString("abc def g", pTextArea->GetText());
		AssertFalse(pTextArea->CanRedo());

		//Moving the caret starts another edit; the change is in the middle.
		pTextArea->GetEditing()->Left();
		pTextArea->GetEditing()->Left();
		pTextArea->GetEditing()->Printable('X', true);
		pTextArea->GetEditing()->Printable('Y', true);
		AssertString("abc defXY g", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def g", pTextArea->GetText());
		AssertSize(7, pTextArea->GetCaretPosition());

		//An edit after an undo drops the redo.  Pasting and deleting are each an edit.
		AssertTrue(pTextArea->CanRedo());
		pTextArea->GetEditing()->Paste((char*)"Z");
		AssertFalse(pTextArea->CanRedo());
		pTextArea->GetEditing()->Backspace();
		pTextArea->GetEditing()->Backspace();
		AssertString("abc de g", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def g", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc defZ g", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def g", pTextArea->GetText());

		//Control Z and Y.
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		pTestWindow->InputCommand(CIC_Undo, true);
		AssertString("abc def", pTextArea->GetText());
		pTestWindow->InputCommand(CIC_Redo, true);
		AssertString("abc def g", pTextArea->GetText());

		//A pause between characters starts another edit.
		pTextArea->SetTypingPause(0);
		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->Printable('h', true);
		pTextArea->GetEditing()->Printable('i', true);
		AssertString("abc def ghi", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def gh", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def g", pTextArea->GetText());
		pTextArea->SetTypingPause(TEXT_UNDO_TYPING_PAUSE);

		//The selection a paste replaced comes back selected; redone, the caret is after the paste.
		pTextArea->Select(4, 7);
		pTextArea->GetEditing()->Paste((char*)"XYZW");
		AssertString("abc XYZW g", pTextArea->GetText());
		AssertTrue(pTextArea->Undo());
		AssertString("abc def g", pTextArea->GetText());
		AssertTextAreaSelection(4, 7, pTextArea);
		AssertTrue(pTextArea->Redo());
		AssertString("abc XYZW g", pTextArea->GetText());
		AssertTextAreaNoSelection(pTextArea);
		AssertSize(8, pTextArea->GetCaretPosition());

		//Back to a state by its id, past several edits, and forward again.
		uiTyped = pTextArea->GetUndoId();
		AssertTrue(pTextArea->UndoTo(uiLoaded));
		AssertString("abc", pTextArea->GetText());
		AssertTrue(pTextArea->UndoTo(uiTyped));
		AssertString("abc XYZW g", pTextArea->GetText());
		AssertFalse(pTextArea->UndoTo(uiTyped));

		//Setting the text starts the history again.
		pTextArea->SetText("new");
		AssertFalse(pTextArea->CanUndo());
		AssertFalse(pTextArea->CanRedo());

		//Not editable: no undo.
		pTextArea->SetEditable(false);
		AssertFalse(pTextArea->CanUndo());
		AssertFalse(pTextArea->Undo());
		AssertSize(0, pTextArea->GetUndoId());

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Records a text area's undo event.
//
//////////////////////////////////////////////////////////////////////////
class CTestUndoListener
{
public:
	CArrayInt	maiChanges;
	CArrayInt	maiBefore;
	CArrayInt	maiAfter;

	void Init(void) { maiChanges.Init(); maiBefore.Init(); maiAfter.Init(); }
	void Kill(void) { maiAfter.Kill(); maiBefore.Kill(); maiChanges.Kill(); }
	void UndoChanged(CTextArea* pcTextArea, STextUndoChange* psUndo)
	{
		maiChanges.Add((int)psUndo->eChange);
		maiBefore.Add((int)psUndo->uiIdBefore);
		maiAfter.Add((int)psUndo->uiIdAfter);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The undo event says each edit kept, merged into the one before, undone
// and redone, with the states it went between.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditUndoEvent(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CTestUndoListener			cListener;
		size						uiLoaded;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abc");
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		cListener.Init();
		pTextArea->GetUndoEvent()->Add(&cListener, &CTestUndoListener::UndoChanged);
		uiLoaded = pTextArea->GetUndoId();

		pTextArea->GetEditing()->DocumentEnd();
		pTextArea->GetEditing()->Printable('d', true);
		pTextArea->GetEditing()->Printable('e', true);
		pTextArea->Undo();
		pTextArea->Redo();
		AssertInt(4, (int)cListener.maiChanges.NumElements());
		AssertInt(TUC_Kept, cListener.maiChanges.GetValue(0));
		AssertInt((int)uiLoaded, cListener.maiBefore.GetValue(0));
		AssertInt(TUC_Merged, cListener.maiChanges.GetValue(1));
		AssertInt(cListener.maiAfter.GetValue(0), cListener.maiBefore.GetValue(1));
		AssertInt(TUC_Undone, cListener.maiChanges.GetValue(2));
		AssertInt(cListener.maiAfter.GetValue(1), cListener.maiBefore.GetValue(2));
		AssertInt((int)uiLoaded, cListener.maiAfter.GetValue(2));
		AssertInt(TUC_Redone, cListener.maiChanges.GetValue(3));
		AssertInt(cListener.maiAfter.GetValue(1), cListener.maiAfter.GetValue(3));

		pTextArea->GetUndoEvent()->Remove(&cListener);
		cListener.Kill();
		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
// Counts a text area's enter event.
//
//////////////////////////////////////////////////////////////////////////
class CTestEnterListener
{
public:
	int		miEntered;
	int		miCaretMoved;

	void Init(void) { miEntered = 0; miCaretMoved = 0; }
	void Entered(CTextArea* pcTextArea) { miEntered++; }
	void CaretMoved(CTextArea* pcTextArea) { miCaretMoved++; }
};


//////////////////////////////////////////////////////////////////////////
//
// Enter is a line feed at the caret and Enter at Line End starts a line
// after the caret's.  With the enter event (SetEnterEvent) Enter calls it
// and changes nothing, and Enter at Line End is the line feed at the
// caret; without it again they are as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditEnterEvent(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CTestEnterListener			cListener;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abcd");
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		cListener.Init();
		pTextArea->GetEnterEvent()->Add(&cListener, &CTestEnterListener::Entered);

		pTextArea->SetCaretPosition(2);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertString("ab\ncd", pTextArea->GetText());
		AssertInt(3, (int)pTextArea->GetCaretPosition());
		pTextArea->SetCaretPosition(1);
		pTestWindow->InputCommand(CIC_EndEnter, true);
		AssertString("ab\n\ncd", pTextArea->GetText());
		AssertInt(3, (int)pTextArea->GetCaretPosition());
		AssertInt(0, cListener.miEntered);

		pTextArea->SetText("abcd");
		pTextArea->SetEnterEvent(true);
		AssertTrue(pTextArea->WantsEnter());
		pTextArea->SetCaretPosition(2);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertString("abcd", pTextArea->GetText());
		AssertInt(2, (int)pTextArea->GetCaretPosition());
		AssertInt(1, cListener.miEntered);
		pTestWindow->InputCommand(CIC_EndEnter, true);
		AssertString("ab\ncd", pTextArea->GetText());
		AssertInt(3, (int)pTextArea->GetCaretPosition());
		AssertInt(1, cListener.miEntered);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertString("ab\ncd", pTextArea->GetText());
		AssertInt(2, cListener.miEntered);

		pTextArea->SetEnterEvent(false);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertString("ab\n\ncd", pTextArea->GetText());
		AssertInt(2, cListener.miEntered);

		//The caret event is called when the caret moves and when the selection changes; not when neither does.
		pTextArea->GetCaretEvent()->Add(&cListener, &CTestEnterListener::CaretMoved);
		pTextArea->SetCaretPosition(0);
		cListener.miCaretMoved = 0;
		pTestWindow->InputCommand(CIC_Right, true);
		AssertInt(1, cListener.miCaretMoved);
		AssertSize(1, pTextArea->GetCaretPosition());
		pTestWindow->InputCommand(CIC_SelectRight, true);
		AssertInt(2, cListener.miCaretMoved);
		pTextArea->Select(0, 2);
		AssertTrue(cListener.miCaretMoved >= 3);
		pTextArea->GetCaretEvent()->Remove(&cListener);

		pTextArea->GetEnterEvent()->Remove(&cListener);
		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Records a text area's link event.
//
//////////////////////////////////////////////////////////////////////////
class CTestLinkListener
{
public:
	int		miPressed;
	size	muiPosition;

	void Init(void) { miPressed = 0; muiPosition = MAX_SIZE; }
	void LinkPressed(CTextArea* pcTextArea, size uiPosition) { miPressed++; muiPosition = uiPosition; }
};


//////////////////////////////////////////////////////////////////////////
//
// A press with control held extends the selection, as a shift press does.
// With the link event (SetLinkEvent) it calls the event with the position
// of the character pressed and the selection is left alone; beside the
// text it does nothing; with shift held too it still extends.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditLinkEvent(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		CTestLinkListener			cListener;
		size						uiStart;
		size						uiEnd;
		int32						x;
		int32						y;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abcd efgh");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		cListener.Init();
		pTextArea->GetLinkEvent()->Add(&cListener, &CTestLinkListener::LinkPressed);

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cDevices.mpcComponentInput = &cComponentInput;
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);

		//Over the 'f' of "efgh", the seventh character.
		x = pTextArea->GetPosition().x + (pTextArea->GetPositionX(6, false) + pTextArea->GetPositionX(7, false)) / 2;
		y = pTextArea->GetPosition().y + 4;

		//Without the event a control press extends the selection from the caret.
		pTextArea->SetCaretPosition(1);
		cDevices.Press((char*)"Left Control");
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		cDevices.Release((char*)"Left Control");
		AssertTrue(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(1, uiStart);
		AssertInt(0, cListener.miPressed);

		//With it the event is called with the character's position, and nothing is selected.
		pTextArea->SetLinkEvent(true);
		pTextArea->SetCaretPosition(1);
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));
		cDevices.Press((char*)"Left Control");
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		cDevices.Release((char*)"Left Control");
		AssertInt(1, cListener.miPressed);
		AssertSize(6, cListener.muiPosition);
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(1, pTextArea->GetCaretPosition());

		//Beside the text, a control press does nothing.
		cDevices.Press((char*)"Left Control");
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + 250, y + 100);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		cDevices.Release((char*)"Left Control");
		AssertInt(1, cListener.miPressed);
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));

		//A shift press still extends the selection.
		cDevices.Press((char*)"Left Shift");
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		cDevices.Release((char*)"Left Shift");
		AssertInt(1, cListener.miPressed);
		AssertTrue(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(1, uiStart);

		//Without the event again, control extends again.
		pTextArea->SetLinkEvent(false);
		pTextArea->SetCaretPosition(0);
		cDevices.Press((char*)"Left Control");
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		cDevices.Release((char*)"Left Control");
		AssertInt(1, cListener.miPressed);
		AssertTrue(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(0, uiStart);

		pTestWindow->SetComponentInput(NULL);
		pTextArea->GetLinkEvent()->Remove(&cListener);
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With plain links (SetPlainLinks) a press and release without a drag
// calls the link event, as a link in a page is followed; a drag selects
// and calls nothing.  Over a link range the pointer is a hand.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditPlainLinks(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		CTestLinkListener			cListener;
		size						uiStart;
		size						uiEnd;
		int32						x;
		int32						x2;
		int32						y;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abcd efgh");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pTextArea->SetEditable(false);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		cListener.Init();
		pTextArea->GetLinkEvent()->Add(&cListener, &CTestLinkListener::LinkPressed);
		pTextArea->SetLinkEvent(true);
		pTestWindow->GetFocus()->SetFocus(pTextArea);

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cDevices.mpcComponentInput = &cComponentInput;
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);

		//Over the 'f' of "efgh", and over the 'b' of "abcd".
		x = pTextArea->GetPosition().x + (pTextArea->GetPositionX(6, false) + pTextArea->GetPositionX(7, false)) / 2;
		x2 = pTextArea->GetPosition().x + (pTextArea->GetPositionX(1, false) + pTextArea->GetPositionX(2, false)) / 2;
		y = pTextArea->GetPosition().y + 4;

		//Without plain links a plain press only moves the caret.
		pTestWindow->PointerMoved(x2, y);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(0, cListener.miPressed);

		//With them it calls the event with the character's position.
		pTextArea->SetPlainLinks(true);
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miPressed);
		AssertSize(6, cListener.muiPosition);
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));

		//A drag selects and calls nothing.
		pTestWindow->PointerMoved(x2, y);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miPressed);
		AssertTrue(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(1, uiStart);
		AssertSize(6, uiEnd);

		//The pointer is a hand over a link range only.
		pTextArea->AddLinkRange(5, 9);
		AssertSize(1, pTextArea->NumLinkRanges());
		pTestWindow->PointerMoved(x2, y);
		AssertInt(NC_Text, pTextArea->GetCursor());
		pTestWindow->PointerMoved(x, y);
		AssertInt(NC_Hand, pTextArea->GetCursor());
		pTextArea->ClearLinkRanges();
		AssertSize(0, pTextArea->NumLinkRanges());
		AssertInt(NC_Text, pTextArea->GetCursor());

		pTestWindow->SetComponentInput(NULL);
		pTextArea->GetLinkEvent()->Remove(&cListener);
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A double click selects the word under it.  With the double click event
// (SetDoubleClickEvent) it puts the caret there and calls the event with
// the caret's position instead, selecting nothing; a single click still
// only puts the caret, and a triple click is a double click again.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditDoubleClickEvent(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFillContainer>		pFill;
		Ptr<CTextArea>			pTextArea;
		CTestLinkListener		cListener;
		size					uiStart;
		size					uiEnd;
		int32					x;
		int32					y;

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abcd efgh");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		cListener.Init();
		pTextArea->GetDoubleClickEvent()->Add(&cListener, &CTestLinkListener::LinkPressed);

		//Between the 'f' and the 'g' of "efgh".
		x = pTextArea->GetPosition().x + pTextArea->GetPositionX(7, false);
		y = pTextArea->GetPosition().y + 4;

		//Without the event a double click selects the word.
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTextAreaSelection(5, 9, pTextArea);
		AssertInt(0, cListener.miPressed);

		//With it the caret goes there and the event is called with its position; nothing is selected.  (The pointer
		//leaves and comes back, so the next press isn't a triple click.)
		pTextArea->SetDoubleClickEvent(true);
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + 1, y + 100);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTestWindow->PointerMoved(x, y);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(0, cListener.miPressed);
		AssertSize(7, pTextArea->GetCaretPosition());
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miPressed);
		AssertSize(7, cListener.muiPosition);
		AssertSize(7, pTextArea->GetCaretPosition());
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));

		//A third press is a single click, and a fourth a double click again.
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miPressed);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(2, cListener.miPressed);
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));

		pTextArea->SetDoubleClickEvent(false);
		pTextArea->GetDoubleClickEvent()->Remove(&cListener);
		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A rename's places in a file replaced as one edit: one undo puts them
// all back.  Ranges out of order, or in a text area that isn't editable,
// change nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditReplaceRanges(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		STextRange					asRanges[3] = { { 4, 7 }, { 17, 20 }, { 23, 26 } };
		STextRange					asBad[2] = { { 17, 20 }, { 4, 7 } };

		cWindow.Init("Text Area Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "int foo;\nint x = foo + foo;");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Layout();

		pTextArea->SetEditable(false);
		AssertFalse(pTextArea->ReplaceRanges(asRanges, 3, "count"));
		pTextArea->SetEditable(true);
		AssertFalse(pTextArea->ReplaceRanges(asBad, 2, "count"));
		AssertString("int foo;\nint x = foo + foo;", pTextArea->GetText());

		pTextArea->SetCaretPosition(27);
		AssertTrue(pTextArea->ReplaceRanges(asRanges, 3, "count"));
		AssertString("int count;\nint x = count + count;", pTextArea->GetText());
		AssertSize(33, pTextArea->GetCaretPosition());
		AssertTrue(pTextArea->Undo());
		AssertString("int foo;\nint x = foo + foo;", pTextArea->GetText());
		AssertFalse(pTextArea->CanUndo());
		AssertTrue(pTextArea->Redo());
		AssertString("int count;\nint x = count + count;", pTextArea->GetText());

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text area's text starts with szExpected.
//
//////////////////////////////////////////////////////////////////////////
void AssertTextAreaStart(const char* szExpected, Ptr<CTextArea> pTextArea)
{
	CChars	sz;

	sz.Init();
	sz.AppendSubString(pTextArea->GetText(), 0, strlen(szExpected));
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer over the middle of the character at uiPosition, or over
// the gap before it, in the window.
//
//////////////////////////////////////////////////////////////////////////
void TextAreaPointerAt(Ptr<CTextArea> pTextArea, size uiPosition, bool bGap)
{
	CInt32Rect	cLine;
	int32		x;

	AssertTrue(pTextArea->GetLineBounds(pTextArea->FindLine(uiPosition), &cLine));
	x = pTextArea->GetPositionX(uiPosition, false);
	if (!bGap)
	{
		x = (x + pTextArea->GetPositionX(uiPosition + 1, false)) / 2;
	}
	pTextArea->GetWindow()->PointerMoved(pTextArea->GetPosition().x + x, pTextArea->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Dragging a text area's selected text: the caret is drawn where it would
// be dropped, the release moves it there, or copies it with control held,
// Escape cancels it, and dragging past the view scrolls to the drop
// caret, on and on while the pointer is held still outside the view.  The
// pointer is NC_Move while the text is dragged.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditDragText(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScrollPane>			pScroll;
		Ptr<CTextArea>				pTextArea;
		Ptr<CComponent>				pNoFocus;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		CInt32Rect					cCaret;
		ARGB32						sColour;
		CChars						szText;
		int32						i;
		int32						iScrolled;

		cWindow.Init("Text Area Window", 200, 100);
		pTestWindow = cWindow.pWindow;
		pScroll = OTMalloc<CScrollPane>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()));
		pTestWindow->SetContainer(pScroll);

		//"int foo;" then nineteen lines of "line N", 24 pixels each in a view 100 high.
		szText.Init("int foo;");
		for (i = 1; i < 20; i++)
		{
			szText.Append("\nline ");
			szText.Append(i);
		}
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), szText.Text());
		pScroll->SetContent(pTextArea);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cDevices.mpcComponentInput = &cComponentInput;
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);

		//"foo" dragged to the end of line 2 ("line 1", 9 to 15): the caret is drawn there until the release moves it.
		pTextArea->Select(4, 7);
		TextAreaPointerAt(pTextArea, 5, false);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		TextAreaPointerAt(pTextArea, 15, true);
		AssertTrue(pTextArea->GetCaretRect(&cCaret, &sColour));
		AssertInt(pTextArea->GetPosition().x + pTextArea->GetPositionX(15, false), cCaret.GetLeft());
		AssertInt(pTextArea->GetPosition().y + 24, cCaret.GetTop());
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTextAreaStart("int ;\nline 1foo", pTextArea);
		AssertTextAreaSelection(12, 15, pTextArea);
		AssertTrue(pTextArea->Undo());
		AssertTextAreaSelection(4, 7, pTextArea);

		//With control held at the release it is copied.
		TextAreaPointerAt(pTextArea, 6, false);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		TextAreaPointerAt(pTextArea, 0, true);
		cDevices.Press((char*)"Left Control");
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		cDevices.Release((char*)"Left Control");
		AssertTextAreaStart("fooint foo;\nline 1", pTextArea);
		AssertTextAreaSelection(0, 3, pTextArea);
		AssertTrue(pTextArea->Undo());
		AssertTextAreaSelection(4, 7, pTextArea);

		//Escape cancels: the caret is drawn as it was and the release changes nothing.
		//(Focus going and coming back forgets the presses, so the next isn't a double click.)
		pTestWindow->GetFocus()->SetFocus(pNoFocus);
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		TextAreaPointerAt(pTextArea, 5, false);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		TextAreaPointerAt(pTextArea, 15, true);
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertTrue(pTextArea->GetCaretRect(&cCaret, &sColour));
		AssertInt(pTextArea->GetPosition().x + pTextArea->GetPositionX(7, false), cCaret.GetLeft());
		AssertInt(pTextArea->GetPosition().y, cCaret.GetTop());
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTextAreaStart("int foo;\nline 1", pTextArea);
		AssertTextAreaSelection(4, 7, pTextArea);

		//Dragged to the bottom of the view, onto line 5 which isn't all in it: the view scrolls to the drop caret.
		AssertInt(0, pScroll->GetScrollPosition().y);
		pTestWindow->GetFocus()->SetFocus(pNoFocus);
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		TextAreaPointerAt(pTextArea, 5, false);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + 10, 99);
		pTestWindow->Layout();
		AssertInt(5 * 24 - 100, pScroll->GetScrollPosition().y);

		//While the text is dragged the pointer is NC_Move.  In the view, holding it still does nothing more.
		AssertInt(NC_Move, pTextArea->GetCursor());
		AssertTrue(pTestWindow->GetFocus()->GetDragRepeatWait(GetDebugTickCount() + 1000) == -1);
		AssertFalse(pTestWindow->GetFocus()->RepeatDrag(GetDebugTickCount() + 1000));

		//Held still below the view, the drag is told where the pointer is again and again: each scrolls further, by as
		//many rows as the pointer is past the view (30 pixels, two rows of 24).
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + 10, 130);
		pTestWindow->Layout();
		iScrolled = pScroll->GetScrollPosition().y;
		AssertTrue(iScrolled > 5 * 24 - 100);
		AssertFalse(pTestWindow->GetFocus()->RepeatDrag(GetDebugTickCount()));
		AssertTrue(pTestWindow->GetFocus()->GetDragRepeatWait(GetDebugTickCount() + 1000) == 0);
		AssertTrue(pTestWindow->GetFocus()->RepeatDrag(GetDebugTickCount() + 1000));
		pTestWindow->Layout();
		AssertInt(iScrolled + 48, pScroll->GetScrollPosition().y);
		AssertTrue(pTestWindow->GetFocus()->RepeatDrag(GetDebugTickCount() + 1000));
		pTestWindow->Layout();
		AssertInt(iScrolled + 96, pScroll->GetScrollPosition().y);

		//Escape ends the drag: the pointer is the text area's own again, an I-beam, and nothing repeats.
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertInt(NC_Text, pTextArea->GetCursor());
		AssertTrue(pTestWindow->GetFocus()->GetDragRepeatWait(GetDebugTickCount() + 1000) == -1);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);

		pTestWindow->SetComponentInput(NULL);
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		szText.Kill();
		pTextArea = NULL;
		pScroll = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's painted pixel x pixels into the text area on the bottom of
// line uiLine, as 0xRRGGBB.  The window is 24 bit RGB.
//
//////////////////////////////////////////////////////////////////////////
uint32 TextAreaPixelAt(Ptr<CTextArea> pTextArea, size uiLine, int32 x)
{
	CInt32Rect		cLine;
	Ptr<CWindow>	pWindow;
	int32			iX;
	int32			iY;

	pWindow = pTextArea->GetWindow();
	pTextArea->GetLineBounds(uiLine, &cLine);
	iX = pTextArea->GetPosition().x + x;
	iY = pTextArea->GetPosition().y + cLine.GetBottom() - 1;
	return ReadWindowRGB(pWindow, iX, iY);
}


//////////////////////////////////////////////////////////////////////////
//
// The window's painted pixel under the bottom of the character at
// uiPosition, below the glyphs, as 0xRRGGBB.
//
//////////////////////////////////////////////////////////////////////////
uint32 TextAreaPixelUnder(Ptr<CTextArea> pTextArea, size uiPosition)
{
	return TextAreaPixelAt(pTextArea, pTextArea->FindLine(uiPosition), (pTextArea->GetPositionX(uiPosition, false) + pTextArea->GetPositionX(uiPosition + 1, false)) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// The window's painted pixel on the top row of the line of the character
// at uiPosition, in the middle of it, as 0xRRGGBB.
//
//////////////////////////////////////////////////////////////////////////
uint32 TextAreaPixelOver(Ptr<CTextArea> pTextArea, size uiPosition)
{
	CInt32Rect		cLine;
	Ptr<CWindow>	pWindow;
	int32			iX;
	int32			iY;

	pWindow = pTextArea->GetWindow();
	pTextArea->GetLineBounds(pTextArea->FindLine(uiPosition), &cLine);
	iX = pTextArea->GetPosition().x + (pTextArea->GetPositionX(uiPosition, false) + pTextArea->GetPositionX(uiPosition + 1, false)) / 2;
	iY = pTextArea->GetPosition().y + cLine.GetTop();
	return ReadWindowRGB(pWindow, iX, iY);
}


//////////////////////////////////////////////////////////////////////////
//
// Highlighting occurrences, the selected text's other places in the text
// are found at the next tick (RunPosted) and drawn under it: again after
// the selection or the text changes, none for a selection over lines or
// of spaces, at most TEXT_AREA_MAX_OCCURRENCES.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditOccurrences(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		uint32						uiBackground;
		STextRange					sBar;
		CChars						szText;
		int32						i;

		//The window clears behind the text area, which is transparent, so what it no longer draws goes.
		cWindow.Init("Text Area Window", 300, 200, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x10, (uint8)0x10, (uint8)0x10)));
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		//foo 4, 17 and 23; int 0 and 9; the space before 17 is 16; LF 8; end 27.
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "int foo;\nint x = foo + foo;");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pTextArea->SetOccurrenceColours(Set32BitColour((uint8)0x80, (uint8)0x20, (uint8)0x20), Set32BitColour((uint8)0x20, (uint8)0x80, (uint8)0x20));
		pFill->AddComponent(pTextArea);
		pTestWindow->Show();
		pTestWindow->Paint();
		uiBackground = TextAreaPixelUnder(pTextArea, 16);
		sBar.uiStart = 28;
		sBar.uiEnd = 31;

		//Not highlighting, none are found.
		AssertFalse(pTextArea->IsHighlightingOccurrences());
		pTextArea->Select(4, 7);
		pTestWindow->RunPosted();
		AssertSize(0, pTextArea->NumOccurrences());

		//Found at the tick, then drawn.
		pTextArea->SetHighlightOccurrences(true);
		AssertTrue(pTextArea->IsHighlightingOccurrences());
		AssertSize(0, pTextArea->NumOccurrences());
		pTestWindow->RunPosted();
		AssertSize(2, pTextArea->NumOccurrences());
		AssertSize(17, pTextArea->GetOccurrence(0)->uiStart);
		AssertSize(23, pTextArea->GetOccurrence(1)->uiStart);
		AssertSize(20, pTextArea->GetOccurrence(0)->uiEnd);
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) != uiBackground);
		AssertTrue(TextAreaPixelUnder(pTextArea, 24) == TextAreaPixelUnder(pTextArea, 18));
		AssertTrue(TextAreaPixelUnder(pTextArea, 10) == uiBackground);

		//The selection changed: none until the tick, then int's.
		pTextArea->Select(0, 3);
		AssertSize(0, pTextArea->NumOccurrences());
		pTestWindow->RunPosted();
		AssertSize(1, pTextArea->NumOccurrences());
		AssertSize(9, pTextArea->GetOccurrence(0)->uiStart);
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);
		AssertTrue(TextAreaPixelUnder(pTextArea, 10) != uiBackground);

		//Over lines, spaces only, or nothing selected: none.
		pTextArea->Select(4, 12);
		pTestWindow->RunPosted();
		AssertSize(0, pTextArea->NumOccurrences());
		pTextArea->Select(12, 13);
		pTestWindow->RunPosted();
		AssertSize(0, pTextArea->NumOccurrences());
		pTextArea->SetCaretPosition(2);
		pTestWindow->RunPosted();
		AssertSize(0, pTextArea->NumOccurrences());
		//With nothing selected and none shown, moving the caret finds nothing: nothing is posted.
		pTextArea->SetCaretPosition(3);
		AssertSize(0, pTestWindow->NumPosted());
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 10) == uiBackground);

		//The text changed: none until the tick, then found in it as it is.
		pTextArea->Select(4, 7);
		pTestWindow->RunPosted();
		AssertSize(2, pTextArea->NumOccurrences());
		pTextArea->AppendText(" foo", Set32BitColour((uint8)0xFF, (uint8)0xFF, (uint8)0xFF));
		AssertSize(0, pTextArea->NumOccurrences());
		pTestWindow->RunPosted();
		AssertSize(3, pTextArea->NumOccurrences());
		AssertSize(28, pTextArea->GetOccurrence(2)->uiStart);

		//An undo puts the same selection back on a changed text: none until the tick.  (Appending isn't kept for undo.)
		pTextArea->ClearUndo();
		pTextArea->Select(17, 20);
		pTestWindow->RunPosted();
		AssertSize(3, pTextArea->NumOccurrences());
		pTextArea->GetEditing()->Paste((char*)"bar");
		pTestWindow->RunPosted();
		AssertSize(0, pTextArea->NumOccurrences());
		AssertTrue(pTextArea->Undo());
		AssertTextAreaSelection(17, 20, pTextArea);
		AssertSize(0, pTextArea->NumOccurrences());
		pTestWindow->RunPosted();
		AssertSize(3, pTextArea->NumOccurrences());

		//An edit that leaves the selection where it is: none until the tick.  foo at 28 becomes bar.
		pTextArea->Select(4, 7);
		pTestWindow->RunPosted();
		AssertSize(3, pTextArea->NumOccurrences());
		AssertTrue(pTextArea->ReplaceRanges(&sBar, 1, "bar"));
		AssertTextAreaSelection(4, 7, pTextArea);
		AssertSize(0, pTextArea->NumOccurrences());
		pTestWindow->RunPosted();
		AssertSize(2, pTextArea->NumOccurrences());
		AssertTrue(pTextArea->Undo());

		//Not highlighting, they go.
		pTextArea->Select(4, 7);
		pTestWindow->RunPosted();
		AssertSize(3, pTextArea->NumOccurrences());
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 24) != uiBackground);
		pTextArea->SetHighlightOccurrences(false);
		AssertSize(0, pTextArea->NumOccurrences());
		pTestWindow->RunPosted();
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 24) == uiBackground);

		//At most a thousand.
		szText.Init();
		for (i = 0; i < 1100; i++)
		{
			szText.Append("ab ");
		}
		pTextArea->SetText(szText.Text());
		szText.Kill();
		pTextArea->SetHighlightOccurrences(true);
		pTextArea->Select(0, 2);
		pTestWindow->RunPosted();
		AssertSize(TEXT_AREA_MAX_OCCURRENCES, pTextArea->NumOccurrences());
		AssertSize(3, pTextArea->GetOccurrence(0)->uiStart);

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ranges given as occurrences, a symbol's usages and its declaration, are
// drawn in their colours while nothing is selected, and go when the text
// changes or they are cleared.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditOccurrenceRanges(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		uint32						uiBackground;
		STextOccurrenceRange		asRanges[3];
		size						auiStarts[3] = { 4, 17, 23 };
		size						i;

		cWindow.Init("Text Area Window", 300, 200, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x10, (uint8)0x10, (uint8)0x10)));
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		//foo 4, 17 and 23; the space before 17 is 16.
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "int foo;\nint x = foo + foo;");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pTextArea->SetOccurrenceColours(Set32BitColour((uint8)0x80, (uint8)0x20, (uint8)0x20), Set32BitColour((uint8)0x20, (uint8)0x80, (uint8)0x20));
		pFill->AddComponent(pTextArea);
		pTestWindow->Show();
		pTestWindow->Paint();
		uiBackground = TextAreaPixelUnder(pTextArea, 16);

		//Each "foo"; the first is where it is declared.
		for (i = 0; i < 3; i++)
		{
			asRanges[i].uiStart = auiStarts[i];
			asRanges[i].uiEnd = auiStarts[i] + 3;
			asRanges[i].bWrite = (i == 0);
		}
		pTextArea->SetOccurrenceRanges(asRanges, 3);
		AssertSize(3, pTextArea->NumOccurrenceRanges());
		AssertSize(17, pTextArea->GetOccurrenceRange(1)->uiStart);
		pTestWindow->Paint();
		AssertInt(0x208020, TextAreaPixelUnder(pTextArea, 5));
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 18));
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 24));
		AssertTrue(TextAreaPixelUnder(pTextArea, 16) == uiBackground);

		//Not while something is selected.
		pTextArea->Select(0, 3);
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);
		pTextArea->SetCaretPosition(1);
		pTestWindow->Paint();
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 18));

		//Cleared, or the text changed: they go.
		pTextArea->ClearOccurrenceRanges();
		AssertSize(0, pTextArea->NumOccurrenceRanges());
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);
		pTextArea->SetOccurrenceRanges(asRanges, 3);
		pTextArea->GetEditing()->Printable('x', true);
		AssertSize(0, pTextArea->NumOccurrenceRanges());
		pTextArea->SetOccurrenceRanges(asRanges, 3);
		AssertTrue(pTextArea->Undo());
		AssertSize(0, pTextArea->NumOccurrenceRanges());
		pTextArea->SetOccurrenceRanges(asRanges, 3);
		pTextArea->AppendText(" ", Set32BitColour((uint8)0xFF, (uint8)0xFF, (uint8)0xFF));
		AssertSize(0, pTextArea->NumOccurrenceRanges());
		pTextArea->SetOccurrenceRanges(asRanges, 3);
		pTextArea->SetText("int foo;\nint x = foo + foo;");
		AssertSize(0, pTextArea->NumOccurrenceRanges());
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Layers of highlights: each a set of ranges in its own colour, one of
// them the current one in a second colour, drawn whatever is selected and
// under the selection, and dropped when the text changes.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditHighlightLayers(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		uint32						uiBackground;
		STextRange					asRanges[3];
		STextRange					sInt;
		CArrayTextRange				asMany;
		STextRange*					psRange;
		CChars						szText;
		size						auiStarts[3] = { 4, 17, 23 };
		size						uiMatches;
		size						uiOther;
		size						uiLink;
		size						i;

		cWindow.Init("Text Area Window", 300, 200, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x10, (uint8)0x10, (uint8)0x10)));
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		//foo 4, 17 and 23; int 0 and 9; the space before 17 is 16.
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "int foo;\nint x = foo + foo;");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pTextArea);
		pTestWindow->Show();
		pTestWindow->Paint();
		uiBackground = TextAreaPixelUnder(pTextArea, 16);

		//A layer has nothing until it is given ranges.
		uiMatches = pTextArea->AddHighlightLayer(Set32BitColour((uint8)0x80, (uint8)0x20, (uint8)0x20), Set32BitColour((uint8)0x20, (uint8)0x80, (uint8)0x20));
		AssertSize(0, uiMatches);
		AssertSize(0, pTextArea->NumHighlightRanges(uiMatches));
		AssertSize(TEXT_AREA_NO_HIGHLIGHT, pTextArea->GetCurrentHighlight(uiMatches));

		//Each "foo", the second the current one.
		for (i = 0; i < 3; i++)
		{
			asRanges[i].uiStart = auiStarts[i];
			asRanges[i].uiEnd = auiStarts[i] + 3;
		}
		pTextArea->SetHighlightRanges(uiMatches, asRanges, 3, 1);
		AssertSize(3, pTextArea->NumHighlightRanges(uiMatches));
		AssertSize(17, pTextArea->GetHighlightRange(uiMatches, 1)->uiStart);
		AssertSize(1, pTextArea->GetCurrentHighlight(uiMatches));
		pTestWindow->Paint();
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 5));
		AssertInt(0x208020, TextAreaPixelUnder(pTextArea, 18));
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 24));
		AssertTrue(TextAreaPixelUnder(pTextArea, 16) == uiBackground);

		//The current one moves.
		pTextArea->SetCurrentHighlight(uiMatches, 2);
		pTestWindow->Paint();
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 18));
		AssertInt(0x208020, TextAreaPixelUnder(pTextArea, 24));
		pTextArea->SetCurrentHighlight(uiMatches, 7);
		AssertSize(TEXT_AREA_NO_HIGHLIGHT, pTextArea->GetCurrentHighlight(uiMatches));
		pTestWindow->Paint();
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 24));

		//They stay while something is selected, under the selection.
		pTextArea->Select(0, 3);
		pTestWindow->Paint();
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 18));
		pTextArea->Select(17, 20);
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) != 0x802020);
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 24));
		pTextArea->SetCaretPosition(1);

		//A second layer is drawn over the first, and each is cleared by itself.
		uiOther = pTextArea->AddHighlightLayer(Set32BitColour((uint8)0x20, (uint8)0x20, (uint8)0x80), Set32BitColour((uint8)0x20, (uint8)0x20, (uint8)0x80));
		AssertSize(1, uiOther);
		sInt.uiStart = 9;
		sInt.uiEnd = 12;
		pTextArea->SetHighlightRanges(uiOther, &sInt, 1);
		pTestWindow->Paint();
		AssertInt(0x202080, TextAreaPixelUnder(pTextArea, 10));
		AssertInt(0x802020, TextAreaPixelUnder(pTextArea, 18));
		pTextArea->ClearHighlightRanges(uiMatches);
		AssertSize(0, pTextArea->NumHighlightRanges(uiMatches));
		AssertSize(1, pTextArea->NumHighlightRanges(uiOther));
		pTestWindow->Paint();
		AssertInt(0x202080, TextAreaPixelUnder(pTextArea, 10));
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);

		//The text changed: every layer's go.
		pTextArea->SetHighlightRanges(uiMatches, asRanges, 3, 0);
		pTextArea->GetEditing()->Printable('x', true);
		AssertSize(0, pTextArea->NumHighlightRanges(uiMatches));
		AssertSize(0, pTextArea->NumHighlightRanges(uiOther));
		AssertSize(TEXT_AREA_NO_HIGHLIGHT, pTextArea->GetCurrentHighlight(uiMatches));
		pTextArea->SetHighlightRanges(uiMatches, asRanges, 3, 0);
		pTextArea->SetText("int foo;\nint x = foo + foo;");
		AssertSize(0, pTextArea->NumHighlightRanges(uiMatches));
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);

		//A layer keeps as many ranges as it is given, however many are drawn.
		szText.Init();
		asMany.Init();
		for (i = 0; i < 3000; i++)
		{
			szText.Append("ab ");
			psRange = asMany.Add();
			psRange->uiStart = i * 3;
			psRange->uiEnd = i * 3 + 2;
		}
		pTextArea->SetText(szText.Text());
		pTextArea->SetHighlightRanges(uiMatches, asMany.Get(0), asMany.NumElements(), 2900);
		AssertSize(3000, pTextArea->NumHighlightRanges(uiMatches));
		AssertSize(2900, pTextArea->GetCurrentHighlight(uiMatches));
		pTestWindow->Paint();
		asMany.Kill();
		szText.Kill();

		//An underline layer's ranges are a line along the bottom of their rows, not blocks: the first "foo" is
		//underlined, the top of its row as it was, and the layer is cleared as any other.
		pTextArea->SetText("int foo;\nint x = foo + foo;");
		pTestWindow->Paint();
		uiBackground = TextAreaPixelUnder(pTextArea, 16);
		uiLink = pTextArea->AddUnderlineLayer(Set32BitColour((uint8)0x30, (uint8)0x90, (uint8)0xF0));
		AssertSize(2, uiLink);
		pTextArea->SetHighlightRanges(uiLink, asRanges, 1);
		pTestWindow->Paint();
		AssertInt(0x3090F0, TextAreaPixelUnder(pTextArea, 5));
		AssertTrue(TextAreaPixelOver(pTextArea, 5) == uiBackground);
		AssertTrue(TextAreaPixelUnder(pTextArea, 18) == uiBackground);
		AssertTrue(TextAreaPixelUnder(pTextArea, 2) == uiBackground);
		pTextArea->ClearHighlightRanges(uiLink);
		pTestWindow->Paint();
		AssertTrue(TextAreaPixelUnder(pTextArea, 5) == uiBackground);

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box selection is drawn as a rectangle on each of its rows, past a
// short row's text; one with no width as a line in the caret's colour on
// each row.  Escape ends one being dragged.  The right button keeps the
// selection only on a selected character.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditBox(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CTextArea>				pTextArea;
		uint32						uiBackground;
		int32						iLeft;
		int32						iRight;
		size						uiStart;
		size						uiEnd;

		cWindow.Init("Text Area Window", 300, 200, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x10, (uint8)0x10, (uint8)0x10)));
		pTestWindow = cWindow.pWindow;
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		//The middle row is short.
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abcdef\nab\nabcdefgh");
		pTextArea->SetAlignment(CSH_Stretch, CSV_Stretch);
		pTextArea->SetMarkColours(Set32BitColour((uint8)0x80, (uint8)0x20, (uint8)0x20), Set32BitColour((uint8)0x20, (uint8)0x80, (uint8)0x20));
		pFill->AddComponent(pTextArea);
		pTestWindow->Show();
		pTestWindow->Paint();
		iLeft = pTextArea->GetPositionX(1, false);
		iRight = pTextArea->GetPositionX(5, false);
		uiBackground = TextAreaPixelAt(pTextArea, 1, iRight - 2);

		//Columns 1 to 5: the short row's rectangle goes past its text.
		pTextArea->BoxSelect(0, iLeft, 2, iRight);
		AssertTrue(pTextArea->IsBox());
		pTestWindow->Paint();
		AssertInt(0x802020, TextAreaPixelAt(pTextArea, 1, iRight - 2));
		AssertInt(0x802020, TextAreaPixelAt(pTextArea, 0, iLeft + 1));
		AssertTrue(TextAreaPixelAt(pTextArea, 1, iRight + 2) == uiBackground);

		//A box press through the window focusses the text area under it, as a press does, and starts a box there.
		pTextArea->SetCaretPosition(0);
		pTestWindow->GetFocus()->SetFocus(Ptr<CComponent>());
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + iLeft, pTextArea->GetPosition().y + 2);
		pTestWindow->InputCommand(CIC_StartDragBox, true);
		AssertTrue(pTextArea->IsFocussed());
		AssertTrue(pTextArea->IsBox());
		pTestWindow->InputCommand(CIC_StopDragSelect, true);

		//No width: a line in the caret's colour on each row.
		pTextArea->BoxSelect(0, iRight, 2, iRight);
		pTestWindow->Paint();
		AssertInt(0x208020, TextAreaPixelAt(pTextArea, 1, iRight));
		AssertTrue(TextAreaPixelAt(pTextArea, 1, iRight - 2) == uiBackground);

		//Ended, it isn't drawn.
		pTextArea->SetCaretPosition(0);
		pTestWindow->Paint();
		AssertFalse(pTextArea->IsBox());
		AssertTrue(TextAreaPixelAt(pTextArea, 1, iRight) == uiBackground);

		//Escape ends a box being dragged: the pointer moving on doesn't bring it back.
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + iLeft, pTextArea->GetPosition().y + 2);
		pTestWindow->InputCommand(CIC_StartDragBox, true);
		AssertTrue(pTextArea->IsBox());
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pTextArea->IsBox());
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + iRight, pTextArea->GetPosition().y + 2);
		AssertFalse(pTextArea->IsBox());
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		AssertFalse(pTextArea->IsBox());
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));

		//The right button on a selected character keeps the selection, on the right half of its last one too, where
		//the gap nearest the pointer is the selection's end.
		pTextArea->Select(1, 3);
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + pTextArea->GetPositionX(3, false) - 1, pTextArea->GetPosition().y + 2);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(1, uiStart);
		AssertSize(3, uiEnd);

		//On the character before the selection it moves the caret there, though the gap nearest is the selection's start.
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + pTextArea->GetPositionX(1, false) - 1, pTextArea->GetPosition().y + 2);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertFalse(pTextArea->GetSelection(&uiStart, &uiEnd));
		AssertSize(1, pTextArea->GetCaretPosition());

		pTextArea = NULL;
		pFill = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TapControl(CComponentInputTestDevices* pcDevices, char* szKey)
{
	pcDevices->Press((char*)"Left Control");
	pcDevices->Tap(szKey);
	pcDevices->Release((char*)"Left Control");
}


//What a text area's undo said.
class CTestUndoMessages
{
public:
	CChars	mszSaid;

	void	Said(CTextArea* pcArea, char* szMessage) { mszSaid.Set(szMessage); }
};


//////////////////////////////////////////////////////////////////////////
//
// A text area that reveals undo: an edit scrolled out of view is shown
// by the first Ctrl+Z, which says so, and undone by the second; scrolling
// in between starts again; an edit in view is undone at once.  One that
// doesn't undoes at once wherever the edit is.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditRevealingUndo(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScrollPane>			pScroll;
		Ptr<CTextArea>				pTextArea;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		CTestUndoMessages			cMessages;
		CChars						szText;
		int32						i;

		cWindow.Init("Text Area Window", 200, 100);
		pTestWindow = cWindow.pWindow;
		pScroll = OTMalloc<CScrollPane>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()));
		pTestWindow->SetContainer(pScroll);
		szText.Init("line 0");
		for (i = 1; i < 20; i++)
		{
			szText.Append("\nline ");
			szText.Append(i);
		}
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), szText.Text());
		pTextArea->SetRevealsUndo(true);
		cMessages.mszSaid.Init();
		pTextArea->GetUndoMessageEvent()->Add(&cMessages, &CTestUndoMessages::Said);
		pScroll->SetContent(pTextArea);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cDevices.mpcComponentInput = &cComponentInput;
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);
		pTestWindow->Paint();

		//An x typed on the last line, then back to the top.
		TapControl(&cDevices, (char*)"End");
		pTestWindow->Paint();
		pTextArea->GetEditing()->Printable('x', true);
		pTestWindow->Paint();
		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Paint();
		AssertSize(0, pTextArea->GetCaretPosition());
		AssertInt(0, pScroll->GetScrollPosition().y);
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") != NULL);

		//The first press shows the last line and says so; the second undoes it.
		pTextArea->PressUndo(false);
		pTestWindow->Paint();
		AssertInt(20 * 24 - 100, pScroll->GetScrollPosition().y);
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") != NULL);
		AssertTrue(strstr(cMessages.mszSaid.Text(), " again to undo the change at line 20.") != NULL);
		pTextArea->PressUndo(false);
		pTestWindow->Paint();
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") == NULL);
		AssertString("", cMessages.mszSaid.Text());

		//Redo from the top: shown, then, scrolled away in between, shown again; then redone.
		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Paint();
		pTextArea->PressUndo(true);
		pTestWindow->Paint();
		AssertTrue(strstr(cMessages.mszSaid.Text(), " again to redo the change at line 20.") != NULL);
		pScroll->SetScrollPosition(0, 0);
		pTestWindow->Paint();
		pTextArea->PressUndo(true);
		pTestWindow->Paint();
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") == NULL);
		pTextArea->PressUndo(true);
		pTestWindow->Paint();
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") != NULL);

		//In view, undone at once; without revealing, undone at once wherever it is.
		pTextArea->PressUndo(false);
		pTestWindow->Paint();
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") == NULL);
		AssertString("", cMessages.mszSaid.Text());
		pTextArea->SetRevealsUndo(false);
		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Paint();
		AssertTrue(pTextArea->Redo());
		AssertTrue(strstr(pTextArea->GetText(), "line 19x") != NULL);

		pTestWindow->SetComponentInput(NULL);
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		cMessages.mszSaid.Kill();
		szText.Kill();
		pTextArea = NULL;
		pScroll = NULL;
		pTestWindow = NULL;
	}
	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The keys, as the keyboard gives them through the component input, move
// the caret and the view with it: a text area in a scroll pane is scrolled
// to its caret by the next paint, though the keys' actions keep the
// layout.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditKeysScroll(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScrollPane>			pScroll;
		Ptr<CTextArea>				pTextArea;
		CComponentInputTestDevices	cDevices;
		Ptr<CWindowInputSource>		pInputSource;
		CComponentInput				cComponentInput;
		CChars						szText;
		int32						i;

		cWindow.Init("Text Area Window", 200, 100);
		pTestWindow = cWindow.pWindow;
		pScroll = OTMalloc<CScrollPane>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()));
		pTestWindow->SetContainer(pScroll);

		//Twenty lines, 24 pixels each, in a view 100 high.
		szText.Init("line 0");
		for (i = 1; i < 20; i++)
		{
			szText.Append("\nline ");
			szText.Append(i);
		}
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), szText.Text());
		pScroll->SetContent(pTextArea);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);

		cDevices.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cDevices.mpcInput));
		cComponentInput.Init(&pInputSource, &pTestWindow);
		cDevices.mpcComponentInput = &cComponentInput;
		AssertTrue(cComponentInput.AddKeyboard(cDevices.GetKeyboard()));
		pTestWindow->SetComponentInput(&cComponentInput);
		pTestWindow->Paint();
		AssertInt(0, pScroll->GetScrollPosition().y);

		//Control+End: the caret is at the end and the view shows it.
		cDevices.Press((char*)"Left Control");
		cDevices.Tap((char*)"End");
		cDevices.Release((char*)"Left Control");
		AssertSize(szText.Length(), pTextArea->GetCaretPosition());
		pTestWindow->Paint();
		AssertInt(20 * 24 - 100, pScroll->GetScrollPosition().y);

		//Up, a line at a time: the view follows once the caret is above it.
		for (i = 0; i < 6; i++)
		{
			cDevices.Tap((char*)"Cursor Up");
			pTestWindow->Paint();
		}
		AssertSize(13, pTextArea->FindLine(pTextArea->GetCaretPosition()));
		AssertInt(13 * 24, pScroll->GetScrollPosition().y);

		//The scroll pane asks for the layout that moves its content itself: a move made with nothing else to lay the
		//window out (the editing's, which tells only its view) still scrolls at the next paint.
		pTestWindow->Layout();
		AssertFalse(pTestWindow->IsLayoutDirty());
		pTextArea->GetEditing()->DocumentHome();
		AssertTrue(pTestWindow->IsLayoutDirty());
		pTestWindow->Paint();
		AssertInt(0, pScroll->GetScrollPosition().y);
		AssertFalse(pTestWindow->IsLayoutDirty());
		pTextArea->GetEditing()->DocumentEnd();
		AssertTrue(pTestWindow->IsLayoutDirty());
		pTestWindow->Paint();
		AssertInt(20 * 24 - 100, pScroll->GetScrollPosition().y);

		pTestWindow->SetComponentInput(NULL);
		cComponentInput.Kill();
		pInputSource = NULL;
		cDevices.Kill();
		szText.Kill();
		pTextArea = NULL;
		pScroll = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer is an I-beam over text that can be selected (a text area,
// a text field) and the arrow over anything else, a text area that isn't
// selectable among them: the window gives its native window the shape of
// what the pointer is over.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEditPointerShape(void)
{
	STestWindow		cWindow;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CGridContainer>		pGrid;
		Ptr<CTextArea>			pTextArea;
		Ptr<CTextArea>			pReadOnly;
		Ptr<CTextArea>			pNote;
		Ptr<CTextField>			pField;
		Ptr<CLabel>				pLabel;
		SInt32Vec2				sPosition;
		SInt32Vec2				sSize;

		cWindow.Init("Pointer Shape Window", 300, 200);
		pTestWindow = cWindow.pWindow;
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		pTestWindow->SetContainer(pGrid);

		pTextArea = OTMalloc<CTextArea>(pTestWindow, pTheme, ReadLabelFont(), "int foo;");
		pReadOnly = OTMalloc<CTextArea>(pTestWindow, pTheme, ReadLabelFont(), "read only");
		pReadOnly->SetEditable(false);
		pNote = OTMalloc<CTextArea>(pTestWindow, pTheme, ReadLabelFont(), "a note");
		pNote->SetSelectable(false);
		pField = OTMalloc<CTextField>(pTestWindow, pTheme, "field");
		pLabel = OTMalloc<CLabel>(pTestWindow, ReadLabelFont(), "label");
		pGrid->AddComponent(pTextArea, 0, 0);
		pGrid->AddComponent(pReadOnly, 0, 1);
		pGrid->AddComponent(pNote, 0, 2);
		pGrid->AddComponent(pField, 0, 3);
		pGrid->AddComponent(pLabel, 0, 4);
		pTestWindow->Layout();

		//Each component's own shape: a text area that can't be edited can still be selected in.
		AssertInt(NC_Text, pTextArea->GetCursor());
		AssertInt(NC_Text, pReadOnly->GetCursor());
		AssertInt(NC_Arrow, pNote->GetCursor());
		AssertInt(NC_Text, pField->GetCursor());
		AssertInt(NC_Arrow, pLabel->GetCursor());

		//The native window's, as the pointer goes over each.
		AssertInt(NC_Arrow, pTestWindow->GetNativeWindow()->GetCursor());
		sPosition = pTextArea->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		AssertInt(NC_Text, pTestWindow->GetNativeWindow()->GetCursor());
		sPosition = pLabel->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		AssertInt(NC_Arrow, pTestWindow->GetNativeWindow()->GetCursor());
		sPosition = pReadOnly->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		AssertInt(NC_Text, pTestWindow->GetNativeWindow()->GetCursor());
		sPosition = pNote->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		AssertInt(NC_Arrow, pTestWindow->GetNativeWindow()->GetCursor());
		sPosition = pField->GetPosition();
		sSize = pField->GetActualSize();
		pTestWindow->PointerMoved(sPosition.x + sSize.x / 2, sPosition.y + sSize.y / 2);
		AssertInt(NC_Text, pTestWindow->GetNativeWindow()->GetCursor());

		//A shape given to a component over its own is the one shown, a hand over a link say, until its own is put back.
		sPosition = pTextArea->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		pTextArea->SetCursor(NC_Hand);
		AssertInt(NC_Hand, pTestWindow->GetNativeWindow()->GetCursor());
		pTextArea->SetCursor(NC_Text);
		AssertInt(NC_Text, pTestWindow->GetNativeWindow()->GetCursor());

		//None at all over a component that shows a pointer of its own, and the next component's again off it.
		pTextArea->SetCursor(NC_Hidden);
		AssertInt(NC_Hidden, pTestWindow->GetNativeWindow()->GetCursor());
		sPosition = pLabel->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		AssertInt(NC_Arrow, pTestWindow->GetNativeWindow()->GetCursor());
		pTextArea->SetCursor(NC_Text);

		//Made selectable, or not, while the pointer is over it: the shape follows.
		sPosition = pNote->GetPosition();
		pTestWindow->PointerMoved(sPosition.x + 4, sPosition.y + 4);
		pNote->SetSelectable(true);
		AssertInt(NC_Text, pTestWindow->GetNativeWindow()->GetCursor());
		pNote->SetSelectable(false);
		AssertInt(NC_Arrow, pTestWindow->GetNativeWindow()->GetCursor());

		pLabel = NULL;
		pField = NULL;
		pNote = NULL;
		pReadOnly = NULL;
		pTextArea = NULL;
		pGrid = NULL;
		pTheme = NULL;
		pTestWindow = NULL;
	}

	cWindow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaEdit(void)
{
	BeginTests();
	ObjectsInit();

	TestTextAreaEditLayoutStops();
	TestTextAreaEditNavigation();
	TestTextAreaEditWrapped();
	TestTextAreaEditModification();
	TestTextAreaEditUndo();
	TestTextAreaEditUndoEvent();
	TestTextAreaEditEnterEvent();
	TestTextAreaEditLinkEvent();
	TestTextAreaEditPlainLinks();
	TestTextAreaEditDoubleClickEvent();
	TestTextAreaEditReplaceRanges();
	TestTextAreaEditDragText();
	TestTextAreaEditPointerShape();
	TestTextAreaEditKeysScroll();
	TestTextAreaEditRevealingUndo();
	TestTextAreaEditOccurrences();
	TestTextAreaEditOccurrenceRanges();
	TestTextAreaEditHighlightLayers();
	TestTextAreaEditBox();
	TestTextAreaEditSpans();
	TestTextAreaEditScrollPane();
	TestTextAreaEditTiles();
	TestTextAreaEditLayoutGaps();
	TestTextAreaEditLineGaps();
	TestTextAreaEditLineGapsWrapped();
	TestTextAreaEditLineGapsTiles();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
