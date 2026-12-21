#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/CodeEditor.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/ToolTips.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertFile.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"
#include "TestTextArea.h"
#include "TestTextAreaBackgrounds.h"


#define TEST_CHANGE_MODIFIED	Set32BitColour((uint8)0x37, (uint8)0x5F, (uint8)0xAD)
#define TEST_CHANGE_ADDED		Set32BitColour((uint8)0x54, (uint8)0x91, (uint8)0x59)
#define TEST_CHANGE_REMOVED		Set32BitColour((uint8)0x86, (uint8)0x8A, (uint8)0x91)


//////////////////////////////////////////////////////////////////////////
//
// A component that only wants to be iHeight high, to go under a line.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFillContainer> CreateCodeEditorLineComponent(Ptr<CWindow> pWindow, int32 iHeight)
{
	Ptr<CFillContainer>	pComponent;

	pComponent = OTMalloc<CFillContainer>(pWindow);
	pComponent->SetDesiredSize(-1, iHeight);
	return pComponent;
}


//Keeps the lines the gutter was clicked next to.
class CTestCodeEditorListener
{
public:
	size	muiClicks;
	size	muiLine;
	size	muiColumn;

	void Init(void)
	{
		muiClicks = 0;
		muiLine = MAX_SIZE;
		muiColumn = MAX_SIZE;
	}

	void GutterClicked(CCodeEditor* pcEditor, size uiLine)
	{
		muiClicks++;
		muiLine = uiLine;
	}

