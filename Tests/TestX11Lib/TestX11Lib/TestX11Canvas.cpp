#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Image.h"
#include "WindowLib/CanvasDraw.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "X11Lib/X11Canvas.h"
#include "X11Lib/X11Window.h"
#include "X11Lib/X11WindowFactory.h"
#include "TestLib/Assert.h"
#include <X11/Xlib.h>
#include <X11/Xutil.h>


#define X11_TEST_WIDTH	96
#define X11_TEST_HEIGHT	64


//What a window's tick is to do, and what it found.
struct SX11Test
{
	int32	iTick;
	int32	iResizeAt;		//The tick it's made another size at, or -1.
	int32	iStopAt;
	int32	iShared;		//Ticks at which its canvas was drawn on the shared memory,
	int32	iOwn;			//and at which it wasn't.
	int32	iWrong;			//Pixels that the display had other than the canvas did, at the last tick.
	int32	iCompared;
	int32	iWidth;			//The canvas's at the last tick.
};


//Fills its canvas with colours that are different at every paint and from one pixel to the next.
class CX11PatternDraw : public CCanvasDraw
{
CONSTRUCTABLE(CX11PatternDraw);
DESTRUCTABLE(CX11PatternDraw);
protected:
	int32	miDraws;

public:
	void	Init(void);
	void	Class(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
};


class CX11TestTick : public CWindowTick
{
CONSTRUCTABLE(CX11TestTick);
DESTRUCTABLE(CX11TestTick);
protected:
	SX11Test*	mpsTest;

public:
	void	Init(SX11Test* psTest);

