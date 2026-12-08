#ifndef __TEST_WINDOW_H__
#define __TEST_WINDOW_H__
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"


//A window for a test, drawn into memory (a 24 bit RGB reference window): its native window factory, its tick and the
//window itself, which is rooted.  A test sets it up, builds its components in the window and, once every pointer of
//its own into the window is NULL again, kills it: that checks nothing of the window is left behind, that nothing was
//drawn on a canvas while its pixels were lent (CWinRefWindowFactory::NumPixelsMisuses), and that no image was drawn with
//changed pixels but the same change stamp (CWinRefWindowFactory::NumMissedChanges).
struct STestWindow
{
	Ptr<CWinRefWindowFactory>	pFactory;
	SDataTestRefWindow			cData;
	Ptr<CTickTestRefWindow>		pTick;
	Ptr<CWindow>				pWindow;

	//pDraw draws the window's canvas before its components, a null pointer for nothing.
	void	Init(const char* szTitle, int32 iWidth, int32 iHeight, Ptr<CCanvasDraw> pDraw)
	{
		pFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, iWidth, iHeight, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pWindow = OMalloc<CWindow>(szTitle, &pFactory, pTick, pDraw, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
	}

	void	Init(const char* szTitle, int32 iWidth, int32 iHeight)
	{
		Init(szTitle, iWidth, iHeight, Ptr<CCanvasDraw>());
	}

	void	Kill(void)
	{
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;
		AssertSize(0, gcObjects.NumFreeObjects());
		AssertTrue(ORoot()->RemoveAll());
		AssertInt(0, pFactory->NumPixelsMisuses());
		AssertInt(0, pFactory->NumMissedChanges());
		pFactory = NULL;
	}
};


//The window's pixel at x, y as 0xRRGGBB, read from its canvas (ReadPixels).  The window is 24 bit RGB.
inline uint32 ReadWindowRGB(Ptr<CWindow> pWindow, int32 x, int32 y)
{
	CInt32Rect	cPixel;
	Ptr<CImage>	pPixel;
	uint8*		puiPixel;

	cPixel.Init(x, y, x + 1, y + 1);
	pPixel = pWindow->GetCanvas()->ReadPixels(&cPixel);
	puiPixel = (uint8*)pPixel->GetData();
	return ((uint32)puiPixel[0] << 16) | ((uint32)puiPixel[1] << 8) | (uint32)puiPixel[2];
}


#endif // __TEST_WINDOW_H__

