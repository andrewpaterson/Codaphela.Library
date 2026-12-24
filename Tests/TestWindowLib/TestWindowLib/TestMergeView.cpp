#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/MergeView.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/ToolTips.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertFile.h"
#include "TestLib/AssertGeometric.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"
#include "TestTextArea.h"
#include "TestTextAreaBackgrounds.h"


void	MoveTo(Ptr<CWindow> pWindow, SInt32Vec2 sPosition);
void	Click(Ptr<CWindow> pWindow);
void	AppendTestDiffLines(CChars* psz, const char* szPrefix, size uiStart, size uiEnd);


//Left put a row in after the first, changed the third, changed the fifth as right did, and changed the seventh another
//way than right did; right took the ninth out.
#define TEST_MERGE_BASE		"int a;\nint b;\nint c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;"
#define TEST_MERGE_LEFT		"int a;\nint mine;\nint b;\nlong c;\nint d;\nint e2;\nint f;\nint gl;\nint h;\nint i;\nint j;"
#define TEST_MERGE_RIGHT	"int a;\nint b;\nint c;\nint d;\nint e2;\nint f;\nint gr;\nint h;\nint j;"


//////////////////////////////////////////////////////////////////////////
//
// Counts the view's change events.
//
//////////////////////////////////////////////////////////////////////////
class CTestMergeViewWatcher
{
public:
	size	muiCalls;

	void Init(void)
	{
		muiCalls = 0;
	}

	void Changed(void)
	{
		muiCalls++;
	}
};


//A window with a merge view in it, for a test.
struct STestMergeView
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWindow>				pTestWindow;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;
	Ptr<CMergeView>				pView;
	Ptr<CDiffPanes>				pPanes;
	SMergeViewColours			sColours;
	CTestMergeViewWatcher		cWatcher;

	void				Init(int32 iWidth, int32 iHeight, char* szDirectory);
	void				Kill(void);
	void				Show(const char* szLeft, const char* szBase, const char* szRight);
	void				PressMark(ETextMergeSide eSide, size uiMark);
	void				PressDivider(ETextMergeSide eSide, int32 x, int32 y, bool bControl, SComponentInputEvent* psEvent);
	SDiffDividerMark*	GetMark(ETextMergeSide eSide, size uiMark);
	const char*			Result(void);
};


//////////////////////////////////////////////////////////////////////////
//
// A merge view filling the window, in the dark theme, whose colours are
// put in psColours.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMergeView> CreateTestMergeView(Ptr<CWindow> pTestWindow, SMergeViewColours* psColours)
{
	Ptr<CFillContainer>	pFill;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CMergeView>		pView;
	size				i;

	pFill = OTMalloc<CFillContainer>(pTestWindow);
	pTestWindow->SetContainer(pFill);
	pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
	psColours->Init(&pTheme);
	pView = OTMalloc<CMergeView>(pTestWindow, pTheme, ReadLabelFont(), CreateMonoTextAreaFamily(15.0f));
	pView->SetAlignment(CSH_Stretch, CSV_Stretch);
	for (i = 0; i < 3; i++)
	{
		pView->GetPanes()->GetEditor(i)->GetTextArea()->SetColour(Set32BitColour((uint8)0xBC, (uint8)0xBE, (uint8)0xC4));
	}
	pFill->AddComponent(pView);
	return pView;
}


