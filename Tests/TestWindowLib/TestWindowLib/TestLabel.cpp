#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/FontReader.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/DamageArea.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertGeometric.h"
#include "TestLib/AssertFile.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestMenu.h"
#include "TestLabel.h"


//////////////////////////////////////////////////////////////////////////
//
// Inter Regular at 14 points, white, written by TestSupportLib.  The
// font's hundreds of glyphs make validating every object on each allocation
// too slow, so the tests turn validation off while they use it and
// validate once at the end.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CFont> ReadLabelFont(void)
{
	gcObjects.DisableValidation();
	return FontReader("Input" _FS_ "TrueTypeFont" _FS_ "Inter-Regular-14pt.font");
}


//////////////////////////////////////////////////////////////////////////
//
// A theme with no images, coloured and sized as Jewel's: a theme has no
// looks of its own, so a test's theme is given every colour and size its
// widgets read.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWindowTheme> CreateTestTheme(Ptr<CFont> pFont)
{
	Ptr<CWindowTheme>	pTheme;

	pTheme = OTMalloc<CWindowTheme>(pFont);
	CJewelTheme::SetColours(pTheme);
	CJewelTheme::SetMetrics(pTheme);
	return pTheme;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ValidateLabelObjects(void)
{
	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertLabelObjectsRemoved(void)
{
	AssertSize(0, gcObjects.NumFreeObjects());
	AssertTrue(ORoot()->RemoveAll());
	AssertSize(2, gcObjects.NumMemoryIndexes());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLabelRequiredSize(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFont>				pFont;
		Ptr<CLabel>				pLabel;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow		cData;
		SInt32Vec2				sSize;
		CPointer				pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFont = ReadLabelFont();
		AssertTrue(pFont.IsNotNull());
		AssertInt(19, pFont->GetAscent());
		AssertInt(5, pFont->GetDescent());

		//The width is the glyphs laid out end to end, the height is the font's line.
		pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Hello World");
		AssertString("Hello World", pLabel->GetText());
		sSize = pLabel->GetRequiredSize();
		AssertInt((int)pFont->CalculateWidth("Hello World"), sSize.x);
		AssertInt(24, sSize.y);
		sSize = pLabel->GetDesiredSize();
		AssertInt32Vec2((int)pFont->CalculateWidth("Hello World"), 24, &sSize);

		//A desired size overrides the required size only on the axes it is set on.
		pLabel->SetDesiredSize(100, -1);
		sSize = pLabel->GetDesiredSize();
		AssertInt32Vec2(100, 24, &sSize);
		pLabel->SetDesiredSize(-1, 30);
		sSize = pLabel->GetDesiredSize();
		AssertInt32Vec2((int)pFont->CalculateWidth("Hello World"), 30, &sSize);
		pLabel->SetDesiredSize(-1, -1);

		//A label is one line, line feeds are left out.
		pLabel->SetText("Hello\nWorld");
		sSize = pLabel->GetRequiredSize();
		AssertInt32Vec2((int)pFont->CalculateWidth("HelloWorld"), 24, &sSize);

		//Multi-line, each line feed starts a line: as wide as the widest, a line high for each, an empty one too.
		AssertFalse(pLabel->IsMultiLine());
		pLabel->SetMultiLine(true);
		AssertTrue(pLabel->IsMultiLine());
		sSize = pLabel->GetRequiredSize();
		AssertInt32Vec2((int)pFont->CalculateWidth("World"), 48, &sSize);
		pLabel->SetText("Hi\n\nWorld");
		sSize = pLabel->GetRequiredSize();
		AssertInt32Vec2((int)pFont->CalculateWidth("World"), 72, &sSize);
		pLabel->SetMultiLine(false);
		pLabel->SetText("Hello\nWorld");

		//Even with no text a label is a line high.
		pLabel->SetText("");
		sSize = pLabel->GetRequiredSize();
		AssertInt32Vec2(0, 24, &sSize);

		//UTF8 is laid out a code point at a time.
		pLabel->SetText("\xC3\x81\xC3\xA9");
		sSize = pLabel->GetRequiredSize();
		AssertInt32Vec2((int)pFont->CalculateWidth("\xC3\x81\xC3\xA9"), 24, &sSize);
		AssertTrue(sSize.x > 0);

		ValidateLabelObjects();

		pLabel = NULL;
		pFont = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}

	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
struct SLabelTestComponent
{
	char*						szText;
	EContainerStyleHorizontal	eHorizontal;
	EContainerStyleVertical		eVertical;
};


//////////////////////////////////////////////////////////////////////////
//
// Labels are only placed by their alignment in a container.  Each label is
// in the same fill container so each sits where its own alignment puts it.
// The labels are transparent so the stretched one doesn't hide the centred
// one drawn under it.
//
//////////////////////////////////////////////////////////////////////////
void TestLabelFillContainerAlignments(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "LabelFillContainerAlignments";
	SLabelTestComponent		asLabels[6] = {
		{ "Top Left",		CSH_Left,		CSV_Top },
		{ "Top Right",		CSH_Right,		CSV_Top },
		{ "Centre",			CSH_Center,		CSV_Center },
		{ "Stretched",		CSH_Stretch,	CSV_Center },
		{ "Bottom Left",	CSH_Left,		CSV_Bottom },
		{ "Bottom Right",	CSH_Right,		CSV_Bottom } };
	int32					iWidth;
	int32					iHeight;

	iWidth = 240;
	iHeight = 100;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFont>				pFont;
		Ptr<CFillContainer>		pFill;
		Ptr<CClearCanvasDraw>	pBackground;
		Ptr<CLabel>				apLabels[6];
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow		cData;
		SInt32Vec2				sRequired;
		SInt32Vec2				sVec;
		CChars					szExpectedDirectory;
		CPointer				pNull;
		size					i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, iWidth, iHeight, szDirectory);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		//The labels are transparent, they are drawn over the window's background.
		pBackground = OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)40, 60, 110));
		pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, pBackground, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		pFont = ReadLabelFont();
		AssertTrue(pFont.IsNotNull());

		for (i = 0; i < 6; i++)
		{
			apLabels[i] = OTMalloc<CLabel>(pTestWindow, pFont, asLabels[i].szText);
			apLabels[i]->SetAlignment(asLabels[i].eHorizontal, asLabels[i].eVertical);
			pFill->AddComponent(apLabels[i]);
		}

		pTestWindow->Show();

		for (i = 0; i < 6; i++)
		{
			sRequired = apLabels[i]->GetRequiredSize();
			sVec = apLabels[i]->GetActualSize();
			if (asLabels[i].eHorizontal == CSH_Stretch)
			{
				AssertInt32Vec2(iWidth, sRequired.y, &sVec);
			}
			else
			{
				AssertInt32Vec2(sRequired.x, sRequired.y, &sVec);
			}
		}

		sVec = apLabels[0]->GetPosition();
		AssertInt32Vec2(0, 0, &sVec);
		sVec = apLabels[1]->GetPosition();
		AssertInt32Vec2(iWidth - apLabels[1]->GetRequiredSize().x, 0, &sVec);
		sVec = apLabels[2]->GetPosition();
		AssertInt32Vec2((iWidth - apLabels[2]->GetRequiredSize().x) / 2, (iHeight - 24) / 2, &sVec);
		sVec = apLabels[3]->GetPosition();
		AssertInt32Vec2(0, (iHeight - 24) / 2, &sVec);
		sVec = apLabels[4]->GetPosition();
		AssertInt32Vec2(0, iHeight - 24, &sVec);
		sVec = apLabels[5]->GetPosition();
		AssertInt32Vec2(iWidth - apLabels[5]->GetRequiredSize().x, iHeight - 24, &sVec);

		ValidateLabelObjects();

		for (i = 0; i < 6; i++)
		{
			apLabels[i] = NULL;
		}
		pFont = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pBackground = NULL;

		szExpectedDirectory.Init(szDirectory);
		szExpectedDirectory.Replace("Output", "Input");
		AssertDirectory(szExpectedDirectory.Text(), szDirectory);
		szExpectedDirectory.Kill();
	}

	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The glyphs are translucent so a label drawn again must start empty or
