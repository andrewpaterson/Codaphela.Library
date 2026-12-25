#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/TextArea.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/ImagePremultipliedBlend.h"
#include "SupportLib/ColourBlend.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/AssertFile.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "TestLabel.h"
#include "TestTextArea.h"
#include "TestTextAreaBackgrounds.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AssertTextAreaBackground(ETextAreaBackground eType, size uiStart, size uiEnd, STextAreaBackground* psBackground)
{
	AssertNotNull(psBackground);
	AssertInt(eType, psBackground->eType);
	AssertSize(uiStart, psBackground->uiStart);
	AssertSize(uiEnd, psBackground->uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Draws a tiled text area of szText in Cascadia Mono with the backgrounds
// fAddBackgrounds adds into szDirectory, made empty first.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: a window made and taken apart by hand, as each window test's is; what it draws is its own.
void DrawTextAreaBackgrounds(char* szDirectory, const char* szText, void(*fAddBackgrounds)(Ptr<CTextArea> pTextArea))
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CFillContainer>		pFill;
		Ptr<CClearCanvasDraw>	pBackground;
		Ptr<CTextArea>			pTextArea;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 320, 140, szDirectory);
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pBackground = OTMalloc<CClearCanvasDraw>(Set32BitColour((uint8)30, 31, 34));
		pTestWindow = OTMallocHeldByRoot<CWindow>("Text Area Window", &pNativeFactory, pTick, pBackground, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pFill = OTMalloc<CFillContainer>(pTestWindow);
		pTestWindow->SetContainer(pFill);

		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), szText);
		pTextArea->SetTiledText(true);
		pTextArea->SetColour(Set32BitColour((uint8)0xBC, (uint8)0xBE, (uint8)0xC4));
		fAddBackgrounds(pTextArea);
		pFill->AddComponent(pTextArea);

		pTestWindow->Show();

		pTextArea = NULL;
		pFill = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
		pBackground = NULL;
	}
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the text area as DrawTextAreaBackgrounds does and compares the
// frame with the expected one.
//
//////////////////////////////////////////////////////////////////////////
void AssertTextAreaBackgroundsDrawn(char* szDirectory, const char* szText, void(*fAddBackgrounds)(Ptr<CTextArea> pTextArea))
{
	CFileUtil	cFileUtil;
	CChars		szExpectedDirectory;

	DrawTextAreaBackgrounds(szDirectory, szText, fAddBackgrounds);
	szExpectedDirectory.Init(szDirectory);
	szExpectedDirectory.Replace("Output", "Input");
	AssertDirectory(szExpectedDirectory.Text(), szDirectory);
	szExpectedDirectory.Kill();
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Line backgrounds that skip a gap, ranges across lines, boundaries above
// a line and below the last, and the selection over them.
//
//////////////////////////////////////////////////////////////////////////
void AddCodeBackgrounds(Ptr<CTextArea> pTextArea)
{
	AssertTrue(pTextArea->SetLineGap(1, pTextArea->GetFont()->GetLineHeight()));
	AssertTrue(pTextArea->AddLineBackground(0, 3, Set32BitColour((uint8)0x29, (uint8)0x44, (uint8)0x36)));
	AssertTrue(pTextArea->AddBackground(13, 21, Set32BitColour((uint8)0x38, (uint8)0x6B, (uint8)0x4E)));		//aiValues
	AssertTrue(pTextArea->AddBackground(41, 67, Set32BitColour((uint8)0x5A, (uint8)0x3E, (uint8)0x8C)));		//int iTotal = 0; to return
	AssertTrue(pTextArea->AddLineBoundary(4, 2, Set32BitColour((uint8)0x80, (uint8)0x80, (uint8)0x80)));
	AssertTrue(pTextArea->AddLineBoundary(5, 2, Set32BitColour((uint8)0xC0, (uint8)0x40, (uint8)0x40)));
	AssertSize(5, pTextArea->NumBackgrounds());
	pTextArea->Select(4, 7);		//Sum
}


//////////////////////////////////////////////////////////////////////////
//
// Text with no characters still has a line: a background over it and
// boundaries above and below it.  Stretched, the text area is as wide as
// the window; otherwise it would have no width.
//
//////////////////////////////////////////////////////////////////////////
void AddEmptyBackgrounds(Ptr<CTextArea> pTextArea)
{
	pTextArea->SetAlignment(CSH_Stretch, CSV_Top);
	AssertTrue(pTextArea->AddLineBackground(0, 1, Set32BitColour((uint8)0x29, (uint8)0x44, (uint8)0x36)));
	AssertTrue(pTextArea->AddLineBoundary(0, 2, Set32BitColour((uint8)0x80, (uint8)0x80, (uint8)0x80)));
	AssertTrue(pTextArea->AddLineBoundary(1, 2, Set32BitColour((uint8)0xC0, (uint8)0x40, (uint8)0x40)));
}


//////////////////////////////////////////////////////////////////////////
//
// Shapes in the first two characters of each line, as a code editor's
// glyph column draws breakpoints: a filled circle, an outlined one, a
// filled diamond, an outlined one, and a yellow arrow outlined in black
// over a filled circle.  A shape with a negative outline isn't added.
//
//////////////////////////////////////////////////////////////////////////
void AddShapeBackgrounds(Ptr<CTextArea> pTextArea)
{
	ARGB32	sRed;

	sRed = Set32BitColour((uint8)0xE5, (uint8)0x51, (uint8)0x4F);
	AssertTrue(pTextArea->AddBackgroundShape(0, 2, TAS_Circle, 0, sRed));
	AssertTrue(pTextArea->AddBackgroundShape(4, 6, TAS_Circle, 1, sRed));
	AssertTrue(pTextArea->AddBackgroundShape(8, 10, TAS_Diamond, 0, sRed));
	AssertTrue(pTextArea->AddBackgroundShape(12, 14, TAS_Diamond, 1, sRed));
	AssertTrue(pTextArea->AddBackgroundShape(16, 18, TAS_Circle, 0, sRed));
	AssertTrue(pTextArea->AddBackgroundShape(16, 18, TAS_Arrow, 0, Set32BitColour((uint8)0xFF, (uint8)0xD8, (uint8)0x00)));
	AssertTrue(pTextArea->AddBackgroundShape(16, 18, TAS_Arrow, 1, Set32BitColour((uint8)0, (uint8)0, (uint8)0)));
	AssertFalse(pTextArea->AddBackgroundShape(0, 2, TAS_Circle, -1, sRed));
	AssertFalse(pTextArea->AddBackgroundShape(18, 30, TAS_Circle, 0, sRed));
	AssertSize(7, pTextArea->NumBackgrounds());
}


#define TEST_CEL_COLOUR		Set32BitColour((uint8)0xD0, (uint8)0x40, (uint8)0xA0)
#define TEST_CEL_INSET		3


//////////////////////////////////////////////////////////////////////////
//
// A cel iWidth by iHeight, clear but for a block of the test colour
// iInset in from each edge.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CreateTestBackgroundCel(int32 iWidth, int32 iHeight, int32 iInset)
{
	return CreateTestBackgroundCel(iWidth, iHeight, iInset, TEST_CEL_COLOUR);
}


//////////////////////////////////////////////////////////////////////////
//
// The same in sColour, its opacity as it is: straight, not premultiplied.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImageCel> CreateTestBackgroundCel(int32 iWidth, int32 iHeight, int32 iInset, ARGB32 sColour)
{
	Ptr<CImage>		pImage;
	CImageDraw		cDraw;

	pImage = OTMalloc<CImage>(iWidth, iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	pImage->Black();
	cDraw.Init(&pImage);
	cDraw.SetColour(sColour);
	cDraw.DrawBox(iInset, iInset, iWidth - 1 - iInset, iHeight - 1 - iInset, true);
	cDraw.Kill();
	return OTMalloc<CImageCel>(pImage);
}


//////////////////////////////////////////////////////////////////////////
//
// The size of the box of two of the text area's characters on a row.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetTestCelBox(Ptr<CTextArea> pTextArea)
{
	SInt32Vec2	sBox;

	sBox.Init((int32)pTextArea->GetFont()->CalculateWidth("ab"), pTextArea->GetFont()->GetLineHeight());
	return sBox;
}


//////////////////////////////////////////////////////////////////////////
//
// The first two characters of each line coloured as a range is.
//
//////////////////////////////////////////////////////////////////////////
void AddCelBoxRanges(Ptr<CTextArea> pTextArea)
{
	AssertTrue(pTextArea->AddBackground(0, 2, TEST_CEL_COLOUR));
	AssertTrue(pTextArea->AddBackground(5, 7, TEST_CEL_COLOUR));
}


//////////////////////////////////////////////////////////////////////////
//
// The same as cels the size of their boxes, one cel under both.
//
//////////////////////////////////////////////////////////////////////////
void AddCelBoxCels(Ptr<CTextArea> pTextArea)
{
	SInt32Vec2		sBox;
	Ptr<CImageCel>	pCel;

	sBox = GetTestCelBox(pTextArea);
	pCel = CreateTestBackgroundCel(sBox.x, sBox.y, 0);
	AssertTrue(pTextArea->AddBackgroundCel(0, 2, pCel));
	AssertTrue(pTextArea->AddBackgroundCel(5, 7, pCel));
	AssertSize(2, pTextArea->NumBackgrounds());
	AssertInt(TAS_Cel, pTextArea->GetBackground(0)->eShape);
	AssertSize(0, pTextArea->GetBackground(0)->uiCel);
	AssertSize(0, pTextArea->GetBackground(1)->uiCel);
}


//////////////////////////////////////////////////////////////////////////
//
// Cels the size of their boxes, a block inset in them.
//
//////////////////////////////////////////////////////////////////////////
void AddInsetCels(Ptr<CTextArea> pTextArea)
{
	SInt32Vec2		sBox;

	sBox = GetTestCelBox(pTextArea);
	AssertTrue(pTextArea->AddBackgroundCel(0, 2, CreateTestBackgroundCel(sBox.x, sBox.y, TEST_CEL_INSET)));
	AssertTrue(pTextArea->AddBackgroundCel(5, 7, CreateTestBackgroundCel(sBox.x, sBox.y, TEST_CEL_INSET)));
	AssertSize(1, pTextArea->GetBackground(1)->uiCel);
}


//////////////////////////////////////////////////////////////////////////
//
// The blocks alone as smaller cels, which are centred in their boxes.
//
//////////////////////////////////////////////////////////////////////////
void AddSmallCels(Ptr<CTextArea> pTextArea)
{
	SInt32Vec2		sBox;
	Ptr<CImageCel>	pCel;

	sBox = GetTestCelBox(pTextArea);
	pCel = CreateTestBackgroundCel(sBox.x - 2 * TEST_CEL_INSET, sBox.y - 2 * TEST_CEL_INSET, 0);
	AssertTrue(pTextArea->AddBackgroundCel(0, 2, pCel));
	AssertTrue(pTextArea->AddBackgroundCel(5, 7, pCel));
}


//////////////////////////////////////////////////////////////////////////
//
// Cels the size of their boxes, the test colour half opaque, premultiplied.
//
//////////////////////////////////////////////////////////////////////////
void AddHalfOpaqueCels(Ptr<CTextArea> pTextArea)
{
	SInt32Vec2		sBox;
	Ptr<CImageCel>	pCel;

	sBox = GetTestCelBox(pTextArea);
	pCel = PremultiplyImageCel(CreateTestBackgroundCel(sBox.x, sBox.y, 0, Set32BitColour((uint8)0xD0, (uint8)0x40, (uint8)0xA0, (uint8)0x80)));
	AssertTrue(pCel.IsNotNull());
	AssertTrue(pTextArea->AddBackgroundCel(0, 2, pCel));
	AssertTrue(pTextArea->AddBackgroundCel(5, 7, pCel));
}


//////////////////////////////////////////////////////////////////////////
//
// Opaque cels of what the half opaque ones blend to over the window's
// background (30, 31, 34), as a premultiplied blend works it out.
//
//////////////////////////////////////////////////////////////////////////
void AddBlendedCels(Ptr<CTextArea> pTextArea)
{
	SInt32Vec2		sBox;
	Ptr<CImageCel>	pCel;
	ARGB32			sBlended;

	sBox = GetTestCelBox(pTextArea);
	sBlended = Set32BitColour(BlendPremultipliedByte((0xD0 * 0x80 + 127) / 255, 30, 0x7F), BlendPremultipliedByte((0x40 * 0x80 + 127) / 255, 31, 0x7F), BlendPremultipliedByte((0xA0 * 0x80 + 127) / 255, 34, 0x7F));
	pCel = CreateTestBackgroundCel(sBox.x, sBox.y, 0, sBlended);
	AssertTrue(pTextArea->AddBackgroundCel(0, 2, pCel));
	AssertTrue(pTextArea->AddBackgroundCel(5, 7, pCel));
}


//////////////////////////////////////////////////////////////////////////
//
// A cel background is drawn at its own size centred in its range's box:
// one the box's size covers it as a range background does, and a smaller
// one sits as far in from each side.  A cel premultiplied by its opacity
// blends as that opacity says: a half opaque one as the colour it makes
// (under spaces: text drawn over it may round a step differently).
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaBackgroundsCels(void)
{
	CFileUtil	cFileUtil;
	char		szRanges[] = "Output" _FS_ "TextAreaCelRanges";
	char		szBoxes[] = "Output" _FS_ "TextAreaCelBoxes";
	char		szInset[] = "Output" _FS_ "TextAreaCelInset";
	char		szSmall[] = "Output" _FS_ "TextAreaCelSmall";
	char		szHalf[] = "Output" _FS_ "TextAreaCelHalf";
	char		szBlended[] = "Output" _FS_ "TextAreaCelBlended";

	DrawTextAreaBackgrounds(szRanges, "ab c\nab d", AddCelBoxRanges);
	DrawTextAreaBackgrounds(szBoxes, "ab c\nab d", AddCelBoxCels);
	AssertFile("Output" _FS_ "TextAreaCelRanges" _FS_ "Frame0.png", "Output" _FS_ "TextAreaCelBoxes" _FS_ "Frame0.png");
	DrawTextAreaBackgrounds(szInset, "ab c\nab d", AddInsetCels);
	DrawTextAreaBackgrounds(szSmall, "ab c\nab d", AddSmallCels);
	AssertFile("Output" _FS_ "TextAreaCelInset" _FS_ "Frame0.png", "Output" _FS_ "TextAreaCelSmall" _FS_ "Frame0.png");
	DrawTextAreaBackgrounds(szHalf, "   c\n   d", AddHalfOpaqueCels);
	DrawTextAreaBackgrounds(szBlended, "   c\n   d", AddBlendedCels);
	AssertFile("Output" _FS_ "TextAreaCelBlended" _FS_ "Frame0.png", "Output" _FS_ "TextAreaCelHalf" _FS_ "Frame0.png");
	cFileUtil.RemoveDir(szHalf);
	cFileUtil.RemoveDir(szBlended);
	cFileUtil.RemoveDir(szRanges);
	cFileUtil.RemoveDir(szBoxes);
	cFileUtil.RemoveDir(szInset);
	cFileUtil.RemoveDir(szSmall);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaBackgroundsDraw(void)
{
	char	szCode[] = "Output" _FS_ "TextAreaBackgrounds";
	char	szEmpty[] = "Output" _FS_ "TextAreaBackgroundsEmpty";
	char	szShapes[] = "Output" _FS_ "TextAreaBackgroundShapes";

	AssertTextAreaBackgroundsDrawn(szCode, "int Sum(int* aiValues, int iCount)\n{\n    int iTotal = 0;\n    return iTotal;\n}", AddCodeBackgrounds);
	AssertTextAreaBackgroundsDrawn(szEmpty, "", AddEmptyBackgrounds);
	AssertTextAreaBackgroundsDrawn(szShapes, "  a\n  b\n  c\n  d\n  e", AddShapeBackgrounds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaBackgroundsAdd(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTextArea>			pTextArea;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;

		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Text Area Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "aaa\nbbb");
		pTestWindow->SetContainer(pTextArea);

		//Out of the text is refused; nothing at all is accepted and ignored.
		AssertFalse(pTextArea->AddBackground(5, 4, 0));
		AssertFalse(pTextArea->AddBackground(0, 8, 0));
		AssertTrue(pTextArea->AddBackground(2, 2, 0));
		AssertFalse(pTextArea->AddLineBackground(1, 0, 0));
		AssertFalse(pTextArea->AddLineBackground(0, 3, 0));
		AssertTrue(pTextArea->AddLineBackground(1, 1, 0));
		AssertFalse(pTextArea->AddLineBoundary(3, 1, 0));
		AssertFalse(pTextArea->AddLineBoundary(0, 0, 0));
		AssertSize(0, pTextArea->NumBackgrounds());

		AssertTrue(pTextArea->AddBackground(0, 7, 0));
		AssertTrue(pTextArea->AddLineBackground(0, 2, 0));
		AssertTrue(pTextArea->AddLineBoundary(2, 1, 0));
		AssertSize(3, pTextArea->NumBackgrounds());
		AssertTextAreaBackground(TAB_Range, 0, 7, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 0, 2, pTextArea->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 2, 2, pTextArea->GetBackground(2));
		AssertNull(pTextArea->GetBackground(3));
		pTestWindow->Layout();

		pTextArea->ClearBackgrounds();
		AssertSize(0, pTextArea->NumBackgrounds());

		//A cel is refused out of the text or with none; nothing at all is accepted and ignored.
		AssertFalse(pTextArea->AddBackgroundCel(5, 4, CreateTestBackgroundCel(4, 4, 0)));
		AssertFalse(pTextArea->AddBackgroundCel(0, 8, CreateTestBackgroundCel(4, 4, 0)));
		AssertFalse(pTextArea->AddBackgroundCel(0, 1, Ptr<CImageCel>()));
		AssertTrue(pTextArea->AddBackgroundCel(1, 1, CreateTestBackgroundCel(4, 4, 0)));
		AssertSize(0, pTextArea->NumBackgrounds());
		AssertTrue(pTextArea->AddBackgroundCel(0, 1, CreateTestBackgroundCel(4, 4, 0)));
		AssertTextAreaBackground(TAB_Range, 0, 1, pTextArea->GetBackground(0));
		pTestWindow->Layout();
		pTextArea->ClearBackgrounds();
		AssertSize(0, pTextArea->NumBackgrounds());

		//Setting the text removes them.
		AssertTrue(pTextArea->AddBackground(0, 1, 0));
		pTextArea->SetText("ccc");
		AssertSize(0, pTextArea->NumBackgrounds());

		//Text with no characters has a line.
		pTextArea->SetText("");
		AssertTrue(pTextArea->AddLineBackground(0, 1, 0));
		AssertTrue(pTextArea->AddLineBoundary(1, 1, 0));
		AssertFalse(pTextArea->AddLineBoundary(2, 1, 0));

		pTextArea = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Ranges move with the text and grow with text put strictly inside them.
// Line backgrounds and boundaries stay with their lines as gaps do.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaBackgroundsEdit(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTextArea>			pTextArea;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;

		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Text Area Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		//Lines: aaa 0-2, bbb 4-6, ccc 8-10, ddd 12-14.
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "aaa\nbbb\nccc\nddd");
		pTestWindow->SetContainer(pTextArea);
		AssertTrue(pTextArea->AddBackground(5, 10, 0));
		AssertTrue(pTextArea->AddLineBackground(1, 3, 0));
		AssertTrue(pTextArea->AddLineBoundary(2, 1, 0));

		//Inside the range it grows; no lines are put in.
		pTextArea->SetCaretPosition(6);
		pTextArea->GetEditing()->Paste("XY");
		AssertString("aaa\nbbXYb\nccc\nddd", pTextArea->GetText());
		AssertTextAreaBackground(TAB_Range, 5, 12, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 1, 3, pTextArea->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 2, 2, pTextArea->GetBackground(2));

		//At the range's start and end it doesn't.
		pTextArea->SetCaretPosition(5);
		pTextArea->GetEditing()->Paste("<");
		pTextArea->SetCaretPosition(13);
		pTextArea->GetEditing()->Paste(">");
		AssertString("aaa\nb<bXYb\ncc>c\nddd", pTextArea->GetText());
		AssertTextAreaBackground(TAB_Range, 6, 13, pTextArea->GetBackground(0));

		//A line put in at the start of line 1 pushes the lines down.
		pTextArea->SetCaretPosition(4);
		pTextArea->GetEditing()->Paste("Z\n");
		AssertString("aaa\nZ\nb<bXYb\ncc>c\nddd", pTextArea->GetText());
		AssertTextAreaBackground(TAB_Range, 8, 15, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 2, 4, pTextArea->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 3, 3, pTextArea->GetBackground(2));

		//A line put in inside the line background grows it.
		pTextArea->SetCaretPosition(9);
		pTextArea->GetEditing()->Paste("\n");
		AssertString("aaa\nZ\nb<b\nXYb\ncc>c\nddd", pTextArea->GetText());
		AssertTextAreaBackground(TAB_Range, 8, 16, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 2, 5, pTextArea->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 4, 4, pTextArea->GetBackground(2));

		//Deleting line 1 whole moves everything back up.
		pTextArea->Select(4, 6);
		pTextArea->GetEditing()->Delete();
		AssertString("aaa\nb<b\nXYb\ncc>c\nddd", pTextArea->GetText());
		AssertTextAreaBackground(TAB_Range, 6, 14, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 1, 4, pTextArea->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 3, 3, pTextArea->GetBackground(2));

		//Joining line 2 onto line 1 shrinks the line background, and the boundary above line 3 stays above it.
		pTextArea->SetCaretPosition(7);
		pTextArea->GetEditing()->Delete();
		AssertString("aaa\nb<bXYb\ncc>c\nddd", pTextArea->GetText());
		AssertTextAreaBackground(TAB_Range, 6, 13, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Lines, 1, 3, pTextArea->GetBackground(1));
		AssertTextAreaBackground(TAB_Boundary, 2, 2, pTextArea->GetBackground(2));

		//Deleting the lines a line background is on removes it, and the range in them goes too.
		pTextArea->Select(4, 16);
		pTextArea->GetEditing()->Delete();
		AssertString("aaa\nddd", pTextArea->GetText());
		AssertSize(1, pTextArea->NumBackgrounds());
		AssertTextAreaBackground(TAB_Boundary, 1, 1, pTextArea->GetBackground(0));

		//A boundary below the last line moves down with lines put in at the end.
		AssertTrue(pTextArea->AddLineBoundary(2, 1, 0));
		pTextArea->SetCaretPosition(7);
		pTextArea->GetEditing()->Paste("\neee");
		AssertTextAreaBackground(TAB_Boundary, 1, 1, pTextArea->GetBackground(0));
		AssertTextAreaBackground(TAB_Boundary, 3, 3, pTextArea->GetBackground(1));
		pTestWindow->Layout();

		pTextArea = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//////////////////////////////////////////////////////////////////////////
//
// The caret's line, when it is highlighted, follows the caret as it moves
// and as lines are put in and taken out above it.  It isn't one of the
// backgrounds.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaBackgroundsCaretLine(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTextArea>			pTextArea;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;

		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Text Area Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		//Lines: aaa 0-2, bbb 4-6, ccc 8-10, ddd 12-14.  Off until it is shown.
		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "aaa\nbbb\nccc\nddd");
		pTestWindow->SetContainer(pTextArea);
		AssertFalse(pTextArea->IsCaretLineShown());
		pTextArea->SetCaretPosition(9);
		pTextArea->SetCaretLine(true, Set32BitColour((uint8)0x26, (uint8)0x28, (uint8)0x2E));
		AssertTrue(pTextArea->IsCaretLineShown());
		AssertSize(2, pTextArea->GetCaretLine());
		AssertSize(0, pTextArea->NumBackgrounds());

		//Moved by the caret, a selection's end and the keys.
		pTextArea->SetCaretPosition(1);
		AssertSize(0, pTextArea->GetCaretLine());
		pTextArea->Select(2, 13);
		AssertSize(3, pTextArea->GetCaretLine());
		pTextArea->SetCaretPosition(5);
		pTextArea->GetEditing()->Down();
		AssertSize(2, pTextArea->GetCaretLine());

		//A line put in above moves it down; taking it out moves it back.
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Paste("Z\n");
		AssertSize(1, pTextArea->GetCaretLine());
		pTextArea->SetCaretPosition(11);
		AssertSize(3, pTextArea->GetCaretLine());
		pTextArea->Select(0, 2);
		pTextArea->GetEditing()->Delete();
		AssertSize(0, pTextArea->GetCaretLine());
		pTestWindow->Layout();

		//Not shown, it stays where it was.
		pTextArea->SetCaretLine(false, 0);
		AssertFalse(pTextArea->IsCaretLineShown());
		pTextArea->SetCaretPosition(13);
		AssertSize(0, pTextArea->GetCaretLine());

		pTextArea = NULL;
		ORoot()->Remove(pTestWindow);
		pTestWindow = NULL;
		pTick = NULL;
	}
	pNativeFactory = NULL;
	AssertLabelObjectsRemoved();
}


//Counts the edits it is told of, and the lines they put in and took out.
class CTestTextAreaDocumentListener : public CTextDocumentListener
{
public:
	size	muiInserted;
	size	muiRemoved;
	size	muiLines;

	void Init(void) { muiInserted = 0; muiRemoved = 0; muiLines = 0; }
	void DocumentChanged(STextDocumentChange* psChange) override
	{
		if (psChange->eChange == TDC_Inserted)
		{
			muiInserted++;
		}
		else
		{
			muiRemoved++;
		}
		muiLines += psChange->uiLines;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A listener added to a text area is told its edits, as what it anchors
// to the text is, until it is removed.  Setting the text isn't an edit.
//
//////////////////////////////////////////////////////////////////////////
void TestTextAreaBackgroundsDocumentListener(void)
{
	Ptr<CWinRefWindowFactory>		pNativeFactory;
	CTestTextAreaDocumentListener	cListener;

	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 200, 100, (char*)NULL);
	{
		Ptr<CWindow>			pTestWindow;
		Ptr<CTextArea>			pTextArea;
		Ptr<CTickTestRefWindow>	pTick;
		SDataTestRefWindow		cData;
		CPointer				pNull;

		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pTestWindow = OTMallocHeldByRoot<CWindow>("Text Area Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		pTextArea = OTMalloc<CTextArea>(pTestWindow, CreateTestTheme(Ptr<CFont>()), CreateMonoTextAreaFamily(15.0f), "aaa\nbbb\nccc");
		pTestWindow->SetContainer(pTextArea);
		cListener.Init();
		pTextArea->AddDocumentListener(&cListener);

		pTextArea->SetCaretPosition(4);
		pTextArea->GetEditing()->Paste("Z\n");
		pTextArea->Select(0, 4);
		pTextArea->GetEditing()->Delete();
		AssertSize(1, cListener.muiInserted);
		AssertSize(1, cListener.muiRemoved);
		AssertSize(2, cListener.muiLines);

		pTextArea->SetText("ddd");
		AssertSize(1, cListener.muiInserted);
		AssertSize(1, cListener.muiRemoved);

		pTextArea->RemoveDocumentListener(&cListener);
		pTextArea->SetCaretPosition(0);
		pTextArea->GetEditing()->Paste("\n");
		AssertSize(1, cListener.muiInserted);
		pTestWindow->Layout();

		pTextArea = NULL;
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
void TestTextAreaBackgrounds(void)
{
	BeginTests();
	ObjectsInit();

	TestTextAreaBackgroundsDraw();
	TestTextAreaBackgroundsCels();
	TestTextAreaBackgroundsAdd();
	TestTextAreaBackgroundsEdit();
	TestTextAreaBackgroundsCaretLine();
	TestTextAreaBackgroundsDocumentListener();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}
