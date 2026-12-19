#include "BaseLib/FileUtil.h"
#include "SupportLib/DiagramLayout.h"
#include "SupportLib/DiagramSVG.h"
#include "TestLib/Assert.h"


#define TEST_DIAGRAM_FONTS	"Input" _FS_ "Fonts"


//////////////////////////////////////////////////////////////////////////
//
// Whether two segments cross or touch, their shared ends aside.
//
//////////////////////////////////////////////////////////////////////////
static bool DiagramSegmentsMeet(SInt32Vec2* psA, SInt32Vec2* psB, SInt32Vec2* psC, SInt32Vec2* psD)
{
	int64	iD1;
	int64	iD2;
	int64	iD3;
	int64	iD4;

	if (((psA->x == psC->x) && (psA->y == psC->y)) || ((psA->x == psD->x) && (psA->y == psD->y)) ||
		((psB->x == psC->x) && (psB->y == psC->y)) || ((psB->x == psD->x) && (psB->y == psD->y)))
	{
		return false;
	}
	iD1 = (int64)(psD->x - psC->x) * (psA->y - psC->y) - (int64)(psD->y - psC->y) * (psA->x - psC->x);
	iD2 = (int64)(psD->x - psC->x) * (psB->y - psC->y) - (int64)(psD->y - psC->y) * (psB->x - psC->x);
	iD3 = (int64)(psB->x - psA->x) * (psC->y - psA->y) - (int64)(psB->y - psA->y) * (psC->x - psA->x);
	iD4 = (int64)(psB->x - psA->x) * (psD->y - psA->y) - (int64)(psB->y - psA->y) * (psD->x - psA->x);
	return (((iD1 > 0) && (iD2 < 0)) || ((iD1 < 0) && (iD2 > 0))) && (((iD3 > 0) && (iD4 < 0)) || ((iD3 < 0) && (iD4 > 0)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a segment passes through a box's inside (its edges aside):
// either end inside, or crossing one of its sides.
//
//////////////////////////////////////////////////////////////////////////
static bool DiagramSegmentInBox(SInt32Vec2* psA, SInt32Vec2* psB, SDiagramBox* psBox)
{
	SInt32Vec2	asCorners[4];
	int32		iLeft;
	int32		iTop;
	int32		iRight;
	int32		iBottom;
	int			i;

	iLeft = psBox->sPosition.x + 1;
	iTop = psBox->sPosition.y + 1;
	iRight = psBox->sPosition.x + psBox->sSize.x - 1;
	iBottom = psBox->sPosition.y + psBox->sSize.y - 1;
	if (((psA->x >= iLeft) && (psA->x <= iRight) && (psA->y >= iTop) && (psA->y <= iBottom)) ||
		((psB->x >= iLeft) && (psB->x <= iRight) && (psB->y >= iTop) && (psB->y <= iBottom)))
	{
		return true;
	}
	asCorners[0] = SInt32Vec2(iLeft, iTop);
	asCorners[1] = SInt32Vec2(iRight, iTop);
	asCorners[2] = SInt32Vec2(iRight, iBottom);
	asCorners[3] = SInt32Vec2(iLeft, iBottom);
	for (i = 0; i < 4; i++)
	{
		if (DiagramSegmentsMeet(psA, psB, &asCorners[i], &asCorners[(i + 1) % 4]))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The properties every laid out diagram has: no two boxes overlap, no
// line passes through a box but its own two's edges, every shown line of
// text fits its box, and (if bNoCrossings) no two lines cross.
//
//////////////////////////////////////////////////////////////////////////
static void AssertDiagramProperties(CDiagram* pcDiagram, bool bNoCrossings)
{
	SDiagramBox*	psA;
	SDiagramBox*	psB;
	SDiagramLine*	psLine;
	SDiagramLine*	psOther;
	SDiagramText*	psText;
	size			i;
	size			j;
	size			k;
	size			l;
	bool			bApart;

	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psA = pcDiagram->GetBox(i);
		AssertTrue(psA->bPlaced);
		for (j = i + 1; j < pcDiagram->NumBoxes(); j++)
		{
			psB = pcDiagram->GetBox(j);
			bApart = (psA->sPosition.x + psA->sSize.x <= psB->sPosition.x) || (psB->sPosition.x + psB->sSize.x <= psA->sPosition.x) ||
					 (psA->sPosition.y + psA->sSize.y <= psB->sPosition.y) || (psB->sPosition.y + psB->sSize.y <= psA->sPosition.y);
			AssertTrue(bApart);
		}
		for (j = 0; j < psA->asTexts.NumElements(); j++)
		{
			psText = psA->asTexts.Get(j);
			if (psText->iDetail <= psA->iDetail)
			{
				AssertTrue(psText->iWidth + 2 * DIAGRAM_PADDING_X <= psA->sSize.x);
				AssertTrue(psText->iTop + psText->iHeight + DIAGRAM_PADDING_Y <= psA->sSize.y);
			}
		}
	}

	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		psLine = pcDiagram->GetLine(i);
		for (k = 1; k < psLine->asPoints.NumElements(); k++)
		{
			for (j = 0; j < pcDiagram->NumBoxes(); j++)
			{
				if ((j != psLine->uiFrom) && (j != psLine->uiTo))
				{
					AssertFalse(DiagramSegmentInBox(psLine->asPoints.Get(k - 1), psLine->asPoints.Get(k), pcDiagram->GetBox(j)));
				}
			}
			if (!bNoCrossings)
			{
				continue;
			}
			for (j = i + 1; j < pcDiagram->NumLines(); j++)
			{
				psOther = pcDiagram->GetLine(j);
				for (l = 1; l < psOther->asPoints.NumElements(); l++)
				{
					AssertFalse(DiagramSegmentsMeet(psLine->asPoints.Get(k - 1), psLine->asPoints.Get(k), psOther->asPoints.Get(l - 1), psOther->asPoints.Get(l)));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box for each label, its lines split at <br> as Mermaid's are.
//
//////////////////////////////////////////////////////////////////////////
static size AddDiagramFlowBox(CDiagram* pcDiagram, const char* szId, const char* szLabel)
{
	CArrayChars	aszLines;
	CChars		szText;
	size		uiBox;
	size		i;

	uiBox = pcDiagram->AddBox(szId, DBS_Box);
	szText.Init(szLabel);
	szText.Replace("<br>", "\n");
	aszLines.Init();
	szText.Split(&aszLines, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pcDiagram->AddText(uiBox, aszLines.GetText(i), DF_Text, DTK_Label);
	}
	aszLines.Kill();
	szText.Kill();
	return uiBox;
}


//////////////////////////////////////////////////////////////////////////
//
// The compiler page's flowchart (compiler/index.md), as its Mermaid has
// it: left to right.
//
//////////////////////////////////////////////////////////////////////////
static void MakeDiagramCompiler(CDiagram* pcDiagram)
{
	static const char*	aaszNodes[][2] = { { "src", "C++ sources<br>.cpp .h" }, { "pp", "Preprocessor" }, { "parse", "Parser<br>syntax tree" },
										   { "gen", "Generator<br>classes, templates,<br>overloads, types" }, { "fe", "IR front end<br>function bodies to IR" },
										   { "opt", "Optimiser<br>and inliner" }, { "be816", "W65C816<br>back end" }, { "be64", "65C64<br>back end" },
										   { "asm816", "W65C816<br>assembler" }, { "asm64", "65C64<br>assembler" }, { "hand", ".asm sources" },
										   { "obj", "Objects" }, { "lib", "Libc65 and<br>runtime" }, { "link", "Linker" },
										   { "out", "Executable, ROM image,<br>module or loaded program" } };
	static const int	aiEdges[][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 5, 7 }, { 6, 8 }, { 7, 9 }, { 10, 8 }, { 10, 9 },
										 { 8, 11 }, { 9, 11 }, { 12, 13 }, { 11, 13 }, { 13, 14 } };
	size				i;

	pcDiagram->Init();
	for (i = 0; i < sizeof(aaszNodes) / sizeof(aaszNodes[0]); i++)
	{
		AddDiagramFlowBox(pcDiagram, aaszNodes[i][0], aaszNodes[i][1]);
	}
	for (i = 0; i < sizeof(aiEdges) / sizeof(aiEdges[0]); i++)
	{
		pcDiagram->AddLine(aiEdges[i][0], aiEdges[i][1], DLS_Flow, DA_Triangle);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// In the website's column the compiler's chain, too wide left to right,
// turns top to bottom and fits; nothing overlaps or crosses and every
// label fits.  In a wide editor tab it stays left to right.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayoutCompiler(void)
{
	CDiagram		cDiagram;
	CDiagramFonts	cFonts;
	CDiagramLayout	cLayout;
	CSVGWriter		cWriter;
	CFileUtil		cFileUtil;
	SDiagramBudget	sBudget;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_FONTS));
	AssertTrue(cFonts.MeasureWidth(DF_Text, "Linker") > 0);
	AssertTrue(cFonts.MeasureWidth(DF_TextBold, "Linker") > cFonts.MeasureWidth(DF_Text, "Linker"));
	AssertInt(cFonts.MeasureWidth(DF_Code, "iiii"), cFonts.MeasureWidth(DF_Code, "MMMM"));

	MakeDiagramCompiler(&cDiagram);
	sBudget.iWidth = DIAGRAM_SITE_WIDTH;
	sBudget.iHeight = 0;
	sBudget.eDirection = GD_LeftToRight;
	sBudget.bTurn = true;
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));
	AssertInt(GD_TopToBottom, cLayout.GetDirection());
	AssertSize(0, cLayout.NumWrapped());
	AssertTrue(cLayout.GetSize().x <= DIAGRAM_SITE_WIDTH);
	AssertDiagramProperties(&cDiagram, true);
	AssertTrue(cDiagram.GetBox(cDiagram.FindBox("src"))->sPosition.y < cDiagram.GetBox(cDiagram.FindBox("out"))->sPosition.y);

	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, &cFonts, "The compiler's stages", &cWriter);
	cFileUtil.MakeDir("Output" _FS_ "SVG");
	AssertTrue(cWriter.Write("Output" _FS_ "SVG" _FS_ "Compiler.svg"));
	cWriter.Kill();
	cLayout.Kill();
	cDiagram.Kill();

	MakeDiagramCompiler(&cDiagram);
	sBudget.iWidth = 240 * DIAGRAM_UNITS_PER_EM;
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));
	AssertInt(GD_LeftToRight, cLayout.GetDirection());
	AssertDiagramProperties(&cDiagram, true);
	AssertTrue(cDiagram.GetBox(cDiagram.FindBox("src"))->sPosition.x < cDiagram.GetBox(cDiagram.FindBox("out"))->sPosition.x);
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// SupportLib's vector drawing flowchart (supportlib/images.md): lines
// that skip a layer cross it straight, between its boxes, so no line
// passes through a box; nothing overlaps and every label fits.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayoutLongLines(void)
{
	static const char*	aaszNodes[][2] = { { "draw", "CImageDraw<br>strokes, polylines, circles,<br>rings, polygons, paths" },
										   { "shapes", "VectorShapes.h<br>the stroke builder, arc strokes,<br>rings, sectors, rectangles" },
										   { "geometry", "CGeometryMap<br>lines, polylines,<br>circles, polygons" },
										   { "gerber", "GerberLib<br>apertures and regions" }, { "path", "CVectorPath<br>lines, arcs, cubics" },
										   { "vector", "CVectorRasteriser<br>places the path in pixels,<br>flattens arcs" },
										   { "coverage", "CCoverageRasteriser<br>lines and quadratics<br>to integer coverage" },
										   { "truetype", "CTrueTypeRasteriser<br>glyph outlines" } };
	static const int	aiEdges[][2] = { { 0, 1 }, { 2, 1 }, { 3, 1 }, { 1, 4 }, { 0, 4 }, { 2, 4 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 7, 6 } };
	CDiagram			cDiagram;
	CDiagramFonts		cFonts;
	CDiagramLayout		cLayout;
	SDiagramBudget		sBudget;
	SDiagramLine*		psLine;
	size				i;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_FONTS));
	cDiagram.Init();
	for (i = 0; i < sizeof(aaszNodes) / sizeof(aaszNodes[0]); i++)
	{
		AddDiagramFlowBox(&cDiagram, aaszNodes[i][0], aaszNodes[i][1]);
	}
	for (i = 0; i < sizeof(aiEdges) / sizeof(aiEdges[0]); i++)
	{
		cDiagram.AddLine(aiEdges[i][0], aiEdges[i][1], DLS_Flow, DA_Triangle);
	}
	sBudget.iWidth = DIAGRAM_SITE_WIDTH;
	sBudget.iHeight = 0;
	sBudget.eDirection = GD_TopToBottom;
	sBudget.bTurn = true;
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));
	AssertInt(GD_TopToBottom, cLayout.GetDirection());
	AssertDiagramProperties(&cDiagram, false);

	//CImageDraw to CVectorPath skips VectorShapes.h's layer: four points, the middle two straight down.
	psLine = cDiagram.GetLine(4);
	AssertSize(4, psLine->asPoints.NumElements());
	AssertInt(psLine->asPoints.Get(1)->x, psLine->asPoints.Get(2)->x);
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A base with twelve derived classes in a narrow place: the derived wrap
// into rows under the base, which stays above; it fits, nothing overlaps
// and no line passes through a box.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayoutWrap(void)
{
	CDiagram		cDiagram;
	CDiagramFonts	cFonts;
	CDiagramLayout	cLayout;
	CSVGWriter		cWriter;
	CFileUtil		cFileUtil;
	SDiagramBudget	sBudget;
	CChars			szName;
	size			uiBase;
	size			uiDerived;
	size			i;

	//Inheritance is drawn bases above: each line goes from the base to a derived class for the layout, the hollow
	//triangle at its tail, the base's end.
	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_FONTS));
	cDiagram.Init();
	uiBase = cDiagram.AddBox("CInspection", DBS_Centre);
	cDiagram.AddText(uiBase, "CInspection", DF_CodeBold, DTK_Title);
	for (i = 0; i < 12; i++)
	{
		szName.Init("CInspection");
		szName.Append((int32)i);
		uiDerived = cDiagram.AddBox(szName.Text(), DBS_Box);
		cDiagram.AddText(uiDerived, szName.Text(), DF_Code, DTK_Title);
		cDiagram.AddLine(uiBase, uiDerived, DLS_Base, DA_None, DA_HollowTriangle);
		szName.Kill();
	}
	sBudget.iWidth = 30 * DIAGRAM_UNITS_PER_EM;
	sBudget.iHeight = 0;
	sBudget.eDirection = GD_TopToBottom;
	sBudget.bTurn = false;
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));
	AssertInt(GD_TopToBottom, cLayout.GetDirection());
	AssertTrue(cLayout.NumWrapped() >= 2);
	AssertTrue(cLayout.GetSize().x <= sBudget.iWidth);
	AssertDiagramProperties(&cDiagram, false);
	for (i = 1; i < cDiagram.NumBoxes(); i++)
	{
		AssertTrue(cDiagram.GetBox(uiBase)->sPosition.y + cDiagram.GetBox(uiBase)->sSize.y < cDiagram.GetBox(i)->sPosition.y);
		AssertInt(cDiagram.GetBox(i)->sPosition.y, cDiagram.GetLine(i - 1)->asPoints.Tail()->y);
	}

	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, &cFonts, "Twelve inspections", &cWriter);
	cFileUtil.MakeDir("Output" _FS_ "SVG");
	AssertTrue(cWriter.Write("Output" _FS_ "SVG" _FS_ "Wrap.svg"));
	AssertNotNull(strstr(cWriter.GetText(), "diagram-hollow"));
	cWriter.Kill();
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class and its neighbours, each with members at detail 1, left to
// right in a place too short for them all (a column of eight): the least
// important drop to their names first, and the centre, most important,
// keeps its members.  (Top to bottom a layer too wide wraps instead.)
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayoutDetail(void)
{
	CDiagram		cDiagram;
	CDiagramFonts	cFonts;
	CDiagramLayout	cLayout;
	SDiagramBudget	sBudget;
	SDiagramBox*	psBox;
	CChars			szName;
	size			uiCentre;
	size			uiBox;
	size			i;
	size			j;
	float32			fLowestKept;
	float32			fHighestDropped;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_FONTS));
	cDiagram.Init();
	uiCentre = cDiagram.AddBox("CSpriteMap", DBS_Centre);
	cDiagram.GetBox(uiCentre)->fImportance = 100.0f;
	cDiagram.GetBox(uiCentre)->iDetail = 1;
	cDiagram.AddText(uiCentre, "CSpriteMap", DF_CodeBold, DTK_Title);
	cDiagram.AddText(uiCentre, "", DF_Code, DTK_Separator, 1);
	cDiagram.AddText(uiCentre, "mpcImage", DF_Code, DTK_Member, 1);
	cDiagram.AddText(uiCentre, "macSprites", DF_Code, DTK_Member, 1);
	for (i = 0; i < 8; i++)
	{
		szName.Init("CNeighbour");
		szName.Append((int32)i);
		uiBox = cDiagram.AddBox(szName.Text(), DBS_Minor);
		psBox = cDiagram.GetBox(uiBox);
		psBox->fImportance = (float32)(i + 1);
		psBox->iDetail = 1;
		cDiagram.AddText(uiBox, szName.Text(), DF_Code, DTK_Title);
		for (j = 0; j < 5; j++)
		{
			cDiagram.AddText(uiBox, "Member(int32 iValue)", DF_Code, DTK_Member, 1);
		}
		cDiagram.AddLine(uiCentre, uiBox, DLS_Holds, DA_Open);
		szName.Kill();
	}
	sBudget.iWidth = 200 * DIAGRAM_UNITS_PER_EM;
	sBudget.iHeight = 50 * DIAGRAM_UNITS_PER_EM;
	sBudget.eDirection = GD_LeftToRight;
	sBudget.bTurn = false;
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));
	AssertInt(GD_LeftToRight, cLayout.GetDirection());
	AssertTrue(cLayout.NumDropped() > 0);
	AssertTrue(cLayout.NumDropped() < 8);
	AssertInt(1, cDiagram.GetBox(uiCentre)->iDetail);
	fLowestKept = 1000.0f;
	fHighestDropped = 0.0f;
	for (i = 1; i < cDiagram.NumBoxes(); i++)
	{
		psBox = cDiagram.GetBox(i);
		if (psBox->iDetail == 0)
		{
			fHighestDropped = (psBox->fImportance > fHighestDropped) ? psBox->fImportance : fHighestDropped;
		}
		else
		{
			fLowestKept = (psBox->fImportance < fLowestKept) ? psBox->fImportance : fLowestKept;
		}
	}
	AssertTrue(fHighestDropped < fLowestKept);
	AssertTrue(cLayout.GetSize().y <= sBudget.iHeight);
	AssertDiagramProperties(&cDiagram, false);
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A used class's line is dashed (more than one stroke piece), its ends
// drawn; a diamond and a hollow diamond are drawn.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayoutLines(void)
{
	CDiagram		cDiagram;
	CDiagramFonts	cFonts;
	CDiagramLayout	cLayout;
	CSVGWriter		cWriter;
	SDiagramBudget	sBudget;
	size			uiA;
	size			uiB;
	size			uiC;
	const char*		szText;
	const char*		szAt;
	const char*		szEnd;
	size			uiContours;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_FONTS));
	cDiagram.Init();
	uiA = cDiagram.AddBox("CA", DBS_Box);
	cDiagram.AddText(uiA, "CA", DF_Code, DTK_Title);
	uiB = cDiagram.AddBox("CB", DBS_Box);
	cDiagram.AddText(uiB, "CB", DF_Code, DTK_Title);
	uiC = cDiagram.AddBox("CC", DBS_Folded);
	cDiagram.AddText(uiC, "+3 more", DF_Text, DTK_Note);
	cDiagram.AddLine(uiA, uiB, DLS_Uses, DA_Open, DA_None, "uses");
	cDiagram.AddLine(uiA, uiC, DLS_Holds, DA_Open, DA_Diamond);
	cDiagram.AddLine(uiB, uiC, DLS_Holds, DA_Open, DA_HollowDiamond);
	sBudget.iWidth = DIAGRAM_SITE_WIDTH;
	sBudget.iHeight = 0;
	sBudget.eDirection = GD_TopToBottom;
	sBudget.bTurn = true;
	cLayout.Init();
	AssertTrue(cLayout.Layout(&cDiagram, &cFonts, &sBudget));
	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, &cFonts, "Lines", &cWriter);
	szText = cWriter.GetText();

	//The dashes: one path of many contours.
	szAt = strstr(szText, "<g class=\"diagram-line diagram-uses\">");
	AssertNotNull(szAt);
	szAt = strstr(szAt, "class=\"diagram-stroke\" d=\"");
	AssertNotNull(szAt);
	szEnd = strchr(szAt + 26, '"');
	uiContours = 0;
	for (; szAt < szEnd; szAt++)
	{
		uiContours += (*szAt == 'M') ? 1 : 0;
	}
	AssertTrue(uiContours >= 3);
	AssertNotNull(strstr(szText, "diagram-line-label\" text-anchor=\"middle\">uses</text>"));
	AssertNotNull(strstr(szText, "diagram-hollow"));
	AssertNotNull(strstr(szText, "diagram-box diagram-box-folded"));
	AssertNotNull(strstr(szText, "class=\"diagram-note\" text-anchor=\"middle\">+3 more</text>"));
	AssertNotNull(strstr(szText, "class=\"diagram-title diagram-code\""));
	cWriter.Kill();
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line's placed label overlaps a box or another line's.
//
//////////////////////////////////////////////////////////////////////////
static bool DiagramLabelOverlaps(CDiagram* pcDiagram, size uiLine)
{
	SDiagramLine*	psLine;
	SDiagramLine*	psOther;
	SDiagramBox*	psBox;
	size			i;
	int32			iLeft;
	int32			iTop;

	psLine = pcDiagram->GetLine(uiLine);
	if (!psLine->bLabelPlaced || psLine->szLabel.Empty())
	{
		return false;
	}
	iLeft = psLine->sLabel.x - psLine->sLabelSize.x / 2;
	iTop = psLine->sLabel.y - psLine->sLabelSize.y / 2;
	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psBox = pcDiagram->GetBox(i);
		if ((iLeft + psLine->sLabelSize.x > psBox->sPosition.x) && (iLeft < psBox->sPosition.x + psBox->sSize.x) && (iTop + psLine->sLabelSize.y > psBox->sPosition.y) && (iTop < psBox->sPosition.y + psBox->sSize.y))
		{
			return true;
		}
	}
	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		psOther = pcDiagram->GetLine(i);
		if ((i == uiLine) || !psOther->bLabelPlaced || psOther->szLabel.Empty())
		{
			continue;
		}
		if ((iLeft + psLine->sLabelSize.x > psOther->sLabel.x - psOther->sLabelSize.x / 2) && (iLeft < psOther->sLabel.x + psOther->sLabelSize.x / 2) &&
			(iTop + psLine->sLabelSize.y > psOther->sLabel.y - psOther->sLabelSize.y / 2) && (iTop < psOther->sLabel.y + psOther->sLabelSize.y / 2))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// SupportLib's maps' class diagram (DiagramPlan.txt's CSpriteMap example):
