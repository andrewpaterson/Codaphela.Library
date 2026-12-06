/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RICH_FLOWCHART_H__
#define __RICH_FLOWCHART_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Float64Vec2.h"
#include "SupportLib/GraphLayout.h"
#include "SupportLib/FontFamily.h"
#include "CelCanvasDraw.h"
#include "Canvas.h"
#include "Container.h"
#include "GridContainer.h"
#include "WindowTheme.h"


struct SRichFlowchartBox
{
	int32	iLeft;
	int32	iTop;
	int32	iRight;
	int32	iBottom;
};


typedef CArrayTemplate<SRichFlowchartBox>	CArrayRichFlowchartBoxes;


//Draws a flowchart's boxes and its lines with arrowheads, as CRichFlowchart lays them out.
class CRichFlowchartDraw : public CCelCanvasDraw
{
CONSTRUCTABLE(CRichFlowchartDraw);
DESTRUCTABLE(CRichFlowchartDraw);
protected:
	ARGB32						msBackground;
	ARGB32						msBox;
	ARGB32						msBorder;
	ARGB32						msLine;
	CArrayRichFlowchartBoxes	masBoxes;
	CArrayInt32Vec2				masPoints;  //Every line's points, one line after another.
	CArrayInt					maiLines;  //How many points each line has.

public:
	void				Init(ARGB32 sBackground, ARGB32 sBox, ARGB32 sBorder, ARGB32 sLine);
	void				Class(void) override;
	void				Free(void) override;

	bool				SetShapes(CArrayRichFlowchartBoxes* pasBoxes, CArrayInt32Vec2* pasPoints, CArrayInt* paiLines);
	size				NumBoxes(void) const;
	size				NumLines(void) const;

protected:
	void				Paint(CImageDraw* pcDraw, SInt32Vec2 sSize) override;
	void				DrawSegment(CImageDraw* pcDraw, SFloat64Vec2 sFrom, SFloat64Vec2 sTo);
};


//Design page: Docs/libraries/windowlib/rich-view.md
//A flowchart, read only: each node's label (lines centred in a box) placed by SupportLib's CGraphLayout, its edges
//drawn as lines with arrowheads under them.  As wide and high as the layout: it is sized by its content.
class CRichFlowchart : public CContainer
{
CONSTRUCTABLE(CRichFlowchart);
DESTRUCTABLE(CRichFlowchart);
protected:
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CFontFamily>			mpFamily;
	Ptr<CCanvas>				mpCanvas;  //The first child, under the labels.
	Ptr<CRichFlowchartDraw>		mpDraw;
	ARGB32						msText;
	EGraphDirection				meDirection;
	size						muiNodes;  //The labels are the children after the canvas.
	CArrayInt					maiEdges;  //Pairs: from and to.
	CGraphLayout				mcLayout;

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, EGraphDirection eDirection, ARGB32 sBackground, ARGB32 sText, ARGB32 sBox, ARGB32 sBorder, ARGB32 sLine);
	void					Class(void) override;
	void					Free(void) override;
	bool					Save(CObjectWriter* pcFile) override;
	bool					Load(CObjectReader* pcFile) override;

	size					AddNode(const char* szLabel);
	void					AddEdge(size uiFrom, size uiTo);
	size					NumNodes(void) const;
	Ptr<CGridContainer>		GetLabel(size uiNode);
	CGraphLayout*			GetGraphLayout(void);
	Ptr<CRichFlowchartDraw>	GetDraw(void);

	void					SetRequiredSize(void) override;
	void					Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize) override;

protected:
	void					LayoutGraph(void);
};


#endif // __RICH_FLOWCHART_H__

