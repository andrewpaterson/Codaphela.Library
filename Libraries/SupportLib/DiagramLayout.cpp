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
#include "DiagramLayout.h"


//////////////////////////////////////////////////////////////////////////
//
// The website's column, its height free: what a page's diagram and the
// IDE's preview of the page are laid out to, so they match box for box.
//
//////////////////////////////////////////////////////////////////////////
void SDiagramBudget::InitSite(EGraphDirection eDirectionWanted, bool bMayTurn)
{
	iWidth = DIAGRAM_SITE_WIDTH;
	iHeight = 0;
	eDirection = eDirectionWanted;
	bTurn = bMayTurn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::Init(void)
{
	mpcDiagram = NULL;
	mpcFonts = NULL;
	meDirection = GD_TopToBottom;
	muiWrapped = 0;
	muiDropped = 0;
	msSize = SInt32Vec2(0, 0);
	masRows.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::Kill(void)
{
	KillRows();
	masRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::KillRows(void)
{
	size	i;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		masRows.Get(i)->aiBoxes.Kill();
	}
	masRows.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The diagram's boxes measured, placed and its lines' points made, to
// fit the budget if it can: true if it fits.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramLayout::Layout(CDiagram* pcDiagram, CDiagramFonts* pcFonts, SDiagramBudget* psBudget)
{
	SInt32Vec2		sWanted;
	SInt32Vec2		sTurned;
	EGraphDirection	eTurned;
	EGraphDirection	eBest;

	mpcDiagram = pcDiagram;
	mpcFonts = pcFonts;
	muiDropped = 0;
	mpcFonts->Measure(mpcDiagram);
	for (;;)
	{
		sWanted = LayOut(psBudget->eDirection, psBudget->iWidth);
		meDirection = psBudget->eDirection;
		msSize = sWanted;
		if (Fits(sWanted, psBudget))
		{
			return true;
		}

		eBest = psBudget->eDirection;
		if (psBudget->bTurn)
		{
			eTurned = GetTurned(psBudget->eDirection);
			sTurned = LayOut(eTurned, psBudget->iWidth);
			meDirection = eTurned;
			msSize = sTurned;
			if (Fits(sTurned, psBudget))
			{
				return true;
			}
			if (sTurned.x < sWanted.x)
			{
				eBest = eTurned;
			}
		}

		if (!DropDetail())
		{
			if (eBest != meDirection)
			{
				msSize = LayOut(eBest, psBudget->iWidth);
				meDirection = eBest;
			}
			return false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The way across from a direction: left to right turns top to bottom,
// top to bottom left to right.
//
//////////////////////////////////////////////////////////////////////////
EGraphDirection CDiagramLayout::GetTurned(EGraphDirection eDirection)
{
	switch (eDirection)
	{
	case GD_LeftToRight:
		return GD_TopToBottom;
	case GD_RightToLeft:
		return GD_BottomToTop;
	case GD_TopToBottom:
		return GD_LeftToRight;
	default:
		return GD_RightToLeft;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One layout in a direction: CGraphLayout's, then, top to bottom and
// wider than iWidth, its layers wrapped.  Its size.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CDiagramLayout::LayOut(EGraphDirection eDirection, int32 iWidth)
{
	CGraphLayout	cLayout;
	SDiagramBox*	psBox;
	SDiagramLine*	psLine;
	SDiagramRow*	psRow;
	SInt32Vec2		sMinimum;
	SInt32Vec2		sMaximum;
	size			i;
	size			j;
	size			uiLayer;
	int32			iBottom;

	KillRows();
	muiWrapped = 0;
	cLayout.Init();
	cLayout.SetDirection(eDirection);
	cLayout.SetGaps(DIAGRAM_LAYER_GAP, DIAGRAM_NODE_GAP);
	for (i = 0; i < mpcDiagram->NumBoxes(); i++)
	{
		psBox = mpcDiagram->GetBox(i);
		cLayout.AddNode(psBox->sSize.x, psBox->sSize.y);
	}
	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		psLine = mpcDiagram->GetLine(i);
		cLayout.AddEdge(psLine->uiFrom, psLine->uiTo);
	}
	cLayout.Layout();

	for (i = 0; i < mpcDiagram->NumBoxes(); i++)
	{
		psBox = mpcDiagram->GetBox(i);
		psBox->sPosition = cLayout.GetPosition(i);
		psBox->bPlaced = true;
	}
	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		psLine = mpcDiagram->GetLine(i);
		psLine->asPoints.ReInit();
		for (j = 0; j < cLayout.NumEdgePoints(i); j++)
		{
			*psLine->asPoints.Add() = cLayout.GetEdgePoint(i, j);
		}
	}

	if (eDirection == GD_TopToBottom)
	{
		//The layers as rows, each its boxes left to right.
		for (uiLayer = 0; uiLayer < cLayout.NumLayers(); uiLayer++)
		{
			psRow = masRows.Add();
			psRow->aiBoxes.Init();
			psRow->iTop = 0;
			psRow->iBottom = 0;
			for (i = 0; i < mpcDiagram->NumBoxes(); i++)
			{
				if ((size)cLayout.GetLayer(i) != uiLayer)
				{
					continue;
				}
				psBox = mpcDiagram->GetBox(i);
				iBottom = psBox->sPosition.y + psBox->sSize.y;
				if (psRow->aiBoxes.NumElements() == 0)
				{
					psRow->iTop = psBox->sPosition.y;
					psRow->iBottom = iBottom;
				}
				psRow->iTop = (psBox->sPosition.y < psRow->iTop) ? psBox->sPosition.y : psRow->iTop;
				psRow->iBottom = (iBottom > psRow->iBottom) ? iBottom : psRow->iBottom;
				for (j = 0; j < psRow->aiBoxes.NumElements(); j++)
				{
					if (cLayout.GetOrder(psRow->aiBoxes.GetValue(j)) > cLayout.GetOrder(i))
					{
						break;
					}
				}
				psRow->aiBoxes.InsertAt((int)i, j);
			}
		}
		if (cLayout.GetLayoutSize().x > iWidth)
		{
			Wrap(iWidth);
		}
		RouteClassLines();
	}
	cLayout.Kill();

	Normalise();
	mpcDiagram->GetBounds(&sMinimum, &sMaximum);
	return SInt32Vec2(sMaximum.x - sMinimum.x, sMaximum.y - sMinimum.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Each layer too wide for iWidth split into rows, centred, each the next
// below the last; a layer that fits moved in to fit too.  The rows are
// stacked again with the layer gap between them, and every line routed
// again (the layout's bends were for its layers).
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::Wrap(int32 iWidth)
{
	CArrayDiagramRows	asRows;
	SDiagramRow*		psLayer;
	SDiagramRow*		psRow;
	SDiagramBox*		psBox;
	size				i;
	size				j;
	size				uiStart;
	int32				iY;
	int32				iRowWidth;
	int32				iX;
	int32				iHeight;
	int32				iLeft;
	int32				iRight;
	int32				iShift;

	asRows.Init();
	iY = 0;
	for (i = 0; i < masRows.NumElements(); i++)
	{
		psLayer = masRows.Get(i);
		iLeft = 0;
		iRight = 0;
		for (j = 0; j < psLayer->aiBoxes.NumElements(); j++)
		{
			psBox = GetRowBox(psLayer, j);
			iLeft = ((j == 0) || (psBox->sPosition.x < iLeft)) ? psBox->sPosition.x : iLeft;
			iRight = ((j == 0) || (psBox->sPosition.x + psBox->sSize.x > iRight)) ? psBox->sPosition.x + psBox->sSize.x : iRight;
		}

		if (iRight - iLeft <= iWidth)
		{
			//It fits: kept as the layout spaced it, centred if it stood out of the width.
			iShift = ((iLeft < 0) || (iRight > iWidth)) ? (iWidth - (iRight - iLeft)) / 2 - iLeft : 0;
			psRow = asRows.Add();
			psRow->aiBoxes.Init();
			psRow->aiBoxes.Copy(&psLayer->aiBoxes);
			iHeight = psLayer->iBottom - psLayer->iTop;
			for (j = 0; j < psRow->aiBoxes.NumElements(); j++)
			{
				psBox = GetRowBox(psRow, j);
				psBox->sPosition.x += iShift;
				psBox->sPosition.y += iY - psLayer->iTop;
			}
			psRow->iTop = iY;
			psRow->iBottom = iY + iHeight;
			iY = psRow->iBottom + DIAGRAM_LAYER_GAP;
			continue;
		}

		//Too wide: as many boxes to a row as fit, in the layer's order.
		uiStart = 0;
		while (uiStart < psLayer->aiBoxes.NumElements())
		{
			iRowWidth = 0;
			iHeight = 0;
			for (j = uiStart; j < psLayer->aiBoxes.NumElements(); j++)
			{
				psBox = GetRowBox(psLayer, j);
				if ((j > uiStart) && (iRowWidth + DIAGRAM_NODE_GAP + psBox->sSize.x > iWidth))
				{
					break;
				}
				iRowWidth += ((j > uiStart) ? DIAGRAM_NODE_GAP : 0) + psBox->sSize.x;
				iHeight = (psBox->sSize.y > iHeight) ? psBox->sSize.y : iHeight;
			}
			psRow = asRows.Add();
			psRow->aiBoxes.Init();
			psRow->iTop = iY;
			psRow->iBottom = iY + iHeight;
			iX = (iWidth - iRowWidth) / 2;
			iX = (iX < 0) ? 0 : iX;
			for (; uiStart < j; uiStart++)
			{
				psBox = GetRowBox(psLayer, uiStart);
				psBox->sPosition = SInt32Vec2(iX, iY + (iHeight - psBox->sSize.y) / 2);
				iX += psBox->sSize.x + DIAGRAM_NODE_GAP;
				psRow->aiBoxes.Add(psLayer->aiBoxes.GetValue(uiStart));
			}
			iY = psRow->iBottom + DIAGRAM_LAYER_GAP;
			if (uiStart < psLayer->aiBoxes.NumElements())
			{
				muiWrapped++;
			}
		}
	}

	KillRows();
	for (i = 0; i < asRows.NumElements(); i++)
	{
		psRow = asRows.Get(i);
		*masRows.Add() = *psRow;
	}
	asRows.Kill();

	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		Route(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line from its upper box's bottom to its lower box's top, through the
// rows between them: across in the channel above each row to the gap in
// it nearest its end, and down that gap.  Boxes in one row are joined
// side to side.  A line to its own box has no points.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::Route(size uiLine)
{
	SDiagramLine*	psLine;
	SDiagramBox*	psUpper;
	SDiagramBox*	psLower;
	SDiagramBox*	psFrom;
	SDiagramBox*	psTo;
	CArrayInt32Vec2	asPoints;
	SInt32Vec2		sStart;
	SInt32Vec2		sEnd;
	SInt32Vec2*		psPoint;
	size			uiUpper;
	size			uiLower;
	size			uiRow;
	size			i;
	int32			iX;
	int32			iChannel;
	bool			bUp;

	psLine = mpcDiagram->GetLine(uiLine);
	psLine->asPoints.ReInit();
	if (psLine->uiFrom == psLine->uiTo)
	{
		return;
	}
	psFrom = mpcDiagram->GetBox(psLine->uiFrom);
	psTo = mpcDiagram->GetBox(psLine->uiTo);
	uiUpper = FindRow(psLine->uiFrom);
	uiLower = FindRow(psLine->uiTo);
	if (uiUpper == uiLower)
	{
		bUp = psTo->sPosition.x < psFrom->sPosition.x;
		sStart = SInt32Vec2(bUp ? psFrom->sPosition.x : psFrom->sPosition.x + psFrom->sSize.x, psFrom->sPosition.y + psFrom->sSize.y / 2);
		sEnd = SInt32Vec2(bUp ? psTo->sPosition.x + psTo->sSize.x : psTo->sPosition.x, psTo->sPosition.y + psTo->sSize.y / 2);
		*psLine->asPoints.Add() = sStart;
		*psLine->asPoints.Add() = sEnd;
		return;
	}

	bUp = uiLower < uiUpper;
	psUpper = bUp ? psTo : psFrom;
	psLower = bUp ? psFrom : psTo;
	if (bUp)
	{
		uiRow = uiUpper;
		uiUpper = uiLower;
		uiLower = uiRow;
	}
	sStart = SInt32Vec2(psUpper->sPosition.x + psUpper->sSize.x / 2, psUpper->sPosition.y + psUpper->sSize.y);
	sEnd = SInt32Vec2(psLower->sPosition.x + psLower->sSize.x / 2, psLower->sPosition.y);

	asPoints.Init();
	*asPoints.Add() = sStart;
	iX = sStart.x;
	for (uiRow = uiUpper + 1; uiRow <= uiLower; uiRow++)
	{
		iChannel = masRows.Get(uiRow)->iTop - DIAGRAM_LAYER_GAP / 2;
		*asPoints.Add() = SInt32Vec2(iX, iChannel);
		iX = (uiRow == uiLower) ? sEnd.x : FindGap(masRows.Get(uiRow), sEnd.x);
		*asPoints.Add() = SInt32Vec2(iX, iChannel);
	}
	*asPoints.Add() = sEnd;

	//Points that make no bend left out.
	for (i = 0; i < asPoints.NumElements(); i++)
	{
		psPoint = asPoints.Get(bUp ? asPoints.NumElements() - 1 - i : i);
		if ((psLine->asPoints.NumElements() > 0) && (psLine->asPoints.Tail()->x == psPoint->x) && (psLine->asPoints.Tail()->y == psPoint->y))
		{
			continue;
		}
		if ((psLine->asPoints.NumElements() >= 2) &&
			(((psLine->asPoints.Get(psLine->asPoints.NumElements() - 2)->x == psPoint->x) && (psLine->asPoints.Tail()->x == psPoint->x)) ||
			 ((psLine->asPoints.Get(psLine->asPoints.NumElements() - 2)->y == psPoint->y) && (psLine->asPoints.Tail()->y == psPoint->y))))
		{
			*psLine->asPoints.Tail() = *psPoint;
			continue;
		}
		*psLine->asPoints.Add() = *psPoint;
	}
	asPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A row's uiIndex'th box, left to right.
//
//////////////////////////////////////////////////////////////////////////
SDiagramBox* CDiagramLayout::GetRowBox(SDiagramRow* psRow, size uiIndex)
{
	return mpcDiagram->GetBox(psRow->aiBoxes.GetValue(uiIndex));
}


//////////////////////////////////////////////////////////////////////////
//
// The row a box is in, the last row if none holds it.
//
//////////////////////////////////////////////////////////////////////////
size CDiagramLayout::FindRow(size uiBox)
{
	size	i;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		if (masRows.Get(i)->aiBoxes.Find((int)uiBox) != ARRAY_ELEMENT_NOT_FOUND)
		{
			return i;
		}
	}
	return masRows.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the gap in a row nearest iX: between two of its boxes,
// or beside its first or last.
//
//////////////////////////////////////////////////////////////////////////
int32 CDiagramLayout::FindGap(SDiagramRow* psRow, int32 iX)
{
	SDiagramBox*	psBox;
	SDiagramBox*	psNext;
	size			i;
	int32			iGap;
	int32			iBest;
	int32			iDistance;
	int32			iBestDistance;

	psBox = GetRowBox(psRow, 0);
	iBest = psBox->sPosition.x - DIAGRAM_NODE_GAP / 2;
	iBestDistance = (iBest > iX) ? iBest - iX : iX - iBest;
	for (i = 0; i < psRow->aiBoxes.NumElements(); i++)
	{
		psBox = GetRowBox(psRow, i);
		if (i + 1 < psRow->aiBoxes.NumElements())
		{
			psNext = GetRowBox(psRow, i + 1);
			iGap = (psBox->sPosition.x + psBox->sSize.x + psNext->sPosition.x) / 2;
		}
		else
		{
			iGap = psBox->sPosition.x + psBox->sSize.x + DIAGRAM_NODE_GAP / 2;
		}
		iDistance = (iGap > iX) ? iGap - iX : iX - iGap;
		if (iDistance < iBestDistance)
		{
			iBest = iGap;
			iBestDistance = iDistance;
		}
	}
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything moved so the bounds' top left is 0, 0.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::Normalise(void)
{
	SInt32Vec2		sMinimum;
	SInt32Vec2		sMaximum;
	SDiagramLine*	psLine;
	SInt32Vec2*		psPoint;
	size			i;
	size			j;

	mpcDiagram->GetBounds(&sMinimum, &sMaximum);
	if ((sMinimum.x == 0) && (sMinimum.y == 0))
	{
		return;
	}
	for (i = 0; i < mpcDiagram->NumBoxes(); i++)
	{
		mpcDiagram->GetBox(i)->sPosition.x -= sMinimum.x;
		mpcDiagram->GetBox(i)->sPosition.y -= sMinimum.y;
	}
	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		psLine = mpcDiagram->GetLine(i);
		for (j = 0; j < psLine->asPoints.NumElements(); j++)
		{
			psPoint = psLine->asPoints.Get(j);
			psPoint->x -= sMinimum.x;
			psPoint->y -= sMinimum.y;
		}
		psLine->sLabel.x -= sMinimum.x;
		psLine->sLabel.y -= sMinimum.y;
	}
	for (i = 0; i < masRows.NumElements(); i++)
	{
		masRows.Get(i)->iTop -= sMinimum.y;
		masRows.Get(i)->iBottom -= sMinimum.y;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramLayout::Fits(SInt32Vec2 sSize, SDiagramBudget* psBudget)
{
	return (sSize.x <= psBudget->iWidth) && ((psBudget->iHeight == 0) || (sSize.y <= psBudget->iHeight));
}


//////////////////////////////////////////////////////////////////////////
//
// The least important box showing more than its name (the latest of
// equals) dropped to its name and measured again: false if none is left.
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramLayout::DropDetail(void)
{
	SDiagramBox*	psBox;
	SDiagramBox*	psLeast;
	size			i;
	size			uiLeast;

	psLeast = NULL;
	uiLeast = 0;
	for (i = 0; i < mpcDiagram->NumBoxes(); i++)
	{
		psBox = mpcDiagram->GetBox(i);
		if ((psBox->iDetail > 0) && (mpcDiagram->NumShown(i) > 1) && ((psLeast == NULL) || (psBox->fImportance <= psLeast->fImportance)))
		{
			psLeast = psBox;
			uiLeast = i;
		}
	}
	if (psLeast == NULL)
	{
		return false;
	}
	psLeast->iDetail = 0;
	mpcFonts->MeasureBox(mpcDiagram, uiLeast);
	muiDropped++;
	return true;
}


EGraphDirection CDiagramLayout::GetDirection(void) const { return meDirection; }
size CDiagramLayout::NumWrapped(void) const { return muiWrapped; }
size CDiagramLayout::NumDropped(void) const { return muiDropped; }
SInt32Vec2 CDiagramLayout::GetSize(void) const { return msSize; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramRoute::Init(void)
{
	uiLine = 0;
	uiUpper = 0;
	uiLower = 0;
	uiUpperRow = 0;
	uiLowerRow = 0;
	aiXs.Init();
	aiYs.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SDiagramRoute::Kill(void)
{
	aiYs.Kill();
	aiXs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A class diagram's lines (every line but a flowchart's), top to bottom,
// routed so each can be told apart: each leaves and reaches its boxes at
// a place of its own, spread along the edge in the order of the boxes
// at their other ends (so a box's owners' diamonds don't sit on one
// another); each crosses a channel at a height of its own; and its label
// is beside its last leg, into the lower box, where it is the only line.
// A line between boxes of one row keeps its straight join.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::RouteClassLines(void)
{
	CArrayDiagramRoutes	asRoutes;
	SDiagramRoute*		psRoute;
	SDiagramLine*		psLine;
	SInt32Vec2*			psPoint;
	CArrayInt32Vec2		asPoints;
	size				uiUpperRow;
	size				uiLowerRow;
	size				uiRow;
	size				i;
	size				j;
	int32				iX;

	asRoutes.Init();
	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		psLine = mpcDiagram->GetLine(i);
		if ((psLine->uiStyle == DLS_Flow) || (psLine->uiFrom == psLine->uiTo))
		{
			continue;
		}
		uiUpperRow = FindRow(psLine->uiFrom);
		uiLowerRow = FindRow(psLine->uiTo);
		if (uiUpperRow == uiLowerRow)
		{
			continue;
		}
		psRoute = asRoutes.Add();
		psRoute->Init();
		psRoute->uiLine = i;
		if (uiUpperRow < uiLowerRow)
		{
			psRoute->uiUpper = psLine->uiFrom;
			psRoute->uiLower = psLine->uiTo;
			psRoute->uiUpperRow = uiUpperRow;
			psRoute->uiLowerRow = uiLowerRow;
		}
		else
		{
			psRoute->uiUpper = psLine->uiTo;
			psRoute->uiLower = psLine->uiFrom;
			psRoute->uiUpperRow = uiLowerRow;
			psRoute->uiLowerRow = uiUpperRow;
		}
	}
	if (asRoutes.NumElements() == 0)
	{
		asRoutes.Kill();
		return;
	}

	for (i = 0; i < mpcDiagram->NumBoxes(); i++)
	{
		PlacePorts(&asRoutes, i, true);
		PlacePorts(&asRoutes, i, false);
	}

	//Down the gaps: from the upper port, across each channel to the gap in the next row nearest the lower port.
	for (i = 0; i < asRoutes.NumElements(); i++)
	{
		psRoute = asRoutes.Get(i);
		iX = psRoute->aiXs.GetValue(1);
		psRoute->aiXs.RemoveAt(1);
		for (uiRow = psRoute->uiUpperRow + 2; uiRow <= psRoute->uiLowerRow; uiRow++)
		{
			psRoute->aiXs.Add(FindGap(masRows.Get(uiRow - 1), iX));
		}
		psRoute->aiXs.Add(iX);
	}
	for (uiRow = 1; uiRow + 1 < masRows.NumElements(); uiRow++)
	{
		SpreadGaps(&asRoutes, uiRow);
	}
	for (uiRow = 1; uiRow < masRows.NumElements(); uiRow++)
	{
		PlaceChannel(&asRoutes, uiRow);
	}

	for (i = 0; i < asRoutes.NumElements(); i++)
	{
		psRoute = asRoutes.Get(i);
		psLine = mpcDiagram->GetLine(psRoute->uiLine);
		asPoints.Init();
		*asPoints.Add() = SInt32Vec2(psRoute->aiXs.GetValue(0), mpcDiagram->GetBox(psRoute->uiUpper)->sPosition.y + mpcDiagram->GetBox(psRoute->uiUpper)->sSize.y);
		for (j = 0; j < psRoute->aiYs.NumElements(); j++)
		{
			*asPoints.Add() = SInt32Vec2(psRoute->aiXs.GetValue(j), psRoute->aiYs.GetValue(j));
			*asPoints.Add() = SInt32Vec2(psRoute->aiXs.GetValue(j + 1), psRoute->aiYs.GetValue(j));
		}
		*asPoints.Add() = SInt32Vec2(*psRoute->aiXs.Tail(), mpcDiagram->GetBox(psRoute->uiLower)->sPosition.y);

		psLine->asPoints.ReInit();
		for (j = 0; j < asPoints.NumElements(); j++)
		{
			psPoint = asPoints.Get((psRoute->uiUpper == psLine->uiFrom) ? j : asPoints.NumElements() - 1 - j);
			if ((psLine->asPoints.NumElements() > 0) && (psLine->asPoints.Tail()->x == psPoint->x) && (psLine->asPoints.Tail()->y == psPoint->y))
			{
				continue;
			}
			*psLine->asPoints.Add() = *psPoint;
		}
		asPoints.Kill();
		PlaceLabel(psRoute);
	}

	for (i = 0; i < asRoutes.NumElements(); i++)
	{
		asRoutes.Get(i)->Kill();
	}
	asRoutes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The places on a box's bottom (or top) edge of the routes leaving (or
// reaching) it there.  A route's end has a place of its own if it has an
// arrowhead there, or is its line's labelled start (the label is beside
// it); the others share one, so lines with nothing to tell apart at the
// box join it as one.  The places are spread evenly along the edge in the
// order of the boxes at the routes' other ends, left to right (the shared
// one at the middle of its routes').  The upper port is a route's first
// x, the lower port its second until the channels are placed.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::PlacePorts(CArrayDiagramRoutes* pasRoutes, size uiBox, bool bBottom)
{
	CArrayInt		aiRoutes;		//Each place's route; -1 for the shared place.
	CArrayInt		aiOthers;		//Each place's other end's middle.
	CArrayInt		aiShared;
	SDiagramRoute*	psRoute;
	SDiagramLine*	psLine;
	SDiagramBox*	psBox;
	SDiagramBox*	psOther;
	size			i;
	size			j;
	int32			iOther;
	int32			iX;
	int64			iSum;
	bool			bFrom;
	bool			bOwn;

	aiRoutes.Init();
	aiOthers.Init();
	aiShared.Init();
	iSum = 0;
	for (i = 0; i < pasRoutes->NumElements(); i++)
	{
		psRoute = pasRoutes->Get(i);
		if ((bBottom ? psRoute->uiUpper : psRoute->uiLower) != uiBox)
		{
			continue;
		}
		psOther = mpcDiagram->GetBox(bBottom ? psRoute->uiLower : psRoute->uiUpper);
		iOther = psOther->sPosition.x + psOther->sSize.x / 2;
		psLine = mpcDiagram->GetLine(psRoute->uiLine);
		bFrom = psLine->uiFrom == uiBox;
		bOwn = ((bFrom ? psLine->uiTail : psLine->uiHead) != DA_None) || (bFrom && !psLine->szLabel.Empty());
		if (!bOwn)
		{
			aiShared.Add((int)i);
			iSum += iOther;
			continue;
		}
		for (j = 0; j < aiOthers.NumElements(); j++)
		{
			if (iOther < aiOthers.GetValue(j))
			{
				break;
			}
		}
		aiOthers.InsertAt(iOther, j);
		aiRoutes.InsertAt((int)i, j);
	}
	if (aiShared.NumElements() > 0)
	{
		iOther = (int32)(iSum / (int64)aiShared.NumElements());
		for (j = 0; j < aiOthers.NumElements(); j++)
		{
			if (iOther < aiOthers.GetValue(j))
			{
				break;
			}
		}
		aiOthers.InsertAt(iOther, j);
		aiRoutes.InsertAt(-1, j);
	}

	psBox = mpcDiagram->GetBox(uiBox);
	for (i = 0; i < aiRoutes.NumElements(); i++)
	{
		iX = psBox->sPosition.x + (int32)((int64)psBox->sSize.x * (int64)(i + 1) / (int64)(aiRoutes.NumElements() + 1));
		for (j = 0; j < ((aiRoutes.GetValue(i) < 0) ? aiShared.NumElements() : 1); j++)
		{
			psRoute = pasRoutes->Get((aiRoutes.GetValue(i) < 0) ? aiShared.GetValue(j) : aiRoutes.GetValue(i));
			if (bBottom)
			{
				psRoute->aiXs.InsertAt(iX, 0);
			}
			else
			{
				psRoute->aiXs.Add(iX);
			}
		}
	}
	aiShared.Kill();
	aiOthers.Kill();
	aiRoutes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The routes passing down one gap of a row they pass, side by side across
// it rather than on one another: in the order of their ends, left to
// right, as close as DIAGRAM_CHANNEL_STEP / 2, closer if the gap is too
// narrow for them.  Routes ending at one place stay one line.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::SpreadGaps(CArrayDiagramRoutes* pasRoutes, size uiRow)
{
	CArrayInt		aiDone;
	CArrayInt		aiGap;			//The routes down one gap, and their ends.
	CArrayInt		aiEnds;
	CArrayInt		aiPlaces;		//Their different ends.
	SDiagramRoute*	psRoute;
	SDiagramRoute*	psOther;
	size			i;
	size			j;
	size			k;
	int32			iX;
	int32			iEnd;
	int32			iStep;
	int32			iPlace;

	aiDone.Init();
	aiGap.Init();
	aiEnds.Init();
	aiPlaces.Init();
	for (i = 0; i < pasRoutes->NumElements(); i++)
	{
		psRoute = pasRoutes->Get(i);
		if ((uiRow <= psRoute->uiUpperRow) || (uiRow >= psRoute->uiLowerRow) || (aiDone.Find((int)i) != ARRAY_ELEMENT_NOT_FOUND))
		{
			continue;
		}
		iX = psRoute->aiXs.GetValue(uiRow - psRoute->uiUpperRow);
		aiGap.ReInit();
		aiEnds.ReInit();
		aiPlaces.ReInit();
		for (j = i; j < pasRoutes->NumElements(); j++)
		{
			psOther = pasRoutes->Get(j);
			if ((uiRow <= psOther->uiUpperRow) || (uiRow >= psOther->uiLowerRow) || (psOther->aiXs.GetValue(uiRow - psOther->uiUpperRow) != iX))
			{
				continue;
			}
			iEnd = *psOther->aiXs.Tail();
			for (k = 0; k < aiEnds.NumElements(); k++)
			{
				if (iEnd < aiEnds.GetValue(k))
				{
					break;
				}
			}
			aiEnds.InsertAt(iEnd, k);
			aiGap.InsertAt((int)j, k);
			aiDone.Add((int)j);
			if (aiPlaces.Find(iEnd) == ARRAY_ELEMENT_NOT_FOUND)
			{
				aiPlaces.Add(iEnd);
			}
		}
		iStep = (DIAGRAM_NODE_GAP - 2 * DIAGRAM_LINE) / (int32)aiPlaces.NumElements();
		iStep = (iStep > DIAGRAM_CHANNEL_STEP / 2) ? DIAGRAM_CHANNEL_STEP / 2 : iStep;
		iPlace = -1;
		for (k = 0; k < aiGap.NumElements(); k++)
		{
			iPlace += ((k == 0) || (aiEnds.GetValue(k) != aiEnds.GetValue(k - 1))) ? 1 : 0;
			psOther = pasRoutes->Get(aiGap.GetValue(k));
			psOther->aiXs.SetValue(uiRow - psOther->uiUpperRow, iX + (2 * iPlace + 1 - (int32)aiPlaces.NumElements()) * iStep / 2);
		}
	}
	aiPlaces.Kill();
	aiEnds.Kill();
	aiGap.Kill();
	aiDone.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The heights the routes crossing the channel above a row cross it at.
// Routes crossing between the same two places share one; those going
// right are ranked by where they come down into it, the rightmost
// highest, and those going left the other way about, the leftmost
// highest, so two routes from one box don't cross.  The two kinds share
// the levels, spread evenly down the channel between a band under the
// row above, for the labels and arrowheads at its routes' starts, and one
// over the row below, for those at their ends; a route going straight
// down needs none.  A channel too short for them pushes the rows below
// it down.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::PlaceChannel(CArrayDiagramRoutes* pasRoutes, size uiRow)
{
	CArrayInt		aiRight;		//The levels going right, each its first route; and their keys.
	CArrayInt		aiRightKeys;
	CArrayInt		aiLeft;
	CArrayInt		aiLeftKeys;
	CArrayInt		aiLevels;		//Each route's level; -1 for none.
	CArrayInt*		paiRoutes;
	CArrayInt*		paiKeys;
	SDiagramRoute*	psRoute;
	SDiagramRoute*	psShared;
	SDiagramLine*	psLine;
	SInt32Vec2		sLabel;
	size			i;
	size			j;
	size			uiChannel;
	size			uiLevels;
	int32			iIn;
	int32			iOut;
	int32			iKey;
	int32			iTop;
	int32			iBottom;
	int32			iTopBand;
	int32			iBottomBand;
	int32			iNeeded;
	int					iLevel;

	aiRight.Init();
	aiRightKeys.Init();
	aiLeft.Init();
	aiLeftKeys.Init();
	aiLevels.Init();
	iTopBand = DIAGRAM_ARROW_LENGTH + 2 * DIAGRAM_LINE;
	iBottomBand = DIAGRAM_ARROW_LENGTH + 2 * DIAGRAM_LINE;
	for (i = 0; i < pasRoutes->NumElements(); i++)
	{
		psRoute = pasRoutes->Get(i);
		aiLevels.Add(-1);
		if ((uiRow <= psRoute->uiUpperRow) || (uiRow > psRoute->uiLowerRow))
		{
			continue;
		}
		psLine = mpcDiagram->GetLine(psRoute->uiLine);
		if (!psLine->szLabel.Empty() && ((uiRow == psRoute->uiUpperRow + 1) || (uiRow == psRoute->uiLowerRow)))
		{
			sLabel = mpcFonts->MeasureLabel(psLine);
			if ((uiRow == psRoute->uiUpperRow + 1) && (psRoute->uiUpper == psLine->uiFrom))
			{
				iTopBand = (sLabel.y + 2 * DIAGRAM_LINE > iTopBand) ? sLabel.y + 2 * DIAGRAM_LINE : iTopBand;
			}
			if ((uiRow == psRoute->uiLowerRow) && (psRoute->uiLower == psLine->uiFrom))
			{
				iBottomBand = (sLabel.y + 2 * DIAGRAM_LINE > iBottomBand) ? sLabel.y + 2 * DIAGRAM_LINE : iBottomBand;
			}
		}
		uiChannel = uiRow - psRoute->uiUpperRow - 1;
		iIn = psRoute->aiXs.GetValue(uiChannel);
		iOut = psRoute->aiXs.GetValue(uiChannel + 1);
		if (iIn == iOut)
		{
			continue;
		}
		paiRoutes = (iOut > iIn) ? &aiRight : &aiLeft;
		paiKeys = (iOut > iIn) ? &aiRightKeys : &aiLeftKeys;
		iKey = (iOut > iIn) ? -iIn : iIn;
		for (j = 0; j < paiRoutes->NumElements(); j++)
		{
			psShared = pasRoutes->Get(paiRoutes->GetValue(j));
			if ((psShared->aiXs.GetValue(uiRow - psShared->uiUpperRow - 1) == iIn) && (psShared->aiXs.GetValue(uiRow - psShared->uiUpperRow) == iOut))
			{
				break;
			}
		}
		if (j < paiRoutes->NumElements())
		{
			aiLevels.SetValue(i, paiRoutes->GetValue(j));
			continue;
		}
		for (j = 0; j < paiKeys->NumElements(); j++)
		{
			if (iKey < paiKeys->GetValue(j))
			{
				break;
			}
		}
		paiKeys->InsertAt(iKey, j);
		paiRoutes->InsertAt((int)i, j);
	}

	uiLevels = (aiRight.NumElements() > aiLeft.NumElements()) ? aiRight.NumElements() : aiLeft.NumElements();
	iNeeded = iTopBand + iBottomBand + (int32)(uiLevels + 1) * DIAGRAM_CHANNEL_STEP;
	if (iNeeded > masRows.Get(uiRow)->iTop - masRows.Get(uiRow - 1)->iBottom)
	{
		ShiftRows(pasRoutes, uiRow, iNeeded - (masRows.Get(uiRow)->iTop - masRows.Get(uiRow - 1)->iBottom));
	}
	iTop = masRows.Get(uiRow - 1)->iBottom + iTopBand;
	iBottom = masRows.Get(uiRow)->iTop - iBottomBand;

	//A level's first route's height, then the routes sharing it theirs.
	for (j = 0; j < 2; j++)
	{
		paiRoutes = (j == 0) ? &aiRight : &aiLeft;
		for (i = 0; i < paiRoutes->NumElements(); i++)
		{
			aiLevels.SetValue(paiRoutes->GetValue(i), -2 - (int)i);
		}
	}
	for (i = 0; i < pasRoutes->NumElements(); i++)
	{
		psRoute = pasRoutes->Get(i);
		if ((uiRow <= psRoute->uiUpperRow) || (uiRow > psRoute->uiLowerRow))
		{
			continue;
		}
		iLevel = aiLevels.GetValue(i);
		if (iLevel >= 0)
		{
			iLevel = aiLevels.GetValue(iLevel);
		}
		if (iLevel == -1)
		{
			psRoute->aiYs.Add((iTop + iBottom) / 2);
		}
		else
		{
			psRoute->aiYs.Add(iTop + (int32)((int64)(iBottom - iTop) * (int64)(-1 - iLevel) / (int64)(uiLevels + 1)));
		}
	}
	aiLevels.Kill();
	aiLeftKeys.Kill();
	aiLeft.Kill();
	aiRightKeys.Kill();
	aiRight.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rows from uiRow down moved iDistance lower, their boxes with them,
// and the lines no route is made for between boxes of those rows.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::ShiftRows(CArrayDiagramRoutes* pasRoutes, size uiRow, int32 iDistance)
{
	SDiagramRow*	psRow;
	SDiagramLine*	psLine;
	size			i;
	size			j;
	bool			bRouted;

	for (i = uiRow; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		psRow->iTop += iDistance;
		psRow->iBottom += iDistance;
		for (j = 0; j < psRow->aiBoxes.NumElements(); j++)
		{
			mpcDiagram->GetBox(psRow->aiBoxes.GetValue(j))->sPosition.y += iDistance;
		}
	}
	for (i = 0; i < mpcDiagram->NumLines(); i++)
	{
		bRouted = false;
		for (j = 0; j < pasRoutes->NumElements(); j++)
		{
			bRouted |= pasRoutes->Get(j)->uiLine == i;
		}
		psLine = mpcDiagram->GetLine(i);
		if (bRouted || (FindRow(psLine->uiFrom) < uiRow) || (FindRow(psLine->uiTo) < uiRow))
		{
			continue;
		}
		for (j = 0; j < psLine->asPoints.NumElements(); j++)
		{
			psLine->asPoints.Get(j)->y += iDistance;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A route's label beside its start, where the line leaves the box whose
// field or function it names: to the right of the line, clear of its
// arrowhead, just off the box's edge.  While it overlaps a label placed
// before it or a box, it slides along the line away from the box, as far
// as the line's first channel.
//
//////////////////////////////////////////////////////////////////////////
void CDiagramLayout::PlaceLabel(SDiagramRoute* psRoute)
{
	SDiagramLine*	psLine;
	SDiagramBox*	psFrom;
	SInt32Vec2		sSize;
	int32			iX;
	int32			iEdge;
	int32			iChannel;
	int32			iStep;
	int32			iY;
	bool			bDown;

	psLine = mpcDiagram->GetLine(psRoute->uiLine);
	if (psLine->szLabel.Empty())
	{
		return;
	}
	sSize = mpcFonts->MeasureLabel(psLine);
	psFrom = mpcDiagram->GetBox(psLine->uiFrom);
	bDown = psRoute->uiUpper == psLine->uiFrom;
	iX = bDown ? psRoute->aiXs.GetValue(0) : *psRoute->aiXs.Tail();
	iEdge = bDown ? psFrom->sPosition.y + psFrom->sSize.y : psFrom->sPosition.y;
	iChannel = bDown ? psRoute->aiYs.GetValue(0) : *psRoute->aiYs.Tail();
	iStep = bDown ? 1 : -1;
	psLine->sLabelSize = sSize;
	psLine->bLabelPlaced = true;
	for (iY = iEdge + iStep * (DIAGRAM_LINE + sSize.y / 2); ; iY += iStep * DIAGRAM_LINE)
	{
		psLine->sLabel = SInt32Vec2(iX + DIAGRAM_ARROW_HALF + DIAGRAM_LINE + sSize.x / 2, iY);
		if (!LabelOverlaps(psRoute->uiLine) || ((iStep * (iY + iStep * sSize.y / 2)) >= (iStep * iChannel)))
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a placed label overlaps a box or a label placed before it (a
// line's before it in the diagram).
//
//////////////////////////////////////////////////////////////////////////
bool CDiagramLayout::LabelOverlaps(size uiLine)
{
	SDiagramLine*	psLine;
	SDiagramLine*	psOther;
	SDiagramBox*	psBox;
	size			i;
	int32			iLeft;
	int32			iTop;
	int32			iRight;
	int32			iBottom;

	psLine = mpcDiagram->GetLine(uiLine);
	iLeft = psLine->sLabel.x - psLine->sLabelSize.x / 2;
	iTop = psLine->sLabel.y - psLine->sLabelSize.y / 2;
	iRight = iLeft + psLine->sLabelSize.x;
	iBottom = iTop + psLine->sLabelSize.y;
	for (i = 0; i < mpcDiagram->NumBoxes(); i++)
	{
		psBox = mpcDiagram->GetBox(i);
		if ((iRight > psBox->sPosition.x) && (iLeft < psBox->sPosition.x + psBox->sSize.x) && (iBottom > psBox->sPosition.y) && (iTop < psBox->sPosition.y + psBox->sSize.y))
		{
			return true;
		}
	}
	for (i = 0; i < uiLine; i++)
	{
		psOther = mpcDiagram->GetLine(i);
		if (!psOther->bLabelPlaced || psOther->szLabel.Empty())
		{
			continue;
		}
		if ((iRight > psOther->sLabel.x - psOther->sLabelSize.x / 2) && (iLeft < psOther->sLabel.x + psOther->sLabelSize.x / 2) &&
			(iBottom > psOther->sLabel.y - psOther->sLabelSize.y / 2) && (iTop < psOther->sLabel.y + psOther->sLabelSize.y / 2))
		{
			return true;
		}
	}
	return false;
}
