#include "SupportLib/Diagram.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A box's lines, shown by its detail; a folded group; a box found by its
// symbol key.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramBoxes(void)
{
	CDiagram		cDiagram;
	size			uiMap;
	size			uiFolded;
	SDiagramText*	psText;

	cDiagram.Init();
	uiMap = cDiagram.AddBox("CSpriteMap", DBS_Centre);
	cDiagram.AddText(uiMap, "CSpriteMap", DF_CodeBold, DTK_Title);
	cDiagram.AddText(uiMap, "mpcImage", DF_Code, DTK_Member, 1, "CSpriteMap::mpcImage");
	cDiagram.AddText(uiMap, "", DF_Code, DTK_Separator, 2);
	cDiagram.AddText(uiMap, "Draw()", DF_Code, DTK_Member, 2, "CSpriteMap::Draw()");
	uiFolded = cDiagram.AddFolded(12, "+12 more");

	AssertSize(2, cDiagram.NumBoxes());
	AssertSize(1, cDiagram.NumShown(uiMap));
	cDiagram.GetBox(uiMap)->iDetail = 1;
	AssertSize(2, cDiagram.NumShown(uiMap));
	psText = cDiagram.GetShown(uiMap, 1);
	AssertString("CSpriteMap::mpcImage", psText->szSymbol.Text());
	AssertNull(cDiagram.GetShown(uiMap, 2));
	cDiagram.GetBox(uiMap)->iDetail = 2;
	AssertSize(4, cDiagram.NumShown(uiMap));
	AssertString("Draw()", cDiagram.GetShown(uiMap, 3)->szText.Text());

	AssertInt(12, cDiagram.GetBox(uiFolded)->iFolded);
	AssertInt(DBS_Folded, cDiagram.GetBox(uiFolded)->uiStyle);
	AssertString("+12 more", cDiagram.GetShown(uiFolded, 0)->szText.Text());
	AssertSize(uiMap, cDiagram.FindBox("CSpriteMap"));
	AssertSize(MAX_SIZE, cDiagram.FindBox("CImage"));
	cDiagram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A point hits a box's line of text, else the box, else a line near it;
// an unplaced box isn't hit; the bounds hold every box and line.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramHitTest(void)
{
	CDiagram		cDiagram;
	size			uiMap;
	size			uiImage;
	size			uiLine;
	SDiagramBox*	psBox;
	SDiagramText*	psText;
	SDiagramLine*	psLine;
	SDiagramHit		sHit;
	SInt32Vec2		sPoint;
	SInt32Vec2		sMinimum;
	SInt32Vec2		sMaximum;

	cDiagram.Init();
	uiMap = cDiagram.AddBox("CSpriteMap", DBS_Box);
	psText = cDiagram.AddText(uiMap, "CSpriteMap", DF_CodeBold, DTK_Title);
	psText->iTop = 8;
	psText->iHeight = 80;
	psBox = cDiagram.GetBox(uiMap);
	psBox->sPosition = SInt32Vec2(100, 100);
	psBox->sSize = SInt32Vec2(400, 200);
	psBox->bPlaced = true;
	uiImage = cDiagram.AddBox("CImage", DBS_Minor);
	psBox = cDiagram.GetBox(uiImage);
	psBox->sPosition = SInt32Vec2(800, 100);
	psBox->sSize = SInt32Vec2(200, 100);
	uiLine = cDiagram.AddLine(uiMap, uiImage, DLS_Holds, DA_Open, DA_Diamond, "mpcImage");
	psLine = cDiagram.GetLine(uiLine);
	*psLine->asPoints.Add() = SInt32Vec2(500, 150);
	*psLine->asPoints.Add() = SInt32Vec2(800, 150);

	sPoint = SInt32Vec2(120, 120);
	AssertTrue(cDiagram.HitTest(&sPoint, &sHit));
	AssertInt(DHK_Text, sHit.eKind);
	AssertSize(uiMap, sHit.uiBox);
	AssertSize(0, sHit.uiText);
	sPoint = SInt32Vec2(120, 250);
	AssertTrue(cDiagram.HitTest(&sPoint, &sHit));
	AssertInt(DHK_Box, sHit.eKind);
	sPoint = SInt32Vec2(650, 160);
	AssertTrue(cDiagram.HitTest(&sPoint, &sHit));
	AssertInt(DHK_Line, sHit.eKind);
	AssertSize(uiLine, sHit.uiLine);
	sPoint = SInt32Vec2(650, 180);
	AssertFalse(cDiagram.HitTest(&sPoint, &sHit));
	sPoint = SInt32Vec2(900, 150);
	AssertFalse(cDiagram.HitTest(&sPoint, &sHit));
	AssertInt(DHK_Nothing, sHit.eKind);

	cDiagram.GetBounds(&sMinimum, &sMaximum);
	AssertInt(100, sMinimum.x);
	AssertInt(100, sMinimum.y);
	AssertInt(800, sMaximum.x);
	AssertInt(300, sMaximum.y);
	cDiagram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A diagram made again keeps the places of the boxes standing for the
// same symbols; a new box and a folded group aren't placed.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramKeepPlaces(void)
{
	CDiagram		cBefore;
	CDiagram		cAfter;
	SDiagramBox*	psBox;
	size			uiBox;

	cBefore.Init();
	psBox = cBefore.GetBox(cBefore.AddBox("CImage", DBS_Box));
	psBox->sPosition = SInt32Vec2(64, 128);
	psBox->bPlaced = true;
	cBefore.AddBox("CCel", DBS_Box);

	cAfter.Init();
	cAfter.AddBox("CSpriteMap", DBS_Centre);
	cAfter.AddBox("CCel", DBS_Box);
	uiBox = cAfter.AddBox("CImage", DBS_Minor);
	cAfter.AddFolded(3, "+3 more");
	AssertSize(1, cAfter.KeepPlaces(&cBefore));
	psBox = cAfter.GetBox(uiBox);
	AssertTrue(psBox->bPlaced);
	AssertInt(64, psBox->sPosition.x);
	AssertInt(128, psBox->sPosition.y);
	AssertFalse(cAfter.GetBox(0)->bPlaced);
	AssertFalse(cAfter.GetBox(1)->bPlaced);
	cAfter.Kill();
	cBefore.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A copy has the source's boxes, their texts, styles and places, its
// lines with their labels and points, and its key; after boxes already
// there, its lines join its own boxes.
//
//////////////////////////////////////////////////////////////////////////
void TestDiagramCopy(void)
{
	CDiagram		cSource;
	CDiagram		cCopy;
	SDiagramBox*	psBox;
	SDiagramLine*	psLine;
	size			uiLine;

	cSource.Init();
	cSource.AddClassBox("CBaseMap", "CBaseMap", "abstract", true, DBS_Box);
	cSource.AddClassBox("CSpriteMap", "CSpriteMap", NULL, false, DBS_Centre);
	cSource.AddMember(1, "#Ptr<CImage> mpViewport", false, "CSpriteMap::mpViewport")->bUnderline = true;
	cSource.GetBox(1)->sPosition = SInt32Vec2(10, 300);
	cSource.GetBox(1)->bPlaced = true;
	uiLine = cSource.AddLine(0, 1, DLS_Base, DA_None, DA_HollowTriangle, "base");
	cSource.GetLine(uiLine)->uiLabelFont = DF_CodeSmall;
	*cSource.GetLine(uiLine)->asPoints.Add() = SInt32Vec2(5, 6);
	cSource.AddKey(DLS_Base, DA_HollowTriangle, "derives from");
	cSource.PlaceKey(SInt32Vec2(1, 2), SInt32Vec2(3, 4));

	cCopy.Init();
	cCopy.AddLabelBox("x", "x");
	cCopy.Copy(&cSource);
	AssertSize(3, cCopy.NumBoxes());
	psBox = cCopy.GetBox(2);
	AssertString("CSpriteMap", psBox->szSymbol.Text());
	AssertInt(DBS_Centre, psBox->uiStyle);
	AssertSize(3, psBox->asTexts.NumElements());
	AssertString("CSpriteMap::mpViewport", psBox->asTexts.Get(2)->szSymbol.Text());
	AssertTrue(psBox->asTexts.Get(2)->bUnderline);
	AssertInt(300, psBox->sPosition.y);
	AssertTrue(psBox->bPlaced);
	AssertInt(DF_CodeBoldItalic, cCopy.GetBox(1)->asTexts.Get(1)->uiFont);
	AssertSize(1, cCopy.NumLines());
	psLine = cCopy.GetLine(0);
	AssertSize(1, psLine->uiFrom);
	AssertSize(2, psLine->uiTo);
	AssertString("base", psLine->szLabel.Text());
	AssertInt(DF_CodeSmall, psLine->uiLabelFont);
	AssertSize(1, psLine->asPoints.NumElements());
	AssertSize(1, cCopy.NumKeys());
	AssertTrue(cCopy.IsKeyPlaced());
	AssertInt(4, cCopy.GetKeySize().y);
	cCopy.Kill();
	cSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDiagram(void)
{
	BeginTests();

	TestDiagramBoxes();
	TestDiagramHitTest();
	TestDiagramKeepPlaces();
	TestDiagramCopy();

	TestStatistics();
}
