#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/DiffPanes.h"
#include "WindowLib/DiffViewColours.h"
#include "WindowLib/JewelTheme.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertFile.h"
#include "TestLib/AssertGeometric.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"
#include "TestTextArea.h"
#include "TestTextAreaBackgrounds.h"


//////////////////////////////////////////////////////////////////////////
//
// Counts the panes' scroll events and keeps the pane of the last.
//
//////////////////////////////////////////////////////////////////////////
class CTestDiffPanesWatcher
{
public:
	size	muiCalls;
	size	muiPane;

	void Init(void)
	{
		muiCalls = 0;
		muiPane = (size)-1;
	}

	void Scrolled(CDiffPanes* pcPanes, size uiPane)
	{
		muiCalls++;
		muiPane = uiPane;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Three panes with a divider between each two, the middle one editable.
// The left has two rows the middle hasn't (a band on the left, a thin line
// in the middle where they would be) and the right has three rows for the
// middle's two (a band in each), each joined by a shape on the divider
// between its panes.
//
//////////////////////////////////////////////////////////////////////////
void TestDiffPanesShown(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char*						szDirectory;

	szDirectory = (char*)"Output" _FS_ "DiffPanes";
	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CDiffPanes>				pPanes;
		Ptr<CTextArea>				pText;
		SDiffViewColours			sColours;
		CArrayDiffDividerRows		asRows;
		size						i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 900, 200, szDirectory);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Diff Panes Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		sColours.Init(&pTheme);
		pPanes = OTMalloc<CDiffPanes>(pTestWindow, pTheme, ReadLabelFont(), CreateMonoTextAreaFamily(15.0f), 3, sColours.sDivider);
		pPanes->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pPanes);

		AssertSize(3, pPanes->NumPanes());
		AssertSize(2, pPanes->NumDividers());
		for (i = 0; i < 3; i++)
		{
			pText = pPanes->GetEditor(i)->GetTextArea();
			pText->SetColour(Set32BitColour((uint8)0xBC, (uint8)0xBE, (uint8)0xC4));
			AssertFalse(pText->IsEditable());
			AssertTrue(pPanes->GetPane(i)->GetContent() == pPanes->GetEditor(i));
		}
		pPanes->SetEditable(1, true);
		AssertTrue(pPanes->GetEditor(1)->GetTextArea()->IsEditable());
		AssertFalse(pPanes->IsLaidOut());

		pPanes->GetTitle(0)->SetText("Yours");
		pPanes->GetTitle(1)->SetText("Result");
		pPanes->GetTitle(2)->SetText("Theirs");
		pPanes->GetEditor(0)->GetTextArea()->SetText("int a;\nint mine;\nint own;\nint b;\nint c;\nint d;");
		pPanes->GetEditor(1)->GetTextArea()->SetText("int a;\nint b;\nint c;\nint d;");
		pPanes->GetEditor(2)->GetTextArea()->SetText("int a;\nint b;\nlong c;\nlong e;\nint d;");

		//The left's two rows and where they would be in the middle; the middle's row and the right's two.
		pPanes->AddBand(0, 1, 3, sColours.GetLines(TDBT_Inserted), sColours.GetChanges(TDBT_Inserted));
		pPanes->AddBand(1, 1, 1, sColours.GetLines(TDBT_Inserted), sColours.GetChanges(TDBT_Inserted));
		pPanes->AddBand(1, 2, 3, sColours.GetLines(TDBT_Modified), sColours.GetChanges(TDBT_Modified));
		pPanes->AddBand(2, 2, 4, sColours.GetLines(TDBT_Modified), sColours.GetChanges(TDBT_Modified));

		pText = pPanes->GetEditor(0)->GetTextArea();
		AssertSize(1, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 1, 3, pText->GetBackground(0));
		AssertSize(1, pPanes->GetEditor(0)->NumChangeBars());
		pText = pPanes->GetEditor(1)->GetTextArea();
		AssertSize(2, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Boundary, 1, 1, pText->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 2, 3, pText->GetBackground(1));
		AssertSize(2, pPanes->GetEditor(1)->NumChangeBars());
		pText = pPanes->GetEditor(2)->GetTextArea();
		AssertSize(1, pText->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 2, 4, pText->GetBackground(0));

