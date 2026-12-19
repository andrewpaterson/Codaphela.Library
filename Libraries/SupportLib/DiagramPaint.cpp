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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Numbers.h"
#include "DiagramPaint.h"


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
static void PaintDiagramArrow(CDiagramPainter* pcPainter, EDiagramArrow eArrow, SFloat64Vec2* psTip, float64 fDx, float64 fDy)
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
		pcPainter->Path(&cPath, DP_Arrow);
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
	pcPainter->Path(&cPath, bHollow ? DP_Hollow : DP_Arrow);
	cPath.Kill();
	if (bHollow)
	{
		cPath.Init();
		AddVectorPolylineStroke(&cPath, asPoints, uiPoints, true, DIAGRAM_LINE / 2.0, VC_Butt, VJ_Mitre);
		pcPainter->Path(&cPath, DP_Arrow);
		cPath.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A polyline as dashes DIAGRAM_DASH long with gaps as long, each its own
// stroke, round a bend too.
//
//////////////////////////////////////////////////////////////////////////
static void AddDiagramDashes(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiPoints, float64 fHalfWidth)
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
				AddVectorPolylineStroke(pcPath, asDash.GetData(), asDash.NumElements(), false, fHalfWidth, VC_Butt, VJ_Round);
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
		AddVectorPolylineStroke(pcPath, asDash.GetData(), asDash.NumElements(), false, fHalfWidth, VC_Butt, VJ_Round);
	}
	asDash.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A polyline as round dots DIAGRAM_DOT_GAP apart, the first at its start.
