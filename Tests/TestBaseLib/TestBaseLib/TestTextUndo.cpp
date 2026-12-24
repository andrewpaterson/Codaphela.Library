#include "BaseLib/GlobalMemory.h"
#include "BaseLib/TextUndo.h"
#include "BaseLib/ArrayElementNotFound.h"
#include "TestLib/Assert.h"


#define TEST_TEXT_UNDO_NO_PAUSE		0x7FFFFFFF	//Typing never pauses long enough to start a new edit.


//////////////////////////////////////////////////////////////////////////
//
// Types c where the caret is and keeps the text after it.
//
//////////////////////////////////////////////////////////////////////////
static ETextUndoKeep TestTextUndoType(CTextUndo* pcUndo, CChars* pszText, char c)
{
	size	uiAt;

	uiAt = pszText->Length();
	pcUndo->BeginEdit(uiAt, MAX_SIZE);
	pcUndo->Typed(c, uiAt);
	pszText->Append(c);
	return pcUndo->Keep(pszText->Text(), pszText->Length(), MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// Typing goes on the state of the typing before it: not the first
// state, not after a pause, a new line, the space after a word, a
// character typed somewhere else or over a selection.
//
//////////////////////////////////////////////////////////////////////////
void TestTextUndoTyping(void)
{
	CTextUndo	cUndo;
	CChars		szText;

	cUndo.Init();
	cUndo.SetTypingPause(TEST_TEXT_UNDO_NO_PAUSE);
	szText.Init();

	//The history starts with the empty text, and the first typing doesn't go on it.
	cUndo.Clear(szText.Text(), 0, MAX_SIZE);
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'a'));
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, 'b'));

	//The space after a word is a new edit, the spaces after it aren't, and the next word goes on them.
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, ' '));
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, ' '));
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, 'c'));

	//A new line starts a new edit, and what is typed after it goes on that.
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, '\n'));
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, 'd'));

	//Typed somewhere other than where the last typing left the caret.
	cUndo.BeginEdit(0, MAX_SIZE);
	cUndo.Typed('e', 0);
	szText.Set("e");
	AssertInt(TUK_Pushed, cUndo.Keep(szText.Text(), 1, MAX_SIZE));

	//Over a selection.
	cUndo.BeginEdit(1, 0);
	cUndo.Typed('f', MAX_SIZE);
	szText.Set("f");
	AssertInt(TUK_Pushed, cUndo.Keep(szText.Text(), 1, MAX_SIZE));

	//Any pause starts a new edit.
	szText.Set("x");
	cUndo.Clear(szText.Text(), 1, MAX_SIZE);
	cUndo.SetTypingPause(0);
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'y'));
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'z'));

	//An edit that isn't typing ends the typing before it.
	cUndo.SetTypingPause(TEST_TEXT_UNDO_NO_PAUSE);
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, 'w'));
	szText.Set("xyz");
	cUndo.BeginEdit(4, MAX_SIZE);
	AssertInt(TUK_Pushed, cUndo.Keep(szText.Text(), 3, MAX_SIZE));
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'v'));

	szText.Kill();
	cUndo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Undo puts the text, caret and selection back as they were before the
