#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/MarkupTag.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/TabbedContainer.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/DockArea.h"
#include "WindowLib/DockSplit.h"
#include "WindowLib/DockGroup.h"
#include "WindowLib/DocumentWell.h"
#include "WindowLib/RoundedCorners.h"
#include "WindowLib/DockFloatingWindow.h"
#include "WindowLib/DockGuides.h"
#include "WindowLib/AutoHide.h"
#include "WindowLib/AutoHideFlyout.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/MenuItem.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TestWindow.h"
#include "TickTestRefWindow.h"
#include "ScriptFramesTick.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"


Ptr<CCanvas> CreateTabbedPage(Ptr<CWindow> pWindow);


//Keeps what the dock manager told it.  A document named in mszKeep isn't let close.
class CTestDockListener : public CDockManagerListener
{
public:
	char			mszKeep[64];
	char			mszModified[64];  //A document the listener says is modified.
	int				miClosing;
	int				miClosed;
	int				miActiveChanges;
	int				miLayoutChanges;
	int				miDocumentMenus;  //Document menus made, each given an item of the application's.
	char			mszAppValue[64];  //Written in the layout as the application's own tag, <App Value="..."/>.
	char			mszAppRead[64];  //The <App> tag's value from the last layout read.
	CDockPane*		mpcActive;
	CDockPane*		mpcDocument;
	CDockManager*	mpcManager;
	Ptr<CWindow>*	mppWindow;

	void Init(CDockManager* pcManager)
	{
		mszKeep[0] = '\0';
		mszModified[0] = '\0';
		miClosing = 0;
		miClosed = 0;
		miActiveChanges = 0;
		miLayoutChanges = 0;
		miDocumentMenus = 0;
		mszAppValue[0] = '\0';
		mszAppRead[0] = '\0';
		mpcActive = NULL;
		mpcDocument = NULL;
		mpcManager = pcManager;
	}
	bool IsPaneModified(CDockPane* pcPane) override
	{
		return strcmp(pcPane->GetID(), mszModified) == 0;
	}
	bool PaneClosing(CDockPane* pcPane) override
	{
		miClosing++;
		return strcmp(pcPane->GetID(), mszKeep) != 0;
	}
	void PaneClosed(CDockPane* pcPane) override
	{
		miClosed++;
	}
	void ActivePaneChanged(CDockPane* pcPane) override
	{
		miActiveChanges++;
		mpcActive = pcPane;
	}
	void DocumentSelected(CDockPane* pcPane) override
	{
		mpcDocument = pcPane;
	}
	Ptr<CDockPane> CreatePane(const char* szID) override
	{
		//Documents named in a layout are opened again.
		if (strncmp(szID, "Doc:", 4) == 0)
		{
			return mpcManager->AddPane(szID, szID + 4, NULL, CreateTabbedPage(mpcManager->GetWindow()), DPK_Document, NULL, false);
		}
		return NULL;
	}
	void LayoutChanged(void) override
	{
		miLayoutChanges++;
	}
	void DocumentMenuCreated(Ptr<CMenuContainer> pMenu) override
	{
		miDocumentMenus++;
		pMenu->AddItem("Rename File...")->SetTag(-1);
	}
	void LayoutWriting(CXMLWriter* pcWriter) override
	{
		if (mszAppValue[0] != '\0')
		{
			pcWriter->Begin("App");
			pcWriter->Attribute("Value", mszAppValue);
			pcWriter->End();
		}
	}
	void LayoutRead(CMarkupTag* pcRoot) override
	{
		CMarkupTag*	pcApp;
		char*		szValue;

		mszAppRead[0] = '\0';
		pcApp = pcRoot->GetTag("App", (STagIterator*)NULL);
		szValue = (pcApp != NULL) ? pcApp->GetStringAttribute("Value") : NULL;
		if (szValue != NULL)
		{
			strcpy(mszAppRead, szValue);
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Presses and releases button one at x, y in pWindow, moving the pointer
// through the points in between.
//
//////////////////////////////////////////////////////////////////////////
static void DockPress(Ptr<CWindow> pWindow, int x, int y)
{
	pWindow->PointerMoved(x, y);
	pWindow->InputCommand(CIC_ActivateComponent, true);
}


static void DockMove(Ptr<CWindow> pWindow, int x, int y)
{
	pWindow->PointerMoved(x, y);
}


static void DockRelease(Ptr<CWindow> pWindow)
{
	pWindow->InputCommand(CIC_ExecuteComponent, true);
	pWindow->Layout();
}



//////////////////////////////////////////////////////////////////////////
//
// The middle of a guide shown over the main area, -1, -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GuideCentre(Ptr<CDockArea> pArea, EDockTargetKind eKind, EDockSide eSide, CDockNode* pcNode, bool bOuter)
{
	Ptr<CDockGuides>	pGuides;
	SDockGuide*			psGuide;

	pGuides = pArea->GetGuides();
	if (pGuides.IsNull())
	{
		return SInt32Vec2(-1, -1);
	}
	psGuide = pGuides->FindGuide(eKind, eSide, pcNode, bOuter);
	if (psGuide == NULL)
	{
		return SInt32Vec2(-1, -1);
	}
	return SInt32Vec2(psGuide->cRect.GetLeft() + psGuide->cRect.GetWidth() / 2, psGuide->cRect.GetTop() + psGuide->cRect.GetHeight() / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A tabbed container's bar along the bottom, hidden with one tab; tabs
// taken without the removal event, inserted and moved.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingTabbedContainer(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CTabbedContainer>		pTabbed;
		Ptr<CCanvas>				pFirst;
		Ptr<CCanvas>				pSecond;
		Ptr<CCanvas>				pThird;
		Ptr<CTabComponent>			pFirstTab;
		Ptr<CTabComponent>			pSecondTab;
		Ptr<CTabComponent>			pThirdTab;
		Ptr<CComponent>				pTaken;
		int32						iBarHeight;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Dock Tabs", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, ReadLabelFont());

		pTabbed = OTMalloc<CTabbedContainer>(pTestWindow, pTheme);
		pTabbed->SetTabSide(TS_Bottom);
		pTabbed->SetHideSingleTab(true);
		pTestWindow->SetContainer(pTabbed);
		pFirst = CreateTabbedPage(pTestWindow);
		pSecond = CreateTabbedPage(pTestWindow);
		pThird = CreateTabbedPage(pTestWindow);

		//One tab: no bar, the page takes everything.
		pFirstTab = pTabbed->AddTab("First", pFirst);
		pTestWindow->Layout();
		AssertFalse(pTabbed->IsBarShown());
		AssertInt(0, pFirst->GetPosition().y);
		AssertInt(100, pFirst->GetActualSize().y);
		AssertTrue(pFirstTab->GetParent().IsNotNull());

		//Two: the bar is along the bottom, under the page.
		pSecondTab = pTabbed->AddTab("Second", pSecond);
		pTestWindow->Layout();
		AssertTrue(pTabbed->IsBarShown());
		iBarHeight = pFirstTab->GetActualSize().y;
		AssertTrue(iBarHeight > 0);
		AssertInt(0, pFirst->GetPosition().y);
		AssertInt(100 - iBarHeight - 1, pFirst->GetActualSize().y);
		AssertInt(100 - iBarHeight, pFirstTab->GetPosition().y);

		//Inserted at the front.
		pThirdTab = pTabbed->InsertTab(0, "Third", pThird);
		pTestWindow->Layout();
		AssertSize(0, pTabbed->IndexOf(pThirdTab));
		AssertTrue(pThirdTab->GetPosition().x < pFirstTab->GetPosition().x);
		AssertTrue(pTabbed->GetSelected() == pFirstTab);

		//Moved to the end.
		AssertTrue(pTabbed->MoveTab(pThirdTab, 2));
		pTestWindow->Layout();
		AssertSize(2, pTabbed->IndexOf(pThirdTab));
		AssertTrue(pThirdTab->GetPosition().x > pSecondTab->GetPosition().x);
		AssertTrue(pTabbed->GetPage(2) == pThird);

		//Taken off: its page comes back, the next tab is selected.
		pTaken = pTabbed->TakeTab(pFirstTab);
		AssertTrue(pTaken == pFirst);
		AssertSize(2, pTabbed->NumTabs());
		AssertTrue(pTabbed->GetSelected() == pSecondTab);
		AssertTrue(pFirst->GetParent().IsNull());

		//Back on top.
		pTabbed->SetTabSide(TS_Top);
		pTestWindow->Layout();
		AssertInt(0, pSecondTab->GetPosition().y);
		AssertInt(iBarHeight + 1, pSecond->GetPosition().y);

		pFirstTab = NULL;
		pSecondTab = NULL;
		pThirdTab = NULL;
		pTaken = NULL;
		pFirst = NULL;
		pSecond = NULL;
		pThird = NULL;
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


//Everything a docking test needs, made and let go by the tests.
struct SDockTest
{
	Ptr<CWindow>				pWindow;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CDockManager>			pManager;
	CTestDockListener			cListener;
	Ptr<CDockPane>				pExplorer;
	Ptr<CDockPane>				pProperties;
	Ptr<CDockPane>				pOutput;
	Ptr<CDockPane>				pErrors;
	Ptr<CDockPane>				pFirstDoc;
	Ptr<CDockPane>				pSecondDoc;

	static Ptr<CWinRefWindowFactory>	NewFactory(char* szImagePath = NULL);
	void Init(CWinRefWindowFactory* pcFactory, bool bIslandMargin = false);
	void Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
// The factory for SDockTest's window.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWinRefWindowFactory> SDockTest::NewFactory(char* szImagePath)
{
	return OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 800, 600, szImagePath);
}


//////////////////////////////////////////////////////////////////////////
//
// An 800 x 600 window: Explorer left of the well (200), Properties right
// (150), Output under the well (120) with Errors in its group, and two
// documents.  Without bIslandMargin the area has no margin round its
// tree, so the groups' places are worked out from the window's edges.
//
//////////////////////////////////////////////////////////////////////////
void SDockTest::Init(CWinRefWindowFactory* pcFactory, bool bIslandMargin)
{
	CPointer	pNull;
	SDockPlace	sPlace;

	pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
	pWindow = OTMallocHeldByRoot<CWindow>("Docking", pcFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pTheme = CJewelTheme::CreateDarkTheme(pWindow, ReadLabelFont());
	if (!bIslandMargin)
	{
		pTheme->SetMetric(TM_DockIslandMargin, 0);
	}
	pManager = OTMallocHeldByRoot<CDockManager>(pWindow, pTheme, Ptr<CFont>());
	cListener.Init(&pManager);
	pManager->SetListener(&cListener);
	pWindow->SetContainer(pManager->GetArea());

	sPlace.BesideWell(DS_Left, 200);
	pExplorer = pManager->AddPane("Explorer", "Solution Explorer", NULL, CreateTabbedPage(pWindow), DPK_Tool, &sPlace);
	sPlace.BesideWell(DS_Right, 150);
	pProperties = pManager->AddPane("Properties", "Properties", NULL, CreateTabbedPage(pWindow), DPK_Tool, &sPlace);
	sPlace.BesideWell(DS_Bottom, 120);
	pOutput = pManager->AddPane("Output", "Output", NULL, CreateTabbedPage(pWindow), DPK_Tool, &sPlace);
	sPlace.WithPane("Output");
	pErrors = pManager->AddPane("Errors", "Error List", NULL, CreateTabbedPage(pWindow), DPK_Tool, &sPlace);
	pFirstDoc = pManager->AddPane("Doc:First.cpp", "First.cpp", NULL, CreateTabbedPage(pWindow), DPK_Document);
	pSecondDoc = pManager->AddPane("Doc:Second.cpp", "Second.cpp", NULL, CreateTabbedPage(pWindow), DPK_Document);
	pWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDockTest::Kill(void)
{
	pManager->SetListener(NULL);
	pExplorer = NULL;
	pProperties = NULL;
	pOutput = NULL;
	pErrors = NULL;
	pFirstDoc = NULL;
	pSecondDoc = NULL;
	ORoot()->Remove(pManager);
	pManager = NULL;
	pTheme = NULL;
	ORoot()->Remove(pWindow);
	pWindow = NULL;
	pTick = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Panes in their default places; the sash between Explorer and the well
// dragged; the window made wider, giving the width to the well.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingDefaults(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		Ptr<CDockGroup>			pExplorerGroup;
		Ptr<CDockGroup>			pPropertiesGroup;
		Ptr<CDockGroup>			pOutputGroup;
		Ptr<CDockGroup>			pDocGroup;
		Ptr<CDockSplit>			pRoot;
		Ptr<CSash>				pSash;
		CInt32Rect				cBounds;
		CInt32Rect				cScreen;
		int32					iWellWidth;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		AssertInt(DPS_Docked, sTest.pFirstDoc->GetState());
		pExplorerGroup = sTest.pExplorer->GetGroup();
		pPropertiesGroup = sTest.pProperties->GetGroup();
		pOutputGroup = sTest.pOutput->GetGroup();
		pDocGroup = sTest.pFirstDoc->GetGroup();
		AssertTrue(pOutputGroup == sTest.pErrors->GetGroup());
		AssertTrue(pDocGroup == sTest.pSecondDoc->GetGroup());
		AssertSize(2, pOutputGroup->NumPanes());
		AssertFalse(pExplorerGroup->IsDocumentGroup());
		AssertTrue(pDocGroup->IsDocumentGroup());
		AssertTrue(pDocGroup->IsWithin(sTest.pManager->GetWell()));
		AssertTrue(sTest.pManager->GetActiveDocument() == sTest.pSecondDoc);

		//Explorer, the well (over Output) and Properties across the window.
		pRoot = Ptr<CDockSplit>(dynamic_cast<CDockSplit*>(&sTest.pManager->GetArea()->GetRoot()));
		AssertTrue(pRoot.IsNotNull());
		AssertTrue(pRoot->IsHorizontal());
		AssertSize(3, pRoot->NumNodes());
		AssertTrue(pRoot->GetNode(0) == pExplorerGroup);
		AssertTrue(pRoot->GetNode(2) == pPropertiesGroup);
		AssertTrue(pRoot->GetNode(1)->IsSplit());
		pExplorerGroup->GetActualBounds(&cBounds);
		AssertInt(0, cBounds.GetLeft());
		AssertInt(200, cBounds.GetWidth());
		AssertInt(600, cBounds.GetHeight());
		pPropertiesGroup->GetActualBounds(&cBounds);
		AssertInt(800 - 150, cBounds.GetLeft());
		AssertInt(150, cBounds.GetWidth());
		pOutputGroup->GetActualBounds(&cBounds);
		AssertInt(120, cBounds.GetHeight());
		AssertInt(600 - 120, cBounds.GetTop());
		AssertInt(200 + sTest.pTheme->GetMetric(TM_DockSashSize), cBounds.GetLeft());
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		AssertInt(800 - 200 - 150 - 2 * sTest.pTheme->GetMetric(TM_DockSashSize), cBounds.GetWidth());
		AssertInt(600 - 120 - sTest.pTheme->GetMetric(TM_DockSashSize), cBounds.GetHeight());

		//A tool group has its title bar; its tabs show with two panes, along the bottom.
		AssertTrue(pExplorerGroup->GetTitleBar().IsNotNull());
		AssertString("Solution Explorer", pExplorerGroup->GetTitleBar()->GetTitle());
		AssertFalse(pExplorerGroup->GetTabs()->IsBarShown());
		AssertTrue(pOutputGroup->GetTabs()->IsBarShown());
		AssertInt(TS_Bottom, pOutputGroup->GetTabs()->GetTabSide());
		AssertInt(TS_Top, pDocGroup->GetTabs()->GetTabSide());
		AssertTrue(pDocGroup->GetTitleBar().IsNull());

		//The sash right of Explorer dragged 30 pixels right.
		pSash = pRoot->GetSash(0);
		DockPress(sTest.pWindow, pSash->GetPosition().x + 1, 300);
		DockMove(sTest.pWindow, pSash->GetPosition().x + 11, 300);
		DockMove(sTest.pWindow, pSash->GetPosition().x + 31, 300);
		DockRelease(sTest.pWindow);
		pExplorerGroup->GetActualBounds(&cBounds);
		AssertInt(230, cBounds.GetWidth());
		pPropertiesGroup->GetActualBounds(&cBounds);
		AssertInt(150, cBounds.GetWidth());
		AssertInt(NC_SizeWestEast, pSash->GetCursor());

		//A wider window: the well takes it, the tools keep their widths.
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		iWellWidth = cBounds.GetWidth();
		cScreen.Init(0, 0, 1000, 600);
		sTest.pWindow->SetScreenRectangle(&cScreen);
		sTest.pWindow->Layout();
		pExplorerGroup->GetActualBounds(&cBounds);
		AssertInt(230, cBounds.GetWidth());
		pPropertiesGroup->GetActualBounds(&cBounds);
		AssertInt(150, cBounds.GetWidth());
		AssertInt(1000 - 150, cBounds.GetLeft());
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		AssertInt(iWellWidth + 200, cBounds.GetWidth());

		pExplorerGroup = NULL;
		pPropertiesGroup = NULL;
		pOutputGroup = NULL;
		pDocGroup = NULL;
		pRoot = NULL;
		pSash = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Hidden panes come back where they were; floated panes go into windows
// of their own and dock back; auto hidden panes slide out; documents
// close if the listener lets them.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingHideFloatAutoHide(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest					sTest;
		Ptr<CDockGroup>				pOutputGroup;
		Ptr<CDockFloatingWindow>	pFloating;
		Ptr<CAutoHideStrip>			pStrip;
		CInt32Rect					cBounds;
		CInt32Rect					cRect;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pOutputGroup = sTest.pOutput->GetGroup();

		//Explorer hidden: the well takes its place.  It was beside the well and Output.  Shown, it goes back on the left at
		//its width.
		sTest.pManager->Hide(sTest.pExplorer);
		sTest.pWindow->Layout();
		AssertInt(DPS_Hidden, sTest.pExplorer->GetState());
		AssertTrue(sTest.pExplorer->GetGroup().IsNull());
		AssertTrue(sTest.pExplorer->GetContent()->GetParent().IsNull());
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		AssertInt(0, cBounds.GetLeft());
		AssertString(DOCK_AROUND_WELL_NEIGHBOUR, sTest.pExplorer->GetRestore()->szNeighbour.Text());
		AssertInt(DS_Left, sTest.pExplorer->GetRestore()->eSide);
		sTest.pManager->Show(sTest.pExplorer);
		sTest.pWindow->Layout();
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		sTest.pExplorer->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(0, cBounds.GetLeft());
		AssertInt(200, cBounds.GetWidth());

		//Errors hidden from Output's group goes back into it, where it was.
		sTest.pManager->Hide(sTest.pErrors);
		AssertSize(1, pOutputGroup->NumPanes());
		AssertString("Output", sTest.pErrors->GetRestore()->szNeighbour.Text());
		AssertInt(DS_Centre, sTest.pErrors->GetRestore()->eSide);
		sTest.pManager->Show(sTest.pErrors);
		AssertTrue(sTest.pErrors->GetGroup() == pOutputGroup);
		AssertSize(1, pOutputGroup->IndexOfPane(sTest.pErrors));

		//Properties floats in a window of its own, with its content.
		cRect.Init(300, 200, 500, 400);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pWindow->Layout();
		AssertInt(DPS_Floating, sTest.pProperties->GetState());
		AssertSize(1, sTest.pManager->NumFloating());
		pFloating = sTest.pManager->GetFloating(0);
		AssertTrue(pFloating->IsShown());
		AssertSize(1, sTest.pWindow->NumOwned());
		AssertTrue(sTest.pProperties->GetContent()->GetWindow() == pFloating->GetWindow());
		AssertTrue(sTest.pProperties->GetGroup()->GetWindow() == pFloating->GetWindow());
		AssertTrue(sTest.pManager->FindFloating(sTest.pProperties) == pFloating);
		AssertTrue(pFloating->IsSingleToolGroup());
		pFloating->GetWindow()->GetScreenRectangle(&cBounds);
		AssertInt(300, cBounds.GetLeft());
		AssertInt(200, cBounds.GetWidth());
		pFloating->GetWindow()->Layout();
		sTest.pProperties->GetContent()->GetActualBounds(&cBounds);
		AssertTrue(cBounds.GetWidth() > 0);
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		AssertInt(800 - 200 - sTest.pTheme->GetMetric(TM_DockSashSize), cBounds.GetWidth());

		//Docked back on the right; the window goes.
		sTest.pManager->Dock(sTest.pProperties);
		sTest.pWindow->Layout();
		AssertInt(DPS_Docked, sTest.pProperties->GetState());
		AssertSize(0, sTest.pManager->NumFloating());
		AssertSize(0, sTest.pWindow->NumOwned());
		AssertTrue(sTest.pProperties->GetContent()->GetWindow() == sTest.pWindow);
		sTest.pProperties->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(800 - 150, cBounds.GetLeft());
		AssertFalse(pFloating->IsShown());
		pFloating = NULL;

		//Output's whole group auto hides on the bottom edge.
		sTest.pManager->AutoHideGroup(pOutputGroup);
		sTest.pWindow->Layout();
		AssertInt(DPS_AutoHidden, sTest.pOutput->GetState());
		AssertInt(DPS_AutoHidden, sTest.pErrors->GetState());
		AssertInt(DS_Bottom, sTest.pOutput->GetAutoHideSide());
		AssertInt(120, sTest.pOutput->GetAutoHideSize());
		pStrip = sTest.pManager->GetArea()->GetStrip(DS_Bottom);
		AssertSize(2, pStrip->NumTabs());
		pStrip->GetActualBounds(&cBounds);
		AssertInt(600 - sTest.pTheme->GetMetric(TM_AutoHideStripSize), cBounds.GetTop());
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		AssertInt(600 - sTest.pTheme->GetMetric(TM_AutoHideStripSize), cBounds.GetHeight());

		//Pressing its tab slides it out over the well; pressing again slides it back.
		pStrip->GetTab(0)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 3, cBounds.GetTop() + 3);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pManager->GetFlyout().IsNotNull());
		AssertTrue(sTest.pOutput->GetContent()->GetParent() == sTest.pManager->GetFlyout());
		sTest.pManager->GetFlyout()->GetActualBounds(&cBounds);
		AssertInt(120, cBounds.GetHeight());
		AssertInt(600 - sTest.pTheme->GetMetric(TM_AutoHideStripSize) - 120, cBounds.GetTop());
		AssertTrue(sTest.pManager->GetActivePane() == sTest.pOutput);
		pStrip->GetTab(0)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 3, cBounds.GetTop() + 3);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pManager->GetFlyout().IsNull());
		AssertTrue(sTest.pOutput->GetContent()->GetParent().IsNull());

		//The flyout's pin docks Output back where its group was; Errors follows it into the same group.
		sTest.pManager->ShowFlyout(sTest.pOutput);
		sTest.pWindow->Layout();
		sTest.pManager->GetFlyout()->GetTitleBar()->GetButton(DTB_Pin)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Docked, sTest.pOutput->GetState());
		AssertTrue(sTest.pManager->GetFlyout().IsNull());
		sTest.pManager->Dock(sTest.pErrors);
		AssertTrue(sTest.pErrors->GetGroup() == sTest.pOutput->GetGroup());
		AssertSize(0, pStrip->NumTabs());
		sTest.pWindow->Layout();
		sTest.pOutput->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(120, cBounds.GetHeight());
		AssertInt(600 - 120, cBounds.GetTop());

		//A document closes only if the listener lets it.
		strcpy(sTest.cListener.mszKeep, "Doc:First.cpp");
		AssertFalse(sTest.pManager->Close(sTest.pFirstDoc));
		AssertInt(DPS_Docked, sTest.pFirstDoc->GetState());
		AssertInt(1, sTest.cListener.miClosing);
		AssertTrue(sTest.pManager->Close(sTest.pSecondDoc));
		AssertInt(DPS_Removed, sTest.pSecondDoc->GetState());
		AssertTrue(sTest.pManager->GetPane("Doc:Second.cpp").IsNull());
		AssertInt(1, sTest.cListener.miClosed);

		//Closed already, it isn't closed again.
		AssertFalse(sTest.pManager->Close(sTest.pSecondDoc));
		AssertInt(1, sTest.cListener.miClosed);

		//Reset puts everything in its default place.
		sTest.pManager->ResetLayout();
		sTest.pWindow->Layout();
		sTest.pExplorer->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(0, cBounds.GetLeft());
		AssertInt(200, cBounds.GetWidth());
		AssertFalse(sTest.pExplorer->GetGroup()->IsDocumentGroup());

		pOutputGroup = NULL;
		pStrip = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pane hidden while floating or auto hidden comes back so when shown:
// floating at its window's rectangle, with the panes it shared that window
// with; auto hidden on its side, slid out.  Dock still docks it.  The
// layout file keeps what a hidden pane was.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingHiddenKeepsState(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest					sTest;
		Ptr<CDockFloatingWindow>	pFloating;
		Ptr<CAutoHideStrip>			pStrip;
		CInt32Rect					cRect;
		CInt32Rect					cBounds;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		//Properties floating, hidden and shown: floating again where it was.
		cRect.Init(300, 200, 500, 400);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pManager->Hide(sTest.pProperties);
		AssertInt(DPS_Hidden, sTest.pProperties->GetState());
		AssertInt(DPS_Floating, sTest.pProperties->GetRestore()->eState);
		AssertSize(0, sTest.pManager->NumFloating());
		sTest.pManager->Show(sTest.pProperties);
		AssertInt(DPS_Floating, sTest.pProperties->GetState());
		AssertSize(1, sTest.pManager->NumFloating());
		sTest.pManager->GetFloating(0)->GetRectangle(&cBounds);
		AssertInt(300, cBounds.GetLeft());
		AssertInt(200, cBounds.GetTop());
		AssertInt(200, cBounds.GetWidth());

		//Hidden again, Dock docks it.
		sTest.pManager->Hide(sTest.pProperties);
		sTest.pManager->Dock(sTest.pProperties);
		AssertInt(DPS_Docked, sTest.pProperties->GetState());
		AssertSize(0, sTest.pManager->NumFloating());

		//Output's group (Output and Errors) floating together, both hidden: shown, they share one window again.
		sTest.pManager->FloatGroup(sTest.pOutput->GetGroup());
		AssertSize(1, sTest.pManager->NumFloating());
		sTest.pManager->Hide(sTest.pErrors);
		sTest.pManager->Hide(sTest.pOutput);
		AssertString("Output", sTest.pErrors->GetRestore()->szFloatNeighbour.Text());
		AssertString("", sTest.pOutput->GetRestore()->szFloatNeighbour.Text());
		sTest.pManager->Show(sTest.pOutput);
		sTest.pManager->Show(sTest.pErrors);
		AssertInt(DPS_Floating, sTest.pOutput->GetState());
		AssertInt(DPS_Floating, sTest.pErrors->GetState());
		AssertSize(1, sTest.pManager->NumFloating());
		AssertTrue(sTest.pOutput->GetGroup() == sTest.pErrors->GetGroup());
		AssertTrue(sTest.pErrors->GetContent()->GetWindow() == sTest.pManager->GetFloating(0)->GetWindow());
		sTest.pManager->Dock(sTest.pOutput);
		sTest.pManager->Dock(sTest.pErrors);
		AssertSize(0, sTest.pManager->NumFloating());

		//Explorer auto hidden, hidden and shown: back on its strip, slid out.
		sTest.pManager->AutoHide(sTest.pExplorer);
		AssertInt(DS_Left, sTest.pExplorer->GetAutoHideSide());
		sTest.pManager->Hide(sTest.pExplorer);
		pStrip = sTest.pManager->GetArea()->GetStrip(DS_Left);
		AssertSize(0, pStrip->NumTabs());
		AssertInt(DPS_AutoHidden, sTest.pExplorer->GetRestore()->eState);
		sTest.pManager->Show(sTest.pExplorer);
		AssertInt(DPS_AutoHidden, sTest.pExplorer->GetState());
		AssertSize(1, pStrip->NumTabs());
		AssertTrue(sTest.pManager->GetFlyout().IsNotNull());
		AssertTrue(sTest.pExplorer->GetContent()->GetParent() == sTest.pManager->GetFlyout());
		sTest.pManager->CloseFlyout();

		//What hidden panes were is kept in the layout file, with the application's own tags.
		strcpy(sTest.cListener.mszAppValue, "Kept");
		sTest.pManager->Hide(sTest.pExplorer);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pManager->Hide(sTest.pProperties);
		AssertTrue(sTest.pManager->SaveLayout("Output" _FS_ "Docking" _FS_ "HiddenState.xml"));
		sTest.pManager->ResetLayout();
		AssertInt(DPS_Docked, sTest.pProperties->GetRestore()->eState);
		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "HiddenState.xml"));
		AssertInt(DPS_Hidden, sTest.pProperties->GetState());
		AssertInt(DPS_Floating, sTest.pProperties->GetRestore()->eState);
		AssertInt(DPS_AutoHidden, sTest.pExplorer->GetRestore()->eState);
		AssertString("Kept", sTest.cListener.mszAppRead);
		sTest.pManager->Show(sTest.pProperties);
		AssertInt(DPS_Floating, sTest.pProperties->GetState());
		sTest.pManager->GetFloating(0)->GetRectangle(&cBounds);
		AssertInt(300, cBounds.GetLeft());
		sTest.pManager->Show(sTest.pExplorer);
		AssertInt(DPS_AutoHidden, sTest.pExplorer->GetState());
		sTest.pManager->CloseFlyout();

