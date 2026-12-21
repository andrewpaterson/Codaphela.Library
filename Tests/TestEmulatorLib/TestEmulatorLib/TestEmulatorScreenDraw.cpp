#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "EmulatorLib/EmulatorScreen.h"
#include "EmulatorLib/EmulatorScreenDraw.h"
#include "TestLib/Assert.h"


#define TEST_SCREEN_BACKGROUND	0xFF202020


//A computer's screen that is whatever the test puts in it.
class CTestScreen : public CEmulatorScreen
{
public:
	uint32	mauiPixels[16];
	uint32	muiWidth;
	uint32	muiHeight;
	uint64	muiFrames;
	bool	mbSignal;

	bool GetFrame(uint32* puiDest, uint32 uiMaxWidth, uint32 uiMaxHeight, uint32* puiWidth, uint32* puiHeight) override
	{
		uint32	i;

		*puiWidth = muiWidth;
		*puiHeight = muiHeight;
		if (mbSignal && (muiWidth <= uiMaxWidth) && (muiHeight <= uiMaxHeight))
		{
			for (i = 0; i < muiWidth * muiHeight; i++)
			{
				puiDest[i] = mauiPixels[i];
			}
		}
		return mbSignal;
	}

	uint64 NumFrames(void) override { return muiFrames; }
	bool IsSignal(void) override { return mbSignal; }
	uint32 GetPixelRepeat(void) const override { return 2; }

	//Each pixel its place in the frame, from uiFirst.
	void Set(uint32 uiWidth, uint32 uiHeight, uint32 uiFirst)
	{
		uint32	i;

		muiWidth = uiWidth;
		muiHeight = uiHeight;
		for (i = 0; i < uiWidth * uiHeight; i++)
		{
			mauiPixels[i] = uiFirst + i * 0x100804;
		}
		muiFrames++;
	}
};


class CTestScreenTick : public CWindowTick
{
CONSTRUCTABLE(CTestScreenTick);
DESTRUCTABLE(CTestScreenTick);
public:
	void Init(void) { PreInit(); CWindowTick::Init(); PostInit(); }
	void Class(void) override { CWindowTick::Class(); }
	void Free(void) override { CWindowTick::Free(); }
	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override {}
};


//////////////////////////////////////////////////////////////////////////
//
// The window is pcScreen's frame uiScale times as big in its middle, and
// the background around it.  The window is an emulator's: a byte each of
// blue, green and red, and one more.
//
//////////////////////////////////////////////////////////////////////////
static void AssertScreenShown(Ptr<CWindow> pWindow, CTestScreen* pcScreen, int iScale)
{
	CInt32Rect	cAll;
	Ptr<CImage>	pPixels;
	uint8*		puiPixel;
	SInt32Vec2	sSize;
	uint32		uiExpected;
	int			iLeft;
	int			iTop;
	int			iWrong;
	int			x;
	int			y;

	pWindow->PaintNow();
	sSize = pWindow->GetCanvas()->GetActualSize();
	cAll.Init(0, 0, sSize.x, sSize.y);
	pPixels = pWindow->GetCanvas()->ReadPixels(&cAll);
	iLeft = (sSize.x - (int)pcScreen->muiWidth * iScale) / 2;
	iTop = (sSize.y - (int)pcScreen->muiHeight * iScale) / 2;
	iWrong = 0;
	for (y = 0; y < sSize.y; y++)
	{
		for (x = 0; x < sSize.x; x++)
		{
			uiExpected = TEST_SCREEN_BACKGROUND;
			if (pcScreen->mbSignal && (x >= iLeft) && (x < iLeft + (int)pcScreen->muiWidth * iScale) && (y >= iTop) && (y < iTop + (int)pcScreen->muiHeight * iScale))
			{
				uiExpected = pcScreen->mauiPixels[((y - iTop) / iScale) * pcScreen->muiWidth + (x - iLeft) / iScale];
			}
			puiPixel = (uint8*)pPixels->GetData() + (y * sSize.x + x) * 4;
			if ((((uint32)puiPixel[2] << 16) | ((uint32)puiPixel[1] << 8) | puiPixel[0]) != (uiExpected & 0xFFFFFF))
			{
				iWrong++;
			}
		}
	}
	AssertInt(0, iWrong);
}


