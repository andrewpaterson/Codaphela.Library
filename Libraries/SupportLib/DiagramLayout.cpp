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
