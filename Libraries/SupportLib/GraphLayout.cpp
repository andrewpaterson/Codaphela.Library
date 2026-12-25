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
#include "GraphLayout.h"


#define GRAPH_LAYOUT_ROUNDS		8	//Of placing each layer's nodes near what they link to.


//////////////////////////////////////////////////////////////////////////
//
// Left to right from the sources, 40 pixels between layers and 20
// between a layer's nodes, 4 sweeps to order them.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::Init(void)
{
	masNodes.Init();
	muiNodes = 0;
	masEdges.Init();
	masSegments.Init();
	maaiLayers.Init();
	meDirection = GD_LeftToRight;
	meRanking = GR_FromSources;
	miLayerGap = 40;
	miNodeGap = 20;
	muiSweeps = 4;
	msSize.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::Kill(void)
{
	size	i;

	Clear();
	maaiLayers.Kill();
	masSegments.Kill();
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		masEdges.Get(i)->asPoints.Kill();
		masEdges.Get(i)->aiChain.Kill();
	}
	masEdges.Kill();
	masNodes.Kill();
}


void CGraphLayout::SetDirection(EGraphDirection eDirection) { meDirection = eDirection; }
void CGraphLayout::SetRanking(EGraphRanking eRanking) { meRanking = eRanking; }
void CGraphLayout::SetGaps(int32 iLayerGap, int32 iNodeGap) { miLayerGap = iLayerGap; miNodeGap = iNodeGap; }
size CGraphLayout::NumNodes(void) const { return muiNodes; }
size CGraphLayout::NumEdges(void) const { return masEdges.NumElements(); }
SInt32Vec2 CGraphLayout::GetPosition(size uiNode) { return masNodes.Get(uiNode)->sPosition; }
int32 CGraphLayout::GetLayer(size uiNode) { return masNodes.Get(uiNode)->iLayer; }
int32 CGraphLayout::GetOrder(size uiNode) { return masNodes.Get(uiNode)->iOrder; }
bool CGraphLayout::IsReversed(size uiEdge) { return masEdges.Get(uiEdge)->bReversed; }
size CGraphLayout::NumEdgePoints(size uiEdge) { return masEdges.Get(uiEdge)->asPoints.NumElements(); }
SInt32Vec2 CGraphLayout::GetEdgePoint(size uiEdge, size uiPoint) { return *masEdges.Get(uiEdge)->asPoints.Get(uiPoint); }
SInt32Vec2 CGraphLayout::GetLayoutSize(void) { return msSize; }
size CGraphLayout::NumLayers(void) { return maaiLayers.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CGraphLayout::GetSize(size uiNode)
{
	SGraphLayoutNode*	psNode;
	SInt32Vec2			sSize;

	psNode = masNodes.Get(uiNode);
	sSize.Init(psNode->iWidth, psNode->iHeight);
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
// A node iWidth by iHeight; its index.  Nodes are added before the
// dummies a layout makes.
//
//////////////////////////////////////////////////////////////////////////
size CGraphLayout::AddNode(int32 iWidth, int32 iHeight)
{
	SGraphLayoutNode*	psNode;

	Clear();
	psNode = masNodes.Add();
	psNode->iWidth = iWidth;
	psNode->iHeight = iHeight;
	psNode->bDummy = false;
	psNode->iLayer = 0;
	psNode->iOrder = 0;
	psNode->fKey = 0.0f;
	psNode->iMain = 0;
	psNode->iCross = 0;
	psNode->sPosition.Init(0, 0);
	muiNodes++;
	return muiNodes - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// An edge from uiFrom to uiTo; its index.  An edge from a node to itself
// is kept but laid out as nothing: it has no points.
//
//////////////////////////////////////////////////////////////////////////
size CGraphLayout::AddEdge(size uiFrom, size uiTo)
{
	SGraphLayoutEdge*	psEdge;

	Clear();
	psEdge = masEdges.Add();
	psEdge->uiFrom = uiFrom;
	psEdge->uiTo = uiTo;
	psEdge->bReversed = false;
	psEdge->aiChain.Init();
	psEdge->asPoints.Init();
	return masEdges.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// What the last layout made is taken away: the dummies, the chains, the
// segments and the layers.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::Clear(void)
{
	size	i;

	masNodes.SetUsedElements(muiNodes);
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		masEdges.Get(i)->aiChain.ReInit();
		masEdges.Get(i)->asPoints.ReInit();
	}
	masSegments.ReInit();
	for (i = 0; i < maaiLayers.NumElements(); i++)
	{
		maaiLayers.Get(i)->Kill();
	}
	maaiLayers.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Each node's position and each edge's points are worked out.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::Layout(void)
{
	Clear();
	msSize.Init(0, 0);
	if (muiNodes == 0)
	{
		return;
	}
	BreakCycles();
	RankLayers();
	MakeChains();
	OrderLayers();
	PlaceMain();
	PlaceCross();
	Turn();
	MakePoints();
}


//////////////////////////////////////////////////////////////////////////
//
// A depth first search from each node in turn, in the order they were
// added: an edge to a node still being searched from goes back along a
// cycle, and is laid out the other way.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::BreakCycles(void)
{
	CArrayInt			aiState;  //0 not reached, 1 being searched from, 2 done.
	CArrayInt			aiStack;  //Pairs: a node and the next edge to look at from it.
	SGraphLayoutEdge*	psEdge;
	size				uiStart;
	size				uiNode;
	size				uiEdge;
	size				i;

	aiState.Init();
	for (i = 0; i < muiNodes; i++)
	{
		aiState.Add(0);
	}
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		masEdges.Get(i)->bReversed = false;
	}

	aiStack.Init();
	for (uiStart = 0; uiStart < muiNodes; uiStart++)
	{
		if (aiState.GetValue(uiStart) != 0)
		{
			continue;
		}
		aiState.SetValue(uiStart, 1);
		aiStack.Add((int)uiStart);
		aiStack.Add(0);
		while (aiStack.NumElements() > 0)
		{
			uiNode = (size)aiStack.GetValue(aiStack.NumElements() - 2);
			uiEdge = (size)aiStack.GetValue(aiStack.NumElements() - 1);
			while ((uiEdge < masEdges.NumElements()) && (masEdges.Get(uiEdge)->uiFrom != uiNode))
			{
				uiEdge++;
			}
			if (uiEdge == masEdges.NumElements())
			{
				aiState.SetValue(uiNode, 2);
				aiStack.Pop();
				aiStack.Pop();
				continue;
			}
			aiStack.SetValue(aiStack.NumElements() - 1, (int)(uiEdge + 1));
			psEdge = masEdges.Get(uiEdge);
			if (psEdge->uiTo == uiNode)
			{
				continue;
			}
			if (aiState.GetValue(psEdge->uiTo) == 1)
			{
				psEdge->bReversed = true;
			}
			else if (aiState.GetValue(psEdge->uiTo) == 0)
			{
				aiState.SetValue(psEdge->uiTo, 1);
				aiStack.Add((int)psEdge->uiTo);
				aiStack.Add(0);
			}
		}
	}
	aiStack.Kill();
	aiState.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The layers by longest path, over the edges as they are laid out (a
// reversed edge the other way), in topological order.  From the sources,
// a source is then pulled on to just before the nearest node it feeds.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::RankLayers(void)
{
	CArrayInt			aiIn;
	CArrayInt			aiOrder;
	CArrayInt			aiHeight;
	SGraphLayoutEdge*	psEdge;
	size				uiHead;
	size				uiFrom;
	size				uiTo;
	size				i;
	size				j;
	int32				iLayers;
	int32				iMost;

	aiIn.Init();
	for (i = 0; i < muiNodes; i++)
	{
		aiIn.Add(0);
		masNodes.Get(i)->iLayer = 0;
	}
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		psEdge = masEdges.Get(i);
		if (psEdge->uiFrom != psEdge->uiTo)
		{
			uiTo = psEdge->bReversed ? psEdge->uiFrom : psEdge->uiTo;
			aiIn.SetValue(uiTo, aiIn.GetValue(uiTo) + 1);
		}
	}

	//Kahn's order: each node after every node with an edge to it.
	aiOrder.Init();
	for (i = 0; i < muiNodes; i++)
	{
		if (aiIn.GetValue(i) == 0)
		{
			aiOrder.Add((int)i);
		}
	}
	for (uiHead = 0; uiHead < aiOrder.NumElements(); uiHead++)
	{
		uiFrom = (size)aiOrder.GetValue(uiHead);
		for (j = 0; j < masEdges.NumElements(); j++)
		{
			psEdge = masEdges.Get(j);
			if ((psEdge->uiFrom == psEdge->uiTo) || ((psEdge->bReversed ? psEdge->uiTo : psEdge->uiFrom) != uiFrom))
			{
				continue;
			}
			uiTo = psEdge->bReversed ? psEdge->uiFrom : psEdge->uiTo;
			if (masNodes.Get(uiFrom)->iLayer + 1 > masNodes.Get(uiTo)->iLayer)
			{
				masNodes.Get(uiTo)->iLayer = masNodes.Get(uiFrom)->iLayer + 1;
			}
			aiIn.SetValue(uiTo, aiIn.GetValue(uiTo) - 1);
			if (aiIn.GetValue(uiTo) == 0)
			{
				aiOrder.Add((int)uiTo);
			}
		}
	}

	//From the sources, a source is pulled on to the layer before the first of the nodes it links to, so it sits beside
	//what it feeds rather than in the first layer with long edges from it.
	if (meRanking == GR_FromSources)
	{
		for (i = aiOrder.NumElements(); i > 0; i--)
		{
			uiFrom = (size)aiOrder.GetValue(i - 1);
			if (HasEdgeTo(uiFrom))
			{
				continue;
			}
			iMost = -1;
			for (j = 0; j < masEdges.NumElements(); j++)
			{
				psEdge = masEdges.Get(j);
				if ((psEdge->uiFrom == psEdge->uiTo) || ((psEdge->bReversed ? psEdge->uiTo : psEdge->uiFrom) != uiFrom))
				{
					continue;
				}
				uiTo = psEdge->bReversed ? psEdge->uiFrom : psEdge->uiTo;
				if ((iMost < 0) || (masNodes.Get(uiTo)->iLayer - 1 < iMost))
				{
					iMost = masNodes.Get(uiTo)->iLayer - 1;
				}
			}
			if (iMost > masNodes.Get(uiFrom)->iLayer)
			{
				masNodes.Get(uiFrom)->iLayer = iMost;
			}
		}
	}

	//From the sinks: a node's height is its longest path to a sink, its layer the most height less its own.
	if (meRanking == GR_FromSinks)
	{
		aiHeight.Init();
		for (i = 0; i < muiNodes; i++)
		{
			aiHeight.Add(0);
		}
		iMost = 0;
		for (i = aiOrder.NumElements(); i > 0; i--)
		{
			uiFrom = (size)aiOrder.GetValue(i - 1);
			for (j = 0; j < masEdges.NumElements(); j++)
			{
				psEdge = masEdges.Get(j);
				if ((psEdge->uiFrom == psEdge->uiTo) || ((psEdge->bReversed ? psEdge->uiTo : psEdge->uiFrom) != uiFrom))
				{
					continue;
				}
				uiTo = psEdge->bReversed ? psEdge->uiFrom : psEdge->uiTo;
				if (aiHeight.GetValue(uiTo) + 1 > aiHeight.GetValue(uiFrom))
				{
					aiHeight.SetValue(uiFrom, aiHeight.GetValue(uiTo) + 1);
				}
			}
			if (aiHeight.GetValue(uiFrom) > iMost)
			{
				iMost = aiHeight.GetValue(uiFrom);
			}
		}
		for (i = 0; i < muiNodes; i++)
		{
			masNodes.Get(i)->iLayer = iMost - aiHeight.GetValue(i);
		}
		aiHeight.Kill();
	}
	aiOrder.Kill();
	aiIn.Kill();

	iLayers = 0;
	for (i = 0; i < muiNodes; i++)
	{
		if (masNodes.Get(i)->iLayer + 1 > iLayers)
		{
			iLayers = masNodes.Get(i)->iLayer + 1;
		}
	}
	for (i = 0; i < (size)iLayers; i++)
	{
		maaiLayers.Add()->Init();
	}
	for (i = 0; i < muiNodes; i++)
	{
		maaiLayers.Get(masNodes.Get(i)->iLayer)->Add((int)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an edge goes to uiNode, as the edges are laid out.
//
//////////////////////////////////////////////////////////////////////////
bool CGraphLayout::HasEdgeTo(size uiNode)
{
	size				i;
	SGraphLayoutEdge*	psEdge;

	for (i = 0; i < masEdges.NumElements(); i++)
	{
		psEdge = masEdges.Get(i);
		if ((psEdge->uiFrom != psEdge->uiTo) && ((psEdge->bReversed ? psEdge->uiFrom : psEdge->uiTo) == uiNode))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each edge's chain, from the node it is laid out from to the node it is
// laid out to, with a dummy in each layer it crosses; a segment between
// each two of the chain's nodes.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::MakeChains(void)
{
	SGraphLayoutEdge*		psEdge;
	SGraphLayoutNode*		psDummy;
	SGraphLayoutSegment*	psSegment;
	size					uiFrom;
	size					uiTo;
	size					i;
	size					j;
	int32					iLayer;

	for (i = 0; i < masEdges.NumElements(); i++)
	{
		psEdge = masEdges.Get(i);
		if (psEdge->uiFrom == psEdge->uiTo)
		{
			continue;
		}
		uiFrom = psEdge->bReversed ? psEdge->uiTo : psEdge->uiFrom;
		uiTo = psEdge->bReversed ? psEdge->uiFrom : psEdge->uiTo;
		psEdge->aiChain.Add((int)uiFrom);
		for (iLayer = masNodes.Get(uiFrom)->iLayer + 1; iLayer < masNodes.Get(uiTo)->iLayer; iLayer++)
		{
			psDummy = masNodes.Add();
			psDummy->iWidth = 0;
			psDummy->iHeight = 0;
			psDummy->bDummy = true;
			psDummy->iLayer = iLayer;
			psDummy->iOrder = 0;
			psDummy->fKey = 0.0f;
			psDummy->iMain = 0;
			psDummy->iCross = 0;
			psDummy->sPosition.Init(0, 0);
			psEdge = masEdges.Get(i);
			psEdge->aiChain.Add((int)(masNodes.NumElements() - 1));
			maaiLayers.Get(iLayer)->Add((int)(masNodes.NumElements() - 1));
		}
		psEdge->aiChain.Add((int)uiTo);
		for (j = 0; j + 1 < psEdge->aiChain.NumElements(); j++)
		{
			psSegment = masSegments.Add();
			psSegment->iUpper = psEdge->aiChain.GetValue(j);
			psSegment->iLower = psEdge->aiChain.GetValue(j + 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::GetOrders(CArrayInt* paiOrders)
{
	size	i;

	paiOrders->ReInit();
	for (i = 0; i < masNodes.NumElements(); i++)
	{
		paiOrders->Add(masNodes.Get(i)->iOrder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nodes take the orders, and each layer is in their order.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::SetOrders(CArrayInt* paiOrders)
{
	size		i;
	CArrayInt*	paiLayer;

	for (i = 0; i < masNodes.NumElements(); i++)
	{
		masNodes.Get(i)->iOrder = paiOrders->GetValue(i);
	}
	for (i = 0; i < maaiLayers.NumElements(); i++)
	{
		paiLayer = maaiLayers.Get(i);
		paiLayer->ReInit();
	}
	for (i = 0; i < masNodes.NumElements(); i++)
	{
		paiLayer = maaiLayers.Get(masNodes.Get(i)->iLayer);
		while (paiLayer->NumElements() <= (size)masNodes.Get(i)->iOrder)
		{
			paiLayer->Add(-1);
		}
		paiLayer->SetValue(masNodes.Get(i)->iOrder, (int)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Sweeps down and up the layers, each layer's nodes sorted by the mean
// order of what they link to in the layer before; the order that crossed
// fewest edges is kept.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::OrderLayers(void)
{
	CArrayInt	aiBest;
	CArrayInt	aiNow;
	size		uiBest;
	size		uiCrossings;
	size		uiSweep;
	size		i;
	int32		iLayer;

	for (iLayer = 0; iLayer < (int32)maaiLayers.NumElements(); iLayer++)
	{
		for (i = 0; i < maaiLayers.Get(iLayer)->NumElements(); i++)
		{
			masNodes.Get(maaiLayers.Get(iLayer)->GetValue(i))->iOrder = (int32)i;
		}
	}

	aiBest.Init();
	aiNow.Init();
	GetOrders(&aiBest);
	uiBest = CountCrossings();
	for (uiSweep = 0; (uiSweep < muiSweeps) && (uiBest > 0); uiSweep++)
	{
		for (iLayer = 1; iLayer < (int32)maaiLayers.NumElements(); iLayer++)
		{
			SortLayer(iLayer, true);
		}
		for (iLayer = (int32)maaiLayers.NumElements() - 2; iLayer >= 0; iLayer--)
		{
			SortLayer(iLayer, false);
		}
		uiCrossings = CountCrossings();
		if (uiCrossings < uiBest)
		{
			uiBest = uiCrossings;
			GetOrders(&aiBest);
		}
	}
	SetOrders(&aiBest);
	aiNow.Kill();
	aiBest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The node a segment joins iNode to in the layer above it (bByUpper) or below;
// -1 if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
static int32 SegmentNeighbour(SGraphLayoutSegment* psSegment, int32 iNode, bool bByUpper)
{
	if (bByUpper)
	{
		return (psSegment->iLower == iNode) ? psSegment->iUpper : -1;
	}
	else
	{
		return (psSegment->iUpper == iNode) ? psSegment->iLower : -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The layer's nodes sorted by the mean order of the nodes they link to in
// the layer above (bByUpper) or below; one linked to none keeps its
// place.  The sort is stable.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::SortLayer(int32 iLayer, bool bByUpper)
{
	CArrayInt*				paiLayer;
	SGraphLayoutNode*		psNode;
	size					i;
	size					j;
	int32					iNode;
	int32					iOther;
	int32					iCount;
	int32					iSum;

	paiLayer = maaiLayers.Get(iLayer);
	for (i = 0; i < paiLayer->NumElements(); i++)
	{
		iNode = paiLayer->GetValue(i);
		iCount = 0;
		iSum = 0;
		for (j = 0; j < masSegments.NumElements(); j++)
		{
			iOther = SegmentNeighbour(masSegments.Get(j), iNode, bByUpper);
			if (iOther >= 0)
			{
				iSum += masNodes.Get(iOther)->iOrder;
				iCount++;
			}
		}
		psNode = masNodes.Get(iNode);
		psNode->fKey = (iCount > 0) ? (float32)iSum / (float32)iCount : (float32)psNode->iOrder;
	}

	//An insertion sort: stable, and the layers are short.
	for (i = 1; i < paiLayer->NumElements(); i++)
	{
		iNode = paiLayer->GetValue(i);
		j = i;
		while ((j > 0) && (masNodes.Get(paiLayer->GetValue(j - 1))->fKey > masNodes.Get(iNode)->fKey))
		{
			paiLayer->SetValue(j, paiLayer->GetValue(j - 1));
			j--;
		}
		paiLayer->SetValue(j, iNode);
	}
	for (i = 0; i < paiLayer->NumElements(); i++)
	{
		masNodes.Get(paiLayer->GetValue(i))->iOrder = (int32)i;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pairs of segments cross, over every two adjacent layers.
//
//////////////////////////////////////////////////////////////////////////
size CGraphLayout::CountCrossings(void)
{
	size	uiCrossings;
	int32	iLayer;

	uiCrossings = 0;
	for (iLayer = 0; iLayer + 1 < (int32)maaiLayers.NumElements(); iLayer++)
	{
		uiCrossings += CountCrossings(iLayer);
	}
	return uiCrossings;
}


//////////////////////////////////////////////////////////////////////////
//
// How many pairs of the segments from iLayer to the next cross.
//
//////////////////////////////////////////////////////////////////////////
size CGraphLayout::CountCrossings(int32 iLayer)
{
	size					i;
	size					j;
	size					uiCrossings;
	SGraphLayoutSegment*	psFirst;
	SGraphLayoutSegment*	psSecond;
	int32					iUpper;
	int32					iLower;

	uiCrossings = 0;
	for (i = 0; i < masSegments.NumElements(); i++)
	{
		psFirst = masSegments.Get(i);
		if (masNodes.Get(psFirst->iUpper)->iLayer != iLayer)
		{
			continue;
		}
		for (j = i + 1; j < masSegments.NumElements(); j++)
		{
			psSecond = masSegments.Get(j);
			if (masNodes.Get(psSecond->iUpper)->iLayer != iLayer)
			{
				continue;
			}
			iUpper = masNodes.Get(psFirst->iUpper)->iOrder - masNodes.Get(psSecond->iUpper)->iOrder;
			iLower = masNodes.Get(psFirst->iLower)->iOrder - masNodes.Get(psSecond->iLower)->iOrder;
			if (((iUpper < 0) && (iLower > 0)) || ((iUpper > 0) && (iLower < 0)))
			{
				uiCrossings++;
			}
		}
	}
	return uiCrossings;
}


//////////////////////////////////////////////////////////////////////////
//
// A node's size along the layers' axis and across it.
//
//////////////////////////////////////////////////////////////////////////
int32 CGraphLayout::MainSize(SGraphLayoutNode* psNode)
{
	return ((meDirection == GD_LeftToRight) || (meDirection == GD_RightToLeft)) ? psNode->iWidth : psNode->iHeight;
}


void CGraphLayout::SetMainSize(SGraphLayoutNode* psNode, int32 iSize)
{
	if ((meDirection == GD_LeftToRight) || (meDirection == GD_RightToLeft))
	{
		psNode->iWidth = iSize;
	}
	else
	{
		psNode->iHeight = iSize;
	}
}


int32 CGraphLayout::CrossSize(SGraphLayoutNode* psNode)
{
	return ((meDirection == GD_LeftToRight) || (meDirection == GD_RightToLeft)) ? psNode->iHeight : psNode->iWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// Each layer is as thick as its thickest node, the layer gap after it;
// each node centred in its layer, and a dummy as thick as its layer, so
// that an edge crosses a layer straight and bends only between layers.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::PlaceMain(void)
{
	size				i;
	size				j;
	int32				iStart;
	int32				iThickness;
	SGraphLayoutNode*	psNode;
	CArrayInt*			paiLayer;

	iStart = 0;
	for (i = 0; i < maaiLayers.NumElements(); i++)
	{
		paiLayer = maaiLayers.Get(i);
		iThickness = 0;
		for (j = 0; j < paiLayer->NumElements(); j++)
		{
			psNode = masNodes.Get(paiLayer->GetValue(j));
			if (MainSize(psNode) > iThickness)
			{
				iThickness = MainSize(psNode);
			}
		}
		for (j = 0; j < paiLayer->NumElements(); j++)
		{
			psNode = masNodes.Get(paiLayer->GetValue(j));
			if (psNode->bDummy)
			{
				SetMainSize(psNode, iThickness);
			}
			psNode->iMain = iStart + (iThickness - MainSize(psNode)) / 2;
		}
		iStart += iThickness + miLayerGap;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each layer's nodes are stacked across it in order, then moved, a few
// rounds down and up, towards the middle of what they link to without
// overlapping.  The nearest is at 0.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::PlaceCross(void)
{
	size				i;
	size				j;
	size				uiRound;
	int32				iCross;
	int32				iLeast;
	int32				iLayer;
	SGraphLayoutNode*	psNode;
	CArrayInt*			paiLayer;

	for (i = 0; i < maaiLayers.NumElements(); i++)
	{
		paiLayer = maaiLayers.Get(i);
		iCross = 0;
		for (j = 0; j < paiLayer->NumElements(); j++)
		{
			psNode = masNodes.Get(paiLayer->GetValue(j));
			psNode->iCross = iCross;
			iCross += CrossSize(psNode) + miNodeGap;
		}
		for (j = 0; j < paiLayer->NumElements(); j++)
		{
			masNodes.Get(paiLayer->GetValue(j))->iCross -= (iCross - miNodeGap) / 2;
		}
	}

	for (uiRound = 0; uiRound < GRAPH_LAYOUT_ROUNDS; uiRound++)
	{
		for (iLayer = 1; iLayer < (int32)maaiLayers.NumElements(); iLayer++)
		{
			AlignLayer(iLayer, true);
		}
		for (iLayer = (int32)maaiLayers.NumElements() - 2; iLayer >= 0; iLayer--)
		{
			AlignLayer(iLayer, false);
		}
	}

	iLeast = 0;
	for (i = 0; i < masNodes.NumElements(); i++)
	{
		if ((i == 0) || (masNodes.Get(i)->iCross < iLeast))
		{
			iLeast = masNodes.Get(i)->iCross;
		}
	}
	for (i = 0; i < masNodes.NumElements(); i++)
	{
		masNodes.Get(i)->iCross -= iLeast;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The layer's nodes are each put where its middle is the mean of the
// middles of what it links to in the layer above (bByUpper) or below,
// pushed on past the node before it if they would overlap; then the
// layer is moved as a whole so it is, on average, where they wanted.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::AlignLayer(int32 iLayer, bool bByUpper)
{
	CArrayInt*				paiLayer;
	CArrayInt				aiWanted;
	SGraphLayoutNode*		psNode;
	SGraphLayoutNode*		psOther;
	SGraphLayoutNode*		psBefore;
	size					i;
	size					j;
	int32					iNode;
	int32					iOther;
	int32					iCount;
	int32					iSum;
	int32					iWanted;
	int32					iGap;
	int64					iMiss;

	paiLayer = maaiLayers.Get(iLayer);
	aiWanted.Init();
	psBefore = NULL;
	iMiss = 0;
	for (i = 0; i < paiLayer->NumElements(); i++)
	{
		iNode = paiLayer->GetValue(i);
		psNode = masNodes.Get(iNode);
		iCount = 0;
		iSum = 0;
		for (j = 0; j < masSegments.NumElements(); j++)
		{
			iOther = SegmentNeighbour(masSegments.Get(j), iNode, bByUpper);
			if (iOther >= 0)
			{
				psOther = masNodes.Get(iOther);
				iSum += psOther->iCross + CrossSize(psOther) / 2;
				iCount++;
			}
		}
		iWanted = (iCount > 0) ? (iSum / iCount) - CrossSize(psNode) / 2 : psNode->iCross;
		aiWanted.Add(iWanted);

		if (psBefore != NULL)
		{
			iGap = (psBefore->bDummy || psNode->bDummy) ? miNodeGap / 2 : miNodeGap;
			if (iWanted < psBefore->iCross + CrossSize(psBefore) + iGap)
			{
				iWanted = psBefore->iCross + CrossSize(psBefore) + iGap;
			}
		}
		psNode->iCross = iWanted;
		iMiss += psNode->iCross - aiWanted.GetValue(i);
		psBefore = psNode;
	}

	if (paiLayer->NumElements() > 0)
	{
		iMiss /= (int64)paiLayer->NumElements();
		for (i = 0; i < paiLayer->NumElements(); i++)
		{
			masNodes.Get(paiLayer->GetValue(i))->iCross -= (int32)iMiss;
		}
	}
	aiWanted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each node's top left from where it is along and across the layers, in
// the layout's direction; the layout's size.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::Turn(void)
{
	size				i;
	int32				iMain;
	int32				iCross;
	SGraphLayoutNode*	psNode;

	iMain = 0;
	iCross = 0;
	for (i = 0; i < masNodes.NumElements(); i++)
	{
		psNode = masNodes.Get(i);
		if (psNode->iMain + MainSize(psNode) > iMain)
		{
			iMain = psNode->iMain + MainSize(psNode);
		}
		if (psNode->iCross + CrossSize(psNode) > iCross)
		{
			iCross = psNode->iCross + CrossSize(psNode);
		}
	}

	for (i = 0; i < masNodes.NumElements(); i++)
	{
		psNode = masNodes.Get(i);
		switch (meDirection)
		{
		case GD_LeftToRight:
			psNode->sPosition.Init(psNode->iMain, psNode->iCross);
			break;
		case GD_RightToLeft:
			psNode->sPosition.Init(iMain - psNode->iMain - MainSize(psNode), psNode->iCross);
			break;
		case GD_TopToBottom:
			psNode->sPosition.Init(psNode->iCross, psNode->iMain);
			break;
		case GD_BottomToTop:
			psNode->sPosition.Init(psNode->iCross, iMain - psNode->iMain - MainSize(psNode));
			break;
		}
	}

	if ((meDirection == GD_LeftToRight) || (meDirection == GD_RightToLeft))
	{
		msSize.Init(iMain, iCross);
	}
	else
	{
		msSize.Init(iCross, iMain);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each edge's line: from the middle of its first node's side facing the
// next layer, through its dummies (across each one's layer, a point on
// either side of it), to the middle of its last node's side facing the
// layer before; a reversed edge's points the other way round, so every
// line goes from the edge's from node to its to node.
//
//////////////////////////////////////////////////////////////////////////
void CGraphLayout::MakePoints(void)
{
	size				i;
	size				j;
	size				k;
	int32				iMain;
	int32				iCross;
	int32				iTotal;
	SGraphLayoutEdge*	psEdge;
	SGraphLayoutNode*	psNode;
	SInt32Vec2			sPoint;
	SInt32Vec2			sSwap;
	size				uiPoints;
	size				uiSides;

	iTotal = ((meDirection == GD_LeftToRight) || (meDirection == GD_RightToLeft)) ? msSize.x : msSize.y;
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		psEdge = masEdges.Get(i);
		for (j = 0; j < psEdge->aiChain.NumElements(); j++)
		{
			psNode = masNodes.Get(psEdge->aiChain.GetValue(j));
			uiSides = psNode->bDummy ? 2 : 1;
			for (k = 0; k < uiSides; k++)
			{
				iMain = psNode->iMain;
				if ((j == 0) || (k == 1))
				{
					iMain += MainSize(psNode);
				}
				iCross = psNode->iCross + CrossSize(psNode) / 2;
				switch (meDirection)
				{
				case GD_LeftToRight:
					sPoint.Init(iMain, iCross);
					break;
				case GD_RightToLeft:
					sPoint.Init(iTotal - iMain, iCross);
					break;
				case GD_TopToBottom:
					sPoint.Init(iCross, iMain);
					break;
				case GD_BottomToTop:
					sPoint.Init(iCross, iTotal - iMain);
					break;
				}
				psEdge->asPoints.Add(&sPoint);
			}
		}
		uiPoints = psEdge->asPoints.NumElements();
		if (psEdge->bReversed)
		{
			for (j = 0; j < uiPoints / 2; j++)
			{
				sSwap = *psEdge->asPoints.Get(j);
				*psEdge->asPoints.Get(j) = *psEdge->asPoints.Get(uiPoints - 1 - j);
				*psEdge->asPoints.Get(uiPoints - 1 - j) = sSwap;
			}
		}
	}
}

