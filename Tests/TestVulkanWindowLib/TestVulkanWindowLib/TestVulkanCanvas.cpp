#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BaseLib/LogToMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/FontFamily.h"
#include "SupportLib/TextStyle.h"
#include "SupportLib/PNGWriter.h"
#include "SupportLib/ImageCel.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "WindowLib/CanvasDraw.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/RoundedBoxCanvasDraw.h"
#include "WindowLib/ProgressBarDraw.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/JewelTheme.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "VulkanWindowLib/VulkanRefWindowFactory.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A window's tick that does nothing: the tests paint.
//
//////////////////////////////////////////////////////////////////////////
class CTestVulkanTick : public CWindowTick
{
CONSTRUCTABLE(CTestVulkanTick);
DESTRUCTABLE(CTestVulkanTick);
public:
	void Init(void)
	{
		PreInit();
		CWindowTick::Init();
		PostInit();
	}
	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override {}
};


//////////////////////////////////////////////////////////////////////////
//
// Writes a pixel of an 8 bit image whatever order its channels are in.
//
//////////////////////////////////////////////////////////////////////////
void SetTestPixel(Ptr<CImage> pImage, uint8* puiData, int32 x, int32 y, uint8 uiRed, uint8 uiGreen, uint8 uiBlue, uint8 uiOpacity)
{
	CChannels*	pcChannels;
	CChannel*	pcChannel;
	uint8*		puiPixel;

	pcChannels = pImage->GetChannelsToRead();
	puiPixel = &puiData[((size)y * pImage->GetWidth() + (size)x) * pImage->GetPixelByteStride()];
	puiPixel[pcChannels->GetChannel(IMAGE_DIFFUSE_RED)->miByteOffset] = uiRed;
	puiPixel[pcChannels->GetChannel(IMAGE_DIFFUSE_GREEN)->miByteOffset] = uiGreen;
	puiPixel[pcChannels->GetChannel(IMAGE_DIFFUSE_BLUE)->miByteOffset] = uiBlue;
	pcChannel = pcChannels->GetChannel(IMAGE_OPACITY);
	if (pcChannel)
	{
		puiPixel[pcChannel->miByteOffset] = uiOpacity;
	}
	pcChannel = pcChannels->GetChannel(IMAGE_IGNORED);
	if (pcChannel)
	{
		puiPixel[pcChannel->miByteOffset] = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pattern of colours, its opacity running from clear at the left to
// solid at the right (opaque if bOpacity is false), with a clear border
// one pixel wide if bBorder.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CreateTestImage(int32 iWidth, int32 iHeight, EColourOrder eOrder, bool bOpacity, bool bBorder, uint8 uiSeed)
{
	Ptr<CImage>	pImage;
	uint8*		puiData;
	int32		x;
	int32		y;
	uint8		uiOpacity;
	bool		bEdge;

	if (bOpacity)
	{
		pImage = OPMalloc<CImage>(iWidth, iHeight, CFT_RGBA, eOrder, CRGB_24bit, ARGB_8bit);
	}
	else
	{
		pImage = OPMalloc<CImage>(iWidth, iHeight, CFT_RGB, eOrder, CRGB_24bit, ARGB_None);
	}
	puiData = (uint8*)pImage->GetData();
	for (y = 0; y < iHeight; y++)
	{
		for (x = 0; x < iWidth; x++)
		{
			uiOpacity = (uint8)((x * 255) / (iWidth - 1));
			bEdge = bBorder && ((x == 0) || (y == 0) || (x == iWidth - 1) || (y == iHeight - 1));
			if (bEdge)
			{
				uiOpacity = 0;
			}
			SetTestPixel(pImage, puiData, x, y, (uint8)(x * 37 + uiSeed), (uint8)(y * 53 + uiSeed * 3), (uint8)((x ^ y) * 29), uiOpacity);
		}
	}
	return pImage;
}


typedef bool (*TestVulkanCanvasScript)(Ptr<CCanvas> pCanvas, CChars* pszLog, Ptr<CImage> pImage, Ptr<CImage> pAlphaImage, Ptr<CImageCel> pCel, Ptr<CImageCel> pAlphaCel, Ptr<CImageCel> pBorderedCel, Ptr<CImageCel> pWrongCel);


//////////////////////////////////////////////////////////////////////////
//
// Draws a canvas with a test's script and the images it was given, made
// in the canvas's colour order.  What each draw returned is logged, so
// the two windows' logs can be compared.
//
//////////////////////////////////////////////////////////////////////////
class CScriptCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CScriptCanvasDraw);
DESTRUCTABLE(CScriptCanvasDraw);
public:
	TestVulkanCanvasScript	mfScript;
	CChars					mszLog;
	Ptr<CImage>				mpImage;
	Ptr<CImage>				mpAlphaImage;
	Ptr<CImageCel>			mpCel;
	Ptr<CImageCel>			mpAlphaCel;
	Ptr<CImageCel>			mpBorderedCel;
	Ptr<CImageCel>			mpWrongCel;

	void Init(TestVulkanCanvasScript fScript, EColourOrder eOrder)
	{
		Ptr<CImage>	pBordered;

		PreInit();
		CCanvasDraw::Init();
		mfScript = fScript;
		mszLog.Init();
		mpImage = CreateTestImage(13, 9, eOrder, false, false, 7);
		mpAlphaImage = CreateTestImage(17, 11, eOrder, true, false, 91);
		mpCel = OTMalloc<CImageCel>(mpImage);
		mpAlphaCel = OTMalloc<CImageCel>(mpAlphaImage, 2, 1, 15, 10);
		pBordered = CreateTestImage(12, 10, eOrder, true, true, 45);
		mpBorderedCel = OTMalloc<CImageCel>(pBordered, 1, 1, 11, 9, 3, 2, 1, 4, SUB_IMAGE_ALIGNMENT_CENTER_HORIZONTAL | SUB_IMAGE_ALIGNMENT_CENTER_VERTICAL);
		mpWrongCel = OTMalloc<CImageCel>(CreateTestImage(6, 6, (eOrder == CCO_RGB) ? CCO_BGR : CCO_RGB, true, false, 3));
		PostInit();
	}

	void Class(void) override
	{
		CCanvasDraw::Class();
		U_Pointer(mfScript);
		U_String(mszLog);
		M_Pointer(mpImage);
		M_Pointer(mpAlphaImage);
		M_Pointer(mpCel);
		M_Pointer(mpAlphaCel);
		M_Pointer(mpBorderedCel);
		M_Pointer(mpWrongCel);
	}

	void Free(void) override
	{
		mszLog.Kill();
		CCanvasDraw::Free();
	}

	bool Draw(Ptr<CCanvas> pCanvas) override
	{
		return mfScript(pCanvas, &mszLog, mpImage, mpAlphaImage, mpCel, mpAlphaCel, mpBorderedCel, mpWrongCel);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Stripes of colour behind what's drawn, so what's blended shows.
//
//////////////////////////////////////////////////////////////////////////
void DrawTestStripes(Ptr<CCanvas> pCanvas)
{
	CInt32Rect	cRect;
	SInt32Vec2	sSize;
	int32		x;

	sSize = pCanvas->GetActualSize();
	for (x = 0; x < sSize.x; x += 6)
	{
		cRect.Init(x, 0, x + 2, sSize.y - 1);
		pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)(x * 5), (uint8)(200 - x), (uint8)(60 + x * 3)));
		cRect.Init(x + 3, 0, x + 5, sSize.y - 1);
		pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)(250 - x * 2), (uint8)(x * 7), (uint8)40));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Boxes, pixels, images and cels of every kind, some cut by the canvas's