		pFloating = NULL;
		pStrip = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pane is visible docked or floating as its group's selected tab, and
// auto hidden only while it is slid out: not hidden, behind another tab,
// or on its strip.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingPaneVisible(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest		sTest;
		Ptr<CDockGroup>	pOutputGroup;
		CInt32Rect		cRect;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pOutputGroup = sTest.pOutput->GetGroup();
		AssertTrue(sTest.pErrors->GetGroup() == pOutputGroup);

		//Docked alone, and docked in a group as its selected tab only.
		AssertTrue(sTest.pManager->IsPaneVisible(sTest.pExplorer));
		sTest.pManager->Show(sTest.pOutput);
		AssertTrue(sTest.pManager->IsPaneVisible(sTest.pOutput));
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pErrors));
		sTest.pManager->Show(sTest.pErrors);
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pOutput));
		AssertTrue(sTest.pManager->IsPaneVisible(sTest.pErrors));

		//Hidden, it isn't.
		sTest.pManager->Hide(sTest.pExplorer);
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pExplorer));
		sTest.pManager->Show(sTest.pExplorer);
		AssertTrue(sTest.pManager->IsPaneVisible(sTest.pExplorer));

		//Floating in its own window it is, until it closes.
		cRect.Init(300, 200, 500, 400);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		AssertInt(DPS_Floating, sTest.pProperties->GetState());
		AssertTrue(sTest.pManager->IsPaneVisible(sTest.pProperties));
		sTest.pManager->Hide(sTest.pProperties);
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pProperties));

		//Auto hidden on its strip it isn't; slid out it is, and the other tab on the strip isn't.
		sTest.pManager->AutoHideGroup(pOutputGroup);
		AssertInt(DPS_AutoHidden, sTest.pOutput->GetState());
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pOutput));
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pErrors));
		sTest.pManager->ShowFlyout(sTest.pOutput);
		AssertTrue(sTest.pManager->IsPaneVisible(sTest.pOutput));
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pErrors));
		sTest.pManager->CloseFlyout();
		AssertFalse(sTest.pManager->IsPaneVisible(sTest.pOutput));
		AssertFalse(sTest.pManager->IsPaneVisible(Ptr<CDockPane>()));

		pOutputGroup = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Every pane of a group of many is hidden, its last tab first.  One far