//////////////////////////////////////////////////////////////////////////
//
// The window draws its frames into szDirectory, or nowhere for NULL.
//
//////////////////////////////////////////////////////////////////////////
void STestMergeView::Init(int32 iWidth, int32 iHeight, char* szDirectory)
{
	CPointer	pNull;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, iWidth, iHeight, szDirectory);
	pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
	pTestWindow = OTMallocHeldByRoot<CWindow>("Merge View Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pView = CreateTestMergeView(pTestWindow, &sColours);
	pPanes = pView->GetPanes();
	cWatcher.Init();
	pView->GetChangeEvent()->Add(&cWatcher, &CTestMergeViewWatcher::Changed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STestMergeView::Kill(void)
{
	pView->GetChangeEvent()->Remove(&cWatcher);
	pPanes = NULL;
	pView = NULL;
	ORoot()->Remove(pTestWindow);
	pTestWindow = NULL;
	pTick = NULL;
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The three texts shown and laid out.
//
//////////////////////////////////////////////////////////////////////////
void STestMergeView::Show(const char* szLeft, const char* szBase, const char* szRight)
{
	pView->ShowTexts("Yours", szLeft, (lsize)strlen(szLeft), "Result", szBase, (lsize)strlen(szBase), "Theirs", szRight, (lsize)strlen(szRight));
	pTestWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDiffDividerMark* STestMergeView::GetMark(ETextMergeSide eSide, size uiMark)
{
	return pPanes->GetDividerDraw(eSide)->GetMark(uiMark);
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer pressed and let go on a mark of a side's divider, then the
// window laid out.
//
//////////////////////////////////////////////////////////////////////////
void STestMergeView::PressMark(ETextMergeSide eSide, size uiMark)
{
	SDiffDividerMark*	psMark;
	SInt32Vec2			sPosition;

	psMark = GetMark(eSide, uiMark);
	sPosition = pPanes->GetDivider(eSide)->GetPosition();
	MoveTo(pTestWindow, SInt32Vec2(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY));
	Click(pTestWindow);
	pTestWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
// A press given to the view as a side's divider gives it, at a place on
// the divider, with Control held or not; then the window laid out.
//
//////////////////////////////////////////////////////////////////////////
void STestMergeView::PressDivider(ETextMergeSide eSide, int32 x, int32 y, bool bControl, SComponentInputEvent* psEvent)
{
	memset(psEvent, 0, sizeof(SComponentInputEvent));
	psEvent->eType = CIET_Command;
	psEvent->eCommand = CIC_ActivateComponent;
	psEvent->x = x;
	psEvent->y = y;
	psEvent->bControl = bControl;
	if (eSide == TMS_Left)
	{
		pView->LeftDividerPressed(psEvent);
	}
	else
	{
		pView->RightDividerPressed(psEvent);
	}
	pTestWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* STestMergeView::Result(void)
{
	return pView->GetResultArea()->GetText();
}


//////////////////////////////////////////////////////////////////////////
//
// The merge's changes as it prints them.
//
//////////////////////////////////////////////////////////////////////////
void AssertTestMergeChanges(const char* szExpected, Ptr<CMergeView> pView, size iLine)
{
	CChars	sz;

	sz.Init();
	pView->GetMerge()->Print(&sz);
	Validate(PrivateAssertString(szExpected, sz.Text(), true, NULL, iLine, __FILE__));
	sz.Kill();
}

#define AssertMergeViewChanges(e, v)	AssertTestMergeChanges(e, v, (size)__LINE__)


//////////////////////////////////////////////////////////////////////////
//
// A merge drawn: a row put in by the left, a row it changed, a row both
// changed alike, a conflict and a row the right took out.  Each has a band
// in the result (a thin line where the row would be put in) and in each
// side that changed it, a shape on that side's divider and a chevron and
// a cross there.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewShown(void)
{
	CFileUtil	cFileUtil;
	char*		szDirectory;

	szDirectory = (char*)"Output" _FS_ "MergeView";
	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		STestMergeView		sTest;
		Ptr<CMergeView>		pView;
		Ptr<CDiffPanes>		pPanes;
		Ptr<CTextArea>		pText;
		CChars				szToolTip;
		int32				iRow;

		sTest.Init(900, 280, szDirectory);
		pView = sTest.pView;
		pPanes = sTest.pPanes;
		AssertSize(3, pPanes->NumPanes());
		AssertFalse(pView->GetEditor(TMP_Left)->GetTextArea()->IsEditable());
		AssertTrue(pView->GetEditor(TMP_Result)->GetTextArea()->IsEditable());
		AssertFalse(pView->GetEditor(TMP_Right)->GetTextArea()->IsEditable());
		AssertTrue(pView->GetResultArea() == pView->GetEditor(TMP_Result)->GetTextArea());
		AssertString("No changes left", pView->GetCountLabel()->GetText());
		AssertFalse(pView->GetNextButton()->IsEnabled());
		AssertFalse(pView->GetApplyAllButton()->IsEnabled());

		sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);
		AssertSize(1, sTest.cWatcher.muiCalls);
		AssertMergeViewChanges("change base 1-1; left 1-2 inserted waiting; right 1-1 unchanged; result 1-1\n"
			"change base 2-3; left 3-4 modified waiting; right 2-3 unchanged; result 2-3\n"
			"same base 4-5; left 5-6 modified waiting; right 4-5 modified waiting; result 4-5\n"
			"conflict base 6-7; left 7-8 modified waiting; right 6-7 modified waiting; result 6-7\n"
			"change base 8-9; left 9-10 unchanged; right 8-8 deleted waiting; result 8-9\n", pView);
		AssertString("Yours", pPanes->GetTitle(TMP_Left)->GetText());
		AssertString("Result", pPanes->GetTitle(TMP_Result)->GetText());
		AssertString("Theirs", pPanes->GetTitle(TMP_Right)->GetText());
		AssertString(TEST_MERGE_LEFT, pView->GetEditor(TMP_Left)->GetTextArea()->GetText());
		AssertString(TEST_MERGE_BASE, sTest.Result());
		AssertString(TEST_MERGE_RIGHT, pView->GetEditor(TMP_Right)->GetTextArea()->GetText());
		AssertLSize(5, pView->NumUnresolved());
		AssertFalse(pView->IsTouched());
		AssertFalse(pView->GetResultArea()->CanUndo());

		//The toolbar: how many are left, and what there is to do.  The conflict isn't a simple one.
		AssertString("4 changes, 1 conflict", pView->GetCountLabel()->GetText());
		AssertTrue(pView->GetPreviousButton()->IsEnabled());
		AssertTrue(pView->GetNextButton()->IsEnabled());
		AssertTrue(pView->GetApplyLeftButton()->IsEnabled());
		AssertTrue(pView->GetApplyAllButton()->IsEnabled());
		AssertTrue(pView->GetApplyRightButton()->IsEnabled());
		AssertFalse(pView->GetResolveSimpleButton()->IsEnabled());
		AssertFalse(pView->CanResolveSimpleConflicts());
		szToolTip.Init();
		AssertTrue(pView->GetApplyLeftButton()->GetToolTip(&szToolTip));
		AssertString("Apply Non-Conflicting Changes from the Left Side", szToolTip.Text());
		szToolTip.Kill();

		//The left's bands: the row put in, the row changed with its word, the row both changed, and the conflict.
		pText = pView->GetEditor(TMP_Left)->GetTextArea();
		AssertSize(7, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 1, 2, pText->GetBackground(0));
		AssertTrue(sTest.sColours.sDiff.GetLines(TDBT_Inserted) == pText->GetBackground(0)->sColour);
		AssertTextAreaBackground(TAB_Lines, 3, 4, pText->GetBackground(1));
		AssertTextAreaBackground(TAB_Range, 24, 28, pText->GetBackground(2));
		AssertTrue(sTest.sColours.sDiff.GetChanges(TDBT_Modified) == pText->GetBackground(2)->sColour);
		AssertTextAreaBackground(TAB_Lines, 5, 6, pText->GetBackground(3));
		AssertTextAreaBackground(TAB_Lines, 7, 8, pText->GetBackground(5));
		AssertTrue(sTest.sColours.sConflictLines == pText->GetBackground(5)->sColour);
		AssertTrue(sTest.sColours.sConflictChanges == pText->GetBackground(6)->sColour);
		AssertSize(4, pView->GetEditor(TMP_Left)->NumChangeBars());

		//The result's: a thin line where the row would be put in, and a band a change, the last in the colour of rows
		//taken out.
		pText = pView->GetResultArea();
		AssertSize(5, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Boundary, 1, 1, pText->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 2, 3, pText->GetBackground(1));
		AssertTextAreaBackground(TAB_Lines, 4, 5, pText->GetBackground(2));
		AssertTextAreaBackground(TAB_Lines, 6, 7, pText->GetBackground(3));
		AssertTrue(sTest.sColours.sConflictLines == pText->GetBackground(3)->sColour);
		AssertTextAreaBackground(TAB_Lines, 8, 9, pText->GetBackground(4));
		AssertTrue(sTest.sColours.sDiff.GetLines(TDBT_Deleted) == pText->GetBackground(4)->sColour);

		//The right's: nothing for what only the left changed, and a thin line where its row was taken out.
		pText = pView->GetEditor(TMP_Right)->GetTextArea();
		AssertSize(5, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 4, 5, pText->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 6, 7, pText->GetBackground(2));
		AssertTextAreaBackground(TAB_Boundary, 8, 8, pText->GetBackground(4));

		//Each divider has a shape for each change its side made, with a cross and a chevron beside the side's first row:
		//the chevron at the result's edge.
		iRow = pPanes->GetRowHeight(TMP_Left);
		AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumShapes());
		AssertSize(8, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
		AssertTrue(DDM_Cross == sTest.GetMark(TMS_Left, 0)->eMark);
		AssertDouble(MERGE_VIEW_MARK_INSET, sTest.GetMark(TMS_Left, 0)->fX, 6);
		AssertDouble(pPanes->GetDividerRowTop(TMS_Left, TMP_Left, 1) + iRow / 2.0, sTest.GetMark(TMS_Left, 0)->fY, 6);
		AssertLSize(0, sTest.GetMark(TMS_Left, 0)->uiData);
		AssertTrue(DDM_ChevronRight == sTest.GetMark(TMS_Left, 1)->eMark);
		AssertDouble(DIFF_PANES_DIVIDER_WIDTH - MERGE_VIEW_MARK_INSET, sTest.GetMark(TMS_Left, 1)->fX, 6);
		AssertLSize(3, sTest.GetMark(TMS_Left, 7)->uiData);
		AssertTrue(sTest.sColours.sConflictShape == pPanes->GetDividerDraw(TMS_Left)->GetShape(3)->sFill);
		AssertDouble(pPanes->GetDividerDraw(TMS_Left)->GetShape(0)->fRightTop, pPanes->GetDividerDraw(TMS_Left)->GetShape(0)->fRightBottom, 6);

		AssertSize(3, pPanes->GetDividerDraw(TMS_Right)->NumShapes());
		AssertSize(6, pPanes->GetDividerDraw(TMS_Right)->NumMarks());
		AssertTrue(DDM_Cross == sTest.GetMark(TMS_Right, 0)->eMark);
		AssertDouble(DIFF_PANES_DIVIDER_WIDTH - MERGE_VIEW_MARK_INSET, sTest.GetMark(TMS_Right, 0)->fX, 6);
		AssertTrue(DDM_ChevronLeft == sTest.GetMark(TMS_Right, 1)->eMark);
		AssertDouble(MERGE_VIEW_MARK_INSET, sTest.GetMark(TMS_Right, 1)->fX, 6);
		AssertLSize(2, sTest.GetMark(TMS_Right, 1)->uiData);
		AssertDouble(pPanes->GetDividerRowTop(TMS_Right, TMP_Right, 8) + iRow / 2.0, sTest.GetMark(TMS_Right, 5)->fY, 6);

		sTest.pTestWindow->Show();

		pText = NULL;
		pPanes = NULL;
		pView = NULL;
		sTest.Kill();
	}

	AssertDirectory("Input" _FS_ "MergeView", szDirectory);
	AssertLabelObjectsRemoved();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer on the dividers' marks: a chevron takes its side, a cross
// ignores it, and Control with a press on a conflict's chevron resolves
// the conflict using that side.  A press anywhere else on a divider isn't
// taken.  The right button beside a conflict opens its menu.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewPresses(void)
{
	STestMergeView			sTest;
	Ptr<CMergeView>			pView;
	Ptr<CDiffPanes>			pPanes;
	SComponentInputEvent	sEvent;
	SDiffDividerMark*		psMark;
	SInt32Vec2				sPosition;
	Ptr<CMenuContainer>		pMenu;

	sTest.Init(900, 280, NULL);
	pView = sTest.pView;
	pPanes = sTest.pPanes;
	sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);
	AssertSize(1, sTest.cWatcher.muiCalls);

	//The chevron of the row the left changed (the left divider's fourth mark): the result has the left's row, and the
	//change, resolved, has no marks: its band in each pane is two dotted lines and its shape a dotted outline.
	AssertLSize(1, sTest.GetMark(TMS_Left, 3)->uiData);
	sTest.PressMark(TMS_Left, 3);
	AssertString("int a;\nint b;\nlong c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertTrue(TMA_Taken == pView->GetMerge()->GetChange(1)->aeState[TMS_Left]);
	AssertLSize(4, pView->NumUnresolved());
	AssertString("3 changes, 1 conflict", pView->GetCountLabel()->GetText());
	AssertSize(2, sTest.cWatcher.muiCalls);
	AssertTrue(pView->IsTouched());
	AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumShapes());
	AssertTrue(pPanes->GetDividerDraw(TMS_Left)->GetShape(1)->bDotted);
	AssertFalse(pPanes->GetDividerDraw(TMS_Left)->GetShape(0)->bDotted);
	AssertFalse(pPanes->GetDividerDraw(TMS_Left)->GetShape(2)->bDotted);
	AssertSize(6, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertSize(6, pView->GetResultArea()->NumBackgrounds());
	AssertTextAreaBackground(TAB_Boundary, 2, 2, pView->GetResultArea()->GetBackground(1));
	AssertTrue(pView->GetResultArea()->GetBackground(1)->bDotted);
	AssertTextAreaBackground(TAB_Boundary, 3, 3, pView->GetResultArea()->GetBackground(2));
	AssertTrue(pView->GetResultArea()->GetBackground(2)->bDotted);
	AssertSize(7, pView->GetEditor(TMP_Left)->GetTextArea()->NumBackgrounds());
	AssertTextAreaBackground(TAB_Boundary, 3, 3, pView->GetEditor(TMP_Left)->GetTextArea()->GetBackground(1));
	AssertTextAreaBackground(TAB_Boundary, 4, 4, pView->GetEditor(TMP_Left)->GetTextArea()->GetBackground(2));
	AssertTrue(pView->GetEditor(TMP_Left)->GetChangeBar(1)->bOutline);
	AssertFalse(pView->GetEditor(TMP_Left)->GetChangeBar(0)->bOutline);

	//The cross of the row the left put in (the first mark): nothing is put in, and the change is resolved.
	AssertTrue(DDM_Cross == sTest.GetMark(TMS_Left, 0)->eMark);
	sTest.PressMark(TMS_Left, 0);
	AssertString("int a;\nint b;\nlong c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertTrue(TMA_Ignored == pView->GetMerge()->GetChange(0)->aeState[TMS_Left]);
	AssertLSize(3, pView->NumUnresolved());
	AssertSize(3, sTest.cWatcher.muiCalls);
	AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumMarks());

	//A press on a divider away from its marks isn't taken.
	sTest.PressDivider(TMS_Left, DIFF_PANES_DIVIDER_WIDTH / 2, 2, false, &sEvent);
	AssertTrue(sEvent.bPass);
	AssertSize(3, sTest.cWatcher.muiCalls);

	//Control with a press on the conflict's chevron on the right divider: the right's row is taken and the left
	//ignored.  The conflict's marks are the right divider's third and fourth.
	psMark = sTest.GetMark(TMS_Right, 3);
	AssertTrue(DDM_ChevronLeft == psMark->eMark);
	AssertLSize(3, psMark->uiData);
	sTest.PressDivider(TMS_Right, (int32)psMark->fX, (int32)psMark->fY, true, &sEvent);
	AssertFalse(sEvent.bPass);
	AssertString("int a;\nint b;\nlong c;\nint d;\nint e;\nint f;\nint gr;\nint h;\nint i;\nint j;", sTest.Result());
	AssertMergeViewChanges("change base 1-1; left 1-2 inserted ignored; right 1-1 unchanged; result 1-1\n"
		"change base 2-3; left 3-4 modified taken; right 2-3 unchanged; result 2-3\n"
		"same base 4-5; left 5-6 modified waiting; right 4-5 modified waiting; result 4-5\n"
		"conflict base 6-7; left 7-8 modified ignored; right 6-7 modified taken; result 6-7\n"
		"change base 8-9; left 9-10 unchanged; right 8-8 deleted waiting; result 8-9\n", pView);
	AssertString("2 changes", pView->GetCountLabel()->GetText());

	//Control with a press on a chevron that isn't a conflict's only takes it: the row both changed, once.
	psMark = sTest.GetMark(TMS_Right, 1);
	AssertLSize(2, psMark->uiData);
	sTest.PressDivider(TMS_Right, (int32)psMark->fX, (int32)psMark->fY, true, &sEvent);
	AssertString("int a;\nint b;\nlong c;\nint d;\nint e2;\nint f;\nint gr;\nint h;\nint i;\nint j;", sTest.Result());
	AssertSize(0, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertSize(2, pPanes->GetDividerDraw(TMS_Right)->NumMarks());

	//Each was one step of the result's history: four undos and nothing has been done.
	AssertTrue(pView->GetResultArea()->Undo());
	AssertTrue(pView->GetResultArea()->Undo());
	AssertTrue(pView->GetResultArea()->Undo());
	AssertTrue(pView->IsTouched());
	AssertTrue(pView->GetResultArea()->Undo());
	AssertFalse(pView->IsTouched());
	AssertFalse(pView->GetResultArea()->Undo());
	AssertString(TEST_MERGE_BASE, sTest.Result());
	AssertLSize(5, pView->NumUnresolved());
	sTest.pTestWindow->Layout();
	AssertSize(8, pPanes->GetDividerDraw(TMS_Left)->NumMarks());

	//The right button beside the conflict on the left divider opens its menu, and Resolve Using Left takes the left.
	pMenu = pView->GetConflictMenu(TMS_Left);
	AssertSize(2, pMenu->NumItems());
	AssertString("Resolve Using Left", pMenu->GetItem(0)->GetText());
	AssertString("Resolve Using Right", pMenu->GetItem(1)->GetText());
	sPosition = pPanes->GetDivider(TMS_Left)->GetPosition();
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + DIFF_PANES_DIVIDER_WIDTH / 2, sPosition.y + (int32)sTest.GetMark(TMS_Left, 7)->fY));
	sTest.pTestWindow->InputCommand(CIC_ContextMenu, true);
	AssertTrue(pMenu->IsOpen());
	AssertTrue(pMenu->GetItem(0)->IsEnabled());
	sTest.pTestWindow->InputCommand(CIC_ClearSelection, true);
	AssertFalse(pMenu->IsOpen());
	pView->ResolveUsingLeftClicked();
	AssertString("int a;\nint b;\nint c;\nint d;\nint e;\nint f;\nint gl;\nint h;\nint i;\nint j;", sTest.Result());
	AssertTrue(pView->GetMerge()->GetChange(3)->IsResolved());
	AssertTrue(TMA_Ignored == pView->GetMerge()->GetChange(3)->aeState[TMS_Right]);

	//Beside no conflict the menu's items can't be used.
	sTest.pTestWindow->Layout();
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + DIFF_PANES_DIVIDER_WIDTH / 2, sPosition.y + 2));
	sTest.pTestWindow->InputCommand(CIC_ContextMenu, true);
	AssertTrue(pMenu->IsOpen());
	AssertFalse(pMenu->GetItem(0)->IsEnabled());
	AssertFalse(pMenu->GetItem(1)->IsEnabled());
	sTest.pTestWindow->InputCommand(CIC_ClearSelection, true);

	pMenu = NULL;
	pPanes = NULL;
	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// The changes that aren't conflicts taken from the left, from the right
// and from both, each as one step of the result's history; and through
// the toolbar's button.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewApplyNonConflicting(void)
{
	STestMergeView	sTest;
	Ptr<CMergeView>	pView;
	SInt32Vec2		sPosition;
	SInt32Vec2		sSize;

	sTest.Init(900, 280, NULL);
	pView = sTest.pView;
	sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);

	//From the left: its two and the one both made.
	AssertTrue(pView->CanApplyNonConflicting(true, false));
	AssertLSize(3, pView->ApplyNonConflicting(true, false));
	AssertString("int a;\nint mine;\nint b;\nlong c;\nint d;\nint e2;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertLSize(2, pView->NumUnresolved());
	AssertString("1 change, 1 conflict", pView->GetCountLabel()->GetText());
	AssertFalse(pView->GetApplyLeftButton()->IsEnabled());
	AssertTrue(pView->GetApplyAllButton()->IsEnabled());
	AssertTrue(pView->GetApplyRightButton()->IsEnabled());
	AssertLSize(0, pView->ApplyNonConflicting(true, false));
	AssertSize(2, sTest.cWatcher.muiCalls);

	//One undo takes all three out again.
	AssertTrue(pView->GetResultArea()->Undo());
	AssertString(TEST_MERGE_BASE, sTest.Result());
	AssertLSize(5, pView->NumUnresolved());
	AssertFalse(pView->IsTouched());
	AssertFalse(pView->GetResultArea()->Undo());
	AssertTrue(pView->GetApplyLeftButton()->IsEnabled());

	//From the right: the one both made and its own.
	AssertLSize(2, pView->ApplyNonConflicting(false, true));
	AssertString("int a;\nint b;\nint c;\nint d;\nint e2;\nint f;\nint g;\nint h;\nint j;", sTest.Result());
	AssertTrue(pView->GetResultArea()->Undo());
	AssertString(TEST_MERGE_BASE, sTest.Result());

	//From both, by the toolbar's button: only the conflict is left.
	sTest.pTestWindow->Layout();
	sPosition = pView->GetApplyAllButton()->GetPosition();
	sSize = pView->GetApplyAllButton()->GetActualSize();
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + sSize.x / 2, sPosition.y + sSize.y / 2));
	Click(sTest.pTestWindow);
	AssertString("int a;\nint mine;\nint b;\nlong c;\nint d;\nint e2;\nint f;\nint g;\nint h;\nint j;", sTest.Result());
	AssertString("1 conflict", pView->GetCountLabel()->GetText());
	AssertFalse(pView->GetApplyAllButton()->IsEnabled());
	AssertFalse(pView->CanApplyNonConflicting(true, true));
	AssertTrue(pView->GetResultArea()->Undo());
	AssertString(TEST_MERGE_BASE, sTest.Result());
	AssertFalse(pView->GetResultArea()->Undo());

	//The conflict resolved, nothing is left to do: every change is outlined, the row the right took out by one line
	//in the result where it was.
	AssertTrue(pView->ResolveChangeUsing(3, TMS_Left));
	AssertLSize(4, pView->ApplyNonConflicting(true, true));
	AssertString("No changes left", pView->GetCountLabel()->GetText());
	AssertLSize(0, pView->NumUnresolved());
	AssertFalse(pView->GetNextButton()->IsEnabled());
	sTest.pTestWindow->Layout();
	AssertSize(4, sTest.pPanes->GetDividerDraw(TMS_Left)->NumShapes());
	AssertSize(3, sTest.pPanes->GetDividerDraw(TMS_Right)->NumShapes());
	AssertTrue(sTest.pPanes->GetDividerDraw(TMS_Left)->GetShape(3)->bDotted);
	AssertTrue(sTest.pPanes->GetDividerDraw(TMS_Right)->GetShape(0)->bDotted);
	AssertSize(0, sTest.pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertSize(0, sTest.pPanes->GetDividerDraw(TMS_Right)->NumMarks());
	AssertSize(9, pView->GetResultArea()->NumBackgrounds());
	AssertTrue(pView->GetResultArea()->GetBackground(8)->bDotted);
	AssertSize(8, pView->GetEditor(TMP_Left)->GetTextArea()->NumBackgrounds());
	AssertSize(3, pView->GetEditor(TMP_Right)->NumChangeBars());
	AssertTrue(pView->GetEditor(TMP_Right)->GetChangeBar(2)->bOutline);

	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Simple conflicts resolved, every one as one step; a conflict that
// isn't simple stays.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewSimpleConflicts(void)
{
	STestMergeView	sTest;
	Ptr<CMergeView>	pView;

	sTest.Init(900, 280, NULL);
	pView = sTest.pView;
	sTest.Show("long a = 1; // x\nq\nint gl;\nq\nA b\nc d", "int a = 1; // x\nq\nint g;\nq\na b\nc d", "int a = 1; // y\nq\nint gr;\nq\na b\nc D");
	AssertLSize(3, pView->GetMerge()->NumConflicts());
	AssertString("3 conflicts", pView->GetCountLabel()->GetText());
	AssertTrue(pView->GetResolveSimpleButton()->IsEnabled());
	AssertFalse(pView->GetApplyAllButton()->IsEnabled());

	AssertLSize(2, pView->ResolveSimpleConflicts());
	AssertString("long a = 1; // y\nq\nint g;\nq\nA b\nc D", sTest.Result());
	AssertString("1 conflict", pView->GetCountLabel()->GetText());
	AssertFalse(pView->GetResolveSimpleButton()->IsEnabled());
	AssertLSize(0, pView->ResolveSimpleConflicts());
	AssertSize(2, sTest.cWatcher.muiCalls);

	AssertTrue(pView->GetResultArea()->Undo());
	AssertString("int a = 1; // x\nq\nint g;\nq\na b\nc d", sTest.Result());
	AssertLSize(3, pView->NumUnresolved());
	AssertTrue(pView->GetResolveSimpleButton()->IsEnabled());
	AssertFalse(pView->GetResultArea()->Undo());

	//Typed into, a conflict isn't resolved so.
	pView->GetResultArea()->GetEditing()->SetCaretPosition(0);
	pView->GetResultArea()->GetEditing()->Printable('x', true);
	AssertTrue(pView->GetMerge()->GetChange(0)->bEdited);
	AssertLSize(1, pView->ResolveSimpleConflicts());
	AssertString("xint a = 1; // x\nq\nint g;\nq\nA b\nc D", sTest.Result());

	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// A side ignored, and that undone; a change taken, the result typed
// into, two undos and a redo, with the result's bands and the dividers'
// marks following; and a side with carriage returns in its rows taken.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewUndo(void)
{
	STestMergeView		sTest;
	Ptr<CMergeView>		pView;
	Ptr<CDiffPanes>		pPanes;
	Ptr<CTextArea>		pText;
	STextRange			sRange;
	size				uiFirst;

	sTest.Init(900, 280, NULL);
	pView = sTest.pView;
	pPanes = sTest.pPanes;
	sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);
	pText = pView->GetResultArea();
	uiFirst = pText->GetUndoId();

	//The conflict's left ignored: no text changes, but it is a step of the history.  The conflict isn't resolved, so
	//its band and shape stay; only the left's marks for it go.
	AssertTrue(pView->IgnoreChange(3, TMS_Left));
	AssertFalse(pView->IgnoreChange(3, TMS_Left));
	AssertFalse(pView->TakeChange(3, TMS_Left));
	AssertFalse(pView->TakeChange(20, TMS_Left));
	sTest.pTestWindow->Layout();
	AssertString(TEST_MERGE_BASE, sTest.Result());
	AssertTrue(pText->GetUndoId() != uiFirst);
	AssertTrue(pView->IsTouched());
	AssertTrue(pText->CanUndo());
	AssertSize(2, sTest.cWatcher.muiCalls);
	AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumShapes());
	AssertSize(6, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertSize(5, pText->NumBackgrounds());

	//The caret was put on the conflict's row for the state kept, so an undo that shows where it will change goes there.
	AssertSize(pText->GetLineStart(6), pText->GetCaretPosition());

	//Undone, the left is waiting again; redone, ignored.
	AssertTrue(pText->Undo());
	sTest.pTestWindow->Layout();
	AssertTrue(TMA_Waiting == pView->GetMerge()->GetChange(3)->aeState[TMS_Left]);
	AssertSize(8, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertFalse(pView->IsTouched());
	AssertSize(3, sTest.cWatcher.muiCalls);
	AssertTrue(pText->Redo());
	sTest.pTestWindow->Layout();
	AssertTrue(TMA_Ignored == pView->GetMerge()->GetChange(3)->aeState[TMS_Left]);
	AssertSize(6, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertTrue(pText->Undo());
	AssertFalse(pText->CanUndo());

	//The row the left put in taken: the changes after it are a row down in the result.
	AssertTrue(pView->TakeChange(0, TMS_Left));
	sTest.pTestWindow->Layout();
	AssertString("int a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertSize(6, pText->NumBackgrounds());
	AssertTextAreaBackground(TAB_Boundary, 1, 1, pText->GetBackground(0));
	AssertTextAreaBackground(TAB_Boundary, 2, 2, pText->GetBackground(1));
	AssertTextAreaBackground(TAB_Lines, 3, 4, pText->GetBackground(2));
	AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumShapes());

	//A row typed at the top: they are another row down, and the sides' bands are as they were.
	sRange.uiStart = 0;
	sRange.uiEnd = 0;
	AssertTrue(pText->GetEditing()->ReplaceRanges(&sRange, 1, "new\n"));
	sTest.pTestWindow->Layout();
	AssertString("new\nint a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertTextAreaBackground(TAB_Boundary, 2, 2, pText->GetBackground(0));
	AssertTextAreaBackground(TAB_Lines, 4, 5, pText->GetBackground(2));
	AssertTextAreaBackground(TAB_Lines, 10, 11, pText->GetBackground(5));
	AssertLSize(4, pView->GetMerge()->GetChange(1)->uiResultStart);
	AssertSize(8, pView->GetEditor(TMP_Left)->GetTextArea()->NumBackgrounds());
	AssertDouble(pPanes->GetDividerRowTop(TMS_Left, TMP_Result, 4), pPanes->GetDividerDraw(TMS_Left)->GetShape(1)->fRightTop, 6);

	//Typed into the row the left changed: the change isn't resolved by it.
	pText->GetEditing()->SetCaretPosition(pText->GetLineStart(4));
	pText->GetEditing()->Printable('y', true);
	AssertTrue(pView->GetMerge()->GetChange(1)->bEdited);
	AssertLSize(4, pView->NumUnresolved());

	//Three undos: the typing, the row typed and the change taken.
	AssertTrue(pText->Undo());
	AssertFalse(pView->GetMerge()->GetChange(1)->bEdited);
	AssertTrue(pText->Undo());
	sTest.pTestWindow->Layout();
	AssertString("int a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertTextAreaBackground(TAB_Lines, 3, 4, pText->GetBackground(2));
	AssertTrue(pText->Undo());
	sTest.pTestWindow->Layout();
	AssertString(TEST_MERGE_BASE, sTest.Result());
	AssertSize(5, pText->NumBackgrounds());
	AssertTextAreaBackground(TAB_Boundary, 1, 1, pText->GetBackground(0));
	AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumShapes());
	AssertSize(8, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertFalse(pView->IsTouched());

	//Redone, the change is taken again.
	AssertTrue(pText->Redo());
	sTest.pTestWindow->Layout();
	AssertTrue(TMA_Taken == pView->GetMerge()->GetChange(0)->aeState[TMS_Left]);
	AssertSize(6, pText->NumBackgrounds());
	AssertSize(6, pPanes->GetDividerDraw(TMS_Left)->NumMarks());

	//A side whose rows end with carriage returns: each pane has its text's bytes, and taken, so has the result.
	sTest.Show("a\r\nB\r\n", "a\nb", "a\nb");
	AssertString("a\r\nB\r\n", pView->GetEditor(TMP_Left)->GetTextArea()->GetText());
	AssertFalse(pView->IsTouched());
	AssertFalse(pText->CanUndo());
	AssertLSize(1, pView->NumUnresolved());
	AssertTrue(pView->TakeChange(0, TMS_Left));
	AssertString("a\r\nB\r\n", sTest.Result());
	AssertSize(3, pText->NumLines());
	AssertTrue(pText->Undo());
	AssertString("a\nb", sTest.Result());

	//A side that put no rows where the other put some: taken after the other it changes no text, and is still a step.
	sTest.Show("a\nX\nc", "a\nb\nc", "a\nX\nY\nc");
	AssertMergeViewChanges("same base 1-2; left 1-2 modified waiting; right 1-2 modified waiting; result 1-2\n"
		"conflict base 2-2; left 2-2 deleted waiting; right 2-3 inserted waiting; result 2-2\n", pView);
	AssertTrue(pView->TakeChange(1, TMS_Right));
	uiFirst = pText->GetUndoId();
	AssertTrue(pView->TakeChange(1, TMS_Left));
	AssertString("a\nb\nY\nc", sTest.Result());
	AssertTrue(pText->GetUndoId() != uiFirst);
	AssertTrue(pView->GetMerge()->GetChange(1)->IsResolved());
	AssertTrue(pText->Undo());
	AssertFalse(pView->GetMerge()->GetChange(1)->IsResolved());
	AssertString("a\nb\nY\nc", sTest.Result());

	//A state kept by whatever else has the result's text area is a step too: undone, the changes are as they were.
	AssertTrue(pView->TakeChange(1, TMS_Left));
	uiFirst = pText->GetUndoId();
	AssertTrue(pText->KeepUndoState());
	AssertTrue(pText->GetUndoId() != uiFirst);
	AssertTrue(pText->Undo());
	AssertSize(uiFirst, pText->GetUndoId());
	AssertTrue(pView->GetMerge()->GetChange(1)->IsResolved());
	AssertTrue(pText->Undo());
	AssertFalse(pView->GetMerge()->GetChange(1)->IsResolved());

	pText = NULL;
	pPanes = NULL;
	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// A hundred rows.  The left put ten in at row 30, the right changed row
// 60 to three, and both changed row 90 differently.  Shown, each pane is
// at the first change; scrolling any pane scrolls the other two; next and
// previous go over the changes that aren't resolved.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewScrolling(void)
{
	STestMergeView		sTest;
	Ptr<CMergeView>		pView;
	Ptr<CDiffPanes>		pPanes;
	CChars				szLeft;
	CChars				szBase;
	CChars				szRight;
	int32				iRow;
	int32				iHalf;
	int32				iQuarter;
	SInt32Vec2			sVec;

	sTest.Init(900, 240, NULL);
	pView = sTest.pView;
	pPanes = sTest.pPanes;

	szBase.Init();
	AppendTestDiffLines(&szBase, "a row long enough to scroll sideways ", 0, 100);
	szLeft.Init();
	AppendTestDiffLines(&szLeft, "a row long enough to scroll sideways ", 0, 30);
	AppendTestDiffLines(&szLeft, "the left's row ", 0, 10);
	AppendTestDiffLines(&szLeft, "a row long enough to scroll sideways ", 30, 90);
	szLeft.Append("the left's ninety\n");
	AppendTestDiffLines(&szLeft, "a row long enough to scroll sideways ", 91, 100);
	szRight.Init();
	AppendTestDiffLines(&szRight, "a row long enough to scroll sideways ", 0, 60);
	AppendTestDiffLines(&szRight, "the right's row ", 0, 3);
	AppendTestDiffLines(&szRight, "a row long enough to scroll sideways ", 61, 90);
	szRight.Append("the right's ninety\n");
	AppendTestDiffLines(&szRight, "a row long enough to scroll sideways ", 91, 100);
	sTest.Show(szLeft.Text(), szBase.Text(), szRight.Text());
	szRight.Kill();
	szLeft.Kill();
	szBase.Kill();
	AssertMergeViewChanges("change base 30-30; left 30-40 inserted waiting; right 30-30 unchanged; result 30-30\n"
		"change base 60-61; left 70-71 unchanged; right 60-63 modified waiting; result 60-61\n"
		"conflict base 90-91; left 100-101 modified waiting; right 92-93 modified waiting; result 90-91\n", pView);

	iRow = pPanes->GetRowHeight(TMP_Result);
	iHalf = pPanes->GetPane(TMP_Result)->GetActualSize().y / 2;
	iQuarter = pPanes->GetPane(TMP_Result)->GetActualSize().y / 4;
	AssertTrue(pPanes->GetPane(TMP_Result)->GetActualSize().y < 20 * iRow);

	//Shown, each pane is at the first change: its row there a quarter of the way down.
	AssertLSize(0, pView->GetCurrentChange());
	sVec = pPanes->GetPane(TMP_Left)->GetScrollPosition();
	AssertInt32Vec2(0, 30 * iRow - iQuarter, &sVec);
	sVec = pPanes->GetPane(TMP_Result)->GetScrollPosition();
	AssertInt32Vec2(0, 30 * iRow - iQuarter, &sVec);
	sVec = pPanes->GetPane(TMP_Right)->GetScrollPosition();
	AssertInt32Vec2(0, 30 * iRow - iQuarter, &sVec);

	//Only what can be seen has a shape and marks on a divider.
	AssertSize(1, pPanes->GetDividerDraw(TMS_Left)->NumShapes());
	AssertSize(2, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
	AssertSize(0, pPanes->GetDividerDraw(TMS_Right)->NumShapes());
	AssertSize(0, pPanes->GetDividerDraw(TMS_Right)->NumMarks());

	//The second change: each pane is scrolled to its own rows of it.
	AssertTrue(pView->NextDifference());
	sTest.pTestWindow->Layout();
	AssertLSize(1, pView->GetCurrentChange());
	sVec = pPanes->GetPane(TMP_Left)->GetScrollPosition();
	AssertInt32Vec2(0, 70 * iRow - iQuarter, &sVec);
	sVec = pPanes->GetPane(TMP_Result)->GetScrollPosition();
	AssertInt32Vec2(0, 60 * iRow - iQuarter, &sVec);
	sVec = pPanes->GetPane(TMP_Right)->GetScrollPosition();
	AssertInt32Vec2(0, 60 * iRow - iQuarter, &sVec);

	//F7 and Shift+F7 from in the view; there is none after the last or before the first.
	sTest.pTestWindow->GetFocus()->SetFocus(pView->GetResultArea());
	sTest.pTestWindow->InputCommand(CIC_NextDifference, true);
	sTest.pTestWindow->Layout();
	AssertLSize(2, pView->GetCurrentChange());
	sVec = pPanes->GetPane(TMP_Right)->GetScrollPosition();
	AssertInt32Vec2(0, 92 * iRow - iQuarter, &sVec);
	AssertFalse(pView->NextDifference());
	sTest.pTestWindow->InputCommand(CIC_PreviousDifference, true);
	sTest.pTestWindow->Layout();
	AssertLSize(1, pView->GetCurrentChange());

	//A change that is resolved is passed by.
	AssertTrue(pView->IgnoreChange(1, TMS_Right));
	AssertTrue(pView->NextDifference());
	AssertLSize(2, pView->GetCurrentChange());
	AssertTrue(pView->PreviousDifference());
	AssertLSize(0, pView->GetCurrentChange());
	AssertFalse(pView->PreviousDifference());
	sTest.pTestWindow->Layout();

	//The result scrolled by the user: the row at its middle is mapped to each side, which is scrolled to put that row
	//at its middle, and sideways as far.  Row 50 of the result is the left's row 60 and the right's row 50.
	pPanes->GetPane(TMP_Result)->SetScrollPosition(9, 50 * iRow - iHalf);
	sTest.pTestWindow->Layout();
	AssertLSize(MERGE_VIEW_NO_CHANGE, pView->GetCurrentChange());
	AssertDouble(50, pPanes->GetMiddleRow(TMP_Result), 6);
	sVec = pPanes->GetPane(TMP_Left)->GetScrollPosition();
	AssertInt32Vec2(9, 60 * iRow - iHalf, &sVec);
	sVec = pPanes->GetPane(TMP_Right)->GetScrollPosition();
	AssertInt32Vec2(9, 50 * iRow - iHalf, &sVec);

	//The left scrolled: its row 80 is the result's row 70 and the right's row 72.
	pPanes->GetPane(TMP_Left)->SetScrollPosition(0, 80 * iRow - iHalf);
	sTest.pTestWindow->Layout();
	sVec = pPanes->GetPane(TMP_Result)->GetScrollPosition();
	AssertInt32Vec2(0, 70 * iRow - iHalf, &sVec);
	sVec = pPanes->GetPane(TMP_Right)->GetScrollPosition();
	AssertInt32Vec2(0, 72 * iRow - iHalf, &sVec);
	sVec = pPanes->GetPane(TMP_Left)->GetScrollPosition();
	AssertInt32Vec2(0, 80 * iRow - iHalf, &sVec);

	//The right scrolled into the left's rows that the others haven't: they stay at the point the rows were put in at.
	pPanes->GetPane(TMP_Right)->SetScrollPosition(0, 20 * iRow - iHalf);
	sTest.pTestWindow->Layout();
	sVec = pPanes->GetPane(TMP_Result)->GetScrollPosition();
	AssertInt32Vec2(0, 20 * iRow - iHalf, &sVec);
	sVec = pPanes->GetPane(TMP_Left)->GetScrollPosition();
	AssertInt32Vec2(0, 20 * iRow - iHalf, &sVec);

	//Once the user has scrolled, next and previous go from a quarter of the way down the result.
	pPanes->GetPane(TMP_Result)->SetScrollPosition(0, 50 * iRow);
	sTest.pTestWindow->Layout();
	AssertLSize(MERGE_VIEW_NO_CHANGE, pView->GetCurrentChange());
	AssertTrue(pView->NextDifference());
	AssertLSize(2, pView->GetCurrentChange());
	sTest.pTestWindow->Layout();
	pPanes->GetPane(TMP_Result)->SetScrollPosition(0, 50 * iRow);
	sTest.pTestWindow->Layout();
	AssertTrue(pView->PreviousDifference());
	AssertLSize(0, pView->GetCurrentChange());

	pPanes = NULL;
	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// What has been dealt with drawn, as IntelliJ IDEA's merge tool outlines
// it: the row the left changed taken, the conflict resolved using the
// right and the row the right took out ignored.  Each has a dotted line
// above and below its rows in the result and in its side, one line where
// it has no rows, and a dotted shape on the divider; the conflict's left,
// which was ignored, is outlined too.  The two changes still waiting are
// as they were.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewResolved(void)
{
	CFileUtil	cFileUtil;
	char*		szDirectory;

	szDirectory = (char*)"Output" _FS_ "MergeViewResolved";
	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	{
		STestMergeView		sTest;
		Ptr<CMergeView>		pView;
		Ptr<CDiffPanes>		pPanes;
		Ptr<CTextArea>		pText;

		sTest.Init(900, 280, szDirectory);
		pView = sTest.pView;
		pPanes = sTest.pPanes;
		sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);
		AssertTrue(pView->TakeChange(1, TMS_Left));
		AssertTrue(pView->ResolveChangeUsing(3, TMS_Right));
		AssertTrue(pView->IgnoreChange(4, TMS_Right));
		sTest.pTestWindow->Layout();
		AssertString("int a;\nint b;\nlong c;\nint d;\nint e;\nint f;\nint gr;\nint h;\nint i;\nint j;", sTest.Result());
		AssertString("2 changes", pView->GetCountLabel()->GetText());

		//The result: the row to put in and the row both changed are waiting; the three dealt with have two dotted lines
		//each, in the colour of their shapes' outlines.
		pText = pView->GetResultArea();
		AssertSize(8, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Boundary, 1, 1, pText->GetBackground(0));
		AssertFalse(pText->GetBackground(0)->bDotted);
		AssertTextAreaBackground(TAB_Boundary, 2, 2, pText->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 3, 3, pText->GetBackground(2));
		AssertTrue(pText->GetBackground(1)->bDotted);
		AssertTrue(sTest.sColours.GetOutline(TMK_Modified, false) == pText->GetBackground(1)->sColour);
		AssertTextAreaBackground(TAB_Lines, 4, 5, pText->GetBackground(3));
		AssertTextAreaBackground(TAB_Boundary, 6, 6, pText->GetBackground(4));
		AssertTextAreaBackground(TAB_Boundary, 7, 7, pText->GetBackground(5));
		AssertTrue(sTest.sColours.sConflictOutline == pText->GetBackground(4)->sColour);
		AssertTextAreaBackground(TAB_Boundary, 8, 8, pText->GetBackground(6));
		AssertTextAreaBackground(TAB_Boundary, 9, 9, pText->GetBackground(7));
		AssertTrue(sTest.sColours.GetOutline(TMK_Deleted, false) == pText->GetBackground(6)->sColour);

		//The right, which has no row of what it took out: one dotted line where the row was.
		pText = pView->GetEditor(TMP_Right)->GetTextArea();
		AssertSize(5, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 4, 5, pText->GetBackground(0));
		AssertTextAreaBackground(TAB_Boundary, 6, 6, pText->GetBackground(2));
		AssertTextAreaBackground(TAB_Boundary, 7, 7, pText->GetBackground(3));
		AssertTextAreaBackground(TAB_Boundary, 8, 8, pText->GetBackground(4));
		AssertTrue(pText->GetBackground(4)->bDotted);
		AssertSize(3, pView->GetEditor(TMP_Right)->NumChangeBars());
		AssertFalse(pView->GetEditor(TMP_Right)->GetChangeBar(0)->bOutline);
		AssertTrue(pView->GetEditor(TMP_Right)->GetChangeBar(1)->bOutline);
		AssertTrue(pView->GetEditor(TMP_Right)->GetChangeBar(2)->bOutline);

		//The dividers: a shape for every change the side made, dotted for a side dealt with; marks only for those waiting.
		AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumShapes());
		AssertFalse(pPanes->GetDividerDraw(TMS_Left)->GetShape(0)->bDotted);
		AssertTrue(pPanes->GetDividerDraw(TMS_Left)->GetShape(1)->bDotted);
		AssertFalse(pPanes->GetDividerDraw(TMS_Left)->GetShape(2)->bDotted);
		AssertTrue(pPanes->GetDividerDraw(TMS_Left)->GetShape(3)->bDotted);
		AssertSize(4, pPanes->GetDividerDraw(TMS_Left)->NumMarks());
		AssertSize(3, pPanes->GetDividerDraw(TMS_Right)->NumShapes());
		AssertFalse(pPanes->GetDividerDraw(TMS_Right)->GetShape(0)->bDotted);
		AssertTrue(pPanes->GetDividerDraw(TMS_Right)->GetShape(1)->bDotted);
		AssertTrue(pPanes->GetDividerDraw(TMS_Right)->GetShape(2)->bDotted);
		AssertSize(2, pPanes->GetDividerDraw(TMS_Right)->NumMarks());

		sTest.pTestWindow->Show();

		pText = NULL;
		pPanes = NULL;
		pView = NULL;
		sTest.Kill();
	}

	AssertDirectory("Input" _FS_ "MergeViewResolved", szDirectory);
	AssertLabelObjectsRemoved();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The keys that take and ignore a side of the change the caret is in,
// from wherever the focus is in the view.  Showing the texts and going to
// a difference put each pane's caret on the change gone to, so the keys
// are for it; with the caret moved by hand they are for the change its row
// is in, in the pane with the focus.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewCaretKeys(void)
{
	STestMergeView		sTest;
	Ptr<CMergeView>		pView;
	Ptr<CTextArea>		pResult;
	Ptr<CTextArea>		pLeft;
	Ptr<CTextArea>		pRight;

	sTest.Init(900, 280, NULL);
	pView = sTest.pView;
	pResult = pView->GetResultArea();
	pLeft = pView->GetEditor(TMP_Left)->GetTextArea();
	pRight = pView->GetEditor(TMP_Right)->GetTextArea();
	sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);

	//Shown, the carets are on the first change: the row the left put in, above the result's second row.
	AssertSize(pLeft->GetLineStart(1), pLeft->GetCaretPosition());
	AssertSize(pResult->GetLineStart(1), pResult->GetCaretPosition());
	AssertSize(pRight->GetLineStart(1), pRight->GetCaretPosition());
	AssertLSize(0, pView->FindChangeAtCaret(TMS_Left));
	AssertLSize(MERGE_VIEW_NO_CHANGE, pView->FindChangeAtCaret(TMS_Right));

	//The right didn't change it, so its keys do nothing.
	sTest.pTestWindow->GetFocus()->SetFocus(pResult);
	sTest.pTestWindow->InputCommand(CIC_AcceptRightChange, true);
	sTest.pTestWindow->InputCommand(CIC_IgnoreRightChange, true);
	AssertFalse(pView->TakeChangeAtCaret(TMS_Right));
	AssertString(TEST_MERGE_BASE, sTest.Result());
	AssertSize(1, sTest.cWatcher.muiCalls);
	AssertFalse(pView->IsTouched());

	//Control+Alt+R takes the left's row.
	sTest.pTestWindow->InputCommand(CIC_AcceptLeftChange, true);
	sTest.pTestWindow->Layout();
	AssertString("int a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertTrue(TMA_Taken == pView->GetMerge()->GetChange(0)->aeState[TMS_Left]);
	AssertSize(2, sTest.cWatcher.muiCalls);
	AssertLSize(MERGE_VIEW_NO_CHANGE, pView->FindChangeAtCaret(TMS_Left));

	//F7 goes to the row the left changed, and the carets with it; Control+Alt+Shift+R ignores it.
	sTest.pTestWindow->InputCommand(CIC_NextDifference, true);
	sTest.pTestWindow->Layout();
	AssertLSize(1, pView->GetCurrentChange());
	AssertSize(pLeft->GetLineStart(3), pLeft->GetCaretPosition());
	AssertSize(pResult->GetLineStart(3), pResult->GetCaretPosition());
	AssertSize(pRight->GetLineStart(2), pRight->GetCaretPosition());
	AssertLSize(1, pView->FindChangeAtCaret(TMS_Left));
	sTest.pTestWindow->InputCommand(CIC_IgnoreLeftChange, true);
	sTest.pTestWindow->Layout();
	AssertTrue(TMA_Ignored == pView->GetMerge()->GetChange(1)->aeState[TMS_Left]);
	AssertString("int a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint g;\nint h;\nint i;\nint j;", sTest.Result());
	AssertSize(3, sTest.cWatcher.muiCalls);

	//The caret put in the middle of the conflict's row on the right, with the focus there: the keys are for the conflict,
	//either side of it.  Its left ignored and its right taken, it is resolved.
	sTest.pTestWindow->GetFocus()->SetFocus(pRight);
	pRight->SetCaretPosition(pRight->GetLineStart(6) + 4);
	AssertLSize(3, pView->FindChangeAtCaret(TMS_Left));
	AssertLSize(3, pView->FindChangeAtCaret(TMS_Right));
	sTest.pTestWindow->InputCommand(CIC_IgnoreLeftChange, true);
	AssertTrue(TMA_Ignored == pView->GetMerge()->GetChange(3)->aeState[TMS_Left]);
	AssertLSize(MERGE_VIEW_NO_CHANGE, pView->FindChangeAtCaret(TMS_Left));
	sTest.pTestWindow->InputCommand(CIC_AcceptRightChange, true);
	sTest.pTestWindow->Layout();
	AssertTrue(pView->GetMerge()->GetChange(3)->IsResolved());
	AssertString("int a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint gr;\nint h;\nint i;\nint j;", sTest.Result());
	AssertSize(5, sTest.cWatcher.muiCalls);

	//The caret on a row of no change: nothing is done.
	pRight->SetCaretPosition(0);
	AssertLSize(MERGE_VIEW_NO_CHANGE, pView->FindChangeAtCaret(TMS_Right));
	sTest.pTestWindow->InputCommand(CIC_AcceptRightChange, true);
	AssertFalse(pView->IgnoreChangeAtCaret(TMS_Right));
	AssertSize(5, sTest.cWatcher.muiCalls);

	//The row the right took out has no row on the right: the caret on the row it was above is in it there, and in the
	//result on the row itself.
	pRight->SetCaretPosition(pRight->GetLineStart(8));
	AssertLSize(4, pView->FindChangeAtCaret(TMS_Right));
	sTest.pTestWindow->GetFocus()->SetFocus(pResult);
	pResult->SetCaretPosition(pResult->GetLineStart(9) + 2);
	AssertLSize(4, pView->FindChangeAtCaret(TMS_Right));
	AssertTrue(pView->TakeChangeAtCaret(TMS_Right));
	AssertString("int a;\nint mine;\nint b;\nint c;\nint d;\nint e;\nint f;\nint gr;\nint h;\nint j;", sTest.Result());

	//Each key was one step of the result's history.
	AssertTrue(pResult->Undo());
	AssertTrue(pResult->Undo());
	AssertTrue(pResult->Undo());
	AssertTrue(pResult->Undo());
	AssertTrue(pResult->Undo());
	AssertFalse(pView->IsTouched());
	AssertString(TEST_MERGE_BASE, sTest.Result());

	pRight = NULL;
	pLeft = NULL;
	pResult = NULL;
	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer resting on a divider's mark says what a press there does:
// a cross ignores, a chevron accepts, and a conflict's chevron says what
// Control with the press does.  Off the marks there is no tip.
//
//////////////////////////////////////////////////////////////////////////
void TestMergeViewToolTips(void)
{
	STestMergeView		sTest;
	Ptr<CMergeView>		pView;
	Ptr<CDiffPanes>		pPanes;
	Ptr<CToolTips>		pToolTips;
	SDiffDividerMark*	psMark;
	SInt32Vec2			sPosition;
	CChars				szTip;
	int64				iNow;

	sTest.Init(900, 280, NULL);
	pView = sTest.pView;
	pPanes = sTest.pPanes;
	pToolTips = OTMalloc<CToolTips>(sTest.pTestWindow, CJewelTheme::CreateDarkTheme(sTest.pTestWindow, ReadLabelFont()));
	sTest.pTestWindow->SetToolTips(pToolTips);
	sTest.Show(TEST_MERGE_LEFT, TEST_MERGE_BASE, TEST_MERGE_RIGHT);

	//The cross of the row the left put in, shown by the window's tool tips once the pointer has rested there.
	sPosition = pPanes->GetDivider(TMS_Left)->GetPosition();
	psMark = sTest.GetMark(TMS_Left, 0);
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY));
	iNow = 1000;
	pToolTips->PointerMoved(sTest.pTestWindow->GetFocus()->GetMouseOverComponent(), iNow);
	AssertTrue(pToolTips->GetTipped() == pView);
	AssertTrue(pToolTips->ShowIfDue(iNow + pToolTips->GetDelay()));
	AssertString("Ignore", pToolTips->GetText());

	//Its chevron is another tip of the same view, so the wait starts again.
	psMark = sTest.GetMark(TMS_Left, 1);
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY));
	iNow = 5000;
	pToolTips->PointerMoved(sTest.pTestWindow->GetFocus()->GetMouseOverComponent(), iNow);
	AssertFalse(pToolTips->IsShown());
	AssertTrue(pToolTips->ShowIfDue(iNow + pToolTips->GetDelay()));
	AssertString("Accept", pToolTips->GetText());

	//The conflict's chevrons.
	szTip.Init();
	psMark = sTest.GetMark(TMS_Left, 7);
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY));
	AssertTrue(pView->GetToolTip(&szTip));
	AssertString("Accept (Control+Click: Resolve Using Left)", szTip.Text());
	szTip.Clear();
	sPosition = pPanes->GetDivider(TMS_Right)->GetPosition();
	psMark = sTest.GetMark(TMS_Right, 3);
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY));
	AssertTrue(pView->GetToolTip(&szTip));
	AssertString("Accept (Control+Click: Resolve Using Right)", szTip.Text());
	szTip.Clear();
	psMark = sTest.GetMark(TMS_Right, 2);
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY));
	AssertTrue(pView->GetToolTip(&szTip));
	AssertString("Ignore", szTip.Text());
	szTip.Clear();

	//On a divider away from its marks, and on the result, there is none.
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + DIFF_PANES_DIVIDER_WIDTH / 2, sPosition.y + 2));
	AssertFalse(pView->GetToolTip(&szTip));
	sPosition = pView->GetResultArea()->GetPosition();
	MoveTo(sTest.pTestWindow, SInt32Vec2(sPosition.x + 20, sPosition.y + 20));
	AssertFalse(pView->GetToolTip(&szTip));
	AssertString("", szTip.Text());
	szTip.Kill();

	sTest.pTestWindow->SetToolTips(NULL);
	pToolTips = NULL;
	pPanes = NULL;
	pView = NULL;
	sTest.Kill();
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMergeView(void)
{
	BeginTests();
	ObjectsInit();

	TestMergeViewShown();
	TestMergeViewResolved();
	TestMergeViewPresses();
	TestMergeViewCaretKeys();
	TestMergeViewToolTips();
	TestMergeViewApplyNonConflicting();
	TestMergeViewSimpleConflicts();
	TestMergeViewUndo();
	TestMergeViewScrolling();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

