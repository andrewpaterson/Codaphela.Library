#include "BaseLib/FileUtil.h"
#include "SupportLib/Diagram.h"
#include "SupportLib/DiagramFonts.h"
#include "SupportLib/DiagramLayout.h"
#include "SupportLib/DiagramPaint.h"
#include "TestLib/Assert.h"


#define TEST_DIAGRAM_PAINT_FONTS	"Input" _FS_ "Fonts"


//A painter that counts what it is given, in order.
class CTestDiagramCounter : public CDiagramPainter
{
public:
	CChars		mszOrder;		//L a line, B a box, P a path, T a text, A a line's label.
	size		mauiParts[DP_NumParts];
	int32		miLastBaseline;

	void	Init(void);
	void	Kill(void);

	void	BeginLine(SDiagramLine* psLine) override;
	void	EndLine(SDiagramLine* psLine) override;
	void	BeginBox(SDiagramBox* psBox) override;
	void	EndBox(SDiagramBox* psBox) override;
	void	Path(CVectorPath* pcPath, EDiagramPart ePart) override;
	void	Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) override;
	void	LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) override;
};


void CTestDiagramCounter::Init(void)
{
	size	i;

	mszOrder.Init();
	for (i = 0; i < DP_NumParts; i++)
	{
		mauiParts[i] = 0;
	}
	miLastBaseline = 0;
}


void CTestDiagramCounter::Kill(void) { mszOrder.Kill(); }
void CTestDiagramCounter::BeginLine(SDiagramLine* psLine) { mszOrder.Append("L("); }
void CTestDiagramCounter::EndLine(SDiagramLine* psLine) { mszOrder.Append(")"); }
void CTestDiagramCounter::BeginBox(SDiagramBox* psBox) { mszOrder.Append("B("); }
void CTestDiagramCounter::EndBox(SDiagramBox* psBox) { mszOrder.Append(")"); }
void CTestDiagramCounter::Path(CVectorPath* pcPath, EDiagramPart ePart) { mszOrder.Append("P"); mauiParts[ePart]++; }
void CTestDiagramCounter::Text(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont, EDiagramTextKind eKind, EDiagramAnchor eAnchor) { mszOrder.Append("T"); miLastBaseline = iBaseline; }
void CTestDiagramCounter::LineLabel(int32 iX, int32 iBaseline, const char* szText, EDiagramFont eFont) { mszOrder.Append("A"); }


//////////////////////////////////////////////////////////////////////////
//
// A class held through a field and the class holding it: the line, under
// the boxes, is its stroke and its arrowheads (a hollow one's inside and
// its outline); each box its border, its inside, a rule for its separator
// and its text lines; then the label the layout placed beside the line,
// over the boxes, its halo and its text.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramPaintParts(void)
{
	CDiagram			cDiagram;
	CDiagramFonts		cFonts;
	CDiagramLayout		cLayout;
	CTestDiagramCounter	cCounter;
	SDiagramBudget		sBudget;
	size				uiMap;
	size				uiImage;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_PAINT_FONTS));
	cDiagram.Init();
	uiMap = cDiagram.AddBox("CSpriteMap", DBS_Centre);
	cDiagram.AddText(uiMap, "CSpriteMap", DF_TextBold, DTK_Title);
	cDiagram.AddText(uiMap, "", DF_Code, DTK_Separator);
	cDiagram.AddText(uiMap, "mpViewport", DF_Code, DTK_Member);
	uiImage = cDiagram.AddLabelBox("CImage", "CImage");
	cDiagram.AddLine(uiMap, uiImage, DLS_Holds, DA_HollowTriangle, DA_Diamond, "mpViewport");
	sBudget.InitSite(GD_TopToBottom, false);
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));

	cCounter.Init();
	PaintDiagram(&cDiagram, &cFonts, SInt32Vec2(0, 0), &cCounter);
	AssertString("L(PPPP)B(PPTPT)B(PPT)PA", cCounter.mszOrder.Text());
	AssertSize(1, cCounter.mauiParts[DP_Stroke]);
	AssertSize(2, cCounter.mauiParts[DP_Arrow]);
	AssertSize(1, cCounter.mauiParts[DP_Hollow]);
	AssertSize(3, cCounter.mauiParts[DP_Border]);
	AssertSize(2, cCounter.mauiParts[DP_Fill]);
	AssertInt(cDiagram.GetBox(uiImage)->sPosition.y + cDiagram.GetBox(uiImage)->asTexts.Get(0)->iTop + cFonts.GetAscent(DF_Text), cCounter.miLastBaseline);
	cCounter.Kill();

	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A flowchart's node is a box of its label's lines.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramPaintLabelBox(void)
{
	CDiagram	cDiagram;
	size		uiBox;

	cDiagram.Init();
	uiBox = cDiagram.AddLabelBox("gen", "Generator\nclasses, templates");
	AssertSize(2, cDiagram.NumShown(uiBox));
	AssertString("gen", cDiagram.GetBox(uiBox)->szSymbol.Text());
	AssertString("classes, templates", cDiagram.GetShown(uiBox, 1)->szText.Text());
	AssertInt(DTK_Label, cDiagram.GetShown(uiBox, 1)->uiKind);
	AssertInt(DF_Text, cDiagram.GetShown(uiBox, 1)->uiFont);
	cDiagram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line's glyphs as outlines: within its measured width, its capitals
// above the baseline by about their height and a descender below it; the
// pen moves by the advance widths MeasureWidth adds.  No path from a font
// that isn't loaded.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramPaintTextPath(void)
{
	CDiagramFonts	cFonts;
	CVectorPath		cPath;
	int32			iWidth;

	cFonts.Init();
	cPath.Init();
	AssertFalse(cFonts.AddTextPath(&cPath, DF_Text, "Hg", 0, 100));
	AssertSize(0, cPath.NumSegments());
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_PAINT_FONTS));

	AssertTrue(cFonts.AddTextPath(&cPath, DF_Text, "Hg", 10, 100));
	AssertTrue(cPath.NumSegments() > 10);
	cPath.CalculateBounds();
	iWidth = cFonts.MeasureWidth(DF_Text, "Hg");
	AssertTrue(cPath.GetMinimum()->x >= 10);
	AssertTrue(cPath.GetMaximum()->x <= 10 + iWidth);
	AssertTrue(cPath.GetMinimum()->y < 100 - 40);		//The H's top: a capital is about 0.73em, 46 units.
	AssertTrue(cPath.GetMinimum()->y > 100 - cFonts.GetAscent(DF_Text));
	AssertTrue(cPath.GetMaximum()->y > 100 + 8);		//The g's descender.
	cPath.Kill();

	//The second glyph starts where the first's advance ends.
	cPath.Init();
	AssertTrue(cFonts.AddTextPath(&cPath, DF_Code, "i", 0, 0));
	cPath.CalculateBounds();
	iWidth = cFonts.MeasureWidth(DF_Code, "i");
	cPath.Kill();
	cPath.Init();
	AssertTrue(cFonts.AddTextPath(&cPath, DF_Code, " i", 0, 0));
	cPath.CalculateBounds();
	AssertTrue(cPath.GetMinimum()->x >= iWidth - 1);
	cPath.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramPaint(void)
{
	BeginTests();

	TestDiagramPaintParts();
	TestDiagramPaintLabelBox();
	TestDiagramPaintTextPath();

	TestStatistics();
}
