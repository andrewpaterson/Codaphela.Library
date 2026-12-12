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
#include <math.h>
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageDraw.h"
#include "SupportLib/VectorPath.h"
#include "TextArea.h"
#include "RichFlowchart.h"


#define RICH_FLOWCHART_PADDING_X	10		//Between a box's side and its label.
#define RICH_FLOWCHART_PADDING_Y	6		//Between a box's top or bottom and its label.
#define RICH_FLOWCHART_LAYER_GAP	36		//Between layers, where the lines run.
#define RICH_FLOWCHART_NODE_GAP		18		//Between a layer's boxes.
#define RICH_FLOWCHART_RADIUS		4.0		//A box's corners.
#define RICH_FLOWCHART_LINE			1.5		//A line's width.
#define RICH_FLOWCHART_ARROW_LENGTH	8.0
#define RICH_FLOWCHART_ARROW_HALF	4.0		//Half the arrowhead's width.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Init(ARGB32 sBackground, ARGB32 sBox, ARGB32 sBorder, ARGB32 sLine)
{
	PreInit();

	CCelCanvasDraw::Init();
	msBackground = sBackground;
	msBox = sBox;
	msBorder = sBorder;
	msLine = sLine;
	masBoxes.Init();
	masPoints.Init();
	maiLines.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Class(void)
{
	CCelCanvasDraw::Class();
	U_UInt32(msBackground);
	U_UInt32(msBox);
	U_UInt32(msBorder);
	U_UInt32(msLine);
	U_Unknown(CArrayRichFlowchartBoxes, masBoxes);
	U_Unknown(CArrayInt32Vec2, masPoints);
	U_Unknown(CArrayInt, maiLines);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Free(void)
{
	maiLines.Kill();
	masPoints.Kill();
	masBoxes.Kill();
	CCelCanvasDraw::Free();
}


size CRichFlowchartDraw::NumBoxes(void) const { return masBoxes.NumElements(); }
size CRichFlowchartDraw::NumLines(void) const { return maiLines.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The boxes and lines to draw, from the canvas's top left: painted again
// only if they changed.
//
//////////////////////////////////////////////////////////////////////////
bool CRichFlowchartDraw::SetShapes(CArrayRichFlowchartBoxes* pasBoxes, CArrayInt32Vec2* pasPoints, CArrayInt* paiLines)
{
	size	i;
	bool	bSame;

	bSame = (pasBoxes->NumElements() == masBoxes.NumElements()) && (pasPoints->NumElements() == masPoints.NumElements()) && (paiLines->NumElements() == maiLines.NumElements());
	for (i = 0; bSame && (i < masBoxes.NumElements()); i++)
	{
		bSame = memcmp(pasBoxes->Get(i), masBoxes.Get(i), sizeof(SRichFlowchartBox)) == 0;
	}
	for (i = 0; bSame && (i < masPoints.NumElements()); i++)
	{
		bSame = (pasPoints->Get(i)->x == masPoints.Get(i)->x) && (pasPoints->Get(i)->y == masPoints.Get(i)->y);
	}
	for (i = 0; bSame && (i < maiLines.NumElements()); i++)
	{
		bSame = paiLines->GetValue(i) == maiLines.GetValue(i);
	}
	if (bSame)
	{
		return false;
	}

	masBoxes.ReInit();
	masBoxes.Copy(pasBoxes);
	masPoints.ReInit();
	masPoints.Copy(pasPoints);
	maiLines.ReInit();
	maiLines.Copy(paiLines);
	Repaint();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A line's piece from sFrom to sTo, as a thin quadrilateral, with a dot
// at its start so the bends join.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::DrawSegment(CImageDraw* pcDraw, SFloat64Vec2 sFrom, SFloat64Vec2 sTo)
{
	CVectorPath		cPath;
	SFloat64Vec2	asCorners[4];
	float64			fLength;
	float64			fNormalX;
	float64			fNormalY;

	fLength = sqrt((sTo.x - sFrom.x) * (sTo.x - sFrom.x) + (sTo.y - sFrom.y) * (sTo.y - sFrom.y));
	if (fLength < 0.01)
	{
		return;
	}
	fNormalX = -(sTo.y - sFrom.y) / fLength * (RICH_FLOWCHART_LINE / 2.0);
	fNormalY = (sTo.x - sFrom.x) / fLength * (RICH_FLOWCHART_LINE / 2.0);
	asCorners[0].Init(sFrom.x + fNormalX, sFrom.y + fNormalY);
	asCorners[1].Init(sTo.x + fNormalX, sTo.y + fNormalY);
	asCorners[2].Init(sTo.x - fNormalX, sTo.y - fNormalY);
	asCorners[3].Init(sFrom.x - fNormalX, sFrom.y - fNormalY);
	cPath.Init();
	cPath.AddPolygon(asCorners, 4, false);
	pcDraw->DrawPath(&cPath);
	cPath.Kill();

	cPath.Init();
	cPath.AddCircle(&sFrom, RICH_FLOWCHART_LINE / 2.0, false);
	pcDraw->DrawPath(&cPath);
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The background, the lines, each ending in an arrowhead at its last
// point, then the boxes over their ends: a border and the box inside it.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchartDraw::Paint(CImageDraw* pcDraw, SInt32Vec2 sSize)
{
	size				i;
	size				j;
	size				uiFirst;
	size				uiCount;
	SFloat64Vec2		sFrom;
	SFloat64Vec2		sTo;
	SFloat64Vec2		sBase;
	SFloat64Vec2		asArrow[3];
	CVectorPath			cPath;
	SRichFlowchartBox*	psBox;
	float64				fLength;
	float64				fDirectionX;
	float64				fDirectionY;

	pcDraw->SetColour(msBackground);
	pcDraw->DrawRectangle(0, 0, sSize.x, sSize.y);

	pcDraw->SetColour(msLine);
	uiFirst = 0;
	for (i = 0; i < maiLines.NumElements(); i++)
	{
		uiCount = (size)maiLines.GetValue(i);
		if (uiCount >= 2)
		{
			//The last piece stops at the arrowhead's base.
			sFrom.Init(masPoints.Get(uiFirst + uiCount - 2)->x, masPoints.Get(uiFirst + uiCount - 2)->y);
			sTo.Init(masPoints.Get(uiFirst + uiCount - 1)->x, masPoints.Get(uiFirst + uiCount - 1)->y);
			fLength = sqrt((sTo.x - sFrom.x) * (sTo.x - sFrom.x) + (sTo.y - sFrom.y) * (sTo.y - sFrom.y));
			if (fLength < 0.01)
			{
				fLength = 0.01;
			}
			fDirectionX = (sTo.x - sFrom.x) / fLength;
			fDirectionY = (sTo.y - sFrom.y) / fLength;
			sBase.Init(sTo.x - fDirectionX * RICH_FLOWCHART_ARROW_LENGTH, sTo.y - fDirectionY * RICH_FLOWCHART_ARROW_LENGTH);

			for (j = 0; j + 1 < uiCount; j++)
			{
				sFrom.Init(masPoints.Get(uiFirst + j)->x, masPoints.Get(uiFirst + j)->y);
				if (j + 2 == uiCount)
				{
					sTo = sBase;
				}
				else
				{
					sTo.Init(masPoints.Get(uiFirst + j + 1)->x, masPoints.Get(uiFirst + j + 1)->y);
				}
				DrawSegment(pcDraw, sFrom, sTo);
			}

			asArrow[0].Init(masPoints.Get(uiFirst + uiCount - 1)->x, masPoints.Get(uiFirst + uiCount - 1)->y);
			asArrow[1].Init(sBase.x - fDirectionY * RICH_FLOWCHART_ARROW_HALF, sBase.y + fDirectionX * RICH_FLOWCHART_ARROW_HALF);
			asArrow[2].Init(sBase.x + fDirectionY * RICH_FLOWCHART_ARROW_HALF, sBase.y - fDirectionX * RICH_FLOWCHART_ARROW_HALF);
			cPath.Init();
			cPath.AddPolygon(asArrow, 3, false);
			pcDraw->DrawPath(&cPath);
			cPath.Kill();
		}
		uiFirst += uiCount;
	}

	for (i = 0; i < masBoxes.NumElements(); i++)
	{
		psBox = masBoxes.Get(i);
		pcDraw->SetColour(msBorder);
		pcDraw->DrawRoundedRectangle(psBox->iLeft, psBox->iTop, psBox->iRight, psBox->iBottom, RICH_FLOWCHART_RADIUS);
		pcDraw->SetColour(msBox);
		pcDraw->DrawRoundedRectangle(psBox->iLeft + 1, psBox->iTop + 1, psBox->iRight - 1, psBox->iBottom - 1, RICH_FLOWCHART_RADIUS - 1.0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flowchart laid out in eDirection on sBackground, its labels in
// pFamily in sText, its boxes sBox with an sBorder border, its lines
// sLine.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily, EGraphDirection eDirection, ARGB32 sBackground, ARGB32 sText, ARGB32 sBox, ARGB32 sBorder, ARGB32 sLine)
{
	PreInit();

	CContainer::Init(pWindow);
	SetSizedByContent(true);
	mpTheme = pTheme;
	mpFamily = pFamily;
	msText = sText;
	meDirection = eDirection;
	muiNodes = 0;
	maiEdges.Init();
	mcLayout.Init();
	OMallocHeld<CRichFlowchartDraw>(mpDraw, sBackground, sBox, sBorder, sLine);
	OMallocHeld<CCanvas>(mpCanvas, pWindow, mpDraw);
	AddComponent(mpCanvas);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Class(void)
{
	CContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpFamily);
	M_Pointer(mpCanvas);
	M_Pointer(mpDraw);
	U_UInt32(msText);
	U_Enum(meDirection);
	U_Size(muiNodes);
	U_Unknown(CArrayInt, maiEdges);
	U_Unknown(CGraphLayout, mcLayout);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Free(void)
{
	mcLayout.Kill();
	maiEdges.Kill();
	CContainer::Free();
}


bool CRichFlowchart::Save(CObjectWriter* pcFile) { return false; }
bool CRichFlowchart::Load(CObjectReader* pcFile) { return false; }
size CRichFlowchart::NumNodes(void) const { return muiNodes; }
Ptr<CGridContainer> CRichFlowchart::GetLabel(size uiNode) { return maChildren.Get(uiNode + 1); }
CGraphLayout* CRichFlowchart::GetGraphLayout(void) { return &mcLayout; }
Ptr<CRichFlowchartDraw> CRichFlowchart::GetDraw(void) { return mpDraw; }


//////////////////////////////////////////////////////////////////////////
//
// A node, its label's lines split at line feeds, each centred; its index.
//
//////////////////////////////////////////////////////////////////////////
size CRichFlowchart::AddNode(const char* szLabel)
{
	Ptr<CGridContainer>	pLabel;
	Ptr<CTextArea>		pLine;
	CChars				szLine;
	const char*			szEnd;
	int					iRow;

	pLabel = OMalloc<CGridContainer>(mpWindow);
	iRow = 0;
	for (;;)
	{
		szEnd = strchr(szLabel, '\n');
		szLine.Init();
		szLine.Append(szLabel, (int)(szEnd != NULL ? szEnd - szLabel : strlen(szLabel)));
		pLine = OMalloc<CTextArea>(mpWindow, mpTheme, mpFamily, szLine.Text());
		szLine.Kill();
		pLine->SetColour(msText);
		pLine->SetEditable(false);
		pLine->SetAlignment(CSH_Center, CSV_Top);
		pLabel->AddComponent(pLine, 0, iRow, 1, 1, 1, 0);
		iRow++;
		if (szEnd == NULL)
		{
			break;
		}
		szLabel = szEnd + 1;
	}
	AddComponent(pLabel);
	muiNodes++;
	return muiNodes - 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::AddEdge(size uiFrom, size uiTo)
{
	maiEdges.Add((int)uiFrom);
	maiEdges.Add((int)uiTo);
}


//////////////////////////////////////////////////////////////////////////
//
// The graph laid out again from the labels' sizes, a box round each.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::LayoutGraph(void)
{
	size		i;
	SInt32Vec2	sSize;

	mcLayout.Kill();
	mcLayout.Init();
	mcLayout.SetDirection(meDirection);
	mcLayout.SetGaps(RICH_FLOWCHART_LAYER_GAP, RICH_FLOWCHART_NODE_GAP);
	for (i = 0; i < muiNodes; i++)
	{
		sSize = CContainer::GetMeasuredSize(GetLabel(i));
		mcLayout.AddNode(sSize.x + 2 * RICH_FLOWCHART_PADDING_X, sSize.y + 2 * RICH_FLOWCHART_PADDING_Y);
	}
	for (i = 0; i + 1 < maiEdges.NumElements(); i += 2)
	{
		mcLayout.AddEdge((size)maiEdges.GetValue(i), (size)maiEdges.GetValue(i + 1));
	}
	mcLayout.Layout();
}


//////////////////////////////////////////////////////////////////////////
//
// As big as the layout, a pixel more for the boxes' borders.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::SetRequiredSize(void)
{
	LayoutGraph();
	msRequiredSize = mcLayout.GetLayoutSize();
	msRequiredSize.x++;
	msRequiredSize.y++;
	AddInsets(&msRequiredSize);
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas under the whole layout, each label in its box; the boxes
// and lines given to the canvas to draw.
//
//////////////////////////////////////////////////////////////////////////
void CRichFlowchart::Layout(SInt32Vec2 sPosition, SInt32Vec2 sAreaSize)
{
	SInt32Vec2					sOrigin;
	SInt32Vec2					sArea;
	SInt32Vec2					sNode;
	SInt32Vec2					sSize;
	SInt32Vec2					sLabel;
	SRichFlowchartBox*			psBox;
	CArrayRichFlowchartBoxes	asBoxes;
	CArrayInt32Vec2				asPoints;
	CArrayInt					aiLines;
	size						i;
	size						j;

	sOrigin = sPosition;
	sArea = sAreaSize;
	InsetArea(&sOrigin, &sArea);
	SetContainerBounds(sOrigin, sArea);

	LayoutGraph();
	sSize = mcLayout.GetLayoutSize();
	sSize.x++;
	sSize.y++;
	mpCanvas->Layout(sOrigin, sSize);

	asBoxes.Init();
	for (i = 0; i < muiNodes; i++)
	{
		sNode = mcLayout.GetPosition(i);
		sSize = mcLayout.GetSize(i);
		sLabel = CContainer::GetMeasuredSize(GetLabel(i));
		GetLabel(i)->Layout(SInt32Vec2(sOrigin.x + sNode.x + RICH_FLOWCHART_PADDING_X, sOrigin.y + sNode.y + RICH_FLOWCHART_PADDING_Y), sLabel);
		psBox = asBoxes.Add();
		psBox->iLeft = sNode.x;
		psBox->iTop = sNode.y;
		psBox->iRight = sNode.x + sSize.x;
		psBox->iBottom = sNode.y + sSize.y;
	}

	asPoints.Init();
	aiLines.Init();
	for (i = 0; i < mcLayout.NumEdges(); i++)
	{
		aiLines.Add((int)mcLayout.NumEdgePoints(i));
		for (j = 0; j < mcLayout.NumEdgePoints(i); j++)
		{
			sNode = mcLayout.GetEdgePoint(i, j);
			asPoints.Add(&sNode);
		}
	}
	mpDraw->SetShapes(&asBoxes, &asPoints, &aiLines);
	aiLines.Kill();
	asPoints.Kill();
	asBoxes.Kill();

	SetActualBounds(sPosition, sAreaSize);
}

