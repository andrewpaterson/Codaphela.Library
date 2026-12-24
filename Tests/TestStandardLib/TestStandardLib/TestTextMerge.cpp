#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StdRandom.h"
#include "StandardLib/TextMergeProducer.h"
#include "TestLib/Assert.h"
#include "TestLib/TextEditingTest.h"


#define TEST_TEXT_MERGE_NO_PAUSE	0x7FFFFFFF	//Typing never pauses long enough to start a new edit.


//A merge, and a text of rows the edits it gives are made in, as a view's text area would make them.
struct SMergeTest
{
	CTextMergeProducer	cProducer;
	CTextMerge			cMerge;
	CTextMergeEdit		cEdit;
	CTextRows			cResult;

	void	Init(const char* szLeft, const char* szBase, const char* szRight);
	void	Kill(void);
	bool	Take(lsize uiChange, ETextMergeSide eSide);
	bool	ResolveUsing(lsize uiChange, ETextMergeSide eSide);
	bool	ResolveSimple(lsize uiChange);
	void	TakeNonConflicting(bool bLeft, bool bRight);
	void	AssertChanges(const char* szExpected, size iLine);
	void	AssertResult(const char* szExpected, size iLine);
};

#define AssertMergeChanges(e, t)	(t).AssertChanges(e, (size)__LINE__)
#define AssertMergeResult(e, t)		(t).AssertResult(e, (size)__LINE__)


//////////////////////////////////////////////////////////////////////////
//
// The merge's changes as it prints them.
//
//////////////////////////////////////////////////////////////////////////
static void AssertMergePrint(CTextMerge* pcMerge, const char* szExpected, size iLine)
{
	CChars	sz;

	sz.Init();
	pcMerge->Print(&sz);
	Validate(PrivateAssertString(szExpected, sz.Text(), true, NULL, iLine, __FILE__));
	sz.Kill();
}

//////////////////////////////////////////////////////////////////////////
//
// The changed blocks between two texts' rows, each as its rows of the
// first text and its rows of the second.
//
//////////////////////////////////////////////////////////////////////////
static void AssertRowBlocksAt(const char* szExpected, const char* szText1, const char* szText2, size iLine)
{
	CTextComparison	cComparison;
	CTextRows		cRows1;
	CTextRows		cRows2;
	CArrayDiffRange	acBlocks;
	SDiffRange*		psBlock;
	CChars			sz;
	lsize			uiBlock;

	cComparison.Init(TDW_Default, TDH_Words);
	cRows1.Init(szText1);
	cRows2.Init(szText2);
	acBlocks.Init();
	cComparison.CompareRows(&cRows1, &cRows2, &acBlocks);

	sz.Init();
	for (uiBlock = 0; uiBlock < acBlocks.NumElements(); uiBlock++)
	{
		psBlock = acBlocks.Get(uiBlock);
		sz.Append((uint64)psBlock->uiStart1)->Append('-')->Append((uint64)psBlock->uiEnd1)->Append(' ');
		sz.Append((uint64)psBlock->uiStart2)->Append('-')->Append((uint64)psBlock->uiEnd2)->Append("; ");
	}
	Validate(PrivateAssertString(szExpected, sz.Text(), true, NULL, iLine, __FILE__));
	sz.Kill();

	acBlocks.Kill();
	cRows2.Kill();
	cRows1.Kill();
	cComparison.Kill();
}

