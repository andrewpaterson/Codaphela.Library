#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/Toolbar.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/Label.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestMenu.h"


//An application's commands for the toolbar tests: log when they run.
class CTestToolbarCommands
{
public:
	CChars*		mpszLog;

	void Build(void) { mpszLog->Append("Build;"); }
	void Run(void) { mpszLog->Append("Run;"); }

	bool	mbOn;
	bool	mbCanStep;

	void Toggle(void) { mbOn = !mbOn; }
	bool IsOn(void) { return mbOn; }
	void Step(void) { mpszLog->Append("Step;"); mbCanStep = false; }
	bool CanStep(void) { return mbCanStep; }
};


//////////////////////////////////////////////////////////////////////////
//
// A toolbar along the top of a window: the inset, a command's icon
// button, a separator, a command's caption button, a stretch and a label
// at the far end.  Each is its own size, centred across the bar, which is
// the theme's thickness high and as wide as the window.
//
//////////////////////////////////////////////////////////////////////////
void TestToolbarLayout(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CGridContainer>		pMain;
		Ptr<CToolbar>			pToolbar;
		Ptr<CCommandSet>		pCommands;
		Ptr<CButton>			pRun;
		Ptr<CButton>			pBuild;
		Ptr<CLabel>				pBranch;
		CTestToolbarCommands	cCommands;
		CPointer				pNull;
		CChars					szLog;
		CInt32Rect				cRun;
		CInt32Rect				cBuild;
		CInt32Rect				cBranch;
		CInt32Rect				cBar;
		int32					iThickness;

		szLog.Init();
		cCommands.mpszLog = &szLog;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 400, 100, (char*)NULL);
		pWindow = OMalloc<CWindow>("Toolbar Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));
		iThickness = pTheme->GetMetric(TM_ToolbarThickness);

		pCommands = OMalloc<CCommandSet>();
		pCommands->Add("Run", "Run", "F5", pTheme->GetImage(TI_NextArrow), &cCommands, &CTestToolbarCommands::Run);
		pCommands->Add("Build", "Build", "Shift+Control+B", Ptr<CImageCel>(), &cCommands, &CTestToolbarCommands::Build);

		pToolbar = OMalloc<CToolbar>(pWindow, pTheme, false);
		AssertFalse(pToolbar->IsVertical());
		pRun = pToolbar->AddCommand(pCommands->Find("Run"));
		pToolbar->AddSeparator();
		pBuild = pToolbar->AddCommand(pCommands->Find("Build"));
		pToolbar->AddStretch();
		AssertTrue(pToolbar->IsStretched());
		pBranch = OMalloc<CLabel>(pWindow, pTheme->GetFont(), "main");
		pToolbar->Append(pBranch);

		pMain = OMalloc<CGridContainer>(pWindow);
		pMain->AddComponent(pToolbar, 0, 0, 1, 1, 1, 0);
		pMain->AddComponent(OMalloc<CFillContainer>(pWindow), 0, 1, 1, 1, 1, 1);  //The window's content under it.
		pWindow->SetContainer(pMain);
		pWindow->Layout();

		pToolbar->GetActualBounds(&cBar);
		AssertInt(0, cBar.GetLeft());
		AssertInt(0, cBar.GetTop());
		AssertInt(400, cBar.GetWidth());
		AssertInt(iThickness, cBar.GetHeight());

		//The icon button is flat, after the inset; the caption button after the separator's space.
		AssertTrue(pRun->GetIcon() == pTheme->GetImage(TI_NextArrow));
		AssertTrue(StrEmpty(pRun->GetCaption()));
		AssertString("Build", pBuild->GetCaption());
		pRun->GetActualBounds(&cRun);
		pBuild->GetActualBounds(&cBuild);
		AssertInt(pTheme->GetMetric(TM_ToolbarInset), cRun.GetLeft());
		AssertInt(cRun.GetRight() + pTheme->GetMetric(TM_ToolbarSeparatorSpace), cBuild.GetLeft());
		AssertInt((iThickness - cRun.GetHeight()) / 2, cRun.GetTop());
		AssertInt((iThickness - cBuild.GetHeight()) / 2, cBuild.GetTop());

		//After the stretch: at the far end, the inset from it.
		pBranch->GetActualBounds(&cBranch);
		AssertInt(400 - pTheme->GetMetric(TM_ToolbarInset), cBranch.GetRight());

		//Its buttons run their commands.
		pRun->Click();
		pBuild->Click();
		AssertString("Run;Build;", szLog.Text());

		pBranch = NULL;
		pBuild = NULL;
		pRun = NULL;
		pToolbar = NULL;
		pMain = NULL;
		pCommands = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A column of tool buttons down a window's side, as IntelliJ's tool
// window stripes: the theme's thickness wide, the buttons from the top
// after the inset, the space left over after the last.
//
//////////////////////////////////////////////////////////////////////////
void TestToolbarVertical(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CGridContainer>		pMain;
		Ptr<CToolbar>			pStripe;
		Ptr<CCommandSet>		pCommands;
		Ptr<CButton>			pFirst;
		Ptr<CButton>			pSecond;
		CTestToolbarCommands	cCommands;
		CPointer				pNull;
		CChars					szLog;
		CInt32Rect				cFirst;
		CInt32Rect				cSecond;
		CInt32Rect				cStripe;

		szLog.Init();
		cCommands.mpszLog = &szLog;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 300, (char*)NULL);
		pWindow = OMalloc<CWindow>("Stripe Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));
		pTheme->SetMetric(TM_ToolbarThickness, 40);

		pCommands = OMalloc<CCommandSet>();
		pCommands->Add("Run", "Run", "", pTheme->GetImage(TI_NextArrow), &cCommands, &CTestToolbarCommands::Run);
		pCommands->Add("Back", "Back", "", pTheme->GetImage(TI_PreviousArrow), &cCommands, &CTestToolbarCommands::Run);

		pStripe = OMalloc<CToolbar>(pWindow, pTheme, true);
		AssertTrue(pStripe->IsVertical());
		pFirst = pStripe->AddCommand(pCommands->Find("Run"));
		pStripe->AddSeparator();
		pSecond = pStripe->AddCommand(pCommands->Find("Back"));
		AssertFalse(pStripe->IsStretched());

		pMain = OMalloc<CGridContainer>(pWindow);
		pMain->AddComponent(pStripe, 0, 0, 1, 1, 0, 1);
		pMain->AddComponent(OMalloc<CFillContainer>(pWindow), 1, 0, 1, 1, 1, 1);  //The window's content beside it.
		pWindow->SetContainer(pMain);
		pWindow->Layout();

		pStripe->GetActualBounds(&cStripe);
		AssertInt(40, cStripe.GetWidth());
		AssertInt(300, cStripe.GetHeight());
		pFirst->GetActualBounds(&cFirst);
		pSecond->GetActualBounds(&cSecond);
		AssertInt(pTheme->GetMetric(TM_ToolbarInset), cFirst.GetTop());
		AssertInt(cFirst.GetBottom() + pTheme->GetMetric(TM_ToolbarSeparatorSpace), cSecond.GetTop());
		AssertInt((40 - cFirst.GetWidth()) / 2, cFirst.GetLeft());

		pSecond = NULL;
		pFirst = NULL;
		pStripe = NULL;
		pMain = NULL;
		pCommands = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A command's button has its command's caption and keys as its tool tip,
// as a menu item shows them.  A button with a caption only has its
// command's tip if the command has keys.  A tip set on the button is its
// own.
//
//////////////////////////////////////////////////////////////////////////
void TestToolbarCommandToolTips(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CToolbar>			pToolbar;
		Ptr<CCommandSet>		pCommands;
		Ptr<CButton>			pRun;
		Ptr<CButton>			pBuild;
		Ptr<CButton>			pClean;
		Ptr<CButton>			pPlain;
		CTestToolbarCommands	cCommands;
		CPointer				pNull;
		CChars					szLog;
		CChars					szTip;

		szLog.Init();
		cCommands.mpszLog = &szLog;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 400, 100, (char*)NULL);
		pWindow = OMalloc<CWindow>("Toolbar Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));

		pCommands = OMalloc<CCommandSet>();
		pCommands->Add("Run", "Run", "", pTheme->GetImage(TI_NextArrow), &cCommands, &CTestToolbarCommands::Run);
		pCommands->Add("Build", "Build Solution", "Shift+Control+B", Ptr<CImageCel>(), &cCommands, &CTestToolbarCommands::Build);
		pCommands->Add("Clean", "Clean", "", Ptr<CImageCel>(), &cCommands, &CTestToolbarCommands::Build);

		pToolbar = OMalloc<CToolbar>(pWindow, pTheme, false);
		pRun = pToolbar->AddCommand(pCommands->Find("Run"));
		pBuild = pToolbar->AddCommand(pCommands->Find("Build"));
		pClean = pToolbar->AddCommand(pCommands->Find("Clean"));
		pPlain = OMalloc<CButton>(pWindow, pTheme, "Plain");
		pToolbar->Append(pPlain);

		//An icon button: its command's caption.
		szTip.Init();
		AssertTrue(pRun->GetToolTip(&szTip));
		AssertString("Run", szTip.Text());

		//A caption button whose command has keys: the caption and the keys.
		szTip.Clear();
		AssertTrue(pBuild->GetToolTip(&szTip));
		AssertString("Build Solution (Ctrl+Shift+B)", szTip.Text());

		//A caption button whose command has no keys, and a button without a command: none.
		szTip.Clear();
		AssertFalse(pClean->GetToolTip(&szTip));
		AssertFalse(pPlain->GetToolTip(&szTip));
		AssertString("", szTip.Text());

		//Its own tip wins.
		pRun->SetToolTip("Run the program");
		AssertTrue(pRun->GetToolTip(&szTip));
		AssertString("Run the program", szTip.Text());
		pRun->SetToolTip(NULL);
		szTip.Clear();
		AssertTrue(pRun->GetToolTip(&szTip));
		AssertString("Run", szTip.Text());
		szTip.Kill();

		pPlain = NULL;
		pClean = NULL;
		pBuild = NULL;
		pRun = NULL;
		pToolbar = NULL;
		pCommands = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A command's button looks as its command is: on while a command that is
// on or off is on, and with its disabled icon while the command can't
// run.  A click of any of the toolbar's buttons shows them again, as does
// Refresh.
//
//////////////////////////////////////////////////////////////////////////
void TestToolbarCommandStates(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CToolbar>			pToolbar;
		Ptr<CCommandSet>		pCommands;
		Ptr<CButton>			pToggle;
		Ptr<CButton>			pStep;
		CTestToolbarCommands	cCommands;
		CPointer				pNull;
		CChars					szLog;

		szLog.Init();
		cCommands.mpszLog = &szLog;
		cCommands.mbOn = false;
		cCommands.mbCanStep = true;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 400, 100, (char*)NULL);
		pWindow = OMalloc<CWindow>("Toolbar Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));

		pCommands = OMalloc<CCommandSet>();
		pCommands->Add("Toggle", "Toggle", "", pTheme->GetImage(TI_NextArrow), &cCommands, &CTestToolbarCommands::Toggle)->SetCheckedCheck(&cCommands, &CTestToolbarCommands::IsOn);
		pCommands->Add("Step", "Step", "", pTheme->GetImage(TI_NextArrow), &cCommands, &CTestToolbarCommands::Step)->SetEnabledCheck(&cCommands, &CTestToolbarCommands::CanStep);
		AssertTrue(pCommands->Find("Toggle")->IsCheckable());
		AssertFalse(pCommands->Find("Toggle")->IsChecked());
		AssertFalse(pCommands->Find("Step")->IsCheckable());
		AssertFalse(pCommands->Find("Step")->IsChecked());

		pToolbar = OMalloc<CToolbar>(pWindow, pTheme, false);
		pToggle = pToolbar->AddCommand(pCommands->Find("Toggle"));
		pStep = pToolbar->AddCommand(pCommands->Find("Step"), pTheme->GetImage(TI_Chevron));
		AssertSize(2, pToolbar->NumCommandButtons());
		AssertTrue(pToolbar->GetCommandButton(1) == pStep);
		AssertFalse(pToggle->IsHighlighted());
		AssertFalse(pToolbar->IsShownDisabled(0));
		AssertFalse(pToolbar->IsShownDisabled(1));
		AssertTrue(pStep->GetIcon() == pTheme->GetImage(TI_NextArrow));

		//Clicked on, then off.
		pToggle->Click();
		AssertTrue(pCommands->Find("Toggle")->IsChecked());
		AssertTrue(pToggle->IsHighlighted());
		pToggle->Click();
		AssertFalse(pToggle->IsHighlighted());

		//Step can't be run again once it has: its button has its disabled icon, and clicking it does nothing.
		pStep->Click();
		AssertString("Step;", szLog.Text());
		AssertTrue(pToolbar->IsShownDisabled(1));
		AssertTrue(pStep->GetIcon() == pTheme->GetImage(TI_Chevron));
		pStep->Click();
		AssertString("Step;", szLog.Text());

		//What changes elsewhere is shown by Refresh.
		cCommands.mbCanStep = true;
		cCommands.mbOn = true;
		AssertTrue(pToolbar->IsShownDisabled(1));
		pToolbar->Refresh();
		AssertFalse(pToolbar->IsShownDisabled(1));
		AssertTrue(pStep->GetIcon() == pTheme->GetImage(TI_NextArrow));
		AssertTrue(pToggle->IsHighlighted());

		pStep = NULL;
		pToggle = NULL;
		pToolbar = NULL;
		pCommands = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A vertical toolbar too short for its buttons keeps them at their size:
// those that fit from the top, then the more button, whose menu has the
// commands of the rest, a separator where a group's line was between them.
// Long enough again, every button is back and the more button gone.
//
//////////////////////////////////////////////////////////////////////////
void TestToolbarOverflow(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pWindow;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CFillContainer>		pFill;
		Ptr<CToolbar>			pToolbar;
		Ptr<CCommandSet>		pCommands;
		Ptr<CButton>			pA;
		Ptr<CButton>			pB;
		Ptr<CButton>			pC;
		Ptr<CButton>			pMore;
		Ptr<CMenuContainer>		pMenu;
		CTestToolbarCommands	cCommands;
		CPointer				pNull;
		CChars					szLog;
		CInt32Rect				cB;
		CInt32Rect				cMore;
		int32					iLength;
		int32					iThickness;

		szLog.Init();
		cCommands.mpszLog = &szLog;
		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 400, (char*)NULL);
		pWindow = OMalloc<CWindow>("Toolbar Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));
		iThickness = pTheme->GetMetric(TM_ToolbarThickness);

		pCommands = OMalloc<CCommandSet>();
		pCommands->Add("A", "Alpha", "", pTheme->GetImage(TI_NextArrow), &cCommands, &CTestToolbarCommands::Run);
		pCommands->Add("B", "Beta", "", pTheme->GetImage(TI_PreviousArrow), &cCommands, &CTestToolbarCommands::Run);
		pCommands->Add("C", "Gamma", "", pTheme->GetImage(TI_Refresh), &cCommands, &CTestToolbarCommands::Run);
		pCommands->Add("D", "Delta", "F5", pTheme->GetImage(TI_Home), &cCommands, &CTestToolbarCommands::Build);
		pCommands->Add("E", "Epsilon", "", pTheme->GetImage(TI_Delete), &cCommands, &CTestToolbarCommands::Run);

		pToolbar = OMalloc<CToolbar>(pWindow, pTheme, true);
		pA = pToolbar->AddCommand(pCommands->Find("A"));
		pB = pToolbar->AddCommand(pCommands->Find("B"));
		pToolbar->AddSeparator();
		pC = pToolbar->AddCommand(pCommands->Find("C"));
		pToolbar->AddSeparator();
		pToolbar->AddCommand(pCommands->Find("D"));
		pToolbar->AddCommand(pCommands->Find("E"));
		pMore = pToolbar->GetMoreButton();
		pMenu = pToolbar->GetMoreMenu();
		AssertTrue(pMore->GetIcon() == pTheme->GetImage(TI_MoreDown));
		AssertTrue(pToolbar->GetOverflow() == pMore);
		AssertSize(8, pToolbar->NumItems());

		pFill = OMalloc<CFillContainer>(pWindow);
		pToolbar->SetAlignment(CSH_Left, CSV_Stretch);
		pFill->AddComponent(pToolbar);
		pWindow->SetContainer(pFill);
		pWindow->Layout();

		//Tall enough: every button, no more button.
		AssertFalse(pToolbar->IsOverflowing());
		AssertSize(8, pToolbar->NumShown());
		AssertTrue(pMore->GetParent().IsNull());
		pB->GetActualBounds(&cB);
		pWindow->GetFocus()->SetFocus(pA);

		//Just long enough for the inset, A and B, the more button and the end gap: the rest are off the bar.  The
		//buttons keep their size and the more button follows B.
		iLength = cB.GetBottom() + pMore->GetDesiredSize().y + pTheme->GetMetric(TM_ToolbarInset);
		pToolbar->Layout(SInt32Vec2(0, 0), SInt32Vec2(iThickness, iLength));
		AssertTrue(pToolbar->IsOverflowing());
		AssertSize(3, pToolbar->NumShown());
		AssertTrue(pMore->GetParent() == pToolbar);
		AssertTrue(pC->GetParent().IsNull());
		AssertInt(cB.GetHeight(), pB->GetActualSize().y);
		pMore->GetActualBounds(&cMore);
		AssertInt(cB.GetBottom(), cMore.GetTop());
		AssertTrue(cMore.GetBottom() <= iLength);

		//A button that stays on the bar isn't taken off and put back: it keeps the focus (a tool window's toolbar lost it
		//as the window was first laid out).
		AssertTrue(pWindow->GetFocus()->GetFocussedComponent() == pA);

		//A pixel shorter, B goes too.
		pToolbar->Layout(SInt32Vec2(0, 0), SInt32Vec2(iThickness, iLength - 1));
		AssertSize(2, pToolbar->NumShown());
		pToolbar->Layout(SInt32Vec2(0, 0), SInt32Vec2(iThickness, iLength));
		AssertSize(3, pToolbar->NumShown());

		//The more menu: C, a separator for the line between C and D, D with its keys, E; choosing one runs it.
		pToolbar->OpenMoreMenu();
		AssertTrue(pMenu->IsOpen());
		AssertSize(3, pMenu->NumItems());
		AssertInt(4, pMenu->NumRows());
		AssertString("Gamma", pMenu->GetItem(0)->GetText());
		AssertString("Delta", pMenu->GetItem(1)->GetText());
		AssertString("Epsilon", pMenu->GetItem(2)->GetText());
		AssertInt(0, pMenu->GetItemRow(pMenu->GetItem(0)));
		AssertInt(2, pMenu->GetItemRow(pMenu->GetItem(1)));
		AssertTrue(pMenu->GetItem(1)->GetCommand() == pCommands->Find("D"));
		pMenu->Click(pMenu->GetItem(1));
		AssertString("Build;", szLog.Text());
		AssertFalse(pMenu->IsOpen());

		//Long enough again: every button, no more button; it needs only the more button and the end gap.
		pToolbar->Layout(SInt32Vec2(0, 0), SInt32Vec2(iThickness, 400));
		AssertFalse(pToolbar->IsOverflowing());
		AssertTrue(pMore->GetParent().IsNull());
		AssertTrue(pC->GetParent() == pToolbar);
		pToolbar->SetRequiredSize();
		AssertInt(pMore->GetDesiredSize().y + pTheme->GetMetric(TM_ToolbarInset), pToolbar->GetRequiredSize().y);

		pMenu = NULL;
		pMore = NULL;
		pC = NULL;
		pB = NULL;
		pA = NULL;
		pToolbar = NULL;
		pFill = NULL;
		pCommands = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		szLog.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestToolbar(void)
{
	BeginTests();
	ObjectsInit();

	TestToolbarLayout();
	TestToolbarVertical();
	TestToolbarCommandToolTips();
	TestToolbarCommandStates();
	TestToolbarOverflow();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

