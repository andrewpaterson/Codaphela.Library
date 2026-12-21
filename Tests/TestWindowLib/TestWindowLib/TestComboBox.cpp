#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/ComboBox.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertGeometric.h"
#include "TestLib/AssertFile.h"
#include "ScriptFramesTick.h"
#include "TestMenu.h"
#include "TestLabel.h"


#define AssertLog(e)	AssertString(e, szLog.Text()); szLog.Clear()


//////////////////////////////////////////////////////////////////////////
//
// Logs "Chose:text;".
//
//////////////////////////////////////////////////////////////////////////
class CTestComboBoxListener
{
public:
	CChars*		mpszLog;

	void Init(CChars* pszLog)
	{
		mpszLog = pszLog;
	}

	void SelectionChanged(CComboBox* pcCombo)
	{
		mpszLog->Append("Chose:");
		mpszLog->Append(pcCombo->GetSelectedText());
		mpszLog->Append(";");
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A combo box of directions at the top left of the window.  Its list is a
// menu with a narrow icon column.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComboBox> CreateTestComboBox(Ptr<CWindow> pWindow)
{
	Ptr<CFillContainer>		pFill;
	Ptr<CComboBox>			pCombo;
	Ptr<CFont>				pFont;
	SInsets					sInsets;
	int						aiInsets[4] = { 10, 10, 10, 10 };

	pFill = OTMalloc<CFillContainer>(pWindow);
	sInsets.Init(aiInsets);
	pFill->SetInsets(&sInsets);
	pWindow->SetContainer(pFill);

	pFont = GenerateMenuFont(pWindow);
	pCombo = OTMalloc<CComboBox>(pWindow, CJewelTheme::CreateDarkTheme(pWindow, pFont));
	pCombo->AddItem("North");
	pCombo->AddItem("East");
	pCombo->AddItem("South");
	pCombo->AddItem("West");
	pCombo->SetAlignment(CSH_Left, CSV_Top);
	pFill->AddComponent(pCombo);
	return pCombo;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestComboBoxChoosing(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CComboBox>			pCombo;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CFocus>				pFocus;
		Ptr<CPopup>				pPopup;
		CTestComboBoxListener	cListener;
		CPointer				pNull;
		CChars					szLog;
		SInt32Vec2				sVec;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Combo Box Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFocus = pTestWindow->GetFocus();
		pCombo = CreateTestComboBox(pTestWindow);
		pMenu = pCombo->GetMenu();
		pCombo->GetSelectionEvent()->Add(&cListener, &CTestComboBoxListener::SelectionChanged);
		pTestWindow->Layout();

		//The first item is chosen.
		AssertSize(4, pCombo->NumItems());
		AssertInt(0, pCombo->GetSelected());
		AssertString("North", pCombo->GetSelectedText());
		AssertString("North", pCombo->GetTextLabel()->GetText());

		//Pressing it opens the list below it, as wide as it, with the chosen item selected.
		MoveTo(pTestWindow, ComponentCentre(pCombo));
		AssertInt(BS_MouseOver, pCombo->GetBorderState());
		Click(pTestWindow);
		AssertTrue(pCombo->IsOpen());
		AssertInt(BS_Focussed, pCombo->GetBorderState());
		AssertTrue(pFocus->GetFocussedComponent() == pMenu);
		pPopup = pTestWindow->GetPopup(pMenu);
		sVec = pPopup->GetPosition();
		AssertInt32Vec2(10, 10 + pCombo->GetActualSize().y, &sVec);
		AssertInt(pCombo->GetActualSize().x, pPopup->GetActualSize().x);
		AssertInt(0, pMenu->GetSelected());

		//Choosing an item closes the list, shows the item and gives the keys back.
		MoveTo(pTestWindow, MenuRowCentre(pMenu, 2));
		Click(pTestWindow);
		AssertFalse(pCombo->IsOpen());
		AssertInt(2, pCombo->GetSelected());
		AssertString("South", pCombo->GetTextLabel()->GetText());
		AssertTrue(pFocus->GetFocussedComponent() == pCombo);
		AssertLog("Chose:South;");

		//Up and down choose while it is closed.
		pTestWindow->InputCommand(CIC_Down, true);
		AssertString("West", pCombo->GetSelectedText());
		pTestWindow->InputCommand(CIC_Down, true);
		AssertString("West", pCombo->GetSelectedText());
		pTestWindow->InputCommand(CIC_Up, true);
		AssertString("South", pCombo->GetSelectedText());
		AssertLog("Chose:West;Chose:South;");

		//Space opens it and escape closes it again without choosing.
		pTestWindow->InputCommand(CIC_Space, true);
		AssertTrue(pCombo->IsOpen());
		pTestWindow->InputCommand(CIC_Down, true);
		pTestWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(pCombo->IsOpen());
		AssertString("South", pCombo->GetSelectedText());
		AssertTrue(pFocus->GetFocussedComponent() == pCombo);
		AssertLog("");

		//Enter on the open list chooses the selected item.
		pTestWindow->InputCommand(CIC_Space, true);
		pTestWindow->InputCommand(CIC_Up, true);
		pTestWindow->InputCommand(CIC_Enter, true);
		AssertFalse(pCombo->IsOpen());
		AssertString("East", pCombo->GetSelectedText());
		AssertLog("Chose:East;");

		//Pressing it again while open closes it.
		MoveTo(pTestWindow, ComponentCentre(pCombo));
		Click(pTestWindow);
		AssertTrue(pCombo->IsOpen());
		Click(pTestWindow);
		AssertFalse(pCombo->IsOpen());

		//Choosing the chosen item doesn't tell the listeners.
		Click(pTestWindow);
		MoveTo(pTestWindow, MenuRowCentre(pMenu, 1));
		Click(pTestWindow);
		AssertString("East", pCombo->GetSelectedText());
		AssertLog("");

		//The window is freed with the list open, the combo box, its list and the popup go together.
		MoveTo(pTestWindow, ComponentCentre(pCombo));
		Click(pTestWindow);
		AssertTrue(pCombo->IsOpen());

		ValidateLabelObjects();

		AssertTrue(pCombo->GetSelectionEvent()->Remove(&cListener));
		pPopup = NULL;
		pMenu = NULL;
		pCombo = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// Disabled, a combo box can't be opened by a press or space, its choice
// isn't changed by the keys, and it doesn't take the focus; its owner can
// still choose; disabled while open it closes; enabled again it works.
//
//////////////////////////////////////////////////////////////////////////
void TestComboBoxDisabled(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CComboBox>			pCombo;
		Ptr<CFocus>				pFocus;
		CTestComboBoxListener	cListener;
		CPointer				pNull;
		CChars					szLog;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Combo Box Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFocus = pTestWindow->GetFocus();
		pCombo = CreateTestComboBox(pTestWindow);
		pCombo->GetSelectionEvent()->Add(&cListener, &CTestComboBoxListener::SelectionChanged);
		pTestWindow->Layout();
		AssertTrue(pCombo->IsEnabled());

		pCombo->SetEnabled(false);
		AssertFalse(pCombo->IsEnabled());
		MoveTo(pTestWindow, ComponentCentre(pCombo));
		Click(pTestWindow);
		AssertFalse(pCombo->IsOpen());
		AssertFalse(pFocus->GetFocussedComponent() == pCombo);
		pFocus->SetFocus(pCombo);
		pTestWindow->InputCommand(CIC_Space, true);
		pTestWindow->InputCommand(CIC_Down, true);
		AssertFalse(pCombo->IsOpen());
		AssertString("North", pCombo->GetSelectedText());
		AssertLog("");
		pCombo->Select(2);
		AssertString("South", pCombo->GetSelectedText());

		//Enabled, it opens and chooses again; disabled while open, it closes.
		pCombo->SetEnabled(true);
		MoveTo(pTestWindow, ComponentCentre(pCombo));
		Click(pTestWindow);
		AssertTrue(pCombo->IsOpen());
		pCombo->SetEnabled(false);
		AssertFalse(pCombo->IsOpen());
		pCombo->SetEnabled(true);
		pFocus->SetFocus(pCombo);
		pTestWindow->InputCommand(CIC_Down, true);
		AssertString("West", pCombo->GetSelectedText());
		AssertLog("Chose:West;");

		AssertTrue(pCombo->GetSelectionEvent()->Remove(&cListener));
		pCombo = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


struct SComboBoxFrames
{
	Ptr<CComboBox>	pCombo;
};


//////////////////////////////////////////////////////////////////////////
//
// Frame 0: closed.  1: the pointer over it.  2: open with the pointer over
// the third item.
//
//////////////////////////////////////////////////////////////////////////
bool ComboBoxFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	Ptr<CComboBox>	pCombo;

	pCombo = ((SComboBoxFrames*)pvContext)->pCombo;
	if (iFrame == 0)
	{
		MoveTo(pWindow, ComponentCentre(pCombo));
		return true;
	}
	else if (iFrame == 1)
	{
		Click(pWindow);
		MoveTo(pWindow, MenuRowCentre(pCombo->GetMenu(), 2));
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestComboBoxFrames(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "ComboBoxFrames";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CScriptFramesTick>		pTick;
		SComboBoxFrames				sFrames;
		CChars						szExpectedDirectory;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 160, 190, szDirectory);
		pTick = OTMalloc<CScriptFramesTick>(ComboBoxFrames, &sFrames);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Combo Box Frames", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x2B, 0x2D, 0x30)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		sFrames.pCombo = CreateTestComboBox(pTestWindow);
		sFrames.pCombo->SetDesiredSize(120, -1);

		pTestWindow->Show();

		ValidateLabelObjects();

		sFrames.pCombo = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;

		szExpectedDirectory.Init(szDirectory);
		szExpectedDirectory.Replace("Output", "Input");
		AssertDirectory(szExpectedDirectory.Text(), szDirectory);
		szExpectedDirectory.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Made narrower than its widest item, a combo box still shows its chevron
// at its right and shortens the chosen item's text; an item that fits is
// shown whole.
//
//////////////////////////////////////////////////////////////////////////
void TestComboBoxNarrow(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CComboBox>			pCombo;
		Ptr<CLabel>				pText;
		CPointer				pNull;
		const char*				szShown;
		size					uiLength;
		int32					iRight;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Combo Box Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pCombo = CreateTestComboBox(pTestWindow);
		pCombo->AddItem("Shared.props, 2 projects, every HCP65C816 configuration");
		pCombo->Select(4);
		pCombo->SetDesiredSize(120, -1);
		pTestWindow->Layout();

		//The text ends in three full stops (the test's font has no ellipsis) and is left of the chevron, which is
		//inside the combo box.
		pText = pCombo->GetTextLabel();
		AssertString("Shared.props, 2 projects, every HCP65C816 configuration", pText->GetText());
		szShown = pText->GetShownText();
		uiLength = strlen(szShown);
		AssertTrue(uiLength > 3);
		AssertString("...", &szShown[uiLength - 3]);
		AssertTrue(strncmp(szShown, "Shared.props", uiLength - 3 < 12 ? uiLength - 3 : 12) == 0);
		iRight = pCombo->GetPosition().x + pCombo->GetActualSize().x;
		AssertTrue(pCombo->GetChevron()->GetPosition().x + pCombo->GetChevron()->GetActualSize().x <= iRight);
		AssertTrue(pText->GetPosition().x + (int32)pText->GetFont()->CalculateWidth(szShown) <= pCombo->GetChevron()->GetPosition().x);

		//A short item is shown whole.
		pCombo->Select(1);
		pTestWindow->Layout();
		AssertString("East", pText->GetShownText());

		ValidateLabelObjects();

		pText = NULL;
		pCombo = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
// Items added from an array of texts, the first chosen; an item chosen by
// its text, with and without case, and a text no item has leaving the
// choice as it was; none calls the selection event.
//
//////////////////////////////////////////////////////////////////////////
void TestComboBoxItemsByText(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CComboBox>			pCombo;
		CTestComboBoxListener	cListener;
		CPointer				pNull;
		CChars					szLog;
		CArrayChars				aszTexts;

		szLog.Init();
		cListener.Init(&szLog);
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Combo Box Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pCombo = CreateTestComboBox(pTestWindow);
		pCombo->GetSelectionEvent()->Add(&cListener, &CTestComboBoxListener::SelectionChanged);
		pTestWindow->Layout();

		pCombo->RemoveAllItems();
		aszTexts.Init();
		aszTexts.Add("Debug");
		aszTexts.Add("Release");
		aszTexts.Add("Reference");
		pCombo->AddItems(&aszTexts);
		aszTexts.Kill();
		AssertSize(3, pCombo->NumItems());
		AssertString("Release", pCombo->GetItemText(1));
		AssertString("Debug", pCombo->GetSelectedText());

		AssertTrue(pCombo->SelectText("Reference"));
		AssertInt(2, pCombo->GetSelected());
		AssertFalse(pCombo->SelectText("release"));
		AssertInt(2, pCombo->GetSelected());
		AssertTrue(pCombo->SelectText("release", false));
		AssertString("Release", pCombo->GetSelectedText());
		AssertFalse(pCombo->SelectText("Missing"));
		AssertInt(1, pCombo->GetSelected());
		AssertLog("");

		AssertTrue(pCombo->GetSelectionEvent()->Remove(&cListener));
		pCombo = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		szLog.Kill();
	}

	pNativeFactory = NULL;
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestComboBox(void)
{
	BeginTests();
	ObjectsInit();

	TestComboBoxChoosing();
	TestComboBoxDisabled();
	TestComboBoxItemsByText();
	TestComboBoxFrames();
	TestComboBoxNarrow();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

