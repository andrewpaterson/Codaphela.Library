#include <stdio.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTheme.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestRefWindow(void);
void TestRefWindowScreen(void);
void TestFlowContainer(void);
void TestFillContainer(void);
void TestGridContainer(void);
void TestNestedContainers(void);
void TestBorderLayoutHelper(void);
void TestCanvas(void);
void TestLabel(void);
void TestTextArea(void);
void TestTextAreaBackgrounds(void);
void TestTextAreaEdit(void);
void TestTextLineGaps(void);
void TestTextBackgrounds(void);
void TestTextSpans(void);
void TestTextAreaRows(void);
void TestTextAreaBands(void);
void TestTextAreaShapes(void);
void TestTextEditingInput(void);
void TestCodeEditor(void);
void TestDiffView(void);
void TestRichView(void);
void TestLineZones(void);
void TestScrollPane(void);
void TestProgressBar(void);
void TestNumberField(void);
void TestColourField(void);
void TestColourRampBar(void);
void TestNodeEditor(void);
void TestSplitContainer(void);
void TestToolbar(void);
void TestStatusBar(void);
void TestToolTips(void);
void TestComponentInput(void);
void TestComponentInputDevices(void);
void TestInputAction(void);
void TestKeymap(void);
void TestRevealingUndo(void);
void TestTabbedContainer(void);
void TestDocking(void);
void TestComponentInputWinRaw(void);
void TestComponentInputGamepad(void);
void TestInputSourceChannel(void);
void TestButton(void);
void TestButtonBar(void);
void TestList(void);
void TestTable(void);
void TestTree(void);
void TestTreeTable(void);
void TestMenu(void);
void TestTextField(void);
void TestClipboardHistory(void);
void TestPasteHistoryDialog(void);
void TestCheckBox(void);
void TestComboBox(void);
void TestCompletionField(void);
void TestDialog(void);
void TestForm(void);
void TestFileChooser(void);
void TestGoToDialog(void);
void TestChooserPopup(void);
void TestFindInFilesDialog(void);
void TestCaretBlink(void);
void TestSoundMixer(void);
void TestWindowRedraw(void);
void TestPartialRedraw(void);
void TestWindowTheme(void);
void TestTransientClasses(void);
void TestNoUnsetThemeReads(size uiUnsetReadsBefore);
#ifdef _WIN32
void TestWinGDICanvas(void);
#endif // _WIN32


//////////////////////////////////////////////////////////////////////////
//
// How many times the tests that use windows are run: twice, the second
// time with every window drawing only what changed, but once on the 65s,
// where a test is a program and most of them take minutes.
//
//////////////////////////////////////////////////////////////////////////
static size TestWindowPasses(void)
{
#ifdef NO_65X
	return 1;
#else
	return 2;
#endif // NO_65X
}


//////////////////////////////////////////////////////////////////////////
//
// The tests of the platform's own canvas.
//
//////////////////////////////////////////////////////////////////////////
static void RunNativeCanvasTests(void)
{
#ifdef _WIN32
	TestWinGDICanvas();
#endif // _WIN32
}