// edit, redo as they were after it.  Nothing is kept while it loads, and
// typing after it starts a new edit.
//
//////////////////////////////////////////////////////////////////////////
void TestTextUndoLoad(void)
{
	CTextUndo	cUndo;
	CChars		szText;
	size		uiIndex;
	size		uiCaret;
	size		uiAnchor;

	cUndo.Init();
	cUndo.SetTypingPause(TEST_TEXT_UNDO_NO_PAUSE);
	szText.Init("abc");

	//Nothing to undo or redo in a history with only its first state.
	AssertInt(TUK_Started, cUndo.Keep(szText.Text(), 3, MAX_SIZE));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindUndo());
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindRedo());
	AssertFalse(cUndo.CanLoad(cUndo.FindUndo()));

	//"b" selected and deleted.
	cUndo.BeginEdit(2, 1);
	szText.Set("ac");
	AssertInt(TUK_Pushed, cUndo.Keep(szText.Text(), 1, MAX_SIZE));

	uiIndex = cUndo.FindUndo();
	AssertSize(0, uiIndex);
	AssertTrue(cUndo.CanLoad(uiIndex));
	AssertTrue(cUndo.IsUndo(uiIndex));
	AssertString("abc", cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor));
	AssertSize(2, uiCaret);
	AssertSize(1, uiAnchor);

	//While it loads the edit the editor makes isn't kept.
	cUndo.Loading(uiIndex);
	cUndo.BeginEdit(0, MAX_SIZE);
	AssertFalse(cUndo.IsEditStarted());
	AssertInt(TUK_None, cUndo.Keep((char*)"abc", 2, 1));
	cUndo.Loaded(2);
	szText.Set("abc");
	AssertFalse(cUndo.CanLoad(cUndo.FindId(cUndo.GetCurrentId())));

	uiIndex = cUndo.FindRedo();
	AssertSize(1, uiIndex);
	AssertFalse(cUndo.IsUndo(uiIndex));
	AssertString("ac", cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor));
	AssertSize(1, uiCaret);
	AssertSize(MAX_SIZE, uiAnchor);

	//Typed after an undo: a new edit that drops what could be redone, not typing on the state undone to.
	TestTextUndoType(&cUndo, &szText, 'd');
	TestTextUndoType(&cUndo, &szText, 'e');
	uiIndex = cUndo.FindUndo();
	cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor);
	cUndo.Loading(uiIndex);
	cUndo.Loaded(uiCaret);
	szText.Set("abc");
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'f'));

	//A caret or selection past the loaded text's end is brought inside it, and an empty selection is none.
	szText.Set("abcdef");
	cUndo.Clear(szText.Text(), 6, MAX_SIZE);
	cUndo.BeginEdit(6, 6);
	szText.Set("");
	cUndo.Keep(szText.Text(), 0, MAX_SIZE);
	cUndo.BeginEdit(0, MAX_SIZE);
	szText.Set("x");
	cUndo.Keep(szText.Text(), 1, MAX_SIZE);
	uiIndex = cUndo.FindUndo();
	AssertString("", cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor));
	AssertSize(0, uiCaret);
	AssertSize(MAX_SIZE, uiAnchor);

	szText.Kill();
	cUndo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only what differs between two texts changes, on whole UTF-8 characters.