// edges.
//
//////////////////////////////////////////////////////////////////////////
bool DrawTestPrimitives(Ptr<CCanvas> pCanvas, CChars* pszLog, Ptr<CImage> pImage, Ptr<CImage> pAlphaImage, Ptr<CImageCel> pCel, Ptr<CImageCel> pAlphaCel, Ptr<CImageCel> pBorderedCel, Ptr<CImageCel> pWrongCel)
{
	CInt32Rect	cRect;
	int32		i;

	DrawTestStripes(pCanvas);

	cRect.Init(4, 4, 20, 12);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)10, (uint8)200, (uint8)30));
	cRect.Init(24, 4, 40, 14);
	pCanvas->DrawBox(&cRect, false, Set32BitColour((uint8)250, (uint8)250, (uint8)0));
	cRect.Init(-5, 30, 6, 40);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)0, (uint8)0, (uint8)255));
	cRect.Init(110, -3, 130, 8);
	pCanvas->DrawBox(&cRect, false, Set32BitColour((uint8)255, (uint8)0, (uint8)255));
	for (i = 0; i < 20; i++)
	{
		pCanvas->DrawPixel(45 + i, 6 + (i % 5), Set32BitColour((uint8)(i * 12), (uint8)255, (uint8)(255 - i * 12)));
	}

	pCanvas->DrawImage(5, 18, pImage);
	pCanvas->DrawImage(-4, 70, pAlphaImage);
	pCanvas->DrawImage(118, 75, pImage);

	pszLog->Append(pCanvas->DrawCel(25, 18, pCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(42, 18, pAlphaCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(60, 18, pBorderedCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(122, 40, pAlphaCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(-6, 50, pBorderedCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(5, 35, 30, 21, pCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(40, 35, 37, 25, pAlphaCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(80, 35, 7, 5, pAlphaCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(90, 35, 29, 31, pBorderedCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(90, 70, 9, 6, pBorderedCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(100, 2, pWrongCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(100, 2, 12, 12, pWrongCel) ? "T" : "F");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Boxes that are partly see through, and cels, on a transparent canvas.
//
//////////////////////////////////////////////////////////////////////////
bool DrawTestTranslucent(Ptr<CCanvas> pCanvas, CChars* pszLog, Ptr<CImage> pImage, Ptr<CImage> pAlphaImage, Ptr<CImageCel> pCel, Ptr<CImageCel> pAlphaCel, Ptr<CImageCel> pBorderedCel, Ptr<CImageCel> pWrongCel)
{
	CInt32Rect	cRect;

	cRect.Init(2, 2, 25, 15);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)200, (uint8)100, (uint8)50, (uint8)128));
	cRect.Init(10, 8, 34, 26);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)20, (uint8)220, (uint8)90, (uint8)200));
	cRect.Init(1, 20, 12, 33);
	pCanvas->DrawBox(&cRect, false, Set32BitColour((uint8)255, (uint8)255, (uint8)255, (uint8)70));
	pCanvas->DrawPixel(30, 3, Set32BitColour((uint8)255, (uint8)0, (uint8)0, (uint8)33));
	pszLog->Append(pCanvas->DrawCel(14, 18, pAlphaCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(3, 3, pCel) ? "T" : "F");
	pszLog->Append(pCanvas->DrawCel(20, 1, 15, 14, pBorderedCel) ? "T" : "F");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Lends the canvas's pixels for a band across it and writes all of them,
// then draws over part of the band.
//
//////////////////////////////////////////////////////////////////////////
bool DrawTestLentPixels(Ptr<CCanvas> pCanvas, CChars* pszLog, Ptr<CImage> pImage, Ptr<CImage> pAlphaImage, Ptr<CImageCel> pCel, Ptr<CImageCel> pAlphaCel, Ptr<CImageCel> pBorderedCel, Ptr<CImageCel> pWrongCel)
{
	CInt32Rect	cArea;
	CInt32Rect	cRect;
	Ptr<CImage>	pPixels;
	uint8*		puiData;
	SInt32Vec2	sSize;
	int32		x;
	int32		y;

	DrawTestStripes(pCanvas);
	sSize = pCanvas->GetActualSize();
	cArea.Init(3, 5, sSize.x - 3, 21);
	pPixels = pCanvas->BeginPixels(&cArea);
	pszLog->Append(pPixels.IsNotNull() ? "T" : "F");
	if (pPixels.IsNotNull())
	{
		puiData = (uint8*)pPixels->GetData();
		for (y = cArea.GetTop(); y < cArea.GetBottom(); y++)
		{
			for (x = cArea.GetLeft(); x < cArea.GetRight(); x++)
			{
				SetTestPixel(pPixels, puiData, x, y, (uint8)(x * 3), (uint8)(y * 11), (uint8)((x + y) * 5), 255);
			}
		}
		pCanvas->EndPixels();
	}
	cRect.Init(10, 15, 30, 25);
	pCanvas->DrawBox(&cRect, true, Set32BitColour((uint8)255, (uint8)255, (uint8)255));
	return true;
}


typedef void (*BuildTestVulkanScene)(Ptr<CWindow> pWindow, EColourOrder eOrder);


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void BuildPrimitivesScene(Ptr<CWindow> pWindow, EColourOrder eOrder)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CCanvas>		pCanvas;

	pGrid = OTMalloc<CGridContainer>(pWindow);
	pWindow->SetContainer(pGrid);
	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CScriptCanvasDraw>(DrawTestPrimitives, eOrder));
	pCanvas->SetDesiredSize(128, 90);
	pGrid->AddComponent(pCanvas, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Transparent canvases over an opaque one, drawn in a grid.
//
//////////////////////////////////////////////////////////////////////////
void BuildChildrenScene(Ptr<CWindow> pWindow, EColourOrder eOrder)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CCanvas>		pCanvas;
	SInsets				sInsets;

	pGrid = OTMalloc<CGridContainer>(pWindow);
	pWindow->SetContainer(pGrid);

	sInsets.Init(3, 3);
	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CRoundedBoxCanvasDraw>(Set32BitColour((uint8)0, (uint8)255, (uint8)128), 6, &sInsets));
	pCanvas->SetTransparent(true);
	pCanvas->SetDesiredSize(40, 30);
	pGrid->AddComponent(pCanvas, 0, 0);

	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CScriptCanvasDraw>(DrawTestTranslucent, eOrder));
	pCanvas->SetTransparent(true);
	pCanvas->SetDesiredSize(38, 36);
	pGrid->AddComponent(pCanvas, 1, 0);

	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CProgressBarDraw>(Set32BitColour((uint8)128, (uint8)128, (uint8)128), Set32BitColour((uint8)255, (uint8)255, (uint8)0)));
	pCanvas->SetDesiredSize(40, 12);
	pGrid->AddComponent(pCanvas, 0, 1);

	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CScriptCanvasDraw>(DrawTestLentPixels, eOrder));
	pCanvas->SetDesiredSize(44, 30);
	pGrid->AddComponent(pCanvas, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A label (a transparent canvas of maps) and a text area, their font made
// in the window's colour order as the cel blitters want.
//
//////////////////////////////////////////////////////////////////////////
void BuildTextScene(Ptr<CWindow> pWindow, EColourOrder eOrder)
{
	Ptr<CGridContainer>	pGrid;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CFontFamily>	pFamily;
	Ptr<CFont>			pFont;
	STextStyle			sStyle;

	pFamily = OTMalloc<CFontFamily>("Liberation Sans", " &.ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz", 16.0f, eOrder);
	AssertTrue(pFamily->SetFace(FS_Regular, "Input" _FS_ "Fonts" _FS_ "LiberationSans-Regular.ttf"));
	sStyle.Init();
	pFont = pFamily->GetFont(&sStyle);
	AssertTrue(pFont.IsNotNull());

	pGrid = OTMalloc<CGridContainer>(pWindow);
	pWindow->SetContainer(pGrid);
	pGrid->AddComponent(OTMalloc<CLabel>(pWindow, pFont, "Vulkan & WinRef"), 0, 0);
	pTheme = OTMalloc<CWindowTheme>(pFont);
	CJewelTheme::SetColours(pTheme);
	CJewelTheme::SetMetrics(pTheme);
	pGrid->AddComponent(OTMalloc<CTextArea>(pWindow, pTheme, pFamily, "The quick brown\nfox jumps over\nthe lazy dog."), 0, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The colour channels of two windows' pixels, which must be the same to
// within one.  Both are saved if they aren't.
//
//////////////////////////////////////////////////////////////////////////
void AssertSameTestPixels(const char* szName, Ptr<CImage> pRef, Ptr<CImage> pVulkan)
{
	CChannels*	pcChannels;
	size		aiOffsets[3];
	uint8*		puiRef;
	uint8*		puiVulkan;
	size		uiStride;
	size		uiPixels;
	size		i;
	size		uiChannel;
	int32		iDifference;
	int32		iMost;
	size		uiWrong;
	size		uiDrawn;
	CChars		szFile;

	AssertTrue(pRef.IsNotNull());
	AssertTrue(pVulkan.IsNotNull());
	if (pRef.IsNull() || pVulkan.IsNull())
	{
		return;
	}
	AssertInt((int)pRef->GetWidth(), (int)pVulkan->GetWidth());
	AssertInt((int)pRef->GetHeight(), (int)pVulkan->GetHeight());
	AssertTrue(pRef->IsSameFormat(pVulkan));

	pcChannels = pRef->GetChannelsToRead();
	aiOffsets[0] = pcChannels->GetChannel(IMAGE_DIFFUSE_RED)->miByteOffset;
	aiOffsets[1] = pcChannels->GetChannel(IMAGE_DIFFUSE_GREEN)->miByteOffset;
	aiOffsets[2] = pcChannels->GetChannel(IMAGE_DIFFUSE_BLUE)->miByteOffset;
	puiRef = (uint8*)pRef->GetData();
	puiVulkan = (uint8*)pVulkan->GetData();
	uiStride = pRef->GetPixelByteStride();
	uiPixels = pRef->GetWidth() * pRef->GetHeight();
	uiWrong = 0;
	uiDrawn = 0;
	iMost = 0;
	for (i = 0; i < uiPixels; i++)
	{
		for (uiChannel = 0; uiChannel < 3; uiChannel++)
		{
			if (puiRef[i * uiStride + aiOffsets[uiChannel]] != puiRef[aiOffsets[uiChannel]])
			{
				uiDrawn++;
			}
			iDifference = (int32)puiRef[i * uiStride + aiOffsets[uiChannel]] - (int32)puiVulkan[i * uiStride + aiOffsets[uiChannel]];
			if (iDifference < 0)
			{
				iDifference = -iDifference;
			}
			if (iDifference > iMost)
			{
				iMost = iDifference;
			}
			if (iDifference > 1)
			{
				uiWrong++;
			}
		}
	}
	if (uiWrong != 0)
	{
		szFile.Init("Output" _FS_);
		szFile.Append(szName);
		szFile.Append("_WinRef.png");
		SavePNG(pRef, szFile.Text());
		szFile.Kill();
		szFile.Init("Output" _FS_);
		szFile.Append(szName);
		szFile.Append("_Vulkan.png");
		SavePNG(pVulkan, szFile.Text());
		szFile.Kill();
	}
	AssertTrue(uiDrawn > 0);
	AssertSize(0, uiWrong);
	AssertTrue(iMost <= 1);
	gcLogger.Info2(szName, ": the most a channel differs by is ", IntToString(iMost), ".", NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Gathers the logs of every script canvas in the window, in order.
//
//////////////////////////////////////////////////////////////////////////
void AppendTestScriptLogs(Ptr<CComponent> pComponent, CChars* psz)
{
	CCanvas*				pcCanvas;
	CScriptCanvasDraw*		pcDraw;
	size					i;

	pcCanvas = dynamic_cast<CCanvas*>(&pComponent);
	if (pcCanvas)
	{
		pcDraw = dynamic_cast<CScriptCanvasDraw*>(&pcCanvas->GetCanvasDraw());
		if (pcDraw)
		{
			psz->Append(pcDraw->mszLog.Text());
			psz->Append(";");
		}
	}
	for (i = 0; i < pComponent->NumComponents(); i++)
	{
		AppendTestScriptLogs(pComponent->GetComponent(i), psz);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The scene built in a window on the reference canvases and in one on
// Vulkan canvases, both painted twice (the second time from the textures
// kept), draw the same pixels and return the same from each draw.
//
//////////////////////////////////////////////////////////////////////////

void CompareVulkanCanvasScene(const char* szName, BuildTestVulkanScene fBuild, EColourFormat eFormat, EColourOrder eOrder, ERGBAlphaBits eAlphaBits)
{
	Ptr<CWinRefWindowFactory>		pRefFactory;
	Ptr<CVulkanRefWindowFactory>	pVulkanFactory;
	Ptr<CWindow>					pRef;
	Ptr<CWindow>					pVulkan;
	CChars							szRefLog;
	CChars							szVulkanLog;
	CChars							szName2;

	pRefFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 160, 120, (char*)NULL);
	pVulkanFactory = OTMalloc<CVulkanRefWindowFactory>(&gcMemoryAllocator, 160, 120, (char*)NULL);
	ORoot()->Add(pRefFactory);
	ORoot()->Add(pVulkanFactory);
	if (!pVulkanFactory->IsReady())
	{
		gcLogger.Info2("There's no Vulkan device: the Vulkan canvases weren't tested.", NULL);
		ORoot()->Remove(pRefFactory);
		ORoot()->Remove(pVulkanFactory);
		return;
	}

	pRef = OTMalloc<CWindow>(szName, &pRefFactory, OTMalloc<CTestVulkanTick>(), OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)30, (uint8)40, (uint8)50)), eFormat, eOrder, CRGB_24bit, eAlphaBits);
	ORoot()->Add(pRef);
	fBuild(pRef, eOrder);
	pVulkan = OTMalloc<CWindow>(szName, &pVulkanFactory, OTMalloc<CTestVulkanTick>(), OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)30, (uint8)40, (uint8)50)), eFormat, eOrder, CRGB_24bit, eAlphaBits);
	ORoot()->Add(pVulkan);
	fBuild(pVulkan, eOrder);

	pRef->Paint();
	pVulkan->Paint();
	AssertSameTestPixels(szName, pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	//Read again, the canvas still where the last read left it.
	AssertSameTestPixels(szName, pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	pRef->Invalidate();
	pVulkan->Invalidate();
	pRef->Paint();
	pVulkan->Paint();
	szName2.Init(szName);
	szName2.Append("2");
	AssertSameTestPixels(szName2.Text(), pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());
	szName2.Kill();

	szRefLog.Init();
	szVulkanLog.Init();
	AppendTestScriptLogs(pRef, &szRefLog);
	AppendTestScriptLogs(pVulkan, &szVulkanLog);
	AssertString(szRefLog.Text(), szVulkanLog.Text());
	szRefLog.Kill();
	szVulkanLog.Kill();

	ORoot()->Remove(pRef);
	ORoot()->Remove(pVulkan);
	ORoot()->Remove(pRefFactory);
	ORoot()->Remove(pVulkanFactory);
}


//////////////////////////////////////////////////////////////////////////
//
// Draws a new image every paint, the last one freed, as a drawer that
// makes its image again when what it shows changes does.  Every third
// image is another size.
//
//////////////////////////////////////////////////////////////////////////
class CNewImageCanvasDraw : public CCanvasDraw
{
CONSTRUCTABLE(CNewImageCanvasDraw);
DESTRUCTABLE(CNewImageCanvasDraw);
public:
	Ptr<CImage>		mpImage;
	EColourOrder	meOrder;
	uint32			muiPaints;

	void Init(EColourOrder eOrder)
	{
		PreInit();
		CCanvasDraw::Init();
		mpImage = NULL;
		meOrder = eOrder;
		muiPaints = 0;
		PostInit();
	}

	void Class(void) override
	{
		CCanvasDraw::Class();
		M_Pointer(mpImage);
		U_Data(EColourOrder, meOrder);
		U_UInt32(muiPaints);
	}

	bool Draw(Ptr<CCanvas> pCanvas) override
	{
		muiPaints++;
		if ((muiPaints % 3) == 0)
		{
			mpImage = CreateTestImage(40, 30, meOrder, false, false, (uint8)(muiPaints * 13));
		}
		else
		{
			mpImage = CreateTestImage(64, 48, meOrder, false, false, (uint8)(muiPaints * 13));
		}
		DrawTestStripes(pCanvas);
		pCanvas->DrawImage(10, 8, mpImage);
		return true;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A window with one canvas the size of the scenes', drawn by pDraw.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWindow> CreateNewImagesWindow(Ptr<CNativeWindowFactory> pFactory, EColourFormat eFormat, EColourOrder eOrder, ERGBAlphaBits eAlphaBits)
{
	Ptr<CWindow>		pWindow;
	Ptr<CGridContainer>	pGrid;
	Ptr<CCanvas>		pCanvas;

	pWindow = OTMalloc<CWindow>("NewImages", &pFactory, OTMalloc<CTestVulkanTick>(), OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)30, (uint8)40, (uint8)50)), eFormat, eOrder, CRGB_24bit, eAlphaBits);
	ORoot()->Add(pWindow);
	pGrid = OTMalloc<CGridContainer>(pWindow);
	pWindow->SetContainer(pGrid);
	pCanvas = OTMalloc<CCanvas>(pWindow, OTMalloc<CNewImageCanvasDraw>(eOrder));
	pCanvas->SetDesiredSize(128, 90);
	pGrid->AddComponent(pCanvas, 0, 0);
	return pWindow;
}


//////////////////////////////////////////////////////////////////////////
//
// A new image drawn every paint takes the texture of the one freed before
// it (held weakly, then a spare) instead of a new image on the device
// each time, and the pixels are still the new image's.
//
//////////////////////////////////////////////////////////////////////////
void CompareVulkanCanvasNewImages(EColourFormat eFormat, EColourOrder eOrder, ERGBAlphaBits eAlphaBits)
{
	Ptr<CWinRefWindowFactory>		pRefFactory;
	Ptr<CVulkanRefWindowFactory>	pVulkanFactory;
	Ptr<CWindow>					pRef;
	Ptr<CWindow>					pVulkan;
	CVulkanCanvasPainter*			pcPainter;
	size							i;

	pRefFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 160, 120, (char*)NULL);
	pVulkanFactory = OTMalloc<CVulkanRefWindowFactory>(&gcMemoryAllocator, 160, 120, (char*)NULL);
	ORoot()->Add(pRefFactory);
	ORoot()->Add(pVulkanFactory);
	if (!pVulkanFactory->IsReady())
	{
		ORoot()->Remove(pRefFactory);
		ORoot()->Remove(pVulkanFactory);
		return;
	}

	pRef = CreateNewImagesWindow(pRefFactory, eFormat, eOrder, eAlphaBits);
	pVulkan = CreateNewImagesWindow(pVulkanFactory, eFormat, eOrder, eAlphaBits);
	pcPainter = pVulkanFactory->GetPainter();
	for (i = 0; i < 40; i++)
	{
		pRef->Invalidate();
		pVulkan->Invalidate();
		pRef->Paint();
		pVulkan->Paint();
		AssertSameTestPixels("NewImages", pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());
	}

	//A texture for each of the two sizes, give or take one taken while the last image of its size wasn't yet put by.
	AssertTrue(pcPainter->NumTexturesMade() <= 4);
	AssertTrue(pcPainter->NumTextures() <= 2);
	AssertTrue(pcPainter->NumSpareTextures() <= 8);

	ORoot()->Remove(pRef);
	ORoot()->Remove(pVulkan);
	ORoot()->Remove(pRefFactory);
	ORoot()->Remove(pVulkanFactory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanCanvasNewImages(EColourFormat eFormat, EColourOrder eOrder, ERGBAlphaBits eAlphaBits)
{
	CLogToMemory	cLog;
	char			szLog[16384];
	CChars			szErrors;

	ObjectsInit();
	gcObjects.DisableValidation();
	cLog.Start(false);
	CompareVulkanCanvasNewImages(eFormat, eOrder, eAlphaBits);
	cLog.Stop(szLog, sizeof(szLog));
	gcObjects.EnableValidation();
	ObjectsFlush();
	ObjectsKill();

	szErrors.Init(szLog);
	AssertFalse(szErrors.Contains("ERROR"));
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The pointers are all gone before the objects are killed.  Nothing is
// logged as an error: in a Debug build the validation layer's reports
// are, so a misused command buffer fails the test even where the pixels
// come out right.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanCanvasScene(const char* szName, BuildTestVulkanScene fBuild, EColourFormat eFormat, EColourOrder eOrder, ERGBAlphaBits eAlphaBits)
{
	CLogToMemory	cLog;
	char			szLog[16384];
	CChars			szErrors;

	ObjectsInit();
	gcObjects.DisableValidation();
	cLog.Start(false);
	CompareVulkanCanvasScene(szName, fBuild, eFormat, eOrder, eAlphaBits);
	cLog.Stop(szLog, sizeof(szLog));
	gcObjects.EnableValidation();
	ObjectsFlush();
	ObjectsKill();

	szErrors.Init(szLog);
	AssertFalse(szErrors.Contains("ERROR"));
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanCanvas(void)
{
	BeginTests();

	TestVulkanCanvasScene("PrimitivesRGB", BuildPrimitivesScene, CFT_RGB, CCO_RGB, ARGB_None);
	TestVulkanCanvasScene("PrimitivesBGRX", BuildPrimitivesScene, CFT_RGBX, CCO_BGR, ARGB_8bit);
	TestVulkanCanvasScene("ChildrenRGB", BuildChildrenScene, CFT_RGB, CCO_RGB, ARGB_None);
	TestVulkanCanvasScene("ChildrenBGRX", BuildChildrenScene, CFT_RGBX, CCO_BGR, ARGB_8bit);
	TestVulkanCanvasScene("TextRGB", BuildTextScene, CFT_RGB, CCO_RGB, ARGB_None);
	TestVulkanCanvasScene("TextBGRX", BuildTextScene, CFT_RGBX, CCO_BGR, ARGB_8bit);
	TestVulkanCanvasNewImages(CFT_RGB, CCO_RGB, ARGB_None);
	TestVulkanCanvasNewImages(CFT_RGBX, CCO_BGR, ARGB_8bit);

	TestStatistics();
}