		pTestWindow->Layout();
		AssertTrue(pPanes->IsLaidOut());

		//Each divider's shapes are from the rows of the panes either side of it.
		asRows.Init();
		asRows.Add()->Init(1, 3, 1, 1, sColours.GetShape(TDBT_Inserted), sColours.GetOutline(TDBT_Inserted));
		AssertTrue(pPanes->SetDividerRows(0, &asRows));
		AssertFalse(pPanes->SetDividerRows(0, &asRows));
		asRows.Kill();
		asRows.Init();
		asRows.Add()->Init(2, 3, 2, 4, sColours.GetShape(TDBT_Modified), sColours.GetOutline(TDBT_Modified));
		AssertTrue(pPanes->SetDividerRows(1, &asRows));
		asRows.Kill();
		AssertSize(1, pPanes->GetDividerDraw(0)->NumShapes());
		AssertDouble(pPanes->GetRowTop(0, 1) - pPanes->GetDivider(0)->GetPosition().y, pPanes->GetDividerDraw(0)->GetShape(0)->fLeftTop, 6);
		AssertDouble(pPanes->GetDividerDraw(0)->GetShape(0)->fLeftTop + 2 * pPanes->GetRowHeight(0), pPanes->GetDividerDraw(0)->GetShape(0)->fLeftBottom, 6);
		AssertDouble(pPanes->GetDividerDraw(0)->GetShape(0)->fRightTop, pPanes->GetDividerDraw(0)->GetShape(0)->fRightBottom, 6);
		AssertSize(1, pPanes->GetDividerDraw(1)->NumShapes());
		AssertDouble(pPanes->GetDividerDraw(1)->GetShape(0)->fRightTop + 2 * pPanes->GetRowHeight(2), pPanes->GetDividerDraw(1)->GetShape(0)->fRightBottom, 6);

		pTestWindow->Show();

		//A pane's bands go, the other panes' stay.
		pPanes->ClearBands(1);
		AssertSize(0, pPanes->GetEditor(1)->GetTextArea()->NumBackgrounds());
		AssertSize(0, pPanes->GetEditor(1)->NumChangeBars());
		AssertSize(1, pPanes->GetEditor(0)->GetTextArea()->NumBackgrounds());
		AssertSize(1, pPanes->GetEditor(2)->NumChangeBars());

