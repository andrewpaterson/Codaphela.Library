#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/CornerContainer.h"
#include "WindowLib/CornerPane.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/Window.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestMenu.h"


#define TEST_CORNERS_WIDTH		600
#define TEST_CORNERS_HEIGHT		400


//Counts what a corner container and its panes say.
class CTestCornerListener
{
public:
	int		miMoved;
	int		miResizing;
	int		miResized;
	int		miClosed;

	void Moved(CCornerContainer* pcCorners)
	{
		miMoved++;
	}
	void Resizing(CCornerPane* pcPane)
	{
		miResizing++;
	}
	void Resized(CCornerPane* pcPane)
	{
		miResized++;
	}
	void Closed(CCornerPane* pcPane)
	{
		miClosed++;
	}
};


//A window 600 by 400 with a pane 200 by 150 at the bottom right, and one 120 by 100 at the top left that can be closed.
struct SCornerTest
{
	Ptr<CWindow>				pWindow;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CCornerContainer>		pCorners;
	Ptr<CCanvas>				pMain;
	Ptr<CCornerPane>			pMap;
	Ptr<CCornerPane>			pNotes;
	CTestCornerListener			cListener;
	int32						iMargin;

	Ptr<CCanvas>	MakeCanvas(int32 iRed);
	void			Init(CWinRefWindowFactory* pcFactory);
	void			Kill(void);
	void			Press(int32 x, int32 y);
	void			Move(int32 x, int32 y);
	void			Release(void);
	void			AssertBounds(Ptr<CComponent> pComponent, int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCanvas> SCornerTest::MakeCanvas(int32 iRed)
{
	Ptr<CCanvas>	pCanvas;

	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint32)iRed, (uint32)80, (uint32)120, (uint32)255)));
	pCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
	pCanvas->SetCanGetFocus(true);
	return pCanvas;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCornerTest::Init(CWinRefWindowFactory* pcFactory)
{
	CPointer	pNull;

	cListener.miMoved = 0;
	cListener.miResizing = 0;
	cListener.miResized = 0;
	cListener.miClosed = 0;
	pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
	pWindow = OTMallocHeldByRoot<CWindow>("Corner Window", pcFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pTheme = CJewelTheme::CreateDarkTheme(pWindow, GenerateMenuFont(pWindow));
	iMargin = pTheme->GetMetric(TM_DockIslandMargin);
	pMain = MakeCanvas(10);
	pCorners = OTMalloc<CCornerContainer>(pWindow, pTheme, pMain);
	pWindow->SetContainer(pCorners);
	pMap = OTMalloc<CCornerPane>(pWindow, pTheme, "Map", MakeCanvas(60), false);
	pMap->SetSize(200, 150);
	pNotes = OTMalloc<CCornerPane>(pWindow, pTheme, "Notes", MakeCanvas(110), true);
	pNotes->SetSize(120, 100);
	AssertTrue(pCorners->AddPane(pMap, CRN_BottomRight));
	AssertTrue(pCorners->AddPane(pNotes, CRN_TopLeft));
	pCorners->GetMovedEvent()->Add(&cListener, &CTestCornerListener::Moved);
	pMap->GetResizingEvent()->Add(&cListener, &CTestCornerListener::Resizing);
	pMap->GetResizedEvent()->Add(&cListener, &CTestCornerListener::Resized);
	pNotes->GetClosedEvent()->Add(&cListener, &CTestCornerListener::Closed);
	pWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCornerTest::Kill(void)
{
	pNotes = NULL;
	pMap = NULL;
	pMain = NULL;
	pCorners = NULL;
	pTheme = NULL;
	ORoot()->Remove(pWindow);
	pWindow = NULL;
	pTick = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCornerTest::Press(int32 x, int32 y)
{
	pWindow->PointerMoved(x, y);
	pWindow->InputCommand(CIC_ActivateComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCornerTest::Move(int32 x, int32 y)
{
	pWindow->PointerMoved(x, y);
	pWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCornerTest::Release(void)
{
	pWindow->InputCommand(CIC_ExecuteComponent, true);
	pWindow->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SCornerTest::AssertBounds(Ptr<CComponent> pComponent, int32 iLeft, int32 iTop, int32 iWidth, int32 iHeight)
{
	AssertInt(iLeft, pComponent->GetPosition().x);
	AssertInt(iTop, pComponent->GetPosition().y);
	AssertInt(iWidth, pComponent->GetActualSize().x);
	AssertInt(iHeight, pComponent->GetActualSize().y);
}


//////////////////////////////////////////////////////////////////////////
//
// The main component fills the window whatever's over it.  The panes are a
// margin from their corners at their own sizes, and are found under the
// pointer before it.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerPlaces(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest		sTest;
		int32			iBorder;
		int32			iTitle;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		iBorder = sTest.pTheme->GetMetric(TM_DockFrameBorder);
		iTitle = sTest.pTheme->GetMetric(TM_DockTitleBarHeight);

		sTest.AssertBounds(sTest.pMain, 0, 0, 600, 400);
		sTest.AssertBounds(sTest.pMap, 600 - sTest.iMargin - 200, 400 - sTest.iMargin - 150, 200, 150);
		sTest.AssertBounds(sTest.pNotes, sTest.iMargin, sTest.iMargin, 120, 100);
		sTest.AssertBounds(sTest.pMap->GetContent(), 600 - sTest.iMargin - 200 + iBorder, 400 - sTest.iMargin - 150 + iBorder + iTitle, 200 - iBorder * 2, 150 - iBorder * 2 - iTitle);
		AssertTrue(sTest.pCorners->FindComponentAt(500, 340) == sTest.pMap->GetContent());
		AssertTrue(sTest.pCorners->FindComponentAt(300, 200) == sTest.pMain);
		AssertTrue(sTest.pCorners->GetPane(CRN_TopRight).IsNull());

		//As large as its content needs, and never less than its minimum.
		sTest.pMap->SetContentSize(180, 90);
		sTest.pWindow->Layout();
		AssertInt(180, sTest.pMap->GetContent()->GetActualSize().x);
		AssertInt(90, sTest.pMap->GetContent()->GetActualSize().y);
		sTest.pMap->SetSize(5, 5);
		AssertInt(CORNER_PANE_MINIMUM, sTest.pMap->GetSize().x);
		sTest.pMap->SetMinimumSize(130, 110);
		AssertInt(130, sTest.pMap->GetSize().x);
		AssertInt(110, sTest.pMap->GetSize().y);

		//Larger than the window it's cut to it, but keeps its size.
		sTest.pMap->SetSize(5000, 150);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pMap, sTest.iMargin, 400 - sTest.iMargin - 150, 600 - sTest.iMargin * 2, 150);
		AssertInt(5000, sTest.pMap->GetSize().x);
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Pulled by its title bar a pane follows the pointer, but stays inside, and
// goes to the corner of the quarter it's let go in, or changes places with one
// that it's let go in the middle of.  Escape puts it back.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerDrag(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest		sTest;
		int32			iLeft;
		int32			iTop;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		iLeft = 600 - sTest.iMargin - 200;
		iTop = 400 - sTest.iMargin - 150;

		//A nudge isn't a drag.
		sTest.Press(iLeft + 50, iTop + 10);
		sTest.Move(iLeft + 48, iTop + 10);
		AssertFalse(sTest.pCorners->IsDragging());

		//Held where it was grabbed (from where the drag was noticed), and where it would go changes with the quarter.
		sTest.Move(iLeft + 30, iTop + 10);
		AssertTrue(sTest.pCorners->IsDragging());
		AssertInt(CRN_BottomRight, sTest.pCorners->GetTarget());
		sTest.Move(iLeft - 70, iTop - 90);
		sTest.AssertBounds(sTest.pMap, iLeft - 100, iTop - 100, 200, 150);
		AssertInt(CRN_TopRight, sTest.pCorners->GetTarget());
		sTest.Move(-50, 390);
		sTest.AssertBounds(sTest.pMap, 0, 400 - 150, 200, 150);
		AssertInt(CRN_BottomLeft, sTest.pCorners->GetTarget());
		AssertInt(0, sTest.cListener.miMoved);
		sTest.Release();
		AssertFalse(sTest.pCorners->IsDragging());
		AssertInt(1, sTest.cListener.miMoved);
		AssertInt(CRN_BottomLeft, sTest.pMap->GetCorner());
		AssertTrue(sTest.pCorners->GetPane(CRN_BottomRight).IsNull());
		sTest.AssertBounds(sTest.pMap, sTest.iMargin, iTop, 200, 150);
		AssertTrue(sTest.pWindow->GetFocus()->GetFocussedComponent()->IsWithin(sTest.pCorners));  //So the keys still reach it.

		//Onto the middle of the one at the top left.
		sTest.Press(sTest.iMargin + 50, iTop + 10);
		sTest.Move(sTest.iMargin + 50, iTop - 10);
		sTest.Move(65, 60);
		sTest.Release();
		AssertInt(2, sTest.cListener.miMoved);
		sTest.AssertBounds(sTest.pMap, sTest.iMargin, sTest.iMargin, 200, 150);
		sTest.AssertBounds(sTest.pNotes, sTest.iMargin, 400 - sTest.iMargin - 100, 120, 100);

		//Escape, and then the button's let go.
		sTest.Press(sTest.iMargin + 50, sTest.iMargin + 10);
		sTest.Move(sTest.iMargin + 80, sTest.iMargin + 10);
		sTest.Move(500, 350);
		AssertInt(CRN_BottomRight, sTest.pCorners->GetTarget());
		sTest.pWindow->InputCommand(CIC_ClearSelection, true);
		sTest.pWindow->Layout();
		AssertFalse(sTest.pCorners->IsDragging());
		sTest.AssertBounds(sTest.pMap, sTest.iMargin, sTest.iMargin, 200, 150);
		sTest.Release();
		AssertInt(2, sTest.cListener.miMoved);
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Its two sides away from its corner resize it, and where they meet both
// ways at once.  In another corner they're the other two.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerResize(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest		sTest;
		int32			iLeft;
		int32			iTop;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		iLeft = 600 - sTest.iMargin - 200;
		iTop = 400 - sTest.iMargin - 150;

		sTest.Press(iLeft + 1, iTop + 80);
		sTest.Move(iLeft - 29, iTop + 60);
		sTest.AssertBounds(sTest.pMap, iLeft - 30, iTop, 230, 150);
		AssertInt(1, sTest.cListener.miResizing);
		AssertInt(0, sTest.cListener.miResized);
		sTest.Release();
		AssertInt(1, sTest.cListener.miResized);

		//Where they meet, along either arm.
		sTest.Press(iLeft - 30 + 12, iTop + 1);
		sTest.Move(iLeft - 30 + 42, iTop + 1 - 20);
		sTest.AssertBounds(sTest.pMap, iLeft, iTop - 20, 200, 170);
		sTest.Release();
		sTest.Press(iLeft + 1, iTop - 20 + 12);
		sTest.Move(iLeft + 1, iTop + 12);
		sTest.AssertBounds(sTest.pMap, iLeft, iTop, 200, 150);
		sTest.Release();

		//To no less than its minimum and no more than there's room for.
		sTest.Press(iLeft + 1, iTop + 80);
		sTest.Move(599, iTop + 80);
		AssertInt(CORNER_PANE_MINIMUM, sTest.pMap->GetActualSize().x);
		sTest.Move(-400, iTop + 80);
		AssertInt(600 - sTest.iMargin * 2, sTest.pMap->GetActualSize().x);
		AssertInt(600 - sTest.iMargin * 2, sTest.pMap->GetSize().x);
		sTest.Release();

		//At the top left it's the right and the bottom.
		sTest.pMap->SetSize(200, 150);
		sTest.pCorners->SwapPanes(sTest.pMap, sTest.pNotes);
		sTest.pWindow->Layout();
		AssertTrue(sTest.pMap->GetEdge(DOCK_EDGE_LEFT).IsNull());
		sTest.Press(sTest.iMargin + 199, sTest.iMargin + 149);
		sTest.Move(sTest.iMargin + 249, sTest.iMargin + 169);
		sTest.AssertBounds(sTest.pMap, sTest.iMargin, sTest.iMargin, 250, 170);
		sTest.Release();
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Let go on a third of another pane a pane goes beside it on that side, and
// away from any to the end of the row in that corner.  One that's hidden
// keeps its place there but takes no room.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerRows(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest			sTest;
		Ptr<CCornerPane>	pThird;
		int32				m;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		m = sTest.iMargin;

		//On the right third of the one at the top left.
		sTest.Press(600 - m - 150, 400 - m - 140);
		sTest.Move(600 - m - 180, 400 - m - 140);
		sTest.Move(m + 110, 60);
		AssertInt(CRN_TopLeft, sTest.pCorners->GetTarget());
		sTest.AssertBounds(sTest.pNotes, m, m, 120, 100);
		sTest.Release();
		AssertInt(1, sTest.cListener.miMoved);
		sTest.AssertBounds(sTest.pNotes, m, m, 120, 100);
		sTest.AssertBounds(sTest.pMap, m * 2 + 120, m, 200, 150);
		AssertTrue(sTest.pCorners->GetPane(CRN_TopLeft, 0) == sTest.pNotes);
		AssertTrue(sTest.pCorners->GetPane(CRN_TopLeft, 1) == sTest.pMap);
		AssertTrue(sTest.pCorners->GetPane(CRN_TopLeft, 2).IsNull());

		//And then on its left third.
		sTest.Press(m * 2 + 120 + 100, m + 10);
		sTest.Move(m * 2 + 120 + 70, m + 10);
		sTest.Move(m + 10, 60);
		sTest.Release();
		AssertInt(2, sTest.cListener.miMoved);
		sTest.AssertBounds(sTest.pMap, m, m, 200, 150);
		sTest.AssertBounds(sTest.pNotes, m * 2 + 200, m, 120, 100);

		//Let go where it was, it hasn't moved.
		sTest.Press(m + 100, m + 10);
		sTest.Move(m + 130, m + 10);
		sTest.Move(m + 120, m + 90);
		sTest.Release();
		AssertInt(2, sTest.cListener.miMoved);

		//The edge of the first pushes the second along.
		sTest.Press(m + 199, m + 80);
		sTest.Move(m + 229, m + 80);
		sTest.AssertBounds(sTest.pNotes, m * 2 + 230, m, 120, 100);
		sTest.Release();
		sTest.pMap->SetSize(200, 150);

		//On the right a row goes to the left, and the third's added at its end.
		pThird = OTMalloc<CCornerPane>(sTest.pWindow, sTest.pTheme, "Third", sTest.MakeCanvas(160), false);
		pThird->SetSize(130, 100);
		sTest.pCorners->MovePane(sTest.pNotes, CRN_BottomRight);
		AssertTrue(sTest.pCorners->AddPane(pThird, CRN_BottomRight));
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pNotes, 600 - m - 120, 400 - m - 100, 120, 100);
		sTest.AssertBounds(pThird, 600 - m * 2 - 120 - 130, 400 - m - 100, 130, 100);
		sTest.pCorners->MovePaneBeside(sTest.pMap, sTest.pNotes, false);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pMap, 600 - m * 2 - 120 - 200, 400 - m - 150, 200, 150);
		sTest.AssertBounds(pThird, 600 - m * 3 - 120 - 200 - 130, 400 - m - 100, 130, 100);
		sTest.pCorners->MovePaneBeside(sTest.pMap, sTest.pNotes, true);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pMap, 600 - m - 200, 400 - m - 150, 200, 150);
		sTest.pCorners->SwapPanes(sTest.pMap, pThird);
		sTest.pWindow->Layout();
		sTest.AssertBounds(pThird, 600 - m - 130, 400 - m - 100, 130, 100);
		sTest.AssertBounds(sTest.pMap, 600 - m * 3 - 130 - 120 - 200, 400 - m - 150, 200, 150);

		//Hidden, the others close up, and it's back between them when it's shown.
		sTest.pNotes->SetShown(false);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pMap, 600 - m * 2 - 130 - 200, 400 - m - 150, 200, 150);
		sTest.pNotes->SetShown(true);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pNotes, 600 - m * 2 - 130 - 120, 400 - m - 100, 120, 100);

		//One put in a corner where another's hidden isn't pushed along when that's shown.
		sTest.pNotes->SetShown(false);
		sTest.pCorners->MovePane(sTest.pNotes, CRN_TopLeft);
		sTest.pCorners->MovePane(sTest.pMap, CRN_TopLeft);
		sTest.pNotes->SetShown(true);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pMap, m, m, 200, 150);
		sTest.AssertBounds(sTest.pNotes, m * 2 + 200, m, 120, 100);
		pThird = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Those that share their height do along the top and along the bottom, and one
