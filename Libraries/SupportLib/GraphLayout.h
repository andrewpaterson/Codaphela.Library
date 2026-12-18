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
#ifndef __GRAPH_LAYOUT_H__
#define __GRAPH_LAYOUT_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"


//Which way the layers go: the first layer's nodes are at the left, right, top or bottom.
enum EGraphDirection
{
	GD_LeftToRight,
	GD_RightToLeft,
	GD_TopToBottom,
	GD_BottomToTop,
};


//How the layers are counted: a node's layer is its longest path from a source, a source then put just before the
//nearest node it feeds; or the last layer has the sinks and a node's is its longest path to one, counted back.
enum EGraphRanking
{
	GR_FromSources,
	GR_FromSinks,
};


struct SGraphLayoutNode
{
	int32		iWidth;
	int32		iHeight;
	bool		bDummy;  //A point of an edge that crosses a layer, made by the layout.
	int32		iLayer;
	int32		iOrder;  //Where it is in its layer.
	float32		fKey;  //What it is ordered by in a sweep.
	int32		iMain;  //Its start along the layers' axis, before the direction turns it.
	int32		iCross;  //Its start across the layers.
	SInt32Vec2	sPosition;  //Its top left.
};


struct SGraphLayoutEdge
{
	size			uiFrom;
	size			uiTo;
	bool			bReversed;  //It went back along a cycle and was laid out the other way.
	CArrayInt		aiChain;  //The nodes it goes through, from uiFrom to uiTo: its ends and the dummies between them.
	CArrayInt32Vec2	asPoints;  //Its line from uiFrom's side to uiTo's, through the dummies.
};


struct SGraphLayoutSegment
{
	int32	iUpper;  //In the earlier layer.
	int32	iLower;  //In the next.
};


typedef CArrayTemplate<SGraphLayoutNode>	CArrayGraphLayoutNodes;
typedef CArrayTemplate<SGraphLayoutEdge>	CArrayGraphLayoutEdges;
typedef CArrayTemplate<SGraphLayoutSegment>	CArrayGraphLayoutSegments;
typedef CArrayTemplate<CArrayInt>			CArrayGraphLayoutLayers;


//Design page: Docs/libraries/supportlib/graph-layout.md
//A layered layout of a directed graph, as a flowchart or a node graph is drawn: nodes with their sizes and edges in,
//each node's position and each edge's line out.  Cycles are broken, the layers counted by longest path, each layer's
//nodes ordered to cross fewer edges (barycentre sweeps) and placed near what they link to.
class CGraphLayout
{
protected:
	CArrayGraphLayoutNodes		masNodes;  //The graph's nodes, then the dummies.
	size						muiNodes;  //The graph's.
	CArrayGraphLayoutEdges		masEdges;
	CArrayGraphLayoutSegments	masSegments;  //Each edge's pieces between adjacent layers.
	CArrayGraphLayoutLayers		maaiLayers;  //Each layer's nodes, in order.
	EGraphDirection				meDirection;
	EGraphRanking				meRanking;
	int32						miLayerGap;
	int32						miNodeGap;
	size						muiSweeps;
	SInt32Vec2					msSize;

public:
	void				Init(void);
	void				Kill(void);

	void				SetDirection(EGraphDirection eDirection);
	void				SetRanking(EGraphRanking eRanking);
	void				SetGaps(int32 iLayerGap, int32 iNodeGap);
	void				SetSweeps(size uiSweeps);

	size				AddNode(int32 iWidth, int32 iHeight);
	size				AddEdge(size uiFrom, size uiTo);
	size				NumNodes(void) const;
	size				NumEdges(void) const;

	void				Layout(void);

	SInt32Vec2			GetPosition(size uiNode);
	SInt32Vec2			GetSize(size uiNode);
	int32				GetLayer(size uiNode);
	int32				GetOrder(size uiNode);
	bool				IsReversed(size uiEdge);
	size				NumEdgePoints(size uiEdge);
	SInt32Vec2			GetEdgePoint(size uiEdge, size uiPoint);
	SInt32Vec2			GetLayoutSize(void);
	size				NumLayers(void);
	size				CountCrossings(void);

protected:
	void				Clear(void);
	void				BreakCycles(void);
	void				RankLayers(void);
	bool				HasEdgeTo(size uiNode);
	void				MakeChains(void);
	void				OrderLayers(void);
	void				SortLayer(int32 iLayer, bool bByUpper);
	size				CountCrossings(int32 iLayer);
	void				PlaceMain(void);
	void				PlaceCross(void);
	void				AlignLayer(int32 iLayer, bool bByUpper);
	void				Turn(void);
	void				MakePoints(void);
	int32				MainSize(SGraphLayoutNode* psNode);
	void				SetMainSize(SGraphLayoutNode* psNode, int32 iSize);
	int32				CrossSize(SGraphLayoutNode* psNode);
	void				GetOrders(CArrayInt* paiOrders);
	void				SetOrders(CArrayInt* paiOrders);
};


#endif // __GRAPH_LAYOUT_H__