// along its tabs shown again has more neighbours hidden before it than
// are followed back, so it goes to its default place; the others shown
// after it join it there, in one group, and not in a second beside it.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingHiddenGroupShownApart(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest			sTest;
		SDockPlace			sPlace;
		CArray<CDockPane>	apPanes;
		Ptr<CDockPane>		pPane;
		Ptr<CDockGroup>		pGroup;
		CChars				szID;
		CInt32Rect			cBounds;
		CInt32Rect			cWell;
		size				i;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		apPanes.Init();
		apPanes.Add(sTest.pOutput);
		apPanes.Add(sTest.pErrors);
		sPlace.WithPane("Output");
		for (i = 0; i < 6; i++)
		{
			szID.Init("Tool");
			szID.Append((uint32)i);
			apPanes.Add(sTest.pManager->AddPane(szID.Text(), szID.Text(), NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace));
			szID.Kill();
		}
		pGroup = sTest.pOutput->GetGroup();
		AssertSize(8, pGroup->NumPanes());
		AssertTrue(DOCK_RESTORE_DEPTH < 6);
		sTest.pWindow->Layout();

		for (i = apPanes.NumElements(); i > 0; i--)
		{
			pPane = pGroup->GetPane(i - 1);
			sTest.pManager->Hide(pPane);
			AssertInt(DPS_Hidden, pPane->GetState());
		}
		pGroup = NULL;
		sTest.pWindow->Layout();

		//The seventh tab: under the well, where its group was.
		pPane = apPanes.Get(6);
		sTest.pManager->Show(pPane);
		sTest.pWindow->Layout();
		AssertInt(DPS_Docked, pPane->GetState());
		pGroup = pPane->GetGroup();
		AssertSize(1, pGroup->NumPanes());
		pGroup->GetActualBounds(&cBounds);
		sTest.pManager->GetWell()->GetActualBounds(&cWell);
		AssertTrue(cBounds.GetTop() >= cWell.GetTop() + cWell.GetHeight());

		//The fourth, whose neighbours lead back to the group's own place, the first, and the last: all with it.
		sTest.pManager->Show(apPanes.Get(3));
		AssertTrue(apPanes.Get(3)->GetGroup() == pGroup);
		sTest.pManager->Show(apPanes.Get(0));
		AssertTrue(apPanes.Get(0)->GetGroup() == pGroup);
		sTest.pManager->Show(apPanes.Get(7));
		AssertTrue(apPanes.Get(7)->GetGroup() == pGroup);
		AssertSize(4, pGroup->NumPanes());

		//Hidden again and shown from the first, they are in their tabs' order.
		for (i = pGroup->NumPanes(); i > 0; i--)
		{
			sTest.pManager->Hide(pGroup->GetPane(i - 1));
		}
		pGroup = NULL;
		for (i = 0; i < apPanes.NumElements(); i++)
		{
			sTest.pManager->Show(apPanes.Get(i));
		}
		pGroup = sTest.pOutput->GetGroup();
		AssertSize(8, pGroup->NumPanes());
		for (i = 0; i < apPanes.NumElements(); i++)
		{
			AssertTrue(apPanes.Get(i)->GetGroup() == pGroup);
		}

		pPane = NULL;
		pGroup = NULL;
		apPanes.Kill();
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Dragging tabs and title bars: torn off into floating windows, dropped
// on the guides, and put back by Escape.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingDrag(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest					sTest;
		Ptr<CDockGroup>				pOutputGroup;
		Ptr<CDockGroup>				pPropertiesGroup;
		Ptr<CDockGroup>				pDocGroup;
		Ptr<CTabComponent>			pTab;
		Ptr<CDockSplit>				pRoot;
		Ptr<CDockArea>				pArea;
		CInt32Rect					cBounds;
		SInt32Vec2					sGuide;
		SInt32Vec2					sStart;
		Ptr<CDockFloatingWindow>	pFloating;
		Ptr<CComponent>				pDocParent;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pArea = sTest.pManager->GetArea();
		pOutputGroup = sTest.pOutput->GetGroup();

		//Errors' tab pulled off Output's group: it floats under the pointer and the guides show.
		pTab = pOutputGroup->GetTab(sTest.pErrors);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 2, sStart.y - 2);
		AssertTrue(sTest.pManager->IsDragging() == false);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y - 10);
		AssertTrue(sTest.pManager->IsDragging());
		AssertInt(DPS_Floating, sTest.pErrors->GetState());
		AssertSize(1, sTest.pManager->NumFloating());
		AssertSize(1, pOutputGroup->NumPanes());
		AssertTrue(pArea->GetGuides().IsNotNull());

		//Over the left edge's marker the preview is the left of the area.
		sTest.pWindow->Layout();
		sGuide = GuideCentre(pArea, DTK_AreaEdge, DS_Left, NULL, false);
		AssertTrue(sGuide.x >= 0);
		DockMove(sTest.pWindow, sGuide.x, sGuide.y);
		AssertInt(DTK_AreaEdge, sTest.pManager->GetTarget()->eKind);
		AssertInt(DS_Left, sTest.pManager->GetTarget()->eSide);
		AssertInt(0, sTest.pManager->GetTarget()->cPreview.GetLeft());

		//Dropped: docked along the whole left edge.
		DockRelease(sTest.pWindow);
		AssertFalse(sTest.pManager->IsDragging());
		AssertInt(DPS_Docked, sTest.pErrors->GetState());
		AssertSize(0, sTest.pManager->NumFloating());
		AssertTrue(pArea->GetGuides().IsNull());
		pRoot = Ptr<CDockSplit>(dynamic_cast<CDockSplit*>(&pArea->GetRoot()));
		AssertTrue(pRoot->IsHorizontal());
		AssertTrue(pRoot->GetNode(0) == sTest.pErrors->GetGroup());
		AssertTrue(sTest.pErrors->GetContent()->GetWindow() == sTest.pWindow);
		sTest.pErrors->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(0, cBounds.GetLeft());
		AssertInt(600, cBounds.GetHeight());
		AssertTrue(sTest.pManager->GetActivePane() == sTest.pErrors);

		//Explorer's title bar pulled onto the middle of Properties' compass: tabbed into its group.
		pPropertiesGroup = sTest.pProperties->GetGroup();
		sTest.pExplorer->GetGroup()->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y + 10);
		AssertTrue(sTest.pManager->IsDragging());
		pPropertiesGroup->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + 50);
		sGuide = GuideCentre(pArea, DTK_Group, DS_Centre, &pPropertiesGroup, false);
		AssertTrue(sGuide.x >= 0);
		DockMove(sTest.pWindow, sGuide.x, sGuide.y);
		AssertInt(DTK_Group, sTest.pManager->GetTarget()->eKind);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pExplorer->GetGroup() == pPropertiesGroup);
		AssertSize(2, pPropertiesGroup->NumPanes());
		AssertSize(0, sTest.pManager->NumFloating());

		//A document dragged onto the inner right arrow of the well's compass: a new tab group to the right.  The well
		//is too narrow for both tabs: the selected one is brought to the front.
		sTest.pManager->Show(sTest.pFirstDoc);
		sTest.pWindow->Layout();
		pDocGroup = sTest.pFirstDoc->GetGroup();
		AssertSize(1, pDocGroup->GetTabs()->NumShownTabs());
		AssertSize(0, pDocGroup->IndexOfPane(sTest.pFirstDoc));
		pTab = pDocGroup->GetTab(sTest.pFirstDoc);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		AssertTrue(pTab->IsMouseOver());
		AssertInt(FD_Select, sTest.pWindow->GetFocus()->GetDrag());
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y + 10);
		AssertTrue(sTest.pManager->IsDragging());
		pDocGroup->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		AssertTrue(GuideCentre(pArea, DTK_AreaEdge, DS_Left, NULL, false).x < 0);
		AssertTrue(GuideCentre(pArea, DTK_WellOuter, DS_Left, NULL, true).x < 0);
		sGuide = GuideCentre(pArea, DTK_Group, DS_Right, &pDocGroup, false);
		AssertTrue(sGuide.x >= 0);
		DockMove(sTest.pWindow, sGuide.x, sGuide.y);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pFirstDoc->GetGroup() != pDocGroup);
		AssertTrue(sTest.pFirstDoc->GetGroup()->IsDocumentGroup());
		AssertTrue(sTest.pFirstDoc->GetGroup()->IsWithin(sTest.pManager->GetWell()));
		pDocParent = sTest.pFirstDoc->GetGroup()->GetParent();
		AssertTrue(dynamic_cast<CDockSplit*>(&pDocParent) != NULL);
		AssertTrue(((CDockSplit*)&pDocParent)->IsHorizontal());
		AssertTrue(sTest.pFirstDoc->GetGroup()->GetPosition().x > pDocGroup->GetPosition().x);

		//Escape puts a torn off tab back.
		pTab = pPropertiesGroup->GetTab(sTest.pExplorer);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x - 100, sStart.y - 100);
		AssertTrue(sTest.pManager->IsDragging());
		AssertInt(DPS_Floating, sTest.pExplorer->GetState());
		sTest.pWindow->InputCommand(CIC_ClearSelection, true);
		AssertFalse(sTest.pManager->IsDragging());
		AssertTrue(sTest.pExplorer->GetGroup() == pPropertiesGroup);
		AssertSize(0, sTest.pManager->NumFloating());
		sTest.pWindow->Layout();

		//Dropped away from the guides it stays floating where it was let go.
		pTab = pPropertiesGroup->GetTab(sTest.pExplorer);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x - 300, 60);
		AssertFalse(sTest.pManager->GetTarget()->IsValid());
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, sTest.pExplorer->GetState());
		AssertSize(1, sTest.pManager->NumFloating());
		pFloating = sTest.pManager->GetFloating(0);
		pFloating->GetRectangle(&cBounds);
		AssertInt(60 - sTest.pTheme->GetMetric(TM_DockFrameBorder) - sTest.pTheme->GetMetric(TM_DockTitleBarHeight) / 2, cBounds.GetTop());

		//Its title bar moves it.
		pFloating->GetWindow()->Layout();
		AssertTrue(pFloating->IsSingleToolGroup());
		pFloating->GetRectangle(&cBounds);
		sStart.Init(cBounds.GetWidth(), cBounds.GetTop());
		sTest.pExplorer->GetGroup()->GetTitleBar()->GetActualBounds(&cBounds);
		pFloating->GetWindow()->PointerMoved(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		pFloating->GetWindow()->InputCommand(CIC_ActivateComponent, true);
		pFloating->GetWindow()->PointerMoved(cBounds.GetLeft() + 60, cBounds.GetTop() + 45);
		AssertTrue(sTest.pManager->IsDragging());
		pFloating->GetWindow()->PointerMoved(cBounds.GetLeft() + 100, cBounds.GetTop() + 85);
		pFloating->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
		AssertFalse(sTest.pManager->IsDragging());
		AssertSize(1, sTest.pManager->NumFloating());
		pFloating->GetRectangle(&cBounds);
		AssertTrue(cBounds.GetTop() > sStart.y);
		AssertInt(sStart.x, cBounds.GetWidth());

		//Double clicking its title bar docks it back.
		sTest.pManager->ToggleFloatGroup(sTest.pExplorer->GetGroup());
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		AssertTrue(sTest.pExplorer->GetGroup() == pPropertiesGroup);
		AssertSize(0, sTest.pManager->NumFloating());

		pOutputGroup = NULL;
		pPropertiesGroup = NULL;
		pDocGroup = NULL;
		pTab = NULL;
		pRoot = NULL;
		pArea = NULL;
		pFloating = NULL;
		pDocParent = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Tools never go into the document well, as in IntelliJ: dragged over a
// document group the only guides there dock beside the whole well,
// docking one at a target in the well is refused and leaves it where it
// was, and a layout saved with a tool among the documents reads with the
// tool back in its default place.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingToolsNotInWell(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest					sTest;
		Ptr<CDockGroup>				pDocGroup;
		Ptr<CDockGroup>				pExplorerGroup;
		Ptr<CDockArea>				pArea;
		CInt32Rect					cBounds;
		SInt32Vec2					sStart;
		SDockTarget					sTarget;
		CTextFile					cFile;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pArea = sTest.pManager->GetArea();
		sTest.pManager->Show(sTest.pFirstDoc);
		sTest.pWindow->Layout();
		pDocGroup = sTest.pFirstDoc->GetGroup();
		pExplorerGroup = sTest.pExplorer->GetGroup();

		//Explorer's title bar pulled over the document group: no compass of the group's own, only the arrows beside
		//the whole well, and let go on the group's tabs it stays floating.
		pExplorerGroup->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y + 10);
		AssertTrue(sTest.pManager->IsDragging());
		pDocGroup->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		AssertTrue(GuideCentre(pArea, DTK_Group, DS_Centre, &pDocGroup, false).x < 0);
		AssertTrue(GuideCentre(pArea, DTK_Group, DS_Right, &pDocGroup, false).x < 0);
		AssertTrue(GuideCentre(pArea, DTK_WellOuter, DS_Left, &sTest.pManager->GetWell(), true).x >= 0);
		AssertTrue(GuideCentre(pArea, DTK_WellCentre, DS_Centre, &sTest.pManager->GetWell(), false).x < 0);
		pDocGroup->GetTab(sTest.pFirstDoc)->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, sTest.pExplorer->GetState());
		AssertSize(2, pDocGroup->NumPanes());
		sTest.pManager->Dock(sTest.pExplorer);
		sTest.pWindow->Layout();
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		AssertFalse(sTest.pManager->IsInWell(sTest.pExplorer->GetGroup()));

		//Docked at the document group's centre or the well's: refused, and Explorer is where it was.
		pExplorerGroup = sTest.pExplorer->GetGroup();
		sTarget.Init();
		sTarget.eKind = DTK_Group;
		sTarget.eSide = DS_Centre;
		sTarget.pcArea = &pArea;
		sTarget.pcNode = &pDocGroup;
		AssertFalse(sTest.pManager->DockPaneAt(sTest.pExplorer, &sTarget));
		sTarget.eSide = DS_Right;
		AssertFalse(sTest.pManager->DockPaneAt(sTest.pExplorer, &sTarget));
		sTarget.eKind = DTK_WellCentre;
		sTarget.pcNode = &sTest.pManager->GetWell();
		AssertFalse(sTest.pManager->DockPaneAt(sTest.pExplorer, &sTarget));
		AssertTrue(sTest.pExplorer->GetGroup() == pExplorerGroup);
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());

		//A layout saved with Explorer among the documents, remembering the well: Explorer goes back to its default
		//place, left of the well, and First.cpp stays in the well.
		cFile.Init();
		cFile.mcText.Append("<DockLayout Version=\"1\" NextGroup=\"10\">\n");
		cFile.mcText.Append("  <MainWindow X=\"0\" Y=\"0\" Width=\"800\" Height=\"600\">\n");
		cFile.mcText.Append("    <DocumentWell>\n");
		cFile.mcText.Append("      <Group ID=\"3\" Kind=\"Document\" Selected=\"Doc:First.cpp\"><Pane ID=\"Explorer\"/><Pane ID=\"Doc:First.cpp\"/></Group>\n");
		cFile.mcText.Append("    </DocumentWell>\n");
		cFile.mcText.Append("  </MainWindow>\n");
		cFile.mcText.Append("  <Panes>\n");
		cFile.mcText.Append("    <Pane ID=\"Explorer\" State=\"Docked\" RestoreGroup=\"3\" RestoreIndex=\"0\" RestoreNeighbour=\"Doc:First.cpp\" RestoreSide=\"Centre\" RestoreInWell=\"true\"/>\n");
		cFile.mcText.Append("  </Panes>\n");
		cFile.mcText.Append("</DockLayout>\n");
		AssertTrue(cFile.Write("Output" _FS_ "Docking" _FS_ "ToolInWell.xml"));
		cFile.Kill();
		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "ToolInWell.xml"));
		sTest.pWindow->Layout();
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		AssertFalse(sTest.pManager->IsInWell(sTest.pExplorer->GetGroup()));
		AssertFalse(sTest.pExplorer->GetGroup()->IsDocumentGroup());
		AssertTrue(sTest.pManager->IsInWell(sTest.pFirstDoc->GetGroup()));
		AssertSize(MAX_SIZE, sTest.pFirstDoc->GetGroup()->IndexOfPane(sTest.pExplorer));
		sTest.pExplorer->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(0, cBounds.GetLeft());

		pDocGroup = NULL;
		pExplorerGroup = NULL;
		pArea = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A floating window doesn't cover the guides: over them it's only its