// the edges of the glyphs get brighter each frame.
//
//////////////////////////////////////////////////////////////////////////
void TestLabelRedraw(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "LabelRedraw";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFont>				pFont;
		Ptr<CFillContainer>		pFill;
		Ptr<CClearCanvasDraw>	pBackground;
		Ptr<CLabel>				pLabel;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow		cData;
		CChars					szFrame0;
		CChars					szFrame;
		CPointer				pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 80, 24, szDirectory);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 3);
		//The labels are transparent, they are drawn over the window's background.
		pBackground = OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)40, 60, 110));
		pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, pBackground, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		pFont = ReadLabelFont();
		pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Redrawn");
		pFill->AddComponent(pLabel);

		pTestWindow->Show();

		ValidateLabelObjects();

		pLabel = NULL;
		pFont = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pBackground = NULL;

		szFrame0.Init(szDirectory);
		szFrame0.Append(_FS_ "Frame0.png");
		szFrame.Init(szDirectory);
		szFrame.Append(_FS_ "Frame2.png");
		AssertFile(szFrame0.Text(), szFrame.Text());
		szFrame.Kill();
		szFrame0.Kill();
	}

	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A label's new text lays the window out again only if the label's size
// changes: one of a fixed width given text as tall is only drawn again;
// one sized by its text, or one that shortens, is laid out again.
//
//////////////////////////////////////////////////////////////////////////
void TestLabelSetTextLayout(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWindow>				pTestWindow;
	Ptr<CFont>					pFont;
	Ptr<CFillContainer>			pFill;
	Ptr<CLabel>					pFixed;
	Ptr<CLabel>					pSized;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 80, 24, (char*)NULL);
	pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
	pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)40, 60, 110)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pFill = OTMalloc<CFillContainer>(pTestWindow);
	pTestWindow->SetContainer(pFill);
	pFont = ReadLabelFont();
	pFixed = OTMalloc<CLabel>(pTestWindow, pFont, "0.4 frames");
	pFixed->SetDesiredSize(70, -1);
	pFill->AddComponent(pFixed);
	pSized = OTMalloc<CLabel>(pTestWindow, pFont, "Sized");
	pFill->AddComponent(pSized);
	pTestWindow->Layout();
	AssertFalse(pTestWindow->IsLayoutDirty());

	//Painted again, and only then: the window paints nothing that hasn't asked.
	pTestWindow->Paint();
	AssertFalse(pTestWindow->IsPaintRequested());
	pFixed->SetText("1.7 frames");
	AssertFalse(pTestWindow->IsLayoutDirty());
	AssertTrue(pTestWindow->IsPaintRequested());
	AssertString("1.7 frames", pFixed->GetText());
	pTestWindow->Paint();
	pFixed->SetText("1.7 frames");
	AssertFalse(pTestWindow->IsPaintRequested());

	pSized->SetText("Sized by a longer text");
	AssertTrue(pTestWindow->IsLayoutDirty());
	pTestWindow->Layout();
	AssertFalse(pTestWindow->IsLayoutDirty());

	pSized->SetText("Sized by a longer text");
	AssertFalse(pTestWindow->IsLayoutDirty());

	pFixed->SetShortens(true);
	pTestWindow->Layout();
	pFixed->SetText("2.0 frames");
	AssertTrue(pTestWindow->IsLayoutDirty());

	pSized = NULL;
	pFixed = NULL;
	pFont = NULL;
	pFill = NULL;
	ORoot()->Remove(pTestWindow);
	pTestWindow = NULL;
	pTick = NULL;
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// A fixed-width label's new text paints only the label's own rectangle,
// and lays nothing out: the window's other labels aren't drawn again (a
// status line's rate, each 5 s: HCP65's DRGViewerFixes F4).
//
//////////////////////////////////////////////////////////////////////////
void TestLabelSetTextPaintsItself(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWindow>				pTestWindow;
	Ptr<CFont>					pFont;
	Ptr<CGridContainer>			pGrid;
	Ptr<CLabel>					pRate;
	Ptr<CLabel>					pName;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;
	CDamageArea*				pcDamage;
	CInt32Rect					cRate;
	CInt32Rect					cName;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 24, (char*)NULL);
	pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
	pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)40, 60, 110)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pGrid = OTMalloc<CGridContainer>(pTestWindow);
	pTestWindow->SetContainer(pGrid);
	pFont = ReadLabelFont();
	pName = OTMalloc<CLabel>(pTestWindow, pFont, "Frames a second");
	pGrid->AddComponent(pName, 0, 0, 1, 1, 1, 0);
	pRate = OTMalloc<CLabel>(pTestWindow, pFont, "1.7");
	pRate->SetDesiredSize(40, -1);
	pGrid->AddComponent(pRate, 1, 0, 1, 1, 0, 0);
	pTestWindow->Paint();
	pcDamage = pTestWindow->GetPaintedDamage();
	pRate->GetDrawnArea(&cRate);
	pName->GetDrawnArea(&cName);
	AssertFalse(cRate.Intersect(&cName));

	pRate->SetText("2.4");
	AssertFalse(pTestWindow->IsLayoutDirty());
	pTestWindow->Paint();
	AssertSize(1, pcDamage->NumRectangles());
	AssertTrue(pcDamage->GetRectangle(0)->Equals(&cRate));
	AssertFalse(pcDamage->Intersects(&cName));

	pName->SetText("Frames a second");
	pTestWindow->Paint();
	AssertTrue(pcDamage->IsEmpty());

	pName = NULL;
	pRate = NULL;
	pFont = NULL;
	pGrid = NULL;
	ORoot()->Remove(pTestWindow);
	pTestWindow = NULL;
	pTick = NULL;
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//A label whose sprite map a test can look at.
class CSpriteMapLabel : public CLabel
{
CONSTRUCTABLE(CSpriteMapLabel);
DESTRUCTABLE(CSpriteMapLabel);
public:
	void Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, const char* szText)
	{
		PreInit();
		CLabel::Init(pWindow, pFont, szText);
		PostInit();
	}

	void Class(void) override
	{
		CLabel::Class();
	}

	Ptr<CSpriteMap> GetSpriteMap(void)
	{
		return mpSpriteMap;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A label's text laid out again from glyphs it has already drawn keeps
// their cels and blitters: its sprite map still has a blitter for every
// cel before the paint, so drawing it looks nothing up and makes nothing
// (HCP65's DRGViewerFixes F4).  A text with a glyph it hasn't drawn
// needs that glyph's blitter.  A text laid out again leaves no more
// objects than it had.  A new font drops the old one's glyphs.
//
//////////////////////////////////////////////////////////////////////////
void TestLabelSetTextKeepsGlyphs(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWindow>				pTestWindow;
	Ptr<CFont>					pFont;
	Ptr<CFillContainer>			pFill;
	Ptr<CSpriteMapLabel>		pRate;
	Ptr<CSpriteMap>				pMap;
	Ptr<CTickTestRefWindow>		pTick;
	SDataTestRefWindow			cData;
	size						uiObjects;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 80, 24, (char*)NULL);
	pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
	pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)40, 60, 110)), CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	pFill = OTMalloc<CFillContainer>(pTestWindow);
	pTestWindow->SetContainer(pFill);
	pFont = ReadLabelFont();
	pRate = OTMalloc<CSpriteMapLabel>(pTestWindow, pFont, "1.7");
	pRate->SetDesiredSize(40, -1);
	pFill->AddComponent(pRate);
	pMap = pRate->GetSpriteMap();
	pTestWindow->Paint();
	AssertSize(3, pMap->NumSprites());
	AssertTrue(pMap->HasCelBlitters());

	pRate->SetText("7.1");
	AssertSize(3, pMap->NumSprites());
	AssertTrue(pMap->HasCelBlitters());
	pTestWindow->Paint();
	uiObjects = gcObjects.NumMemoryIndexes();

	pRate->SetText("1.71");
	AssertSize(4, pMap->NumSprites());
	AssertTrue(pMap->HasCelBlitters());
	pTestWindow->Paint();
	AssertSize(uiObjects, gcObjects.NumMemoryIndexes());

	pRate->SetText("2.7");
	AssertSize(3, pMap->NumSprites());
	AssertFalse(pMap->HasCelBlitters());
	pTestWindow->Paint();
	AssertTrue(pMap->HasCelBlitters());
	AssertSize(4, pMap->NumCels());

	pRate->SetFont(pFont);
	AssertSize(3, pMap->NumCels());

	pMap = NULL;
	pRate = NULL;
	pFont = NULL;
	pFill = NULL;
	ORoot()->Remove(pTestWindow);
	pTestWindow = NULL;
	pTick = NULL;
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Lays pLabel out iWidth wide and checks it shows szShown, which fits.
//
//////////////////////////////////////////////////////////////////////////
void AssertLabelShown(Ptr<CFont> pFont, Ptr<CLabel> pLabel, int32 iWidth, const char* szShown)
{
	pLabel->Layout(SInt32Vec2(0, 0), SInt32Vec2(iWidth, 24));
	AssertString(szShown, pLabel->GetShownText());
	AssertTrue((int32)pFont->CalculateWidth(pLabel->GetShownText()) <= iWidth);
}