	void IconClicked(CCodeEditor* pcEditor, SInt32Vec2 sIcon)
	{
		muiClicks++;
		muiLine = (size)sIcon.y;
		muiColumn = (size)sIcon.x;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The code's selection, and its caret.
//
//////////////////////////////////////////////////////////////////////////
void AssertCodeEditorSelection(Ptr<CCodeEditor> pEditor, size uiExpectedStart, size uiExpectedEnd, size uiExpectedCaret)
{
	size	uiStart;
	size	uiEnd;

	pEditor->GetTextArea()->GetSelection(&uiStart, &uiEnd);
	AssertSize(uiExpectedStart, uiStart);
	AssertSize(uiExpectedEnd, uiEnd);
	AssertSize(uiExpectedCaret, pEditor->GetTextArea()->GetCaretPosition());
}


//////////////////////////////////////////////////////////////////////////
//
// The top of line uiLine of pTextArea, relative to the window.
//
//////////////////////////////////////////////////////////////////////////
int32 CodeEditorLineTop(Ptr<CTextArea> pTextArea, size uiLine)
{
	CInt32Rect	cLine;

	if (!pTextArea->GetLineBounds(uiLine, &cLine))
	{
		return -1;
	}
	return pTextArea->GetPosition().y + cLine.GetTop();
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter numbers the lines, right aligned after a column for marks,
// and is as wide as its widest number needs.  The code is to its right.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorGutter(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		int32						iCell;
		int32						iLine;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pTestWindow->Layout();

		pTextArea = pEditor->GetTextArea();
		iCell = (int32)pTextArea->GetFont()->GetAverageWidth();
		iLine = pTextArea->GetFont()->GetLineHeight();

		AssertString(" 1 \n 2 \n 3 ", pEditor->GetGutter()->GetText());
		AssertInt(3 * iCell, pEditor->GetGutterWidth());
		AssertInt(pEditor->GetPosition().x + 3 * iCell, pTextArea->GetPosition().x);
		AssertInt(3 * iLine, pEditor->GetDesiredSize().y);
		AssertFalse(pEditor->GetGutter()->CanGetFocus());

		//Ten lines need two digits; the gutter widens and the code moves right.
		pTextArea->SetText("1\n2\n3\n4\n5\n6\n7\n8\n9\n10");
		pTestWindow->Layout();
		AssertString("  1 \n  2 \n  3 \n  4 \n  5 \n  6 \n  7 \n  8 \n  9 \n 10 ", pEditor->GetGutter()->GetText());
		AssertInt(4 * iCell, pEditor->GetGutterWidth());
		AssertInt(pEditor->GetPosition().x + 4 * iCell, pTextArea->GetPosition().x);

		//Back to one digit when lines are deleted.
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->DeleteLine();
		pTestWindow->Layout();
		AssertSize(9, pTextArea->NumLines());
		AssertInt(3 * iCell, pEditor->GetGutterWidth());

		//The gutter is tiles when the code is.
		AssertFalse(pEditor->GetGutter()->IsDrawnAsTiles());
		pTextArea->SetTiledText(true);
		pTestWindow->Layout();
		AssertTrue(pTextArea->IsDrawnAsTiles());
		AssertTrue(pEditor->GetGutter()->IsDrawnAsTiles());

		pTextArea = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A line's note (as a profiler's cycles) goes after its number, right
// aligned in a column as wide as the longest; the code moves right for
// it.  A line with none has spaces; with no notes there is no column.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorLineNotes(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		int32						iCell;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pTestWindow->Layout();
		pTextArea = pEditor->GetTextArea();
		iCell = (int32)pTextArea->GetFont()->GetAverageWidth();

		pEditor->SetLineNote(0, "1.2k");
		pEditor->SetLineNote(2, "37");
		pTestWindow->Layout();
		AssertString(" 1 1.2k \n 2      \n 3   37 ", pEditor->GetGutter()->GetText());
		AssertString("1.2k", pEditor->GetLineNote(0));
		AssertString("", pEditor->GetLineNote(1));
		AssertString("", pEditor->GetLineNote(9));
		AssertInt(8 * iCell, pEditor->GetGutterWidth());
		AssertInt(pEditor->GetPosition().x + 8 * iCell, pTextArea->GetPosition().x);

		//A note emptied: the column is as wide as the longest left.
		pEditor->SetLineNote(0, "");
		pTestWindow->Layout();
		AssertString(" 1    \n 2    \n 3 37 ", pEditor->GetGutter()->GetText());

		pEditor->ClearLineNotes();
		pTestWindow->Layout();
		AssertString(" 1 \n 2 \n 3 ", pEditor->GetGutter()->GetText());
		AssertInt(3 * iCell, pEditor->GetGutterWidth());

		pTextArea = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Annotations, as Annotate with Git Blame shows them: a column after the
// icons, as wide as the longest and a space, there from the first set.
// A press on one calls the annotation click event; resting on one shows
// its tip, another line's afresh, and a line without a tip shows none.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorAnnotations(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pGutter;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CToolTips>				pToolTips;
		CTestCodeEditorListener		cAnnotations;
		CTestCodeEditorListener		cIcons;
		CTestCodeEditorListener		cGutter;
		CChars						szTip;
		int32						iCell;
		int32						iLine;
		int32						iTop;
		int32						iLeft;
		int64						iNow;
		size						uiLine;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 400, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pEditor->SetIconColumns(1);
		pTestWindow->Layout();
		pGutter = pEditor->GetGutter();
		iCell = (int32)pGutter->GetFont()->GetAverageWidth();
		iLine = pGutter->GetFont()->GetLineHeight();
		iTop = pGutter->GetPosition().y;
		iLeft = pGutter->GetPosition().x;
		AssertString("  1 \n  2 \n  3 ", pGutter->GetText());
		AssertFalse(pEditor->HasAnnotations());

		pEditor->SetLineAnnotation(0, "2026-01-02 Ann", "abc123 Ann\nFirst", TEST_CHANGE_ADDED);
		pEditor->SetLineAnnotation(1, "", NULL, 0);
		pEditor->SetLineAnnotation(2, "2025-03-04 Bo", "def456 Bo\nSecond", 0);
		pTestWindow->Layout();
		AssertTrue(pEditor->HasAnnotations());
		AssertString(" 2026-01-02 Ann  1 \n                 2 \n 2025-03-04 Bo   3 ", pGutter->GetText());
		AssertString("2026-01-02 Ann", pEditor->GetLineAnnotation(0));
		AssertString("", pEditor->GetLineAnnotation(1));
		AssertString("", pEditor->GetLineAnnotation(9));
		AssertInt(19 * iCell, pEditor->GetGutterWidth());

		//A press on an annotation, or the space after the longest, says its line; the icon and mark columns are still theirs.
		cAnnotations.Init();
		cIcons.Init();
		cGutter.Init();
		pEditor->GetAnnotationClickEvent()->Add(&cAnnotations, &CTestCodeEditorListener::GutterClicked);
		pEditor->GetIconClickEvent()->Add(&cIcons, &CTestCodeEditorListener::IconClicked);
		pEditor->GetGutterClickEvent()->Add(&cGutter, &CTestCodeEditorListener::GutterClicked);
		pTestWindow->PointerMoved(iLeft + 4 * iCell + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cAnnotations.muiClicks);
		AssertSize(2, cAnnotations.muiLine);
		pTestWindow->PointerMoved(iLeft + 15 * iCell + iCell / 2, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(2, cAnnotations.muiClicks);
		AssertSize(0, cAnnotations.muiLine);
		pTestWindow->PointerMoved(iLeft + iCell / 2, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cIcons.muiClicks);
		pTestWindow->PointerMoved(iLeft + 16 * iCell + iCell / 2, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cGutter.muiClicks);
		AssertSize(0, cGutter.muiLine);
		AssertSize(2, cAnnotations.muiClicks);

		//The tip of the line under the pointer, and none off the column or on a line without one.
		szTip.Init();
		pTestWindow->PointerMoved(iLeft + 3 * iCell, iTop + iLine / 2);
		AssertInt(CEGC_Annotation, pEditor->FindPointerColumn(&uiLine));
		AssertSize(0, uiLine);
		AssertTrue(pEditor->GetToolTip(&szTip));
		AssertString("abc123 Ann\nFirst", szTip.Text());
		szTip.Clear();
		pTestWindow->PointerMoved(iLeft + 3 * iCell, iTop + iLine + iLine / 2);
		AssertFalse(pEditor->GetToolTip(&szTip));
		pTestWindow->PointerMoved(iLeft + 17 * iCell, iTop + iLine / 2);
		AssertInt(CEGC_Number, pEditor->FindPointerColumn(&uiLine));
		AssertFalse(pEditor->GetToolTip(&szTip));

		//Shown as a tool tip: moving to another line's waits for its own.
		pToolTips = OTMalloc<CToolTips>(pTestWindow, pTheme);
		iNow = 1000;
		pTestWindow->PointerMoved(iLeft + 3 * iCell, iTop + iLine / 2);
		pToolTips->PointerMoved(pGutter, iNow);
		AssertTrue(pToolTips->GetTipped() == pEditor);
		AssertTrue(pToolTips->ShowIfDue(iNow + TOOL_TIPS_DELAY));
		AssertString("abc123 Ann\nFirst", pToolTips->GetText());
		pTestWindow->PointerMoved(iLeft + 5 * iCell, iTop + iLine / 2);
		pToolTips->PointerMoved(pGutter, iNow + TOOL_TIPS_DELAY + 10);
		AssertTrue(pToolTips->IsShown());
		pTestWindow->PointerMoved(iLeft + 5 * iCell, iTop + 2 * iLine + iLine / 2);
		pToolTips->PointerMoved(pGutter, iNow + TOOL_TIPS_DELAY + 20);
		AssertFalse(pToolTips->IsShown());
		AssertFalse(pToolTips->ShowIfDue(iNow + 2 * TOOL_TIPS_DELAY));
		AssertTrue(pToolTips->ShowIfDue(iNow + 2 * TOOL_TIPS_DELAY + 20));
		AssertString("def456 Bo\nSecond", pToolTips->GetText());

		//Taken away, it stays away on its line, and another line's shows.
		pToolTips->Dismiss();
		pToolTips->PointerMoved(pGutter, iNow + 3 * TOOL_TIPS_DELAY);
		AssertFalse(pToolTips->ShowIfDue(iNow + 5 * TOOL_TIPS_DELAY));
		pTestWindow->PointerMoved(iLeft + 5 * iCell, iTop + iLine / 2);
		pToolTips->PointerMoved(pGutter, iNow + 5 * TOOL_TIPS_DELAY);
		AssertTrue(pToolTips->ShowIfDue(iNow + 6 * TOOL_TIPS_DELAY));
		AssertString("abc123 Ann\nFirst", pToolTips->GetText());

		//Off the column there is none.
		pTestWindow->PointerMoved(iLeft + 3 * iCell, iTop + iLine + iLine / 2);
		pToolTips->PointerMoved(pGutter, iNow + 7 * TOOL_TIPS_DELAY);
		AssertFalse(pToolTips->IsShown());
		AssertTrue(pToolTips->GetTipped().IsNull());
		pToolTips->PointerLeft();

		//The column as wide as the longest left, then gone.
		pEditor->SetLineAnnotation(0, "Ann", NULL, 0);
		pEditor->SetLineAnnotation(2, "", NULL, 0);
		pTestWindow->Layout();
		AssertString(" Ann  1 \n      2 \n      3 ", pGutter->GetText());
		pEditor->ClearAnnotations();
		pTestWindow->Layout();
		AssertFalse(pEditor->HasAnnotations());
		AssertString("  1 \n  2 \n  3 ", pGutter->GetText());
		szTip.Kill();

		AssertTrue(pEditor->GetAnnotationClickEvent()->Remove(&cAnnotations));
		AssertTrue(pEditor->GetIconClickEvent()->Remove(&cIcons));
		AssertTrue(pEditor->GetGutterClickEvent()->Remove(&cGutter));
		pToolTips = NULL;
		pTheme = NULL;
		pGutter = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A line component is laid out in a gap under its line, as high as it
// wants and as wide as the code; the code's and the gutter's rows below
// move down.  It stays with its line through edits, and goes with it.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorLineComponents(bool bTiles)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		Ptr<CTextArea>				pGutter;
		Ptr<CFillContainer>			pZone;
		Ptr<CFillContainer>			pOther;
		int32						iLine;
		int32						iGap;
		int32						iTop;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "ab\ncd\nef");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pTextArea = pEditor->GetTextArea();
		pGutter = pEditor->GetGutter();
		pTextArea->SetTiledText(bTiles);
		pTestWindow->Layout();
		iLine = pTextArea->GetFont()->GetLineHeight();
		iTop = pEditor->GetPosition().y;

		//In tiles a gap is whole rows.
		iGap = bTiles ? ((30 + iLine - 1) / iLine) * iLine : 30;

		//One component a line, under a line there is.
		pZone = CreateCodeEditorLineComponent(pTestWindow, 30);
		pOther = CreateCodeEditorLineComponent(pTestWindow, 10);
		AssertTrue(pEditor->AddLineComponent(0, pZone));
		AssertFalse(pEditor->AddLineComponent(0, pOther));
		AssertFalse(pEditor->AddLineComponent(1, pZone));
		AssertFalse(pEditor->AddLineComponent(3, pOther));
		AssertSize(1, pEditor->NumLineComponents());
		AssertSize(0, pEditor->GetLineOf(pZone));
		AssertSize(MAX_SIZE, pEditor->GetLineOf(pOther));
		AssertTrue(&pEditor->GetComponentOn(0) == &pZone);
		AssertTrue(pEditor->GetComponentOn(1).IsNull());
		pTestWindow->Layout();

		//Under line 0, right of the gutter, as wide as the code and as high as the gap.
		AssertInt(iTop + iLine, pZone->GetPosition().y);
		AssertInt(iGap, pZone->GetActualSize().y);
		AssertInt(pTextArea->GetPosition().x, pZone->GetPosition().x);
		AssertInt(pTextArea->GetActualSize().x, pZone->GetActualSize().x);
		AssertInt(iTop + iLine + iGap, CodeEditorLineTop(pTextArea, 1));
		AssertInt(iTop + iLine + iGap, CodeEditorLineTop(pGutter, 1));
		AssertInt(3 * iLine + iGap, pEditor->GetDesiredSize().y);

		//A line feed at the start of line 0 pushes it, and the component, down.
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Enter();
		pTestWindow->Layout();
		AssertString("\nab\ncd\nef", pTextArea->GetText());
		AssertSize(1, pEditor->GetLineOf(pZone));
		AssertInt(iTop + 2 * iLine, pZone->GetPosition().y);
		AssertInt(iTop + 2 * iLine + iGap, CodeEditorLineTop(pTextArea, 2));
		AssertInt(iTop + 2 * iLine + iGap, CodeEditorLineTop(pGutter, 2));
		AssertString(" 1 \n 2 \n 3 \n 4 ", pGutter->GetText());

		//A component that wants to be higher gets a higher gap.
		pZone->SetDesiredSize(-1, 3 * iLine);
		pTestWindow->Layout();
		AssertInt(3 * iLine, pTextArea->GetLineGap(1));
		AssertInt(3 * iLine, pZone->GetActualSize().y);
		AssertInt(iTop + 2 * iLine + 3 * iLine, CodeEditorLineTop(pGutter, 2));

		//Deleting its line removes it.
		pTextArea->SetCaretPosition(1);
		pTextArea->GetEditing()->DeleteLine();
		pTestWindow->Layout();
		AssertString("\ncd\nef", pTextArea->GetText());
		AssertSize(0, pEditor->NumLineComponents());
		AssertSize(MAX_SIZE, pEditor->GetLineOf(pZone));
		AssertSize(0, pTextArea->NumLineGaps());
		AssertSize(0, pGutter->NumLineGaps());
		AssertInt(3 * iLine, pEditor->GetDesiredSize().y);

		//Removing a component closes its gap.
		AssertTrue(pEditor->AddLineComponent(2, pOther));
		pTestWindow->Layout();
		AssertSize(1, pGutter->NumLineGaps());
		AssertTrue(pEditor->RemoveLineComponent(pOther));
		AssertFalse(pEditor->RemoveLineComponent(pOther));
		pTestWindow->Layout();
		AssertSize(0, pTextArea->NumLineGaps());
		AssertSize(0, pGutter->NumLineGaps());

		//And all of them.
		AssertTrue(pEditor->AddLineComponent(0, pZone));
		AssertTrue(pEditor->AddLineComponent(2, pOther));
		pEditor->RemoveAllLineComponents();
		AssertSize(0, pEditor->NumLineComponents());
		AssertSize(0, pTextArea->NumLineGaps());

		pOther = NULL;
		pZone = NULL;
		pGutter = NULL;
		pTextArea = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// In a scroll pane the code editor is as high as its code and gaps, and
// the caret is kept in view.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorScrollPane(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CScrollPane>			pScroll;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		CChars						szText;
		int32						i;
		int32						iLine;
		CInt32Rect					cCaret;
		int32						iCaretTop;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pScroll = OTMalloc<CScrollPane>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pScroll);