// a four-deep inheritance chain with a sibling, owners, a borrower, plain
// links and a dependency, as a page's classDiagram makes it.
//
//////////////////////////////////////////////////////////////////////////
struct STestDiagramClassLine
{
	const char*			szFrom;
	const char*			szTo;
	EDiagramLineStyle	eStyle;
	EDiagramArrow		eHead;
	EDiagramArrow		eTail;
	const char*			szLabel;
};


static const char* gaszTestDiagramClasses[] = { "CObject", "CBaseMap", "CBlockMap", "CSpriteMap", "CTileMap", "CLabel", "CTextAreaLayout", "CCircuitCanvasDraw", "CCircuitPainter", "CMapFontDraw", "CMaps", "SSprite", "CImageCel", "CImageBlitter", "CImageCelBlitterCache", "CImage", "CInt32Rect", NULL };
static const char* gaszTestDiagramSpriteMapMembers[] = { "#CArraySprite masSprites", "#CArrayImageCel maCels", "#CArrayImageBlitter maBlitters", "#Ptr<CImageCelBlitterCache> mpCache", "#Ptr<CImage> mpViewport", "+AddSprite(Ptr<CImageCel> pCel, int32 x, int32 y) bool", "+BlitClipped(CInt32Rect* pcViewportRect, CInt32Rect* pcClip, bool bEnsureBlitters) bool", "+WriteToImage() Ptr<CImage>", NULL };
static const STestDiagramClassLine gasTestDiagramClassLines[] =
{
	{ "CObject", "CBaseMap", DLS_Base, DA_None, DA_HollowTriangle, NULL },
	{ "CBaseMap", "CBlockMap", DLS_Base, DA_None, DA_HollowTriangle, NULL },
	{ "CBlockMap", "CSpriteMap", DLS_Base, DA_None, DA_HollowTriangle, NULL },
	{ "CBlockMap", "CTileMap", DLS_Base, DA_None, DA_HollowTriangle, NULL },
	{ "CLabel", "CSpriteMap", DLS_Holds, DA_None, DA_Diamond, "mpSpriteMap" },
	{ "CTextAreaLayout", "CSpriteMap", DLS_Holds, DA_None, DA_Diamond, "mpSpriteMap" },
	{ "CCircuitCanvasDraw", "CSpriteMap", DLS_Holds, DA_None, DA_Diamond, "mpSprites" },
	{ "CCircuitPainter", "CSpriteMap", DLS_Holds, DA_None, DA_HollowDiamond, "mpcSprites" },
	{ "CMapFontDraw", "CSpriteMap", DLS_Holds, DA_Open, DA_None, "mpMap" },
	{ "CMaps", "CBaseMap", DLS_Holds, DA_None, DA_HollowDiamond, "AddMap" },
	{ "CSpriteMap", "SSprite", DLS_Holds, DA_None, DA_Diamond, "masSprites" },
	{ "CSpriteMap", "CImageCel", DLS_Holds, DA_None, DA_HollowDiamond, "maCels" },
	{ "CSpriteMap", "CImageBlitter", DLS_Holds, DA_None, DA_Diamond, "maBlitters" },
	{ "CSpriteMap", "CImageCelBlitterCache", DLS_Holds, DA_Open, DA_None, "mpCache" },
	{ "CSpriteMap", "CImage", DLS_Holds, DA_Open, DA_None, "mpViewport" },
	{ "CSpriteMap", "CInt32Rect", DLS_Uses, DA_Open, DA_None, NULL },
	{ NULL, NULL, DLS_Flow, DA_None, DA_None, NULL },
};