//
//////////////////////////////////////////////////////////////////////////
void TestTextUndoDifference(void)
{
	CTextUndo	cUndo;
	size		uiPrefix;
	size		uiSuffix;
	char		szText[] = "a\xC3\xA9z";
	char		szTarget[] = "a\xC3\xA8z";

	cUndo.Init();

	cUndo.FindDifference((char*)"hello world", 11, (char*)"hello there world", 17, &uiPrefix, &uiSuffix);
	AssertSize(6, uiPrefix);
	AssertSize(5, uiSuffix);

	cUndo.FindDifference((char*)"same", 4, (char*)"same", 4, &uiPrefix, &uiSuffix);
	AssertSize(4, uiPrefix);
	AssertSize(0, uiSuffix);

	//The two characters share their first byte; the difference starts there, not inside them.
	cUndo.FindDifference(szText, 4, szTarget, 4, &uiPrefix, &uiSuffix);
	AssertSize(1, uiPrefix);
	AssertSize(1, uiSuffix);

	cUndo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where an edit changed the text, kept in order: changes that touch are one
// place, and one inside text put in makes that place bigger or smaller.
//
//////////////////////////////////////////////////////////////////////////
void TestTextUndoPlaces(void)
{
	CTextUndo				cUndo;
	CArrayTextUndoPlaces	asPlaces;

	//"abcdefghij" with X put in at 8, "cd" made "WWW", its middle W taken out, "e" taken out next to it and Y put in at 0.
	cUndo.Init();
	cUndo.Clear((char*)"abcdefghij", 0, MAX_SIZE);
	cUndo.Changed(8, 0, 1);
	cUndo.Changed(2, 2, 0);
	cUndo.Changed(2, 0, 3);
	cUndo.Changed(3, 1, 0);
	cUndo.Changed(4, 1, 0);
	cUndo.Changed(0, 0, 1);
	AssertInt(TUK_Pushed, cUndo.Keep((char*)"YabWWfghXij", 0, MAX_SIZE));

	asPlaces.Init();
	cUndo.FindPlaces(0, (char*)"YabWWfghXij", 11, (char*)"abcdefghij", 10, &asPlaces);
	AssertSize(3, asPlaces.NumElements());
	AssertSize(0, asPlaces.Get(0)->uiFrom);
	AssertSize(1, asPlaces.Get(0)->uiFromLength);
	AssertSize(0, asPlaces.Get(0)->uiToLength);
	AssertSize(3, asPlaces.Get(1)->uiFrom);
	AssertSize(2, asPlaces.Get(1)->uiFromLength);
	AssertSize(2, asPlaces.Get(1)->uiTo);
	AssertSize(3, asPlaces.Get(1)->uiToLength);
	AssertSize(8, asPlaces.Get(2)->uiFrom);
	AssertSize(1, asPlaces.Get(2)->uiFromLength);
	AssertSize(8, asPlaces.Get(2)->uiTo);
	AssertSize(0, asPlaces.Get(2)->uiToLength);

	//Not between the two texts any more: one place.
	asPlaces.ReInit();
	cUndo.FindPlaces(0, (char*)"YabWWfgHXij", 11, (char*)"abcdefghij", 10, &asPlaces);
	AssertSize(1, asPlaces.NumElements());
	AssertSize(0, asPlaces.Get(0)->uiFrom);
	AssertSize(9, asPlaces.Get(0)->uiFromLength);
	AssertSize(8, asPlaces.Get(0)->uiToLength);
	asPlaces.Kill();
	cUndo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many states an undo can go back over from the current one; the
// history is left at the oldest.
//
//////////////////////////////////////////////////////////////////////////
static size TestTextUndoCountUndos(CTextUndo* pcUndo)
{
	size	uiIndex;
	size	uiCount;

	uiCount = 0;
	uiIndex = pcUndo->FindUndo();
	while (pcUndo->CanLoad(uiIndex))
	{
		pcUndo->Loading(uiIndex);
		pcUndo->Loaded(0);
		uiCount++;
		uiIndex = pcUndo->FindUndo();
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// A state kept for a change that isn't the text's: the same text is a new
// state, undone and redone by itself, and no part of the typing before it
// or after it.
//
//////////////////////////////////////////////////////////////////////////
void TestTextUndoKeepState(void)
{
	CTextUndo				cUndo;
	CChars					szText;
	CArrayTextUndoPlaces	asPlaces;
	size					uiIndex;
	size					uiCaret;
	size					uiAnchor;
	size					uiFirst;
	size					uiKept;
	size					i;

	cUndo.Init();
	cUndo.SetTypingPause(TEST_TEXT_UNDO_NO_PAUSE);
	szText.Init("ab");

	//With no history the text is its first state, as an edit's would be, with nothing before it to undo to.
	AssertInt(TUK_Started, cUndo.KeepState(szText.Text(), 2, MAX_SIZE));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindUndo());
	uiFirst = cUndo.GetCurrentId();

	//The same text kept again is a new state, the caret and selection as they are both before it and after it.
	AssertInt(TUK_Pushed, cUndo.KeepState(szText.Text(), 1, 0));
	uiKept = cUndo.GetCurrentId();
	AssertTrue(uiKept != uiFirst);
	uiIndex = cUndo.FindUndo();
	AssertSize(0, uiIndex);
	AssertTrue(cUndo.CanLoad(uiIndex));
	AssertTrue(cUndo.IsUndo(uiIndex));
	AssertSize(1, cUndo.GetLoadCaret(uiIndex));
	AssertString("ab", cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor));
	AssertSize(1, uiCaret);
	AssertSize(0, uiAnchor);

	//Nothing differs between the two states: the one place found has no bytes, at the text's end.
	asPlaces.Init();
	cUndo.FindPlaces(uiIndex, szText.Text(), 2, cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor), 2, &asPlaces);
	AssertSize(1, asPlaces.NumElements());
	AssertSize(2, asPlaces.Get(0)->uiFrom);
	AssertSize(0, asPlaces.Get(0)->uiFromLength);
	AssertSize(2, asPlaces.Get(0)->uiTo);
	AssertSize(0, asPlaces.Get(0)->uiToLength);
	asPlaces.Kill();

	//Undone by itself, and redone.
	cUndo.Loading(uiIndex);
	cUndo.Loaded(uiCaret);
	AssertSize(uiFirst, cUndo.GetCurrentId());
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindUndo());
	uiIndex = cUndo.FindRedo();
	AssertSize(1, uiIndex);
	AssertFalse(cUndo.IsUndo(uiIndex));
	AssertString("ab", cUndo.GetLoadText(uiIndex, &uiCaret, &uiAnchor));
	AssertSize(1, uiCaret);
	AssertSize(0, uiAnchor);
	cUndo.Loading(uiIndex);
	cUndo.Loaded(uiCaret);
	AssertSize(uiKept, cUndo.GetCurrentId());
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindRedo());

	//Typing isn't merged across it: "cd" is one edit before it and "ef" another after it, though typed where "d"
	//left the caret.
	cUndo.Clear(szText.Text(), 2, MAX_SIZE);
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'c'));
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, 'd'));
	AssertInt(TUK_Pushed, cUndo.KeepState(szText.Text(), 4, MAX_SIZE));
	AssertInt(TUK_Pushed, TestTextUndoType(&cUndo, &szText, 'e'));
	AssertInt(TUK_Merged, TestTextUndoType(&cUndo, &szText, 'f'));
	AssertString("abcd", cUndo.GetLoadText(cUndo.FindUndo(), &uiCaret, &uiAnchor));
	AssertSize(4, uiCaret);
	cUndo.Loading(cUndo.FindUndo());
	cUndo.Loaded(4);
	AssertString("abcd", cUndo.GetLoadText(cUndo.FindUndo(), &uiCaret, &uiAnchor));
	cUndo.Loading(cUndo.FindUndo());
	cUndo.Loaded(4);
	AssertString("ab", cUndo.GetLoadText(cUndo.FindUndo(), &uiCaret, &uiAnchor));
	AssertSize(2, uiCaret);

	//Kept after an undo, at the typing's state, it drops what could be redone, as an edit does.
	AssertSize(2, cUndo.FindRedo());
	AssertInt(TUK_Pushed, cUndo.KeepState((char*)"abcd", 4, MAX_SIZE));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindRedo());
	AssertSize(2, TestTextUndoCountUndos(&cUndo));

	//An edit being made when a state is kept is dropped, and the state's caret before is the caret it is given.
	szText.Set("ab");
	cUndo.Clear(szText.Text(), 2, MAX_SIZE);
	cUndo.BeginEdit(0, 1);
	cUndo.Typed('x', 0);
	AssertTrue(cUndo.IsEditStarted());
	AssertInt(TUK_Pushed, cUndo.KeepState(szText.Text(), 2, MAX_SIZE));
	AssertFalse(cUndo.IsEditStarted());
	cUndo.GetLoadText(cUndo.FindUndo(), &uiCaret, &uiAnchor);
	AssertSize(2, uiCaret);
	AssertSize(MAX_SIZE, uiAnchor);

	//While a state loads nothing is kept.
	cUndo.Loading(cUndo.FindUndo());
	AssertInt(TUK_None, cUndo.KeepState(szText.Text(), 2, MAX_SIZE));
	cUndo.Loaded(2);
	AssertSize(1, cUndo.FindRedo());

	//The history keeps no more of them than of edits: the oldest go.
	cUndo.Clear(szText.Text(), 2, MAX_SIZE);
	uiFirst = cUndo.GetCurrentId();
	for (i = 0; i < UNDO_STACK_MAXIMUM + 5; i++)
	{
		AssertInt(TUK_Pushed, cUndo.KeepState(szText.Text(), 2, MAX_SIZE));
	}
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cUndo.FindId(uiFirst));
	AssertSize(UNDO_STACK_MAXIMUM - 1, TestTextUndoCountUndos(&cUndo));

	szText.Kill();
	cUndo.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextUndo(void)
{
	BeginTests();

	TestTextUndoTyping();
	TestTextUndoLoad();
	TestTextUndoDifference();
	TestTextUndoPlaces();
	TestTextUndoKeepState();

	TestStatistics();
}

