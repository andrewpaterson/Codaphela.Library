#include "BaseLib/GlobalMemory.h"
#include "BaseLib/UndoStack.h"
#include "BaseLib/UndoLog.h"
#include "BaseLib/ArrayElementNotFound.h"
#include "BaseLib/ArrayChars.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// Every snapshot's state is the one pushed, whichever is current: the
// newest kept whole, the others made back from it through their
// differences.
//
//////////////////////////////////////////////////////////////////////////
static void AssertUndoStates(CUndoStack* pcStack, CArrayChars* paszStates)
{
	size	i;

	AssertSize(paszStates->NumElements(), pcStack->NumSnapshots());
	for (i = 0; i < paszStates->NumElements(); i++)
	{
		AssertString(paszStates->GetText(i), pcStack->Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KeepUndoStates(CArrayChars* paszStates, size uiNumStates)
{
	while (paszStates->NumElements() > uiNumStates)
	{
		paszStates->RemoveTail();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Pushed states come back whole, at the start, in the middle and at the
// end of a text, growing and shrinking; undo and redo find them; a push
// after undoing drops what could be redone; and the current state can be
// replaced (typing a word) with a new id.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoStackStates(void)
{
	CUndoStack	cStack;
	CArrayChars	aszStates;
	size		uiId;
	size		auiMarks[UNDO_STACK_MARKS] = { 1, 2, 3, 4 };

	cStack.Init();
	aszStates.Init();
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cStack.FindUndo(false));
	AssertSize(0, cStack.GetCurrentId());

	aszStates.Add("Hello world");
	cStack.Push((char*)"Hello world", false);
	aszStates.Add("Hello, big world");
	cStack.Push((char*)"Hello, big world", false, auiMarks);
	aszStates.Add("Hello, big world!");
	cStack.Push((char*)"Hello, big world!", false);
	aszStates.Add("Oh, big world!");
	cStack.Push((char*)"Oh, big world!", false);
	aszStates.Add("");
	cStack.Push((char*)"", false);
	aszStates.Add("Again");
	cStack.Push((char*)"Again", false);
	AssertUndoStates(&cStack, &aszStates);
	AssertSize(5, cStack.GetCurrent());
	AssertSize(2, cStack.GetMarks(1)[1]);
	AssertSize(4, cStack.GetMarks(1)[3]);
	AssertSize(0, cStack.GetMarks(2)[0]);

	//Undo, redo.
	AssertSize(4, cStack.FindUndo(false));
	cStack.MoveTo(2);
	AssertString("Hello, big world!", cStack.Get(cStack.GetCurrent()));
	AssertSize(3, cStack.FindRedo(false));
	AssertSize(1, cStack.FindUndo(false));

	//A push after undoing drops what could be redone; the states before are still there.
	uiId = cStack.GetCurrentId();
	KeepUndoStates(&aszStates, 3);
	aszStates.Add("Hello, big wide world!");
	cStack.Push((char*)"Hello, big wide world!", false);
	AssertUndoStates(&cStack, &aszStates);
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cStack.FindRedo(false));
	AssertSize(2, cStack.FindId(uiId));

	//Replaced, the current state has a new id and the one before it still comes back.
	uiId = cStack.GetCurrentId();
	KeepUndoStates(&aszStates, 3);
	aszStates.Add("Hello, big wide wonderful world!");
	cStack.ReplaceCurrent((char*)"Hello, big wide wonderful world!");
	AssertUndoStates(&cStack, &aszStates);
	AssertFalse(uiId == cStack.GetCurrentId());
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cStack.FindId(uiId));

	//Replaced after undoing: the later ones go.
	cStack.MoveTo(1);
	KeepUndoStates(&aszStates, 1);
	aszStates.Add("Hello, small world");
	cStack.ReplaceCurrent((char*)"Hello, small world", auiMarks);
	AssertUndoStates(&cStack, &aszStates);
	AssertSize(1, cStack.GetCurrent());
	AssertSize(3, cStack.GetMarks(1)[2]);

	cStack.Clear();
	AssertSize(0, cStack.NumSnapshots());
	aszStates.Kill();
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest snapshots go past the maximum and the rest still come back
// whole.  Undo skips changes that were only to the selection.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoStackMaximum(void)
{
	CUndoStack	cStack;
	CArrayChars	aszStates;
	CChars		sz;
	size		i;

	cStack.Init(5);
	aszStates.Init();
	sz.Init();
	for (i = 0; i < 9; i++)
	{
		sz.Append((int)i);
		cStack.Push(sz.Text(), false);
		aszStates.Add(sz.Text());
	}
	for (i = 0; i < 4; i++)
	{
		aszStates.Remove((size)0);
	}
	AssertUndoStates(&cStack, &aszStates);
	AssertSize(4, cStack.GetCurrent());
	sz.Kill();

	cStack.Push((char*)"a", false);
	cStack.Push((char*)"a", true);
	cStack.Push((char*)"a", true);
	AssertSize(1, cStack.FindUndo(false));
	AssertSize(3, cStack.FindUndo(true));

	aszStates.Kill();
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Many more states than the maximum, so the snapshots' queue moves its
// live snapshots down several times: the states kept are still the
// newest, undo finds them, and a push after undoing drops what could be
// redone from a queue whose front isn't at its start.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoStackMaximumMany(void)
{
	CUndoStack	cStack;
	CArrayChars	aszStates;
	CChars		sz;
	size		i;

	cStack.Init(5);
	aszStates.Init();
	sz.Init();
	for (i = 0; i < 40; i++)
	{
		sz.Append((char)('a' + (i % 26)));
		cStack.Push(sz.Text(), false);
		aszStates.Add(sz.Text());
	}
	while (aszStates.NumElements() > 5)
	{
		aszStates.Remove((size)0);
	}
	AssertUndoStates(&cStack, &aszStates);
	AssertSize(4, cStack.GetCurrent());

	//Back two, then a new state: the two that could be redone go.
	cStack.MoveTo(cStack.FindUndo(false));
	cStack.MoveTo(cStack.FindUndo(false));
	AssertSize(2, cStack.GetCurrent());
	cStack.Push("new", false);
	KeepUndoStates(&aszStates, 3);
	aszStates.Add("new");
	AssertUndoStates(&cStack, &aszStates);
	AssertSize(3, cStack.GetCurrent());

	sz.Kill();
	aszStates.Kill();
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The edits of two documents, a and b, undone and redone across both in
// the order they were made, and a group of edits to both undone as one.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogAcrossDocuments(void)
{
	CUndoLog	cLog;
	size		uiGroup;

	cLog.Init();
	AssertSize(MAX_SIZE, cLog.FindUndoGroup());
	AssertSize(MAX_SIZE, cLog.FindRedoGroup());

	//a 0->1, b 0->1, a 1->2 merged into a 1->3, then a and b reloaded together: a 3->4, b 1->2.
	cLog.Kept("a", 0, 1);
	cLog.Kept("b", 0, 1);
	cLog.Kept("a", 1, 2);
	cLog.Merged("a", 2, 3);
	cLog.BeginGroup();
	cLog.Kept("a", 3, 4);
	cLog.BeginGroup();
	cLog.Kept("b", 1, 2);
	cLog.EndGroup();
	cLog.EndGroup();
	AssertSize(5, cLog.NumSteps());
	AssertSize(3, cLog.Get(2)->uiIdAfter);
	AssertSize(cLog.Get(3)->uiGroup, cLog.Get(4)->uiGroup);
	AssertTrue(cLog.Get(2)->uiGroup != cLog.Get(3)->uiGroup);

	//The newest group is the reload: both its steps.
	uiGroup = cLog.FindUndoGroup();
	AssertSize(cLog.Get(4)->uiGroup, uiGroup);
	cLog.MarkUndone(4);
	cLog.MarkUndone(3);
	AssertTrue(cLog.IsUndone(3));
	AssertSize(uiGroup, cLog.FindRedoGroup());
	AssertSize(cLog.Get(2)->uiGroup, cLog.FindUndoGroup());

	//b's own undo of its first edit: the log is told, then redo across both finds it first.
	AssertSize(cLog.Get(1)->uiGroup, cLog.Undone("b", 1, 0));
	AssertTrue(cLog.IsUndone(1));
	AssertSize(cLog.Get(1)->uiGroup, cLog.FindRedoGroup());
	AssertSize(MAX_SIZE, cLog.Undone("b", 1, 0));
	AssertSize(cLog.Get(1)->uiGroup, cLog.Redone("b", 0, 1));
	AssertFalse(cLog.IsUndone(1));
	AssertSize(uiGroup, cLog.FindRedoGroup());

	//A new edit of a drops a's undone step; b's undone step of the group is still there.
	cLog.Kept("a", 3, 5);
	AssertSize(5, cLog.NumSteps());
	AssertString("b", cLog.Get(3)->szDocument.Text());
	AssertTrue(cLog.IsUndone(3));
	AssertString("a", cLog.Get(4)->szDocument.Text());
	AssertSize(5, cLog.Get(4)->uiIdAfter);
	AssertFalse(cLog.IsUndone(4));

	//Closing b forgets its steps.
	cLog.RemoveDocument("b");
	AssertSize(3, cLog.NumSteps());
	AssertSize(MAX_SIZE, cLog.FindRedoGroup());
	AssertSize(cLog.Get(2)->uiGroup, cLog.FindUndoGroup());

	cLog.Clear();
	AssertSize(0, cLog.NumSteps());
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A document renamed (its file was) keeps its steps under its new name:
// its own undo finds them by it, and the other documents' are left as
// they were.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogRenameDocument(void)
{
	CUndoLog	cLog;
	size		uiGroup;

	cLog.Init();
	cLog.Kept("a.h", 0, 1);
	cLog.BeginGroup();
	cLog.Kept("b.cpp", 0, 1);
	cLog.Kept("a.h", 1, 2);
	cLog.EndGroup();
	uiGroup = cLog.Get(1)->uiGroup;

	cLog.RenameDocument("a.h", "c.h");
	AssertSize(3, cLog.NumSteps());
	AssertString("c.h", cLog.Get(0)->szDocument.Text());
	AssertString("b.cpp", cLog.Get(1)->szDocument.Text());
	AssertString("c.h", cLog.Get(2)->szDocument.Text());
	AssertSize(uiGroup, cLog.Get(2)->uiGroup);
	AssertSize(MAX_SIZE, cLog.Undone("a.h", 2, 1));
	AssertSize(uiGroup, cLog.Undone("c.h", 2, 1));

	//A name nothing has changes nothing.
	cLog.RenameDocument("d.h", "e.h");
	AssertString("b.cpp", cLog.Get(1)->szDocument.Text());
	AssertString("c.h", cLog.Get(0)->szDocument.Text());
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A rename is a step of its own in the group it was made in (Rename
// File's #include edits and its renames are one group).  It isn't an
// edit: its document's own undo doesn't find it, RenameDocument and
// RemoveDocument leave it, and a new step of either name drops it once
// it is undone.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogRenamed(void)
{
	CUndoLog	cLog;
	size		uiGroup;

	cLog.Init();
	cLog.BeginGroup();
	cLog.Kept("User.cpp", 0, 1);
	cLog.Kept("Engine.cpp", 0, 1);
	cLog.Renamed("Engine.h", "CPPEngine.h");
	cLog.RenameDocument("Engine.cpp", "CPPEngine.cpp");
	cLog.Renamed("Engine.cpp", "CPPEngine.cpp");
	cLog.EndGroup();

	AssertSize(4, cLog.NumSteps());
	uiGroup = cLog.Get(0)->uiGroup;
	AssertSize(uiGroup, cLog.Get(3)->uiGroup);
	AssertSize(uiGroup, cLog.FindUndoGroup());
	AssertFalse(cLog.IsRename(1));
	AssertString("CPPEngine.cpp", cLog.Get(1)->szDocument.Text());
	AssertTrue(cLog.IsRename(2));
	AssertString("Engine.h", cLog.Get(2)->szDocument.Text());
	AssertString("CPPEngine.h", cLog.Get(2)->szRenamed.Text());
	AssertTrue(cLog.IsRename(3));
	AssertString("Engine.cpp", cLog.Get(3)->szDocument.Text());

	//Undone, newest first: each rename renamed back, then the edits.
	cLog.MarkUndone(3);
	cLog.RenameDocument("CPPEngine.cpp", "Engine.cpp");
	cLog.MarkUndone(2);
	AssertString("Engine.cpp", cLog.Get(1)->szDocument.Text());
	AssertString("Engine.cpp", cLog.Get(3)->szDocument.Text());
	AssertSize(uiGroup, cLog.Undone("Engine.cpp", 1, 0));
	AssertSize(uiGroup, cLog.Undone("User.cpp", 1, 0));
	AssertSize(uiGroup, cLog.FindRedoGroup());
	AssertSize(MAX_SIZE, cLog.FindUndoGroup());

	//A rename's ids aren't an edit's.
	AssertSize(MAX_SIZE, cLog.Undone("Engine.h", 0, 0));

	//Closing a document keeps its renames.
	cLog.RemoveDocument("Engine.h");
	AssertSize(4, cLog.NumSteps());

	//A new edit of Engine.h: its undone rename can't be redone.
	cLog.Kept("Engine.h", 0, 1);
	AssertSize(4, cLog.NumSteps());
	AssertFalse(cLog.IsRename(3));
	AssertString("Engine.h", cLog.Get(3)->szDocument.Text());
	AssertString("Engine.cpp", cLog.Get(2)->szDocument.Text());
	AssertTrue(cLog.IsRename(2));

	cLog.Clear();
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A document made is a step in the group of the edits made with it: it
// isn't an edit (its ids find nothing), it is undone and redone with its
// group, and it stays when its document is closed, its edits going.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogCreated(void)
{
	CUndoLog	cLog;
	size		uiGroup;

	cLog.Init();
	cLog.BeginGroup();
	cLog.Created("Keg.h", "Drum.h");
	cLog.Kept("Drum.h", 0, 1);
	cLog.Kept("Keg.h", 0, 1);
	cLog.EndGroup();

	AssertSize(3, cLog.NumSteps());
	uiGroup = cLog.Get(0)->uiGroup;
	AssertSize(uiGroup, cLog.Get(2)->uiGroup);
	AssertTrue(cLog.IsCreated(0));
	AssertFalse(cLog.IsRename(0));
	AssertFalse(cLog.IsCreated(1));
	AssertString("Keg.h", cLog.Get(0)->szDocument.Text());
	AssertString("Drum.h", cLog.Get(0)->szRenamed.Text());
	AssertString("", cLog.Get(0)->szContent.Text());
	AssertSize(MAX_SIZE, cLog.Undone("Keg.h", 0, 0));

	//Undone, newest first; the document is closed when it is taken away, and its making stays to be redone.
	AssertSize(uiGroup, cLog.Undone("Keg.h", 1, 0));
	AssertSize(uiGroup, cLog.Undone("Drum.h", 1, 0));
	cLog.Get(0)->szContent.Set("class CKeg {};\n");
	cLog.MarkUndone(0);
	cLog.RemoveDocument("Keg.h");
	AssertSize(2, cLog.NumSteps());
	AssertTrue(cLog.IsCreated(0));
	AssertTrue(cLog.IsUndone(0));
	AssertString("class CKeg {};\n", cLog.Get(0)->szContent.Text());
	AssertSize(uiGroup, cLog.FindRedoGroup());
	AssertSize(MAX_SIZE, cLog.FindUndoGroup());

	cLog.MarkRedone(0);
	AssertSize(uiGroup, cLog.Redone("Drum.h", 0, 1));
	AssertSize(uiGroup, cLog.FindUndoGroup());
	cLog.Kill();

	//A document taken away: its edits are forgotten, and its step has its text to make it again with.
	cLog.Init();
	cLog.Kept("Keg.h", 0, 1);
	cLog.BeginGroup();
	cLog.Kept("Main.cpp", 0, 1);
	cLog.Deleted("Keg.h", "Drum.h", "class CKeg {};\n");
	cLog.EndGroup();
	AssertSize(2, cLog.NumSteps());
	AssertString("Main.cpp", cLog.Get(0)->szDocument.Text());
	AssertTrue(cLog.IsDeleted(1));
	AssertFalse(cLog.IsCreated(1));
	AssertString("Keg.h", cLog.Get(1)->szDocument.Text());
	AssertString("Drum.h", cLog.Get(1)->szRenamed.Text());
	AssertString("class CKeg {};\n", cLog.Get(1)->szContent.Text());
	uiGroup = cLog.Get(1)->uiGroup;
	AssertSize(uiGroup, cLog.FindUndoGroup());
	cLog.MarkUndone(1);
	AssertSize(uiGroup, cLog.Undone("Main.cpp", 1, 0));
	cLog.RemoveDocument("Keg.h");
	AssertSize(2, cLog.NumSteps());
	AssertSize(uiGroup, cLog.FindRedoGroup());
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Past the maximum the oldest steps are dropped.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogMaximum(void)
{
	CUndoLog	cLog;
	size		i;

	cLog.Init(3);
	for (i = 0; i < 5; i++)
	{
		cLog.Kept("a", i, i + 1);
	}
	AssertSize(3, cLog.NumSteps());
	AssertSize(2, cLog.Get(0)->uiIdBefore);
	AssertSize(5, cLog.Get(2)->uiIdAfter);
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A maximum of 0 is taken as 1: a stack has a current state, and a log the
// step just added.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoMaximumOfNone(void)
{
	CUndoLog	cLog;
	CUndoStack	cStack;

	cLog.Init(0);
	cLog.Renamed("a", "b");
	AssertSize(1, cLog.NumSteps());
	AssertTrue(cLog.IsRename(0));
	cLog.Created("c", "b");
	AssertSize(1, cLog.NumSteps());
	AssertTrue(cLog.IsCreated(0));
	cLog.Kill();

	cStack.Init(0);
	cStack.Push("one", false);
	cStack.Push("two", false);
	AssertSize(1, cStack.NumSnapshots());
	AssertSize(0, cStack.GetCurrent());
	AssertString("two", cStack.Get(0));
	AssertSize(ARRAY_ELEMENT_NOT_FOUND, cStack.FindUndo(true));
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A string from Get can be pushed, whichever state is the current one.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoStackPushItsOwn(void)
{
	CUndoStack	cStack;

	cStack.Init();
	cStack.Push("one", false);
	cStack.Push("two", false);
	cStack.Push("three", false);
	cStack.MoveTo(1);
	cStack.Push(cStack.Get(0), false);
	AssertSize(3, cStack.NumSnapshots());
	AssertString("one", cStack.Get(2));
	AssertString("two", cStack.Get(1));
	AssertString("one", cStack.Get(0));
	cStack.Push(cStack.Get(2), false);
	AssertString("one", cStack.Get(3));

	cStack.MoveTo(1);
	AssertString("two", cStack.Get(1));
	cStack.ReplaceCurrent(cStack.Get(0));
	AssertSize(2, cStack.NumSnapshots());
	AssertString("one", cStack.Get(1));
	AssertString("one", cStack.Get(0));
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An undo or a redo over several states marks each step of it.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogSeveralStates(void)
{
	CUndoLog	cLog;

	cLog.Init();
	cLog.Kept("a", 1, 2);
	cLog.Kept("b", 7, 8);
	cLog.Kept("a", 2, 3);
	cLog.Kept("a", 3, 4);

	//One that doesn't lead there marks nothing.
	AssertSize(MAX_SIZE, cLog.Undone("a", 4, 9));
	AssertFalse(cLog.IsUndone(3));

	AssertSize(cLog.Get(0)->uiGroup, cLog.Undone("a", 4, 1));
	AssertTrue(cLog.IsUndone(0));
	AssertFalse(cLog.IsUndone(1));
	AssertTrue(cLog.IsUndone(2));
	AssertTrue(cLog.IsUndone(3));
	AssertSize(cLog.Get(0)->uiGroup, cLog.FindRedoGroup());

	AssertSize(cLog.Get(2)->uiGroup, cLog.Redone("a", 1, 3));
	AssertFalse(cLog.IsUndone(0));
	AssertFalse(cLog.IsUndone(2));
	AssertTrue(cLog.IsUndone(3));
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Taking a document away drops what was undone of it: a rename or a making of it can't be redone.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogDeletedUndone(void)
{
	CUndoLog	cLog;

	cLog.Init();
	cLog.Renamed("a", "b");
	cLog.MarkUndone(0);
	AssertSize(0, cLog.FindRedoGroup());
	cLog.Deleted("a", "", "text");
	AssertSize(MAX_SIZE, cLog.FindRedoGroup());
	AssertSize(1, cLog.NumSteps());
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit merged into one the log no longer has isn't logged: there is no state to undo it to.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoLogMergedDropped(void)
{
	CUndoLog	cLog;

	cLog.Init(1);
	cLog.Kept("a", 0, 1);
	cLog.Kept("b", 0, 1);
	cLog.Merged("a", 1, 2);
	AssertSize(1, cLog.NumSteps());
	AssertString("b", cLog.Get(0)->szDocument.Text());
	cLog.Kill();
}


//A stack and a log whose next number can be set, to be near the last.
class CTestNumberedStack : public CUndoStack
{
public:
	void	SetNextId(size uiNextId)	{ muiNextId = uiNextId; }
};


class CTestNumberedLog : public CUndoLog
{
public:
	void	SetNextGroup(size uiNextGroup)	{ muiNextGroup = uiNextGroup; }
};


//////////////////////////////////////////////////////////////////////////
//
// Ids and groups that have counted all of a size start again, leaving out the
// numbers that mean none.
//
//////////////////////////////////////////////////////////////////////////
void TestUndoNumbersComeRound(void)
{
	CTestNumberedStack	cStack;
	CTestNumberedLog	cLog;

	cStack.Init();
	cStack.Push("a", false);
	AssertSize(1, cStack.GetCurrentId());
	cStack.SetNextId(MAX_SIZE);
	cStack.Push("b", false);
	AssertSize(MAX_SIZE, cStack.GetCurrentId());
	cStack.Push("c", false);
	AssertSize(1, cStack.GetCurrentId());
	cStack.Kill();

	cLog.Init();
	cLog.SetNextGroup(MAX_SIZE - 1);
	cLog.Kept("A", 1, 2);
	AssertSize(MAX_SIZE - 1, cLog.Get(0)->uiGroup);
	cLog.BeginGroup();
	cLog.Kept("A", 2, 3);
	cLog.EndGroup();
	AssertSize(0, cLog.Get(1)->uiGroup);
	AssertSize(0, cLog.FindUndoGroup());
	cLog.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUndoStack(void)
{
	BeginTests();

	TestUndoStackStates();
	TestUndoStackMaximum();
	TestUndoStackMaximumMany();
	TestUndoLogAcrossDocuments();
	TestUndoLogRenameDocument();
	TestUndoLogRenamed();
	TestUndoLogCreated();
	TestUndoLogMaximum();
	TestUndoMaximumOfNone();
	TestUndoStackPushItsOwn();
	TestUndoLogSeveralStates();
	TestUndoLogDeletedUndone();
	TestUndoLogMergedDropped();
	TestUndoNumbersComeRound();

	TestStatistics();
}