// title, beside the pointer, and it has its size back away from them, let
// go there or moved out of the window.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingDragSmall(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest					sTest;
		Ptr<CDockGroup>				pOutputGroup;
		Ptr<CTabComponent>			pTab;
		CInt32Rect					cBounds;
		CInt32Rect					cRect;
		SInt32Vec2					sStart;
		Ptr<CDockFloatingWindow>	pFloating;
		int32						iFullWidth;
		int32						iFullHeight;
		int32						iSmallHeight;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pOutputGroup = sTest.pOutput->GetGroup();
		iSmallHeight = sTest.pTheme->GetMetric(TM_DockFrameBorder) * 2 + sTest.pTheme->GetMetric(TM_DockTitleBarHeight);

		pTab = pOutputGroup->GetTab(sTest.pErrors);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y - 10);
		AssertTrue(sTest.pManager->IsDragging());
		AssertSize(1, sTest.pManager->NumFloating());
		pFloating = sTest.pManager->GetFloating(0);

		//Over the guides: small, clear of the pointer.
		AssertTrue(sTest.pManager->GetArea()->GetGuides().IsNotNull());
		DockMove(sTest.pWindow, 300, 200);
		pFloating->GetRectangle(&cRect);
		AssertInt(DOCK_DRAG_SMALL_WIDTH, cRect.GetWidth());
		AssertInt(iSmallHeight, cRect.GetHeight());
		AssertInt(300 + DOCK_DRAG_SMALL_OFFSET, cRect.GetLeft());
		AssertInt(200 + DOCK_DRAG_SMALL_OFFSET, cRect.GetTop());

		//Out of the window there are no guides, and it's its own size held where it was grabbed.
		DockMove(sTest.pWindow, 1000, 900);
		AssertTrue(sTest.pManager->GetArea()->GetGuides().IsNull());
		pFloating->GetRectangle(&cRect);
		iFullWidth = cRect.GetWidth();
		iFullHeight = cRect.GetHeight();
		AssertTrue(iFullWidth > DOCK_DRAG_SMALL_WIDTH);
		AssertTrue(iFullHeight > iSmallHeight);
		AssertInt(1000 - DOCK_GRAB_LEFT, cRect.GetLeft());

		//Back over them it's small again, and let go away from a guide it's its own size where the pointer has it.
		DockMove(sTest.pWindow, 300, 200);
		pFloating->GetRectangle(&cRect);
		AssertInt(DOCK_DRAG_SMALL_WIDTH, cRect.GetWidth());
		AssertFalse(sTest.pManager->GetTarget()->IsValid());
		DockRelease(sTest.pWindow);
		AssertFalse(sTest.pManager->IsDragging());
		AssertInt(DPS_Floating, sTest.pErrors->GetState());
		pFloating->GetRectangle(&cRect);
		AssertInt(iFullWidth, cRect.GetWidth());
		AssertInt(iFullHeight, cRect.GetHeight());
		AssertInt(300 - DOCK_GRAB_LEFT, cRect.GetLeft());

		//Its title bar drags it the same way, and Escape puts it back as it was.
		pFloating->GetWindow()->Layout();
		sTest.pErrors->GetGroup()->GetTitleBar()->GetActualBounds(&cBounds);
		pFloating->GetWindow()->PointerMoved(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		pFloating->GetWindow()->InputCommand(CIC_ActivateComponent, true);
		pFloating->GetWindow()->PointerMoved(cBounds.GetLeft() + 60, cBounds.GetTop() + 45);
		AssertTrue(sTest.pManager->IsDragging());
		pFloating->GetWindow()->InputCommand(CIC_ClearSelection, true);
		AssertFalse(sTest.pManager->IsDragging());
		pFloating->GetRectangle(&cRect);
		AssertInt(iFullWidth, cRect.GetWidth());
		AssertInt(iFullHeight, cRect.GetHeight());
		AssertInt(300 - DOCK_GRAB_LEFT, cRect.GetLeft());

		pOutputGroup = NULL;
		pTab = NULL;
		pFloating = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pane let go on a group's title bar or tabs is tabbed into it, without
// finding the compass's centre.  A group's body isn't that, and documents
// still only go with documents outside of the well.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingDragOnHeader(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest					sTest;
		Ptr<CDockGroup>				pOutputGroup;
		Ptr<CDockGroup>				pPropertiesGroup;
		Ptr<CDockGroup>				pDocGroup;
		Ptr<CTabComponent>			pTab;
		CInt32Rect					cBounds;
		SInt32Vec2					sStart;
		Ptr<CDockArea>				pArea;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pArea = sTest.pManager->GetArea();
		pOutputGroup = sTest.pOutput->GetGroup();
		pPropertiesGroup = sTest.pProperties->GetGroup();

		//Explorer's title pulled over Output's group's body, away from its compass: nothing.
		sTest.pExplorer->GetGroup()->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y + 10);
		AssertTrue(sTest.pManager->IsDragging());
		pOutputGroup->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + cBounds.GetHeight() / 2);
		AssertFalse(sTest.pManager->GetTarget()->IsValid());

		//On its tab bar: its centre.
		pOutputGroup->GetTab(sTest.pOutput)->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		AssertTrue(sTest.pManager->GetTarget()->IsValid());
		AssertInt(DTK_Group, sTest.pManager->GetTarget()->eKind);
		AssertInt(DS_Centre, sTest.pManager->GetTarget()->eSide);
		AssertTrue(sTest.pManager->GetTarget()->pcNode == &pOutputGroup);
		pOutputGroup->GetActualBounds(&cBounds);
		AssertInt(cBounds.GetHeight(), sTest.pManager->GetTarget()->cPreview.GetHeight());
		DockRelease(sTest.pWindow);
		AssertFalse(sTest.pManager->IsDragging());
		AssertTrue(sTest.pExplorer->GetGroup() == pOutputGroup);
		AssertSize(3, pOutputGroup->NumPanes());
		AssertSize(0, sTest.pManager->NumFloating());
		sTest.pWindow->Layout();

		//On the title bar of a group of one, which has no tabs.
		pTab = pOutputGroup->GetTab(sTest.pExplorer);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x, sStart.y - 20);
		AssertTrue(sTest.pManager->IsDragging());
		pPropertiesGroup->GetTitleBar()->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		AssertInt(DS_Centre, sTest.pManager->GetTarget()->eSide);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pExplorer->GetGroup() == pPropertiesGroup);
		AssertSize(2, pPropertiesGroup->NumPanes());
		sTest.pWindow->Layout();

		//A document on a tool group's title bar has nowhere to go.
		sTest.pManager->Show(sTest.pFirstDoc);
		sTest.pManager->Show(sTest.pSecondDoc);
		sTest.pWindow->Layout();
		pDocGroup = sTest.pSecondDoc->GetGroup();
		pTab = pDocGroup->GetTab(sTest.pSecondDoc);
		pTab->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y + 60);
		AssertTrue(sTest.pManager->IsDragging());
		pOutputGroup->GetTitleBar()->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		AssertFalse(sTest.pManager->GetTarget()->IsValid());

		//And on the document group's tabs it goes back in.
		pDocGroup->GetTabs()->GetTab(0)->GetActualBounds(&cBounds);
		DockMove(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		AssertInt(DS_Centre, sTest.pManager->GetTarget()->eSide);
		AssertTrue(sTest.pManager->GetTarget()->pcNode == &pDocGroup);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pSecondDoc->GetGroup() == pDocGroup);
		AssertSize(0, sTest.pManager->NumFloating());

		pOutputGroup = NULL;
		pPropertiesGroup = NULL;
		pDocGroup = NULL;
		pTab = NULL;
		pArea = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tool group too narrow for its tabs: they keep their widths, side by