	void	Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11PatternDraw::Init(void)
{
	PreInit();

	CCanvasDraw::Init();
	miDraws = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11PatternDraw::Class(void)
{
	CCanvasDraw::Class();
	U_Int32(miDraws);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CX11PatternDraw::Draw(Ptr<CCanvas> pCanvas)
{
	Ptr<CImage>	pImage;
	CInt32Rect	cArea;
	uint8*		puiPixel;
	int32		x;
	int32		y;

	miDraws++;
	pImage = pCanvas->BeginPixels(&cArea);
	if (pImage.IsNull())
	{
		return true;
	}
	for (y = cArea.GetTop(); y < cArea.GetBottom(); y++)
	{
		for (x = cArea.GetLeft(); x < cArea.GetRight(); x++)
		{
			puiPixel = (uint8*)pImage->GetData() + ((size)y * pImage->GetWidth() + (size)x) * 4;
			puiPixel[0] = (uint8)(x + miDraws);
			puiPixel[1] = (uint8)(y * 3);
			puiPixel[2] = (uint8)(x * 5 + y + miDraws * 7);
		}
	}
	pCanvas->EndPixels();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CX11TestTick::Init(SX11Test* psTest)
{
	PreInit();

	CWindowTick::Init();
	mpsTest = psTest;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Pixels in the window on the display that aren't the canvas's.  -1 if
// they can't be read: the window isn't on the screen yet, say.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountNotShown(Ptr<CWindow> pWindow)
{
	CX11WindowFactory*	pcFactory;
	Ptr<CImage>			pCanvas;
	XWindowAttributes	sAttributes;
	XImage*				psShown;
	Window				ulWindow;
	uint32				uiShown;
	uint32				uiDrawn;
	int32				iWrong;
	int					x;
	int					y;

	pcFactory = (CX11WindowFactory*)pWindow->GetFactory();
	ulWindow = ((CX11Window*)pWindow->GetNativeWindow())->GetXWindow();
	pCanvas = pWindow->GetCanvas()->ReadPixels();
	XSync(pcFactory->GetDisplay(), False);
	if (pCanvas.IsNull() || !XGetWindowAttributes(pcFactory->GetDisplay(), ulWindow, &sAttributes) || (sAttributes.map_state != IsViewable) ||
		(sAttributes.width != (int)pCanvas->GetWidth()) || (sAttributes.height != (int)pCanvas->GetHeight()))
	{
		return -1;
	}
	psShown = XGetImage(pcFactory->GetDisplay(), ulWindow, 0, 0, (unsigned int)sAttributes.width, (unsigned int)sAttributes.height, AllPlanes, ZPixmap);
	if (psShown == NULL)
	{
		return -1;
	}
	iWrong = 0;
	for (y = 0; y < sAttributes.height; y++)
	{
		for (x = 0; x < sAttributes.width; x++)
		{
			uiShown = (uint32)XGetPixel(psShown, x, y) & 0xffffff;
			uiDrawn = ((uint32*)pCanvas->GetData())[y * sAttributes.width + x] & 0xffffff;
			iWrong += (uiShown == uiDrawn) ? 0 : 1;
		}
	}
	XDestroyImage(psShown);
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Paints the window and compares it with what the display has.  All of it
// is painted again at the next tick.
//
//////////////////////////////////////////////////////////////////////////
void CX11TestTick::Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds)
{
	CX11WindowFactory*	pcFactory;
	CX11Canvas*			pcCanvas;
	int32				iWrong;

	pcFactory = (CX11WindowFactory*)pWindow->GetFactory();
	pWindow->PaintNow();
	pcCanvas = (CX11Canvas*)pWindow->GetCanvas()->GetNativeCanvas();
	if (pcCanvas != NULL)
	{
		mpsTest->iShared += pcCanvas->IsShared() ? 1 : 0;
		mpsTest->iOwn += pcCanvas->IsShared() ? 0 : 1;
		mpsTest->iWidth = pcCanvas->GetSize().x;
		iWrong = CountNotShown(pWindow);
		if (iWrong >= 0)
		{
			mpsTest->iWrong += iWrong;
			mpsTest->iCompared++;
		}
	}
	if (mpsTest->iTick == mpsTest->iResizeAt)
	{
		XResizeWindow(pcFactory->GetDisplay(), ((CX11Window*)pWindow->GetNativeWindow())->GetXWindow(), X11_TEST_WIDTH * 2, X11_TEST_HEIGHT + 9);
		XFlush(pcFactory->GetDisplay());
	}
	mpsTest->iTick++;
	if (mpsTest->iTick >= mpsTest->iStopAt)
	{
		pWindow->Stop();
	}
	pWindow->Invalidate();
	pWindow->RequestTick(10);
}


//////////////////////////////////////////////////////////////////////////
//
// A window shown until its test stops it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CWindow> ShowWindow(Ptr<CX11WindowFactory> pFactory, SX11Test* psTest, int32 iResizeAt)
{
	Ptr<CWindow>	pWindow;

	memset(psTest, 0, sizeof(SX11Test));
	psTest->iResizeAt = iResizeAt;
	psTest->iStopAt = 30;
	pWindow = OTMallocHeldByRoot<CWindow>("TestX11Lib", &pFactory, OTMalloc<CX11TestTick>(psTest), OTMalloc<CX11PatternDraw>(), CFT_XRGB, CCO_BGR, CRGB_24bit, ARGB_None);
	pWindow->SetWindowSize(X11_TEST_WIDTH, X11_TEST_HEIGHT);
	AssertTrue(pWindow->Show());
	AssertInt(30, psTest->iTick);
	return pWindow;
}


//////////////////////////////////////////////////////////////////////////
//
// The window's canvas is drawn on the memory that the display reads, and
// what's shown is what was drawn, also once the window is another size.
//
//////////////////////////////////////////////////////////////////////////
static void TestX11SharedCanvas(Ptr<CX11WindowFactory> pFactory)
{
	Ptr<CWindow>	pWindow;
	SX11Test		sTest;

	pWindow = ShowWindow(pFactory, &sTest, 12);
	AssertInt(30, sTest.iShared);
	AssertInt(0, sTest.iOwn);
	AssertTrue(sTest.iCompared > 15);
	AssertInt(0, sTest.iWrong);
	AssertInt(X11_TEST_WIDTH * 2, sTest.iWidth);
	ORoot()->Remove(pWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// Taken off the screen, the window frees that memory, and its canvas has
// a copy of the pixels.  It can be shown again.
//
//////////////////////////////////////////////////////////////////////////
static void TestX11CanvasOutlivesWindow(Ptr<CX11WindowFactory> pFactory)
{
	Ptr<CWindow>	pWindow;
	Ptr<CImage>		pBefore;
	Ptr<CImage>		pAfter;
	CX11Canvas*		pcCanvas;
	SX11Test		sTest;

	pWindow = ShowWindow(pFactory, &sTest, -1);
	pcCanvas = (CX11Canvas*)pWindow->GetCanvas()->GetNativeCanvas();
	AssertTrue(pcCanvas->IsShared());
	pBefore = pWindow->GetCanvas()->ReadPixels();
	((CX11Window*)pWindow->GetNativeWindow())->DestroyNativeWindow();
	AssertFalse(pcCanvas->IsShared());
	pAfter = pWindow->GetCanvas()->ReadPixels();
	AssertTrue(pBefore->GetByteSize() == pAfter->GetByteSize());
	AssertInt(0, memcmp(pBefore->GetData(), pAfter->GetData(), (size)pBefore->GetByteSize()));

	sTest.iTick = 0;
	sTest.iWrong = 0;
	sTest.iCompared = 0;
	AssertTrue(pWindow->Show());
	AssertInt(30, sTest.iTick);
	AssertTrue(sTest.iCompared > 15);
	AssertInt(0, sTest.iWrong);
	ORoot()->Remove(pWindow);
}


//////////////////////////////////////////////////////////////////////////
//
// With shared memory off, the canvas has its own and shows the same way.
//
//////////////////////////////////////////////////////////////////////////
static void TestX11OwnCanvas(Ptr<CX11WindowFactory> pFactory)
{
	Ptr<CWindow>	pWindow;
	SX11Test		sTest;

	pFactory->SetSharedMemory(false);
	pWindow = ShowWindow(pFactory, &sTest, 12);
	AssertInt(0, sTest.iShared);
	AssertInt(30, sTest.iOwn);
	AssertTrue(sTest.iCompared > 15);
	AssertInt(0, sTest.iWrong);
	AssertInt(X11_TEST_WIDTH * 2, sTest.iWidth);
	ORoot()->Remove(pWindow);
	pFactory->SetSharedMemory(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestX11Canvas(void)
{
	Ptr<CX11WindowFactory>	pFactory;
	SLogConfig				sLogConfig;
	bool					bOpen;

	BeginTests();

	ObjectsInit();
	sLogConfig = gcLogger.SetSilent();
	pFactory = OTMalloc<CX11WindowFactory>(&gcMemoryAllocator, (const char*)NULL);
	ORoot()->Add(pFactory);
	bOpen = pFactory->IsOpen();
	gcLogger.SetConfig(&sLogConfig);
	if (!bOpen)
	{
		printf("No X display: nothing of X11Lib is tested.\n");
	}
	else
	{
		TestX11OwnCanvas(pFactory);
		if (pFactory->UsesSharedMemory())
		{
			TestX11SharedCanvas(pFactory);
			TestX11CanvasOutlivesWindow(pFactory);
		}
		else
		{
			printf("The X display shares no memory: only canvases with their own are tested.\n");
		}
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	TestStatistics();
}