static void MakeDiagramSpriteMap(CDiagram* pcDiagram)
{
	const STestDiagramClassLine*	psLine;
	size							uiBox;
	size							i;
	size							j;

	pcDiagram->Init();
	for (i = 0; gaszTestDiagramClasses[i] != NULL; i++)
	{
		uiBox = pcDiagram->AddClassBox(gaszTestDiagramClasses[i], gaszTestDiagramClasses[i], (i == 1) ? "abstract" : NULL, i == 1, (i == 3) ? DBS_Centre : DBS_Box);
		if (i == 3)
		{
			for (j = 0; gaszTestDiagramSpriteMapMembers[j] != NULL; j++)
			{
				pcDiagram->AddMember(uiBox, gaszTestDiagramSpriteMapMembers[j], false, NULL);
			}
		}
	}
	for (psLine = gasTestDiagramClassLines; psLine->szFrom != NULL; psLine++)
	{
		uiBox = pcDiagram->AddLine(pcDiagram->FindBox(psLine->szFrom), pcDiagram->FindBox(psLine->szTo), psLine->eStyle, psLine->eHead, psLine->eTail, psLine->szLabel);
		pcDiagram->GetLine(uiBox)->uiLabelFont = DF_CodeSmall;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The maps' class diagram laid out for the site's column, bases above:
// each class above what derives from it and every owner above what it
// owns, the class boxes in their compartments (a rule above the fields,
// another above the methods), nothing overlapping or passing through a
// box, every member fitting its box, each label placed clear of the
// boxes and the other labels, and no two arrowheads at one place.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayoutClasses(void)
{
	CDiagram		cDiagram;
	CDiagramFonts	cFonts;
	CDiagramLayout	cLayout;
	CSVGWriter		cWriter;
	CFileUtil		cFileUtil;
	const char*		szLinked;
	SDiagramBudget	sBudget;
	SDiagramBox*	psBox;
	SDiagramLine*	psLine;
	SDiagramLine*	psOther;
	size			uiSeparators;
	size			i;
	size			j;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_FONTS));
	AssertTrue(cFonts.IsLoaded(DF_CodeItalic));
	AssertTrue(cFonts.IsLoaded(DF_CodeBoldItalic));
	AssertInt(cFonts.MeasureWidth(DF_Code, "CBaseMap"), cFonts.MeasureWidth(DF_CodeBoldItalic, "CBaseMap"));

	MakeDiagramSpriteMap(&cDiagram);
	psBox = cDiagram.GetBox(cDiagram.FindBox("CSpriteMap"));
	uiSeparators = 0;
	for (i = 0; i < psBox->asTexts.NumElements(); i++)
	{
		uiSeparators += (psBox->asTexts.Get(i)->uiKind == DTK_Separator) ? 1 : 0;
	}
	AssertSize(11, psBox->asTexts.NumElements());
	AssertSize(2, uiSeparators);
	AssertInt(DTK_Separator, psBox->asTexts.Get(7)->uiKind);
	AssertString("+AddSprite(Ptr<CImageCel> pCel, int32 x, int32 y) bool", psBox->asTexts.Get(8)->szText.Text());
	psBox = cDiagram.GetBox(cDiagram.FindBox("CBaseMap"));
	AssertSize(2, psBox->asTexts.NumElements());
	AssertString("\xC2\xAB" "abstract" "\xC2\xBB", psBox->asTexts.Get(0)->szText.Text());
	AssertInt(DF_CodeBoldItalic, psBox->asTexts.Get(1)->uiFont);

	sBudget.InitSite(GD_TopToBottom, false);
	cLayout.Init();
	cLayout.Layout(&cDiagram, &cFonts, &sBudget);
	AssertInt(GD_TopToBottom, cLayout.GetDirection());
	AssertDiagramProperties(&cDiagram, false);
	for (i = 0; i < cDiagram.NumLines(); i++)
	{
		psLine = cDiagram.GetLine(i);
		AssertTrue(cDiagram.GetBox(psLine->uiFrom)->sPosition.y + cDiagram.GetBox(psLine->uiFrom)->sSize.y <= cDiagram.GetBox(psLine->uiTo)->sPosition.y);
		AssertTrue(psLine->szLabel.Empty() || psLine->bLabelPlaced);
		AssertFalse(DiagramLabelOverlaps(&cDiagram, i));
		for (j = 0; j < i; j++)
		{
			psOther = cDiagram.GetLine(j);
			if ((psLine->uiFrom == psOther->uiFrom) && (psLine->uiTail != DA_None) && (psOther->uiTail != DA_None))
			{
				AssertFalse(psLine->asPoints.Get(0)->x == psOther->asPoints.Get(0)->x);
			}
			if ((psLine->uiTo == psOther->uiTo) && (psLine->uiHead != DA_None) && (psOther->uiHead != DA_None))
			{
				AssertFalse(psLine->asPoints.Tail()->x == psOther->asPoints.Tail()->x);
			}
		}
	}

	//A box with a link is inside an <a>; one CSVGWriter doesn't find safe isn't linked.  A static member is
	//underlined, its text's width.
	cDiagram.GetBox(cDiagram.FindBox("CSpriteMap"))->asTexts.Get(8)->bUnderline = true;
	cDiagram.GetBox(0)->szLink.Set("../CBaseMap/");
	cDiagram.GetBox(1)->szLink.Set("javascript:alert(1)");
	cWriter.Init(DIAGRAM_UNITS_PER_EM);
	WriteDiagramSVG(&cDiagram, &cFonts, "SupportLib's maps", &cWriter);
	szLinked = strstr(cWriter.GetText(), "<a href=\"../CBaseMap/\">");
	AssertNotNull(szLinked);
	AssertTrue(strstr(szLinked, "<g class=\"diagram-box") < strstr(szLinked, "</a>"));
	AssertNotNull(strstr(cWriter.GetText(), "class=\"diagram-underline\""));
	AssertNull(strstr(strstr(cWriter.GetText(), "class=\"diagram-underline\"") + 1, "class=\"diagram-underline\""));
	AssertNull(strstr(cWriter.GetText(), "javascript"));
	cFileUtil.MakeDir("Output" _FS_ "SVG");
	AssertTrue(cWriter.Write("Output" _FS_ "SVG" _FS_ "SpriteMap.svg"));
	cWriter.Kill();
	cLayout.Kill();
	cDiagram.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramLayout(void)
{
	BeginTests();

	TestDiagramLayoutCompiler();
	TestDiagramLayoutLongLines();
	TestDiagramLayoutWrap();
	TestDiagramLayoutDetail();
	TestDiagramLayoutLines();
	TestDiagramLayoutClasses();

	TestStatistics();
}