// that's moved from one to the other gets what's there, as its preview has.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerHeights(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest			sTest;
		Ptr<CCornerPane>	pThird;
		Ptr<CCornerPane>	pOwn;
		int32				m;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		m = sTest.iMargin;
		pThird = OTMalloc<CCornerPane>(sTest.pWindow, sTest.pTheme, "Third", sTest.MakeCanvas(160), false);
		pThird->SetSize(110, 150);
		pOwn = OTMalloc<CCornerPane>(sTest.pWindow, sTest.pTheme, "Own", sTest.MakeCanvas(200), false);
		pOwn->SetSize(110, 120);
		AssertTrue(sTest.pCorners->AddPane(pThird, CRN_BottomLeft));
		AssertTrue(sTest.pCorners->AddPane(pOwn, CRN_BottomLeft));
		AssertFalse(sTest.pMap->SharesHeight());
		sTest.pMap->SetSharesHeight(true);
		sTest.pNotes->SetSharesHeight(true);
		pThird->SetSharesHeight(true);
		sTest.pWindow->Layout();

		//Dragging the bottom right's top edge changes the bottom left's, but not the top's nor one that has its own.
		sTest.Press(600 - m - 100, 400 - m - 149);
		sTest.Move(600 - m - 100, 400 - m - 179);
		sTest.AssertBounds(sTest.pMap, 600 - m - 200, 400 - m - 180, 200, 180);
		sTest.AssertBounds(pThird, m, 400 - m - 180, 110, 180);
		sTest.AssertBounds(pOwn, m * 2 + 110, 400 - m - 120, 110, 120);
		sTest.AssertBounds(sTest.pNotes, m, m, 120, 100);
		sTest.Release();

		//Nor does dragging the top's bottom edge change the bottom's.
		sTest.Press(m + 60, m + 99);
		sTest.Move(m + 60, m + 129);
		sTest.Release();
		sTest.AssertBounds(sTest.pNotes, m, m, 120, 130);
		sTest.AssertBounds(sTest.pMap, 600 - m - 200, 400 - m - 180, 200, 180);

		//Dragged to the top it would have the top's height, and has it once it's let go.
		sTest.Press(600 - m - 150, 400 - m - 170);
		sTest.Move(600 - m - 150, 100);
		AssertInt(CRN_TopRight, sTest.pCorners->GetTarget());
		sTest.AssertBounds(sTest.pCorners->GetPreview(), 600 - m - 200, m, 200, 130);
		sTest.Release();
		sTest.AssertBounds(sTest.pMap, 600 - m - 200, m, 200, 130);
		sTest.AssertBounds(pThird, m, 400 - m - 180, 110, 180);

		//Each takes the other's when they change places, though it's the only one there.
		sTest.pCorners->MovePane(sTest.pMap, CRN_TopLeft);
		sTest.pCorners->MovePane(sTest.pNotes, CRN_TopLeft);
		sTest.pCorners->SwapPanes(pThird, sTest.pMap);
		sTest.pWindow->Layout();
		AssertInt(130, pThird->GetSize().y);
		AssertInt(130, sTest.pNotes->GetSize().y);
		AssertInt(180, sTest.pMap->GetSize().y);

		//Where none is it keeps its own, and one that's hidden is resized with the rest.
		sTest.pCorners->MovePane(sTest.pMap, CRN_TopRight);
		AssertInt(130, sTest.pMap->GetSize().y);
		sTest.pNotes->SetShown(false);
		sTest.pCorners->MovePane(sTest.pMap, CRN_BottomRight);
		AssertInt(130, sTest.pMap->GetSize().y);
		sTest.pCorners->MovePane(pThird, CRN_TopLeft);
		sTest.pWindow->Layout();
		sTest.Press(m + 50, m + 129);
		sTest.Move(m + 50, m + 149);
		sTest.Release();
		AssertInt(150, pThird->GetSize().y);
		AssertInt(150, sTest.pNotes->GetSize().y);
		AssertInt(130, sTest.pMap->GetSize().y);
		AssertInt(120, pOwn->GetSize().y);
		pOwn = NULL;
		pThird = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows from both corners of an edge never overlap: the widest are cut