// side from its left, and the ones past its right edge are cut off.  A
// press past the edge, on the sash beside it, doesn't reach them.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingNarrowToolTabs(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		SDockPlace				sPlace;
		Ptr<CDockGroup>			pGroup;
		Ptr<CTabbedContainer>	pTabs;
		Ptr<CTabComponent>		pTab;
		Ptr<CTabComponent>		pPrevious;
		Ptr<CTabComponent>		pSelected;
		Ptr<CTabComponent>		pCutOff;
		Ptr<CComponent>			pOver;
		CInt32Rect				cScreen;
		CInt32Rect				cGroup;
		CInt32Rect				cTab;
		CInt32Rect				cPrevious;
		int32					iGroupRight;
		int32					y;
		size					i;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		sPlace.WithPane("Output");
		sTest.pManager->AddPane("Find", "Find Results", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		sTest.pManager->AddPane("Watch", "Watch Window", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pGroup = sTest.pOutput->GetGroup();
		pTabs = pGroup->GetTabs();
		AssertSize(4, pTabs->NumTabs());
		pTabs->Select((size)0);

		//The window narrowed: the well, with Output's group under it, is left 160 pixels.
		cScreen.Init(0, 0, 520, 600);
		sTest.pWindow->SetScreenRectangle(&cScreen);
		sTest.pWindow->Layout();
		pGroup->GetActualBounds(&cGroup);
		AssertInt(520 - 200 - 150 - 2 * sTest.pTheme->GetMetric(TM_DockSashSize), cGroup.GetWidth());
		iGroupRight = cGroup.GetLeft() + cGroup.GetWidth();
		AssertTrue(pTabs->IsBarShown());

		//The tabs keep their widths and don't overlap, the first at the group's left.
		pPrevious = NULL;
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			pTab = pTabs->GetTab(i);
			pTab->GetActualBounds(&cTab);
			AssertInt(pTab->GetDesiredSize().x, cTab.GetWidth());
			if (pPrevious.IsNull())
			{
				AssertInt(cGroup.GetLeft(), cTab.GetLeft());
			}
			else
			{
				pPrevious->GetActualBounds(&cPrevious);
				AssertInt(cPrevious.GetLeft() + cPrevious.GetWidth(), cTab.GetLeft());
			}
			if ((pCutOff.IsNull()) && (cTab.GetLeft() + cTab.GetWidth() > iGroupRight))
			{
				pCutOff = pTab;
			}
			pPrevious = pTab;
		}

		//Some tab runs past the group's right edge.
		AssertTrue(pCutOff.IsNotNull());
		AssertTrue(pCutOff != pTabs->GetSelected());
		pCutOff->GetActualBounds(&cTab);
		y = cTab.GetTop() + cTab.GetHeight() / 2;

		//A press just past the edge is on the sash, not the cut off tab, which stays unselected.
		pSelected = pTabs->GetSelected();
		DockPress(sTest.pWindow, iGroupRight + 1, y);
		pOver = sTest.pWindow->GetFocus()->GetMouseOverComponent();
		AssertTrue(pOver != pCutOff);
		AssertTrue(dynamic_cast<CSash*>(&pOver) != NULL);
		DockRelease(sTest.pWindow);
		AssertTrue(pTabs->GetSelected() == pSelected);
		AssertFalse(pCutOff->IsSelected());

		//A press on the part of it that shows still selects it.
		if (cTab.GetLeft() < iGroupRight - 2)
		{
			DockPress(sTest.pWindow, iGroupRight - 2, y);
			AssertTrue(sTest.pWindow->GetFocus()->GetMouseOverComponent() == pCutOff);
			DockRelease(sTest.pWindow);
			AssertTrue(pTabs->GetSelected() == pCutOff);
		}

		pGroup = NULL;
		pTabs = NULL;
		pTab = NULL;
		pPrevious = NULL;
		pSelected = NULL;
		pCutOff = NULL;
		pOver = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// True if no split in the tree under pNode has a split of its own
// direction as a node.
//
//////////////////////////////////////////////////////////////////////////
static bool IsFlat(Ptr<CDockNode> pNode)
{
	CDockSplit*		pcSplit;
	CDocumentWell*	pcWell;
	Ptr<CDockNode>	pChild;
	CDockSplit*		pcChildSplit;
	size			i;

	pcWell = dynamic_cast<CDocumentWell*>(&pNode);
	if (pcWell)
	{
		return pcWell->GetRoot().IsNull() || IsFlat(pcWell->GetRoot());
	}
	pcSplit = dynamic_cast<CDockSplit*>(&pNode);
	if (pcSplit == NULL)
	{
		return true;
	}
	for (i = 0; i < pcSplit->NumNodes(); i++)
	{
		pChild = pcSplit->GetNode(i);
		pcChildSplit = dynamic_cast<CDockSplit*>(&pChild);
		if (pcChildSplit && (pcChildSplit->IsHorizontal() == pcSplit->IsHorizontal()))
		{
			return false;
		}
		if (!IsFlat(pChild))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The root split, NULL if the root isn't one.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CDockSplit> GetRootSplit(Ptr<CDockManager> pManager)
{
	return Ptr<CDockSplit>(dynamic_cast<CDockSplit*>(&pManager->GetArea()->GetRoot()));
}


//////////////////////////////////////////////////////////////////////////
//
// A split never holds a split of its own direction: docking along the
// area's edge, beside a group, a split left with one node, and a layout
// read with nested splits all leave one split for each direction.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingSplitsMerged(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	CTextFile					cFile;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest				sTest;
		SDockTarget				sTarget;
		Ptr<CDockPane>			pLeft;
		Ptr<CDockPane>			pTop;
		Ptr<CDockPane>			pTop2;
		Ptr<CDockPane>			pBelow;
		Ptr<CDockPane>			pRight;
		Ptr<CDockSplit>			pRoot;
		Ptr<CDockGroup>			pExplorerGroup;
		SDockPlace				sPlace;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		sPlace.Hidden();
		pLeft = sTest.pManager->AddPane("Left", "Left", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pTop = sTest.pManager->AddPane("Top", "Top", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pTop2 = sTest.pManager->AddPane("Top2", "Top 2", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pBelow = sTest.pManager->AddPane("Below", "Below", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pRight = sTest.pManager->AddPane("Right", "Right", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		AssertTrue(IsFlat(sTest.pManager->GetArea()->GetRoot()));

		//Along the area's left edge: the horizontal root takes it first, it isn't split again.
		sTarget.Init();
		sTarget.eKind = DTK_AreaEdge;
		sTarget.eSide = DS_Left;
		sTarget.pcArea = &sTest.pManager->GetArea();
		sTarget.cPreview.Init(0, 0, 100, 600);
		AssertTrue(sTest.pManager->DockPaneAt(pLeft, &sTarget));
		sTest.pWindow->Layout();
		pRoot = GetRootSplit(sTest.pManager);
		AssertTrue(pRoot->IsHorizontal());
		AssertSize(4, pRoot->NumNodes());
		AssertTrue(pRoot->GetNode(0) == pLeft->GetGroup());
		AssertTrue(IsFlat(pRoot));
		AssertInt(100, pRoot->GetNodeSize(0));

		//Along the top: a vertical root over the horizontal one, and the next along the top joins it.
		sTarget.eSide = DS_Top;
		sTarget.cPreview.Init(0, 0, 800, 80);
		AssertTrue(sTest.pManager->DockPaneAt(pTop, &sTarget));
		AssertTrue(sTest.pManager->DockPaneAt(pTop2, &sTarget));
		sTest.pWindow->Layout();
		pRoot = GetRootSplit(sTest.pManager);
		AssertFalse(pRoot->IsHorizontal());
		AssertSize(3, pRoot->NumNodes());
		AssertTrue(pRoot->GetNode(0) == pTop2->GetGroup());
		AssertTrue(pRoot->GetNode(1) == pTop->GetGroup());
		AssertTrue(IsFlat(pRoot));

		//Below Explorer, then right of it: a horizontal split in the vertical one beside Explorer.
		pExplorerGroup = sTest.pExplorer->GetGroup();
		sTarget.Init();
		sTarget.eKind = DTK_Group;
		sTarget.eSide = DS_Bottom;
		sTarget.pcArea = &sTest.pManager->GetArea();
		sTarget.pcNode = &pExplorerGroup;
		sTarget.cPreview.Init(0, 300, 200, 600);
		AssertTrue(sTest.pManager->DockPaneAt(pBelow, &sTarget));
		sTarget.eSide = DS_Right;
		sTarget.cPreview.Init(100, 0, 200, 300);
		AssertTrue(sTest.pManager->DockPaneAt(pRight, &sTarget));
		sTest.pWindow->Layout();
		AssertTrue(IsFlat(sTest.pManager->GetArea()->GetRoot()));
		AssertTrue(pRight->GetGroup()->GetParentSplit() == pExplorerGroup->GetParentSplit());
		AssertTrue(pRight->GetGroup()->GetParentSplit()->IsHorizontal());

		//With Below hidden its vertical split has one node, the horizontal split, which joins the horizontal one above.
		sTest.pManager->Hide(pBelow);
		sTest.pWindow->Layout();
		AssertTrue(IsFlat(sTest.pManager->GetArea()->GetRoot()));
		pRoot = pExplorerGroup->GetParentSplit();
		AssertTrue(pRoot->IsHorizontal());
		AssertTrue(pRoot == pLeft->GetGroup()->GetParentSplit());
		AssertSize(5, pRoot->NumNodes());
		AssertTrue(pRoot->GetNode(1) == pExplorerGroup);
		AssertTrue(pRoot->GetNode(2) == pRight->GetGroup());

		//A layout with a horizontal split in a horizontal split is read as one split.  Output, which it doesn't name, goes
		//under the well as it does by default.
		cFile.Init();
		cFile.mcText.Append("<DockLayout Version=\"1\" NextGroup=\"10\">\n");
		cFile.mcText.Append("  <MainWindow X=\"0\" Y=\"0\" Width=\"800\" Height=\"600\">\n");
		cFile.mcText.Append("    <Split Direction=\"Horizontal\">\n");
		cFile.mcText.Append("      <Group ID=\"1\" Kind=\"Tool\" Size=\"200\"><Pane ID=\"Explorer\"/></Group>\n");
		cFile.mcText.Append("      <Split Direction=\"Horizontal\">\n");
		cFile.mcText.Append("        <DocumentWell/>\n");
		cFile.mcText.Append("        <Group ID=\"2\" Kind=\"Tool\" Size=\"150\"><Pane ID=\"Properties\"/></Group>\n");
		cFile.mcText.Append("      </Split>\n");
		cFile.mcText.Append("    </Split>\n");
		cFile.mcText.Append("  </MainWindow>\n");
		cFile.mcText.Append("</DockLayout>\n");
		AssertTrue(cFile.Write("Output" _FS_ "Docking" _FS_ "Nested.xml"));
		cFile.Kill();
		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "Nested.xml"));
		sTest.pWindow->Layout();
		pRoot = GetRootSplit(sTest.pManager);
		AssertTrue(pRoot->IsHorizontal());
		AssertSize(3, pRoot->NumNodes());
		AssertTrue(pRoot->GetNode(0) == sTest.pExplorer->GetGroup());
		AssertTrue(pRoot->GetNode(1)->ContainsDocumentWell());
		AssertTrue(IsFlat(pRoot));
		AssertTrue(pRoot->GetNode(2) == sTest.pProperties->GetGroup());
		AssertInt(200, pRoot->GetNodeSize(0));
		AssertInt(150, pRoot->GetNodeSize(2));

		pLeft = NULL;
		pTop = NULL;
		pTop2 = NULL;
		pBelow = NULL;
		pRight = NULL;
		pRoot = NULL;
		pExplorerGroup = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pane's new title shows on its tab and title bar, on its auto hide tab
// and flyout, and on its floating window's title bar and title.  The dock
// colours are the theme's.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingTitlesAndColours(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest					sTest;
		Ptr<CAutoHideStrip>			pStrip;
		Ptr<CDockFloatingWindow>	pFloating;
		CInt32Rect					cRect;
		ARGB32						sColour;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		sTest.pManager->Activate(sTest.pExplorer);
		sTest.pExplorer->SetTitle("Explorer 2");
		AssertString("Explorer 2", sTest.pExplorer->GetGroup()->GetTitleBar()->GetTitle());
		AssertString("Explorer 2", sTest.pExplorer->GetGroup()->GetTab(sTest.pExplorer)->GetText());

		sTest.pManager->AutoHide(sTest.pExplorer);
		pStrip = sTest.pManager->GetArea()->GetStrip(DS_Left);
		sTest.pExplorer->SetTitle("Explorer 3");
		AssertString("Explorer 3", pStrip->FindTab(sTest.pExplorer)->GetText());
		sTest.pManager->ShowFlyout(sTest.pExplorer);
		sTest.pExplorer->SetTitle("Explorer 4");
		AssertString("Explorer 4", sTest.pManager->GetFlyout()->GetTitleBar()->GetTitle());
		AssertString("Explorer 4", pStrip->FindTab(sTest.pExplorer)->GetText());
		sTest.pManager->Dock(sTest.pExplorer);

		//A floating window's title is its selected pane's, on its own title bar when it has one too.
		cRect.Init(100, 100, 400, 400);
		sTest.pManager->Float(sTest.pFirstDoc, &cRect);
		pFloating = sTest.pManager->FindFloating(sTest.pFirstDoc);
		AssertString("First.cpp", pFloating->GetWindow()->GetWindowTitle());
		sTest.pFirstDoc->SetTitle("First.cpp*");
		AssertString("First.cpp*", pFloating->GetWindow()->GetWindowTitle());
		AssertString("First.cpp*", pFloating->GetTitleBar()->GetTitle());
		AssertString("First.cpp*", sTest.pFirstDoc->GetGroup()->GetTab(sTest.pFirstDoc)->GetText());

		//The colours are the theme's, and setting them sets the theme's.
		AssertInt(sTest.pTheme->GetColour(TC_DockActiveTitleBar), sTest.pManager->GetColour(TC_DockActiveTitleBar));
		sColour = Set32BitColour((uint8)1, (uint8)2, (uint8)3);
		sTest.pTheme->SetColour(TC_DockSash, sColour);
		AssertInt(sColour, sTest.pManager->GetColour(TC_DockSash));
		sTest.pManager->SetColour(TC_DockGuide, sColour);
		AssertInt(sColour, sTest.pTheme->GetColour(TC_DockGuide));

		pStrip = NULL;
		pFloating = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tab's window position menu does what its items are tagged with,
// whatever their text says.  A group's tools share one menu and its
// documents another, and the menu acts on the pane it was opened for:
// from the group, or as a tab's context menu.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingMenus(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		Ptr<CDockGroup>			pGroup;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CMenuContainer>		pOtherMenu;
		Ptr<CMenuItem>			pItem;
		CInt32Rect				cBounds;
		size					i;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pGroup = sTest.pOutput->GetGroup();
		pMenu = pGroup->GetMenu(sTest.pErrors);
		pOtherMenu = pGroup->GetMenu(sTest.pOutput);
		AssertTrue(pMenu.IsNotNull());
		AssertTrue(pMenu == pOtherMenu);
		AssertTrue(pGroup->GetTab(sTest.pErrors)->GetContextMenu() == pMenu);
		AssertTrue(pGroup->GetTab(sTest.pOutput)->GetContextMenu() == pMenu);
		AssertTrue(sTest.pFirstDoc->GetGroup()->GetMenu(sTest.pFirstDoc) != pMenu);

		//The Hide item, renamed, still hides Errors and only Errors.
		pItem = NULL;
		for (i = 0; i < pMenu->NumItems(); i++)
		{
			if (pMenu->GetItem(i)->GetTag() == DMI_Hide)
			{
				pItem = pMenu->GetItem(i);
			}
		}
		AssertTrue(pItem.IsNotNull());
		pItem->SetText("Verstecken");
		pGroup->OpenMenu(sTest.pErrors, SInt32Vec2(300, 200));
		sTest.pWindow->Layout();
		pItem->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 10, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Hidden, sTest.pErrors->GetState());
		AssertInt(DPS_Docked, sTest.pOutput->GetState());

		//A document's menu, opened as the second tab's context menu, floats the second document.
		pGroup = sTest.pFirstDoc->GetGroup();
		pMenu = pGroup->GetMenu(sTest.pFirstDoc);
		AssertTrue(pGroup->GetMenu(sTest.pSecondDoc) == pMenu);
		AssertInt(DMI_Float, pMenu->GetItem(0)->GetTag());
		AssertTrue(pGroup->GetTab(sTest.pSecondDoc)->OpenContextMenu(SInt32Vec2(300, 200)));
		sTest.pWindow->Layout();
		pMenu->GetItem(0)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 10, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, sTest.pSecondDoc->GetState());
		AssertInt(DPS_Docked, sTest.pFirstDoc->GetState());

		pGroup = NULL;
		pMenu = NULL;
		pOtherMenu = NULL;
		pItem = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The application adds its own items to the documents' menu
// (DocumentMenuCreated), not to the tools'; the manager says which pane
// a menu was opened for (GetMenuPane), and forgets it when it goes.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingDocumentMenuItems(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		Ptr<CDockGroup>			pGroup;
		Ptr<CMenuContainer>		pMenu;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		AssertTrue(sTest.pManager->GetMenuPane().IsNull());

		pGroup = sTest.pFirstDoc->GetGroup();
		pMenu = pGroup->GetMenu(sTest.pFirstDoc);
		AssertInt(1, sTest.cListener.miDocumentMenus);
		AssertString("Rename File...", pMenu->GetItem(pMenu->NumItems() - 1)->GetText());
		AssertInt(-1, pMenu->GetItem(pMenu->NumItems() - 1)->GetTag());
		pMenu = sTest.pOutput->GetGroup()->GetMenu(sTest.pOutput);
		AssertInt(1, sTest.cListener.miDocumentMenus);

		//Opened as the second document's context menu, it is that document's.
		AssertTrue(pGroup->GetTab(sTest.pSecondDoc)->OpenContextMenu(SInt32Vec2(300, 200)));
		AssertTrue(sTest.pManager->GetMenuPane() == sTest.pSecondDoc);
		pGroup->GetMenu(sTest.pSecondDoc)->Close();
		pGroup->OpenMenu(sTest.pFirstDoc, SInt32Vec2(300, 200));
		AssertTrue(sTest.pManager->GetMenuPane() == sTest.pFirstDoc);
		pGroup->GetMenu(sTest.pFirstDoc)->Close();

		//Its pane gone, it is forgotten.
		sTest.pManager->RemovePane(sTest.pFirstDoc);
		AssertTrue(sTest.pManager->GetMenuPane().IsNull());

		pGroup = NULL;
		pMenu = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Control+F4 closes the active document and Shift+Escape hides the active
// tool window, from anywhere in the dock area.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingKeys(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		CInt32Rect				cBounds;
		Ptr<CComponent>			pTarget;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		//The focus on the Second.cpp's tab, in the dock area.
		sTest.pFirstDoc->GetGroup()->GetTab(sTest.pSecondDoc)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pManager->GetActiveDocument() == sTest.pSecondDoc);
		sTest.pWindow->InputCommand(CIC_CloseDocument, true);
		AssertInt(DPS_Removed, sTest.pSecondDoc->GetState());
		AssertInt(1, sTest.cListener.miClosed);
		AssertTrue(sTest.pManager->GetActiveDocument() == sTest.pFirstDoc);

		//Output active, the focus on its tab.
		sTest.pManager->Activate(sTest.pOutput);
		sTest.pOutput->GetGroup()->GetTab(sTest.pOutput)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pManager->GetActivePane() == sTest.pOutput);
		sTest.pWindow->InputCommand(CIC_HideToolWindow, true);
		AssertInt(DPS_Hidden, sTest.pOutput->GetState());

		//Neither touches a document as the active pane: Shift+Escape on a document does nothing.
		sTest.pManager->Activate(sTest.pFirstDoc);
		sTest.pWindow->InputCommand(CIC_HideToolWindow, true);
		AssertInt(DPS_Docked, sTest.pFirstDoc->GetState());

		//A document's focus target, its editor say, has the keys when it's activated, and when its tab is clicked,
		//selected already or not.  The tab only has them while it's pressed, so it can be dragged.
		pTarget = sTest.pFirstDoc->GetContent();
		pTarget->SetCanGetFocus(true);
		sTest.pFirstDoc->SetFocusTarget(pTarget);
		sTest.pWindow->GetFocus()->SetFocus(NULL);
		sTest.pManager->Activate(sTest.pFirstDoc);
		AssertTrue(sTest.pWindow->GetFocus()->GetFocussedComponent() == pTarget);
		sTest.pWindow->GetFocus()->SetFocus(NULL);
		sTest.pWindow->Layout();
		sTest.pFirstDoc->GetGroup()->GetTab(sTest.pFirstDoc)->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 5, cBounds.GetTop() + 5);
		AssertTrue(sTest.pWindow->GetFocus()->GetFocussedComponent() == sTest.pFirstDoc->GetGroup()->GetTab(sTest.pFirstDoc));
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pWindow->GetFocus()->GetFocussedComponent() == pTarget);
		pTarget = NULL;

		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A selected tab cut off past a narrow tool group's edge is moved to the
