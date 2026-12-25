#include <math.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Numbers.h"
#include "SupportLib/Diagram.h"
#include "SupportLib/DiagramFonts.h"
#include "SupportLib/DiagramRingLayout.h"
#include "SupportLib/DiagramSVG.h"
#include "TestLib/Assert.h"


#define TEST_DIAGRAM_RINGS_FONTS	"Input" _FS_ "Fonts"
#define TEST_DIAGRAM_RINGS_FILE		"Input" _FS_ "Diagrams" _FS_ "Rings.txt"

//The prototype's ring 2 lines crossing a box, a label or a line over its ten diagrams (2026-12-19): the layout may cross
//no more.
#define TEST_DIAGRAM_RINGS_CROSSING	17


static const char*	gaszTestDiagramRingStyles[] = { "flow", "base", "holds", "uses", "value", "overrides", "body", "outer" };


//////////////////////////////////////////////////////////////////////////
//
// The style named as Rings.txt names it.
//
//////////////////////////////////////////////////////////////////////////
static EDiagramLineStyle TestDiagramRingStyle(const char* szName)
{
	int	i;

	for (i = 0; i < DLS_NumStyles; i++)
	{
		if (StringCompare(gaszTestDiagramRingStyles[i], szName) == 0)
		{
			return (EDiagramLineStyle)i;
		}
	}
	return DLS_Flow;
}


//////////////////////////////////////////////////////////////////////////
//
// The key the website's ring diagrams have under them.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the key HCP65-IDE's CClassRings::AddKey writes, which SupportLib's tests can't call.
static void AddTestDiagramRingKey(CDiagram* pcDiagram)
{
	pcDiagram->AddKey(DLS_Base, DA_HollowTriangle, "derives from it");
	pcDiagram->AddKey(DLS_Overrides, DA_HollowTriangle, "overrides the virtuals of an ancestor further up: the functions");
	pcDiagram->AddKey(DLS_Value, DA_Triangle, "held by value: the field");
	pcDiagram->AddKey(DLS_Holds, DA_Triangle, "a pointer (*, Ptr, a collection of them): the field");
	pcDiagram->AddKey(DLS_Uses, DA_Triangle, "named in declarations: the functions declaring it");
	pcDiagram->AddKey(DLS_Body, DA_Triangle, "named only in bodies: the functions using it");
	pcDiagram->AddKey(DLS_Outer, DA_Triangle, "one step further out");
}


//////////////////////////////////////////////////////////////////////////
//
// The diagrams in Rings.txt (HCP65-IDE's prototype's, export_rings.py),
// each made into pacDiagrams as the class explorer's builder makes them,
// with the key.  Their names, "<centre> out|in", in paszNames.
//
//////////////////////////////////////////////////////////////////////////
static size ReadTestDiagramRings(CArrayChars* paszNames, CDiagram* pacDiagrams, size uiMost)
{
	CTextFile		cFile;
	CChars			szText;
	CArrayChars		aszLines;
	CArrayChars		aszWords;
	CChars*			pszLine;
	CDiagram*		pcDiagram;
	SDiagramBox*	psBox;
	SDiagramLine*	psLine;
	size			uiBox;
	size			uiDiagrams;
	size			uiLine;
	size			i;
	const char*		szRest;

	cFile.Init();
	AssertTrue(cFile.Read(TEST_DIAGRAM_RINGS_FILE));
	szText.Init(cFile.Text());
	cFile.Kill();
	aszLines.Init();
	szText.Split(&aszLines, '\n');
	uiDiagrams = 0;
	pcDiagram = NULL;
	uiBox = MAX_SIZE;
	uiLine = MAX_SIZE;
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszLine = aszLines.Get(i);
		if (pszLine->Empty())
		{
			continue;
		}
		szRest = FindChar(pszLine->Text(), ' ');
		szRest = (szRest != NULL) ? szRest + 1 : "";
		aszWords.Init();
		pszLine->Split(&aszWords, ' ');
		if (pszLine->StartsWith("diagram "))
		{
			AssertTrue(uiDiagrams < uiMost);
			if (pcDiagram != NULL)
			{
				AddTestDiagramRingKey(pcDiagram);
			}
			pcDiagram = &pacDiagrams[uiDiagrams++];
			pcDiagram->Init();
			paszNames->Add(szRest);
		}
		else if (pszLine->StartsWith("box "))
		{
			uiBox = pcDiagram->AddBox(aszWords.GetText(3), (aszWords.GetText(1)[0] == '2') ? DBS_Minor : ((aszWords.GetText(1)[0] == '0') ? DBS_Centre : DBS_Box));
			psBox = pcDiagram->GetBox(uiBox);
			psBox->uiRing = (uint8)(aszWords.GetText(1)[0] - '0');
			psBox->uiBorder = (StringCompare(aszWords.GetText(2), "dashed") == 0) ? DBB_Dashed : ((StringCompare(aszWords.GetText(2), "dotted") == 0) ? DBB_Dotted : DBB_Solid);
			pcDiagram->AddText(uiBox, aszWords.GetText(3), (psBox->uiRing == 0) ? DF_TextBold : DF_Text, DTK_Title);
		}
		else if (pszLine->StartsWith("field "))
		{
			if (pcDiagram->GetBox(uiBox)->asTexts.NumElements() == 1)
			{
				pcDiagram->AddText(uiBox, "", DF_CodeSmall, DTK_Separator);
			}
			pcDiagram->AddText(uiBox, szRest, DF_CodeSmall, DTK_Field);
		}
		else if (pszLine->StartsWith("note "))
		{
			pcDiagram->AddText(uiBox, szRest, DF_TextSmall, DTK_Note);
		}
		else if (pszLine->StartsWith("line "))
		{
			uiLine = pcDiagram->AddLine((size)atoi(aszWords.GetText(1)), (size)atoi(aszWords.GetText(2)), TestDiagramRingStyle(aszWords.GetText(3)), (StringCompare(aszWords.GetText(4), "hollow") == 0) ? DA_HollowTriangle : DA_Triangle);
			pcDiagram->GetLine(uiLine)->uiLabelFont = DF_CodeSmall;
		}
		else if (pszLine->StartsWith("label "))
		{
			psLine = pcDiagram->GetLine(uiLine);
			if (!psLine->szLabel.Empty())
			{
				psLine->szLabel.Append('\n');
			}
			psLine->szLabel.Append(szRest);
		}
		aszWords.Kill();
	}
	if (pcDiagram != NULL)
	{
		AddTestDiagramRingKey(pcDiagram);
	}
	aszLines.Kill();
	szText.Kill();
	return uiDiagrams;
}