//////////////////////////////////////////////////////////////////////////
//
// A label that shortens shows as much of its text as fits, cut at a
// character with the spaces before the cut left off, then an ellipsis:
// the font's if it has one, else three full stops.
//
//////////////////////////////////////////////////////////////////////////
void TestLabelShortens(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFont>				pFont;
		Ptr<CLabel>				pLabel;
		CPointer				pNull;
		int32					iFull;
		int32					iEllipsis;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, (char*)NULL);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pNull, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		//Inter has an ellipsis.
		pFont = ReadLabelFont();
		iEllipsis = (int32)pFont->CalculateWidth("\xE2\x80\xA6");
		AssertTrue(iEllipsis > 0);
		pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Shared.props, 2 projects");
		iFull = pLabel->GetRequiredSize().x;
		AssertInt((int32)pFont->CalculateWidth("Shared.props, 2 projects"), iFull);

		//Not shortening, it shows its whole text however narrow it is.
		AssertFalse(pLabel->IsShortens());
		AssertLabelShown(pFont, pLabel, iFull, "Shared.props, 2 projects");
		pLabel->Layout(SInt32Vec2(0, 0), SInt32Vec2(iFull / 2, 24));
		AssertString("Shared.props, 2 projects", pLabel->GetShownText());

		//Shortening: wide enough, the whole text; narrower, as many characters as fit with the ellipsis, and a pixel
		//less loses one more.  It still needs its whole text's width.
		pLabel->SetShortens(true);
		AssertTrue(pLabel->IsShortens());
		AssertLabelShown(pFont, pLabel, iFull, "Shared.props, 2 projects");
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Shared.props, 2 pro") + iEllipsis, "Shared.props, 2 pro\xE2\x80\xA6");
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Shared.props, 2 pro") + iEllipsis - 1, "Shared.props, 2 pr\xE2\x80\xA6");
		AssertInt(iFull, pLabel->GetRequiredSize().x);
		AssertString("Shared.props, 2 projects", pLabel->GetText());

		//Cut just after "props,": the space before the cut is left off, and with a pixel less "," goes too.
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Shared.props, ") + iEllipsis, "Shared.props,\xE2\x80\xA6");
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Shared.props,") + iEllipsis - 1, "Shared.props\xE2\x80\xA6");

		//Just the ellipsis; narrower than that, nothing.
		AssertLabelShown(pFont, pLabel, iEllipsis, "\xE2\x80\xA6");
		AssertLabelShown(pFont, pLabel, iEllipsis - 1, "");

		//Wide again, the whole text; new text is fitted again at the same width.
		AssertLabelShown(pFont, pLabel, iFull + 10, "Shared.props, 2 projects");
		pLabel->SetText("Shared.props, 2 projects, every HCP65C816");
		AssertLabelShown(pFont, pLabel, pLabel->GetRequiredSize().x, "Shared.props, 2 projects, every HCP65C816");
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Shared.props, 2 projects,") + iEllipsis, "Shared.props, 2 projects,\xE2\x80\xA6");
		pLabel->SetText("Shared.props, 2 projects, every HCP65C816 configuration");
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Shared.props, 2 projects,") + iEllipsis, "Shared.props, 2 projects,\xE2\x80\xA6");

		//Turned off, the whole text again.
		pLabel->SetShortens(false);
		AssertString("Shared.props, 2 projects, every HCP65C816 configuration", pLabel->GetShownText());

		//A font without an ellipsis: three full stops.
		pFont = GenerateMenuFont(pTestWindow);
		pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Every configuration");
		pLabel->SetShortens(true);
		AssertLabelShown(pFont, pLabel, (int32)pFont->CalculateWidth("Every..."), "Every...");

		ValidateLabelObjects();

		pLabel = NULL;
		pFont = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
	}

	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// A window drawn into szDirectory with "Top\nBottom" in one multi-line