		szText.Init();
		for (i = 0; i < 20; i++)
		{
			if (i > 0)
			{
				szText.Append('\n');
			}
			szText.Append("x");
		}
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), szText.Text());
		szText.Kill();
		pTextArea = pEditor->GetTextArea();
		pTextArea->SetTiledText(true);
		pScroll->SetContent(pEditor);
		AssertTrue(pEditor->AddLineComponent(0, CreateCodeEditorLineComponent(pTestWindow, 30)));
		pTestWindow->Layout();
		iLine = pTextArea->GetFont()->GetLineHeight();

		//The gap is whole rows of tiles.
		AssertInt(20 * iLine + ((30 + iLine - 1) / iLine) * iLine - 100, pScroll->GetMaximumScrollPosition().y);

		//The end of the code is scrolled into view.
		pTextArea->GetEditing()->DocumentEnd();
		pTestWindow->Layout();
		AssertInt(pScroll->GetMaximumScrollPosition().y, pScroll->GetScrollPosition().y);
		pTextArea->GetCaretBounds(&cCaret);
		iCaretTop = pTextArea->GetPosition().y + cCaret.GetTop();
		AssertTrue(iCaretTop >= 0);
		AssertTrue(iCaretTop + cCaret.GetHeight() <= 100);

		pTextArea->GetEditing()->DocumentHome();
		pTestWindow->Layout();
		AssertInt(0, pScroll->GetScrollPosition().y);

		pTextArea = NULL;
		pEditor = NULL;
		pScroll = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A mark is shown in the gutter's first column, next to its line's number.