//////////////////////////////////////////////////////////////////////////
//
// A line from (fX1, fY1) to (fX2, fY2); a rectangle by its middle and
// size.
//
//////////////////////////////////////////////////////////////////////////
static SDiagramRingSegment* SetTestDiagramRingSegment(SDiagramRingSegment* psSegment, float64 fX1, float64 fY1, float64 fX2, float64 fY2)
{
	psSegment->x1 = fX1;
	psSegment->y1 = fY1;
	psSegment->x2 = fX2;
	psSegment->y2 = fY2;
	return psSegment;
}


static SDiagramRingRect* SetTestDiagramRingRect(SDiagramRingRect* psRect, float64 fX, float64 fY, float64 fWidth, float64 fHeight)
{
	psRect->x = fX;
	psRect->y = fY;
	psRect->fWidth = fWidth;
	psRect->fHeight = fHeight;
	return psRect;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two boxes, or a box and a label, by their top lefts and sizes,
// overlap.
//
//////////////////////////////////////////////////////////////////////////
static bool TestDiagramRingsOverlap(SInt32Vec2 sFirst, SInt32Vec2 sFirstSize, SInt32Vec2 sSecond, SInt32Vec2 sSecondSize)
{
	return (sFirst.x < sSecond.x + sSecondSize.x) && (sSecond.x < sFirst.x + sFirstSize.x) && (sFirst.y < sSecond.y + sSecondSize.y) && (sSecond.y < sFirst.y + sFirstSize.y);
}


//////////////////////////////////////////////////////////////////////////
//
// A laid out ring diagram's properties: every box placed, no boxes or
// labels overlap, each label touches its own line, each ring 2 box is on
// its ring 1 box's outer side, and the key is under it all.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestDiagramRings(CDiagram* pcDiagram)
{
	SDiagramBox*	psBox;
	SDiagramBox*	psOther;
	SDiagramBox*	psVia;
	SDiagramBox*	psCentre;
	SDiagramLine*	psLine;
	SDiagramLine*	psOtherLine;
	SInt32Vec2		sLabel;
	SInt32Vec2		sOtherLabel;
	SInt32Vec2*		psStart;
	SInt32Vec2*		psEnd;
	SInt32Vec2		sMinimum;
	SInt32Vec2		sMaximum;
	SDiagramRingSegment	sSegment;
	SDiagramRingRect	sRect;
	size			i;
	size			j;
	float64			fAway;
	float64			fTurn;
	float64			fCentreX;
	float64			fCentreY;

	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psBox = pcDiagram->GetBox(i);
		AssertTrue(psBox->bPlaced);
		for (j = i + 1; j < pcDiagram->NumBoxes(); j++)
		{
			psOther = pcDiagram->GetBox(j);
			AssertFalse(TestDiagramRingsOverlap(psBox->sPosition, psBox->sSize, psOther->sPosition, psOther->sSize));
		}
	}
	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		psLine = pcDiagram->GetLine(i);
		AssertSize(2, psLine->asPoints.NumElements());
		AssertTrue(psLine->bLabelPlaced == !psLine->szLabel.Empty());
		if (!psLine->bLabelPlaced)
		{
			continue;
		}
		sLabel = SInt32Vec2(psLine->sLabel.x - psLine->sLabelSize.x / 2, psLine->sLabel.y - psLine->sLabelSize.y / 2);
		for (j = 0; j < pcDiagram->NumBoxes(); j++)
		{
			psBox = pcDiagram->GetBox(j);
			AssertFalse(TestDiagramRingsOverlap(sLabel, psLine->sLabelSize, psBox->sPosition, psBox->sSize));
		}
		for (j = i + 1; j < pcDiagram->NumLines(); j++)
		{
			psOtherLine = pcDiagram->GetLine(j);
			if (psOtherLine->bLabelPlaced)
			{
				sOtherLabel = SInt32Vec2(psOtherLine->sLabel.x - psOtherLine->sLabelSize.x / 2, psOtherLine->sLabel.y - psOtherLine->sLabelSize.y / 2);
				AssertFalse(TestDiagramRingsOverlap(sLabel, psLine->sLabelSize, sOtherLabel, psOtherLine->sLabelSize));
			}
		}
		psStart = psLine->asPoints.Get(0);
		psEnd = psLine->asPoints.Get(1);
		AssertTrue(CDiagramRingLayout::Crosses(SetTestDiagramRingSegment(&sSegment, psStart->x, psStart->y, psEnd->x, psEnd->y),
											   SetTestDiagramRingRect(&sRect, psLine->sLabel.x, psLine->sLabel.y, psLine->sLabelSize.x, psLine->sLabelSize.y), 1));
	}

	//Ring 2 on its ring 1 box's outer side: turned at most DIAGRAM_RING2_MOST_TURN from facing away from the centre,
	//its way out from its ring 1 box measured on the ellipse squashed back to a circle, as the layout turns it.
	psCentre = NULL;
	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		if (pcDiagram->GetBox(i)->uiRing == 0)
		{
			psCentre = pcDiagram->GetBox(i);
		}
	}
	AssertNotNull(psCentre);
	fCentreX = psCentre->sPosition.x + psCentre->sSize.x / 2.0;
	fCentreY = psCentre->sPosition.y + psCentre->sSize.y / 2.0;
	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		psLine = pcDiagram->GetLine(i);
		if (psLine->uiStyle != DLS_Outer)
		{
			continue;
		}
		psBox = pcDiagram->GetBox(psLine->uiTo);
		psVia = pcDiagram->GetBox(psLine->uiFrom);
		if (psBox->uiRing != 2)
		{
			psBox = psVia;
			psVia = pcDiagram->GetBox(psLine->uiTo);
		}
		AssertInt(2, psBox->uiRing);
		AssertInt(1, psVia->uiRing);
		fAway = atan2(psVia->sPosition.y + psVia->sSize.y / 2.0 - fCentreY, psVia->sPosition.x + psVia->sSize.x / 2.0 - fCentreX);
		fTurn = atan2((psBox->sPosition.y - psVia->sPosition.y + (psBox->sSize.y - psVia->sSize.y) / 2.0) / DIAGRAM_RING_RATIO, psBox->sPosition.x - psVia->sPosition.x + (psBox->sSize.x - psVia->sSize.x) / 2.0) - fAway;
		while (fTurn > N_PI_64)
		{
			fTurn -= 2 * N_PI_64;
		}
		while (fTurn < -N_PI_64)
		{
			fTurn += 2 * N_PI_64;
		}
		AssertTrue(fabs(fTurn) <= (DIAGRAM_RING2_MOST_TURN + 1) * N_PI_64 / 180);
	}

	//The key under everything else.
	AssertTrue(pcDiagram->IsKeyPlaced());
	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		psBox = pcDiagram->GetBox(i);
		AssertTrue(psBox->sPosition.y + psBox->sSize.y <= pcDiagram->GetKeyPosition().y);
	}
	pcDiagram->GetBounds(&sMinimum, &sMaximum);
	AssertInt(sMaximum.y, pcDiagram->GetKeyPosition().y + pcDiagram->GetKeySize().y);
}