		pText = NULL;
		pPanes = NULL;
		pTheme = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	pNativeFactory = NULL;
	AssertDirectory("Input" _FS_ "DiffPanes", szDirectory);
	AssertLabelObjectsRemoved();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Appends szPrefix and n for rows n from 0 up to uiEnd.
//
//////////////////////////////////////////////////////////////////////////
void AppendTestDiffPanesRows(CChars* psz, const char* szPrefix, size uiEnd)
{
	size	i;

	for (i = 0; i < uiEnd; i++)
	{
		psz->Append(szPrefix);
		psz->Append((uint32)i);
		psz->Append('\n');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pane scrolled by the panes (to a position, to a row a quarter of the
// way down, to a row at its middle) doesn't call the scroll event; one
// scrolled any other way does, with its index.  Once the panes' scrolls
// are forgotten the next is taken for the user's.  A divider has shapes
// only for the rows that can be seen either side of it.
//
//////////////////////////////////////////////////////////////////////////
void TestDiffPanesScrolling(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CDiffPanes>				pPanes;
		SDiffViewColours			sColours;
		CTestDiffPanesWatcher		cWatcher;
		CArrayDiffDividerRows		asRows;
		CChars						szText;
		size						i;
		int32						iRow;
		int32						iHalf;
		int32						iQuarter;
		SInt32Vec2					sVec;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 600, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Diff Panes Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		sColours.Init(&pTheme);
		pPanes = OTMalloc<CDiffPanes>(pTestWindow, pTheme, ReadLabelFont(), CreateMonoTextAreaFamily(15.0f), 3, sColours.sDivider);
		pPanes->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pPanes);
		cWatcher.Init();
		pPanes->GetScrollEvent()->Add(&cWatcher, &CTestDiffPanesWatcher::Scrolled);

		szText.Init();
		AppendTestDiffPanesRows(&szText, "a row long enough to scroll sideways ", 100);
		for (i = 0; i < 3; i++)
		{
			pPanes->GetEditor(i)->GetTextArea()->SetText(szText.Text());
		}
		szText.Kill();
		pTestWindow->Layout();

		iRow = pPanes->GetRowHeight(0);
		iHalf = pPanes->GetPane(0)->GetActualSize().y / 2;
		iQuarter = pPanes->GetPane(0)->GetActualSize().y / 4;
		AssertTrue(pPanes->GetPane(0)->GetActualSize().y < 20 * iRow);
		AssertSize(0, cWatcher.muiCalls);

		//Scrolled by the panes: no event.
		pPanes->ScrollTo(1, 0, 10 * iRow);
		pTestWindow->Layout();
		sVec = pPanes->GetPane(1)->GetScrollPosition();
		AssertInt32Vec2(0, 10 * iRow, &sVec);
		AssertSize(0, cWatcher.muiCalls);

		pPanes->ScrollToRow(0, 0, 40);
		pTestWindow->Layout();
		sVec = pPanes->GetPane(0)->GetScrollPosition();
		AssertInt32Vec2(0, 40 * iRow - iQuarter, &sVec);
		AssertDouble(40, pPanes->GetFocusRow(0), 6);
		AssertSize(0, cWatcher.muiCalls);

		pPanes->ScrollToMiddle(2, 7, 50.0);
		pTestWindow->Layout();
		sVec = pPanes->GetPane(2)->GetScrollPosition();
		AssertInt32Vec2(7, 50 * iRow - iHalf, &sVec);
		AssertDouble(50, pPanes->GetMiddleRow(2), 6);
		AssertSize(0, cWatcher.muiCalls);

		//Scrolled any other way: the event, with the pane.
		pPanes->GetPane(2)->SetScrollPosition(0, 5 * iRow);
		pTestWindow->Layout();
		AssertSize(1, cWatcher.muiCalls);
		AssertSize(2, cWatcher.muiPane);
		pPanes->GetPane(0)->SetScrollPosition(0, 6 * iRow);
		pTestWindow->Layout();
		AssertSize(2, cWatcher.muiCalls);
		AssertSize(0, cWatcher.muiPane);

		//Scrolled by the panes to where it is already, nothing is expected, so the next scroll is the user's.
		pPanes->ScrollTo(0, 0, 6 * iRow);
		pTestWindow->Layout();
		AssertSize(2, cWatcher.muiCalls);
		pPanes->GetPane(0)->SetScrollPosition(0, 7 * iRow);
		pTestWindow->Layout();
		AssertSize(3, cWatcher.muiCalls);

		//The panes' scroll forgotten before the pane says it scrolled.
		pPanes->ScrollTo(1, 0, 20 * iRow);
		pPanes->ForgetScrolls();
		pTestWindow->Layout();
		AssertSize(4, cWatcher.muiCalls);
		AssertSize(1, cWatcher.muiPane);

		//Panes 1 and 2 are at rows 20 and 5: the rows about 20 can be seen in the first, those about 5 in the second,
		//and rows 60 to 62 in neither.
		asRows.Init();
		asRows.Add()->Init(4, 6, 21, 23, sColours.GetShape(TDBT_Modified), sColours.GetOutline(TDBT_Modified));
		asRows.Add()->Init(60, 62, 60, 62, sColours.GetShape(TDBT_Modified), sColours.GetOutline(TDBT_Modified));
		AssertTrue(pPanes->SetDividerRows(1, &asRows));
		asRows.Kill();
		AssertSize(1, pPanes->GetDividerDraw(1)->NumShapes());
		AssertDouble(pPanes->GetRowTop(2, 21) - pPanes->GetDivider(1)->GetPosition().y, pPanes->GetDividerDraw(1)->GetShape(0)->fRightTop, 6);
		AssertTrue(pPanes->GetDividerDraw(1)->GetShape(0)->fLeftBottom < 0);
		AssertSize(0, pPanes->GetDividerDraw(0)->NumShapes());

		pPanes->GetScrollEvent()->Remove(&cWatcher);
		pPanes = NULL;
		pTheme = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiffPanes(void)
{
	BeginTests();
	ObjectsInit();

	TestDiffPanesShown();
	TestDiffPanesScrolling();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