// front; the flyout slides back when the focus goes elsewhere; a pane
// whose neighbour is hidden comes back where the neighbour would; a drag
// that shouldn't dock (Control held) floats.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingBehaviour(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		SDockPlace				sPlace;
		Ptr<CDockPane>			pFind;
		Ptr<CDockPane>			pWatch;
		Ptr<CDockPane>			pExtra;
		Ptr<CTabbedContainer>	pTabs;
		CInt32Rect				cScreen;
		CInt32Rect				cGroup;
		CInt32Rect				cBounds;
		CInt32Rect				cWell;
		SDockTarget				sTarget;
		Ptr<CDockGroup>			pOutputGroup;
		SInt32Vec2				sStart;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		//The last tab of a narrow tool group, selected, comes to the front where it shows.
		sPlace.WithPane("Output");
		pFind = sTest.pManager->AddPane("Find", "Find Results", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pWatch = sTest.pManager->AddPane("Watch", "Watch Window", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		pOutputGroup = sTest.pOutput->GetGroup();
		pTabs = pOutputGroup->GetTabs();
		cScreen.Init(0, 0, 520, 600);
		sTest.pWindow->SetScreenRectangle(&cScreen);
		sTest.pManager->Show(sTest.pOutput);
		sTest.pWindow->Layout();
		sTest.pManager->Show(pWatch);
		sTest.pWindow->Layout();
		AssertSize(0, pOutputGroup->IndexOfPane(pWatch));
		AssertTrue(pOutputGroup->GetSelectedPane() == pWatch);
		pOutputGroup->GetActualBounds(&cGroup);
		pOutputGroup->GetTab(pWatch)->GetActualBounds(&cBounds);
		AssertInt(cGroup.GetLeft(), cBounds.GetLeft());
		AssertTrue(pOutputGroup->GetPane(0) == pWatch);
		AssertTrue(pWatch->GetGroup()->GetTabs()->GetPage(0) == pWatch->GetContent());
		cScreen.Init(0, 0, 800, 600);
		sTest.pWindow->SetScreenRectangle(&cScreen);
		sTest.pWindow->Layout();

		//The flyout slides back when a title bar elsewhere takes the focus.
		sTest.pManager->AutoHide(sTest.pExplorer);
		sTest.pManager->ShowFlyout(sTest.pExplorer);
		sTest.pWindow->Layout();
		AssertTrue(sTest.pManager->GetFlyout().IsNotNull());
		sTest.pProperties->GetGroup()->GetTitleBar()->GetActualBounds(&cBounds);
		DockPress(sTest.pWindow, cBounds.GetLeft() + 10, cBounds.GetTop() + 5);
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pManager->GetFlyout().IsNull());
		sTest.pManager->Dock(sTest.pExplorer);

		//Extra, docked into Output's group, is hidden, then the rest of the group.  Shown again it goes under the well,
		//where its neighbour would go back, not to its own default on the right.
		sPlace.BesideWell(DS_Right, 100);
		pExtra = sTest.pManager->AddPane("Extra", "Extra", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		sTarget.Init();
		sTarget.eKind = DTK_Group;
		sTarget.eSide = DS_Centre;
		sTarget.pcArea = &sTest.pManager->GetArea();
		sTarget.pcNode = &pOutputGroup;
		AssertTrue(sTest.pManager->DockPaneAt(pExtra, &sTarget));
		AssertTrue(pExtra->GetGroup() == pOutputGroup);
		sTest.pWindow->Layout();
		sTest.pManager->Hide(pExtra);
		sTest.pManager->Hide(pFind);
		sTest.pManager->Hide(pWatch);
		sTest.pManager->Hide(sTest.pErrors);
		sTest.pManager->Hide(sTest.pOutput);
		sTest.pWindow->Layout();
		sTest.pManager->Show(pExtra);
		sTest.pWindow->Layout();
		pExtra->GetGroup()->GetActualBounds(&cBounds);
		sTest.pManager->GetWell()->GetActualBounds(&cWell);
		AssertTrue(cBounds.GetTop() >= cWell.GetTop() + cWell.GetHeight());
		AssertInt(cWell.GetLeft(), cBounds.GetLeft());
		sTest.pManager->Show(sTest.pOutput);
		AssertTrue(sTest.pOutput->GetGroup() == pExtra->GetGroup());

		//A drag that isn't to dock, as with Control held, floats where it is let go even over a guide.
		sTest.pWindow->Layout();
		pExtra->GetGroup()->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 10, sStart.y - 10);
		AssertTrue(sTest.pManager->IsDragging());
		sTest.pManager->SetDragNoDock(true);
		DockMove(sTest.pWindow, 8 + sTest.pTheme->GetMetric(TM_DockGuideSize) / 2, 300);
		AssertFalse(sTest.pManager->GetTarget()->IsValid());
		AssertTrue(sTest.pManager->GetArea()->GetGuides().IsNull());
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, pExtra->GetState());

		pFind = NULL;
		pWatch = NULL;
		pExtra = NULL;
		pTabs = NULL;
		pOutputGroup = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Floating windows are kept on the screen; a layout read before the main
// window is shown puts it where it was.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingScreen(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	CTextFile					cFile;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest				sTest;
		CInt32Rect				cRect;
		CInt32Rect				cScreen;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);

		//Without a screen nothing is moved.
		cRect.Init(900, 600, 1200, 900);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pManager->FindFloating(sTest.pProperties)->GetRectangle(&cRect);
		AssertInt(900, cRect.GetLeft());
		sTest.pManager->Dock(sTest.pProperties);

		//On a 1000 x 700 screen it is moved back onto it, and shrunk to fit.
		cScreen.Init(0, 0, 1000, 700);
		pNativeFactory->SetScreenArea(&cScreen);
		cRect.Init(900, 600, 1200, 900);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pManager->FindFloating(sTest.pProperties)->GetRectangle(&cRect);
		AssertInt(700, cRect.GetLeft());
		AssertInt(400, cRect.GetTop());
		AssertInt(300, cRect.GetWidth());
		sTest.pManager->Dock(sTest.pProperties);
		cRect.Init(-50, -20, 1500, 400);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pManager->FindFloating(sTest.pProperties)->GetRectangle(&cRect);
		AssertInt(0, cRect.GetLeft());
		AssertInt(0, cRect.GetTop());
		AssertInt(1000, cRect.GetWidth());
		sTest.pManager->Dock(sTest.pProperties);

		//The main window, not shown yet, goes where the layout says, kept on the screen.
		cFile.Init();
		cFile.mcText.Append("<DockLayout Version=\"1\" NextGroup=\"10\">\n");
		cFile.mcText.Append("  <MainWindow X=\"50\" Y=\"40\" Width=\"700\" Height=\"500\">\n");
		cFile.mcText.Append("    <DocumentWell/>\n");
		cFile.mcText.Append("  </MainWindow>\n");
		cFile.mcText.Append("</DockLayout>\n");
		AssertTrue(cFile.Write("Output" _FS_ "Docking" _FS_ "Window.xml"));
		cFile.Kill();
		AssertFalse(sTest.pWindow->IsShown());
		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "Window.xml"));
		sTest.pWindow->GetScreenRectangle(&cRect);
		AssertInt(50, cRect.GetLeft());
		AssertInt(40, cRect.GetTop());
		AssertInt(700, cRect.GetWidth());
		AssertInt(500, cRect.GetHeight());

		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//Records how a dialog shown over a floating window left the windows.
struct SFloatingDialogCheck
{
	CWindow*	pcMain;
	CWindow*	pcFloating;
	bool		bMainEnabled;
	bool		bFloatingEnabled;
	bool		bOverFloating;
	int			iFrames;
};


//////////////////////////////////////////////////////////////////////////
//
// The dialog's first frame looks at the windows and stops it.
//
//////////////////////////////////////////////////////////////////////////
bool FloatingDialogFrames(Ptr<CWindow> pWindow, int32 iFrame, void* pvContext)
{
	SFloatingDialogCheck*	psCheck;

	psCheck = (SFloatingDialogCheck*)pvContext;
	psCheck->iFrames++;
	psCheck->bMainEnabled = psCheck->pcMain->GetNativeWindow()->IsEnabled();
	psCheck->bFloatingEnabled = psCheck->pcFloating->GetNativeWindow()->IsEnabled();
	psCheck->bOverFloating = pWindow->GetNativeWindow()->GetOwner() == psCheck->pcFloating->GetNativeWindow();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog shown over a floating window is over it, and the main window
// and every floating window are disabled while it is shown.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingDialogOverFloating(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "DockingDialog";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	{
		SDockTest					sTest;
		CInt32Rect					cRect;
		Ptr<CDockFloatingWindow>	pFloating;
		Ptr<CDockFloatingWindow>	pOther;
		Ptr<CWindow>				pDialog;
		Ptr<CScriptFramesTick>		pDialogTick;
		SFloatingDialogCheck		sCheck;
		CPointer					pNull;

		pNativeFactory = SDockTest::NewFactory(szDirectory);
		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		cRect.Init(100, 100, 400, 400);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		cRect.Init(450, 100, 700, 400);
		sTest.pManager->Float(sTest.pOutput, &cRect);
		pFloating = sTest.pManager->FindFloating(sTest.pProperties);
		pOther = sTest.pManager->FindFloating(sTest.pOutput);

		memset(&sCheck, 0, sizeof(sCheck));
		sCheck.pcMain = &sTest.pWindow;
		sCheck.pcFloating = &pFloating->GetWindow();
		sCheck.bMainEnabled = true;
		sCheck.bFloatingEnabled = true;
		pDialogTick = OTMalloc<CScriptFramesTick>(FloatingDialogFrames, &sCheck);
		pDialog = OTMallocHeldByRoot<CWindow>("Dialog", &pNativeFactory, pDialogTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		AssertTrue(pDialog->ShowModal(pFloating->GetWindow()));
		AssertInt(1, sCheck.iFrames);
		AssertFalse(sCheck.bMainEnabled);
		AssertFalse(sCheck.bFloatingEnabled);
		AssertTrue(sCheck.bOverFloating);
		AssertTrue(sTest.pWindow->GetNativeWindow()->IsEnabled());
		AssertTrue(pFloating->GetWindow()->GetNativeWindow()->IsEnabled());
		AssertTrue(pOther->GetWindow()->GetNativeWindow()->IsEnabled());

		ORoot()->Remove(pDialog);
		pDialog = NULL;
		pDialogTick = NULL;
		pFloating = NULL;
		pOther = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A pane's content moves to the floating window with everything of it,
// tab pages not shown included.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingMoveToWindow(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest					sTest;
		Ptr<CTabbedContainer>		pTabbed;
		Ptr<CCanvas>				pShown;
		Ptr<CCanvas>				pNotShown;
		Ptr<CDockPane>				pPane;
		Ptr<CWindow>				pFloatingWindow;
		CInt32Rect					cRect;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pTabbed = OTMalloc<CTabbedContainer>(sTest.pWindow, sTest.pTheme);
		pShown = CreateTabbedPage(sTest.pWindow);
		pNotShown = CreateTabbedPage(sTest.pWindow);
		pTabbed->AddTab("Shown", pShown);
		pTabbed->AddTab("Not Shown", pNotShown);
		pPane = sTest.pManager->AddPane("Nested", "Nested", NULL, pTabbed, DPK_Tool);
		AssertTrue(pNotShown->GetParent().IsNull());

		cRect.Init(100, 100, 400, 400);
		sTest.pManager->Float(pPane, &cRect);
		pFloatingWindow = sTest.pManager->GetFloating(0)->GetWindow();
		AssertTrue(pTabbed->GetWindow() == pFloatingWindow);
		AssertTrue(pShown->GetWindow() == pFloatingWindow);
		AssertTrue(pNotShown->GetWindow() == pFloatingWindow);
		AssertTrue(pTabbed->GetTab(1)->GetWindow() == pFloatingWindow);
		AssertTrue(sTest.pExplorer->GetContent()->GetWindow() == sTest.pWindow);
		AssertTrue(sTest.pManager->GetArea()->GetWindow() == sTest.pWindow);

		sTest.pManager->Dock(pPane);
		AssertTrue(pNotShown->GetWindow() == sTest.pWindow);
		AssertTrue(pShown->GetWindow() == sTest.pWindow);

		pTabbed = NULL;
		pShown = NULL;
		pNotShown = NULL;
		pPane = NULL;
		pFloatingWindow = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A context menu made in the main window for a pane's content opens in
// the floating window the pane is floated in, where it was asked to (a
// position in that window), and in the main window again once the pane is
// docked: CComponent::MoveToWindow doesn't find a menu behind its
// CContextMenu, so the menu moves as it opens.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingContextMenuFloating(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		Ptr<CCanvas>			pContent;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CDockPane>			pPane;
		Ptr<CWindow>			pFloatingWindow;
		Ptr<CPopup>				pPopup;
		CInt32Rect				cRect;
		SInt32Vec2				sPosition;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pContent = CreateTabbedPage(sTest.pWindow);
		pMenu = OTMalloc<CMenuContainer>(sTest.pWindow, sTest.pTheme);
		pMenu->AddItem("Copy");
		pContent->SetContextMenu(pMenu);
		pPane = sTest.pManager->AddPane("Menu", "Menu", NULL, pContent, DPK_Tool);

		cRect.Init(100, 100, 400, 400);
		sTest.pManager->Float(pPane, &cRect);
		pFloatingWindow = sTest.pManager->GetFloating(0)->GetWindow();
		pFloatingWindow->Layout();
		AssertTrue(pContent->GetWindow() == pFloatingWindow);
		AssertTrue(pMenu->GetWindow() == sTest.pWindow);
		sPosition.Init(20, 30);
		AssertTrue(pContent->OpenContextMenu(sPosition));
		AssertTrue(pMenu->GetWindow() == pFloatingWindow);
		AssertTrue(pFloatingWindow->IsPopupOpen(pMenu));
		AssertFalse(sTest.pWindow->IsPopupOpen(pMenu));
		pPopup = pFloatingWindow->GetPopup(pMenu);
		AssertInt(pFloatingWindow->GetPosition().x + 20, pPopup->GetPosition().x);
		AssertInt(pFloatingWindow->GetPosition().y + 30, pPopup->GetPosition().y);
		pPopup = NULL;
		pMenu->Close();
		AssertFalse(pFloatingWindow->IsPopupOpen(pMenu));

		sTest.pManager->Dock(pPane);
		AssertTrue(pContent->GetWindow() == sTest.pWindow);
		AssertTrue(pContent->OpenContextMenu(sPosition));
		AssertTrue(pMenu->GetWindow() == sTest.pWindow);
		AssertTrue(sTest.pWindow->IsPopupOpen(pMenu));
		pMenu->Close();

		pContent = NULL;
		pMenu = NULL;
		pPane = NULL;
		pFloatingWindow = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The layout written, read back and written again is the same, with a
// floating window, auto hidden and hidden panes; documents named in it
// are made by the listener.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingLayoutFile(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest				sTest;
		CXMLWriter				cFirst;
		CXMLWriter				cSecond;
		CInt32Rect				cRect;
		CInt32Rect				cBounds;
		Ptr<CDockPane>			pThird;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pThird = sTest.pManager->AddPane("Doc:Third.cpp", "Third.cpp", NULL, CreateTabbedPage(sTest.pWindow), DPK_Document);
		cRect.Init(500, 100, 760, 400);
		sTest.pManager->Float(sTest.pProperties, &cRect);
		sTest.pManager->AutoHide(sTest.pErrors);
		sTest.pManager->Hide(sTest.pOutput);
		sTest.pWindow->Layout();

		cFirst.Init();
		sTest.pManager->WriteLayout(&cFirst);
		AssertTrue(sTest.pManager->SaveLayout("Output" _FS_ "Docking" _FS_ "Layout.xml"));

		//Documents go; the layout brings them back through the listener.
		sTest.pManager->RemovePane(pThird);
		sTest.pManager->RemovePane(sTest.pSecondDoc);
		sTest.pManager->ResetLayout();
		AssertSize(0, sTest.pManager->NumFloating());
		AssertTrue(sTest.pManager->GetPane("Doc:Third.cpp").IsNull());

		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "Layout.xml"));
		sTest.pWindow->Layout();
		AssertTrue(sTest.pManager->GetPane("Doc:Third.cpp").IsNotNull());
		AssertTrue(sTest.pManager->GetPane("Doc:Second.cpp").IsNotNull());
		AssertInt(DPS_Floating, sTest.pProperties->GetState());
		AssertInt(DPS_AutoHidden, sTest.pErrors->GetState());
		AssertInt(DPS_Hidden, sTest.pOutput->GetState());
		AssertSize(1, sTest.pManager->NumFloating());
		sTest.pManager->GetFloating(0)->GetRectangle(&cBounds);
		AssertInt(500, cBounds.GetLeft());
		AssertInt(300, cBounds.GetHeight());
		sTest.pExplorer->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(200, cBounds.GetWidth());

		cSecond.Init();
		sTest.pManager->WriteLayout(&cSecond);
		AssertString(cFirst.GetText(), cSecond.GetText());

		//Output comes back where it was hidden from.
		sTest.pManager->Show(sTest.pOutput);
		AssertInt(DPS_Docked, sTest.pOutput->GetState());

		//A file that isn't a layout changes nothing.
		AssertFalse(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "Missing.xml"));
		AssertInt(DPS_Floating, sTest.pProperties->GetState());

		cSecond.Kill();
		cFirst.Kill();
		pThird = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A group docked along the whole bottom of the area (under Explorer and
// the well) is there again after the layout is saved and loaded.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingLayoutFileAreaEdge(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest				sTest;
		CXMLWriter				cFirst;
		CXMLWriter				cSecond;
		SDockTarget				sTarget;
		Ptr<CDockNode>			pGroup;
		Ptr<CDockFloatingWindow>	pFloating;

		//Dragged as a drop does it: the group floats, then its floating window's root is docked.
		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		sTest.pManager->FloatGroup(sTest.pOutput->GetGroup());
		AssertSize(1, sTest.pManager->NumFloating());
		pFloating = sTest.pManager->GetFloating(0);
		pGroup = pFloating->TakeRoot();
		sTest.pManager->RemoveFloating(pFloating);
		pFloating = NULL;
		sTarget.Init();
		sTarget.eKind = DTK_AreaEdge;
		sTarget.eSide = DS_Bottom;
		sTarget.pcArea = &sTest.pManager->GetArea();
		sTarget.cPreview.Init(0, 480, 800, 120);
		AssertTrue(sTest.pManager->DockNodeAt(pGroup, &sTarget));
		sTest.pWindow->Layout();

		cFirst.Init();
		sTest.pManager->WriteLayout(&cFirst);
		AssertFalse(GetRootSplit(sTest.pManager)->IsHorizontal());
		AssertTrue(sTest.pManager->SaveLayout("Output" _FS_ "Docking" _FS_ "LayoutAreaEdge.xml"));

		sTest.pManager->ResetLayout();
		sTest.pWindow->Layout();
		AssertTrue(GetRootSplit(sTest.pManager)->IsHorizontal());

		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "LayoutAreaEdge.xml"));
		sTest.pWindow->Layout();
		AssertFalse(GetRootSplit(sTest.pManager)->IsHorizontal());

		cSecond.Init();
		sTest.pManager->WriteLayout(&cSecond);
		AssertString(cFirst.GetText(), cSecond.GetText());

		cSecond.Kill();
		cFirst.Kill();
		pGroup = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A floating window shown before the main window has its input (a layout
// read as the application starts) gets the input when the main window
// does, and goes on sharing it.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingFloatingInput(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		CComponentInput			cInput;
		Ptr<CWindow>			pFloatingWindow;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		AssertNull(sTest.pWindow->GetComponentInput());
		sTest.pManager->Float(sTest.pProperties);
		AssertSize(1, sTest.pManager->NumFloating());
		pFloatingWindow = sTest.pManager->GetFloating(0)->GetWindow();
		AssertNull(pFloatingWindow->GetComponentInput());

		sTest.pWindow->SetComponentInput(&cInput);
		AssertTrue(pFloatingWindow->GetComponentInput() == &cInput);
		sTest.pWindow->SetComponentInput(NULL);
		AssertNull(pFloatingWindow->GetComponentInput());

		pFloatingWindow = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}