//////////////////////////////////////////////////////////////////////////
//
// The prototype's ten ring diagrams (CSpriteMap, CImage, CCPPIndex,
// CW65C816 and CTrueTypeFont, out and in) laid out: each has the
// properties, no more ring 2 lines cross than the prototype's, and each is
// written to Output/SVG to look at.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramRingsPrototype(void)
{
	CDiagramFonts		cFonts;
	CDiagramRingLayout	cLayout;
	CDiagram			acDiagrams[10];
	CArrayChars			aszNames;
	CSVGWriter			cWriter;
	CFileUtil			cFileUtil;
	CChars				szFile;
	size				uiDiagrams;
	size				uiCrossing;
	size				i;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_RINGS_FONTS));
	aszNames.Init();
	uiDiagrams = ReadTestDiagramRings(&aszNames, acDiagrams, 10);
	AssertSize(10, uiDiagrams);
	AssertString("CSpriteMap out", aszNames.GetText(0));
	AssertString("CTrueTypeFont in", aszNames.GetText(9));

	cFileUtil.MakeDir("Output" _FS_ "SVG");
	uiCrossing = 0;
	for (i = 0; i < uiDiagrams; i++)
	{
		cLayout.Init();
		AssertTrue(cLayout.Layout(&acDiagrams[i], &cFonts));
		uiCrossing += cLayout.NumCrossing();
		cLayout.Kill();
		AssertTestDiagramRings(&acDiagrams[i]);

		cWriter.Init(DIAGRAM_UNITS_PER_EM);
		WriteDiagramSVG(&acDiagrams[i], &cFonts, aszNames.GetText(i), &cWriter);
		szFile.Init("Output" _FS_ "SVG" _FS_ "Rings ");
		szFile.Append(aszNames.GetText(i));
		szFile.Append(".svg");
		AssertTrue(cWriter.Write(szFile.Text()));
		szFile.Kill();
		cWriter.Kill();
		acDiagrams[i].Kill();
	}
	AssertTrue(uiCrossing <= TEST_DIAGRAM_RINGS_CROSSING);
	aszNames.Kill();
	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Not a ring diagram: no centre, or a ring 2 box joined to nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramRingsRefused(void)
{
	CDiagramFonts		cFonts;
	CDiagramRingLayout	cLayout;
	CDiagram			cDiagram;
	size				uiBox;

	cFonts.Init();
	AssertTrue(cFonts.LoadFolder(TEST_DIAGRAM_RINGS_FONTS));

	cDiagram.Init();
	uiBox = cDiagram.AddBox("CImage", DBS_Box);
	cDiagram.GetBox(uiBox)->uiRing = 1;
	cLayout.Init();
	AssertFalse(cLayout.Layout(&cDiagram, &cFonts));
	cLayout.Kill();
	cDiagram.Kill();

	cDiagram.Init();
	cDiagram.AddBox("CSpriteMap", DBS_Centre);
	uiBox = cDiagram.AddBox("CImage", DBS_Box);
	cDiagram.GetBox(uiBox)->uiRing = 1;
	cDiagram.AddLine(0, uiBox, DLS_Holds, DA_Triangle);
	uiBox = cDiagram.AddBox("CChannels", DBS_Minor);
	cDiagram.GetBox(uiBox)->uiRing = 2;
	cDiagram.AddLine(0, uiBox, DLS_Outer, DA_Triangle);
	cLayout.Init();
	AssertFalse(cLayout.Layout(&cDiagram, &cFonts));
	cLayout.Kill();
	cDiagram.Kill();

	cFonts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The crossing tests: a line through a box, beside it, within its
// margin; two lines crossing, apart, and meeting at an end.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramRingsCrossing(void)
{
	SDiagramRingSegment	sFirst;
	SDiagramRingSegment	sSecond;
	SDiagramRingRect	sRect;

	SetTestDiagramRingSegment(&sFirst, 0, 0, 100, 0);
	AssertTrue(CDiagramRingLayout::Crosses(&sFirst, SetTestDiagramRingRect(&sRect, 50, 0, 10, 10), 0));
	AssertFalse(CDiagramRingLayout::Crosses(&sFirst, SetTestDiagramRingRect(&sRect, 50, 20, 10, 10), 0));
	AssertTrue(CDiagramRingLayout::Crosses(&sFirst, &sRect, 16));
	SetTestDiagramRingSegment(&sFirst, 0, 0, 30, 0);
	AssertFalse(CDiagramRingLayout::Crosses(&sFirst, SetTestDiagramRingRect(&sRect, 50, 0, 10, 10), 0));

	SetTestDiagramRingSegment(&sFirst, 0, 0, 100, 100);
	AssertTrue(CDiagramRingLayout::LinesCross(&sFirst, SetTestDiagramRingSegment(&sSecond, 0, 100, 100, 0)));
	AssertFalse(CDiagramRingLayout::LinesCross(&sFirst, SetTestDiagramRingSegment(&sSecond, 0, 100, 40, 60)));
	AssertFalse(CDiagramRingLayout::LinesCross(&sFirst, SetTestDiagramRingSegment(&sSecond, 0, 100, 100, 100)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramRings(void)
{
	BeginTests();

	TestDiagramRingsCrossing();
	TestDiagramRingsRefused();
	TestDiagramRingsPrototype();

	TestStatistics();
}