// A press in the gutter tells the listeners the line it was next to (one
// in a line component's gap is the line above it) and doesn't select in
// the gutter; a press in the code is the code's.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorGutterMarks(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		Ptr<CTextArea>				pGutter;
		CTestCodeEditorListener		cListener;
		int32						iLine;
		int32						iTop;
		int32						iLeft;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pTextArea = pEditor->GetTextArea();
		pGutter = pEditor->GetGutter();
		pTestWindow->Layout();
		iLine = pTextArea->GetFont()->GetLineHeight();
		iTop = pEditor->GetPosition().y;
		iLeft = pEditor->GetPosition().x;

		pEditor->SetLineMark(1, '+');
		pTestWindow->Layout();
		AssertString(" 1 \n+2 \n 3 ", pGutter->GetText());
		AssertInt('+', pEditor->GetLineMark(1));
		AssertInt('\0', pEditor->GetLineMark(0));
		AssertInt('\0', pEditor->GetLineMark(9));
		pEditor->SetLineMark(1, '-');
		pEditor->SetLineMark(2, '+');
		pTestWindow->Layout();
		AssertString(" 1 \n-2 \n+3 ", pGutter->GetText());

		//Next to line 2.
		cListener.Init();
		pEditor->GetGutterClickEvent()->Add(&cListener, &CTestCodeEditorListener::GutterClicked);
		pTestWindow->PointerMoved(iLeft + 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(1, cListener.muiClicks);
		AssertSize(1, cListener.muiLine);
		AssertSize(0, pGutter->GetCaretPosition());
		AssertFalse(pGutter->IsSelectable());
		AssertTrue(pTestWindow->GetFocus()->GetFocussedComponent() == pTextArea);

		//In line 1's gap, next to it.
		AssertTrue(pEditor->AddLineComponent(0, CreateCodeEditorLineComponent(pTestWindow, 2 * iLine)));
		pTestWindow->Layout();
		pTestWindow->PointerMoved(iLeft + 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(2, cListener.muiClicks);
		AssertSize(0, cListener.muiLine);

		//The code takes its own presses: its caret moves to line 3 (below the gap).
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + 2, iTop + 4 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(2, cListener.muiClicks);
		AssertSize(4, pTextArea->GetCaretPosition());

		pEditor->ClearLineMarks();
		pTestWindow->Layout();
		AssertString(" 1 \n 2 \n 3 ", pGutter->GetText());
		AssertTrue(pEditor->GetGutterClickEvent()->Remove(&cListener));

		pGutter = NULL;
		pTextArea = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Scrolled sideways the gutter stays at the view's left, on its
// background, over the code (and line components) scrolled under it,
// and still says which line it was clicked next to.  A caret moved to a
// line's start is shown right of the gutter.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorScrolledSideways(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CScrollPane>			pScroll;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		Ptr<CTextArea>				pGutter;
		Ptr<CFillContainer>			pZone;
		CTestCodeEditorListener		cListener;
		CChars						szText;
		int32						iGutter;
		int32						iLine;
		int32						iLeft;
		int32						iTop;
		CInt32Rect					cGap;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pScroll = OTMalloc<CScrollPane>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()));
		pTestWindow->SetContainer(pScroll);

		//A line far wider than the view.
		szText.Init("a\n");
		szText.Append('x', 60);
		szText.Append("\nc");
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), szText.Text());
		szText.Kill();
		pScroll->SetContent(pEditor);
		pTextArea = pEditor->GetTextArea();
		pGutter = pEditor->GetGutter();
		pTestWindow->Layout();
		iGutter = pEditor->GetGutterWidth();
		iLine = pTextArea->GetFont()->GetLineHeight();
		iLeft = pScroll->GetPosition().x;
		iTop = pEditor->GetPosition().y;
		AssertInt(iLeft, pGutter->GetPosition().x);
		AssertInt(iLeft + iGutter, pTextArea->GetPosition().x);

		pScroll->SetScrollPosition(50, 0);
		pTestWindow->Layout();
		AssertInt(50, pScroll->GetScrollPosition().x);
		AssertInt(iLeft, pGutter->GetPosition().x);
		AssertInt(iLeft + iGutter - 50, pTextArea->GetPosition().x);
		AssertTrue(pTestWindow->FindComponentAt(iLeft + 2, iTop + iLine + iLine / 2) == pGutter);

		//Next to line 2.
		cListener.Init();
		pEditor->GetGutterClickEvent()->Add(&cListener, &CTestCodeEditorListener::GutterClicked);
		pTestWindow->PointerMoved(iLeft + 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(1, cListener.muiClicks);
		AssertSize(1, cListener.muiLine);

		//A line component added since is under the gutter too.
		pZone = CreateCodeEditorLineComponent(pTestWindow, iLine);
		AssertTrue(pEditor->AddLineComponent(0, pZone));
		pTestWindow->Layout();
		AssertTrue(pTextArea->GetLineGapBounds(0, &cGap));
		AssertTrue(pZone->GetPosition().x < iLeft + iGutter);
		AssertTrue(pTestWindow->FindComponentAt(iLeft + 2, pTextArea->GetPosition().y + cGap.GetTop() + 1) == pGutter);

		//The caret at a line's start scrolls the code back out from under the gutter.
		pTextArea->SetCaretPosition(pTextArea->GetLineStart(2));
		pTestWindow->Layout();
		AssertInt(0, pScroll->GetScrollPosition().x);
		AssertInt(iLeft + iGutter, pTextArea->GetPosition().x);
		AssertTrue(pEditor->GetGutterClickEvent()->Remove(&cListener));

		pZone = NULL;
		pGutter = NULL;
		pTextArea = NULL;
		pEditor = NULL;
		pScroll = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A change bar colours the gutter's last column beside each of its lines;
// removed lines are a boundary between rows.  They are by line number, and
// stay when the gutter is numbered again with wider numbers.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorChangeBars(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pGutter;
		SCodeEditorChangeBar*		psBar;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc\nd\ne\nf");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pGutter = pEditor->GetGutter();

		//Rows are " 1 \n", four characters each: the bar's column is the third.
		pEditor->AddChangeBar(1, 3, TEST_CHANGE_MODIFIED);
		pEditor->AddChangeBar(4, 5, TEST_CHANGE_ADDED);
		pEditor->AddChangeBar(0, 0, TEST_CHANGE_REMOVED);
		pEditor->AddChangeBar(6, 6, TEST_CHANGE_REMOVED);
		pEditor->AddChangeBar(5, 9, TEST_CHANGE_ADDED);
		pEditor->AddChangeBar(3, 2, TEST_CHANGE_ADDED);
		AssertSize(5, pEditor->NumChangeBars());
		psBar = pEditor->GetChangeBar(1);
		AssertSize(4, psBar->uiStartLine);
		AssertSize(5, psBar->uiEndLine);
		AssertNull(pEditor->GetChangeBar(5));
		pTestWindow->Layout();
		AssertString(" 1 \n 2 \n 3 \n 4 \n 5 \n 6 ", pGutter->GetText());
		AssertSize(6, pGutter->NumBackgrounds());
		AssertTextAreaBackground(TAB_Range, 6, 7, pGutter->GetBackground(0));
		AssertTextAreaBackground(TAB_Range, 10, 11, pGutter->GetBackground(1));
		AssertTextAreaBackground(TAB_Range, 18, 19, pGutter->GetBackground(2));
		AssertTextAreaBackground(TAB_Boundary, 0, 0, pGutter->GetBackground(3));
		AssertTextAreaBackground(TAB_Boundary, 6, 6, pGutter->GetBackground(4));
		AssertTextAreaBackground(TAB_Range, 22, 23, pGutter->GetBackground(5));

		//Ten lines need two digits: rows are "  1 \n", five characters, and the bars stay on their lines.  The last bar
		//isn't cut off at line 6 now.
		pEditor->GetTextArea()->SetText("a\nb\nc\nd\ne\nf\ng\nh\ni\nj");
		pTestWindow->Layout();
		AssertSize(9, pGutter->NumBackgrounds());
		AssertTextAreaBackground(TAB_Range, 8, 9, pGutter->GetBackground(0));
		AssertTextAreaBackground(TAB_Range, 13, 14, pGutter->GetBackground(1));
		AssertTextAreaBackground(TAB_Range, 23, 24, pGutter->GetBackground(2));
		AssertTextAreaBackground(TAB_Range, 28, 29, pGutter->GetBackground(5));
		AssertTextAreaBackground(TAB_Range, 43, 44, pGutter->GetBackground(8));

		pEditor->ClearChangeBars();
		pTestWindow->Layout();
		AssertSize(0, pEditor->NumChangeBars());
		AssertSize(0, pGutter->NumBackgrounds());

		//A band colours its lines' whole rows; an empty one is a boundary as a bar's is.
		pEditor->AddChangeBand(1, 3, TEST_CHANGE_MODIFIED);
		pEditor->AddChangeBand(4, 4, TEST_CHANGE_REMOVED);
		pTestWindow->Layout();
		AssertTrue(pEditor->GetChangeBar(0)->bBand);
		AssertSize(2, pGutter->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 1, 3, pGutter->GetBackground(0));
		AssertTextAreaBackground(TAB_Boundary, 4, 4, pGutter->GetBackground(1));

		//The band's numbers are brighter, so they can be read on it: a span over each of its rows' numbers.
		AssertSize(2, pGutter->NumSpans());
		pEditor->SetBandNumberColour(TEST_CHANGE_ADDED);
		pTestWindow->Layout();
		AssertSize(2, pGutter->NumSpans());
		pEditor->ClearChangeBars();
		pTestWindow->Layout();
		AssertSize(0, pGutter->NumSpans());

		pGutter = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Change bars only colour the gutter: setting them doesn't lay the window
// out again, they are drawn on the gutter as the window is painted.  New
// lines, which the gutter must number, still lay it out.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorChangeBarsPainted(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pGutter;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc\nd\ne\nf");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pGutter = pEditor->GetGutter();

		//Painting doesn't lay the window out anyway, to check the layout cache, so what a paint does alone is seen.
		pTestWindow->SetCheckLayoutCache(false);
		pTestWindow->Show();
		AssertFalse(pTestWindow->IsLayoutDirty());

		//Rows are " 1 \n", four characters each: the bar's column is the third.
		pEditor->AddChangeBar(1, 3, TEST_CHANGE_MODIFIED);
		AssertFalse(pTestWindow->IsLayoutDirty());
		AssertSize(0, pGutter->NumBackgrounds());
		pTestWindow->Paint();
		AssertSize(2, pGutter->NumBackgrounds());
		AssertTextAreaBackground(TAB_Range, 6, 7, pGutter->GetBackground(0));
		AssertTextAreaBackground(TAB_Range, 10, 11, pGutter->GetBackground(1));

		pEditor->ClearChangeBars();
		pEditor->AddChangeBand(2, 3, TEST_CHANGE_ADDED);
		pEditor->SetBandNumberColour(TEST_CHANGE_REMOVED);
		AssertFalse(pTestWindow->IsLayoutDirty());
		pTestWindow->Paint();
		AssertSize(1, pGutter->NumBackgrounds());
		AssertTextAreaBackground(TAB_Lines, 2, 3, pGutter->GetBackground(0));
		AssertSize(1, pGutter->NumSpans());

		//A seventh line is numbered before its bar is drawn on it.
		pEditor->GetTextArea()->SetText("a\nb\nc\nd\ne\nf\ng");
		pEditor->ClearChangeBars();
		pEditor->AddChangeBar(6, 7, TEST_CHANGE_ADDED);
		pTestWindow->Paint();
		AssertString(" 1 \n 2 \n 3 \n 4 \n 5 \n 6 \n 7 ", pGutter->GetText());
		AssertSize(1, pGutter->NumBackgrounds());
		AssertTextAreaBackground(TAB_Range, 26, 27, pGutter->GetBackground(0));

		pGutter = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A press in the gutter's last column beside a change bar calls the change
// bar click event, not the gutter click event; beside removed lines both
// rows next to them do.  A press on a number, or the last column of an
// unchanged line, is a gutter click.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorChangeBarClicks(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pGutter;
		CTestCodeEditorListener		cGutter;
		CTestCodeEditorListener		cBars;
		int32						iLine;
		int32						iCell;
		int32						iTop;
		int32						iLeft;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc\nd\ne");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pEditor->AddChangeBar(1, 2, TEST_CHANGE_MODIFIED);
		pEditor->AddChangeBar(4, 4, TEST_CHANGE_REMOVED);
		pTestWindow->Layout();
		pGutter = pEditor->GetGutter();
		iLine = pGutter->GetFont()->GetLineHeight();
		iCell = (int32)pGutter->GetFont()->GetAverageWidth();
		iTop = pEditor->GetPosition().y;
		iLeft = pEditor->GetPosition().x;

		cGutter.Init();
		cBars.Init();
		pEditor->GetGutterClickEvent()->Add(&cGutter, &CTestCodeEditorListener::GutterClicked);
		pEditor->GetChangeBarClickEvent()->Add(&cBars, &CTestCodeEditorListener::GutterClicked);

		//Rows are " 2 ": the bar is the third column.
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cBars.muiClicks);
		AssertSize(1, cBars.muiLine);
		AssertSize(0, cGutter.muiClicks);

		//The number beside it selects its line; the mark column calls the gutter click event.
		pTestWindow->PointerMoved(iLeft + iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(0, cGutter.muiClicks);
		AssertCodeEditorSelection(pEditor, 2, 4, 4);
		pTestWindow->PointerMoved(iLeft + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cGutter.muiClicks);
		AssertSize(1, cGutter.muiLine);

		//Lines 4 and 3 are either side of the removed lines; line 2 has no bar.
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + 4 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(2, cBars.muiClicks);
		AssertSize(4, cBars.muiLine);
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + 3 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(3, cBars.muiClicks);
		AssertSize(3, cBars.muiLine);
		//The bar column without a bar is the number's: it selects the line.
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(3, cBars.muiClicks);
		AssertSize(1, cGutter.muiClicks);
		AssertCodeEditorSelection(pEditor, 4, 6, 6);

		AssertTrue(pEditor->GetGutterClickEvent()->Remove(&cGutter));
		AssertTrue(pEditor->GetChangeBarClickEvent()->Remove(&cBars));
		pGutter = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// With a glyph column the gutter's first column is the lines' glyphs and
// the marks are the second.  A press on a glyph's column calls the glyph
// click event; on the number, the gutter click event; on the last column
// beside a change bar, the change bar click event.  Without a glyph column
// glyphs aren't shown.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorGlyphs(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pGutter;
		CTestCodeEditorListener		cGutter;
		CTestCodeEditorListener		cGlyphs;
		CTestCodeEditorListener		cBars;
		CTestCodeEditorListener		cIcons;
		SCodeEditorGlyph*			psGlyph;
		int32						iLine;
		int32						iCell;
		int32						iTop;
		int32						iLeft;
		size						uiBackground;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "a\nb\nc");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pGutter = pEditor->GetGutter();

		//Not shown without the column.
		pEditor->SetLineGlyph(0, '*', TEST_CHANGE_ADDED, TEST_CHANGE_REMOVED);
		pTestWindow->Layout();
		AssertFalse(pEditor->HasGlyphColumn());
		AssertString(" 1 \n 2 \n 3 ", pGutter->GetText());

		pEditor->SetGlyphColumn(true);
		pEditor->SetLineGlyph(2, 'o', TEST_CHANGE_MODIFIED);
		pEditor->SetLineMark(2, '+');
		pEditor->AddChangeBar(1, 2, TEST_CHANGE_MODIFIED);
		pTestWindow->Layout();
		AssertTrue(pEditor->HasGlyphColumn());
		AssertString("*  1 \n   2 \no +3 ", pGutter->GetText());
		psGlyph = pEditor->GetLineGlyph(0);
		AssertTrue(psGlyph != NULL);
		AssertInt('*', psGlyph->cGlyph);
		AssertTrue(psGlyph->bBackground);
		AssertInt(TEST_CHANGE_REMOVED, psGlyph->sBackground);
		AssertInt('o', pEditor->GetLineGlyph(2)->cGlyph);
		AssertFalse(pEditor->GetLineGlyph(2)->bBackground);
		AssertTrue(pEditor->GetLineGlyph(1) == NULL);
		AssertTrue(pEditor->GetLineGlyph(9) == NULL);

		//A glyph on a shape, as a breakpoint is, then an arrow over it in place of its character, keeping the shape.
		pEditor->SetLineGlyph(1, ' ', TEST_CHANGE_ADDED, TEST_CHANGE_REMOVED, TAS_Diamond, 1);
		pEditor->SetLineArrow(1, TEST_CHANGE_MODIFIED);
		pTestWindow->Layout();
		AssertString("*  1 \n   2 \no +3 ", pGutter->GetText());
		psGlyph = pEditor->GetLineGlyph(1);
		AssertTrue(psGlyph->bArrow);
		AssertInt(TEST_CHANGE_MODIFIED, psGlyph->sColour);
		AssertTrue(psGlyph->bBackground);
		AssertInt(TEST_CHANGE_REMOVED, psGlyph->sBackground);
		AssertInt(TAS_Diamond, psGlyph->eShape);
		AssertInt(1, psGlyph->iThickness);
		AssertFalse(pEditor->GetLineGlyph(0)->bArrow);
		AssertInt(TAS_Rectangle, pEditor->GetLineGlyph(0)->eShape);
		pEditor->SetLineArrow(1, TEST_CHANGE_MODIFIED);
		pEditor->SetLineGlyph(1, '\0', 0);
		pEditor->SetLineArrow(1, TEST_CHANGE_ADDED);
		AssertFalse(pEditor->GetLineGlyph(1)->bBackground);
		pEditor->SetLineGlyph(1, '\0', 0);
		AssertTrue(pEditor->GetLineGlyph(1) == NULL);

		iLine = pGutter->GetFont()->GetLineHeight();
		iCell = (int32)pGutter->GetFont()->GetAverageWidth();
		iTop = pEditor->GetPosition().y;
		iLeft = pEditor->GetPosition().x;
		cGutter.Init();
		cGlyphs.Init();
		cBars.Init();
		pEditor->GetGutterClickEvent()->Add(&cGutter, &CTestCodeEditorListener::GutterClicked);
		pEditor->GetGlyphClickEvent()->Add(&cGlyphs, &CTestCodeEditorListener::GutterClicked);
		pEditor->GetChangeBarClickEvent()->Add(&cBars, &CTestCodeEditorListener::GutterClicked);

		//Rows are "o +3 ": the glyph's two characters, the mark, the number and the bar.
		pTestWindow->PointerMoved(iLeft + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cGlyphs.muiClicks);
		AssertSize(2, cGlyphs.muiLine);
		AssertSize(0, cGutter.muiClicks);
		//The glyph's whole cell is the glyph's, its second character too.
		pTestWindow->PointerMoved(iLeft + 2 * iCell - 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(2, cGlyphs.muiClicks);
		AssertSize(1, cGlyphs.muiLine);
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cGutter.muiClicks);
		AssertSize(1, cGutter.muiLine);
		pTestWindow->PointerMoved(iLeft + 3 * iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(1, cGutter.muiClicks);
		AssertCodeEditorSelection(pEditor, 2, 4, 4);
		pTestWindow->PointerMoved(iLeft + 4 * iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cBars.muiClicks);
		AssertSize(1, cBars.muiLine);
		AssertSize(2, cGlyphs.muiClicks);

		pEditor->SetLineGlyph(2, '\0', 0);
		pTestWindow->Layout();
		AssertString("*  1 \n   2 \n  +3 ", pGutter->GetText());
		pEditor->ClearLineGlyphs();
		pTestWindow->Layout();
		AssertString("   1 \n   2 \n  +3 ", pGutter->GetText());
		pEditor->SetGlyphColumn(false);
		pTestWindow->Layout();
		AssertString(" 1 \n 2 \n+3 ", pGutter->GetText());

		//Columns of icons, before the marks': a line can have one in each.  Without the columns none is kept.
		cIcons.Init();
		pEditor->GetIconClickEvent()->Add(&cIcons, &CTestCodeEditorListener::IconClicked);
		pEditor->SetLineIcon(0, 1, 'B', TEST_CHANGE_ADDED);
		AssertTrue(pEditor->GetLineIcon(0, 1) == NULL);
		AssertSize(0, pEditor->NumIconColumns());
		pEditor->SetIconColumns(2);
		AssertSize(2, pEditor->NumIconColumns());
		pTestWindow->Layout();
		AssertString("   1 \n   2 \n  +3 ", pGutter->GetText());
		pEditor->SetLineIcon(0, 1, 'B', TEST_CHANGE_ADDED);
		pEditor->SetLineIcon(1, 1, '^', TEST_CHANGE_MODIFIED, TEST_CHANGE_REMOVED);
		pEditor->SetLineIcon(1, 2, 'v', TEST_CHANGE_MODIFIED);
		pEditor->SetLineIcon(2, 0, 'x', TEST_CHANGE_MODIFIED);
		pTestWindow->Layout();
		AssertString("   1 \nB^ 2 \n v+3 ", pGutter->GetText());
		AssertInt('B', pEditor->GetLineIcon(0, 1)->cGlyph);
		AssertFalse(pEditor->GetLineIcon(0, 1)->bBackground);
		AssertInt('^', pEditor->GetLineIcon(1, 1)->cGlyph);
		AssertTrue(pEditor->GetLineIcon(1, 1)->bBackground);
		AssertInt(TEST_CHANGE_REMOVED, pEditor->GetLineIcon(1, 1)->sBackground);
		AssertTrue(pEditor->GetLineIcon(0, 2) == NULL);
		AssertTrue(pEditor->GetLineIcon(0, 0) == NULL);
		AssertTrue(pEditor->GetLineIcon(2, 0) == NULL);
		AssertTrue(pEditor->GetLineIcon(0, 9) == NULL);

		//A press on one says which column and line; the marks' column is after them.
		pTestWindow->PointerMoved(iLeft + iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(1, cIcons.muiClicks);
		AssertSize(1, cIcons.muiColumn);
		AssertSize(1, cIcons.muiLine);
		pTestWindow->PointerMoved(iLeft + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(2, cIcons.muiClicks);
		AssertSize(0, cIcons.muiColumn);
		AssertSize(2, cIcons.muiLine);
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(2, cIcons.muiClicks);
		AssertSize(2, cGutter.muiClicks);
		AssertSize(2, cGutter.muiLine);

		//With the glyphs' column they are after it.
		pEditor->SetGlyphColumn(true);
		pEditor->SetLineGlyph(1, 'o', TEST_CHANGE_MODIFIED);
		pTestWindow->Layout();
		AssertString("     1 \no B^ 2 \n   v+3 ", pGutter->GetText());
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(3, cIcons.muiClicks);
		AssertSize(0, cIcons.muiColumn);
		AssertSize(1, cIcons.muiLine);
		pEditor->SetGlyphColumn(false);
		pEditor->ClearLineGlyphs();

		//A column two characters wide: its icon in its first, a shape in both, and a press on either says it.
		pEditor->SetIconColumnWidth(0, 2);
		pTestWindow->Layout();
		AssertString("    1 \nB ^ 2 \n  v+3 ", pGutter->GetText());
		pEditor->SetLineIcon(0, 2, ' ', 0, TEST_CHANGE_ADDED, TAS_Bookmark);
		AssertInt(TAS_Bookmark, pEditor->GetLineIcon(0, 2)->eShape);
		pTestWindow->PointerMoved(iLeft + iCell + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(4, cIcons.muiClicks);
		AssertSize(0, cIcons.muiColumn);
		AssertSize(2, cIcons.muiLine);
		pTestWindow->PointerMoved(iLeft + 2 * iCell + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(5, cIcons.muiClicks);
		AssertSize(1, cIcons.muiColumn);

		//An image: its character says what it is but isn't drawn, the image is a cel under the column, and a press on it
		//says it.
		pEditor->SetLineIconCel(0, 2, 'O', CreateTestBackgroundCel(6, 6, 0));
		pTestWindow->Layout();
		AssertString("    1 \nB ^ 2 \n  v+3 ", pGutter->GetText());
		AssertChar('O', pEditor->GetLineIcon(0, 2)->cGlyph);
		AssertInt(0, pEditor->GetLineIcon(0, 2)->iCel);
		for (uiBackground = 0; (uiBackground < pGutter->NumBackgrounds()) && (pGutter->GetBackground(uiBackground)->eShape != TAS_Cel); uiBackground++)
		{
		}
		AssertTextAreaBackground(TAB_Range, pGutter->GetLineStart(2), pGutter->GetLineStart(2) + 2, pGutter->GetBackground(uiBackground));
		pTestWindow->PointerMoved(iLeft + iCell + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertSize(6, cIcons.muiClicks);
		AssertSize(0, cIcons.muiColumn);
		AssertSize(2, cIcons.muiLine);
		pEditor->SetLineIcon(0, 2, '\0', 0);
		pEditor->SetIconColumnWidth(0, 1);
		pTestWindow->Layout();
		AssertString("   1 \nB^ 2 \n v+3 ", pGutter->GetText());

		//A column cleared, an icon taken off, and the columns gone.
		pEditor->ClearLineIcons(1);
		pTestWindow->Layout();
		AssertString("   1 \nB  2 \n  +3 ", pGutter->GetText());
		pEditor->SetLineIcon(0, 1, '\0', 0);
		pTestWindow->Layout();
		AssertString("   1 \n   2 \n  +3 ", pGutter->GetText());
		pEditor->SetLineIcon(0, 0, 'B', TEST_CHANGE_ADDED);
		pEditor->SetIconColumns(0);
		pTestWindow->Layout();
		AssertString(" 1 \n 2 \n+3 ", pGutter->GetText());
		AssertTrue(pEditor->GetIconClickEvent()->Remove(&cIcons));

		AssertTrue(pEditor->GetGutterClickEvent()->Remove(&cGutter));
		AssertTrue(pEditor->GetGlyphClickEvent()->Remove(&cGlyphs));
		AssertTrue(pEditor->GetChangeBarClickEvent()->Remove(&cBars));
		pGutter = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Change bars drawn: modified and added lines' bars beside their numbers,
// and lines removed at the top and after the last.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorChangeBarsDrawn(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char*						szDirectory;

	szDirectory = (char*)"Output" _FS_ "CodeEditorChangeBars";
	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 120, szDirectory);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "int a;\nint b;\nint c;\nint d;\nint e;");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pEditor->GetTextArea()->SetColour(Set32BitColour((uint8)0xBC, (uint8)0xBE, (uint8)0xC4));
		pEditor->AddChangeBar(0, 0, TEST_CHANGE_REMOVED);
		pEditor->AddChangeBar(1, 3, TEST_CHANGE_MODIFIED);
		pEditor->AddChangeBar(3, 4, TEST_CHANGE_ADDED);
		pEditor->AddChangeBar(5, 5, TEST_CHANGE_REMOVED);
		pFill->AddComponent(pEditor);

		pTestWindow->Show();

		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}
	pNativeFactory = NULL;
	AssertDirectory("Input" _FS_ "CodeEditorChangeBars", szDirectory);
	AssertLabelObjectsRemoved();
	cFileUtil.RemoveDir(szDirectory);
}

//////////////////////////////////////////////////////////////////////////
//
// A code editor stretched over its scroll pane's view, as the IDE's: a
// press right of a line's text puts the caret at the line's end, and
// below the last line at the end of the last line, focussing it.  Laid
// out its text's size, left and top, the press would be on the scroll
// pane.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorClickBeyondText(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CScrollPane>			pScroll;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		int32						iLine;
		int32						iTop;
		int32						iRight;
		int32						iBottom;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pScroll = OTMalloc<CScrollPane>(pTestWindow, CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont()));
		pTestWindow->SetContainer(pScroll);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "ab\ncdef\ngh");
		pEditor->SetAlignment(CSH_Left, CSV_Top);
		pScroll->SetContent(pEditor);
		pTextArea = pEditor->GetTextArea();
		pTestWindow->Layout();
		iLine = pTextArea->GetFont()->GetLineHeight();
		iTop = pEditor->GetPosition().y;
		iRight = pScroll->GetPosition().x + pScroll->GetActualSize().x - 20;

		//Left and top, right of the text is the scroll pane.
		AssertTrue(pTestWindow->FindComponentAt(iRight, iTop + iLine / 2) == pScroll);

		//Stretched, it's the text area.
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pTestWindow->Layout();
		AssertTrue(pTestWindow->FindComponentAt(iRight, iTop + iLine / 2) == pTextArea);

		//Right of line 2's text: its end.
		pTestWindow->PointerMoved(iRight, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(pTestWindow->GetFocus()->GetFocussedComponent() == pTextArea);
		AssertSize(7, pTextArea->GetCaretPosition());

		//Below the last line: the end of the last line.
		iBottom = pScroll->GetPosition().y + pScroll->GetActualSize().y - 5;
		AssertTrue(iBottom > iTop + 4 * iLine);
		AssertTrue(pTestWindow->FindComponentAt(iRight, iBottom) == pTextArea);
		pTestWindow->PointerMoved(iRight, iBottom);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(10, pTextArea->GetCaretPosition());

		pTextArea = NULL;
		pEditor = NULL;
		pScroll = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The right button in the gutter opens the gutter's menu, not the
// code's, and the line under the pointer is the one it is for; the caret
// stays where it was.  In the code it opens the code's menu.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorGutterMenu(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CScrollPane>			pScroll;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		Ptr<CMenuContainer>			pGutterMenu;
		Ptr<CMenuContainer>			pCodeMenu;
		Ptr<CWindowTheme>			pTheme;
		int32						iLine;
		int32						iTop;
		int32						iLeft;
		size						uiLine;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pScroll = OTMalloc<CScrollPane>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pScroll);
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "ab\ncdef\ngh");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pScroll->SetContent(pEditor);
		pTextArea = pEditor->GetTextArea();
		pGutterMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pGutterMenu->AddItem("Add Bookmark");
		pCodeMenu = OTMalloc<CMenuContainer>(pTestWindow, pTheme);
		pCodeMenu->AddItem("Copy");
		pEditor->SetGutterContextMenu(pGutterMenu);
		pTextArea->SetContextMenu(pCodeMenu);
		pTestWindow->Layout();
		pTestWindow->GetFocus()->SetFocus(pTextArea);
		pTextArea->SetCaretPosition(1);
		iLine = pTextArea->GetFont()->GetLineHeight();
		iTop = pEditor->GetPosition().y;
		iLeft = pEditor->GetGutter()->GetPosition().x;

		//Over line 3's number: the gutter's menu, for line 3 (2 from 0).
		pTestWindow->PointerMoved(iLeft + 2, iTop + 2 * iLine + iLine / 2);
		AssertTrue(pEditor->FindPointerLine(&uiLine));
		AssertSize(2, uiLine);
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pGutterMenu->IsOpen());
		AssertFalse(pCodeMenu->IsOpen());
		AssertSize(1, pTextArea->GetCaretPosition());
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pGutterMenu->IsOpen());
		AssertTrue(pTestWindow->GetFocus()->GetFocussedComponent() == pTextArea);

		//Over the code: the code's menu, and no gutter line.
		pTestWindow->PointerMoved(pTextArea->GetPosition().x + 20, iTop + iLine / 2);
		AssertFalse(pEditor->FindPointerLine(&uiLine));
		pTestWindow->InputCommand(CIC_ContextMenu, true);
		AssertTrue(pCodeMenu->IsOpen());
		AssertFalse(pGutterMenu->IsOpen());
		pTestWindow->InputCommand(CIC_ClearSelection, true);

		pEditor->SetGutterContextMenu(NULL);
		pTextArea->SetContextMenu(NULL);
		pGutterMenu = NULL;
		pCodeMenu = NULL;
		pTheme = NULL;
		pTextArea = NULL;
		pEditor = NULL;
		pScroll = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Pressing a line's number selects the line with its line feed and
