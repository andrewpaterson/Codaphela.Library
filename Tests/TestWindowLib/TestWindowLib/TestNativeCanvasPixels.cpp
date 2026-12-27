#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Image.h"
#include "WindowLib/Window.h"
#include "WindowLib/Canvas.h"
#include "WinRefLib/WinRefCanvas.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"


#define TEST_PIXEL_CANVAS_MAX_WIDTH	100


//A reference canvas with the 32 bit pixels (B, G, R, X) of the X11 and GDI canvases, drawn on as they are, with
//CNativeCanvas's drawing on GetPixelData.  This tests that drawing on every platform.  One wider than
//TEST_PIXEL_CANVAS_MAX_WIDTH can't be made.
class CTestPixelCanvas : public CWinRefCanvas
{
CONSTRUCTABLE(CTestPixelCanvas);
public:
	bool		CreateNativeCanvas(void) override;
	void		DrawBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour) override;
	void		DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip) override;

protected:
	uint8*		GetPixelData(void) const override;
};


class CTestPixelWindowFactory : public CWinRefWindowFactory
{
CONSTRUCTABLE(CTestPixelWindowFactory);
public:
	CNativeCanvas*	CreateNativeCanvas(CCanvas* pcCanvas) override;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTestPixelCanvas::CreateNativeCanvas(void)
{
	SInt32Vec2	sSize;
	Ptr<CImage>	pImage;

	sSize = mpcCanvas->GetNativeSize();
	if (sSize.x > TEST_PIXEL_CANVAS_MAX_WIDTH)
	{
		return false;
	}
	pImage = OTMalloc<CImage>(sSize.x, sSize.y, PT_uint8, IMAGE_DIFFUSE_BLUE, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_RED, mpcCanvas->IsTransparent() ? IMAGE_OPACITY : IMAGE_IGNORED, CHANNEL_STOP);
	pImage->Black();
	SetImage(pImage);
	mpcImage = &pImage;
	SetSize(sSize.x, sSize.y);
	mcDraw.Init(mpcImage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestPixelCanvas::DrawBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour) { DrawPixelBox(pcRectangle, bFilled, sColour); }
void CTestPixelCanvas::DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip) { DrawPixelCanvas(iX, iY, pcSource, pcClip); }
uint8* CTestPixelCanvas::GetPixelData(void) const { return mpcImage ? (uint8*)mpcImage->GetData() : NULL; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNativeCanvas* CTestPixelWindowFactory::CreateNativeCanvas(CCanvas* pcCanvas)
{
	CTestPixelCanvas*	pcNativeCanvas;

	pcNativeCanvas = NativeMalloc<CTestPixelCanvas>();
	pcNativeCanvas->Init(pcCanvas, this);
	return MakeNativeCanvas(pcNativeCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CCanvas> NewPixelCanvas(Ptr<CWindow> pWindow, int32 iWidth, int32 iHeight, bool bTransparent)
{
	Ptr<CCanvas>	pCanvas;
	CPointer		pNull;

	pCanvas = OTMalloc<CCanvas>(pWindow, pNull);
	pCanvas->SetActualSize(iWidth, iHeight);
	pCanvas->SetTransparent(bTransparent);
	pCanvas->UpdateNativeArea();
	pCanvas->CreateNativeCanvas();
	return pCanvas;
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel of the canvas, row by row, as "XXRRGGBB" separated by spaces.
//
//////////////////////////////////////////////////////////////////////////
static void AssertPixels(const char* szExpected, Ptr<CCanvas> pCanvas)
{
	Ptr<CImage>	pImage;
	CChars		sz;
	uint8*		puiPixel;
	size		uiPixels;
	size		i;
	int			j;

	pImage = pCanvas->ReadPixels();
	puiPixel = (uint8*)pImage->GetData();
	uiPixels = (size)pImage->GetWidth() * pImage->GetHeight();
	sz.Init();
	for (i = 0; i < uiPixels; i++)
	{
		if (i != 0)
		{
			sz.Append(' ');
		}
		for (j = 3; j >= 0; j--)
		{
			sz.AppendHex(puiPixel[i * 4 + j], 2);
		}
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Boxes include their right and bottom edges and are cut to the canvas.  An
// opaque canvas takes the colour without its alpha and 0 in the fourth byte,
// a transparent one takes it multiplied by its opacity.
//
//////////////////////////////////////////////////////////////////////////
static void TestNativeCanvasPixelsBoxes(Ptr<CWindow> pWindow)
{
	Ptr<CCanvas>	pCanvas;
	CInt32Rect		cRect;

	pCanvas = NewPixelCanvas(pWindow, 5, 4, false);
	cRect.Init(0, 0, 4, 3);
	pCanvas->DrawBox(&cRect, false, Set32BitColour((uint8)1, (uint8)2, (uint8)3));
	cRect.Init(1, 1, 2, 2);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)10, (uint8)20, (uint8)30, (uint8)128));
	AssertPixels("00010203 00010203 00010203 00010203 00010203 "
				 "00010203 000A141E 000A141E 00000000 00010203 "
				 "00010203 000A141E 000A141E 00000000 00010203 "
				 "00010203 00010203 00010203 00010203 00010203", pCanvas);

	//Only what is on the canvas: a corner of each, and nothing.
	cRect.Init(-3, -3, 0, 0);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)7, (uint8)7, (uint8)7));
	cRect.Init(4, 3, 9, 9);
	pCanvas->DrawBox(&cRect, false, Set32BitColour((uint8)8, (uint8)8, (uint8)8));
	cRect.Init(5, 0, 9, 9);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)9, (uint8)9, (uint8)9));
	cRect.Init(-9, -9, -1, 9);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)9, (uint8)9, (uint8)9));
	AssertPixels("00070707 00010203 00010203 00010203 00010203 "
				 "00010203 000A141E 000A141E 00000000 00010203 "
				 "00010203 000A141E 000A141E 00000000 00010203 "
				 "00010203 00010203 00010203 00010203 00080808", pCanvas);

	pCanvas = NewPixelCanvas(pWindow, 4, 2, true);
	cRect.Init(0, 0, 1, 0);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)255, (uint8)0, (uint8)0, (uint8)128));
	cRect.Init(1, 0, 3, 1);
	pCanvas->DrawBox(&cRect, false, Set32BitColour((uint8)0, (uint8)255, (uint8)0, (uint8)64));
	AssertPixels("80800000 40004000 40004000 40004000 "
				 "00000000 40004000 40004000 40004000", pCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// An opaque canvas is copied, all four bytes, cut to the destination and to
// the clip.  A transparent one is blended over the destination.
//
//////////////////////////////////////////////////////////////////////////
static void TestNativeCanvasPixelsCanvases(Ptr<CWindow> pWindow)
{
	Ptr<CCanvas>	pSource;
	Ptr<CCanvas>	pTransparent;
	Ptr<CCanvas>	pDest;
	CInt32Rect		cRect;
	CInt32Rect		cClip;

	pSource = NewPixelCanvas(pWindow, 3, 2, false);
	cRect.Init(0, 0, 1, 1);
	pSource->DrawBox(&cRect, true, Set32BitColour((uint8)1, (uint8)1, (uint8)1));
	cRect.Init(2, 0, 2, 1);
	pSource->DrawBox(&cRect, true, Set32BitColour((uint8)2, (uint8)2, (uint8)2));

	pDest = NewPixelCanvas(pWindow, 5, 3, false);
	pDest->DrawCanvas(2, 1, pSource);
	pDest->DrawCanvas(-1, -1, pSource);
	cClip.Init(4, 0, 5, 3);
	pDest->DrawCanvas(3, 0, pSource, &cClip);
	pDest->DrawCanvas(5, 0, pSource);
	pDest->DrawCanvas(0, -2, pSource);
	cClip.Init(0, 0, 1, 1);
	pDest->DrawCanvas(1, 1, pSource, &cClip);
	AssertPixels("00010101 00020202 00000000 00000000 00010101 "
				 "00000000 00000000 00010101 00010101 00010101 "
				 "00000000 00000000 00010101 00010101 00020202", pDest);

	//Half red (premultiplied) then nothing, over 10, 20, 30.
	pTransparent = NewPixelCanvas(pWindow, 2, 1, true);
	cRect.Init(0, 0, 0, 0);
	pTransparent->DrawBox(&cRect, true, Set32BitColour((uint8)255, (uint8)0, (uint8)0, (uint8)128));
	pDest = NewPixelCanvas(pWindow, 3, 1, false);
	cRect.Init(0, 0, 2, 0);
	pDest->DrawBox(&cRect, true, Set32BitColour((uint8)10, (uint8)20, (uint8)30));
	pDest->DrawCanvas(1, 0, pTransparent);
	AssertPixels("000A141E 00850A0F 000A141E", pDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas whose native canvas can't be made has none.
//
//////////////////////////////////////////////////////////////////////////
static void TestNativeCanvasPixelsNotMade(Ptr<CWindow> pWindow)
{
	Ptr<CCanvas>	pCanvas;

	pCanvas = NewPixelCanvas(pWindow, TEST_PIXEL_CANVAS_MAX_WIDTH, 1, false);
	AssertTrue(pCanvas->ReadPixels().IsNotNull());
	pCanvas = NewPixelCanvas(pWindow, TEST_PIXEL_CANVAS_MAX_WIDTH + 1, 1, false);
	AssertTrue(pCanvas->ReadPixels().IsNull());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNativeCanvasPixels(void)
{
	Ptr<CTestPixelWindowFactory>	pFactory;

	BeginTests();
	ObjectsInit();
	{
		Ptr<CWindow>	pWindow;
		CPointer		pNull;

		pFactory = OTMalloc<CTestPixelWindowFactory>(&gcMemoryAllocator, 64, 64, (char*)NULL);
		pWindow = OTMallocHeldByRoot<CWindow>("Pixel Canvas Window", &pFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		TestNativeCanvasPixelsBoxes(pWindow);
		TestNativeCanvasPixelsCanvases(pWindow);
		TestNativeCanvasPixelsNotMade(pWindow);

		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pFactory = NULL;
	ObjectsFlush();
	ObjectsKill(false);
	TestStatistics();
}