//////////////////////////////////////////////////////////////////////////
//
// A document tab's Close Multiple: Close All, Others, Unmodified and to
// the Left and Right of the tab, in its group.  What would close nothing
// is disabled as the sub menu opens; a document the listener keeps stays.
//
//////////////////////////////////////////////////////////////////////////
static char* PrintDocTabs(Ptr<CDockGroup> pGroup, CChars* pszDest)
{
	size	i;

	pszDest->Clear();
	for (i = 0; i < pGroup->NumPanes(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(",");
		}
		pszDest->Append(pGroup->GetPane(i)->GetTitle());
	}
	return pszDest->Text();
}


static Ptr<CDockPane> AddTestDoc(SDockTest* psTest, const char* szID)
{
	return psTest->pManager->AddPane(szID, szID + 4, NULL, CreateTabbedPage(psTest->pWindow), DPK_Document);
}


void TestDockingCloseMultiple(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		Ptr<CDockGroup>			pGroup;
		Ptr<CDockPane>			pThird;
		Ptr<CDockPane>			pFourth;
		Ptr<CMenuContainer>		pMenu;
		Ptr<CMenuContainer>		pClose;
		size					i;
		CChars					szTabs;

		szTabs.Init();
		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pThird = AddTestDoc(&sTest, "Doc:Third.cpp");
		pFourth = AddTestDoc(&sTest, "Doc:Fourth.cpp");
		pGroup = sTest.pFirstDoc->GetGroup();
		AssertString("First.cpp,Second.cpp,Third.cpp,Fourth.cpp", PrintDocTabs(pGroup, &szTabs));

		//Close Multiple is under Close, a sub menu.
		pMenu = pGroup->GetMenu(sTest.pFirstDoc);
		pClose = NULL;
		for (i = 0; i < pMenu->NumItems(); i++)
		{
			if (pMenu->GetItem(i)->HasSubMenu())
			{
				AssertString("Close Multiple", pMenu->GetItem(i)->GetText());
				AssertString("Close", pMenu->GetItem(i - 1)->GetText());
				pClose = pMenu->GetItem(i)->GetSubMenu();
			}
		}
		AssertTrue(pClose.IsNotNull());
		AssertSize(5, pClose->NumItems());
		AssertString("Close All", pClose->GetItem(0)->GetText());
		AssertString("Close Others", pClose->GetItem(1)->GetText());
		AssertString("Close Unmodified", pClose->GetItem(2)->GetText());
		AssertString("Close to the Left", pClose->GetItem(3)->GetText());
		AssertString("Close to the Right", pClose->GetItem(4)->GetText());

		//The first tab has nothing to its left: its menu is opened for it.
		AssertTrue(pGroup->GetTab(sTest.pFirstDoc)->OpenContextMenu(SInt32Vec2(10, 10)));
		pMenu->Close();
		pClose->Open(SInt32Vec2(10, 10), NULL, false);
		AssertTrue(pClose->GetItem(0)->IsEnabled());
		AssertTrue(pClose->GetItem(1)->IsEnabled());
		AssertTrue(pClose->GetItem(2)->IsEnabled());
		AssertFalse(pClose->GetItem(3)->IsEnabled());
		AssertTrue(pClose->GetItem(4)->IsEnabled());
		pClose->Close();

		sTest.pManager->MenuChosen(pThird, DMI_CloseRight);
		AssertString("First.cpp,Second.cpp,Third.cpp", PrintDocTabs(pGroup, &szTabs));
		sTest.pManager->MenuChosen(sTest.pSecondDoc, DMI_CloseLeft);
		AssertString("Second.cpp,Third.cpp", PrintDocTabs(pGroup, &szTabs));

		//Unmodified keeps the modified one.
		strcpy(sTest.cListener.mszModified, "Doc:Second.cpp");
		sTest.pManager->MenuChosen(pThird, DMI_CloseUnmodified);
		AssertString("Second.cpp", PrintDocTabs(pGroup, &szTabs));

		//Others keeps the one chosen; All keeps only what the listener won't let close.
		pThird = AddTestDoc(&sTest, "Doc:Third.cpp");
		pFourth = AddTestDoc(&sTest, "Doc:Fourth.cpp");
		sTest.pManager->MenuChosen(pThird, DMI_CloseOthers);
		AssertString("Third.cpp", PrintDocTabs(pThird->GetGroup(), &szTabs));
		pFourth = AddTestDoc(&sTest, "Doc:Fourth.cpp");
		strcpy(sTest.cListener.mszKeep, "Doc:Fourth.cpp");
		sTest.pManager->MenuChosen(pThird, DMI_CloseAll);
		AssertString("Fourth.cpp", PrintDocTabs(pFourth->GetGroup(), &szTabs));

		pClose = NULL;
		pMenu = NULL;
		pGroup = NULL;
		pThird = NULL;
		pFourth = NULL;
		sTest.Kill();
		szTabs.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A tool group of two floated by double clicking its title bar, then
// docked back by double clicking the floating window's: both panes go
// back to the one group, where it was, with the same tab selected.  Checked beside the well and along
// the area's bottom edge (the node beside it holds the well).
//
//////////////////////////////////////////////////////////////////////////
void TestDockingFloatGroupBack(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	int							iEdge;

	for (iEdge = 0; iEdge < 2; iEdge++)
	{
		SDockTest				sTest;
		SDockTarget				sTarget;
		Ptr<CDockNode>			pGroup;
		Ptr<CDockFloatingWindow>	pFloating;
		CInt32Rect				cBefore;
		CInt32Rect				cAfter;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		if (iEdge == 1)
		{
			sTest.pManager->FloatGroup(sTest.pOutput->GetGroup());
			pFloating = sTest.pManager->GetFloating(0);
			pGroup = pFloating->TakeRoot();
			sTest.pManager->RemoveFloating(pFloating);
			pFloating = NULL;
			sTarget.Init();
			sTarget.eKind = DTK_AreaEdge;
			sTarget.eSide = DS_Bottom;
			sTarget.pcArea = &sTest.pManager->GetArea();
			sTarget.cPreview.Init(0, 480, 800, 120);
			AssertTrue(sTest.pManager->DockNodeAt(pGroup, &sTarget));
			pGroup = NULL;
			sTest.pWindow->Layout();
		}
		AssertTrue(sTest.pOutput->GetGroup() == sTest.pErrors->GetGroup());
		sTest.pOutput->GetGroup()->SelectPane(sTest.pOutput);
		sTest.pWindow->Layout();
		sTest.pOutput->GetGroup()->GetActualBounds(&cBefore);

		sTest.pManager->ToggleFloatGroup(sTest.pOutput->GetGroup());
		sTest.pWindow->Layout();
		AssertSize(1, sTest.pManager->NumFloating());
		AssertInt(DPS_Floating, sTest.pOutput->GetState());
		AssertInt(DPS_Floating, sTest.pErrors->GetState());

		sTest.pManager->ToggleFloatGroup(sTest.pOutput->GetGroup());
		sTest.pWindow->Layout();
		AssertSize(0, sTest.pManager->NumFloating());
		AssertInt(DPS_Docked, sTest.pOutput->GetState());
		AssertInt(DPS_Docked, sTest.pErrors->GetState());
		AssertTrue(sTest.pOutput->GetGroup() == sTest.pErrors->GetGroup());
		AssertSize(2, sTest.pOutput->GetGroup()->NumPanes());
		AssertTrue(sTest.pOutput->GetGroup()->GetSelectedPane() == sTest.pOutput);
		sTest.pOutput->GetGroup()->GetActualBounds(&cAfter);
		AssertInt(cBefore.GetLeft(), cAfter.GetLeft());
		AssertInt(cBefore.GetTop(), cAfter.GetTop());
		AssertInt(cBefore.GetWidth(), cAfter.GetWidth());
		AssertInt(cBefore.GetHeight(), cAfter.GetHeight());

		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A press and release at x, y.
//
//////////////////////////////////////////////////////////////////////////
static void DockClick(Ptr<CWindow> pWindow, int x, int y)
{
	DockPress(pWindow, x, y);
	DockRelease(pWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a tool group's title bar button.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 DockButtonCentre(Ptr<CDockGroup> pGroup, EDockTitleButton eButton)
{
	CInt32Rect	cBounds;

	pGroup->GetTitleBar()->GetButton(eButton)->GetActualBounds(&cBounds);
	return SInt32Vec2(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A tool group's padlock locks its panes in their places: pulling or
// double clicking the title bar, or a locked pane's tab, leaves them
// docked, while an unlocked pane's tab still pulls off, and a pane docked
// into a locked group is locked with it.  A document group's padlock is
// on its tab bar.  The window
// position menu's Float and Dock still move a locked pane, and it keeps
// its lock.  The lock is saved in the layout file and read back, and the
// padlock unlocks the group again.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingLocked(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;

	cFileUtil.MakeDir("Output" _FS_ "Docking");
	{
		SDockTest				sTest;
		Ptr<CDockGroup>			pExplorerGroup;
		Ptr<CDockGroup>			pOutputGroup;
		Ptr<CDockGroup>			pDocGroup;
		CInt32Rect				cBounds;
		SInt32Vec2				sStart;
		SInt32Vec2				sButton;
		int						iLayoutChanges;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		pExplorerGroup = sTest.pExplorer->GetGroup();
		pOutputGroup = sTest.pOutput->GetGroup();
		AssertFalse(sTest.pExplorer->IsLocked());
		AssertFalse(pExplorerGroup->IsLocked());
		AssertFalse(pExplorerGroup->GetTitleBar()->IsLocked());

		//The padlock locks the group's panes, and the layout is to be saved.
		iLayoutChanges = sTest.cListener.miLayoutChanges;
		sButton = DockButtonCentre(pExplorerGroup, DTB_Lock);
		DockClick(sTest.pWindow, sButton.x, sButton.y);
		AssertTrue(sTest.pExplorer->IsLocked());
		AssertTrue(pExplorerGroup->IsLocked());
		AssertTrue(pExplorerGroup->GetTitleBar()->IsLocked());
		AssertTrue(sTest.cListener.miLayoutChanges > iLayoutChanges);

		//Pulling its title bar, as a press that misses the sash beside it would, doesn't undock it.
		pExplorerGroup->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y + 20);
		AssertFalse(sTest.pManager->IsDragging());
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		AssertSize(0, sTest.pManager->NumFloating());

		//Nor does double clicking it.
		DockClick(sTest.pWindow, sStart.x, sStart.y);
		DockClick(sTest.pWindow, sStart.x, sStart.y);
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		AssertSize(0, sTest.pManager->NumFloating());

		//The window position menu's Float still floats it, locked, and Dock docks it back.
		sTest.pManager->Float(sTest.pExplorer);
		sTest.pWindow->Layout();
		AssertInt(DPS_Floating, sTest.pExplorer->GetState());
		AssertTrue(sTest.pExplorer->IsLocked());
		sTest.pManager->Dock(sTest.pExplorer);
		sTest.pWindow->Layout();
		AssertInt(DPS_Docked, sTest.pExplorer->GetState());
		pExplorerGroup = sTest.pExplorer->GetGroup();
		AssertTrue(pExplorerGroup->GetTitleBar()->IsLocked());

		//A group with one locked pane is locked: its title bar doesn't pull it off, nor does the locked pane's tab.
		//The unlocked pane's tab does.
		sTest.pManager->SetLocked(sTest.pOutput, true);
		sTest.pWindow->Layout();
		AssertTrue(pOutputGroup->IsLocked());
		AssertTrue(pOutputGroup->GetTitleBar()->IsLocked());
		pOutputGroup->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y - 30);
		AssertFalse(sTest.pManager->IsDragging());
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Docked, sTest.pOutput->GetState());
		pOutputGroup->GetTab(sTest.pOutput)->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y - 30);
		AssertFalse(sTest.pManager->IsDragging());
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Docked, sTest.pOutput->GetState());
		pOutputGroup->GetTab(sTest.pErrors)->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y - 30);
		AssertTrue(sTest.pManager->IsDragging());
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, sTest.pErrors->GetState());
		AssertFalse(sTest.pErrors->IsLocked());

		//Docked back into the locked group, it is locked with it.
		sTest.pManager->Dock(sTest.pErrors);
		sTest.pWindow->Layout();
		AssertTrue(sTest.pErrors->GetGroup() == pOutputGroup);
		AssertTrue(sTest.pErrors->IsLocked());
		sTest.pManager->SetLocked(sTest.pErrors, false);

		//A document group's padlock, at its tab bar's right, locks its documents: their tabs don't pull off.  Unlocked,
		//a document's tab pulls off again.
		pDocGroup = sTest.pFirstDoc->GetGroup();
		AssertTrue(pDocGroup->GetTabs()->GetBarEnd().IsNotNull());
		pDocGroup->GetTabs()->GetBarEnd()->GetActualBounds(&cBounds);
		sButton.Init(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockClick(sTest.pWindow, sButton.x, sButton.y);
		AssertTrue(sTest.pFirstDoc->IsLocked());
		AssertTrue(sTest.pSecondDoc->IsLocked());
		AssertTrue(pDocGroup->IsLocked());
		pDocGroup->GetTab(sTest.pFirstDoc)->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y + 30);
		AssertFalse(sTest.pManager->IsDragging());
		DockRelease(sTest.pWindow);
		AssertTrue(sTest.pFirstDoc->GetGroup() == pDocGroup);
		pDocGroup->GetTabs()->GetBarEnd()->GetActualBounds(&cBounds);
		sButton.Init(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockClick(sTest.pWindow, sButton.x, sButton.y);
		AssertFalse(sTest.pFirstDoc->IsLocked());
		pDocGroup->GetTab(sTest.pFirstDoc)->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + cBounds.GetWidth() / 2, cBounds.GetTop() + cBounds.GetHeight() / 2);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y + 30);
		AssertTrue(sTest.pManager->IsDragging());
		sTest.pManager->SetDragNoDock(true);
		DockMove(sTest.pWindow, 400, 300);
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, sTest.pFirstDoc->GetState());
		sTest.pManager->Dock(sTest.pFirstDoc);
		sTest.pWindow->Layout();

		//The locks are in the layout file and read back.
		AssertTrue(sTest.pManager->SaveLayout("Output" _FS_ "Docking" _FS_ "Locked.xml"));
		sTest.pManager->SetLocked(sTest.pExplorer, false);
		sTest.pManager->SetLocked(sTest.pOutput, false);
		AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "Docking" _FS_ "Locked.xml"));
		sTest.pWindow->Layout();
		AssertTrue(sTest.pExplorer->IsLocked());
		AssertTrue(sTest.pOutput->IsLocked());
		AssertFalse(sTest.pErrors->IsLocked());
		AssertFalse(sTest.pProperties->IsLocked());
		AssertTrue(sTest.pExplorer->GetGroup()->GetTitleBar()->IsLocked());

		//The padlock unlocks the group, and its title bar pulls it off again.
		pExplorerGroup = sTest.pExplorer->GetGroup();
		sButton = DockButtonCentre(pExplorerGroup, DTB_Lock);
		DockClick(sTest.pWindow, sButton.x, sButton.y);
		AssertFalse(sTest.pExplorer->IsLocked());
		AssertFalse(pExplorerGroup->GetTitleBar()->IsLocked());
		pExplorerGroup->GetTitleBar()->GetActualBounds(&cBounds);
		sStart.Init(cBounds.GetLeft() + 20, cBounds.GetTop() + 5);
		DockPress(sTest.pWindow, sStart.x, sStart.y);
		DockMove(sTest.pWindow, sStart.x + 30, sStart.y + 20);
		AssertTrue(sTest.pManager->IsDragging());
		sTest.pManager->SetDragNoDock(true);
		DockMove(sTest.pWindow, 400, 300);
		DockRelease(sTest.pWindow);
		AssertInt(DPS_Floating, sTest.pExplorer->GetState());

		pExplorerGroup = NULL;
		pOutputGroup = NULL;
		pDocGroup = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A colour as ReadWindowRGB gives it.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetDockRGB(ARGB32 sColour)
{
	return ((uint32)(sColour & 0xFF) << 16) | (uint32)(sColour & 0xFF00) | (uint32)((sColour >> 16) & 0xFF);
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ IDEA's islands.  The main area's background shows in a margin
// round its tree and between the groups.  Each group's corners are
// rounded in that colour over whatever the group shows, stay rounded
// when what is under them is drawn again on its own, and take no clicks.
// The empty well is an island too.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingIslands(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		Ptr<CDockGroup>			pExplorerGroup;
		Ptr<CCanvas>			pExplorerPage;
		Ptr<CClearCanvasDraw>	pPageDraw;
		Ptr<CComponent>			pFound;
		CInt32Rect				cBounds;
		int32					iMargin;
		int32					iSash;
		int32					iRadius;
		int32					iBottom;
		int32					iRight;
		uint32					uiAround;
		uint32					uiPage;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory, true);
		sTest.pWindow->SetPartialRedraw(true);
		sTest.pWindow->SetVerifyRedraw(true);
		sTest.pManager->Activate(sTest.pSecondDoc);
		iMargin = sTest.pTheme->GetMetric(TM_DockIslandMargin);
		iSash = sTest.pTheme->GetMetric(TM_DockSashSize);
		iRadius = sTest.pTheme->GetMetric(TM_DockIslandRadius);
		AssertTrue(iMargin > 0);
		AssertTrue(iRadius > 2);
		uiAround = GetDockRGB(sTest.pTheme->GetColour(TC_DockBackground));
		AssertInt(uiAround, GetDockRGB(sTest.pTheme->GetColour(TC_DockSash)));
		AssertTrue(uiAround != GetDockRGB(sTest.pTheme->GetColour(TC_DockIsland)));
		pExplorerGroup = sTest.pExplorer->GetGroup();
		pExplorerPage = Ptr<CCanvas>(dynamic_cast<CCanvas*>(&sTest.pExplorer->GetContent()));
		pPageDraw = Ptr<CClearCanvasDraw>(dynamic_cast<CClearCanvasDraw*>(&pExplorerPage->GetCanvasDraw()));
		uiPage = GetDockRGB(pPageDraw->GetColour());
		AssertTrue(uiAround != uiPage);

		//The tree is inside the margin and the groups keep their sizes.
		pExplorerGroup->GetActualBounds(&cBounds);
		AssertInt(iMargin, cBounds.GetLeft());
		AssertInt(iMargin, cBounds.GetTop());
		AssertInt(200, cBounds.GetWidth());
		AssertInt(600 - 2 * iMargin, cBounds.GetHeight());
		sTest.pProperties->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(800 - iMargin - 150, cBounds.GetLeft());
		sTest.pOutput->GetGroup()->GetActualBounds(&cBounds);
		AssertInt(600 - iMargin - 120, cBounds.GetTop());
		AssertInt(iMargin + 200 + iSash, cBounds.GetLeft());

		//The margin and the gaps are the area's colour, and so are the corners of the groups.  The Explorer has one
		//pane, so no tabs: its page reaches its bottom corners.
		sTest.pWindow->Paint();
		iBottom = 600 - iMargin - 1;
		iRight = iMargin + 200 - 1;
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, 0, 300));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, 400, 599));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iRight + 1 + iSash / 2, 300));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iMargin, iMargin));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iMargin, iBottom));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iRight, iBottom));
		AssertInt(uiPage, ReadWindowRGB(sTest.pWindow, iMargin + iRadius, iBottom - iRadius));
		AssertInt(uiPage, ReadWindowRGB(sTest.pWindow, iRight - iRadius, iBottom - iRadius));
		AssertInt(uiPage, ReadWindowRGB(sTest.pWindow, iMargin, iBottom - iRadius - 1));
		AssertInt(uiPage, ReadWindowRGB(sTest.pWindow, iMargin + iRadius + 1, iBottom));

		//Drawn again on its own, the page is still under the corners.
		pPageDraw->SetColour(Set32BitColour((uint8)0x80, (uint8)0x20, (uint8)0x10));
		pExplorerPage->Invalidate();
		sTest.pWindow->Paint();
		AssertInt(0x802010, ReadWindowRGB(sTest.pWindow, iMargin + iRadius, iBottom - iRadius));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iMargin, iBottom));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iRight, iBottom));

		//So is the title bar when it changes colour.
		sTest.pManager->Activate(sTest.pExplorer);
		sTest.pWindow->Paint();
		AssertTrue(pExplorerGroup->IsActive());
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iMargin, iMargin));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, iRight, iMargin));
		AssertInt(GetDockRGB(sTest.pTheme->GetColour(TC_DockActiveTitleBar)), ReadWindowRGB(sTest.pWindow, iMargin + iRadius, iMargin + iRadius / 2));

		//The corners take no clicks: the page under one does.
		pFound = sTest.pManager->GetArea()->FindComponentAt(iMargin, iBottom);
		AssertTrue(pFound == pExplorerPage);

		//An auto hidden pane's flyout is an island too, with its corners rounded.
		sTest.pManager->AutoHide(sTest.pExplorer);
		sTest.pManager->ShowFlyout(sTest.pExplorer);
		sTest.pWindow->Layout();
		sTest.pWindow->Paint();
		sTest.pManager->GetFlyout()->GetActualBounds(&cBounds);
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, cBounds.GetLeft(), cBounds.GetTop()));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, cBounds.GetLeft(), cBounds.GetBottom() - 1));
		AssertInt(0x802010, ReadWindowRGB(sTest.pWindow, cBounds.GetLeft() + iRadius, cBounds.GetBottom() - 1 - iRadius));
		sTest.pManager->CloseFlyout();
		sTest.pManager->Dock(sTest.pExplorer);

		//The empty well is an island.
		AssertTrue(sTest.pManager->Close(sTest.pFirstDoc));
		AssertTrue(sTest.pManager->Close(sTest.pSecondDoc));
		AssertTrue(sTest.pManager->GetWell()->GetRoot().IsNull());
		sTest.pWindow->Paint();
		sTest.pManager->GetWell()->GetActualBounds(&cBounds);
		AssertInt(iMargin + 200 + iSash, cBounds.GetLeft());
		AssertInt(iMargin, cBounds.GetTop());
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, cBounds.GetLeft(), cBounds.GetTop()));
		AssertInt(GetDockRGB(sTest.pTheme->GetColour(TC_DockIsland)), ReadWindowRGB(sTest.pWindow, cBounds.GetLeft() + iRadius, cBounds.GetTop() + iRadius));
		AssertInt(uiAround, ReadWindowRGB(sTest.pWindow, cBounds.GetRight() - 1, cBounds.GetBottom() - 1));
		AssertSize(0, sTest.pWindow->GetRedrawMismatches());

		pExplorerGroup = NULL;
		pExplorerPage = NULL;
		pPageDraw = NULL;
		pFound = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A pane whose default place is beside another's group goes there, and to
