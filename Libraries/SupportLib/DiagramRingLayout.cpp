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
#include "BaseLib/Numbers.h"
#include "BaseLib/ArrayFloat64.h"
#include "DiagramRingLayout.h"


//Where a ring 1 line's label may sit along it, from the centre's edge (0) to its box's (1): six tenths first, then
//nearer and further in turn.
static const float64 gafDiagramRingSpots[] = { 0.6, 0.55, 0.65, 0.5, 0.7, 0.45, 0.75, 0.4, 0.8, 0.35, 0.85, 0.3, 0.9 };
#define DIAGRAM_RING_NUM_SPOTS	(sizeof(gafDiagramRingSpots) / sizeof(gafDiagramRingSpots[0]))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::Init(void)
{
	mpcDiagram = NULL;
	mpcFonts = NULL;
	masBoxes.Init();
	muiRing1 = 0;
	masLabels.Init();
	masSpots.Init();
	muiCrossing = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::Kill(void)
{
	masSpots.Kill();
	masLabels.Kill();
	masBoxes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram's boxes measured and placed in their rings, its lines
// drawn straight between them, ring 1's labels and the key placed.
// False if it isn't a ring diagram: one centre, each ring 1 box joined to
// it by a line, each ring 2 box to a ring 1 box.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::Layout(CDiagram* pcDiagram, CDiagramFonts* pcFonts)
{
	float64		fRadius;

	mpcDiagram = pcDiagram;
	mpcFonts = pcFonts;
	mpcFonts->Measure(mpcDiagram);
	if (!Gather())
	{
		return false;
	}

	fRadius = DIAGRAM_RING_START;
	while (!PlaceRing1(fRadius) || !PlaceLabels())
	{
		fRadius += DIAGRAM_RING_GROW;
	}
	MakeSpots();
	PlaceRing2();
	Write();
	PlaceKey();
	return true;
}


size CDiagramRingLayout::NumCrossing(void) const { return muiCrossing; }


//////////////////////////////////////////////////////////////////////////
//
// The centre, ring 1's boxes and ring 2's, each with its line inwards and
// its size; ring 1's labels measured.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::Gather(void)
{
	SDiagramBox*		psBox;
	SDiagramLine*		psLine;
	SDiagramRingBox*	psRing;
	SInt32Vec2			sLabel;
	size				uiRing;
	size				uiOther;
	size				i;
	size				j;

	masBoxes.ReInit();
	muiRing1 = 0;
	for (uiRing = 0; uiRing <= 2; uiRing++)
	{
		for (i = 0; i < mpcDiagram->NumBoxes(); i++)
		{
			psBox = mpcDiagram->GetBox(i);
			if (psBox->uiRing != uiRing)
			{
				continue;
			}
			psRing = masBoxes.Add();
			psRing->uiBox = i;
			psRing->uiLine = MAX_SIZE;
			psRing->uiVia = MAX_SIZE;
			psRing->x = 0;
			psRing->y = 0;
			psRing->fWidth = psBox->sSize.x;
			psRing->fHeight = psBox->sSize.y;
			psRing->fSpot = 0.6;
			psRing->fLabelWidth = 0;
			psRing->fLabelHeight = 0;
		}
		if ((uiRing == 0) && (masBoxes.NumElements() != 1))
		{
			return false;
		}
		if (uiRing == 1)
		{
			muiRing1 = masBoxes.NumElements() - 1;
		}
	}

	//Each box's line inwards: ring 1's to the centre, ring 2's to a ring 1 box.
	for (i = 1; i < masBoxes.NumElements(); i++)
	{
		psRing = masBoxes.Get(i);
		for (j = 0; j < mpcDiagram->NumLines(); j++)
		{
			psLine = mpcDiagram->GetLine(j);
			if (psLine->uiFrom == psRing->uiBox)
			{
				uiOther = FindRingBox(psLine->uiTo);
			}
			else if (psLine->uiTo == psRing->uiBox)
			{
				uiOther = FindRingBox(psLine->uiFrom);
			}
			else
			{
				continue;
			}
			if ((i <= muiRing1) ? (uiOther == 0) : ((uiOther != MAX_SIZE) && (uiOther >= 1) && (uiOther <= muiRing1)))
			{
				psRing->uiLine = j;
				psRing->uiVia = uiOther;
				break;
			}
		}
		if (psRing->uiLine == MAX_SIZE)
		{
			return false;
		}
		if (i <= muiRing1)
		{
			sLabel = mpcFonts->MeasureLabel(mpcDiagram->GetLine(psRing->uiLine));
			psRing->fLabelWidth = sLabel.x;
			psRing->fLabelHeight = sLabel.y;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The place in the layout's boxes of the diagram's box; MAX_SIZE if it
// is in no ring.
//
//////////////////////////////////////////////////////////////////////////
size CDiagramRingLayout::FindRingBox(size uiBox)
{
	size	i;

	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		if (masBoxes.Get(i)->uiBox == uiBox)
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// Ring 1 round the ellipse fRadius across, from the top clockwise: each
// box at the least turn past the one before that clears it, then all
// spread evenly by the turn left over.  False if they don't fit round it,
// overlap, or come within half the ring gap of the centre.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::PlaceRing1(float64 fRadius)
{
	SDiagramRingBox*	psBox;
	SDiagramRingBox*	psOther;
	SDiagramRingBox*	psCentre;
	CArrayFloat64		afAngles;
	float64				fStart;
	float64				fEnd;
	float64				fAngle;
	float64				fSpare;
	float64				fStep;
	size				i;
	size				j;

	if (muiRing1 == 0)
	{
		return true;
	}
	fStart = -N_PI_64 / 2;
	fEnd = N_PI_64 * 1.5;
	afAngles.Init();
	fAngle = fStart;
	psOther = NULL;
	for (i = 1; i <= muiRing1; i++)
	{
		psBox = masBoxes.Get(i);
		for (;;)
		{
			psBox->x = cos(fAngle) * fRadius;
			psBox->y = sin(fAngle) * fRadius * DIAGRAM_RING_RATIO;
			if ((psOther == NULL) || !Overlaps(psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_BOX_GAP))
			{
				break;
			}
			fAngle += 0.002;
			if (fAngle > fEnd)
			{
				afAngles.Kill();
				return false;
			}
		}
		afAngles.Add(fAngle);
		psOther = psBox;
	}
	fSpare = (fEnd - fStart) - (afAngles.GetValue(muiRing1 - 1) - afAngles.GetValue(0));
	if (fSpare < 0)
	{
		afAngles.Kill();
		return false;
	}

	//Even spacing: the packed gaps widened by the spare's share.
	fStep = fSpare / muiRing1;
	for (i = 1; i <= muiRing1; i++)
	{
		psBox = masBoxes.Get(i);
		fAngle = afAngles.GetValue(i - 1) + fStep * ((float64)(i - 1) + 0.5);
		psBox->x = cos(fAngle) * fRadius;
		psBox->y = sin(fAngle) * fRadius * DIAGRAM_RING_RATIO;
	}
	afAngles.Kill();

	psCentre = masBoxes.Get(0);
	for (i = 1; i <= muiRing1; i++)
	{
		psBox = masBoxes.Get(i);
		for (j = i + 1; j <= muiRing1; j++)
		{
			psOther = masBoxes.Get(j);
			if (Overlaps(psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_BOX_GAP))
			{
				return false;
			}
		}
		if (Overlaps(psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, psCentre->x, psCentre->y, psCentre->fWidth, psCentre->fHeight, DIAGRAM_RING_GAP / 2.0))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each ring 1 label at the first spot along its line clear of the boxes
// and the labels placed before it; false if one has none (the ring must
// grow).
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::PlaceLabels(void)
{
	SDiagramRingBox*	psBox;
	SDiagramRingBox*	psOther;
	SDiagramRingRect	sRect;
	SDiagramRingRect*	psPlaced;
	size				i;
	size				j;
	size				uiSpot;
	bool				bClear;

	masLabels.ReInit();
	for (i = 1; i <= muiRing1; i++)
	{
		psBox = masBoxes.Get(i);
		if (psBox->fLabelWidth <= 0)
		{
			continue;
		}
		for (uiSpot = 0; uiSpot < DIAGRAM_RING_NUM_SPOTS; uiSpot++)
		{
			LabelRect(psBox, gafDiagramRingSpots[uiSpot], &sRect);
			bClear = true;
			for (j = 0; bClear && (j <= muiRing1); j++)
			{
				psOther = masBoxes.Get(j);
				bClear = !Overlaps(sRect.x, sRect.y, sRect.fWidth, sRect.fHeight, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_LABEL_GAP);
			}
			for (j = 0; bClear && (j < masLabels.NumElements()); j++)
			{
				psPlaced = masLabels.Get(j);
				bClear = !Overlaps(sRect.x, sRect.y, sRect.fWidth, sRect.fHeight, psPlaced->x, psPlaced->y, psPlaced->fWidth, psPlaced->fHeight, DIAGRAM_RING_LABEL_GAP);
			}
			if (bClear)
			{
				psBox->fSpot = gafDiagramRingSpots[uiSpot];
				*masLabels.Add() = sRect;
				break;
			}
		}
		if (uiSpot == DIAGRAM_RING_NUM_SPOTS)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A ring 1 box's label fSpot of the way along its line from the centre's
// edge to its own.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::LabelRect(SDiagramRingBox* psBox, float64 fSpot, SDiagramRingRect* psRect)
{
	SDiagramRingSegment	sLine;

	LineOf(masBoxes.Get(0), psBox, &sLine);
	psRect->x = sLine.x1 + (sLine.x2 - sLine.x1) * fSpot;
	psRect->y = sLine.y1 + (sLine.y2 - sLine.y1) * fSpot;
	psRect->fWidth = psBox->fLabelWidth;
	psRect->fHeight = psBox->fLabelHeight;
}


//////////////////////////////////////////////////////////////////////////
//
// Two spots by their cost, then by the order they were made in.
//
//////////////////////////////////////////////////////////////////////////
static int CompareDiagramRingSpots(const void* pvLeft, const void* pvRight)
{
	const SDiagramRingSpot*	psLeft;
	const SDiagramRingSpot*	psRight;

	psLeft = (const SDiagramRingSpot*)pvLeft;
	psRight = (const SDiagramRingSpot*)pvRight;
	if (psLeft->fCost != psRight->fCost)
	{
		return (psLeft->fCost < psRight->fCost) ? -1 : 1;
	}
	return psLeft->iOrder - psRight->iOrder;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a ring 2 box may go from its ring 1 box, the nearest first: a
// turn of a radian costs as much as moving its own distance out again.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::MakeSpots(void)
{
	SDiagramRingSpot*	psSpot;
	int					iStep;
	int					iTurn;
	int					iTurns;
	int					iSign;
	int					iOrder;

	masSpots.ReInit();
	iTurns = (int)(DIAGRAM_RING2_MOST_TURN * N_PI_64 / 180.0 / DIAGRAM_RING2_TURN);
	iOrder = 0;
	for (iStep = 0; iStep < DIAGRAM_RING2_STEPS; iStep++)
	{
		for (iTurn = 0; iTurn <= iTurns; iTurn++)
		{
			for (iSign = 1; iSign >= -1; iSign -= 2)
			{
				psSpot = masSpots.Add();
				psSpot->fDistance = DIAGRAM_RING_GAP + iStep * DIAGRAM_RING2_STEP;
				psSpot->fTurn = iTurn * DIAGRAM_RING2_TURN * iSign;
				psSpot->fCost = psSpot->fDistance * (1 + fabs(psSpot->fTurn));
				psSpot->iOrder = iOrder++;
				if (iTurn == 0)
				{
					break;
				}
			}
		}
	}
	masSpots.QuickSort(&CompareDiagramRingSpots);
}


//////////////////////////////////////////////////////////////////////////
//
// Ring 2 placed most important first; then again with those left
// crossing first (the boxes near a busy ring 1 box block the lines to
// those placed after them), keeping the order crossing least.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::PlaceRing2(void)
{
	CArrayInt			aiOrder;
	CArrayInt			aiNext;
	CArrayInt			aiCrossed;
	CArrayInt			aiBestCrossed;
	CArrayFloat64		afBest;
	SDiagramRingBox*	psBox;
	size				uiRing2;
	size				uiTotal;
	size				uiBest;
	size				i;
	int					iTry;

	muiCrossing = 0;
	uiRing2 = masBoxes.NumElements() - muiRing1 - 1;
	if (uiRing2 == 0)
	{
		return;
	}
	aiOrder.Init();
	aiNext.Init();
	aiCrossed.Init();
	aiBestCrossed.Init();
	afBest.Init();
	for (i = 0; i < uiRing2; i++)
	{
		aiOrder.Add((int)i);
	}
	uiBest = MAX_SIZE;
	for (iTry = 0; iTry < DIAGRAM_RING2_TRIES; iTry++)
	{
		uiTotal = PlaceRing2Order(&aiOrder, &aiCrossed);
		if ((uiBest == MAX_SIZE) || (uiTotal < uiBest))
		{
			uiBest = uiTotal;
			afBest.ReInit();
			for (i = 0; i < uiRing2; i++)
			{
				psBox = masBoxes.Get(muiRing1 + 1 + i);
				afBest.Add(psBox->x);
				afBest.Add(psBox->y);
			}
			aiBestCrossed.ReInit();
			aiBestCrossed.Copy(&aiCrossed);
		}
		if (uiTotal == 0)
		{
			break;
		}

		//Those crossing first, each group in its order.
		aiNext.ReInit();
		for (i = 0; i < uiRing2; i++)
		{
			if (aiCrossed.GetValue(aiOrder.GetValue(i)) != 0)
			{
				aiNext.Add(aiOrder.GetValue(i));
			}
		}
		for (i = 0; i < uiRing2; i++)
		{
			if (aiCrossed.GetValue(aiOrder.GetValue(i)) == 0)
			{
				aiNext.Add(aiOrder.GetValue(i));
			}
		}
		aiOrder.ReInit();
		aiOrder.Copy(&aiNext);
	}

	for (i = 0; i < uiRing2; i++)
	{
		psBox = masBoxes.Get(muiRing1 + 1 + i);
		psBox->x = afBest.GetValue(i * 2);
		psBox->y = afBest.GetValue(i * 2 + 1);
		if (aiBestCrossed.GetValue(i) != 0)
		{
			muiCrossing++;
		}
	}
	afBest.Kill();
	aiBestCrossed.Kill();
	aiCrossed.Kill();
	aiNext.Kill();
	aiOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ring 2's boxes placed in the order given (by their places in ring 2):
// each round its ring 1 box, facing away from the centre first, then
// turning and moving further out, at the first spot overlapping no box or
// label, covering no line drawn and with its line crossing nothing; else
// the spot crossing least.  paiCrossed gets each box's crossings, by its
// place in ring 2; it returns their total.
//
//////////////////////////////////////////////////////////////////////////
size CDiagramRingLayout::PlaceRing2Order(CArrayInt* paiOrder, CArrayInt* paiCrossed)
{
	CArrayInt					aiPlaced;
	CArrayDiagramRingSegments	asDrawn;
	SDiagramRingBox*			psBox;
	SDiagramRingBox*			psVia;
	SDiagramRingBox*			psOther;
	SDiagramRingRect*			psLabel;
	SDiagramRingSpot*			psSpot;
	size						i;
	size						j;
	size						uiSpot;
	size						uiTotal;
	float64						fAway;
	float64						fBestX;
	float64						fBestY;
	int							iBest;
	int							iCrossed;
	bool						bClear;

	aiPlaced.Init();
	asDrawn.Init();
	for (i = 1; i <= muiRing1; i++)
	{
		LineOf(masBoxes.Get(0), masBoxes.Get(i), asDrawn.Add());
	}
	paiCrossed->ReInit();
	for (i = 0; i < paiOrder->NumElements(); i++)
	{
		paiCrossed->Add(0);
	}
	uiTotal = 0;
	for (i = 0; i < paiOrder->NumElements(); i++)
	{
		psBox = masBoxes.Get(muiRing1 + 1 + paiOrder->GetValue(i));
		psVia = masBoxes.Get(psBox->uiVia);
		fAway = atan2(psVia->y, psVia->x);
		iBest = -1;
		fBestX = psVia->x + cos(fAway) * DIAGRAM_RING_GAP;
		fBestY = psVia->y + sin(fAway) * DIAGRAM_RING_GAP * DIAGRAM_RING_RATIO;
		for (uiSpot = 0; uiSpot < masSpots.NumElements(); uiSpot++)
		{
			psSpot = masSpots.Get(uiSpot);
			psBox->x = psVia->x + cos(fAway + psSpot->fTurn) * psSpot->fDistance;
			psBox->y = psVia->y + sin(fAway + psSpot->fTurn) * psSpot->fDistance * DIAGRAM_RING_RATIO;
			bClear = true;
			for (j = 0; bClear && (j <= muiRing1); j++)
			{
				psOther = masBoxes.Get(j);
				bClear = !Overlaps(psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_GAP / 3.0);
			}
			for (j = 0; bClear && (j < aiPlaced.NumElements()); j++)
			{
				psOther = masBoxes.Get(muiRing1 + 1 + aiPlaced.GetValue(j));
				bClear = !Overlaps(psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_BOX_GAP);
			}
			for (j = 0; bClear && (j < masLabels.NumElements()); j++)
			{
				psLabel = masLabels.Get(j);
				bClear = !Overlaps(psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, psLabel->x, psLabel->y, psLabel->fWidth, psLabel->fHeight, DIAGRAM_RING_BOX_GAP);
			}
			if (!bClear)
			{
				continue;
			}
			iCrossed = CountCrossings(psBox, &aiPlaced, &asDrawn);
			if ((iBest < 0) || (iCrossed < iBest))
			{
				iBest = iCrossed;
				fBestX = psBox->x;
				fBestY = psBox->y;
				if (iCrossed == 0)
				{
					break;
				}
			}
		}
		psBox->x = fBestX;
		psBox->y = fBestY;
		if (iBest < 0)
		{
			//No spot was clear of the boxes: the first, facing away.
			iBest = CountCrossings(psBox, &aiPlaced, &asDrawn);
		}
		paiCrossed->SetValue(paiOrder->GetValue(i), iBest);
		uiTotal += (size)iBest;
		aiPlaced.Add(paiOrder->GetValue(i));
		LineOf(psVia, psBox, asDrawn.Add());
	}
	asDrawn.Kill();
	aiPlaced.Kill();
	return uiTotal;
}


//////////////////////////////////////////////////////////////////////////
//
// What a ring 2 box where it is now crosses: ten for each box or label
// its line crosses (but its ring 1 box's) and each line drawn it covers,
// one for each line drawn its line crosses.
//
//////////////////////////////////////////////////////////////////////////
int CDiagramRingLayout::CountCrossings(SDiagramRingBox* psBox, CArrayInt* paiPlaced, CArrayDiagramRingSegments* pasDrawn)
{
	SDiagramRingSegment		sLine;
	SDiagramRingSegment*	psDrawn;
	SDiagramRingBox*		psVia;
	SDiagramRingBox*		psOther;
	SDiagramRingRect*		psLabel;
	size					j;
	int						iBoxes;
	int						iLines;

	psVia = masBoxes.Get(psBox->uiVia);
	LineOf(psVia, psBox, &sLine);
	iBoxes = 0;
	iLines = 0;
	for (j = 0; j <= muiRing1; j++)
	{
		psOther = masBoxes.Get(j);
		if ((psOther != psVia) && Crosses(sLine.x1, sLine.y1, sLine.x2, sLine.y2, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_LINE_CLEAR))
		{
			iBoxes++;
		}
	}
	for (j = 0; j < paiPlaced->NumElements(); j++)
	{
		psOther = masBoxes.Get(muiRing1 + 1 + paiPlaced->GetValue(j));
		if (Crosses(sLine.x1, sLine.y1, sLine.x2, sLine.y2, psOther->x, psOther->y, psOther->fWidth, psOther->fHeight, DIAGRAM_RING_LINE_CLEAR))
		{
			iBoxes++;
		}
	}
	for (j = 0; j < masLabels.NumElements(); j++)
	{
		psLabel = masLabels.Get(j);
		if (Crosses(sLine.x1, sLine.y1, sLine.x2, sLine.y2, psLabel->x, psLabel->y, psLabel->fWidth, psLabel->fHeight, DIAGRAM_RING_LINE_CLEAR))
		{
			iBoxes++;
		}
	}
	for (j = 0; j < pasDrawn->NumElements(); j++)
	{
		psDrawn = pasDrawn->Get(j);
		if (Crosses(psDrawn->x1, psDrawn->y1, psDrawn->x2, psDrawn->y2, psBox->x, psBox->y, psBox->fWidth, psBox->fHeight, DIAGRAM_RING_LINE_CLEAR))
		{
			iBoxes++;
		}
		if (LinesCross(&sLine, psDrawn))
		{
			iLines++;
		}
	}
	return 10 * iBoxes + iLines;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the line from the box's middle towards (fToX, fToY) leaves it.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::Edge(SDiagramRingBox* psBox, float64 fToX, float64 fToY, float64* pfX, float64* pfY)
{
	float64	fDx;
	float64	fDy;
	float64	fScale;
	float64	fScaleY;

	fDx = fToX - psBox->x;
	fDy = fToY - psBox->y;
	if ((fDx == 0) && (fDy == 0))
	{
		*pfX = psBox->x;
		*pfY = psBox->y;
		return;
	}
	fScale = (fDx != 0) ? (psBox->fWidth / 2) / fabs(fDx) : -1;
	fScaleY = (fDy != 0) ? (psBox->fHeight / 2) / fabs(fDy) : -1;
	if ((fScale < 0) || ((fScaleY >= 0) && (fScaleY < fScale)))
	{
		fScale = fScaleY;
	}
	*pfX = psBox->x + fDx * fScale;
	*pfY = psBox->y + fDy * fScale;
}


//////////////////////////////////////////////////////////////////////////
//
// The line between two boxes, edge to edge.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::LineOf(SDiagramRingBox* psFrom, SDiagramRingBox* psTo, SDiagramRingSegment* psLine)
{
	Edge(psFrom, psTo->x, psTo->y, &psLine->x1, &psLine->y1);
	Edge(psTo, psFrom->x, psFrom->y, &psLine->x2, &psLine->y2);
}


//////////////////////////////////////////////////////////////////////////
//
// The places into the diagram: each box's top left, each line between
// two ring boxes from edge to edge, each ring 1 label where it was put.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::Write(void)
{
	SDiagramRingBox*	psRing;
	SDiagramBox*		psBox;
	SDiagramLine*		psLine;
	SDiagramRingRect	sRect;
	SDiagramRingSegment	sSegment;
	size				uiFrom;
	size				uiTo;
	size				i;

	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		psRing = masBoxes.Get(i);
		psBox = mpcDiagram->GetBox(psRing->uiBox);
		psBox->sPosition = SInt32Vec2((int32)floor(psRing->x - psRing->fWidth / 2 + 0.5), (int32)floor(psRing->y - psRing->fHeight / 2 + 0.5));
		psBox->bPlaced = true;
	}
	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		psLine = mpcDiagram->GetLine(i);
		psLine->asPoints.ReInit();
		psLine->bLabelPlaced = false;
		uiFrom = FindRingBox(psLine->uiFrom);
		uiTo = FindRingBox(psLine->uiTo);
		if ((uiFrom == MAX_SIZE) || (uiTo == MAX_SIZE))
		{
			continue;
		}
		LineOf(masBoxes.Get(uiFrom), masBoxes.Get(uiTo), &sSegment);
		*psLine->asPoints.Add() = SInt32Vec2((int32)floor(sSegment.x1 + 0.5), (int32)floor(sSegment.y1 + 0.5));
		*psLine->asPoints.Add() = SInt32Vec2((int32)floor(sSegment.x2 + 0.5), (int32)floor(sSegment.y2 + 0.5));
	}
	for (i = 1; i <= muiRing1; i++)
	{
		psRing = masBoxes.Get(i);
		if (psRing->fLabelWidth <= 0)
		{
			continue;
		}
		psLine = mpcDiagram->GetLine(psRing->uiLine);
		LabelRect(psRing, psRing->fSpot, &sRect);
		psLine->bLabelPlaced = true;
		psLine->sLabel = SInt32Vec2((int32)floor(sRect.x + 0.5), (int32)floor(sRect.y + 0.5));
		psLine->sLabelSize = SInt32Vec2((int32)sRect.fWidth, (int32)sRect.fHeight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The key, if the diagram has one, under it from its left edge: two rows
// to a line, each column half the diagram or its widest row's.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramRingLayout::PlaceKey(void)
{
	SInt32Vec2	sMinimum;
	SInt32Vec2	sMaximum;
	size		i;
	int32		iWidest;
	int32		iWidth;
	int32		iColumn;
	int32		iRows;

	if (mpcDiagram->NumKeys() == 0)
	{
		return;
	}
	mpcDiagram->GetBounds(&sMinimum, &sMaximum);
	iWidest = 0;
	for (i = 0; i < mpcDiagram->NumKeys(); i++)
	{
		iWidth = mpcFonts->MeasureWidth(DF_TextSmall, mpcDiagram->GetKey(i)->szText.Text());
		iWidest = (iWidth > iWidest) ? iWidth : iWidest;
	}
	iColumn = DIAGRAM_KEY_TEXT + iWidest + DIAGRAM_PADDING_X;
	if (iColumn < (sMaximum.x - sMinimum.x) / 2)
	{
		iColumn = (sMaximum.x - sMinimum.x) / 2;
	}
	iRows = (int32)((mpcDiagram->NumKeys() + 1) / 2);
	mpcDiagram->PlaceKey(SInt32Vec2(sMinimum.x, sMaximum.y), SInt32Vec2(2 * iColumn, DIAGRAM_KEY_TOP + (iRows - 1) * DIAGRAM_KEY_ROW + DIAGRAM_KEY_ROW / 2));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two rectangles, by their middles and sizes, come within fGap.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::Overlaps(float64 x1, float64 y1, float64 w1, float64 h1, float64 x2, float64 y2, float64 w2, float64 h2, float64 fGap)
{
	return (fabs(x1 - x2) * 2 < w1 + w2 + 2 * fGap) && (fabs(y1 - y2) * 2 < h1 + h2 + 2 * fGap);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the line from (x1, y1) to (x2, y2) passes within fMargin of the
// rectangle by its middle and size (Liang-Barsky clipping).
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::Crosses(float64 x1, float64 y1, float64 x2, float64 y2, float64 x, float64 y, float64 fWidth, float64 fHeight, float64 fMargin)
{
	float64	afP[4];
	float64	afQ[4];
	float64	fLow;
	float64	fHigh;
	float64	fR;
	int		i;

	afP[0] = -(x2 - x1);
	afQ[0] = x1 - (x - fWidth / 2 - fMargin);
	afP[1] = x2 - x1;
	afQ[1] = x + fWidth / 2 + fMargin - x1;
	afP[2] = -(y2 - y1);
	afQ[2] = y1 - (y - fHeight / 2 - fMargin);
	afP[3] = y2 - y1;
	afQ[3] = y + fHeight / 2 + fMargin - y1;
	fLow = 0;
	fHigh = 1;
	for (i = 0; i < 4; i++)
	{
		if (afP[i] == 0)
		{
			if (afQ[i] < 0)
			{
				return false;
			}
			continue;
		}
		fR = afQ[i] / afP[i];
		if (afP[i] < 0)
		{
			fLow = (fR > fLow) ? fR : fLow;
		}
		else
		{
			fHigh = (fR < fHigh) ? fR : fHigh;
		}
		if (fLow > fHigh)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which side of the line the point is on: the sign of their cross product.
//
//////////////////////////////////////////////////////////////////////////
static float64 DiagramRingSide(SDiagramRingSegment* psLine, float64 x, float64 y)
{
	return (psLine->x2 - psLine->x1) * (y - psLine->y1) - (psLine->y2 - psLine->y1) * (x - psLine->x1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two lines cross; touching at an end isn't crossing.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramRingLayout::LinesCross(SDiagramRingSegment* psFirst, SDiagramRingSegment* psSecond)
{
	return (DiagramRingSide(psFirst, psSecond->x1, psSecond->y1) * DiagramRingSide(psFirst, psSecond->x2, psSecond->y2) < 0) &&
		   (DiagramRingSide(psSecond, psFirst->x1, psFirst->y1) * DiagramRingSide(psSecond, psFirst->x2, psFirst->y2) < 0);
}
