#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/DamageArea.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/TabbedContainer.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"


//Keeps what it was told: the tabs and, in szEvents, the order (S selected, R removed, D double clicked).
class CTestTabbedContainerListener
{
public:
	CTabComponent*	mpcDoubleClicked;
	CTabComponent*	mpcSelected;
	CTabComponent*	mpcRemoved;
	CComponent*		mpcRemovedPage;
	int				miDoubleClicks;
	char			mszEvents[32];

	void Init(void)
	{
		mpcDoubleClicked = NULL;
		mpcSelected = NULL;
		mpcRemoved = NULL;
		mpcRemovedPage = NULL;
		miDoubleClicks = 0;
		mszEvents[0] = '\0';
	}

	void Event(char c)
	{
		size	uiLength;

		uiLength = strlen(mszEvents);
		if (uiLength + 1 < sizeof(mszEvents))
		{
			mszEvents[uiLength] = c;
			mszEvents[uiLength + 1] = '\0';
		}
	}

	void TabSelected(CTabComponent* pcTab)
	{
		mpcSelected = pcTab;
		Event('S');
	}

	void TabRemoved(CTabComponent* pcTab, CComponent* pcPage)
	{
		mpcRemoved = pcTab;
		mpcRemovedPage = pcPage;
		Event('R');
	}

	void TabDoubleClicked(CTabComponent* pcTab)
	{
		mpcDoubleClicked = pcTab;
		miDoubleClicks++;
		Event('D');
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCanvas> CreateTabbedPage(Ptr<CWindow> pWindow)
{
	Ptr<CCanvas>	pPage;

	pPage = OMalloc<CCanvas>(pWindow, OMalloc<CClearCanvasDraw>(Set32BitColour((uint8)0x1E, 0x1F, 0x22)));
	pPage->SetAlignment(CSH_Stretch, CSV_Stretch);
	return pPage;
}


//////////////////////////////////////////////////////////////////////////
//
// The window is 240x100, wide enough for its tabs.  The tabs are on a bar along the top and the
// selected tab's page fills the rest.
//
//////////////////////////////////////////////////////////////////////////
void TestTabbedContainerTabs(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CTabbedContainer>		pTabbed;
		Ptr<CCanvas>				pInput;
		Ptr<CCanvas>				pEditor;
		Ptr<CTabComponent>			pInputTab;
		Ptr<CTabComponent>			pEditorTab;
		Ptr<CTabComponent>			pFileTab;
		Ptr<CCanvas>				pFile;
		int32						iBarHeight;
		int32						iEditorWidth;
		SInt32Vec2					sNoWidth;
		CTestTabbedContainerListener	cListener;

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 240, 100, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Tabbed Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pTestWindow);

		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pTabbed = OMalloc<CTabbedContainer>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pTabbed);
		pInput = CreateTabbedPage(pTestWindow);
		pEditor = CreateTabbedPage(pTestWindow);
		pFile = CreateTabbedPage(pTestWindow);
		pInputTab = pTabbed->AddTab("Input", pInput);
		pEditorTab = pTabbed->AddTab("Editor", pEditor);
		pFileTab = pTabbed->AddTab("File", pFile, pTheme->GetImage(TI_TabClose), true);
		AssertSize(3, pTabbed->NumTabs());
		AssertFalse(pInputTab->IsClosable());
		AssertTrue(pInputTab->GetIcon().IsNull());
		AssertTrue(pFileTab->IsClosable());
		AssertTrue(pFileTab->GetIcon().IsNotNull());
		AssertString("File", pFileTab->GetText());

		//The first tab added is selected.  Its page is under the bar and the separator line.
		pTestWindow->Layout();
		AssertTrue(pTabbed->GetSelected() == pInputTab);
		AssertTrue(pInputTab->IsSelected());
		AssertFalse(pEditorTab->IsSelected());
		iBarHeight = pInputTab->GetActualSize().y;
		AssertTrue(iBarHeight > 0);
		AssertInt(0, pInputTab->GetPosition().y);
		AssertInt(iBarHeight, pFileTab->GetActualSize().y);
		AssertTrue(pEditorTab->GetPosition().x > pInputTab->GetPosition().x);
		AssertTrue(pFileTab->GetPosition().x > pEditorTab->GetPosition().x);
		AssertTrue(pInput->GetParent().IsNotNull());
		AssertTrue(pEditor->GetParent().IsNull());
		AssertInt(iBarHeight + 1, pInput->GetPosition().y);
		AssertInt(240, pInput->GetActualSize().x);
		AssertInt(100 - iBarHeight - 1, pInput->GetActualSize().y);

