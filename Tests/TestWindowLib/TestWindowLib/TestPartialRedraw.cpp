#include <stdio.h>
#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/WindowTheme.h"
#include "WindowLib/DamageArea.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/JewelTheme.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "WinRefLib/WinRefWindow.h"
#include "WindowLib/RoundedBoxCanvasDraw.h"
#include "WindowLib/TextArea.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertGeometric.h"
#include "BoxFillCanvasDraw.h"
#include "PatternCanvasDraw.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestMenu.h"
#include "TestLabel.h"
#include "TestScrollPane.h"


//////////////////////////////////////////////////////////////////////////
//
// A rectangle, right and bottom exclusive.
//
//////////////////////////////////////////////////////////////////////////
static CInt32Rect* SetRect(CInt32Rect* pcRect, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	pcRect->Init(iLeft, iTop, iRight, iBottom);
	return pcRect;
}


//////////////////////////////////////////////////////////////////////////
//
// Rectangles inside one already there add nothing, one covering others
// replaces them, more than the most kept merge into their bounds.
//
//////////////////////////////////////////////////////////////////////////
void TestDamageArea(void)
{
	CDamageArea	cDamage;
	CInt32Rect	cRect;
	CInt32Rect	cBounds;
	int32		i;

	cDamage.Init();
	AssertTrue(cDamage.IsEmpty());
	AssertFalse(cDamage.IsAll());

	//Empty rectangles add nothing.
	cDamage.Add(SetRect(&cRect, 5, 5, 5, 10));
	cDamage.Add(SetRect(&cRect, 5, 5, 10, 5));
	AssertTrue(cDamage.IsEmpty());

	cDamage.Add(SetRect(&cRect, 0, 0, 10, 10));
	cDamage.Add(SetRect(&cRect, 2, 2, 8, 8));
	AssertSize(1, cDamage.NumRectangles());
	cDamage.Add(SetRect(&cRect, 20, 0, 30, 10));
	AssertSize(2, cDamage.NumRectangles());
	cDamage.Add(SetRect(&cRect, -5, -5, 15, 15));
	AssertSize(2, cDamage.NumRectangles());
	AssertTrue(cDamage.GetRectangle(1)->Equals(SetRect(&cRect, -5, -5, 15, 15)));

	AssertTrue(cDamage.Intersects(SetRect(&cRect, 14, 14, 16, 16)));
	AssertFalse(cDamage.Intersects(SetRect(&cRect, 15, 0, 20, 10)));
	AssertFalse(cDamage.Intersects(SetRect(&cRect, 0, 0, 0, 0)));

	//Too many merge into their bounds.
	cDamage.Clear();
	for (i = 0; i < DAMAGE_AREA_MAX_RECTANGLES; i++)
	{
		cDamage.Add(SetRect(&cRect, i * 10, 0, i * 10 + 5, 5));
	}
	AssertSize(DAMAGE_AREA_MAX_RECTANGLES, cDamage.NumRectangles());
	cDamage.Add(SetRect(&cRect, 0, 100, 5, 105));
	AssertSize(1, cDamage.NumRectangles());
	cDamage.GetBounds(&cBounds);
	AssertTrue(cBounds.Equals(SetRect(&cRect, 0, 0, (DAMAGE_AREA_MAX_RECTANGLES - 1) * 10 + 5, 105)));

	//All of the window.
	cDamage.AddAll();
	AssertTrue(cDamage.IsAll());
	AssertFalse(cDamage.IsEmpty());
	AssertTrue(cDamage.Intersects(SetRect(&cRect, 1000, 1000, 1001, 1001)));
	cDamage.Add(SetRect(&cRect, 0, 0, 10, 10));
	AssertTrue(cDamage.IsAll());
	cDamage.Clear();
	AssertTrue(cDamage.IsEmpty());

	cDamage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A window of box filled canvases in a grid: two in the first column
// (pFirst over pSecond), one beside them that never moves (pFixed), and a
// scroll pane holding a tall canvas (pScrolled).
//
//////////////////////////////////////////////////////////////////////////
struct SDamageWindow
{
	Ptr<CWindow>				pWindow;
	Ptr<CTickTestRefWindow>		pTick;
	Ptr<CGridContainer>			pGrid;
	Ptr<CCanvas>				pFirst;
	Ptr<CCanvas>				pSecond;
	Ptr<CCanvas>				pFixed;
	Ptr<CScrollPane>			pScrollPane;
	Ptr<CCanvas>				pScrolled;
	Ptr<CCanvas>				pSolid;  //Only made by CreatePartialWindow.
	Ptr<CCanvas>				pRounded;
	SDataTestRefWindow			cData;
};


static Ptr<CCanvas> CreateBoxFill(Ptr<CWindow> pWindow, ARGB32 sColour, int32 iWidth, int32 iHeight)
{
	Ptr<CCanvas>	pCanvas;

	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CBoxFillCanvasDraw>(sColour));
	pCanvas->SetDesiredSize(iWidth, iHeight);
	pCanvas->SetAlignment(CSH_Left, CSV_Top);
	return pCanvas;
}


