#include "BaseLib/GlobalMemory.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include <stdlib.h>
#include "BaseLib/Chars.h"
#include "SupportLib/FontColours.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/ImageWriter.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTheme.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelImageGenerator.h"
#include "WindowLib/JewelColours.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"


//Counts a theme's change events.
class CTestWindowThemeListener
{
public:
	int		miChanges;

	void Changed(CWindowTheme* pcTheme) { miChanges++; }
};


//////////////////////////////////////////////////////////////////////////
//
// What fCall logs while the logger is captured, in szDest.
//
//////////////////////////////////////////////////////////////////////////
static void CaptureThemeLog(Ptr<CWindowTheme> pTheme, void (*fCall)(Ptr<CWindowTheme>), char* szDest, size uiSize)
{
	CMemoryFile		cMemory;
	CFileBasic		cBasicMemory;
	SLogConfig		sLogConfig;

	memset(szDest, 0, uiSize);
	sLogConfig = gcLogger.SetSilent();
	cMemory.Init();
	gcLogger.AddOutput(&cMemory);
	fCall(pTheme);
	gcLogger.RemoveOutput(&cMemory);
	gcLogger.SetConfig(&sLogConfig);

	cMemory.Open(EFM_Read);
	cBasicMemory.Init(&cMemory);
	if (cBasicMemory.Size() > 0)
	{
		cBasicMemory.ReadStringChars(szDest, (int)((cBasicMemory.Size() < (filePos)uiSize - 1) ? cBasicMemory.Size() : (filePos)uiSize - 1));
	}
	cMemory.Close();
	cMemory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ReadUnsetThemeValues(Ptr<CWindowTheme> pTheme)
{
	AssertInt(0, pTheme->GetColour(TC_Text));
	AssertInt(0, pTheme->GetMetric(TM_ButtonPaddingX));
	AssertTrue(pTheme->GetImage(TI_Chevron).IsNull());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ReadSetThemeValues(Ptr<CWindowTheme> pTheme)
{
	AssertInt(0x12345678, pTheme->GetColour(TC_Text));
	AssertInt(7, pTheme->GetMetric(TM_ButtonPaddingX));
	AssertTrue(pTheme->GetImage(TI_Chevron).IsNotNull());
}


//////////////////////////////////////////////////////////////////////////
//
// A theme has no looks of its own: reading a colour, size or icon that
// wasn't set returns nothing, logs an error naming it and is counted.
// Once set, it reads back quietly.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowThemeUnset(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CWindowTheme>			pJewel;
		size						uiUnsetReads;
		char						szLog[1024];

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Theme Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pTestWindow);

		pTheme = OMalloc<CWindowTheme>(Ptr<CFont>());
		AssertFalse(pTheme->IsColourSet(TC_Text));
		AssertFalse(pTheme->IsMetricSet(TM_ButtonPaddingX));
		AssertFalse(pTheme->IsImageSet(TI_Chevron));

		uiUnsetReads = CWindowTheme::GetTotalUnsetReads();
		CaptureThemeLog(pTheme, ReadUnsetThemeValues, szLog, 1024);
		AssertSize(uiUnsetReads + 3, CWindowTheme::GetTotalUnsetReads());
		AssertTrue(strstr(szLog, "Theme colour [Text] isn't set.") != NULL);
		AssertTrue(strstr(szLog, "Theme metric [ButtonPaddingX] isn't set.") != NULL);
		AssertTrue(strstr(szLog, "Theme image [Chevron] isn't set.") != NULL);

		pJewel = CJewelTheme::CreateDarkTheme(pTestWindow, Ptr<CFont>());
		pTheme->SetColour(TC_Text, 0x12345678);
		pTheme->SetMetric(TM_ButtonPaddingX, 7);
		pTheme->SetImage(TI_Chevron, pJewel->GetImage(TI_Chevron));
		AssertTrue(pTheme->IsColourSet(TC_Text));
		AssertTrue(pTheme->IsMetricSet(TM_ButtonPaddingX));
		AssertTrue(pTheme->IsImageSet(TI_Chevron));
		AssertFalse(pTheme->IsColourSet(TC_Caret));

		uiUnsetReads = CWindowTheme::GetTotalUnsetReads();
		CaptureThemeLog(pTheme, ReadSetThemeValues, szLog, 1024);
		AssertSize(uiUnsetReads, CWindowTheme::GetTotalUnsetReads());
		AssertString("", szLog);

		pJewel = NULL;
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
// Changed tells the theme's users; setting values alone doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowThemeChanged(void)
{
	Ptr<CWindowTheme>			pTheme;
	CTestWindowThemeListener	cListener;

	cListener.miChanges = 0;
	pTheme = OMalloc<CWindowTheme>(Ptr<CFont>());
	pTheme->GetChangeEvent()->Add(&cListener, &CTestWindowThemeListener::Changed);
	pTheme->SetColour(TC_Text, 0x12345678);
	pTheme->SetMetric(TM_TabGap, 3);
	AssertInt(0, cListener.miChanges);
	pTheme->Changed();
	AssertInt(1, cListener.miChanges);
	pTheme->Changed();
	AssertInt(2, cListener.miChanges);
	AssertTrue(pTheme->GetChangeEvent()->Remove(&cListener));
	pTheme->Changed();
	AssertInt(2, cListener.miChanges);
	pTheme = NULL;

	AssertSize(0, gcObjects.NumFreeObjects());
}


//////////////////////////////////////////////////////////////////////////
//
// Jewel's theme sets every colour, size and icon there is, each with a
// name (the tables' static_asserts make sure each has a row), no colour
// transparent black and no size negative.  Made from white font colours,
// its font is in its own text colour.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowThemeJewelComplete(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>				pTestWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CFontColours>			pColours;
		size						uiUnsetReads;
		size						i;

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
		pTick = OMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OMalloc<CWindow>("Jewel Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pTestWindow);

		uiUnsetReads = CWindowTheme::GetTotalUnsetReads();
		pColours = OMalloc<CFontColours>(ReadLabelFont());
		pTheme = CJewelTheme::CreateDarkTheme(pTestWindow, pColours);
		for (i = 0; i < TC_NumColours; i++)
		{
			AssertTrue(pTheme->IsColourSet((EThemeColour)i));
			AssertTrue(pTheme->GetColour((EThemeColour)i) != 0);
			AssertTrue(!StrEmpty(CWindowTheme::GetColourName((EThemeColour)i)));
		}
		for (i = 0; i < TM_NumMetrics; i++)
		{
			AssertTrue(pTheme->IsMetricSet((EThemeMetric)i));
			AssertTrue(pTheme->GetMetric((EThemeMetric)i) >= 0);
			AssertTrue(!StrEmpty(CWindowTheme::GetMetricName((EThemeMetric)i)));
		}
		for (i = 0; i < TI_NumImages; i++)
		{
			AssertTrue(pTheme->IsImageSet((EThemeImage)i));
			AssertTrue(!StrEmpty(CWindowTheme::GetImageName((EThemeImage)i)));
		}
		AssertTrue(pTheme->GetMenuStyle().IsNotNull());
		AssertTrue(pTheme->GetComboMenuStyle().IsNotNull());
		AssertTrue(pTheme->GetMenuBarButtonImages().IsNotNull());
		AssertTrue(pTheme->GetFont() == pColours->GetFont(pTheme->GetColour(TC_Text)));
		AssertTrue(pTheme->GetMenuStyle()->GetFont() == pTheme->GetFont());
		AssertSize(uiUnsetReads, CWindowTheme::GetTotalUnsetReads());

		pColours = NULL;
		pTheme = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	gcObjects.ValidateObjectsConsistency();
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The dark theme's colours with no theme made: each there is, and 0 for
// one that isn't an EThemeColour (HCP65CleanupPlan1 K15: it was read
// past the table).
//
//////////////////////////////////////////////////////////////////////////
void TestWindowThemeJewelDarkColours(void)
{
	size	i;

	for (i = 0; i < TC_NumColours; i++)
	{
		AssertTrue(CJewelTheme::GetDarkColour((EThemeColour)i) != 0);
	}
	AssertInt(0, (int)CJewelTheme::GetDarkColour(TC_NumColours));
	AssertInt(0, (int)CJewelTheme::GetDarkColour((EThemeColour)(TC_NumColours + 100)));
	AssertInt(0, (int)CJewelTheme::GetDarkColour((EThemeColour)-1));
}


//////////////////////////////////////////////////////////////////////////
//
// JewelLineIcons.png, the Jewel icons drawn with lines, to look at and not
// compared with anything: the chevrons, the double chevrons, the
// tick, the arrows, the cross and the pins, in the icon colour on the
// editor's background.
//
//////////////////////////////////////////////////////////////////////////
void TestWindowThemeJewelLinePicture(void)
{
	CChars					szPath;
	CColourFormatHelper		cFormat;
	Ptr<CImage>				pImage;
	CImageDraw				cDraw;
	Ptr<CImageCel>			apCels[10];
	size					i;

	cFormat.Init(CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	apCels[0] = CJewelImageGenerator::CreateChevron(JEWEL_ICON, &cFormat);
	apCels[1] = CJewelImageGenerator::CreateDownChevron(JEWEL_ICON, &cFormat);
	apCels[2] = CJewelImageGenerator::CreateDoubleChevron(JEWEL_ICON, false, &cFormat);
	apCels[3] = CJewelImageGenerator::CreateDoubleChevron(JEWEL_ICON, true, &cFormat);
	apCels[4] = CJewelImageGenerator::CreateTick(JEWEL_ICON, &cFormat);
	apCels[5] = CJewelImageGenerator::CreateArrow(JEWEL_ICON, true, &cFormat);
	apCels[6] = CJewelImageGenerator::CreateArrow(JEWEL_ICON, false, &cFormat);
	apCels[7] = CJewelImageGenerator::CreateCross(JEWEL_ICON, &cFormat);
	apCels[8] = CJewelImageGenerator::CreatePin(JEWEL_ICON, true, &cFormat);
	apCels[9] = CJewelImageGenerator::CreatePin(JEWEL_ICON, false, &cFormat);

	pImage = OMalloc<CImage>(204, 24, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	cDraw.Init(&pImage);
	cDraw.SetColour(JEWEL_EDITOR);
	cDraw.DrawBox(0, 0, 203, 23, true);
	for (i = 0; i < 10; i++)
	{
		AssertTrue(cDraw.DrawCel(4 + (int)i * 20, 4, apCels[i]));
		apCels[i] = NULL;
	}
	cDraw.Kill();

	//STROKE_PICTURES=folder saves it there as JewelLineIcons.png, to look at.
	if (getenv("STROKE_PICTURES") != NULL)
	{
		szPath.Init(getenv("STROKE_PICTURES"));
		szPath.Append(_FS_ "JewelLineIcons.png");
		AssertTrue(WriteImage(pImage, (char*)szPath.Text()));
		szPath.Kill();
	}
	pImage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestWindowTheme(void)
{
	BeginTests();
	ObjectsInit();

	TestWindowThemeUnset();
	TestWindowThemeChanged();
	TestWindowThemeJewelComplete();
	TestWindowThemeJewelDarkColours();
	TestWindowThemeJewelLinePicture();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// No widget anywhere in the tests read a colour, size or icon its theme
// wasn't given (see CWindowTheme::GetTotalUnsetReads).
//
//////////////////////////////////////////////////////////////////////////
void TestNoUnsetThemeReads(size uiUnsetReadsBefore)
{
	BeginTests();

	AssertSize(uiUnsetReadsBefore, CWindowTheme::GetTotalUnsetReads());

	TestStatistics();
}