//////////////////////////////////////////////////////////////////////////
//
// The window tests build attached to the root (WindowLib's
// RootedBuildPlan.txt): no heap pointer was let go inside an object held
// only from the stack, counted by the object system from the start of
// main.  The classes of any that were are printed.
//
//////////////////////////////////////////////////////////////////////////
void TestNoUnrootedBuilds(void)
{
	SMapIterator	sIter;
	char*			szClass;
	int32*			piCount;
	bool			bResult;
	CMapStringInt*	pcClasses;

	BeginTests();
	if (gcObjects.NumUnrootedRemovals() != 0)
	{
		printf("Unrooted removals: %d, objects walked %d\n", (int)gcObjects.NumUnrootedRemovals(), (int)gcObjects.NumUnrootedWalked());
		pcClasses = gcObjects.GetUnrootedClasses();
		bResult = pcClasses->StartIteration(&sIter, (void**)&szClass, NULL, (void**)&piCount, NULL);
		while (bResult)
		{
			printf("  %d %s\n", (int)*piCount, szClass);
			bResult = pcClasses->Iterate(&sIter, (void**)&szClass, NULL, (void**)&piCount, NULL);
		}
	}
	AssertSize(0, gcObjects.NumUnrootedRemovals());
	gcObjects.SetCountUnrooted(false);
	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// No window's partial paint differed from drawing all of it while every
// window drew only what changed.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawEverywhere(size uiMismatchesBefore)
{
	BeginTests();
	AssertSize(uiMismatchesBefore, CWindow::GetTotalRedrawMismatches());
	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(void)
{
	CFileUtil	cFileUtil;
	int			iResult;
	size		uiMismatches;
	size		uiUnsetThemeReads;
	size		uiPasses;
	size		uiPass;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	cFileUtil.RemoveDir("Output");
	cFileUtil.MakeDir("Output");

	TestTransientClasses();
	TestWindowTheme();
	uiUnsetThemeReads = CWindowTheme::GetTotalUnsetReads();
	gcObjects.SetCountUnrooted(true);

	//Every test that uses windows, then again with every window drawing only what changed, each partial paint checked
	//against drawing all of it.  The calls are here, in main, for the 65s' suite (HCP65's TestWindowLib65), which makes
	//a program of each test main calls: one it leaves out on a processor is inside #ifndef NO_65X, NO_816 or NO_65C64
	//(TestLib/Assert.h), and main has no other directive.
	uiMismatches = 0;
	uiPasses = TestWindowPasses();
	for (uiPass = 0; uiPass < uiPasses; uiPass++)
	{
		if (uiPass == 1)
		{
			uiMismatches = CWindow::GetTotalRedrawMismatches();
			CWindow::SetDefaultRedraw(true, true);
		}

		TestRefWindow();
#ifndef NO_65X	//It times a window's waits by the clock, which a 65 program's waits don't move.
		TestRefWindowScreen();
#endif
		TestFlowContainer();
		TestFillContainer();
		TestGridContainer();
		TestNestedContainers();
		TestBorderLayoutHelper();
#ifndef NO_65X	//Over a 65 suite's 4G instructions: 17.4G on the 65C64, 71.9G cycles on the W65C816; passes given longer.
		TestCanvas();
#endif
		TestLabel();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816: 24.7G cycles; passes given longer.
		TestTextArea();
#endif
		TestTextAreaBackgrounds();
#ifndef NO_65X	//Over a 65 suite's 4G instructions: 12.3G on the 65C64, 37.2G cycles on the W65C816; passes given longer.
		TestTextAreaEdit();
#endif
		TestTextLineGaps();
		TestTextBackgrounds();
		TestTextSpans();
		TestTextAreaRows();
		TestTextAreaBands();
		TestTextAreaShapes();
		TestTextEditingInput();
		TestCodeEditor();
		TestDiffView();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816: 18.7G cycles; passes given longer.
		TestRichView();
#endif
		TestLineZones();
		TestScrollPane();
		TestProgressBar();
		TestNumberField();
		TestColourField();
		TestColourRampBar();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816: 20.7G cycles; passes given longer.
		TestNodeEditor();
#endif
		TestSplitContainer();
		TestToolbar();
		TestStatusBar();
		TestToolTips();
		TestComponentInput();
		TestComponentInputDevices();
		TestInputAction();
		TestKeymap();
		TestRevealingUndo();
		TestTabbedContainer();
#ifndef NO_65X	//Over a 65 suite's 4G instructions: 22.2G on the 65C64, 103.3G cycles on the W65C816; passes given longer.
		TestDocking();
#endif
#ifndef NO_65X	//They read WinInputLib's XML from the libraries' folder, which a 65 program's folder isn't beside.
		TestComponentInputWinRaw();
		TestComponentInputGamepad();
#endif
		TestInputSourceChannel();
		TestButton();
		TestButtonBar();
		TestList();
		TestTable();
		TestTree();
		TestTreeTable();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816: 35.7G cycles; passes given longer.
		TestMenu();
#endif
		TestTextField();
		TestClipboardHistory();
		TestPasteHistoryDialog();
		TestCheckBox();
		TestComboBox();
		TestCompletionField();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816: 27.6G cycles; passes given longer.
		TestDialog();
#endif
		TestForm();
#ifndef NO_816	//Over the 4G instructions a 65 suite gives it on the W65C816: 15.9G cycles; passes given longer.
		TestFileChooser();
#endif
		TestGoToDialog();
		TestChooserPopup();
		TestFindInFilesDialog();
		TestCaretBlink();
#ifndef NO_65X	//The 65s have no thread for its mixer; on the W65C816 its looped module's frames (3.4MB, three times) don't fit.
		TestSoundMixer();
#endif
#ifndef NO_65X	//A changed window is painted when its frame is due by the clock; the 65s have none, so it never ends.
		TestWindowRedraw();
#endif

		if (uiPass == 0)
		{
			TestPartialRedraw();
		}
	}
	CWindow::SetDefaultRedraw(false, false);
	if (uiPasses == 2)
	{
		TestPartialRedrawEverywhere(uiMismatches);
	}
	TestNoUnsetThemeReads(uiUnsetThemeReads);
	TestNoUnrootedBuilds();

	RunNativeCanvasTests();

	cFileUtil.RemoveDir("Output");

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