static void CreateDamageWindow(SDamageWindow* psWindow, CWinRefWindowFactory* pcFactory)
{
	CPointer	pNull;

	psWindow->pTick = OTMalloc<CTickTestRefWindow>(&psWindow->cData, 1);
	psWindow->pWindow = OTMallocHeldByRoot<CWindow>("Damage", pcFactory, psWindow->pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour(0.0f, 0, 0)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

	psWindow->pGrid = OTMalloc<CGridContainer>(psWindow->pWindow);
	psWindow->pWindow->SetContainer(psWindow->pGrid);
	psWindow->pFirst = CreateBoxFill(psWindow->pWindow, Set32BitColour(1.0f, 0, 0), 20, 10);
	psWindow->pSecond = CreateBoxFill(psWindow->pWindow, Set32BitColour(0, 1.0f, 0), 20, 10);
	psWindow->pFixed = CreateBoxFill(psWindow->pWindow, Set32BitColour(0, 0, 1.0f), 16, 16);
	psWindow->pScrollPane = OTMalloc<CScrollPane>(psWindow->pWindow, CreateScrollPaneTheme(CreateScrollBarImages()));
	psWindow->pScrollPane->SetDesiredSize(24, 20);
	psWindow->pScrolled = CreateBoxFill(psWindow->pWindow, Set32BitColour(1.0f, 1.0f, 0), 24, 60);
	psWindow->pScrollPane->SetContent(psWindow->pScrolled);
	psWindow->pGrid->AddComponent(psWindow->pFirst, 0, 0);
	psWindow->pGrid->AddComponent(psWindow->pSecond, 0, 1);
	psWindow->pGrid->AddComponent(psWindow->pFixed, 1, 0);
	psWindow->pGrid->AddComponent(psWindow->pScrollPane, 2, 0);
}


static void KillDamageWindow(SDamageWindow* psWindow)
{
	psWindow->pRounded = NULL;
	psWindow->pSolid = NULL;
	psWindow->pScrolled = NULL;
	psWindow->pScrollPane = NULL;
	psWindow->pFixed = NULL;
	psWindow->pSecond = NULL;
	psWindow->pFirst = NULL;
	psWindow->pGrid = NULL;
	ORoot()->Remove(psWindow->pWindow);
	psWindow->pWindow = NULL;
	psWindow->pTick = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// pCanvas was drawn in pcBefore at the paint before last.  If it is still
// there, it mustn't have been damaged.  pcBefore becomes where it is now.
//
//////////////////////////////////////////////////////////////////////////
static void AssertUndamagedIfStill(CDamageArea* pcDamage, Ptr<CCanvas> pCanvas, CInt32Rect* pcBefore)
{
	CInt32Rect	cNow;

	pCanvas->GetDrawnArea(&cNow);
	if (cNow.Equals(pcBefore))
	{
		AssertFalse(pcDamage->Intersects(&cNow));
	}
	pcBefore->Init(&cNow);
}


//////////////////////////////////////////////////////////////////////////
//
// What a paint finds changed: nothing when nothing did; a canvas's area
// when it is invalidated; the old and new areas of canvases that moved;
// where a canvas was when it is taken out; a scrolled canvas's area; a
// popup's area when it opens and closes; nothing when the mouse moves;
// a canvas drawn every paint at every paint.  Nothing else.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawDamage(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "PartialRedrawDamage";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 48, szDirectory);
	{
		SDamageWindow		sWindow;
		CDamageArea*		pcDamage;
		CInt32Rect			cFirst;
		CInt32Rect			cSecond;
		CInt32Rect			cFixed;
		CInt32Rect			cScrolled;
		CInt32Rect			cArea;
		Ptr<CCanvas>		pPopupContent;
		CPointer			pNull;
		SWindowInputEvent	sMovement;

		CreateDamageWindow(&sWindow, &pFactory);

		//Everything appears at the first paint; nothing has changed at the second.
		sWindow.pWindow->Paint();
		pcDamage = sWindow.pWindow->GetPaintedDamage();
		AssertFalse(pcDamage->IsEmpty());
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->IsEmpty());

		sWindow.pFirst->GetDrawnArea(&cFirst);
		sWindow.pSecond->GetDrawnArea(&cSecond);
		sWindow.pFixed->GetDrawnArea(&cFixed);
		sWindow.pScrolled->GetDrawnArea(&cScrolled);
		AssertInt(20, cFirst.GetWidth());
		AssertInt(10, cFirst.GetHeight());
		AssertInt(20, cSecond.GetWidth());
		AssertTrue(cSecond.GetTop() >= cFirst.GetBottom());
		AssertInt(16, cFixed.GetWidth());
		AssertInt(20, cScrolled.GetHeight());

		//An invalidated canvas.
		sWindow.pFirst->Invalidate();
		sWindow.pWindow->Paint();
		AssertSize(1, pcDamage->NumRectangles());
		AssertTrue(pcDamage->GetRectangle(0)->Equals(&cFirst));

		//The first grows taller than its row, so the second moves down.
		sWindow.pFirst->SetDesiredSize(20, 30);
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cFirst));
		sWindow.pFirst->GetDrawnArea(&cArea);
		AssertInt(30, cArea.GetHeight());
		AssertTrue(pcDamage->Intersects(&cArea));
		AssertTrue(pcDamage->Intersects(&cSecond));
		sWindow.pSecond->GetDrawnArea(&cArea);
		AssertFalse(cArea.Equals(&cSecond));
		AssertTrue(pcDamage->Intersects(&cArea));
		AssertUndamagedIfStill(pcDamage, sWindow.pFixed, &cFixed);
		AssertUndamagedIfStill(pcDamage, sWindow.pScrolled, &cScrolled);

		//The second is taken out.
		sWindow.pSecond->GetDrawnArea(&cSecond);
		AssertTrue(sWindow.pGrid->RemoveComponent(sWindow.pSecond));
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cSecond));
		AssertUndamagedIfStill(pcDamage, sWindow.pFixed, &cFixed);
		sWindow.pSecond->GetDrawnArea(&cArea);
		AssertInt(0, cArea.GetWidth());

		//Scrolled, the canvas shows another part of itself in the same place.
		sWindow.pScrollPane->SetScrollPosition(0, 15);
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cScrolled));
		AssertUndamagedIfStill(pcDamage, sWindow.pFixed, &cFixed);
		AssertUndamagedIfStill(pcDamage, sWindow.pFirst, &cFirst);

		//A popup, where it is while it is open.
		pPopupContent = CreateBoxFill(sWindow.pWindow, Set32BitColour(1.0f, 0, 1.0f), 12, 8);
		sWindow.pWindow->OpenPopup(pPopupContent, SInt32Vec2(40, 30), pNull);
		sWindow.pWindow->Paint();
		pPopupContent->GetDrawnArea(&cArea);
		AssertInt(12, cArea.GetWidth());
		AssertTrue(pcDamage->Intersects(&cArea));
		AssertUndamagedIfStill(pcDamage, sWindow.pFixed, &cFixed);
		AssertTrue(sWindow.pWindow->ClosePopup(pPopupContent));
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cArea));
		AssertUndamagedIfStill(pcDamage, sWindow.pFixed, &cFixed);

		//The mouse moving damages nothing: the pointer is over what it was, and nothing that is drawn changed.  The
		//focus isn't active, so the movement goes no further than the window.
		sWindow.pWindow->Deactivate();
		sWindow.pWindow->Paint();
		memset(&sMovement, 0, sizeof(SWindowInputEvent));
		sMovement.eType = WIET_Delta;
		sMovement.fValue = 3.0f;
		sWindow.pWindow->Input(&sMovement, NULL);
		sWindow.pWindow->PointerMoved(2, 2);
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->IsEmpty());

		//A container's setter that changes nothing that is drawn, here insets it already has, draws nothing again.
		sWindow.pGrid->SetInsets(0, 0, 0, 0);
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->IsEmpty());

		//A canvas drawn every paint is drawn again though nothing changed, and only it.
		sWindow.pFixed->SetDrawnEveryPaint(true);
		AssertTrue(sWindow.pFixed->IsDrawnEveryPaint());
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->Intersects(&cFixed));
		AssertUndamagedIfStill(pcDamage, sWindow.pFirst, &cFirst);
		sWindow.pFixed->SetDrawnEveryPaint(false);
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->IsEmpty());

		//The window invalidated is all of it.
		sWindow.pWindow->Invalidate();
		sWindow.pWindow->Paint();
		AssertTrue(pcDamage->IsAll());

		pPopupContent = NULL;
		KillDamageWindow(&sWindow);
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The damage window redrawing partially and checked against drawing all
// of it, with a solid fill and a transparent rounded box over the grid's
// background too.
//
//////////////////////////////////////////////////////////////////////////
static void CreatePartialWindow(SDamageWindow* psWindow, CWinRefWindowFactory* pcFactory)
{
	SInsets		sInsets;

	CreateDamageWindow(psWindow, pcFactory);
	psWindow->pSolid = OTMalloc<CCanvas>(psWindow->pWindow, OTMalloc<CClearCanvasDraw>(Set32BitColour(0.5f, 0.5f, 0.5f)));
	psWindow->pSolid->SetDesiredSize(12, 12);
	psWindow->pSolid->SetAlignment(CSH_Left, CSV_Top);
	sInsets.Init(1, 1);
	psWindow->pRounded = OTMalloc<CCanvas>(psWindow->pWindow, OTMalloc<CRoundedBoxCanvasDraw>(Set32BitColour(0, 1.0f, 1.0f), 4, &sInsets));
	psWindow->pRounded->SetTransparent(true);
	psWindow->pRounded->SetDesiredSize(14, 14);
	psWindow->pRounded->SetAlignment(CSH_Left, CSV_Top);
	psWindow->pGrid->AddComponent(psWindow->pSolid, 1, 1);
	psWindow->pGrid->AddComponent(psWindow->pRounded, 2, 1);
	psWindow->pWindow->SetPartialRedraw(true);
	psWindow->pWindow->SetVerifyRedraw(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A window drawing only what changed shows exactly what drawing all of it
// would, through invalidations, a canvas growing and moving another, one
// taken out, scrolling and a popup; and only shows what changed.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawMatchesFull(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "PartialRedrawMatches";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 48, szDirectory);
	{
		SDamageWindow			sWindow;
		Ptr<CCanvas>			pPopupContent;
		CWinRefWindow*			pcNative;
		CDamageArea*			pcPresented;
		CInt32Rect				cArea;
		CPointer				pNull;

		CreatePartialWindow(&sWindow, &pFactory);
		pcNative = (CWinRefWindow*)sWindow.pWindow->GetNativeWindow();
		pcPresented = pcNative->GetPresented();

		//The first paint draws all of it.
		sWindow.pWindow->Paint();
		AssertTrue(pcPresented->IsAll());

		//Nothing changed: nothing is drawn or shown.
		pcNative->ClearPresented();
		sWindow.pWindow->Paint();
		AssertTrue(pcPresented->IsEmpty());

		//A canvas changes colour and says so.
		pcNative->ClearPresented();
		((CBoxFillCanvasDraw*)&sWindow.pFirst->GetCanvasDraw())->SetColour(Set32BitColour(1.0f, 0.5f, 0));
		sWindow.pFirst->Invalidate();
		sWindow.pWindow->Paint();
		sWindow.pFirst->GetDrawnArea(&cArea);
		AssertFalse(pcPresented->IsAll());
		AssertTrue(pcPresented->Intersects(&cArea));
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		//The transparent box over the background and a solid fill.
		sWindow.pRounded->Invalidate();
		sWindow.pSolid->Invalidate();
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		//Growing moves the second canvas.
		sWindow.pFirst->SetDesiredSize(20, 30);
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		//Taken out, the background shows where it was.
		AssertTrue(sWindow.pGrid->RemoveComponent(sWindow.pSecond));
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		//Scrolled.
		sWindow.pScrollPane->SetScrollPosition(0, 15);
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());
		sWindow.pScrollPane->SetScrollPosition(0, 3);
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		//A popup over the canvases, opened and closed.
		pPopupContent = CreateBoxFill(sWindow.pWindow, Set32BitColour(1.0f, 0, 1.0f), 30, 20);
		sWindow.pWindow->OpenPopup(pPopupContent, SInt32Vec2(10, 5), pNull);
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());
		AssertTrue(sWindow.pWindow->ClosePopup(pPopupContent));
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		pPopupContent = NULL;
		KillDamageWindow(&sWindow);
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas that changes without being invalidated keeps showing what it
// last drew in a partial paint; checking against drawing all of the
// window finds it, and logs how many pixels differ and where, high in
// the window and at its bottom.
//
//////////////////////////////////////////////////////////////////////////
static void PaintStale(Ptr<CWindow> pWindow, char* szLog, size uiSize)
{
	CMemoryFile		cMemory;
	CFileBasic		cBasicMemory;
	SLogConfig		sLogConfig;

	memset(szLog, 0, uiSize);
	sLogConfig = gcLogger.SetSilent();
	cMemory.Init();
	gcLogger.AddOutput(&cMemory);
	pWindow->Paint();
	gcLogger.RemoveOutput(&cMemory);
	gcLogger.SetConfig(&sLogConfig);

	cMemory.Open(EFM_Read);
	cBasicMemory.Init(&cMemory);
	if (cBasicMemory.Size() > 0)
	{
		cBasicMemory.Read(szLog, ((size)cBasicMemory.Size() < uiSize - 1) ? (size)cBasicMemory.Size() : uiSize - 1, 1);
	}
	cBasicMemory.Close();
	cBasicMemory.Kill();
	cMemory.Kill();
}


static void AssertStaleLogged(CInt32Rect* pcArea, const char* szLog)
{
	char	szExpected[128];

	snprintf(szExpected, sizeof(szExpected), " in %d pixels from [%d, %d] to [%d, %d]", (int)(pcArea->GetWidth() * pcArea->GetHeight()), (int)pcArea->GetLeft(), (int)pcArea->GetTop(), (int)pcArea->GetRight(), (int)pcArea->GetBottom());
	AssertTrue(strstr(szLog, szExpected) != NULL);
}


void TestPartialRedrawVerifyFindsStale(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "PartialRedrawStale";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 48, szDirectory);
	{
		SDamageWindow			sWindow;
		Ptr<CCanvas>			pLow;
		CInt32Rect				cArea;
		CPointer				pNull;
		char					szLog[512];

		CreatePartialWindow(&sWindow, &pFactory);
		sWindow.pWindow->Paint();
		AssertSize(0, sWindow.pWindow->GetRedrawMismatches());

		//The first changes colour without saying so; something else changing makes the window paint.
		((CBoxFillCanvasDraw*)&sWindow.pFirst->GetCanvasDraw())->SetColour(Set32BitColour(1.0f, 0.5f, 0));
		sWindow.pFixed->Invalidate();
		PaintStale(sWindow.pWindow, szLog, sizeof(szLog));
		AssertSize(1, sWindow.pWindow->GetRedrawMismatches());
		sWindow.pFirst->GetDrawnArea(&cArea);
		AssertStaleLogged(&cArea, szLog);

		//Checking drew all of the window, so it is right again.
		sWindow.pFixed->Invalidate();
		sWindow.pWindow->Paint();
		AssertSize(1, sWindow.pWindow->GetRedrawMismatches());

		//The same of one that reaches the bottom of the window.
		pLow = CreateBoxFill(sWindow.pWindow, Set32BitColour(1.0f, 0, 1.0f), 12, 8);
		sWindow.pWindow->OpenPopup(pLow, SInt32Vec2(40, 40), pNull);
		sWindow.pWindow->Paint();
		AssertSize(1, sWindow.pWindow->GetRedrawMismatches());
		((CBoxFillCanvasDraw*)&pLow->GetCanvasDraw())->SetColour(Set32BitColour(0, 1.0f, 0));
		sWindow.pFixed->Invalidate();
		PaintStale(sWindow.pWindow, szLog, sizeof(szLog));
		AssertSize(2, sWindow.pWindow->GetRedrawMismatches());
		pLow->GetDrawnArea(&cArea);
		AssertInt(48, cArea.GetBottom());
		AssertStaleLogged(&cArea, szLog);
		pLow = NULL;

		KillDamageWindow(&sWindow);
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A dialog draws partially, and is verified, as the window it belongs to.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawDialogLikeOwner(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 300, 200, (char*)NULL);
	{
		Ptr<CWindow>		pOwner;
		Ptr<CWindowTheme>	pTheme;
		SDialogLook			sLook;
		Ptr<CDialog>		pFull;
		Ptr<CDialog>		pPartial;
		CPointer			pNull;

		pOwner = OTMallocHeldByRoot<CWindow>("Dialog Owner", &pFactory, pNull, OTMalloc<CClearCanvasDraw>(Set32BitColour(0.0f, 0, 0)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTheme = CJewelTheme::CreateDarkTheme(pOwner, GenerateMenuFont(pOwner));
		sLook.Init(&pTheme, &pTheme->GetFont());

		pFull = OTMallocHeldByRoot<CDialog>(pOwner, &sLook, "Full");
		AssertFalse(pFull->GetWindow()->IsPartialRedraw());

		pOwner->SetPartialRedraw(true);
		pOwner->SetVerifyRedraw(true);
		pPartial = OTMallocHeldByRoot<CDialog>(pOwner, &sLook, "Partial");
		AssertTrue(pPartial->GetWindow()->IsPartialRedraw());
		AssertTrue(pPartial->GetWindow()->IsVerifyRedraw());

		ORoot()->Remove(pPartial);
		ORoot()->Remove(pFull);
		pPartial = NULL;
		pFull = NULL;
		pTheme = NULL;
		ORoot()->Remove(pOwner);
		pOwner = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's pixel at x, y as its bytes.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetWindowPixel(Ptr<CWindow> pWindow, int32 x, int32 y)
{
	Ptr<CImage>	pImage;
	CInt32Rect	cPixel;
	size		uiPixelBytes;
	uint32		uiPixel;

	cPixel.Init(x, y, x + 1, y + 1);
	pImage = pWindow->GetCanvas()->ReadPixels(&cPixel);
	uiPixelBytes = (size)pImage->GetByteSize();
	uiPixel = 0;
	memcpy(&uiPixel, pImage->GetData(), uiPixelBytes < sizeof(uint32) ? uiPixelBytes : sizeof(uint32));
	return uiPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// A window with one 20 by 10 canvas at its top left, filled by pDraw,
// drawing only what changed.  Not checked against drawing all of it: the
// tests change the fill without invalidating all of the canvas.
//
//////////////////////////////////////////////////////////////////////////
static void CreatePartCanvasWindow(SDamageWindow* psWindow, CWinRefWindowFactory* pcFactory, Ptr<CBoxFillCanvasDraw> pDraw, bool bTransparent)
{
	Ptr<CFillContainer>	pFill;

	psWindow->pTick = OTMalloc<CTickTestRefWindow>(&psWindow->cData, 1);
	psWindow->pWindow = OTMallocHeldByRoot<CWindow>("Part", pcFactory, psWindow->pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour(0.0f, 0, 1.0f)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pFill = OTMalloc<CFillContainer>(psWindow->pWindow);
	psWindow->pWindow->SetContainer(pFill);
	psWindow->pFirst = OTMalloc<CCanvas>(psWindow->pWindow, pDraw);
	psWindow->pFirst->SetDesiredSize(20, 10);
	psWindow->pFirst->SetAlignment(CSH_Left, CSV_Top);
	psWindow->pFirst->SetTransparent(bTransparent);
	pFill->AddComponent(psWindow->pFirst);
	psWindow->pWindow->SetPartialRedraw(true);
	psWindow->pWindow->Paint();
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas invalidated in part draws again, and shows again, only that
// part, if its draw can; a draw that can't draws all of it.  A
// transparent canvas's part is cleared before it is drawn, and
// invalidating all of a canvas takes over from its parts.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawCanvasPart(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "PartialRedrawPart";
	ARGB32						sRed;
	ARGB32						sGreen;
	ARGB32						sTranslucent;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	sRed = Set32BitColour(1.0f, 0, 0);
	sGreen = Set32BitColour(0, 1.0f, 0);
	sTranslucent = Set32BitColour(1.0f, 0, 0, 0.5f);

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 40, 20, szDirectory);
	{
		SDamageWindow			sWindow;
		Ptr<CBoxFillCanvasDraw>	pDraw;
		CWinRefWindow*			pcNative;
		CInt32Rect				cLeft;
		CInt32Rect				cPresented;
		uint32					uiRed;
		uint32					uiGreen;
		uint32					uiOverBlue;

		pDraw = OTMalloc<CBoxFillCanvasDraw>(sRed);
		CreatePartCanvasWindow(&sWindow, &pFactory, pDraw, false);
		pcNative = (CWinRefWindow*)sWindow.pWindow->GetNativeWindow();
		uiRed = GetWindowPixel(sWindow.pWindow, 15, 5);

		//The left half draws green again; the right half keeps the red it drew before.
		pDraw->SetColour(sGreen);
		cLeft.Init(0, 0, 10, 10);
		pcNative->ClearPresented();
		sWindow.pFirst->InvalidateArea(&cLeft);
		sWindow.pWindow->Paint();
		uiGreen = GetWindowPixel(sWindow.pWindow, 5, 5);
		AssertTrue(uiGreen != uiRed);
		AssertInt(uiRed, GetWindowPixel(sWindow.pWindow, 15, 5));
		pcNative->GetPresented()->GetBounds(&cPresented);
		AssertTrue(cPresented.Equals(&cLeft));

		//A draw that can't draw part draws all of it.
		pDraw->SetColour(sRed);
		pDraw->SetCanDrawPart(false);
		sWindow.pFirst->InvalidateArea(&cLeft);
		sWindow.pWindow->Paint();
		AssertInt(uiRed, GetWindowPixel(sWindow.pWindow, 5, 5));
		AssertInt(uiRed, GetWindowPixel(sWindow.pWindow, 15, 5));

		//All of it invalidated after part of it: all of it draws.
		pDraw->SetCanDrawPart(true);
		pDraw->SetColour(sGreen);
		sWindow.pFirst->InvalidateArea(&cLeft);
		sWindow.pFirst->Invalidate();
		sWindow.pWindow->Paint();
		AssertInt(uiGreen, GetWindowPixel(sWindow.pWindow, 15, 5));

		pDraw = NULL;
		KillDamageWindow(&sWindow);

		//A translucent fill over the window's blue: the part drawn again is cleared first, or it would be drawn over itself.
		pDraw = OTMalloc<CBoxFillCanvasDraw>(sTranslucent);
		CreatePartCanvasWindow(&sWindow, &pFactory, pDraw, true);
		uiOverBlue = GetWindowPixel(sWindow.pWindow, 5, 5);
		sWindow.pFirst->InvalidateArea(&cLeft);
		sWindow.pWindow->Paint();
		AssertInt(uiOverBlue, GetWindowPixel(sWindow.pWindow, 5, 5));
		AssertInt(uiOverBlue, GetWindowPixel(sWindow.pWindow, 15, 5));

		pDraw = NULL;
		KillDamageWindow(&sWindow);
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A damage window whose first canvas and scrolled one have a pixel each
// of their own (CPatternCanvasDraw), drawn onto the window's canvas or
// into native canvases of theirs and copied.
//
//////////////////////////////////////////////////////////////////////////
static void CreatePatternWindow(SDamageWindow* psWindow, CWinRefWindowFactory* pcFactory, bool bDrawnInWindow)
{
	CreatePartialWindow(psWindow, pcFactory);
	psWindow->pFirst->SetCanvasDraw(OTMalloc<CPatternCanvasDraw>((uint8)40));
	psWindow->pScrolled->SetCanvasDraw(OTMalloc<CPatternCanvasDraw>((uint8)200));
	psWindow->pFirst->SetDrawnInWindow(bDrawnInWindow);
	psWindow->pScrolled->SetDrawnInWindow(bDrawnInWindow);
	psWindow->pFixed->SetDrawnInWindow(bDrawnInWindow);
	psWindow->pWindow->Paint();
}


//////////////////////////////////////////////////////////////////////////
//
// Both windows painted, they show the same, and what each drew of itself
// is what drawing all of it shows.
//
//////////////////////////////////////////////////////////////////////////
static void AssertPaintedSame(SDamageWindow* psInWindow, SDamageWindow* psCopied)
{
	Ptr<CImage>	pInWindow;
	Ptr<CImage>	pCopied;

	psInWindow->pWindow->Paint();
	psCopied->pWindow->Paint();
	AssertSize(0, psInWindow->pWindow->GetRedrawMismatches());
	AssertSize(0, psCopied->pWindow->GetRedrawMismatches());
	pInWindow = psInWindow->pWindow->GetCanvas()->ReadPixels();
	pCopied = psCopied->pWindow->GetCanvas()->ReadPixels();
	AssertTrue(pInWindow->GetByteSize() == pCopied->GetByteSize());
	AssertInt(0, memcmp(pInWindow->GetData(), pCopied->GetData(), (size)pCopied->GetByteSize()));
}


//////////////////////////////////////////////////////////////////////////
//
// Canvases drawn straight onto the window's have no native canvases and
// look as they would with them: as they are first drawn, when all or part
// of them is invalidated, when they grow and move others, scrolled, and
// under a popup that opens and closes without them having changed.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawDrawnInWindow(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 48, (char*)NULL);
	{
		SDamageWindow	asWindows[2];
		Ptr<CCanvas>	apPopups[2];
		CInt32Rect		cPart;
		CPointer		pNull;
		size			i;

		CreatePatternWindow(&asWindows[0], &pFactory, true);
		CreatePatternWindow(&asWindows[1], &pFactory, false);
		AssertPaintedSame(&asWindows[0], &asWindows[1]);
		AssertNull(asWindows[0].pFirst->GetNativeCanvas());
		AssertNull(asWindows[0].pScrolled->GetNativeCanvas());
		AssertNotNull(asWindows[1].pFirst->GetNativeCanvas());
		AssertNotNull(asWindows[1].pScrolled->GetNativeCanvas());

		for (i = 0; i < 2; i++)
		{
			((CPatternCanvasDraw*)&asWindows[i].pFirst->GetCanvasDraw())->SetShade(90);
			asWindows[i].pFirst->Invalidate();
		}
		AssertPaintedSame(&asWindows[0], &asWindows[1]);

		cPart.Init(3, 2, 11, 7);
		for (i = 0; i < 2; i++)
		{
			asWindows[i].pFirst->InvalidateArea(&cPart);
		}
		AssertPaintedSame(&asWindows[0], &asWindows[1]);

		for (i = 0; i < 2; i++)
		{
			asWindows[i].pFirst->SetDesiredSize(20, 30);
		}
		AssertPaintedSame(&asWindows[0], &asWindows[1]);

		for (i = 0; i < 2; i++)
		{
			asWindows[i].pScrollPane->SetScrollPosition(0, 15);
		}
		AssertPaintedSame(&asWindows[0], &asWindows[1]);

		for (i = 0; i < 2; i++)
		{
			apPopups[i] = CreateBoxFill(asWindows[i].pWindow, Set32BitColour(1.0f, 0, 1.0f), 30, 20);
			asWindows[i].pWindow->OpenPopup(apPopups[i], SInt32Vec2(10, 5), pNull);
		}
		AssertPaintedSame(&asWindows[0], &asWindows[1]);
		for (i = 0; i < 2; i++)
		{
			AssertTrue(asWindows[i].pWindow->ClosePopup(apPopups[i]));
		}
		AssertPaintedSame(&asWindows[0], &asWindows[1]);

		//It can be given a native canvas again, and lose it.
		asWindows[0].pFirst->SetDrawnInWindow(false);
		AssertPaintedSame(&asWindows[0], &asWindows[1]);
		AssertNotNull(asWindows[0].pFirst->GetNativeCanvas());
		asWindows[0].pFirst->SetDrawnInWindow(true);
		AssertPaintedSame(&asWindows[0], &asWindows[1]);
		AssertNull(asWindows[0].pFirst->GetNativeCanvas());

		for (i = 0; i < 2; i++)
		{
			apPopups[i] = NULL;
			KillDamageWindow(&asWindows[i]);
		}
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The window's background isn't drawn where a canvas drawn onto the
// window hides all of what's painted, whether that's all of the window or
// part of it.  It is where there's any left, or the canvas is copied.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawBackgroundCovered(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 40, 20, (char*)NULL);
	{
		Ptr<CWindow>			pWindow;
		Ptr<CFillContainer>		pFill;
		Ptr<CCanvas>			pCanvas;
		Ptr<CBoxFillCanvasDraw>	pBackground;
		CInt32Rect				cPart;
		CPointer				pNull;
		int32					iDraws;

		pBackground = OTMalloc<CBoxFillCanvasDraw>(Set32BitColour(0, 0, 1.0f));
		pBackground->SetSolid(true);
		pWindow = OTMallocHeldByRoot<CWindow>("Covered", &pFactory, pNull, pBackground, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pWindow->SetPartialRedraw(true);
		pWindow->SetVerifyRedraw(false);
		pFill = OTMalloc<CFillContainer>(pWindow);
		pWindow->SetContainer(pFill);
		pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CPatternCanvasDraw>((uint8)40));
		pCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
		pCanvas->SetDrawnInWindow(true);
		pFill->AddComponent(pCanvas);

		//All of the window, then part of it.
		pWindow->Paint();
		AssertInt(0, pBackground->NumDraws());
		cPart.Init(4, 4, 12, 9);
		pCanvas->InvalidateArea(&cPart);
		pWindow->Paint();
		AssertInt(0, pBackground->NumDraws());

		//Copied from a native canvas, it isn't sure to be drawn.
		pCanvas->SetDrawnInWindow(false);
		pWindow->Paint();
		iDraws = pBackground->NumDraws();
		AssertTrue(iDraws > 0);

		//Smaller than the window, the background shows round it.
		pCanvas->SetDrawnInWindow(true);
		pCanvas->SetDesiredSize(20, 10);
		pCanvas->SetAlignment(CSH_Left, CSV_Top);
		pWindow->Paint();
		AssertTrue(pBackground->NumDraws() > iDraws);
		AssertTrue(GetWindowPixel(pWindow, 30, 15) != GetWindowPixel(pWindow, 10, 5));

		//Only part of the canvas is painted again, so it hides what there is.
		iDraws = pBackground->NumDraws();
		pCanvas->InvalidateArea(&cPart);
		pWindow->Paint();
		AssertInt(iDraws, pBackground->NumDraws());

		pBackground = NULL;
		pCanvas = NULL;
		pFill = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Asked to be drawn onto the window's canvas, a canvas that's transparent
// or whose draw doesn't keep to a paint clip still has a native canvas:
// it would be drawn over its neighbours, or over itself.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawNotDrawnInWindow(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 40, 20, (char*)NULL);
	{
		SDamageWindow			sWindow;
		Ptr<CBoxFillCanvasDraw>	pDraw;
		CCanvas*				pcWindowCanvas;

		pDraw = OTMalloc<CBoxFillCanvasDraw>(Set32BitColour(1.0f, 0, 0));
		CreatePartCanvasWindow(&sWindow, &pFactory, pDraw, false);
		pcWindowCanvas = sWindow.pWindow->GetPaintCanvas();
		AssertFalse(sWindow.pFirst->IsDrawnInWindow(pcWindowCanvas));
		sWindow.pFirst->SetDrawnInWindow(true);
		AssertTrue(sWindow.pFirst->IsDrawnInWindow(pcWindowCanvas));
		AssertFalse(sWindow.pFirst->IsDrawnInWindow(&sWindow.pFirst));

		pDraw->SetCanDrawPart(false);
		AssertFalse(sWindow.pFirst->IsDrawnInWindow(pcWindowCanvas));
		sWindow.pWindow->Paint();
		AssertNotNull(sWindow.pFirst->GetNativeCanvas());
		pDraw->SetCanDrawPart(true);

		sWindow.pFirst->SetTransparent(true);
		AssertFalse(sWindow.pFirst->IsDrawnInWindow(pcWindowCanvas));
		sWindow.pWindow->Paint();
		AssertNotNull(sWindow.pFirst->GetNativeCanvas());

		pDraw = NULL;
		KillDamageWindow(&sWindow);
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// A text area's selection moved from the keys is drawn by the next
// partial paint (it wasn't drawn until something else was), as are its
// edits, each as drawing all of the window would.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawTextArea(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "PartialRedrawTextArea";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 96, 32, szDirectory);
	{
		Ptr<CWindow>			pWindow;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		Ptr<CFillContainer>		pFill;
		Ptr<CTextArea>			pTextArea;
		SInt32Vec2				sPosition;
		uint32					uiUnselected;

		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pWindow = OTMallocHeldByRoot<CWindow>("Text", &pFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour(0.0f, 0, 0)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pWindow);
		pWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "abc def");
		pTextArea->SetMarkColours(Set32BitColour(1.0f, 0, 0), Set32BitColour(1.0f, 1.0f, 1.0f));
		pFill->AddComponent(pTextArea);
		pWindow->SetPartialRedraw(true);
		pWindow->SetVerifyRedraw(true);

		//As a release build, the window keeps its layout between paints rather than checking it by laying out again.
		pWindow->SetCheckLayoutCache(false);
		pWindow->Paint();

		//Above the glyphs of the first character, in the selection when it is selected.
		sPosition = pTextArea->GetPosition();
		uiUnselected = GetWindowPixel(pWindow, sPosition.x + 1, sPosition.y + 1);

		pTextArea->GetEditing()->SelectRight();
		pTextArea->GetEditing()->SelectRight();
		pWindow->Paint();
		AssertTrue(uiUnselected != GetWindowPixel(pWindow, sPosition.x + 1, sPosition.y + 1));
		AssertSize(0, pWindow->GetRedrawMismatches());

		pTextArea->GetEditing()->ClearSelection();
		pWindow->Paint();
		AssertInt(uiUnselected, GetWindowPixel(pWindow, sPosition.x + 1, sPosition.y + 1));
		AssertSize(0, pWindow->GetRedrawMismatches());

		pTextArea->GetEditing()->SelectDocumentHome();
		pWindow->Paint();
		AssertTrue(uiUnselected != GetWindowPixel(pWindow, sPosition.x + 1, sPosition.y + 1));
		AssertSize(0, pWindow->GetRedrawMismatches());

		//The edit, not from input, narrows the text: the text area is laid out to its new width.
		pTextArea->GetEditing()->Printable('x', true);
		pWindow->Paint();
		AssertInt(uiUnselected, GetWindowPixel(pWindow, pTextArea->GetPosition().x + 1, sPosition.y + 1));
		AssertInt(pTextArea->GetTextSize().x, pTextArea->GetActualSize().x);
		AssertSize(0, pWindow->GetRedrawMismatches());

		pTextArea = NULL;
		pFill = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The rows of pTextArea's line uiLine, in the window.
//
//////////////////////////////////////////////////////////////////////////
static void GetWindowLineBounds(Ptr<CTextArea> pTextArea, size uiLine, CInt32Rect* pcDest)
{
	SInt32Vec2	sPosition;

	AssertTrue(pTextArea->GetLineBounds(uiLine, pcDest));
	sPosition = pTextArea->GetPosition();
	pcDest->Init(pcDest->GetLeft() + sPosition.x, pcDest->GetTop() + sPosition.y, pcDest->GetRight() + sPosition.x, pcDest->GetBottom() + sPosition.y);
}


//////////////////////////////////////////////////////////////////////////
//
// What was shown at the last paint is the rows of lines uiFirst to uiLast
// of pTextArea, across its width, and nothing else; MAX_SIZE for uiLast
// is the rest of the text area that shows.
//
//////////////////////////////////////////////////////////////////////////
static void AssertPresentedLines(Ptr<CWindow> pWindow, Ptr<CTextArea> pTextArea, size uiFirst, size uiLast)
{
	CWinRefWindow*	pcNative;
	CInt32Rect		cPresented;
	CInt32Rect		cFirst;
	CInt32Rect		cLast;

	pcNative = (CWinRefWindow*)pWindow->GetNativeWindow();
	GetWindowLineBounds(pTextArea, uiFirst, &cFirst);
	if (uiLast == MAX_SIZE)
	{
		pTextArea->GetDrawnArea(&cLast);
	}
	else
	{
		GetWindowLineBounds(pTextArea, uiLast, &cLast);
	}
	pcNative->GetPresented()->GetBounds(&cPresented);
	AssertInt(cFirst.GetTop(), cPresented.GetTop());
	AssertInt(cLast.GetBottom(), cPresented.GetBottom());
	AssertSize(0, pWindow->GetRedrawMismatches());
	pcNative->ClearPresented();
}


//////////////////////////////////////////////////////////////////////////
//
// A text area draws again only the rows that changed: an edit, a
// selection, a span or a background on a line draws that line (the last
// line's band goes on to the bottom of the text area); the spans cleared
// and added again as they were draw nothing; a line feed draws the rows
// below it, which moved; typing while the caret blinks off draws only
// the row too.  Each partial paint is as drawing all of the window.
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedrawTextAreaRows(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "PartialRedrawTextAreaRows";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	ObjectsInit();
	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 160, 140, szDirectory);
	{
		Ptr<CWindow>			pWindow;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		Ptr<CFillContainer>		pFill;
		Ptr<CTextArea>			pTextArea;
		CWinRefWindow*			pcNative;
		ARGB32					sRed;
		CInt32Rect				cCaret;
		CInt32Rect				cPresented;

		sRed = Set32BitColour(1.0f, 0, 0);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pWindow = OTMallocHeldByRoot<CWindow>("Rows", &pFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour(0.0f, 0, 0)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pWindow);
		pWindow->SetContainer(pFill);
		pTextArea = OTMalloc<CTextArea>(pWindow, CreateTestTheme(Ptr<CFont>()), ReadLabelFont(), "line0\nline1\nline2\nline3\nline4");
		pTextArea->SetMarkColours(sRed, Set32BitColour(1.0f, 1.0f, 1.0f));
		pTextArea->SetDesiredSize(150, 130);
		pTextArea->SetAlignment(CSH_Left, CSV_Top);
		pFill->AddComponent(pTextArea);
		pWindow->SetPartialRedraw(true);
		pWindow->SetVerifyRedraw(true);
		pWindow->SetCheckLayoutCache(false);
		pWindow->Paint();
		pcNative = (CWinRefWindow*)pWindow->GetNativeWindow();
		pcNative->ClearPresented();

		//Nothing changed.
		pWindow->Paint();
		AssertTrue(pcNative->GetPresented()->IsEmpty());

		pTextArea->SetCaretPosition(pTextArea->GetLineStart(1) + 2);
		pTextArea->GetEditing()->Printable('x', true);
		pWindow->Paint();
		AssertPresentedLines(pWindow, pTextArea, 1, 1);

		pTextArea->Select(pTextArea->GetLineStart(3), pTextArea->GetLineStart(3) + 3);
		pWindow->Paint();
		AssertPresentedLines(pWindow, pTextArea, 3, 3);

		pTextArea->AddSpan(pTextArea->GetLineStart(0), 2, sRed);
		pWindow->Paint();
		AssertPresentedLines(pWindow, pTextArea, 0, 0);

		//Recoloured as it was, as a highlighter does all of it.
		pTextArea->ClearSpans();
		pTextArea->AddSpan(pTextArea->GetLineStart(0), 2, sRed);
		pWindow->Paint();
		AssertTrue(pcNative->GetPresented()->IsEmpty());

		pTextArea->AddLineBackground(2, 3, Set32BitColour(0, 0, 1.0f));
		pWindow->Paint();
		AssertPresentedLines(pWindow, pTextArea, 2, 2);

		//Typed while the caret blinks off: the caret is shown again, nothing else (all of the window was drawn again).
		pTextArea->SetCaretPosition(pTextArea->GetLineStart(2) + 1);
		pWindow->GetFocus()->SetFocus(pTextArea);
		pWindow->Paint();
		pcNative->ClearPresented();
		AssertTrue(pWindow->BlinkCaret(GetDebugTickCount() + 10000));
		AssertFalse(pWindow->GetFocus()->IsCaretOn());
		pTextArea->GetEditing()->Printable('y', true);
		pWindow->Paint();
		AssertTrue(pWindow->GetFocus()->IsCaretOn());
		AssertPresentedLines(pWindow, pTextArea, 2, 2);

		//A line feed in line 0: it and everything below it moved, to the bottom of the text area.
		pTextArea->SetCaretPosition(3);
		pTextArea->GetEditing()->Enter();
		pWindow->Paint();
		AssertPresentedLines(pWindow, pTextArea, 0, MAX_SIZE);

		//Nothing changed: only the caret, which a window with one shows each paint.
		pWindow->Paint();
		AssertTrue(pWindow->GetPaintedCaret(&cCaret));
		pcNative->GetPresented()->GetBounds(&cPresented);
		AssertTrue(cPresented.Equals(&cCaret));

		pTextArea = NULL;
		pFill = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPartialRedraw(void)
{
	BeginTests();

	TestDamageArea();
	TestPartialRedrawDamage();
	TestPartialRedrawMatchesFull();
	TestPartialRedrawVerifyFindsStale();
	TestPartialRedrawDialogLikeOwner();
	TestPartialRedrawCanvasPart();
	TestPartialRedrawDrawnInWindow();
	TestPartialRedrawBackgroundCovered();
	TestPartialRedrawNotDrawnInWindow();
	TestPartialRedrawTextArea();
	TestPartialRedrawTextAreaRows();

	TestStatistics();
}

