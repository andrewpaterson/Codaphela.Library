#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StdRandom.h"
#include "StandardLib/TextMergeProducer.h"
#include "TestLib/Assert.h"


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
	void	TakeNonConflicting(bool bLeft, bool bRight);
	void	AssertChanges(const char* szExpected, size iLine);
	void	AssertResult(const char* szExpected, size iLine);
};

#define AssertMergeChanges(e, t)	(t).AssertChanges(e, (size)__LINE__)
#define AssertMergeResult(e, t)		(t).AssertResult(e, (size)__LINE__)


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
	CChars	sz;

	sz.Init();
	cMerge.Print(&sz);
	Validate(PrivateAssertString(szExpected, sz.Text(), true, NULL, iLine, __FILE__));
	sz.Kill();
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
// Random texts of a few kinds of row: every change resolved using one
// side gives that side's text, and the changes are in order, apart, and
// with the same rows between them in all three texts.
//
//////////////////////////////////////////////////////////////////////////
static void AppendRandomRows(CRandom* pcRandom, CChars* pszText, const char* szFrom)
{
	static const char*	aszRows[] = { "a", "b", "c", "", "x\r", "{", "}" };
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
			pszText->Append(bFirst ? "" : "\n")->Append(aszRows[pcRandom->Next(0, 6)]);
			bFirst = false;
			iWhat = pcRandom->Next(0, 12);
		}
		if ((uiRow < cFrom.NumRows()) && (iWhat != 2))
		{
			pszText->Append(bFirst ? "" : "\n");
			bFirst = false;
			if (iWhat == 3)
			{
				pszText->Append(aszRows[pcRandom->Next(0, 6)]);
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
// conflict the other doesn't (fewer than one text in a hundred of rows as
// alike as these); such texts aren't among them.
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
void TestTextMerge(void)
{
	BeginTests();
	MemoryInit();

	TestTextRows();
	TestTextMergeChanges();
	TestTextMergeRowEnds();
	TestTextMergeSame();
	TestTextMergeTake();
	TestTextMergeNonConflicting();
	TestTextMergeRandom();
	TestTextMergeAsGit();

	MemoryKill();
	TestStatistics();
}