		//The icon is left of the name, the cross right of it.
		AssertTrue(pFileTab->GetIcon()->GetPosition().x < pFileTab->GetClose()->GetPosition().x);

		//Pressing a tab shows its page.
		pTestWindow->PointerMoved(pEditorTab->GetPosition().x + 2, 2);
		AssertTrue(pEditorTab->IsMouseOver());
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		pTestWindow->Layout();
		AssertTrue(pTabbed->GetSelected() == pEditorTab);
		AssertFalse(pInputTab->IsSelected());
		AssertTrue(pEditorTab->IsSelected());
		AssertTrue(pInput->GetParent().IsNull());
		AssertTrue(pEditor->GetParent().IsNotNull());
		AssertInt(iBarHeight + 1, pEditor->GetPosition().y);

		//Pressing the file tab, but not its cross, selects it.
		pTestWindow->PointerMoved(pFileTab->GetPosition().x + 2, 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(pTabbed->GetSelected() == pFileTab);

		//Pressing and releasing a tab twice quickly is a double click, which tells the listeners.  The cross isn't.
		cListener.Init();
		pTabbed->GetSelectionEvent()->Add(&cListener, &CTestTabbedContainerListener::TabSelected);
		pTabbed->GetRemovalEvent()->Add(&cListener, &CTestTabbedContainerListener::TabRemoved);
		pTabbed->GetDoubleClickEvent()->Add(&cListener, &CTestTabbedContainerListener::TabDoubleClicked);
		pTestWindow->Layout();
		pTestWindow->PointerMoved(pInputTab->GetPosition().x + 10, 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(0, cListener.miDoubleClicks);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miDoubleClicks);
		AssertTrue(cListener.mpcDoubleClicked == &pInputTab);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertInt(1, cListener.miDoubleClicks);

		//The first press selected the input tab; pressing a selected tab doesn't select it again.
		AssertString("SD", cListener.mszEvents);
		AssertTrue(cListener.mpcSelected == &pInputTab);
		pTabbed->Select((size)0);
		AssertString("SD", cListener.mszEvents);

		//Renaming a tab resizes it.
		iEditorWidth = pEditorTab->GetActualSize().x;
		pEditorTab->SetText("Editor 2");
		pTestWindow->Layout();
		AssertString("Editor 2", pEditorTab->GetText());
		AssertTrue(pEditorTab->GetActualSize().x > iEditorWidth);
		pEditorTab->SetText("Editor");
		pTestWindow->Layout();
		AssertInt(iEditorWidth, pEditorTab->GetActualSize().x);

		pTestWindow->PointerMoved(pFileTab->GetPosition().x + 2, 2);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertTrue(pTabbed->GetSelected() == pFileTab);

		//Its cross closes it and the tab before it, the last now, is selected.
		pTestWindow->Layout();
		pTestWindow->PointerMoved(pFileTab->GetClose()->GetPosition().x + 8, pFileTab->GetClose()->GetPosition().y + 8);
		pTestWindow->InputCommand(CIC_ActivateComponent, true);
		pTestWindow->InputCommand(CIC_ExecuteComponent, true);
		AssertSize(2, pTabbed->NumTabs());
		AssertTrue(pTabbed->GetSelected() == pEditorTab);
		AssertTrue(pFile->GetParent().IsNull());
		AssertTrue(pFileTab->GetParent().IsNull());
		AssertInt(1, cListener.miDoubleClicks);

		//The listeners heard the file tab selected, then removed, then the editor tab selected in its place.
		AssertString("SDSRS", cListener.mszEvents);
		AssertTrue(cListener.mpcRemoved == &pFileTab);
		AssertTrue(cListener.mpcRemovedPage == &pFile);
		AssertTrue(cListener.mpcSelected == &pEditorTab);

		//Removing a tab that isn't selected only tells of its removal.
		pFileTab = pTabbed->AddTab("Removed", pFile, NULL, true);
		AssertString("SDSRS", cListener.mszEvents);
		AssertTrue(pTabbed->RemoveTab(pFileTab));
		AssertString("SDSRSR", cListener.mszEvents);
		AssertTrue(cListener.mpcRemoved == &pFileTab);
		AssertTrue(pTabbed->GetSelected() == pEditorTab);
		AssertTrue(pTabbed->GetSelectionEvent()->Remove(&cListener));
		AssertTrue(pTabbed->GetRemovalEvent()->Remove(&cListener));
		AssertTrue(pTabbed->GetDoubleClickEvent()->Remove(&cListener));

		//A tab added after a closed one goes after the others.
		pFileTab = pTabbed->AddTab("Again", pFile, NULL, true);
		pTestWindow->Layout();
		AssertTrue(pFileTab->GetPosition().x > pEditorTab->GetPosition().x);

		//Laid out in no width (a tool window not shown yet) the selected tab past the edge stays where it is; in a
		//width it doesn't fit in it goes to the front.
		pTabbed->Select(pFileTab);
		sNoWidth.Init(0, 100);
		pTabbed->Layout(pTabbed->GetPosition(), sNoWidth);
		AssertTrue(pTabbed->GetTab(2) == pFileTab);
		sNoWidth.Init(pInputTab->GetActualSize().x + 4, 100);
		pTabbed->Layout(pTabbed->GetPosition(), sNoWidth);
		AssertTrue(pTabbed->GetTab(0) == pFileTab);
		AssertTrue(pTabbed->MoveTab(pFileTab, 2));
		pTestWindow->Layout();

		//And back by index.
		pTabbed->Select((size)0);
		AssertTrue(pTabbed->GetSelected() == pInputTab);

		pInputTab = NULL;
		pEditorTab = NULL;
		pFileTab = NULL;
		pInput = NULL;
		pEditor = NULL;
		pFile = NULL;
		pTabbed = NULL;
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
// Drawing only what changed, a tab the pointer moves over draws again in
// its hover look, and selecting a tab draws both tabs' underlines again.
//
//////////////////////////////////////////////////////////////////////////
void TestTabbedContainerLookRedrawn(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CTabbedContainer>		pTabbed;
		Ptr<CTabComponent>			pInputTab;
		Ptr<CTabComponent>			pEditorTab;
		CDamageArea*				pcDamage;
		CInt32Rect					cInputTab;
		CInt32Rect					cEditorTab;

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 240, 100, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Tabbed Window", &pNativeFactory, pTick, OMalloc<CClearCanvasDraw>(Set32BitColour(0.0f, 0.0f, 0.0f)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTestWindow->SetPartialRedraw(true);
		ORoot()->Add(pTestWindow);

		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());
		pTabbed = OMalloc<CTabbedContainer>(pTestWindow, pTheme);
		pTestWindow->SetContainer(pTabbed);
		pInputTab = pTabbed->AddTab("Input", CreateTabbedPage(pTestWindow));
		pEditorTab = pTabbed->AddTab("Editor", CreateTabbedPage(pTestWindow));
		pTestWindow->Paint();
		pTestWindow->Paint();
		pcDamage = pTestWindow->GetPaintedDamage();
		AssertTrue(pcDamage->IsEmpty());
		pInputTab->GetActualBounds(&cInputTab);
		pEditorTab->GetActualBounds(&cEditorTab);

		pEditorTab->MovedInto();
		pTestWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cEditorTab));
		AssertFalse(pcDamage->Intersects(&cInputTab));

		pTabbed->Select(pEditorTab);
		pTestWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cEditorTab));
		AssertTrue(pcDamage->Intersects(&cInputTab));

		pEditorTab = NULL;
		pInputTab = NULL;
		pTabbed = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTabbedContainer(void)
{
	BeginTests();
	ObjectsInit();

	TestTabbedContainerTabs();
	TestTabbedContainerLookRedrawn();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