//////////////////////////////////////////////////////////////////////////
//
// A frame of 4 by 2 in a window of 14 by 9 is drawn three times as big,
// one of 2 by 4 twice; another frame the same size is drawn over the
// first; a screen with no picture is the background.
//
//////////////////////////////////////////////////////////////////////////
void TestEmulatorScreenDrawFrames(void)
{
	Ptr<CWinRefWindowFactory>	pFactory;
	CTestScreen					cScreen;

	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 14, 9, (char*)NULL);
	{
		Ptr<CWindow>				pWindow;
		Ptr<CFillContainer>			pFill;
		Ptr<CCanvas>				pCanvas;
		Ptr<CEmulatorScreenDraw>	pDraw;
		Ptr<CCanvasDraw>			pNoDraw;
		SInt32Vec2					sSize;
		int							iX;
		int							iY;

		cScreen.muiFrames = 0;
		cScreen.mbSignal = false;
		cScreen.Set(4, 2, 0x102030);

		pWindow = OTMallocHeldByRoot<CWindow>("Emulator Screen", &pFactory, OTMalloc<CTestScreenTick>(), pNoDraw, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
		pFill = OTMalloc<CFillContainer>(pWindow);
		pWindow->SetContainer(pFill);
		pDraw = OTMalloc<CEmulatorScreenDraw>((ARGB32)TEST_SCREEN_BACKGROUND);
		pCanvas = OTMalloc<CCanvas>(pWindow, pDraw);
		pCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
		pCanvas->SetDrawnEveryPaint(true);
		pFill->AddComponent(pCanvas);
		pWindow->Layout();
		sSize = pCanvas->GetActualSize();
		AssertInt(14, sSize.x);
		AssertInt(9, sSize.y);

		//No screen, then one with no picture.
		AssertFalse(pDraw->Update());
		AssertScreenShown(pWindow, &cScreen, 1);
		pDraw->SetScreen(&cScreen);
		pDraw->Update();
		AssertFalse(pDraw->Update());
		AssertScreenShown(pWindow, &cScreen, 1);
		AssertFalse(pDraw->PicturePoint(sSize, 7, 4, &iX, &iY));
		AssertFalse(pDraw->InPicture(sSize, 7, 4));

		cScreen.mbSignal = true;
		AssertTrue(pDraw->Update());
		AssertFalse(pDraw->Update());
		AssertScreenShown(pWindow, &cScreen, 3);

		//The picture is at 1, 1, each of its pixels 3 of the window's, and each of the program's 2 of the picture's.
		AssertTrue(pDraw->PicturePoint(sSize, 1, 1, &iX, &iY));
		AssertInt(0, iX);
		AssertInt(0, iY);
		AssertTrue(pDraw->PicturePoint(sSize, 7, 6, &iX, &iY));
		AssertInt(1, iX);
		AssertInt(0, iY);
		AssertTrue(pDraw->PicturePoint(sSize, 100, -100, &iX, &iY));
		AssertInt(1, iX);
		AssertInt(0, iY);

		//It is 12 by 6 of the window's pixels, with the background around it.
		AssertTrue(pDraw->InPicture(sSize, 1, 1));
		AssertTrue(pDraw->InPicture(sSize, 12, 6));
		AssertFalse(pDraw->InPicture(sSize, 0, 1));
		AssertFalse(pDraw->InPicture(sSize, 1, 0));
		AssertFalse(pDraw->InPicture(sSize, 13, 6));
		AssertFalse(pDraw->InPicture(sSize, 12, 7));

		cScreen.Set(4, 2, 0x405060);
		AssertTrue(pDraw->Update());
		AssertScreenShown(pWindow, &cScreen, 3);
		cScreen.Set(2, 4, 0x708090);
		AssertTrue(pDraw->Update());
		AssertScreenShown(pWindow, &cScreen, 2);

		cScreen.mbSignal = false;
		AssertTrue(pDraw->Update());
		AssertScreenShown(pWindow, &cScreen, 2);
		pDraw->SetScreen(NULL);
		AssertFalse(pDraw->Update());

		pDraw = NULL;
		pCanvas = NULL;
		pFill = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertInt(0, pFactory->NumPixelsMisuses());
	AssertInt(0, pFactory->NumMissedChanges());
	pFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestEmulatorScreenDraw(void)
{
	BeginTests();
	ObjectsInit();

	TestEmulatorScreenDrawFrames();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