//
//////////////////////////////////////////////////////////////////////////
static void AddDiagramDots(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiPoints)
{
	SFloat64Vec2	sAt;
	size			i;
	float64			fLength;
	float64			fAlong;

	fAlong = 0;
	for (i = 1; i < uiPoints; i++)
	{
		fLength = sqrt((asPoints[i].x - asPoints[i - 1].x) * (asPoints[i].x - asPoints[i - 1].x) + (asPoints[i].y - asPoints[i - 1].y) * (asPoints[i].y - asPoints[i - 1].y));
		while (fAlong <= fLength)
		{
			sAt.Init(asPoints[i - 1].x + (asPoints[i].x - asPoints[i - 1].x) * fAlong / ((fLength > 0) ? fLength : 1), asPoints[i - 1].y + (asPoints[i].y - asPoints[i - 1].y) * fAlong / ((fLength > 0) ? fLength : 1));
			pcPath->AddCircle(&sAt, DIAGRAM_DOT, false);
			fAlong += DIAGRAM_DOT_GAP;
		}
		fAlong -= fLength;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A polyline's stroke in its line style: dashed (uses, overrides),
// dotted (body), heavy (by value) or plain.
//
//////////////////////////////////////////////////////////////////////////
static void AddDiagramStroke(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiPoints, EDiagramLineStyle eStyle, bool bClosed)
{
	switch (eStyle)
	{
	case DLS_Uses:
	case DLS_Overrides:
		AddDiagramDashes(pcPath, asPoints, uiPoints, DIAGRAM_LINE / 2.0);
		break;
	case DLS_Body:
		AddDiagramDots(pcPath, asPoints, uiPoints);
		break;
	case DLS_Value:
		AddVectorPolylineStroke(pcPath, asPoints, uiPoints, bClosed, DIAGRAM_HEAVY / 2.0, VC_Butt, VJ_Round);
		break;
	default:
		AddVectorPolylineStroke(pcPath, asPoints, uiPoints, bClosed, DIAGRAM_LINE / 2.0, VC_Butt, VJ_Round);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line between boxes: its stroke stopped short of its arrowheads, the
// arrowheads, its label at the middle of its middle piece.
//
//////////////////////////////////////////////////////////////////////////
static void PaintDiagramLine(CDiagramPainter* pcPainter, SDiagramLine* psLine, SInt32Vec2 sOffset)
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

	pcPainter->BeginLine(psLine);
	cPath.Init();
	AddDiagramStroke(&cPath, asPoints, uiPoints, (EDiagramLineStyle)psLine->uiStyle, false);
	pcPainter->Path(&cPath, DP_Stroke);
	cPath.Kill();
	PaintDiagramArrow(pcPainter, (EDiagramArrow)psLine->uiHead, &sHead, fHeadX, fHeadY);
	PaintDiagramArrow(pcPainter, (EDiagramArrow)psLine->uiTail, &sTail, fTailX, fTailY);
	if (!psLine->szLabel.Empty() && !psLine->bLabelPlaced)
	{
		i = (uiPoints - 1) / 2;
		pcPainter->LineLabel((psLine->asPoints.Get(i)->x + psLine->asPoints.Get(i + 1)->x) / 2 + sOffset.x, (psLine->asPoints.Get(i)->y + psLine->asPoints.Get(i + 1)->y) / 2 + sOffset.y - DIAGRAM_LINE,
							 psLine->szLabel.Text(), (EDiagramFont)psLine->uiLabelFont);
	}
	pcPainter->EndLine(psLine);
	acPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box with a dashed or dotted border: its inside whole, then the
// border's dashes or dots round the rounded rectangle along the middle
// of where a solid border is.
//
//////////////////////////////////////////////////////////////////////////
static void PaintDiagramBrokenBorder(CDiagramPainter* pcPainter, SDiagramBox* psBox, int32 iLeft, int32 iTop)
{
	CVectorPath			cPath;
	CArrayFloat64Vec2	asOutline;
	SFloat64Vec2		sMinimum;
	SFloat64Vec2		sMaximum;
	SFloat64Vec2		asCentres[4];
	float64				fRadius;
	float64				fAngle;
	float64				fInset;
	int					iCorner;
	int					iStep;

	sMinimum.Init(iLeft, iTop);
	sMaximum.Init(iLeft + psBox->sSize.x, iTop + psBox->sSize.y);
	cPath.Init();
	AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, DIAGRAM_RADIUS);
	pcPainter->Path(&cPath, DP_Fill);
	cPath.Kill();

	//The outline clockwise from the top left corner's end, each corner a quarter circle in 4 steps.
	fInset = DIAGRAM_LINE / 2.0;
	fRadius = DIAGRAM_RADIUS - fInset;
	asCentres[0].Init(iLeft + DIAGRAM_RADIUS, iTop + DIAGRAM_RADIUS);
	asCentres[1].Init(iLeft + psBox->sSize.x - DIAGRAM_RADIUS, iTop + DIAGRAM_RADIUS);
	asCentres[2].Init(iLeft + psBox->sSize.x - DIAGRAM_RADIUS, iTop + psBox->sSize.y - DIAGRAM_RADIUS);
	asCentres[3].Init(iLeft + DIAGRAM_RADIUS, iTop + psBox->sSize.y - DIAGRAM_RADIUS);
	asOutline.Init();
	for (iCorner = 0; iCorner < 4; iCorner++)
	{
		for (iStep = 0; iStep <= 4; iStep++)
		{
			fAngle = N_PI_64 * (1.0 + iCorner * 0.5 + iStep * 0.125);
			asOutline.Add()->Init(asCentres[iCorner].x + cos(fAngle) * fRadius, asCentres[iCorner].y + sin(fAngle) * fRadius);
		}
	}
	*asOutline.Add() = *asOutline.Get(0);
	cPath.Init();
	AddDiagramStroke(&cPath, asOutline.GetData(), asOutline.NumElements(), (psBox->uiBorder == DBB_Dotted) ? DLS_Body : DLS_Uses, false);
	pcPainter->Path(&cPath, DP_Border);
	cPath.Kill();
	asOutline.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A label a layout placed, over the boxes: the background behind it,
// then its rows one above the other, centred on its place.
//
//////////////////////////////////////////////////////////////////////////
static void PaintDiagramPlacedLabel(CDiagramPainter* pcPainter, CDiagramFonts* pcFonts, SDiagramLine* psLine, SInt32Vec2 sOffset)
{
	CVectorPath		cPath;
	CArrayChars		aszRows;
	SFloat64Vec2	sMinimum;
	SFloat64Vec2	sMaximum;
	size			i;
	int32			iTop;
	int32			iRow;

	sMinimum.Init(psLine->sLabel.x - psLine->sLabelSize.x / 2 + sOffset.x - DIAGRAM_LINE, psLine->sLabel.y - psLine->sLabelSize.y / 2 + sOffset.y);
	sMaximum.Init(psLine->sLabel.x + psLine->sLabelSize.x / 2 + sOffset.x + DIAGRAM_LINE, psLine->sLabel.y + psLine->sLabelSize.y / 2 + sOffset.y);
	cPath.Init();
	AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, DIAGRAM_LINE);
	pcPainter->Path(&cPath, DP_Halo);
	cPath.Kill();

	aszRows.Init();
	psLine->szLabel.Split(&aszRows, '\n');
	iTop = psLine->sLabel.y - psLine->sLabelSize.y / 2 + sOffset.y;
	iRow = pcFonts->GetLineHeight((EDiagramFont)psLine->uiLabelFont);
	for (i = 0; i < aszRows.NumElements(); i++)
	{
		pcPainter->LineLabel(psLine->sLabel.x + sOffset.x, iTop + (int32)i * iRow + pcFonts->GetAscent((EDiagramFont)psLine->uiLabelFont), aszRows.GetText(i), (EDiagramFont)psLine->uiLabelFont);
	}
	aszRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The key where its layout put it: two rows to a line, each a sample of
// its line style and head and what it means.
//
//////////////////////////////////////////////////////////////////////////
static void PaintDiagramKey(CDiagramPainter* pcPainter, CDiagramFonts* pcFonts, CDiagram* pcDiagram, SInt32Vec2 sOffset)
{
	SDiagramLine	sSample;
	SDiagramKey*	psKey;
	SInt32Vec2		sPosition;
	size			i;
	int32			iX;
	int32			iY;
	int32			iColumn;

	sPosition = pcDiagram->GetKeyPosition();
	iColumn = pcDiagram->GetKeySize().x / 2;
	for (i = 0; i < pcDiagram->NumKeys(); i++)
	{
		psKey = pcDiagram->GetKey(i);
		iX = sPosition.x + (int32)(i % 2) * iColumn;
		iY = sPosition.y + DIAGRAM_KEY_TOP + (int32)(i / 2) * DIAGRAM_KEY_ROW;
		sSample.Init(0, 0, (EDiagramLineStyle)psKey->uiStyle, (EDiagramArrow)psKey->uiHead, DA_None, NULL);
		*sSample.asPoints.Add() = SInt32Vec2(iX, iY);
		*sSample.asPoints.Add() = SInt32Vec2(iX + DIAGRAM_KEY_SAMPLE, iY);
		PaintDiagramLine(pcPainter, &sSample, sOffset);
		sSample.Kill();
		pcPainter->Text(iX + DIAGRAM_KEY_TEXT + sOffset.x, iY - pcFonts->GetLineHeight(DF_TextSmall) / 2 + pcFonts->GetAscent(DF_TextSmall) + sOffset.y, psKey->szText.Text(), DF_TextSmall, DTK_Note, DAN_Start);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box: its border, its inside within it, a rule for each separator and
// its shown lines, titles, labels and notes centred, members from the
// left.
//
//////////////////////////////////////////////////////////////////////////
static void PaintDiagramBox(CDiagramPainter* pcPainter, CDiagramFonts* pcFonts, SDiagramBox* psBox, SInt32Vec2 sOffset)
{
	CVectorPath		cPath;
	SDiagramText*	psText;
	SFloat64Vec2	sMinimum;
	SFloat64Vec2	sMaximum;
	CChars			szType;
	const char*		szName;
	size			i;
	int32			iLeft;
	int32			iTop;
	int32			iY;

	iLeft = psBox->sPosition.x + sOffset.x;
	iTop = psBox->sPosition.y + sOffset.y;
	pcPainter->BeginBox(psBox);
	if (psBox->uiBorder == DBB_Solid)
	{
		sMinimum.Init(iLeft, iTop);
		sMaximum.Init(iLeft + psBox->sSize.x, iTop + psBox->sSize.y);
		cPath.Init();
		AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, DIAGRAM_RADIUS);
		pcPainter->Path(&cPath, DP_Border);
		cPath.Kill();
		sMinimum.Init(iLeft + DIAGRAM_LINE, iTop + DIAGRAM_LINE);
		sMaximum.Init(iLeft + psBox->sSize.x - DIAGRAM_LINE, iTop + psBox->sSize.y - DIAGRAM_LINE);
		cPath.Init();
		AddVectorRoundedRectangle(&cPath, &sMinimum, &sMaximum, DIAGRAM_RADIUS - DIAGRAM_LINE);
		pcPainter->Path(&cPath, DP_Fill);
		cPath.Kill();
	}
	else
	{
		PaintDiagramBrokenBorder(pcPainter, psBox, iLeft, iTop);
	}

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
			pcPainter->Path(&cPath, DP_Border);
			cPath.Kill();
			continue;
		}
		iY = iTop + psText->iTop + pcFonts->GetAscent((EDiagramFont)psText->uiFont);
		if (psText->bUnderline && ((psText->uiKind == DTK_Member) || (psText->uiKind == DTK_Field)))
		{
			sMinimum.Init(iLeft + DIAGRAM_PADDING_X, iY + DIAGRAM_UNDERLINE_GAP);
			sMaximum.Init(iLeft + DIAGRAM_PADDING_X + psText->iWidth, iY + DIAGRAM_UNDERLINE_GAP + DIAGRAM_UNDERLINE);
			cPath.Init();
			AddVectorRectangle(&cPath, &sMinimum, &sMaximum);
			pcPainter->Path(&cPath, DP_Underline);
			cPath.Kill();
		}
		if (psText->uiKind == DTK_Member)
		{
			pcPainter->Text(iLeft + DIAGRAM_PADDING_X, iY, psText->szText.Text(), (EDiagramFont)psText->uiFont, (EDiagramTextKind)psText->uiKind, DAN_Start);
		}
		else if (psText->uiKind == DTK_Field)
		{
			szName = FindDiagramFieldName(psText->szText.Text());
			if (szName != psText->szText.Text())
			{
				szType.Init(psText->szText.Text(), 0, szName - psText->szText.Text() - 1);
				pcPainter->Text(iLeft + DIAGRAM_PADDING_X, iY, szType.Text(), (EDiagramFont)psText->uiFont, (EDiagramTextKind)psText->uiKind, DAN_Start);
				szType.Kill();
			}
			pcPainter->Text(iLeft + DIAGRAM_PADDING_X + psBox->iTypeWidth, iY, szName, (EDiagramFont)psText->uiFont, (EDiagramTextKind)psText->uiKind, DAN_Start);
		}
		else
		{
			pcPainter->Text(iLeft + psBox->sSize.x / 2, iY, psText->szText.Text(), (EDiagramFont)psText->uiFont, (EDiagramTextKind)psText->uiKind, DAN_Middle);
		}
	}
	pcPainter->EndBox(psBox);
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram, laid out (CDiagramLayout), painted moved by sOffset: its
// lines under its placed boxes, then the labels its layout placed over
// them, then its key.
//
//////////////////////////////////////////////////////////////////////////
void PaintDiagram(CDiagram* pcDiagram, CDiagramFonts* pcFonts, SInt32Vec2 sOffset, CDiagramPainter* pcPainter)
{
	size	i;

	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		PaintDiagramLine(pcPainter, pcDiagram->GetLine(i), sOffset);
	}
	for (i = 0; i < pcDiagram->NumBoxes(); i++)
	{
		if (pcDiagram->GetBox(i)->bPlaced)
		{
			PaintDiagramBox(pcPainter, pcFonts, pcDiagram->GetBox(i), sOffset);
		}
	}
	for (i = 0; i < pcDiagram->NumLines(); i++)
	{
		if (pcDiagram->GetLine(i)->bLabelPlaced && !pcDiagram->GetLine(i)->szLabel.Empty())
		{
			PaintDiagramPlacedLabel(pcPainter, pcFonts, pcDiagram->GetLine(i), sOffset);
		}
	}
	if (pcDiagram->IsKeyPlaced())
	{
		PaintDiagramKey(pcPainter, pcFonts, pcDiagram, sOffset);
	}
}