// label in a grid, or with bStacked each line a label of its own in the
// grid's rows; the grid is placed alike in both.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a window made and taken apart by hand, as each window test's is; what it draws is its own.
void DrawMultiLineLabel(char* szDirectory, bool bStacked)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFont>				pFont;
		Ptr<CFillContainer>		pFill;
		Ptr<CGridContainer>		pGrid;
		Ptr<CClearCanvasDraw>	pBackground;
		Ptr<CLabel>				pLabel;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 120, 80, szDirectory);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pBackground = OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)40, 60, 110));
		pTestWindow = OTMallocHeldByRoot<CWindow>("Label Window", &pNativeFactory, pTick, pBackground, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFont = ReadLabelFont();
		pGrid = OTMalloc<CGridContainer>(pTestWindow);
		if (bStacked)
		{
			pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Top");
			pLabel->SetAlignment(CSH_Left, CSV_Top);
			pGrid->AddComponent(pLabel, 0, 0);
			pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Bottom");
			pLabel->SetAlignment(CSH_Left, CSV_Top);
			pGrid->AddComponent(pLabel, 0, 1);
		}
		else
		{
			pLabel = OTMalloc<CLabel>(pTestWindow, pFont, "Top\nBottom");
			pLabel->SetMultiLine(true);
			pLabel->SetAlignment(CSH_Left, CSV_Top);
			pGrid->AddComponent(pLabel, 0, 0);
		}
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pFill->AddComponent(pGrid);
		pTestWindow->SetContainer(pFill);
		pTestWindow->Show();

		pLabel = NULL;
		pGrid = NULL;
		pFont = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pBackground = NULL;
	}
	pNativeFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A multi-line label draws each line a line below the last, as labels of