// first, and have their own size back when there's room.  An edge resizes a
// pane only as far as the others leave room for.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerNarrow(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest		sTest;
		int32			iRoom;
		int32			m;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		m = sTest.iMargin;
		iRoom = 600 - m * 3;

		sTest.pCorners->MovePane(sTest.pNotes, CRN_BottomLeft);
		sTest.pMap->SetSize(550, 150);
		sTest.pWindow->Layout();
		AssertInt(120, sTest.pNotes->GetActualSize().x);
		sTest.AssertBounds(sTest.pMap, m * 2 + 120, 400 - m - 150, iRoom - 120, 150);
		AssertInt(550, sTest.pMap->GetSize().x);

		sTest.pNotes->SetSize(400, 100);
		sTest.pWindow->Layout();
		AssertInt(iRoom / 2, sTest.pNotes->GetActualSize().x);
		AssertInt(iRoom / 2, sTest.pMap->GetActualSize().x);

		sTest.pNotes->SetSize(120, 100);
		sTest.pMap->SetSize(200, 150);
		sTest.pWindow->Layout();
		sTest.Press(600 - m - 199, 400 - m - 70);
		sTest.Move(3, 400 - m - 70);
		AssertInt(iRoom - 120, sTest.pMap->GetSize().x);
		AssertInt(120, sTest.pNotes->GetActualSize().x);
		sTest.Release();
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Its close cross hides a pane, which leaves nothing for the pointer to find,
// and it's as it was when it's shown again.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerClose(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest				sTest;
		Ptr<CIconComponent>		pCross;
		SInt32Vec2				sCross;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);

		pCross = sTest.pNotes->GetTitleBar()->GetButton(DTB_Close);
		sCross = pCross->GetPosition();
		sTest.Press(sCross.x + 5, sCross.y + 5);
		sTest.Release();
		AssertInt(1, sTest.cListener.miClosed);
		AssertFalse(sTest.pNotes->IsShown());
		AssertTrue(sTest.pCorners->FindComponentAt(sCross.x + 5, sCross.y + 5) == sTest.pMain);
		AssertTrue(sTest.pCorners->GetPane(CRN_TopLeft) == sTest.pNotes);

		sTest.pNotes->SetShown(true);
		sTest.pWindow->Layout();
		sTest.AssertBounds(sTest.pNotes, sTest.iMargin, sTest.iMargin, 120, 100);
		AssertInt(1, sTest.cListener.miClosed);
		pCross = NULL;
		sTest.Kill();
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Drawing only what changed as a pane's dragged over another, dropped,
// resized and hidden is the same as drawing it all.
//
//////////////////////////////////////////////////////////////////////////
void TestCornerContainerRedraw(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		SCornerTest		sTest;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_CORNERS_WIDTH, TEST_CORNERS_HEIGHT, (char*)NULL);
		sTest.Init(&pNativeFactory);
		sTest.pWindow->SetPartialRedraw(true);
		sTest.pWindow->SetVerifyRedraw(true);
		sTest.pWindow->Paint();
		sTest.Press(450, 400 - sTest.iMargin - 150 + 10);
		sTest.Move(420, 230);
		sTest.pWindow->Paint();
		sTest.Move(90, 60);
		sTest.pWindow->Paint();
		sTest.Release();
		sTest.pWindow->Paint();
		sTest.pNotes->SetSize(150, 110);
		sTest.pWindow->Paint();
		sTest.pMap->SetSize(260, 180);
		sTest.pWindow->Paint();
		sTest.pMap->SetShown(false);
		sTest.pWindow->Paint();
		AssertSize(0, sTest.pWindow->GetRedrawMismatches());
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
void TestCornerContainer(void)
{
	BeginTests();
	ObjectsInit();

	TestCornerContainerPlaces();
	TestCornerContainerDrag();
	TestCornerContainerResize();
	TestCornerContainerRows();
	TestCornerContainerHeights();
	TestCornerContainerNarrow();
	TestCornerContainerClose();
	TestCornerContainerRedraw();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

