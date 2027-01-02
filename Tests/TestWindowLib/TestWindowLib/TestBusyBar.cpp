#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/BusyBar.h"
#include "WindowLib/JewelColours.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"


//////////////////////////////////////////////////////////////////////////
//
// A busy bar 200 wide has a bar of 50 that goes to the right side in
// BUSY_BAR_ACROSS_MS and back in as long again.  However long it's left,
// it's where it would have got to, and time never goes back for it.
//
//////////////////////////////////////////////////////////////////////////
void TestBusyBarMoves(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CBusyBar>			pBar;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		SInt32Vec2					sSize;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 20, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pWindow = OTMallocHeldByRoot<CWindow>("Busy Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pWindow);
		pWindow->SetContainer(pFill);
		pBar = OTMalloc<CBusyBar>(pWindow, JEWEL_SEPARATOR, JEWEL_BLUE, 6);
		pBar->SetAlignment(CSH_Stretch, CSV_Top);
		pFill->AddComponent(pBar);
		pWindow->Layout();

		sSize = pBar->GetActualSize();
		AssertInt(200, sSize.x);
		AssertInt(6, sSize.y);
		AssertInt(50, pBar->GetBarWidth());
		AssertInt(0, pBar->GetBarLeft());

		//To the right, and back.
		pBar->Advance(BUSY_BAR_ACROSS_MS / 2);
		AssertInt(75, pBar->GetBarLeft());
		pBar->Advance(BUSY_BAR_ACROSS_MS / 2);
		AssertInt(150, pBar->GetBarLeft());
		pBar->Advance(BUSY_BAR_ACROSS_MS / 2);
		AssertInt(75, pBar->GetBarLeft());
		pBar->Advance(BUSY_BAR_ACROSS_MS / 2);
		AssertInt(0, pBar->GetBarLeft());

		//A long wait, and none.
		pBar->Advance((int64)BUSY_BAR_ACROSS_MS * 1000000 + BUSY_BAR_ACROSS_MS / 5);
		AssertInt(30, pBar->GetBarLeft());
		pBar->Advance(0);
		pBar->Advance(-5);
		AssertInt(30, pBar->GetBarLeft());

		pBar = NULL;
		pFill = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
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
void TestBusyBar(void)
{
	BeginTests();
	ObjectsInit();

	TestBusyBarMoves();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