// each line stacked do.
//
//////////////////////////////////////////////////////////////////////////
void TestLabelMultiLineDrawn(void)
{
	CFileUtil	cFileUtil;
	char		szMulti[] = "Output" _FS_ "LabelMultiLine";
	char		szStacked[] = "Output" _FS_ "LabelStacked";

	cFileUtil.RemoveDir(szMulti);
	cFileUtil.MakeDir(szMulti);
	cFileUtil.RemoveDir(szStacked);
	cFileUtil.MakeDir(szStacked);

	DrawMultiLineLabel(szMulti, false);
	DrawMultiLineLabel(szStacked, true);
	AssertFile("Output" _FS_ "LabelStacked" _FS_ "Frame0.png", "Output" _FS_ "LabelMultiLine" _FS_ "Frame0.png");
	AssertLabelObjectsRemoved();

	cFileUtil.RemoveDir(szMulti);
	cFileUtil.RemoveDir(szStacked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLabel(void)
{
	BeginTests();
	ObjectsInit();

	TestLabelRequiredSize();
	TestLabelFillContainerAlignments();
	TestLabelRedraw();
	TestLabelMultiLineDrawn();
	TestLabelShortens();
	TestLabelSetTextLayout();
	TestLabelSetTextPaintsItself();
	TestLabelSetTextKeepsGlyphs();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