// the other's own place while that is hidden.  Resetting the layout puts it
// back beside it.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingBesidePane(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		SDockPlace				sPlace;
		Ptr<CDockPane>			pMaterials;
		CInt32Rect				cExplorer;
		CInt32Rect				cMaterials;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		sPlace.BesidePane("Explorer", DS_Bottom, 180);
		pMaterials = sTest.pManager->AddPane("Materials", "Materials", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		sTest.pWindow->Layout();
		AssertTrue(pMaterials->GetState() == DPS_Docked);
		AssertTrue(pMaterials->GetGroup() != sTest.pExplorer->GetGroup());
		sTest.pExplorer->GetGroup()->GetActualBounds(&cExplorer);
		pMaterials->GetGroup()->GetActualBounds(&cMaterials);
		AssertInt(cExplorer.GetLeft(), cMaterials.GetLeft());
		AssertInt(200, cMaterials.GetWidth());
		AssertInt(180, cMaterials.GetHeight());
		AssertInt(cExplorer.GetTop() + cExplorer.GetHeight() + sTest.pTheme->GetMetric(TM_DockSashSize), cMaterials.GetTop());

		//Where the other would be, with it hidden.
		sTest.pManager->Hide(sTest.pExplorer);
		sTest.pManager->Hide(pMaterials);
		pMaterials->ClearRestore();
		sTest.pManager->Show(pMaterials);
		sTest.pWindow->Layout();
		pMaterials->GetGroup()->GetActualBounds(&cMaterials);
		AssertInt(cExplorer.GetLeft(), cMaterials.GetLeft());
		AssertInt(200, cMaterials.GetWidth());

		sTest.pManager->ResetLayout();
		sTest.pWindow->Layout();
		pMaterials->GetGroup()->GetActualBounds(&cMaterials);
		AssertInt(180, cMaterials.GetHeight());
		AssertInt(200, cMaterials.GetWidth());

		pMaterials = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The explorer over the materials, iHeight high, beside the well.
//
//////////////////////////////////////////////////////////////////////////
static void AssertDockingStacked(SDockTest* psTest, Ptr<CDockPane> pMaterials, int32 iHeight)
{
	CInt32Rect	cExplorer;
	CInt32Rect	cMaterials;

	psTest->pWindow->Layout();
	AssertTrue(psTest->pExplorer->GetState() == DPS_Docked);
	AssertTrue(pMaterials->GetState() == DPS_Docked);
	AssertTrue(pMaterials->GetGroup() != psTest->pExplorer->GetGroup());
	psTest->pExplorer->GetGroup()->GetActualBounds(&cExplorer);
	pMaterials->GetGroup()->GetActualBounds(&cMaterials);
	AssertInt(cExplorer.GetLeft(), cMaterials.GetLeft());
	AssertInt(200, cExplorer.GetWidth());
	AssertInt(200, cMaterials.GetWidth());
	AssertInt(iHeight, cMaterials.GetHeight());
	AssertInt(cExplorer.GetTop() + cExplorer.GetHeight() + psTest->pTheme->GetMetric(TM_DockSashSize), cMaterials.GetTop());
}


//////////////////////////////////////////////////////////////////////////
//
// Two panes one over the other, both hidden and shown again, in each order,
// before the first layout, after it and through a layout file: they're as
// they were.  So is one beside a group of which only the pane it remembers
// is hidden.
//
//////////////////////////////////////////////////////////////////////////
void TestDockingBothHidden(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SDockTest				sTest;
		SDockPlace				sPlace;
		Ptr<CDockPane>			pMaterials;
		Ptr<CDockPane>			pLibrary;
		Ptr<CDockPane>			apPanes[2];
		size					i;

		pNativeFactory = SDockTest::NewFactory();
		sTest.Init(&pNativeFactory);
		sPlace.BesidePane("Explorer", DS_Bottom, 180);
		pMaterials = sTest.pManager->AddPane("Materials", "Materials", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		apPanes[0] = sTest.pExplorer;
		apPanes[1] = pMaterials;
		for (i = 0; i < 8; i++)
		{
			sTest.pManager->Hide(apPanes[i & 1]);
			sTest.pManager->Hide(apPanes[1 - (i & 1)]);
			if (i >= 4)
			{
				sTest.pWindow->Layout();
				AssertTrue(sTest.pManager->SaveLayout("Output" _FS_ "BothHidden.xml"));
				sTest.pManager->ResetLayout();
				AssertTrue(sTest.pManager->LoadLayout("Output" _FS_ "BothHidden.xml"));
			}
			sTest.pManager->Show(apPanes[(i >> 1) & 1]);
			sTest.pManager->Show(apPanes[1 - ((i >> 1) & 1)]);
			AssertDockingStacked(&sTest, pMaterials, 180);
		}

		//The pane remembered is hidden, and another of its group isn't.
		sPlace.WithPane("Materials");
		pLibrary = sTest.pManager->AddPane("Library", "Library", NULL, CreateTabbedPage(sTest.pWindow), DPK_Tool, &sPlace);
		sTest.pManager->Hide(sTest.pExplorer);
		sTest.pManager->Hide(pMaterials);
		sTest.pManager->Show(sTest.pExplorer);
		AssertTrue(sTest.pExplorer->GetGroup() != pLibrary->GetGroup());
		sTest.pManager->Show(pMaterials);
		AssertTrue(pMaterials->GetGroup() == pLibrary->GetGroup());
		AssertDockingStacked(&sTest, pMaterials, 180);

		apPanes[0] = NULL;
		apPanes[1] = NULL;
		pLibrary = NULL;
		pMaterials = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDocking(void)
{
	BeginTests();
	ObjectsInit();

	TestDockingTabbedContainer();
	TestDockingDefaults();
	TestDockingBesidePane();
	TestDockingBothHidden();
	TestDockingHideFloatAutoHide();
	TestDockingHiddenKeepsState();
	TestDockingPaneVisible();
	TestDockingHiddenGroupShownApart();
	TestDockingDrag();
	TestDockingToolsNotInWell();
	TestDockingDragSmall();
	TestDockingDragOnHeader();
	TestDockingNarrowToolTabs();
	TestDockingSplitsMerged();
	TestDockingTitlesAndColours();
	TestDockingKeys();
	TestDockingCloseMultiple();
	TestDockingMenus();
	TestDockingDocumentMenuItems();
	TestDockingBehaviour();
	TestDockingScreen();
	TestDockingDialogOverFloating();
	TestDockingMoveToWindow();
	TestDockingContextMenuFloating();
	TestDockingLayoutFile();
	TestDockingLayoutFileAreaEdge();
	TestDockingFloatingInput();
	TestDockingFloatGroupBack();
	TestDockingLocked();
	TestDockingIslands();
	ValidateLabelObjects();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

