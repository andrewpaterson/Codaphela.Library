/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "VectorShapes.h"
#include "DiagramSVG.h"


//The styles' and kinds' CSS class names, in their enums' orders.
static const char* gaszDiagramBoxClasses[DBS_NumStyles] = { "diagram-box diagram-box-box", "diagram-box diagram-box-centre", "diagram-box diagram-box-minor", "diagram-box diagram-box-folded" };
static const char* gaszDiagramLineClasses[DLS_NumStyles] = { "diagram-line diagram-flow", "diagram-line diagram-base", "diagram-line diagram-holds", "diagram-line diagram-uses" };
static const char* gaszDiagramTextClasses[DTK_NumKinds] = { "diagram-title", "diagram-label", "diagram-member", "diagram-separator", "diagram-note" };


//////////////////////////////////////////////////////////////////////////
//
// How far back from its tip an arrowhead's line stops: 0 for an open
// arrowhead (the line runs to its tip) or none.
//
//////////////////////////////////////////////////////////////////////////
static float64 DiagramArrowBack(EDiagramArrow eArrow)
{
	switch (eArrow)
	{
	case DA_Triangle:
	case DA_HollowTriangle:
		return DIAGRAM_ARROW_LENGTH;
	case DA_Diamond:
	case DA_HollowDiamond:
		return DIAGRAM_ARROW_LENGTH * 3 / 2;
	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An arrowhead with its tip at psTip, pointing along the unit direction
// (fDx, fDy).
//
//////////////////////////////////////////////////////////////////////////
static void WriteDiagramArrow(CSVGWriter* pcWriter, EDiagramArrow eArrow, SFloat64Vec2* psTip, float64 fDx, float64 fDy)
{
	CVectorPath		cPath;
	SFloat64Vec2	asPoints[4];
	float64			fLength;
	float64			fNx;
	float64			fNy;
	size			uiPoints;
	bool			bHollow;

	if (eArrow == DA_None)
	{
		return;
	}
	fNx = -fDy;
	fNy = fDx;
	fLength = DiagramArrowBack(eArrow);
	bHollow = (eArrow == DA_HollowTriangle) || (eArrow == DA_HollowDiamond);
	if (eArrow == DA_Open)
	{
		asPoints[0].Init(psTip->x - fDx * DIAGRAM_ARROW_LENGTH + fNx * DIAGRAM_ARROW_HALF, psTip->y - fDy * DIAGRAM_ARROW_LENGTH + fNy * DIAGRAM_ARROW_HALF);
		asPoints[1] = *psTip;
		asPoints[2].Init(psTip->x - fDx * DIAGRAM_ARROW_LENGTH - fNx * DIAGRAM_ARROW_HALF, psTip->y - fDy * DIAGRAM_ARROW_LENGTH - fNy * DIAGRAM_ARROW_HALF);
		cPath.Init();
		AddVectorPolylineStroke(&cPath, asPoints, 3, false, DIAGRAM_LINE / 2.0, VC_Round, VJ_Round);
		pcWriter->Path(&cPath, "diagram-arrow");
		cPath.Kill();
		return;
	}
	if ((eArrow == DA_Triangle) || (eArrow == DA_HollowTriangle))
	{
		asPoints[0] = *psTip;
		asPoints[1].Init(psTip->x - fDx * fLength + fNx * DIAGRAM_ARROW_HALF, psTip->y - fDy * fLength + fNy * DIAGRAM_ARROW_HALF);
		asPoints[2].Init(psTip->x - fDx * fLength - fNx * DIAGRAM_ARROW_HALF, psTip->y - fDy * fLength - fNy * DIAGRAM_ARROW_HALF);
		uiPoints = 3;
	}
	else
	{
		asPoints[0] = *psTip;
		asPoints[1].Init(psTip->x - fDx * fLength / 2 + fNx * DIAGRAM_ARROW_HALF, psTip->y - fDy * fLength / 2 + fNy * DIAGRAM_ARROW_HALF);
		asPoints[2].Init(psTip->x - fDx * fLength, psTip->y - fDy * fLength);
		asPoints[3].Init(psTip->x - fDx * fLength / 2 - fNx * DIAGRAM_ARROW_HALF, psTip->y - fDy * fLength / 2 - fNy * DIAGRAM_ARROW_HALF);
		uiPoints = 4;
	}
	cPath.Init();
	cPath.AddPolygon(asPoints, uiPoints, false);
	pcWriter->Path(&cPath, bHollow ? "diagram-hollow" : "diagram-arrow");
	cPath.Kill();
	if (bHollow)
	{
		cPath.Init();
		AddVectorPolylineStroke(&cPath, asPoints, uiPoints, true, DIAGRAM_LINE / 2.0, VC_Butt, VJ_Mitre);
		pcWriter->Path(&cPath, "diagram-arrow");
		cPath.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A polyline as dashes DIAGRAM_DASH long with gaps as long, each its own
// stroke, round a bend too.
//
//////////////////////////////////////////////////////////////////////////
static void AddDiagramDashes(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiPoints)
{
	CArrayFloat64Vec2	asDash;
	SFloat64Vec2		sAt;
	size				i;
	float64				fLength;
	float64				fAlong;
	float64				fStart;
	float64				fDash;
	bool				bOn;

	asDash.Init();
	bOn = true;
	fDash = 0;
	*asDash.Add() = asPoints[0];
	for (i = 1; i < uiPoints; i++)
	{
		fLength = sqrt((asPoints[i].x - asPoints[i - 1].x) * (asPoints[i].x - asPoints[i - 1].x) + (asPoints[i].y - asPoints[i - 1].y) * (asPoints[i].y - asPoints[i - 1].y));
		fStart = 0;
		while (fLength - fStart > DIAGRAM_DASH - fDash)
		{
			fStart += DIAGRAM_DASH - fDash;
			fAlong = fStart / fLength;
			sAt.Init(asPoints[i - 1].x + (asPoints[i].x - asPoints[i - 1].x) * fAlong, asPoints[i - 1].y + (asPoints[i].y - asPoints[i - 1].y) * fAlong);
			if (bOn)
			{
				*asDash.Add() = sAt;
				AddVectorPolylineStroke(pcPath, asDash.GetData(), asDash.NumElements(), false, DIAGRAM_LINE / 2.0, VC_Butt, VJ_Round);
				asDash.ReInit();
			}
			else
			{
				*asDash.Add() = sAt;
			}
			bOn = !bOn;
			fDash = 0;
		}
		fDash += fLength - fStart;
		if (bOn)
		{
			*asDash.Add() = asPoints[i];
		}
	}
	if (bOn && (asDash.NumElements() >= 2))
	{
		AddVectorPolylineStroke(pcPath, asDash.GetData(), asDash.NumElements(), false, DIAGRAM_LINE / 2.0, VC_Butt, VJ_Round);
	}
	asDash.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line between boxes: its stroke stopped short of its arrowheads, the
// arrowheads, its label at the middle of its middle piece.
//
//////////////////////////////////////////////////////////////////////////
static void WriteDiagramLine(CSVGWriter* pcWriter, SDiagramLine* psLine, SInt32Vec2 sOffset)
{
	CVectorPath			cPath;
	CArrayFloat64Vec2	acPoints;
	SFloat64Vec2*		asPoints;
	SFloat64Vec2		sHead;
	SFloat64Vec2		sTail;
	size				uiPoints;
	size				i;
	float64				fLength;
	float64				fHeadX;
	float64				fHeadY;
	float64				fTailX;
	float64				fTailY;

	uiPoints = psLine->asPoints.NumElements();
	if (uiPoints < 2)
	{
		return;
	}
	acPoints.Init();
	acPoints.Resize(uiPoints);
	asPoints = acPoints.GetData();
	for (i = 0; i < uiPoints; i++)
	{
		asPoints[i].Init(psLine->asPoints.Get(i)->x + sOffset.x, psLine->asPoints.Get(i)->y + sOffset.y);
	}
	sHead = asPoints[uiPoints - 1];
	sTail = asPoints[0];
	fHeadX = sHead.x - asPoints[uiPoints - 2].x;
	fHeadY = sHead.y - asPoints[uiPoints - 2].y;
	fLength = sqrt(fHeadX * fHeadX + fHeadY * fHeadY);
	fLength = (fLength < 0.01) ? 0.01 : fLength;
	fHeadX /= fLength;
	fHeadY /= fLength;
	fTailX = sTail.x - asPoints[1].x;
	fTailY = sTail.y - asPoints[1].y;
	fLength = sqrt(fTailX * fTailX + fTailY * fTailY);
	fLength = (fLength < 0.01) ? 0.01 : fLength;
	fTailX /= fLength;
	fTailY /= fLength;
	asPoints[uiPoints - 1].Init(sHead.x - fHeadX * DiagramArrowBack((EDiagramArrow)psLine->uiHead), sHead.y - fHeadY * DiagramArrowBack((EDiagramArrow)psLine->uiHead));
	asPoints[0].Init(sTail.x - fTailX * DiagramArrowBack((EDiagramArrow)psLine->uiTail), sTail.y - fTailY * DiagramArrowBack((EDiagramArrow)psLine->uiTail));

	pcWriter->BeginGroup(gaszDiagramLineClasses[psLine->uiStyle]);
	cPath.Init();
	if (psLine->uiStyle == DLS_Uses)
	{
		AddDiagramDashes(&cPath, asPoints, uiPoints);
	}
	else
	{
		AddVectorPolylineStroke(&cPath, asPoints, uiPoints, false, DIAGRAM_LINE / 2.0, VC_Butt, VJ_Round);
	}
	pcWriter->Path(&cPath, "diagram-stroke");
	cPath.Kill();
	WriteDiagramArrow(pcWriter, (EDiagramArrow)psLine->uiHead, &sHead, fHeadX, fHeadY);
	WriteDiagramArrow(pcWriter, (EDiagramArrow)psLine->uiTail, &sTail, fTailX, fTailY);
	if (!psLine->szLabel.Empty())
	{
		i = (uiPoints - 1) / 2;
		pcWriter->Text((psLine->asPoints.Get(i)->x + psLine->asPoints.Get(i + 1)->x) / 2 + sOffset.x, (psLine->asPoints.Get(i)->y + psLine->asPoints.Get(i + 1)->y) / 2 + sOffset.y - DIAGRAM_LINE,
					   psLine->szLabel.Text(), "diagram-line-label", SA_Middle);
	}
	pcWriter->EndGroup();
	acPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box: its border, its inside within it, a rule for each separator and
// its shown lines, titles, labels and notes centred, members from the
// left.
//
//////////////////////////////////////////////////////////////////////////
static void WriteDiagramBox(CSVGWriter* pcWriter, CDiagramFonts* pcFonts, SDiagramBox* psBox, SInt32Vec2 sOffset)
{
	CVectorPath		cPath;
	SDiagramText*	psText;
	SFloat64Vec2	sMinimum;
	SFloat64Vec2	sMaximum;
	CChars			szClass;
	size			i;
	int32			iLeft;
	int32			iTop;
	int32			iY;

	iLeft = psBox->sPosition.x + sOffset.x;
	iTop = psBox->sPosition.y + sOffset.y;
	pcWriter->BeginGroup(gaszDiagramBoxClasses[psBox->uiStyle]);
	sMinimum.Init(iLeft, iTop);
	sMaximum.Init(iLeft + psBox->sSize.x, iTop + psBox->sSize.y);
	cPath.Init();
	AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, DIAGRAM_RADIUS);
	pcWriter->Path(&cPath, "diagram-border");
	cPath.Kill();
	sMinimum.Init(iLeft + DIAGRAM_LINE, iTop + DIAGRAM_LINE);
	sMaximum.Init(iLeft + psBox->sSize.x - DIAGRAM_LINE, iTop + psBox->sSize.y - DIAGRAM_LINE);
	cPath.Init();
	AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, DIAGRAM_RADIUS - DIAGRAM_LINE);
	pcWriter->Path(&cPath, "diagram-fill");
	cPath.Kill();

	for (i = 0; i < psBox->asTexts.NumElements(); i++)
	{
		psText = psBox->asTexts.Get(i);
		if (psText->iDetail > psBox->iDetail)
		{
			continue;
		}
		if (psText->uiKind == DTK_Separator)
		{
			iY = iTop + psText->iTop + (psText->iHeight - DIAGRAM_LINE) / 2;
			sMinimum.Init(iLeft + DIAGRAM_LINE, iY);
			sMaximum.Init(iLeft + psBox->sSize.x - DIAGRAM_LINE, iY + DIAGRAM_LINE);
			cPath.Init();
			AddVectorRectangle(&cPath, &sMinimum, &sMaximum);
			pcWriter->Path(&cPath, "diagram-border");
			cPath.Kill();
			continue;
		}
		szClass.Init(gaszDiagramTextClasses[psText->uiKind]);
		if ((psText->uiFont == DF_Code) || (psText->uiFont == DF_CodeBold))
		{
			szClass.Append(" diagram-code");
		}
		if ((psText->uiFont == DF_TextBold) || (psText->uiFont == DF_CodeBold))
		{
			szClass.Append(" diagram-bold");
		}
		iY = iTop + psText->iTop + pcFonts->GetAscent((EDiagramFont)psText->uiFont);
		if (psText->uiKind == DTK_Member)
		{
			pcWriter->Text(iLeft + DIAGRAM_PADDING_X, iY, psText->szText.Text(), szClass.Text(), SA_Start);
		}
		else
		{
			pcWriter->Text(iLeft + psBox->sSize.x / 2, iY, psText->szText.Text(), szClass.Text(), SA_Middle);
		}
		szClass.Kill();
	}
	pcWriter->EndGroup();
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram, laid out (CDiagramLayout), as an SVG with a margin round
// it and its title.
//
//////////////////////////////////////////////////////////////////////////
void WriteDiagramSVG(CDiagram* pcDiagram, CDiagramFonts* pcFonts, const char* szTitle, CSVGWriter* pcWriter)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;
	SInt32Vec2	sOffset;
	size		i;

	pcDiagram->GetBounds(&sMinimum, &sMaximum);
	sOffset = SInt32Vec2(DIAGRAM_MARGIN - sMinimum.x, DIAGRAM_MARGIN - sMinimum.y);
	pcWriter->Begin(sMaximum.x - sMinimum.x + 2 * DIAGRAM_MARGIN, sMaximum.y - sMinimum.y + 2 * DIAGRAM_MARGIN, "diagram", szTitle);
	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		WriteDiagramLine(pcWriter, pcDiagram->GetLine(i), sOffset);
	}
	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		if (pcDiagram->GetBox(i)->bPlaced)
		{
			WriteDiagramBox(pcWriter, pcFonts, pcDiagram->GetBox(i), sOffset);
		}
	}
	pcWriter->End();
}