#define AssertRowBlocks(e, t1, t2)	AssertRowBlocksAt(e, t1, t2, (size)__LINE__)


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeTest::Init(const char* szLeft, const char* szBase, const char* szRight)
{
	cProducer.Init();
	cMerge.Init();
	cProducer.Produce(&cMerge, szLeft, szBase, szRight);
	cEdit.Init();
	cResult.Init(szBase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeTest::Kill(void)
{
	cResult.Kill();
	cEdit.Kill();
	cMerge.Kill();
	cProducer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SMergeTest::Take(lsize uiChange, ETextMergeSide eSide)
{
	if (!cMerge.Take(uiChange, eSide, &cEdit))
	{
		return false;
	}
	cEdit.Apply(&cResult);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SMergeTest::ResolveUsing(lsize uiChange, ETextMergeSide eSide)
{
	if (!cMerge.ResolveUsing(uiChange, eSide, &cEdit))
	{
		return false;
	}
	cEdit.Apply(&cResult);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SMergeTest::ResolveSimple(lsize uiChange)
{
	if (!cMerge.ResolveSimple(uiChange, &cEdit))
	{
		return false;
	}
	cEdit.Apply(&cResult);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeTest::TakeNonConflicting(bool bLeft, bool bRight)
{
	lsize			uiChange;
	ETextMergeSide	eSide;

	uiChange = 0;
	while (cMerge.FindNonConflicting(uiChange, bLeft, bRight, &uiChange, &eSide))
	{
		Take(uiChange, eSide);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeTest::AssertChanges(const char* szExpected, size iLine)
{
	AssertMergePrint(&cMerge, szExpected, iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The result's text, and that the merge has as many rows for it.
//
//////////////////////////////////////////////////////////////////////////
void SMergeTest::AssertResult(const char* szExpected, size iLine)
{
	Validate(PrivateAssertString(szExpected, cResult.Text(), true, NULL, iLine, __FILE__));
	Validate(PrivateAssertLSize(cResult.NumRows(), cMerge.NumResultRows(), NULL, iLine, __FILE__));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextRows(void)
{
	CTextRows	cRows;
	CLargeChars	sz;

	//An empty text is one empty row.
	cRows.Init();
	AssertLSize(1, cRows.NumRows());
	AssertLSize(0, cRows.GetRowLength(0));
	cRows.Kill();

	//A row has no line feed, a carriage return is its row's, and a last line feed is followed by an empty row.
	cRows.Init("a\r\nbb\n\nccc\n");
	AssertLSize(5, cRows.NumRows());
	AssertLSize(2, cRows.GetRowLength(0));
	AssertLSize(3, cRows.GetRowStart(1));
	AssertLSize(5, cRows.GetRowEnd(1));
	AssertLSize(0, cRows.GetRowLength(2));
	AssertLSize(3, cRows.GetRowLength(3));
	AssertLSize(11, cRows.GetRowStart(4));
	AssertLSize(0, cRows.GetRowLength(4));
	AssertTrue(cRows.RowsEqual(2, 3, &cRows, 4, 5));
	AssertFalse(cRows.RowsEqual(0, 1, &cRows, 1, 2));
	AssertFalse(cRows.RowsEqual(2, 3, &cRows, 3, 5));
	sz.Init();
	cRows.AppendRows(&sz, 1, 4);
	AssertString("bb\n\nccc", sz.Text());
	sz.ReInit();
	cRows.AppendRows(&sz, 0, 5);
	AssertString("a\r\nbb\n\nccc\n", sz.Text());
	sz.Kill();

	//Rows replaced by rows, by more, and by none: in the middle, at the start and at the end.
	cRows.Set("a\nb\nc", 5);
	cRows.ReplaceRows(1, 2, "X\nY", 3, 2);
	AssertString("a\nX\nY\nc", cRows.Text());
	AssertLSize(4, cRows.NumRows());
	cRows.ReplaceRows(1, 3, NULL, 0, 0);
	AssertString("a\nc", cRows.Text());
	cRows.ReplaceRows(0, 1, NULL, 0, 0);
	AssertString("c", cRows.Text());
	cRows.ReplaceRows(0, 0, "a\nb", 3, 2);
	AssertString("a\nb\nc", cRows.Text());
	cRows.ReplaceRows(2, 3, NULL, 0, 0);
	AssertString("a\nb", cRows.Text());
	cRows.ReplaceRows(2, 2, "c\n", 2, 2);
	AssertString("a\nb\nc\n", cRows.Text());
	AssertLSize(4, cRows.NumRows());
	cRows.ReplaceRows(1, 1, "", 0, 1);
	AssertString("a\n\nb\nc\n", cRows.Text());

	//Every row replaced by none leaves one empty row; no rows by none is nothing.
	cRows.ReplaceRows(0, 5, NULL, 0, 0);
	AssertString("", cRows.Text());
	AssertLSize(1, cRows.NumRows());
	cRows.ReplaceRows(0, 0, NULL, 0, 0);
	AssertLSize(1, cRows.NumRows());
	cRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeChanges(void)
{
	SMergeTest	cTest;

	//Nothing changed.
	cTest.Init("a\nb", "a\nb", "a\nb");
	AssertMergeChanges("", cTest);
	AssertLSize(0, cTest.cMerge.NumChanges());
	AssertLSize(2, cTest.cMerge.NumResultRows());
	cTest.Kill();

	//A change on one side.
	cTest.Init("a\nB\nc", "a\nb\nc", "a\nb\nc");
	AssertMergeChanges("change base 1-2; left 1-2 modified waiting; right 1-2 unchanged; result 1-2\n", cTest);
	AssertLSize(0, cTest.cMerge.NumConflicts());
	AssertLSize(1, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//Rows put in by one side and taken out by the other, apart.
	cTest.Init("a\nb\nc\ne", "a\nb\nc\nd\ne", "a\nN\nM\nb\nc\nd\ne");
	AssertMergeChanges("change base 1-1; left 1-1 unchanged; right 1-3 inserted waiting; result 1-1\n"
		"change base 3-4; left 3-3 deleted waiting; right 5-6 unchanged; result 3-4\n", cTest);
	cTest.Kill();

	//The same change on both.
	cTest.Init("a\nB\nc", "a\nb\nc", "a\nB\nc");
	AssertMergeChanges("same base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	AssertLSize(0, cTest.cMerge.NumConflicts());
	cTest.Kill();

	//A conflict.
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nc");
	AssertMergeChanges("conflict base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	AssertLSize(1, cTest.cMerge.NumConflicts());
	AssertLSize(1, cTest.cMerge.NumUnresolvedConflicts());
	cTest.Kill();

	//Blocks that touch are one change, a conflict; with a row between them they are two.
	cTest.Init("a\nB\nc\nd", "a\nb\nc\nd", "a\nb\nC\nd");
	AssertMergeChanges("conflict base 1-3; left 1-3 modified waiting; right 1-3 modified waiting; result 1-3\n", cTest);
	cTest.Kill();
	cTest.Init("a\nB\nc\nd\ne", "a\nb\nc\nd\ne", "a\nb\nc\nD\ne");
	AssertMergeChanges("change base 1-2; left 1-2 modified waiting; right 1-2 unchanged; result 1-2\n"
		"change base 3-4; left 3-4 unchanged; right 3-4 modified waiting; result 3-4\n", cTest);
	cTest.Kill();

	//Rows put in after a row the other side changed touch it.
	cTest.Init("a\nB\nc", "a\nb\nc", "a\nb\nN\nc");
	AssertMergeChanges("conflict base 1-2; left 1-2 modified waiting; right 1-3 modified waiting; result 1-2\n", cTest);
	cTest.Kill();

	//An insertion at the same row by both.
	cTest.Init("a\nX\nb", "a\nb", "a\nY\nb");
	AssertMergeChanges("conflict base 1-1; left 1-2 inserted waiting; right 1-2 inserted waiting; result 1-1\n", cTest);
	cTest.Kill();

	//A deletion against a modification.
	cTest.Init("a\nc", "a\nb\nc", "a\nB\nc");
	AssertMergeChanges("conflict base 1-2; left 1-1 deleted waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	cTest.Kill();

	//No base: the empty text's one row is what both changed.
	cTest.Init("x", "", "y");
	AssertMergeChanges("conflict base 0-1; left 0-1 modified waiting; right 0-1 modified waiting; result 0-1\n", cTest);
	cTest.Kill();

	//A side that is empty (the file deleted) against a change.
	cTest.Init("", "a\nb", "a\nB");
	AssertMergeChanges("conflict base 0-2; left 0-1 modified waiting; right 0-2 modified waiting; result 0-2\n", cTest);
	cTest.Kill();

	//Empty texts.
	cTest.Init("", "", "");
	AssertMergeChanges("", cTest);
	AssertLSize(1, cTest.cMerge.NumResultRows());
	cTest.Kill();
	cTest.Init("a", "", "");
	AssertMergeChanges("change base 0-1; left 0-1 modified waiting; right 0-1 unchanged; result 0-1\n", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeRowEnds(void)
{
	SMergeTest	cTest;

	//A last line feed lost by one side is a change of the row that lost it, with the empty row after it.
	cTest.Init("a\nb", "a\nb\n", "a\nb\n");
	AssertMergeChanges("change base 1-3; left 1-2 modified waiting; right 1-3 unchanged; result 1-3\n", cTest);
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\nb", cTest);
	cTest.Kill();

	//One gained by a side, against the last row changed by the other: they touch.
	cTest.Init("a\nb\n", "a\nb", "a\nB");
	AssertMergeChanges("conflict base 1-2; left 1-3 modified waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	cTest.Kill();

	//Line endings changed by one side change every row but the empty last one.
	cTest.Init("a\r\nb\r\n", "a\nb\n", "a\nb\n");
	AssertMergeChanges("change base 0-2; left 0-2 modified waiting; right 0-2 unchanged; result 0-2\n", cTest);
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\r\nb\r\n", cTest);
	cTest.Kill();

	//Against a row changed by the other side that is all a conflict.
	cTest.Init("a\r\nb\r\nc\r\n", "a\nb\nc\n", "a\nB\nc\n");
	AssertMergeChanges("conflict base 0-3; left 0-3 modified waiting; right 0-3 modified waiting; result 0-3\n", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeSame(void)
{
	SMergeTest	cTest;

	//The same row put in by both among rows like it is one change, at the end of them, and is taken once.
	cTest.Init("x\nx\nx\ny", "x\nx\ny", "x\nx\nx\ny");
	AssertMergeChanges("same base 2-2; left 2-3 inserted waiting; right 2-3 inserted waiting; result 2-2\n", cTest);
	AssertTrue(cTest.Take(0, TMS_Right));
	AssertMergeChanges("same base 2-2; left 2-3 inserted taken; right 2-3 inserted taken; result 2-3\n", cTest);
	AssertMergeResult("x\nx\nx\ny", cTest);
	AssertFalse(cTest.Take(0, TMS_Left));
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//A row put in by one side among rows like it, and rows that end with one like it by the other, are put in at the
	//same place: the row both put in is a change both made, and what is left is a conflict one side has no rows of.
	cTest.Init("}\na\n}\n}\nb", "}\na\n}\nb", "}\na\n}\nN\n}\nb");
	AssertMergeChanges("conflict base 3-3; left 3-3 deleted waiting; right 3-4 inserted waiting; result 3-3\n"
		"same base 3-3; left 3-4 inserted waiting; right 4-5 inserted waiting; result 3-3\n", cTest);
	cTest.Kill();

	//A conflict is narrowed by the rows its sides begin and end with alike, which are changes both made.
	cTest.Init("a\nP\nL\nQ\nc", "a\nb\nc", "a\nP\nR\nQ\nc");
	AssertMergeChanges("same base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n"
		"conflict base 2-2; left 2-3 inserted waiting; right 2-3 inserted waiting; result 2-2\n"
		"same base 2-2; left 3-4 inserted waiting; right 3-4 inserted waiting; result 2-2\n", cTest);
	AssertLSize(1, cTest.cMerge.NumConflicts());

	//The last taken first, the changes before it stay where they are.
	AssertTrue(cTest.Take(2, TMS_Left));
	AssertMergeResult("a\nb\nQ\nc", cTest);
	AssertTrue(cTest.Take(1, TMS_Left));
	AssertTrue(cTest.Take(1, TMS_Right));
	AssertTrue(cTest.Take(0, TMS_Right));
	AssertMergeResult("a\nP\nL\nR\nQ\nc", cTest);
	AssertMergeChanges("same base 1-2; left 1-2 modified taken; right 1-2 modified taken; result 1-2\n"
		"conflict base 2-2; left 2-3 inserted taken; right 2-3 inserted taken; result 2-4\n"
		"same base 2-2; left 3-4 inserted taken; right 3-4 inserted taken; result 4-5\n", cTest);
	cTest.Kill();

	//One side's rows being the other's first rows, the conflict that is left has a side with no rows.
	cTest.Init("a\nX\nc", "a\nb\nc", "a\nX\nY\nc");
	AssertMergeChanges("same base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n"
		"conflict base 2-2; left 2-2 deleted waiting; right 2-3 inserted waiting; result 2-2\n", cTest);
	cTest.Kill();

	//Rows both have alike that are the base's rows too are no change.
	cTest.Init("a\nX\nc\nd", "a\nb\nc\nd", "a\nb\nc\nN\nd");
	AssertMergeChanges("change base 1-2; left 1-2 modified waiting; right 1-2 unchanged; result 1-2\n"
		"change base 3-3; left 3-3 unchanged; right 3-4 inserted waiting; result 3-3\n", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeTake(void)
{
	SMergeTest	cTest;

	//A change taken: its rows in the result are the side's, and the changes after it move.
	cTest.Init("a\nB\nBB\nc\nd\ne", "a\nb\nc\nd\ne", "a\nb\nc\nd\nE");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\nB\nBB\nc\nd\ne", cTest);
	AssertMergeChanges("change base 1-2; left 1-3 modified taken; right 1-2 unchanged; result 1-3\n"
		"change base 4-5; left 5-6 unchanged; right 4-5 modified waiting; result 5-6\n", cTest);
	AssertLSize(1, cTest.cMerge.NumUnresolved());

	//A side that didn't change it can't be taken or ignored, and one taken can't be again.
	AssertFalse(cTest.Take(0, TMS_Right));
	AssertFalse(cTest.Take(0, TMS_Left));
	AssertFalse(cTest.cMerge.Ignore(0, TMS_Left));
	AssertFalse(cTest.cMerge.Ignore(1, TMS_Left));
	AssertTrue(cTest.Take(1, TMS_Right));
	AssertMergeResult("a\nB\nBB\nc\nd\nE", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//A conflict's sides taken one after the other are both kept, the second after the first.
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nRR\nc");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\nL\nc", cTest);
	AssertLSize(1, cTest.cMerge.NumUnresolved());
	AssertTrue(cTest.Take(0, TMS_Right));
	AssertMergeResult("a\nL\nR\nRR\nc", cTest);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified taken; right 1-3 modified taken; result 1-4\n", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	AssertFalse(cTest.Take(0, TMS_Left));
	AssertFalse(cTest.Take(0, TMS_Right));
	cTest.Kill();
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nRR\nc");
	AssertTrue(cTest.Take(0, TMS_Right));
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\nR\nRR\nL\nc", cTest);
	cTest.Kill();

	//A side with no rows taken after the other puts nothing in.
	cTest.Init("a\nc", "a\nb\nc", "a\nB\nc");
	AssertTrue(cTest.Take(0, TMS_Right));
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertTrue(cTest.cEdit.IsNothing());
	AssertMergeResult("a\nB\nc", cTest);
	cTest.Kill();

	//A conflict's side ignored resolves only that side; the other taken then has the rows to itself.
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nc");
	AssertTrue(cTest.cMerge.Ignore(0, TMS_Left));
	AssertMergeResult("a\nb\nc", cTest);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified ignored; right 1-2 modified waiting; result 1-2\n", cTest);
	AssertLSize(1, cTest.cMerge.NumUnresolved());
	AssertFalse(cTest.cMerge.Ignore(0, TMS_Left));
	AssertFalse(cTest.Take(0, TMS_Left));
	AssertTrue(cTest.Take(0, TMS_Right));
	AssertMergeResult("a\nR\nc", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//Both ignored, the base's rows stay.
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nc");
	AssertTrue(cTest.cMerge.Ignore(0, TMS_Left));
	AssertTrue(cTest.cMerge.Ignore(0, TMS_Right));
	AssertMergeResult("a\nb\nc", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//A change that isn't a conflict ignored is resolved; one both made is ignored for both.
	cTest.Init("a\nB\nc\nd\nE", "a\nb\nc\nd\ne", "a\nb\nc\nd\nE");
	AssertTrue(cTest.cMerge.Ignore(0, TMS_Left));
	AssertTrue(cTest.cMerge.Ignore(1, TMS_Right));
	AssertMergeChanges("change base 1-2; left 1-2 modified ignored; right 1-2 unchanged; result 1-2\n"
		"same base 4-5; left 4-5 modified ignored; right 4-5 modified ignored; result 4-5\n", cTest);
	AssertMergeResult("a\nb\nc\nd\ne", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//Resolving using a side takes it and ignores the other; using a side taken already only ignores the other.
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nc");
	AssertTrue(cTest.ResolveUsing(0, TMS_Right));
	AssertMergeResult("a\nR\nc", cTest);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified ignored; right 1-2 modified taken; result 1-2\n", cTest);
	AssertFalse(cTest.ResolveUsing(0, TMS_Left));
	cTest.Kill();
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nc");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertTrue(cTest.ResolveUsing(0, TMS_Left));
	AssertTrue(cTest.cEdit.IsNothing());
	AssertMergeResult("a\nL\nc", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//Every row replaced by none leaves the result one empty row.
	cTest.Init("", "a", "a");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeNonConflicting(void)
{
	SMergeTest		cTest;
	lsize			uiChange;
	ETextMergeSide	eSide;

	//Left changes the first row, both the third alike, right the fifth, and the seventh is a conflict.
	cTest.Init("A\nb\nC\nd\ne\nf\nL", "a\nb\nc\nd\ne\nf\ng", "a\nb\nC\nd\nE\nf\nR");
	AssertLSize(4, cTest.cMerge.NumChanges());
	AssertTrue(cTest.cMerge.FindNonConflicting(0, false, true, &uiChange, &eSide));
	AssertLSize(1, uiChange);
	AssertTrue(eSide == TMS_Right);
	AssertTrue(cTest.cMerge.FindNonConflicting(0, true, false, &uiChange, &eSide));
	AssertLSize(0, uiChange);
	AssertTrue(eSide == TMS_Left);
	AssertFalse(cTest.cMerge.FindNonConflicting(3, true, true, &uiChange, &eSide));

	//From the left: its own and the one both made.
	cTest.TakeNonConflicting(true, false);
	AssertMergeResult("A\nb\nC\nd\ne\nf\ng", cTest);
	AssertLSize(2, cTest.cMerge.NumUnresolved());

	//From the right: what is left of them.
	cTest.TakeNonConflicting(false, true);
	AssertMergeResult("A\nb\nC\nd\nE\nf\ng", cTest);
	AssertLSize(1, cTest.cMerge.NumUnresolved());
	AssertLSize(1, cTest.cMerge.NumUnresolvedConflicts());
	cTest.Kill();

	//From both.
	cTest.Init("A\nb\nC\nd\ne\nf\nL", "a\nb\nc\nd\ne\nf\ng", "a\nb\nC\nd\nE\nf\nR");
	cTest.TakeNonConflicting(true, true);
	AssertMergeResult("A\nb\nC\nd\nE\nf\ng", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Rows compared in two steps: the important rows, then the rows between
// each two of those that were matched.
//
//////////////////////////////////////////////////////////////////////////
void TestTextCompareRows(void)
{
	CTextComparison	cComparison;
	CTextRows		cRows1;
	CTextRows		cRows2;
	CArrayDiffRange	acBlocks;

	//A row is important with more than three bytes that aren't whitespace, a carriage return being whitespace.
	AssertFalse(IsImportantTextRow("", 0, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertFalse(IsImportantTextRow("\t}", 2, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertFalse(IsImportantTextRow("};\r", 3, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertFalse(IsImportantTextRow(" a b c ", 7, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertTrue(IsImportantTextRow("abcd", 4, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertTrue(IsImportantTextRow(" a b c d\r", 9, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertFalse(IsImportantTextRow("abcd", 3, TEXT_COMPARISON_UNIMPORTANT_CHARS));
	AssertFalse(IsImportantTextRow(" \t\r", 3, 0));
	AssertTrue(IsImportantTextRow(" } ", 3, 0));

	//The same texts are no block, with important rows or with none.
	AssertRowBlocks("", "value = 1;\n}\n", "value = 1;\n}\n");
	AssertRowBlocks("", "a\n\nb", "a\n\nb");
	AssertRowBlocks("", "", "");

	//The one important row is matched, though matching the three braces would match more rows: the braces before it
	//were taken out and those after it put in.
	AssertRowBlocks("0-3 0-0; 4-4 1-4; ", "}\n}\n}\nvalue = 1;\n", "value = 1;\n}\n}\n}\n");

	//With no important row every row is compared at once, and the braces are matched.
	AssertRowBlocks("0-0 0-1; 3-4 4-4; ", "}\n}\n}\nv=1\n", "v=1\n}\n}\n}\n");

	//Blank rows and braces are matched only between the same important rows: the second function's aren't matched
	//with the first's, which is gone.
	AssertRowBlocks("0-5 0-0; ", "void First(void)\n{\n\tone();\n}\n\nvoid Second(void)\n{\n}\n", "void Second(void)\n{\n}\n");
	AssertRowBlocks("0-0 0-5; ", "void Second(void)\n{\n}\n", "void First(void)\n{\n\tone();\n}\n\nvoid Second(void)\n{\n}\n");

	//The rows before the first important row matched, and after the last.
	AssertRowBlocks("0-2 0-1; ", "{\n\nfirst();\nsecond();\n", "}\nfirst();\nsecond();\n");
	AssertRowBlocks("1-1 1-2; ", "first();\n}\n", "first();\n{\n}\n");
	AssertRowBlocks("0-1 0-0; 2-2 1-2; ", "\nfirst();\n", "first();\n\n");

	//Every row important.
	AssertRowBlocks("1-2 1-1; ", "alpha();\nbeta();\ngamma();", "alpha();\ngamma();");
	AssertRowBlocks("0-0 0-1; 1-2 2-3; ", "alpha();\nbeta();\ngamma();", "first();\nalpha();\ndelta();\ngamma();");

	//Important rows no match was found for are compared with the rows between the matched ones around them, and the
	//rows that aren't important among them are matched.
	AssertRowBlocks("1-2 1-2; ", "start();\nbefore();\n{\n}\nend();\n", "start();\nafter();\n{\n}\nend();\n");
	AssertRowBlocks("1-2 1-3; 3-4 4-4; ", "start();\nbefore();\n{\n}\nend();\n", "start();\nafter();\nmore();\n{\nend();\n");

	//An important row that is its text's last matches only another's last row.
	AssertRowBlocks("0-1 0-2; ", "value = 1;", "value = 1;\n");
	AssertRowBlocks("0-2 0-2; ", "tail();\nvalue = 1;", "value = 1;\ntail();");
	AssertRowBlocks("0-1 0-0; ", "tail();\nvalue = 1;", "value = 1;");

	//Important rows alike: as many are matched as there are in both.
	AssertRowBlocks("2-3 2-2; ", "count++;\ncount++;\ncount++;\n", "count++;\ncount++;\n");

	//A carriage return is part of its row.
	AssertRowBlocks("0-1 0-1; ", "value = 1;\r\n}\n", "value = 1;\n}\n");

	//Blocks are added after those already in the list.
	cComparison.Init(TDW_Default, TDH_Words);
	cRows1.Init("first();\n}\n");
	cRows2.Init("first();\n{\n}\n");
	acBlocks.Init();
	cComparison.CompareRows(&cRows1, &cRows2, &acBlocks);
	cComparison.CompareRows(&cRows2, &cRows1, &acBlocks);
	AssertLSize(2, acBlocks.NumElements());
	AssertLSize(1, acBlocks.Get(0)->uiStart1);
	AssertLSize(1, acBlocks.Get(0)->uiEnd1);
	AssertLSize(2, acBlocks.Get(0)->uiEnd2);
	AssertLSize(1, acBlocks.Get(1)->uiStart1);
	AssertLSize(2, acBlocks.Get(1)->uiEnd1);
	AssertLSize(1, acBlocks.Get(1)->uiEnd2);
	acBlocks.Kill();
	cRows2.Kill();
	cRows1.Kill();
	cComparison.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Merges that every row compared at once got wrong.
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeImportantRows(void)
{
	SMergeTest	cTest;

	//The left put a function in before Close and took Beta out, and the right put a blank row in Close.  Compared all
	//at once, the left's new function is matched with Close's and Beta's braces and blank rows, so its changes are
	//everywhere and one touches the right's (git merge-file finds a conflict too).  With the important rows first they
	//are the two changes the left made, and the right's is apart from both.
	cTest.Init(
		"void Save(void)\n"
		"{\n"
		"\tLog(\"done\");\n"
		"}\n"
		"\n"
		"void Delta(void)\n"
		"{\n"
		"\ty--;\n"
		"\tx = 0;\n"
		"\tif (p)\n"
		"\t{\n"
		"\t\tClose(file);\n"
		"\t\tp = Alloc(8);\n"
		"\t\tsize = Length(sz);\n"
		"\t}\n"
		"\telse\n"
		"\t{\n"
		"\t\tFree(p);\n"
		"\t}\n"
		"\ty = x + 2;\n"
		"}\n"
		"\n"
		"void Close(void)\n"
		"{\n"
		"\tAdd(index, size);\n"
		"\tmask |= bit;\n"
		"\n"
		"}\n"
		"\n",
		"void Save(void)\n"
		"{\n"
		"\tLog(\"done\");\n"
		"}\n"
		"\n"
		"void Close(void)\n"
		"{\n"
		"\tAdd(index, size);\n"
		"\tmask |= bit;\n"
		"\n"
		"}\n"
		"\n"
		"void Beta(void)\n"
		"{\n"
		"\tx = 1;\n"
		"\tx = 1;\n"
		"\tp = Alloc(8);\n"
		"\tAdd(index, size);\n"
		"}\n"
		"\n"
		"\n",
		"void Save(void)\n"
		"{\n"
		"\tLog(\"done\");\n"
		"}\n"
		"\n"
		"void Close(void)\n"
		"{\n"
		"\n"
		"\tAdd(index, size);\n"
		"\tmask |= bit;\n"
		"\n"
		"}\n"
		"\n"
		"void Beta(void)\n"
		"{\n"
		"\tx = 1;\n"
		"\tx = 1;\n"
		"\tp = Alloc(8);\n"
		"\tAdd(index, size);\n"
		"}\n"
		"\n"
		"\n");
	AssertMergeChanges("change base 5-5; left 5-22 inserted waiting; right 5-5 unchanged; result 5-5\n"
		"change base 7-7; left 24-24 unchanged; right 7-8 inserted waiting; result 7-7\n"
		"change base 12-21; left 29-29 deleted waiting; right 13-22 unchanged; result 12-21\n", cTest);
	cTest.TakeNonConflicting(true, true);
	AssertMergeResult(
		"void Save(void)\n"
		"{\n"
		"\tLog(\"done\");\n"
		"}\n"
		"\n"
		"void Delta(void)\n"
		"{\n"
		"\ty--;\n"
		"\tx = 0;\n"
		"\tif (p)\n"
		"\t{\n"
		"\t\tClose(file);\n"
		"\t\tp = Alloc(8);\n"
		"\t\tsize = Length(sz);\n"
		"\t}\n"
		"\telse\n"
		"\t{\n"
		"\t\tFree(p);\n"
		"\t}\n"
		"\ty = x + 2;\n"
		"}\n"
		"\n"
		"void Close(void)\n"
		"{\n"
		"\n"
		"\tAdd(index, size);\n"
		"\tmask |= bit;\n"
		"\n"
		"}\n"
		"\n", cTest);
	cTest.Kill();

	//Each side changed a statement of its own function: the braces and the blank row between the two are no change.
	cTest.Init("void One(void)\n{\n\tleft();\n}\n\nvoid Two(void)\n{\n\ttwo();\n}\n",
		"void One(void)\n{\n\tone();\n}\n\nvoid Two(void)\n{\n\ttwo();\n}\n",
		"void One(void)\n{\n\tone();\n}\n\nvoid Two(void)\n{\n\tright();\n}\n");
	AssertMergeChanges("change base 2-3; left 2-3 modified waiting; right 2-3 unchanged; result 2-3\n"
		"change base 7-8; left 7-8 unchanged; right 7-8 modified waiting; result 7-8\n", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block that could be at several places is put beside a blank row.
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeBounded(void)
{
	SMergeTest	cTest;

	//The right put a function in before one that starts as it does, and the left took a statement out of that one.
	//As far down as it could go, the right's block would be the end of its function and the start of the next, with
	//the left's change beside it: a conflict (as git merge-file finds).  It is the function, with the blank row after
	//it, and the left's change is apart.
	cTest.Init("void Save(void)\n{\n\tp = Alloc(8);\n}\n\nvoid Load(void)\n{\n\tcount++;\n}\n",
		"void Save(void)\n{\n\tCall(x);\n\tp = Alloc(8);\n}\n\nvoid Load(void)\n{\n\tcount++;\n}\n",
		"void Save(void)\n{\n\tx = 1;\n\ttotal += y;\n}\n\nvoid Save(void)\n{\n\tCall(x);\n\tp = Alloc(8);\n}\n\nvoid Load(void)\n{\n\tcount++;\n}\n");
	AssertMergeChanges("change base 0-0; left 0-0 unchanged; right 0-6 inserted waiting; result 0-0\n"
		"change base 2-3; left 2-2 deleted waiting; right 8-9 unchanged; result 2-3\n", cTest);
	cTest.TakeNonConflicting(true, true);
	AssertMergeResult("void Save(void)\n{\n\tx = 1;\n\ttotal += y;\n}\n\nvoid Save(void)\n{\n\tp = Alloc(8);\n}\n\nvoid Load(void)\n{\n\tcount++;\n}\n", cTest);
	cTest.Kill();

	//A function taken out before one like it: the function and the blank row after it.
	cTest.Init("void Save(void)\n{\n\tCall(x);\n}\n",
		"void Save(void)\n{\n\tx = 1;\n}\n\nvoid Save(void)\n{\n\tCall(x);\n}\n",
		"void Save(void)\n{\n\tx = 1;\n}\n\nvoid Save(void)\n{\n\tCall(x);\n}\n");
	AssertMergeChanges("change base 0-5; left 0-0 deleted waiting; right 0-5 unchanged; result 0-5\n", cTest);
	cTest.Kill();

	//Both put the same function in there: one change, both made.
	cTest.Init("void Save(void)\n{\n\tx = 1;\n}\n\nvoid Save(void)\n{\n\tCall(x);\n}\n",
		"void Save(void)\n{\n\tCall(x);\n}\n",
		"void Save(void)\n{\n\tx = 1;\n}\n\nvoid Save(void)\n{\n\tCall(x);\n}\n");
	AssertMergeChanges("same base 0-0; left 0-5 inserted waiting; right 0-5 inserted waiting; result 0-0\n", cTest);
	cTest.Kill();

	//With no blank row a block could reach, one beside a row that isn't important: the closing brace ends the block.
	cTest.Init("if (first)\n{\n\tcall();\n}\nif (second)\n{\n\tcall();\n}\nend();\n",
		"if (first)\n{\n\tcall();\n}\nend();\n",
		"if (first)\n{\n\tcall();\n}\nend();\n");
	AssertMergeChanges("change base 4-4; left 4-8 inserted waiting; right 4-4 unchanged; result 4-4\n", cTest);
	cTest.Kill();

	//A blank row in the block itself, when none is beside any place it could be.
	cTest.Init("first();\nsame();\n\nsecond();\nsame();\nthird();\n",
		"first();\nsame();\nthird();\n",
		"first();\nsame();\nthird();\n");
	AssertMergeChanges("change base 2-2; left 2-5 inserted waiting; right 2-2 unchanged; result 2-2\n", cTest);
	cTest.Kill();

	//Rows alike with nothing to choose a place by: as far down as the block can go.
	cTest.Init("same();\nsame();\nsame();\nend();\n", "same();\nsame();\nend();\n", "same();\nsame();\nend();\n");
	AssertMergeChanges("change base 2-2; left 2-3 inserted waiting; right 2-2 unchanged; result 2-2\n", cTest);
	cTest.Kill();

	//A block isn't moved up to touch the one before it, though the brace is there: a row is left between them.
	cTest.Init("same();\nother();\n", "}\nsame();\nsame();\nother();\n", "}\nsame();\nsame();\nother();\n");
	AssertMergeChanges("change base 0-1; left 0-0 deleted waiting; right 0-1 unchanged; result 0-1\n"
		"change base 2-3; left 1-1 deleted waiting; right 2-3 unchanged; result 2-3\n", cTest);
	cTest.Kill();

	//With no block before it, it goes up to be after the brace.
	cTest.Init("}\nsame();\nother();\n", "}\nsame();\nsame();\nother();\n", "}\nsame();\nsame();\nother();\n");
	AssertMergeChanges("change base 1-2; left 1-1 deleted waiting; right 1-2 unchanged; result 1-2\n", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Random texts of a few kinds of row, two of them important: every
// change resolved using one side gives that side's text, and the changes
// are in order, apart, and with the same rows between them in all three
// texts.
//
//////////////////////////////////////////////////////////////////////////
static const char*	gaszMergeTestRows[] = { "a", "b", "c", "", "x\r", "{", "}", "value = 1;", "\tcall(a, b);\r" };


static void AppendRandomRows(CRandom* pcRandom, CChars* pszText, const char* szFrom)
{
	CTextRows			cFrom;
	lsize				uiRow;
	bool				bFirst;
	int32				iWhat;

	cFrom.Init(szFrom);
	bFirst = true;
	for (uiRow = 0; uiRow <= cFrom.NumRows(); uiRow++)
	{
		//Rows put in before this one (or after the last), then this row kept, changed or left out.
		iWhat = pcRandom->Next(0, 12);
		while (iWhat < 2)
		{
			pszText->Append(bFirst ? "" : "\n")->Append(gaszMergeTestRows[pcRandom->Next(0, 8)]);
			bFirst = false;
			iWhat = pcRandom->Next(0, 12);
		}
		if ((uiRow < cFrom.NumRows()) && (iWhat != 2))
		{
			pszText->Append(bFirst ? "" : "\n");
			bFirst = false;
			if (iWhat == 3)
			{
				pszText->Append(gaszMergeTestRows[pcRandom->Next(0, 8)]);
			}
			else
			{
				pszText->Append(cFrom.GetRow(uiRow), (size)cFrom.GetRowLength(uiRow));
			}
		}
	}
	cFrom.Kill();
}


static void AssertMergeSide(const char* szLeft, const char* szBase, const char* szRight, ETextMergeSide eSide)
{
	SMergeTest			cTest;
	lsize				uiChange;
	STextMergeChange*	psChange;
	lsize				auiAfter[TEXT_MERGE_TEXTS];
	lsize				uiText;
	bool				bApart;
	bool				bBetween;

	cTest.Init(szLeft, szBase, szRight);
	memset(auiAfter, 0, sizeof(auiAfter));
	bApart = true;
	bBetween = true;
	for (uiChange = 0; uiChange < cTest.cMerge.NumChanges(); uiChange++)
	{
		psChange = cTest.cMerge.GetChange(uiChange);
		for (uiText = 0; uiText < TEXT_MERGE_TEXTS; uiText++)
		{
			bApart &= (psChange->auiStart[uiText] >= auiAfter[uiText]) && (psChange->auiEnd[uiText] >= psChange->auiStart[uiText]);
		}
		bBetween &= cTest.cMerge.GetText(TMT_Base)->RowsEqual(auiAfter[TMT_Base], psChange->auiStart[TMT_Base], cTest.cMerge.GetText(TMT_Left), auiAfter[TMT_Left], psChange->auiStart[TMT_Left]);
		bBetween &= cTest.cMerge.GetText(TMT_Base)->RowsEqual(auiAfter[TMT_Base], psChange->auiStart[TMT_Base], cTest.cMerge.GetText(TMT_Right), auiAfter[TMT_Right], psChange->auiStart[TMT_Right]);
		memcpy(auiAfter, psChange->auiEnd, sizeof(auiAfter));
	}
	bBetween &= cTest.cMerge.GetText(TMT_Base)->RowsEqual(auiAfter[TMT_Base], cTest.cMerge.GetText(TMT_Base)->NumRows(), cTest.cMerge.GetText(TMT_Left), auiAfter[TMT_Left], cTest.cMerge.GetText(TMT_Left)->NumRows());
	bBetween &= cTest.cMerge.GetText(TMT_Base)->RowsEqual(auiAfter[TMT_Base], cTest.cMerge.GetText(TMT_Base)->NumRows(), cTest.cMerge.GetText(TMT_Right), auiAfter[TMT_Right], cTest.cMerge.GetText(TMT_Right)->NumRows());
	AssertTrue(bApart);
	AssertTrue(bBetween);

	for (uiChange = 0; uiChange < cTest.cMerge.NumChanges(); uiChange++)
	{
		cTest.ResolveUsing(uiChange, eSide);
	}
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	AssertString((eSide == TMS_Left) ? szLeft : szRight, cTest.cResult.Text());
	AssertLSize(cTest.cResult.NumRows(), cTest.cMerge.NumResultRows());
	cTest.Kill();
}


void TestTextMergeRandom(void)
{
	CRandom	cRandom;
	CChars	szBase;
	CChars	szLeft;
	CChars	szRight;
	int32	iTest;

	cRandom.Init(4321);
	for (iTest = 0; iTest < 300; iTest++)
	{
		szBase.Init();
		AppendRandomRows(&cRandom, &szBase, "a\nb\nc\nb\n}\n}\na\n");
		szLeft.Init();
		AppendRandomRows(&cRandom, &szLeft, szBase.Text());
		szRight.Init();
		AppendRandomRows(&cRandom, &szRight, szBase.Text());

		AssertMergeSide(szLeft.Text(), szBase.Text(), szRight.Text(), TMS_Left);
		AssertMergeSide(szLeft.Text(), szBase.Text(), szRight.Text(), TMS_Right);

		szRight.Kill();
		szLeft.Kill();
		szBase.Kill();
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Texts git merge-file merges with no conflict (made by it, 2.43): there
// is no conflict here either, and every change taken gives its output,
// byte for byte.  Where rows alike let a change be found in more than one
// place, git and this merge can choose differently, and one then finds a
// conflict the other doesn't; such texts aren't among them (those this
// merge is meant to do better with are TestTextMergeImportantRows' and
// TestTextMergeBounded's).
//
//////////////////////////////////////////////////////////////////////////
struct SMergeCase
{
	const char*	szLeft;
	const char*	szBase;
	const char*	szRight;
	const char*	szMerged;
};

static SMergeCase	gasMergeCases[] =
{
	{ "}\r\n", "}\n", "}\n", "}\r\n" },
	{ "", "", "", "" },
	{ "e\ne\nx\n", "e\ne\nx\n", "e\nx\nx\nc\nN\n", "e\nx\nx\nc\nN\n" },
	{ "a\nd\nc\nx\n{\n}\nb\nd\n", "a\nd\nc\nx\n{\n}\nb\nd\n", "a\nd\nc\nx\n{\n}\nb\nd\n", "a\nd\nc\nx\n{\n}\nb\nd\n" },
	{ "x\n{\n\nx\n}\nb\nc\ne\n", "x\n{\n\nx\n}\nb\nc\ne\n", "x\n{\n\nS\n}\nb\nc\ne", "x\n{\n\nS\n}\nb\nc\ne" },
	{ "d\ne\n{\n", "d\ne\n{\n", "d\ne\n{\n", "d\ne\n{\n" },
	{ "}\nd\nb\n\ne\n\nS\nS\nx\n", "}\nd\nb\n\ne\n\nx\nx\nx\n", "}\nd\n}\nb\n\ne\n\nx\nx\nx\nb\nb\n", "}\nd\n}\nb\n\ne\n\nS\nS\nx\nb\nb\n" },
	{ "d\nb\n\nb\nd\n\na\nd\n", "d\nb\n\n\na\nd", "d\nb\n\n\na\nd\n", "d\nb\n\nb\nd\n\na\nd\n" },
	{ "d\nx\n\nx\ne\na\n", "d\n\nx\ne\na\n", "d\n\nx\na\n", "d\nx\n\nx\na\n" },
	{ "x\n\n}\na\n", "x\n\n}\na", "\n}\na\n", "\n}\na\n" },
	{ "e\nc\nS\nx\ne", "e\nc\n}\nx\ne\n}\n\n", "S\nN\nc\n}\nx\ne\n}\n\n", "S\nN\nc\nS\nx\ne" },
	{ "x\n}\n\n}\n{\nR\nx\n\n{\nx\na\nc\n", "x\n}\n\n}\n{\nx\nx\n\n{\nb\na\nc\n", "x\n}\n\n}\n{\nx\nx\n\n{\nb\na\nc", "x\n}\n\n}\n{\nR\nx\n\n{\nx\na\nc" },
	{ "d\nS\nx\n{\na\nd\nx\n", "d\ne\nc\nx\n{\na\nd\nx\n", "d\ne\nc\nx\n{\nx\n", "d\nS\nx\n{\nx\n" },
	{ "b\nb\na\nc\nd\nx\n\n{\n", "}\na\nc\nd\nx\n\n{\n", "}\na\nc\nd\nx\n\nS\n", "b\nb\na\nc\nd\nx\n\nS\n" },
	{ "x\nx\nx\n}\nb\nx\n", "x\nx\nx\n}\nb\nx\nd\n", "N\nx\nx\nx\n}\nb\nx\nd\n", "N\nx\nx\nx\n}\nb\nx\n" },
	{ "x\nc\n{\nx\nx\nx\na\nx\nc\nb\ne\n", "x\nc\n{\nx\nx\nx\na\nx\nc\nb\nb\ne\n", "x\nS\n{\n}\nN\nx\nx\nx\na\nx\nc\nb\nb\ne\n", "x\nS\n{\n}\nN\nx\nx\nx\na\nx\nc\nb\ne\n" },
	{ "e\nc\nx\n{\n\nc\nx\n{\n{\nb\nb\nb\na\nb\nx", "e\nc\nx\n{\nc\nx\n{\nb\nb\na\nb\nx\n", "e\nc\nx\n{\nc\nx\n{\nb\nb\na\nb\nx", "e\nc\nx\n{\n\nc\nx\n{\n{\nb\nb\nb\na\nb\nx" },
	{ "\nb\nS\n}\nc\nd\n", "\nb\nd\n}\nc\nd", "\nb\nd\n}\nc\nd\n", "\nb\nS\n}\nc\nd\n" },
	{ "{\nc\n{\ne\n{\na\nc\nb\n{", "{\nc\n{\ne\n{\nb\n{\n", "M\n{\nc\n{\ne\n\nN\n{\nb\n{\n", "M\n{\nc\n{\ne\n\nN\n{\na\nc\nb\n{" },
	{ "c\nx\ne\n\ne\n}\nc\na\nc\n", "c\nx\ne\n\ne\n}\nc\n\nb\na\nc\n", "c\nx\ne\nR\ne\n{\nx\n}\nc\n\nb\na\nc\n", "c\nx\ne\nR\ne\n{\nx\n}\nc\na\nc\n" },
	{ "x\nx\na\n\nx\nx\n}\n{\nb\n{\n\n}\n", "x\nx\na\n\nx\nx\n}\n{\nb\n{\n\n}", "x\nx\na\n\nx\nx\n}\n{\nb\n{\n\n}\n", "x\nx\na\n\nx\nx\n}\n{\nb\n{\n\n}\n" },
	{ "a\na\n}\n\na\nx\n}\ne\ne\n", "a\na\n}\n\na\nx\n}\ne\ne", "a\nS\na\n}\n\na\nx\n}\ne\ne\n", "a\nS\na\n}\n\na\nx\n}\ne\ne\n" },
	{ "x\nb\nx\n}\n{\nb\nx\n}\n{", "x\nb\nx\n}\n{\nb\nx\n}\n{\n", "x\nb\nx\nb\nc\nM\nx\n}\n{\n", "x\nb\nx\nb\nc\nM\nx\n}\n{" },
	{ "{\nx\nx\n\nx\n{\n", "{\nx\nx\n\nx\n{", "{\nR\nx\n\nb\n\nx\n{\n", "{\nR\nx\n\nb\n\nx\n{\n" },
	{ "e\n\ne\nx\nc\nd\nx\nx\na\nb\n", "e\ne\nx\nc\nd\nx\nx\na\nb", "e\ne\nx\nc\nd\nx\nx\na\nb\n", "e\n\ne\nx\nc\nd\nx\nx\na\nb\n" },
	{ "}\nx\nb\nx\na\n", "}\nx\nb\n", "}\nb\n", "}\nb\nx\na\n" },
	{ "\n\nb\n", "\n\nb", "x\n\nb", "x\n\nb\n" },
	{ "a\n\n}\n{", "a\n\n}\n{\n", "}\n{\n", "}\n{" },
	{ "x\nx\nS\na\n\nx\nb\nx\nx\nc\n}\n}\n", "x\nx\nb\na\n\nx\nb\nx\nx\nc\n}\n}\n", "x\nx\nb\na\nx\nx\nb\nx\nx\nc\n}\n}\n", "x\nx\nS\na\nx\nx\nb\nx\nx\nc\n}\n}\n" },
	{ "x\nx\n}\nx\nc\nx\n{\ne\nb\n", "x\nx\n}\nx\nx\n{\ne\nb\n", "a\nx\nx\n}\nx\nx\n{\nx\ne\nb\n", "a\nx\nx\n}\nx\nc\nx\n{\nx\ne\nb\n" },
	{ "a\n{\nx\nR\n\nb\ne\nb\nd\na\n", "a\n{\nx\nx\n\nb\ne\na\n", "a\na\n{\nx\nx\n\nb\ne\na\n", "a\na\n{\nx\nR\n\nb\ne\nb\nd\na\n" },
	{ "{\n{\nx\nc\nb\na\nx\nb\nx", "{\n{\nx\nc\nb\na\nx\n\nx\nb\nx\n", "{\n{\nx\nc\nb\nx\nM\na\nx\n\nx\nb\nx\n", "{\n{\nx\nc\nb\nx\nM\na\nx\nb\nx" },
	{ "b\na\nd\nx\na\nx\nx\n", "b\na\nd\nc\na\nx\nx\n", "b\na\nd\nc\na\nx\nd\nx\n", "b\na\nd\nx\na\nx\nd\nx\n" },
	{ "x\nx\nb\n{\nd\nd\n}\nd\n", "x\nx\nb\nd\nd\n}\nd\n}\n", "x\nx\nb\nd\nd\nx\nd\n}\n", "x\nx\nb\n{\nd\nd\nx\nd\n" },
	{ "x\nx\nb\nx\nx\n{\nd\nd\nx\nc\nc\nx\n}\ne\n", "x\nx\nx\n{\nd\nd\nx\nc\nc\nc\n}\ne\n", "x\nx\nx\n{\nd\nd\nx\nN\nc\nc\n}\ne\n", "x\nx\nb\nx\nx\n{\nd\nd\nx\nN\nc\nx\n}\ne\n" },
	{ "}\nx\n\na\n", "}\nx\n\na", "}\nx\n\na\n", "}\nx\n\na\n" },
	{ "d\n\n}\n\na\n\ne\n}\n", "d\n\na\n\ne\nb\n}\n", "R\n\na\nx\ne\nb\n}\n", "R\n\n}\n\na\nx\ne\n}\n" },
	{ "R\na\n\nb\nb\n{\nx\nd\nd\n{", "b\na\nb\n}\n\nb\nb\n{\nx\nd\nd\n{", "b\na\nb\n}\n\nb\n\nb\ne\n{\nx\nd\nd\n{\n", "R\na\n\nb\n\nb\ne\n{\nx\nd\nd\n{\n" },
	{ "{\n", "{", "{\n", "{\n" },
	{ "d\nx\n\ne\n\nd\n}\n", "d\nx\n\ne\n\nd\n}\nd\nb\n", "d\nx\n\ne\n\n}\nd\nb\n", "d\nx\n\ne\n\n}\n" },
	{ "e\n\na\n\nb\nx\n}\ne\n", "e\n\na\n\nb\nx\n}\ne", "e\n\na\n\nb\nx\n}\ne\n", "e\n\na\n\nb\nx\n}\ne\n" },
	{ "e\nS\na\ne\n}\n\ne\n\n", "e\nc\na\ne\n}\n\ne\n", "e\nc\na\ne\n}\n\ne\n\n", "e\nS\na\ne\n}\n\ne\n\n" },
	{ "e\nd\nR\nx\ne\ne\n{\na\n{\nx\na\n", "e\nd\nb\nx\ne\ne\n{\na\n{\nx\na\n", "e\nd\nb\nx\ne\nx\n{\na\n{\nd\nM\nx\na\n", "e\nd\nR\nx\ne\nx\n{\na\n{\nd\nM\nx\na\n" },
	{ "R\n}\n{\n}\nd\na\nb\ne\n\n}\ne\nc\n", "c\n}\n{\n}\nd\na\nb\ne\n\n}\ne\nc\n", "c\n}\n{\n}\nd\na\nb\ne\n\n}\ne\n", "R\n}\n{\n}\nd\na\nb\ne\n\n}\ne\n" },
	{ "x\nR\ne\nd\nc\na\na\n\nM\na\nb\n", "x\n{\ne\nd\nc\na\na\n\nb", "x\n{\ne\nN\nd\nc\na\na\n\nb", "x\nR\ne\nN\nd\nc\na\na\n\nM\na\nb\n" },
	{ "c\nb\nc\nx\nd\ne\na\nb\n", "c\nc\ne\na\nb\n", "c\nc\ne\nb\n", "c\nb\nc\nx\nd\ne\nb\n" },
	{ "x\nb\nd\nb\n}\nx\nS\n", "x\nb\nd\nb\n}\nx\ne\n\nd\n", "x\nb\nx\nb\n}\nx\ne\n\nd\n", "x\nb\nx\nb\n}\nx\nS\n" },
	{ "c\n}\n}\ne\ne\na\n\nx\nx\n\n", "c\n}\na\nx\n}\ne\ne\na\n\nx\nx\n\n", "c\n}\na\nx\n}\ne\ne\na\nx\nx\n\n", "c\n}\n}\ne\ne\na\nx\nx\n\n" },
	{ "c\nc\n{\n\n", "\nc\nc\n{\n\n", "\nc\nc\n{\n\nx\n", "c\nc\n{\n\nx\n" },
	{ "d\nd\n{\nc\na\na\ne\n", "d\nd\n{\nc\na\nd\nd\na\ne\n", "d\nd\na\n{\nN\nc\na\nd\nd\na\ne\n", "d\nd\na\n{\nN\nc\na\na\ne\n" },
	{ "}\n}\nb\nb\nb\nb\nx", "}\n}\nb\nb\nb", "}\nb\nb\nb", "}\nb\nb\nb\nb\nx" },
	{ "b\n\n", "d\nb\n\n", "d\nb\n", "b\n" },
	{ "a\nc\n}\n{\nc\nx\n}\nx\nc\n\n", "c\n}\n{\nc\nx\n}\nx\nc\n\n", "c\n}\n{\nc\nx\n}\nx\nc\n", "a\nc\n}\n{\nc\nx\n}\nx\nc\n" },
	{ "x\nc\n\nN\nc\nb\nc\n", "c\nc\nb\nc\n", "c\nc\nb\nM\na\nd\nc\nc\n", "x\nc\n\nN\nc\nb\nM\na\nd\nc\nc\n" },
	{ "c\nx\n{\na\nx\ne\nx\n}\nd\nc\n", "c\nx\n{\na\nx\ne\nx\n}\nd\nc", "c\n}\ne\nx\n{\na\nx\ne\nx\n}\nd\nc\n", "c\n}\ne\nx\n{\na\nx\ne\nx\n}\nd\nc\n" },
	{ "e\na\n}\nd\nb\n{\nb\ne\nS\nc\nx\n", "e\na\n}\nd\nb\n{\nb\ne\n}\nc\nx\n", "e\na\n}\nd\n{\nb\ne\n}\nc\nx\n", "e\na\n}\nd\n{\nb\ne\nS\nc\nx\n" },
	{ "d\na\n{\n}\n{\nc\n", "d\na\n{\n}\n{\nc\nc\n", "d\na\n{\n}\n{\nc\n", "d\na\n{\n}\n{\nc\n" },
	{ "{\n{\nx\nx\ne\nc\n\nd\n\n\na\n}\na\n\n", "{\n{\nx\nc\ne\nc\n\nd\n\n\na\n\n", "{\n{\nx\nc\ne\nc\n\nd\n\na\n\n", "{\n{\nx\nx\ne\nc\n\nd\n\na\n}\na\n\n" },
	{ "a\ne\nx\n}\nb\nc\n}\n{\n", "a\ne\nx\n}\nb\n}\n{", "a\ne\nR\n}\nb\n}\n{\n", "a\ne\nR\n}\nb\nc\n}\n{\n" },
	{ "e\na\nd\nb\ne\nc\ne\nx\ne\nb\n", "e\na\nd\nb\ne\nc\ne\nx\ne\nb", "e\nS\nd\nb\ne\nc\ne\nx\ne\nb", "e\nS\nd\nb\ne\nc\ne\nx\ne\nb\n" },
	//Functions, with rows that are important: each side changed, put in or took out functions of its own.
	{ "void Open(void)\n{\n\tcount++;\n}\n\nvoid Draw(void)\n{\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n}\n\n",
		"void Open(void)\n{\n\tcount++;\n}\n\nvoid Delta(void)\n{\n\tLog(\"done\");\n\tif (x)\n\t{\n\t\tSort(list);\n\t}\n\treturn x;\n\n}\n\nvoid Draw(void)\n{\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n}\n\n",
		"void Open(void)\n{\n\tp = Alloc(8);\n}\n\nvoid Delta(void)\n{\n\tLog(\"done\");\n\tif (x)\n\t{\n\t\tSort(list);\n\t}\n\treturn x;\n\n}\n\nvoid Draw(void)\n{\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n}\n\n",
		"void Open(void)\n{\n\tp = Alloc(8);\n}\n\nvoid Draw(void)\n{\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n}\n\n" },
	{ "void Update(void)\n{\n\tx = 0;\n\n\tx = 1;\n}\n\n\nvoid Alpha(void)\n{\n\tFree(p);\n}\n\nvoid Gamma(void)\n{\n\tAdd(index, size);\n\tFree(p);\n\tClose(file);\n}\n\nvoid Kill(void)\n{\n\tLog(\"done\");\n}\n\n",
		"void Alpha(void)\n{\n\tFree(p);\n}\n\nvoid Gamma(void)\n{\n\tAdd(index, size);\n\tFree(p);\n\tClose(file);\n}\n\nvoid Kill(void)\n{\n\tLog(\"done\");\n}\n\n",
		"void Alpha(void)\n{\n\tFree(p);\n}\n\nvoid Gamma(void)\n{\n\tcount++;\n\tAdd(index, size);\n\tFree(p);\n\tClose(file);\n}\n\nvoid Kill(void)\n{\n\tLog(\"done\");\n}\n\n",
		"void Update(void)\n{\n\tx = 0;\n\n\tx = 1;\n}\n\n\nvoid Alpha(void)\n{\n\tFree(p);\n}\n\nvoid Gamma(void)\n{\n\tcount++;\n\tAdd(index, size);\n\tFree(p);\n\tClose(file);\n}\n\nvoid Kill(void)\n{\n\tLog(\"done\");\n}\n\n" },
	{ "void Alpha(void)\n{\n\tLog(\"done\");\n\tLog(\"done\");\n\treturn x;\n\tif (flag)\n\t{\n\t\tCheck(total);\n\t}\n\n\tx = 1;\n\tCheck(total);\n}\n\nvoid Load(void)\n{\n\tmask |= bit;\n\n}\n\n\nvoid Beta(void)\n{\n\tx = 1;\n\n}\n\n",
		"void Alpha(void)\n{\n\tLog(\"done\");\n\tLog(\"done\");\n\treturn x;\n\tCheck(total);\n\n\tx = 1;\n\tCheck(total);\n}\n\nvoid Load(void)\n{\n\tmask |= bit;\n\n}\n\n\nvoid Beta(void)\n{\n\tx = 1;\n\n}\n\n",
		"void Alpha(void)\n{\n\tLog(\"done\");\n\tLog(\"done\");\n\treturn x;\n\tCheck(total);\n\n\tx = 1;\n\tCheck(total);\n}\n\n",
		"void Alpha(void)\n{\n\tLog(\"done\");\n\tLog(\"done\");\n\treturn x;\n\tif (flag)\n\t{\n\t\tCheck(total);\n\t}\n\n\tx = 1;\n\tCheck(total);\n}\n\n" },
	{ "void Kill(void)\n{\n\tCheck(total);\n}\n\n\nvoid Close(void)\n{\n\tClose(file);\n}\n\n\nvoid Open(void)\n{\n\tFree(p);\n}\n\nvoid Open(void)\n{\n\tsize = Length(sz);\n\tp = Alloc(8);\n}\n\n",
		"void Kill(void)\n{\n\tCheck(total);\n\tp = Alloc(8);\n}\n\n\nvoid Close(void)\n{\n\tClose(file);\n}\n\n\nvoid Open(void)\n{\n\tFree(p);\n}\n\nvoid Open(void)\n{\n\tsize = Length(sz);\n\tp = Alloc(8);\n}\n\n",
		"void Kill(void)\n{\n\tCheck(total);\n\tp = Alloc(8);\n}\n\n\nvoid Close(void)\n{\n\tClose(file);\n\tif (!p) return;\n}\n\n\nvoid Open(void)\n{\n\tFree(p);\n}\n\n",
		"void Kill(void)\n{\n\tCheck(total);\n}\n\n\nvoid Close(void)\n{\n\tClose(file);\n\tif (!p) return;\n}\n\n\nvoid Open(void)\n{\n\tFree(p);\n}\n\n" },
	{ "void Kill(void)\n{\n\tsize = Length(sz);\n\n\ttotal += y;\n\tindex = Find(key);\n}\n\n\nvoid Alpha(void)\n{\n\ty = x + 2;\n\n}\n\n",
		"void Kill(void)\n{\n\tsize = Length(sz);\n\n\ttotal += y;\n\tAdd(index, size);\n}\n\n\nvoid Alpha(void)\n{\n\ty = x + 2;\n\n}\n\nvoid Save(void)\n{\n\tsize = Length(sz);\n\tif (y > 1)\n\t{\n\t\tFlush();\n\t}\n}\n\n",
		"void Kill(void)\n{\n\tsize = Length(sz);\n\n\ttotal += y;\n\tAdd(index, size);\n}\n\n\nvoid Alpha(void)\n{\n\tsize = Length(sz);\n\n}\n\nvoid Save(void)\n{\n\tsize = Length(sz);\n\tif (y > 1)\n\t{\n\t\tFlush();\n\t}\n}\n\n",
		"void Kill(void)\n{\n\tsize = Length(sz);\n\n\ttotal += y;\n\tindex = Find(key);\n}\n\n\nvoid Alpha(void)\n{\n\tsize = Length(sz);\n\n}\n\n" },
	{ "void Gamma(void)\n{\n\tFree(p);\n\n}\n\nvoid Draw(void)\n{\n\tCheck(total);\n}\n\nvoid Close(void)\n{\n\tif (x)\n\t{\n\t\tsize = Length(sz);\n\t}\n\n}\n\n\nvoid Load(void)\n{\n\ty = x + 2;\n}\n\n\n",
		"void Draw(void)\n{\n\tCheck(total);\n}\n\nvoid Close(void)\n{\n\tif (x)\n\t{\n\t\tsize = Length(sz);\n\t}\n\n}\n\n\nvoid Load(void)\n{\n\tif (!p) return;\n\ty = x + 2;\n}\n\n\n",
		"void Draw(void)\n{\n\tCheck(total);\n}\n\nvoid Close(void)\n{\n\tif (x)\n\t{\n\t\tClose(file);\n\t}\n\n}\n\n\nvoid Load(void)\n{\n\tif (!p) return;\n\ty = x + 2;\n}\n\n\nvoid Save(void)\n{\n\tmask |= bit;\n\tLog(\"done\");\n\tFlush();\n}\n\n",
		"void Gamma(void)\n{\n\tFree(p);\n\n}\n\nvoid Draw(void)\n{\n\tCheck(total);\n}\n\nvoid Close(void)\n{\n\tif (x)\n\t{\n\t\tClose(file);\n\t}\n\n}\n\n\nvoid Load(void)\n{\n\ty = x + 2;\n}\n\n\nvoid Save(void)\n{\n\tmask |= bit;\n\tLog(\"done\");\n\tFlush();\n}\n\n" },
	{ "void Update(void)\n{\n\tFree(p);\n\tp = Alloc(8);\n}\n\nvoid Load(void)\n{\n\tx = 0;\n}\n\n\nvoid Load(void)\n{\n\tif (flag)\n\t{\n\t\tAdd(index, size);\n\t}\n\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n\ty--;\n\n}\n\nvoid Update(void)\n{\n\tsize = Length(sz);\n\ttotal += y;\n\tmask |= bit;\n}\n\n",
		"void Update(void)\n{\n\tFree(p);\n\tp = Alloc(8);\n}\n\nvoid Load(void)\n{\n\tx = 0;\n}\n\n\nvoid Load(void)\n{\n\tAdd(index, size);\n\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n\tSort(list);\n\n}\n\n",
		"void Load(void)\n{\n\tx = 0;\n}\n\n\nvoid Load(void)\n{\n\tAdd(index, size);\n\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n\tSort(list);\n\n}\n\n",
		"void Load(void)\n{\n\tx = 0;\n}\n\n\nvoid Load(void)\n{\n\tif (flag)\n\t{\n\t\tAdd(index, size);\n\t}\n\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n\ty--;\n\n}\n\nvoid Update(void)\n{\n\tsize = Length(sz);\n\ttotal += y;\n\tmask |= bit;\n}\n\n" },
	{ "void Close(void)\n{\n\tif (p)\n\t{\n\t\tcount++;\n\tsize = Length(sz);\n\t}\n\tif (y > 1)\n\t{\n\t\tSort(list);\n\t}\n\tx = 1;\n\tif (flag)\n\t{\n\t\tmask |= bit;\n\t}\n}\n\n\nvoid Beta(void)\n{\n\tCheck(total);\n}\n\n",
		"void Close(void)\n{\n\tif (p)\n\t{\n\t\tcount++;\n\t}\n\tif (y > 1)\n\t{\n\t\tSort(list);\n\t}\n\tx = 1;\n\tmask |= bit;\n}\n\n\nvoid Gamma(void)\n{\n\tFree(p);\n}\n\nvoid Beta(void)\n{\n\tCheck(total);\n}\n\n",
		"void Close(void)\n{\n\tif (p)\n\t{\n\t\tcount++;\n\t}\n\tif (y > 1)\n\t{\n\t\tSort(list);\n\t}\n\tx = 1;\n\tmask |= bit;\n}\n\n\nvoid Gamma(void)\n{\n\tFree(p);\n}\n\nvoid Beta(void)\n{\n\ty--;\n\ty = x + 2;\n}\n\n",
		"void Close(void)\n{\n\tif (p)\n\t{\n\t\tcount++;\n\tsize = Length(sz);\n\t}\n\tif (y > 1)\n\t{\n\t\tSort(list);\n\t}\n\tx = 1;\n\tif (flag)\n\t{\n\t\tmask |= bit;\n\t}\n}\n\n\nvoid Beta(void)\n{\n\ty--;\n\ty = x + 2;\n}\n\n" },
	{ "void Init(void)\n{\n\tindex = Find(key);\n\tSort(list);\n\treturn x;\n}\n\n\nvoid Save(void)\n{\n\tx = 1;\n}\n\n\n",
		"void Init(void)\n{\n\tFlush();\n\treturn x;\n}\n\n\nvoid Save(void)\n{\n\tFlush();\n}\n\n\nvoid Open(void)\n{\n\ty--;\n\tp = Alloc(8);\n\tx = 1;\n\treturn x;\n\tif (p)\n\t{\n\t\tFlush();\n\t\tAdd(index, size);\n\t\tx = 1;\n\t}\n}\n\n",
		"void Init(void)\n{\n\tFlush();\n\treturn x;\n}\n\n\nvoid Alpha(void)\n{\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n}\n\nvoid Save(void)\n{\n\tFlush();\n}\n\n\nvoid Open(void)\n{\n\ty--;\n\tp = Alloc(8);\n\tx = 1;\n\treturn x;\n\tif (p)\n\t{\n\t\tFlush();\n\t\tAdd(index, size);\n\t\tx = 1;\n\t}\n}\n\n",
		"void Init(void)\n{\n\tindex = Find(key);\n\tSort(list);\n\treturn x;\n}\n\n\nvoid Alpha(void)\n{\n\tif (x)\n\t{\n\t\tcount++;\n\t}\n}\n\nvoid Save(void)\n{\n\tx = 1;\n}\n\n\n" },
	{ "void Init(void)\n{\n\tcount++;\n\n}\n\n\nvoid Beta(void)\n{\n\tCall(x);\n\ty = x + 2;\n\tif (flag)\n\t{\n\t\tCall(x);\n\t}\n\tif (y > 1)\n\t{\n\t\tCall(x);\n\t}\n\tLog(\"done\");\n\ty--;\n\n\tCheck(total);\n}\n\n\n",
		"void Kill(void)\n{\n\tFree(p);\n}\n\n\nvoid Init(void)\n{\n\tcount++;\n\n}\n\n\nvoid Beta(void)\n{\n\tCall(x);\n\tCall(x);\n\tif (y > 1)\n\t{\n\t\tCall(x);\n\t}\n\tLog(\"done\");\n\ty--;\n\n\tCheck(total);\n}\n\n\n",
		"void Kill(void)\n{\n\tFree(p);\n}\n\n\nvoid Init(void)\n{\n\tcount++;\n\tif (!p) return;\n\n}\n\n\nvoid Beta(void)\n{\n\tCall(x);\n\tCall(x);\n\tif (y > 1)\n\t{\n\t\tCall(x);\n\t}\n\tLog(\"done\");\n\ty--;\n\n\tCheck(total);\n}\n\n\n",
		"void Init(void)\n{\n\tcount++;\n\tif (!p) return;\n\n}\n\n\nvoid Beta(void)\n{\n\tCall(x);\n\ty = x + 2;\n\tif (flag)\n\t{\n\t\tCall(x);\n\t}\n\tif (y > 1)\n\t{\n\t\tCall(x);\n\t}\n\tLog(\"done\");\n\ty--;\n\n\tCheck(total);\n}\n\n\n" },
	{ "void Gamma(void)\n{\n\tmask |= bit;\n\tFlush();\n\tClose(file);\n\treturn x;\n}\n\n\nvoid Gamma(void)\n{\n\ty = x + 2;\n\ttotal += y;\n\tindex = Find(key);\n\tSort(list);\n}\n\nvoid Gamma(void)\n{\n\tLog(\"done\");\n\ty--;\n\n}\n\n",
		"void Gamma(void)\n{\n\tmask |= bit;\n\tFlush();\n\tClose(file);\n\treturn x;\n}\n\n\nvoid Gamma(void)\n{\n\ty = x + 2;\n\ttotal += y;\n\tindex = Find(key);\n\tSort(list);\n}\n\nvoid Gamma(void)\n{\n\ty--;\n\n}\n\n",
		"void Gamma(void)\n{\n\ty = x + 2;\n\ttotal += y;\n\tindex = Find(key);\n\tif (!p) return;\n\ty = x + 2;\n}\n\nvoid Draw(void)\n{\n\tcount++;\n}\n\nvoid Gamma(void)\n{\n\ty--;\n\n}\n\n",
		"void Gamma(void)\n{\n\ty = x + 2;\n\ttotal += y;\n\tindex = Find(key);\n\tif (!p) return;\n\ty = x + 2;\n}\n\nvoid Draw(void)\n{\n\tcount++;\n}\n\nvoid Gamma(void)\n{\n\tLog(\"done\");\n\ty--;\n\n}\n\n" },
	{ "void Update(void)\n{\n\tif (x)\n\t{\n\t\tCheck(total);\n\t}\n\tp = Alloc(8);\n\tmask |= bit;\n}\n\n\nvoid Alpha(void)\n{\n\tif (flag)\n\t{\n\t\tcount++;\n\t}\n}\n\nvoid Update(void)\n{\n\tSort(list);\n}\n\n\n",
		"void Update(void)\n{\n\tif (x)\n\t{\n\t\tCheck(total);\n\t}\n\tp = Alloc(8);\n\tmask |= bit;\n}\n\n\nvoid Alpha(void)\n{\n\tif (!p) return;\n}\n\nvoid Update(void)\n{\n\tSort(list);\n}\n\n\n",
		"void Update(void)\n{\n\tif (x)\n\t{\n\t\tCheck(total);\n\t}\n\tp = Alloc(8);\n\tmask |= bit;\n}\n\n\nvoid Alpha(void)\n{\n\tif (!p) return;\n}\n\nvoid Update(void)\n{\n\tSort(list);\n}\n\n\nvoid Delta(void)\n{\n\tx = 0;\n\tClose(file);\n}\n\n\n",
		"void Update(void)\n{\n\tif (x)\n\t{\n\t\tCheck(total);\n\t}\n\tp = Alloc(8);\n\tmask |= bit;\n}\n\n\nvoid Alpha(void)\n{\n\tif (flag)\n\t{\n\t\tcount++;\n\t}\n}\n\nvoid Update(void)\n{\n\tSort(list);\n}\n\n\nvoid Delta(void)\n{\n\tx = 0;\n\tClose(file);\n}\n\n\n" },
};


void TestTextMergeAsGit(void)
{
	SMergeTest	cTest;
	size		uiCase;

	for (uiCase = 0; uiCase < sizeof(gasMergeCases) / sizeof(SMergeCase); uiCase++)
	{
		cTest.Init(gasMergeCases[uiCase].szLeft, gasMergeCases[uiCase].szBase, gasMergeCases[uiCase].szRight);
		AssertLSize(0, cTest.cMerge.NumConflicts());
		cTest.TakeNonConflicting(true, true);
		AssertLSize(0, cTest.cMerge.NumUnresolved());
		AssertMergeResult(gasMergeCases[uiCase].szMerged, cTest);
		cTest.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeRowsEdited(void)
{
	SMergeTest	cTest;

	//Left changed rows 2 and 3, right row 5.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 2-4\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 5-6\n", cTest);

	//Rows put in above a change move it; put in at its first row they are above it too.
	cTest.cMerge.RowsInserted(0, 1, true);
	cTest.cMerge.RowsInserted(3, 1, true);
	cTest.cMerge.RowsInserted(3, 1, false);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 5-7\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 8-9\n", cTest);
	AssertLSize(9, cTest.cMerge.NumResultRows());

	//A row of it split, and rows put in before its second row, grow it; typing in it doesn't resolve it.
	cTest.cMerge.RowsInserted(5, 1, false);
	cTest.cMerge.RowsInserted(6, 2, true);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 5-10 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 11-12\n", cTest);

	//Its last row split grows it; rows put in at the start of the row after it don't.
	cTest.cMerge.RowsInserted(9, 1, false);
	cTest.cMerge.RowsInserted(11, 1, true);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 5-11 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 13-14\n", cTest);

	//Below every change, nothing moves.
	cTest.cMerge.RowsInserted(14, 3, true);
	cTest.cMerge.RowEdited(12);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 5-11 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 13-14\n", cTest);
	AssertLSize(17, cTest.cMerge.NumResultRows());
	cTest.cMerge.RowEdited(13);
	AssertTrue(cTest.cMerge.GetChange(1)->bEdited);
	AssertLSize(2, cTest.cMerge.NumUnresolved());
	cTest.Kill();

	//Rows taken out above a change move it; one of its rows joined to the row above is one row fewer.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	cTest.cMerge.RowsRemoved(0, 1, true);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 1-3\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 4-5\n", cTest);
	cTest.cMerge.RowsRemoved(0, 1, false);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 1-2 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 3-4\n", cTest);
	AssertLSize(4, cTest.cMerge.NumResultRows());

	//Its last row taken out, it is a point; rows put in at a point go above it, and it stays a point.
	cTest.cMerge.RowsRemoved(1, 1, true);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 1-1 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 2-3\n", cTest);
	cTest.cMerge.RowsInserted(1, 2, true);
	cTest.cMerge.RowsInserted(2, 1, false);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 4-4 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 5-6\n", cTest);

	//A point taken gets the side's rows.
	AssertTrue(cTest.cMerge.Take(0, TMS_Left, &cTest.cEdit));
	AssertLSize(4, cTest.cEdit.uiStartRow);
	AssertLSize(4, cTest.cEdit.uiEndRow);
	AssertLSize(2, cTest.cEdit.uiNumRows);
	AssertMergeChanges("change base 2-4; left 2-4 modified taken; right 2-4 unchanged; result 4-6 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 7-8\n", cTest);
	cTest.Kill();

	//Rows taken out across changes: from the middle of the first one's last row to the end of the second one.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	cTest.cMerge.RowsRemoved(3, 2, false);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 2-4 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 4-4 edited\n", cTest);
	AssertLSize(4, cTest.cMerge.NumResultRows());
	cTest.Kill();

	//Whole rows from above the first to inside it.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	cTest.cMerge.RowsRemoved(1, 2, true);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 1-2 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 3-4\n", cTest);

	//Every row taken out leaves the result its one row.
	cTest.cMerge.RowsRemoved(0, 3, false);
	AssertLSize(1, cTest.cMerge.NumResultRows());
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 1-1 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 1-1 edited\n", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeSimple(void)
{
	SMergeTest	cTest;
	lsize		uiChange;
	CChars		szLong;
	CChars		szLeft;
	CChars		szRight;

	//The two ends of one row changed: both sides' words are put in, and the conflict is resolved.
	cTest.Init("x\nlong a = 1; // x\ny", "x\nint a = 1; // x\ny", "x\nint a = 1; // y\ny");
	AssertMergeChanges("conflict base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	AssertTrue(cTest.cMerge.IsSimple(0));
	AssertTrue(cTest.cMerge.FindSimple(0, &uiChange));
	AssertLSize(0, uiChange);
	AssertTrue(cTest.ResolveSimple(0));
	AssertMergeResult("x\nlong a = 1; // y\ny", cTest);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified taken; right 1-2 modified taken; result 1-2\n", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());
	AssertFalse(cTest.cMerge.IsSimple(0));
	AssertFalse(cTest.ResolveSimple(0));
	AssertFalse(cTest.cMerge.FindSimple(0, &uiChange));
	cTest.Kill();

	//The same word changed by both isn't simple, even alike with another word changed besides.
	cTest.Init("int a = 2;", "int a = 1;", "int a = 3;");
	AssertFalse(cTest.cMerge.IsSimple(0));
	AssertFalse(cTest.ResolveSimple(0));
	AssertMergeResult("int a = 1;", cTest);
	AssertMergeChanges("conflict base 0-1; left 0-1 modified waiting; right 0-1 modified waiting; result 0-1\n", cTest);
	cTest.Kill();
	cTest.Init("int a = 2; // l", "int a = 1; // x", "int a = 2; // r");
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();

	//Two changes that touch aren't simple: a word, and the character after it.
	cTest.Init("A.b", "a.b", "a,b");
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();
	cTest.Init("A.b", "a.b", "a.B");
	AssertTrue(cTest.ResolveSimple(0));
	AssertMergeResult("A.B", cTest);
	cTest.Kill();

	//Words put in at the same place by both aren't simple.
	cTest.Init("a L b", "a b", "a R b");
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();

	//A row added by one side beside a row changed by the other: the row is changed and the other added, and the
	//changes after it move.
	cTest.Init("int a = 2;\nz\ny", "int a = 1;\nz\ny", "int a = 1;\nint b;\nz\nY");
	AssertMergeChanges("conflict base 0-1; left 0-1 modified waiting; right 0-2 modified waiting; result 0-1\n"
		"change base 2-3; left 2-3 unchanged; right 3-4 modified waiting; result 2-3\n", cTest);
	AssertTrue(cTest.ResolveSimple(0));
	AssertMergeResult("int a = 2;\nint b;\nz\ny", cTest);
	AssertMergeChanges("conflict base 0-1; left 0-1 modified taken; right 0-2 modified taken; result 0-2\n"
		"change base 2-3; left 2-3 unchanged; right 3-4 modified waiting; result 3-4\n", cTest);
	cTest.Kill();

	//Two rows, one changed by each side: the rows touch, so it is a conflict, but the words don't.
	cTest.Init("A b\nc d", "a b\nc d", "a b\nc D");
	AssertMergeChanges("conflict base 0-2; left 0-2 modified waiting; right 0-2 modified waiting; result 0-2\n", cTest);
	AssertTrue(cTest.ResolveSimple(0));
	AssertMergeResult("A b\nc D", cTest);
	cTest.Kill();

	//A row taken out by one side and changed by the other isn't simple: a side with no rows changed no words.
	cTest.Init("a\nc", "a\nb x\nc", "a\nB x\nc");
	AssertMergeChanges("conflict base 1-2; left 1-1 deleted waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();

	//A conflict typed into is left alone, and so is one with a side taken or ignored.
	cTest.Init("x\nlong a = 1; // x\ny", "x\nint a = 1; // x\ny", "x\nint a = 1; // y\ny");
	cTest.cMerge.RowEdited(1);
	AssertFalse(cTest.cMerge.IsSimple(0));
	AssertFalse(cTest.cMerge.FindSimple(0, &uiChange));
	AssertFalse(cTest.ResolveSimple(0));
	AssertMergeResult("x\nint a = 1; // x\ny", cTest);
	cTest.Kill();
	cTest.Init("x\nlong a = 1; // x\ny", "x\nint a = 1; // x\ny", "x\nint a = 1; // y\ny");
	AssertTrue(cTest.cMerge.Ignore(0, TMS_Right));
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();
	cTest.Init("x\nlong a = 1; // x\ny", "x\nint a = 1; // x\ny", "x\nint a = 1; // y\ny");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();

	//Every simple conflict found in turn: the first and the third are, the second isn't, and a change that isn't a
	//conflict is passed by.
	cTest.Init("A 1\nq\nL\nq\nE 5\nq\nG", "a 1\nq\nc\nq\ne 5\nq\ng", "a 2\nq\nR\nq\ne 6\nq\ng");
	AssertLSize(4, cTest.cMerge.NumChanges());
	uiChange = 0;
	while (cTest.cMerge.FindSimple(uiChange, &uiChange))
	{
		AssertTrue(cTest.ResolveSimple(uiChange));
	}
	AssertMergeResult("A 2\nq\nc\nq\nE 6\nq\ng", cTest);
	AssertLSize(2, cTest.cMerge.NumUnresolved());
	AssertLSize(1, cTest.cMerge.NumUnresolvedConflicts());
	cTest.Kill();

	//Rows longer than the diff compares by word aren't compared.
	szLong.Init('w', TEXT_DIFF_MAX_REFINE_LENGTH);
	szLeft.Init("A ");
	szLeft.Append(szLong.Text());
	szLeft.Append(" b");
	szRight.Init("a ");
	szRight.Append(szLong.Text());
	szRight.Append(" B");
	szLong.Insert(0, "a ");
	szLong.Append(" b");
	cTest.Init(szLeft.Text(), szLong.Text(), szRight.Text());
	AssertLSize(1, cTest.cMerge.NumConflicts());
	AssertFalse(cTest.cMerge.IsSimple(0));
	cTest.Kill();
	szRight.Kill();
	szLeft.Kill();
	szLong.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A merge whose result is a text document edited as a text area edits
// it, with its undo history: the document's edits are told to the merge
// unless the merge gave them, and the history's changes as a view is told
// them.
//
//////////////////////////////////////////////////////////////////////////
class CMergeTestView : public CTestTextEditingView, public CTextDocumentListener
{
public:
	CTextMerge*	mpcMerge;
	bool		mbMergesEdit;

	void	UndoChanged(STextUndoChange* psChange) override
	{
		CTestTextEditingView::UndoChanged(psChange);
		mpcMerge->UndoChanged(psChange);
	}

	void	DocumentChanged(STextDocumentChange* psChange) override
	{
		if (!mbMergesEdit)
		{
			mpcMerge->Edited(psChange);
		}
	}
};


struct SMergeEditTest
{
	CTextMergeProducer	cProducer;
	CTextMerge			cMerge;
	CTextMergeEdit		cEdit;
	CTextDocument		cDocument;
	CMergeTestView		cView;
	CTextEditing		cEditing;

	void	Init(const char* szLeft, const char* szBase, const char* szRight);
	void	Kill(void);
	bool	Take(lsize uiChange, ETextMergeSide eSide);
	void	MakeEdit(void);
	void	Replace(size uiStart, size uiEnd, const char* szText);
	void	Type(size uiPosition, const char* szText);
	void	AssertChanges(const char* szExpected, size iLine);
	void	AssertResult(const char* szExpected, size iLine);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::Init(const char* szLeft, const char* szBase, const char* szRight)
{
	cProducer.Init();
	cMerge.Init();
	cProducer.Produce(&cMerge, szLeft, szBase, szRight);
	cEdit.Init();

	cDocument.Init(szBase);
	cDocument.GetUndo()->SetTypingPause(TEST_TEXT_MERGE_NO_PAUSE);
	cView.Init(&cDocument);
	cView.mpcMerge = &cMerge;
	cView.mbMergesEdit = false;
	cEditing.Init(&cDocument, &cView);
	cEditing.ClearUndo();
	cDocument.AddListener(&cView);
	cMerge.KeepFirstState(cDocument.GetUndo()->GetCurrentId());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::Kill(void)
{
	cDocument.RemoveListener(&cView);
	cEditing.Kill();
	cView.Kill();
	cDocument.Kill();
	cEdit.Kill();
	cMerge.Kill();
	cProducer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SMergeEditTest::Take(lsize uiChange, ETextMergeSide eSide)
{
	if (!cMerge.Take(uiChange, eSide, &cEdit))
	{
		return false;
	}
	MakeEdit();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The merge's edit made in the document, as one edit of its history
// that the merge isn't told of as typing.
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::MakeEdit(void)
{
	STextRange	sRange;
	CChars		szText;

	szText.Init();
	if (cEdit.GetReplacement(&cDocument, &sRange, &szText))
	{
		cView.mbMergesEdit = true;
		cEditing.ReplaceRanges(&sRange, 1, szText.Text());
		cView.mbMergesEdit = false;
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An edit by hand: the bytes uiStart to uiEnd become szText.
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::Replace(size uiStart, size uiEnd, const char* szText)
{
	STextRange	sRange;

	sRange.uiStart = uiStart;
	sRange.uiEnd = uiEnd;
	cEditing.ReplaceRanges(&sRange, 1, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Characters typed one after another, which the history keeps as one edit.
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::Type(size uiPosition, const char* szText)
{
	size	ui;

	cEditing.SetCaretPosition(uiPosition);
	for (ui = 0; szText[ui] != '\0'; ui++)
	{
		cEditing.Printable(szText[ui], true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::AssertChanges(const char* szExpected, size iLine)
{
	AssertMergePrint(&cMerge, szExpected, iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The document's text, and that the merge has as many rows for it as it has lines.
//
//////////////////////////////////////////////////////////////////////////
void SMergeEditTest::AssertResult(const char* szExpected, size iLine)
{
	Validate(PrivateAssertString(szExpected, cDocument.Text(), true, NULL, iLine, __FILE__));
	Validate(PrivateAssertLSize(cDocument.NumLines(), cMerge.NumResultRows(), NULL, iLine, __FILE__));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeEditing(void)
{
	SMergeEditTest	cTest;

	//Left changed rows 2 and 3, right row 5.  A row typed above the first change moves both.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	cTest.Replace(0, 0, "new\n");
	AssertMergeResult("new\na\nb\nc\nd\ne\nf", cTest);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 3-5\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 6-7\n", cTest);

	//A change taken is the side's rows in the document, and its rows there after an edit above it.
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("new\na\nb\nC\nD\ne\nf", cTest);
	AssertTrue(cTest.Take(1, TMS_Right));
	AssertMergeResult("new\na\nb\nC\nD\ne\nF", cTest);
	AssertLSize(0, cTest.cMerge.NumUnresolved());

	//Undone, each is waiting again, and redone, taken.
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("new\na\nb\nC\nD\ne\nf", cTest);
	AssertMergeChanges("change base 2-4; left 2-4 modified taken; right 2-4 unchanged; result 3-5\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 6-7\n", cTest);
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("new\na\nb\nc\nd\ne\nf", cTest);
	AssertLSize(2, cTest.cMerge.NumUnresolved());
	AssertTrue(cTest.cEditing.Redo());
	AssertMergeChanges("change base 2-4; left 2-4 modified taken; right 2-4 unchanged; result 3-5\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 6-7\n", cTest);

	//The first edit undone too, the changes are where they began.
	AssertTrue(cTest.cEditing.Undo());
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("a\nb\nc\nd\ne\nf", cTest);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 2-4\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 5-6\n", cTest);
	AssertFalse(cTest.cEditing.Undo());
	AssertSize(4, cTest.cMerge.NumKeptStates());

	//An edit after an undo drops the states that were undone.
	cTest.Replace(4, 5, "X");
	AssertMergeResult("a\nb\nX\nd\ne\nf", cTest);
	AssertSize(2, cTest.cMerge.NumKeptStates());
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 2-4 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 5-6\n", cTest);
	AssertFalse(cTest.cEditing.Redo());
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeEditingSelection(void)
{
	SMergeEditTest	cTest;

	//A selection replaced, from the end of the row above the first change to the start of its second row: the rows
	//after the first are joined to it, so the change has none left, and the rows typed are above it.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	cTest.Replace(3, 6, "1\n2\n3");
	AssertMergeResult("a\nb1\n2\n3d\ne\nf", cTest);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 4-4 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 5-6\n", cTest);
	AssertSize(2, cTest.cMerge.NumKeptStates());

	//One undo puts the selection and the change back.
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("a\nb\nc\nd\ne\nf", cTest);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 2-4\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 5-6\n", cTest);
	cTest.Kill();

	//A change whose rows were all taken out by hand, then taken: the side's rows go in where it was.
	cTest.Init("a\nb\nC\nD\ne\nf", "a\nb\nc\nd\ne\nf", "a\nb\nc\nd\ne\nF");
	cTest.Replace(4, 8, "");
	AssertMergeResult("a\nb\ne\nf", cTest);
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\nb\nC\nD\ne\nf", cTest);
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("a\nb\ne\nf", cTest);
	AssertMergeChanges("change base 2-4; left 2-4 modified waiting; right 2-4 unchanged; result 2-2 edited\n"
		"change base 5-6; left 5-6 unchanged; right 5-6 modified waiting; result 3-4\n", cTest);
	cTest.Kill();

	//The last rows taken, and a side with a carriage return in its rows: the document has the side's bytes.
	cTest.Init("a\r\nB\r\n", "a\nb", "a\nb");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a\r\nB\r\n", cTest);
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("a\nb", cTest);
	cTest.Kill();

	//The rows at the end taken out by a side, and put back by an undo.
	cTest.Init("a", "a\nb\nc", "a\nb\nc");
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertMergeResult("a", cTest);
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("a\nb\nc", cTest);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeKeptStates(void)
{
	SMergeEditTest	cTest;
	STextUndoChange	sChange;
	size			uiFirst;
	size			ui;

	//Characters typed one after another are one state of the history, which is given a new number for each: the
	//changes are kept under the number it has last.
	cTest.Init("a\nB\nc", "a\nb\nc", "a\nb\nc");
	uiFirst = cTest.cDocument.GetUndo()->GetCurrentId();
	AssertSize(1, cTest.cMerge.NumKeptStates());
	AssertTrue(cTest.cMerge.IsStateKept(uiFirst));
	cTest.Type(3, "xy");
	AssertMergeResult("a\nbxy\nc", cTest);
	AssertInt(TUC_Kept, cTest.cView.maiUndoChanges.GetValue(0));
	AssertInt(TUC_Merged, cTest.cView.maiUndoChanges.GetValue(1));
	AssertSize(2, cTest.cMerge.NumKeptStates());
	AssertTrue(cTest.cMerge.IsStateKept(cTest.cDocument.GetUndo()->GetCurrentId()));
	AssertTrue(cTest.cMerge.GetChange(0)->bEdited);

	//One undo takes both out, and the change is as it was before them.
	AssertTrue(cTest.cEditing.Undo());
	AssertMergeResult("a\nb\nc", cTest);
	AssertFalse(cTest.cMerge.GetChange(0)->bEdited);
	AssertTrue(cTest.cEditing.Redo());
	AssertTrue(cTest.cMerge.GetChange(0)->bEdited);
	cTest.Kill();

	//A side ignored changes no text; told of a state for it all the same, an undo to the state before puts the side
	//back as waiting.
	cTest.Init("a\nL\nc", "a\nb\nc", "a\nR\nc");
	uiFirst = cTest.cDocument.GetUndo()->GetCurrentId();
	AssertTrue(cTest.cMerge.Ignore(0, TMS_Left));
	sChange.eChange = TUC_Kept;
	sChange.uiIdBefore = uiFirst;
	sChange.uiIdAfter = uiFirst + 1000;
	cTest.cMerge.UndoChanged(&sChange);
	AssertSize(2, cTest.cMerge.NumKeptStates());
	sChange.eChange = TUC_Undone;
	sChange.uiIdBefore = uiFirst + 1000;
	sChange.uiIdAfter = uiFirst;
	cTest.cMerge.UndoChanged(&sChange);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n", cTest);
	sChange.eChange = TUC_Redone;
	sChange.uiIdBefore = uiFirst;
	sChange.uiIdAfter = uiFirst + 1000;
	cTest.cMerge.UndoChanged(&sChange);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified ignored; right 1-2 modified waiting; result 1-2\n", cTest);

	//A state that isn't kept puts nothing back.
	sChange.eChange = TUC_Undone;
	sChange.uiIdAfter = uiFirst + 2000;
	cTest.cMerge.UndoChanged(&sChange);
	AssertMergeChanges("conflict base 1-2; left 1-2 modified ignored; right 1-2 modified waiting; result 1-2\n", cTest);
	cTest.Kill();

	//No more states are kept than the history keeps: the oldest goes, and the newest can still be undone.
	cTest.Init("a\nB\nc", "a\nb\nc", "a\nb\nc");
	uiFirst = cTest.cDocument.GetUndo()->GetCurrentId();
	for (ui = 0; ui < TEXT_MERGE_KEPT_STATES + 5; ui++)
	{
		cTest.Replace(0, 0, "n\n");
	}
	AssertSize(TEXT_MERGE_KEPT_STATES, cTest.cMerge.NumKeptStates());
	AssertFalse(cTest.cMerge.IsStateKept(uiFirst));
	AssertLSize(TEXT_MERGE_KEPT_STATES + 6, cTest.cMerge.GetChange(0)->uiResultStart);
	AssertTrue(cTest.cEditing.Undo());
	AssertLSize(TEXT_MERGE_KEPT_STATES + 5, cTest.cMerge.GetChange(0)->uiResultStart);
	AssertLSize(cTest.cDocument.NumLines(), cTest.cMerge.NumResultRows());
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMergeTransferRow(void)
{
	SMergeTest	cTest;

	//No changes: every row is itself.
	cTest.Init("a\nb", "a\nb", "a\nb");
	AssertDouble(1.5, cTest.cMerge.TransferRow(TMP_Left, TMP_Right, 1.5), 6);
	cTest.Kill();

	//Left put two rows in at row 1, and right changed row 3 into three rows.
	cTest.Init("a\nN\nM\nb\nc\nd\ne", "a\nb\nc\nd\ne", "a\nb\nc\nX\nY\nZ\ne");
	AssertMergeChanges("change base 1-1; left 1-3 inserted waiting; right 1-1 unchanged; result 1-1\n"
		"change base 3-4; left 5-6 unchanged; right 3-6 modified waiting; result 3-4\n", cTest);

	//Before the changes rows are the same, between them they are moved by the changes before, and after them by all.
	AssertDouble(0.5, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, 0.5), 6);
	AssertDouble(1.5, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, 3.5), 6);
	AssertDouble(3.5, cTest.cMerge.TransferRow(TMP_Result, TMP_Left, 1.5), 6);
	AssertDouble(4.25, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, 6.25), 6);
	AssertDouble(6.25, cTest.cMerge.TransferRow(TMP_Result, TMP_Right, 4.25), 6);
	AssertDouble(-2.0, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, -2.0), 6);

	//Rows a pane has that the other hasn't are all the point they were put in at; from there the first of them.
	AssertDouble(1.0, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, 1.0), 6);
	AssertDouble(1.0, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, 2.5), 6);
	AssertDouble(3.0, cTest.cMerge.TransferRow(TMP_Result, TMP_Left, 1.0), 6);

	//Inside a change a row maps across it in proportion.
	AssertDouble(4.5, cTest.cMerge.TransferRow(TMP_Result, TMP_Right, 3.5), 6);
	AssertDouble(3.5, cTest.cMerge.TransferRow(TMP_Right, TMP_Result, 4.5), 6);

	//A side to the other side goes through the result.
	AssertDouble(4.5, cTest.cMerge.TransferRow(TMP_Left, TMP_Right, 5.5), 6);
	AssertDouble(5.5, cTest.cMerge.TransferRow(TMP_Right, TMP_Left, 4.5), 6);
	AssertDouble(1.0, cTest.cMerge.TransferRow(TMP_Left, TMP_Right, 2.0), 6);

	//Once a change is taken the result has its rows, and they map one to one to the side's.
	AssertTrue(cTest.Take(0, TMS_Left));
	AssertDouble(2.5, cTest.cMerge.TransferRow(TMP_Left, TMP_Result, 2.5), 6);
	AssertDouble(1.0, cTest.cMerge.TransferRow(TMP_Result, TMP_Right, 2.5), 6);
	AssertDouble(6.0, cTest.cMerge.TransferRow(TMP_Result, TMP_Right, 6.0), 6);
	AssertDouble(6.0, cTest.cMerge.TransferRow(TMP_Left, TMP_Right, 6.0), 6);
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextMerge(void)
{
	BeginTests();
	MemoryInit();

	TestTextRows();
	TestTextCompareRows();
	TestTextMergeChanges();
	TestTextMergeRowEnds();
	TestTextMergeSame();
	TestTextMergeTake();
	TestTextMergeNonConflicting();
	TestTextMergeImportantRows();
	TestTextMergeBounded();
	TestTextMergeSimple();
	TestTextMergeRowsEdited();
	TestTextMergeEditing();
	TestTextMergeEditingSelection();
	TestTextMergeKeptStates();
	TestTextMergeTransferRow();
	TestTextMergeRandom();
	TestTextMergeAsGit();

	MemoryKill();
	TestStatistics();
}