// dragging on selects by whole lines, in the gutter or into the code.  A
// shift press extends the selection from its anchor to the whole line.
// The mark column calls the gutter click event instead, and a text that
// can't be selected isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditorLineSelection(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CFillContainer>			pFill;
		Ptr<CCodeEditor>			pEditor;
		Ptr<CTextArea>				pTextArea;
		CTestCodeEditorListener		cGutter;
		CInt32Rect					cGap;
		int32						iLine;
		int32						iCell;
		int32						iTop;
		int32						iNumber;
		int32						iCode;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Code Editor Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		//Lines at 0, 3, 6 and 9; the text ends at 11.
		pEditor = OTMalloc<CCodeEditor>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "ab\ncd\nef\ngh");
		pEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
		pFill->AddComponent(pEditor);
		pTestWindow->Layout();
		pTextArea = pEditor->GetTextArea();
		AssertString(" 1 \n 2 \n 3 \n 4 ", pEditor->GetGutter()->GetText());
		iLine = pTextArea->GetFont()->GetLineHeight();
		iCell = (int32)pTextArea->GetFont()->GetAverageWidth();
		iTop = pEditor->GetPosition().y;
		iNumber = pEditor->GetPosition().x + iCell + iCell / 2;
		iCode = pTextArea->GetPosition().x + iCell / 2;
		cGutter.Init();
		pEditor->GetGutterClickEvent()->Add(&cGutter, &CTestCodeEditorListener::GutterClicked);

		//Line 2 with its line feed, the caret after it; the code has the focus.
		pTestWindow->PointerMoved(iNumber, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		AssertCodeEditorSelection(pEditor, 3, 6, 6);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 3, 6, 6);
		AssertTrue(pTestWindow->GetFocus()->GetFocussedComponent() == pTextArea);
		AssertSize(0, cGutter.muiClicks);

		//The last line to the text's end.
		pTestWindow->PointerMoved(iNumber, iTop + 3 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 9, 11, 11);

		//Dragging down and up the gutter: line 2 stays selected.
		pTestWindow->PointerMoved(iNumber, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->PointerMoved(iNumber, iTop + 2 * iLine + iLine / 2);
		AssertCodeEditorSelection(pEditor, 3, 9, 9);
		pTestWindow->PointerMoved(iNumber, iTop + 3 * iLine + iLine / 2);
		AssertCodeEditorSelection(pEditor, 3, 11, 11);
		pTestWindow->PointerMoved(iNumber, iTop + iLine / 2);
		AssertCodeEditorSelection(pEditor, 0, 6, 0);
		pTestWindow->PointerMoved(iNumber, iTop + iLine + iLine / 2);
		AssertCodeEditorSelection(pEditor, 3, 6, 6);
		pTestWindow->PointerMoved(iNumber, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 3, 9, 9);

		//Released, moving the pointer selects nothing more.
		pTestWindow->PointerMoved(iNumber, iTop + 3 * iLine + iLine / 2);
		AssertCodeEditorSelection(pEditor, 3, 9, 9);

		//On into the code, still by lines.
		pTestWindow->PointerMoved(iNumber, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->PointerMoved(iCode, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 0, 9, 9);

		//A shift press extends from the anchor, mid-line, to the whole line below or above it.
		pTextArea->Select(4, 5);
		pTestWindow->PointerMoved(iNumber, iTop + 3 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		AssertCodeEditorSelection(pEditor, 4, 11, 11);
		AssertTrue(pTestWindow->GetFocus()->GetFocussedComponent() == pTextArea);
		pTestWindow->PointerMoved(iNumber, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		AssertCodeEditorSelection(pEditor, 0, 4, 0);
		pTestWindow->PointerMoved(iNumber, iTop + 2 * iLine + iLine / 2);
		AssertCodeEditorSelection(pEditor, 4, 9, 9);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);

		//With nothing selected, from the caret.
		pTextArea->SetCaretPosition(7);
		pTestWindow->PointerMoved(iNumber, iTop + iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		AssertCodeEditorSelection(pEditor, 3, 7, 3);

		//A press in the code after a press in the gutter is a single click, wherever the press before them was.
		pTestWindow->PointerMoved(iCode, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTestWindow->PointerMoved(iNumber, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 6, 9, 9);
		pTestWindow->PointerMoved(iCode, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 0, 0, 0);

		//The mark column calls the gutter click event and selects nothing.
		pTestWindow->PointerMoved(pEditor->GetPosition().x + iCell / 2, iTop + 2 * iLine + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(1, cGutter.muiClicks);
		AssertSize(2, cGutter.muiLine);
		AssertCodeEditorSelection(pEditor, 0, 0, 0);

		//In the gap under line 1, beside its line component: line 1.
		AssertTrue(pEditor->AddLineComponent(0, CreateCodeEditorLineComponent(pTestWindow, 2 * iLine)));
		pTestWindow->Layout();
		AssertTrue(pTextArea->GetLineGapBounds(0, &cGap));
		pTestWindow->PointerMoved(iNumber, pTextArea->GetPosition().y + cGap.GetTop() + cGap.GetHeight() / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertCodeEditorSelection(pEditor, 0, 3, 3);

		//A text that can't be selected gets the focus only.
		pTextArea->SetCaretPosition(1);
		pTextArea->SetSelectable(false);
		pTestWindow->PointerMoved(iNumber, iTop + iLine / 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTestWindow->InputCommand(CIC_StartDragSelect, true);
		pTestWindow->InputCommand(CIC_StopDragSelect, true);
		AssertCodeEditorSelection(pEditor, 1, 1, 1);
		AssertTrue(pTestWindow->GetFocus()->GetFocussedComponent() == pTextArea);

		AssertTrue(pEditor->GetGutterClickEvent()->Remove(&cGutter));
		pTextArea = NULL;
		pEditor = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCodeEditor(void)
{
	BeginTests();
	ObjectsInit();

	TestCodeEditorGutter();
	TestCodeEditorLineNotes();
	TestCodeEditorAnnotations();
	TestCodeEditorLineComponents(false);
	TestCodeEditorLineComponents(true);
	TestCodeEditorScrollPane();
	TestCodeEditorGutterMarks();
	TestCodeEditorScrolledSideways();
	TestCodeEditorClickBeyondText();
	TestCodeEditorGutterMenu();
	TestCodeEditorChangeBars();
	TestCodeEditorChangeBarsPainted();
	TestCodeEditorChangeBarClicks();
	TestCodeEditorGlyphs();
	TestCodeEditorLineSelection();
	TestCodeEditorChangeBarsDrawn();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

