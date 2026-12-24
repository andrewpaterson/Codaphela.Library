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
#include "TextAreaLayout.h"
#include "TextAreaShapes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::Init(CTextAreaLayout* pcLayout, CTextDocument* pcDocument)
{
	mpcLayout = pcLayout;
	mpcDocument = pcDocument;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::Kill(void)
{
	mpcLayout = NULL;
	mpcDocument = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The backgrounds, each over the ones before it, iWidth wide where they
// are across the text area.  Ranges need the text to have rows.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddBackgrounds(Ptr<CGeometryMap> pMap, CTextBackgrounds* pcBackgrounds, CArrayImageCel* paCels, int32 iWidth)
{
	size					i;
	STextAreaBackground*	psBackground;

	for (i = 0; i < pcBackgrounds->NumBackgrounds(); i++)
	{
		psBackground = pcBackgrounds->Get(i);
		if (psBackground->eType == TAB_Range)
		{
			if (!mpcLayout->HasRows())
			{
			}
			else if (psBackground->eShape == TAS_Rectangle)
			{
				AddRange(pMap, psBackground->uiStart, psBackground->uiEnd, psBackground->sColour);
			}
			else if (psBackground->eShape == TAS_Cel)
			{
				AddCel(pMap, psBackground, paCels);
			}
			else
			{
				AddShape(pMap, psBackground);
			}
		}
		else if (psBackground->eType == TAB_Lines)
		{
			AddLines(pMap, psBackground, iWidth);
		}
		else
		{
			AddBoundary(pMap, psBackground, iWidth);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One line's rows across iWidth, as a line background is.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddLine(Ptr<CGeometryMap> pMap, size uiLine, ARGB32 sColour, int32 iWidth)
{
	STextAreaBackground	sLine;

	sLine.eType = TAB_Lines;
	sLine.uiStart = uiLine;
	sLine.uiEnd = uiLine + 1;
	sLine.iThickness = 0;
	sLine.sColour = sColour;
	AddLines(pMap, &sLine, iWidth);
}


//////////////////////////////////////////////////////////////////////////
//
// One rectangle for each run of lines without gaps between them.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddLines(Ptr<CGeometryMap> pMap, STextAreaBackground* psBackground, int32 iWidth)
{
	size	uiLine;
	int32	iTop;
	int32	iBottom;
	int32	iRunTop;
	int32	iRunBottom;

	iRunTop = 0;
	iRunBottom = -1;
	for (uiLine = psBackground->uiStart; uiLine < psBackground->uiEnd; uiLine++)
	{
		if (!mpcLayout->GetLineRows(uiLine, &iTop, &iBottom))
		{
			break;
		}
		if (iTop != iRunBottom)
		{
			if (iRunBottom > iRunTop)
			{
				pMap->AddRectangle(0, iRunTop, iWidth, iRunBottom - iRunTop, psBackground->sColour);
			}
			iRunTop = iTop;
		}
		iRunBottom = iBottom;
	}
	if (iRunBottom > iRunTop)
	{
		pMap->AddRectangle(0, iRunTop, iWidth, iRunBottom - iRunTop, psBackground->sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Centred on the line's top, but kept inside the text, so boundaries
// above the first line and below the last are whole.  A boundary with no
// line laid out is at the top.  A dotted one is a row of dots.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddBoundary(Ptr<CGeometryMap> pMap, STextAreaBackground* psBackground, int32 iWidth)
{
	int32	iTop;
	int32	iBottom;
	int32	y;
	size	uiLast;

	y = 0;
	if (psBackground->uiStart < mpcDocument->NumLines())
	{
		if (mpcLayout->GetLineRows(psBackground->uiStart, &iTop, &iBottom))
		{
			y = iTop;
		}
	}
	else
	{
		uiLast = mpcDocument->NumLines() - 1;
		if (mpcLayout->GetLineRows(uiLast, &iTop, &iBottom))
		{
			y = iBottom + mpcLayout->GetGaps()->GetHeight(uiLast);
		}
	}

	y -= psBackground->iThickness / 2;
	if (y + psBackground->iThickness > mpcLayout->GetTextSize().y)
	{
		y = mpcLayout->GetTextSize().y - psBackground->iThickness;
	}
	if (y < 0)
	{
		y = 0;
	}
	if (psBackground->bDotted)
	{
		pMap->AddDots(0, y, iWidth, psBackground->iThickness, TEXT_AREA_BOUNDARY_DOT, TEXT_AREA_BOUNDARY_DOT, psBackground->sColour);
	}
	else
	{
		pMap->AddRectangle(0, y, iWidth, psBackground->iThickness, psBackground->sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A range background drawn as a circle, a diamond, an arrow or a
// bookmark: centred in the box of its first row, as wide as the box is
// wide or high, whichever is less, less a pixel so neighbours don't
// touch.  A bookmark is as wide as the box less two pixels each side,
// and a third as tall again (as tall as the row allows), as IntelliJ
// IDEA's is.  Filled, or an outline
// iThickness thick inside that size.  The text must have rows.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddShape(Ptr<CGeometryMap> pMap, STextAreaBackground* psBackground)
{
	size				uiRow;
	STextLayoutLine*	psLine;
	int32				iLeft;
	int32				iRight;
	float64				fRadius;
	float64				fInset;
	float64				x;
	float64				y;
	SFloat64Vec2		asPoints[7];
	size				uiPoints;
	float64				fHalfWidth;
	float64				fHalfHeight;

	uiRow = mpcLayout->FindRow(psBackground->uiStart, false);
	psLine = mpcLayout->GetLayoutLine(uiRow);
	iLeft = mpcLayout->GetPositionX(psBackground->uiStart, false);
	iRight = (mpcLayout->FindRow(psBackground->uiEnd, true) == uiRow) ? mpcLayout->GetPositionX(psBackground->uiEnd, true) : mpcLayout->GetRowRight(uiRow);
	fRadius = (((iRight - iLeft) < psLine->iHeight) ? (iRight - iLeft) : psLine->iHeight) / 2.0 - 0.5;
	if (fRadius <= 0)
	{
		return;
	}
	x = (iLeft + iRight) / 2.0;
	y = psLine->iTop + psLine->iHeight / 2.0;

	if (psBackground->eShape == TAS_Circle)
	{
		if (psBackground->iThickness == 0)
		{
			pMap->AddFilledCircle(x, y, fRadius, psBackground->sColour);
		}
		else
		{
			pMap->AddCircle(x, y, fRadius - psBackground->iThickness / 2.0, psBackground->iThickness, psBackground->sColour);
		}
		return;
	}

	//An outline is centred on the edges, so it is brought in to keep it inside the size: by half its thickness across
	//an edge, which is that times the square root of two along a diamond's diagonals.
	fInset = (psBackground->iThickness == 0) ? 0 : psBackground->iThickness * 0.70710678;
	if (psBackground->eShape == TAS_Bookmark)
	{
		//The fork goes half way up from the bottom.
		fHalfWidth = (iRight - iLeft) / 2.0 - 2.0 - fInset;
		fHalfHeight = fHalfWidth * 1.3;
		if (fHalfHeight > psLine->iHeight / 2.0 - 1.0 - fInset)
		{
			fHalfHeight = psLine->iHeight / 2.0 - 1.0 - fInset;
		}
		if ((fHalfWidth <= 0) || (fHalfHeight <= 0))
		{
			return;
		}
		asPoints[0].Init(x - fHalfWidth, y - fHalfHeight);
		asPoints[1].Init(x + fHalfWidth, y - fHalfHeight);
		asPoints[2].Init(x + fHalfWidth, y + fHalfHeight);
		asPoints[3].Init(x, y + fHalfHeight - fHalfWidth);
		asPoints[4].Init(x - fHalfWidth, y + fHalfHeight);
		uiPoints = 5;
	}
	else if (psBackground->eShape == TAS_Diamond)
	{
		asPoints[0].Init(x, y - fRadius + fInset);
		asPoints[1].Init(x + fRadius - fInset, y);
		asPoints[2].Init(x, y + fRadius - fInset);
		asPoints[3].Init(x - fRadius + fInset, y);
		uiPoints = 4;
	}
	else
	{
		//A shaft half as high as the head, the head from just right of the middle to the right.
		fRadius -= fInset;
		asPoints[0].Init(x - fRadius, y - fRadius * 0.35);
		asPoints[1].Init(x + fRadius * 0.05, y - fRadius * 0.35);
		asPoints[2].Init(x + fRadius * 0.05, y - fRadius * 0.8);
		asPoints[3].Init(x + fRadius, y);
		asPoints[4].Init(x + fRadius * 0.05, y + fRadius * 0.8);
		asPoints[5].Init(x + fRadius * 0.05, y + fRadius * 0.35);
		asPoints[6].Init(x - fRadius, y + fRadius * 0.35);
		uiPoints = 7;
	}
	if (psBackground->iThickness == 0)
	{
		pMap->AddPolygon(asPoints, uiPoints, psBackground->sColour);
	}
	else
	{
		pMap->AddPolyline(asPoints, uiPoints, true, psBackground->iThickness, psBackground->sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A cel background drawn centred in the box of its range's first row, at
// its own size, cut by nothing but the map.  The text must have rows.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddCel(Ptr<CGeometryMap> pMap, STextAreaBackground* psBackground, CArrayImageCel* paCels)
{
	size				uiRow;
	STextLayoutLine*	psLine;
	int32				iLeft;
	int32				iRight;
	Ptr<CImageCel>		pCel;
	int32				iWidth;
	int32				iHeight;

	if (psBackground->uiCel >= paCels->NumElements())
	{
		return;
	}
	pCel = paCels->Get(psBackground->uiCel);
	uiRow = mpcLayout->FindRow(psBackground->uiStart, false);
	psLine = mpcLayout->GetLayoutLine(uiRow);
	iLeft = mpcLayout->GetPositionX(psBackground->uiStart, false);
	iRight = (mpcLayout->FindRow(psBackground->uiEnd, true) == uiRow) ? mpcLayout->GetPositionX(psBackground->uiEnd, true) : mpcLayout->GetRowRight(uiRow);
	iWidth = pCel->GetSubImage()->GetFullWidth();
	iHeight = pCel->GetSubImage()->GetFullHeight();
	pMap->AddSprite(&pCel, iLeft + (iRight - iLeft - iWidth) / 2, psLine->iTop + (psLine->iHeight - iHeight) / 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A block on each row uiStart to uiEnd is on, to the end of rows it goes
// past and a space further where they end at a line feed.  With
// iUnderline it is a line that thick along the bottom of each row
// instead, to the end of a row's text.  The text must have rows.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddRange(Ptr<CGeometryMap> pMap, size uiStart, size uiEnd, ARGB32 sColour, int32 iUnderline)
{
	size				uiRow;
	size				uiStartRow;
	size				uiEndRow;
	int32				iLeft;
	int32				iRight;
	STextLayoutLine*	psLine;

	uiStartRow = mpcLayout->FindRow(uiStart, false);
	uiEndRow = mpcLayout->FindRow(uiEnd, true);
	for (uiRow = uiStartRow; uiRow <= uiEndRow; uiRow++)
	{
		psLine = mpcLayout->GetLayoutLine(uiRow);
		iLeft = (uiRow == uiStartRow) ? mpcLayout->GetPositionX(uiStart, false) : 0;
		if (uiRow == uiEndRow)
		{
			iRight = mpcLayout->GetPositionX(uiEnd, true);
		}
		else
		{
			iRight = mpcLayout->GetRowRight(uiRow);
			if (!mpcLayout->IsRowWrapped(uiRow) && (iUnderline == 0))
			{
				iRight += mpcLayout->GetNewLineWidth();
			}
		}
		if (iRight > iLeft)
		{
			if ((iUnderline > 0) && (iUnderline < psLine->iHeight))
			{
				pMap->AddRectangle(iLeft, psLine->iTop + psLine->iHeight - iUnderline, iRight - iLeft, iUnderline, sColour);
			}
			else
			{
				pMap->AddRectangle(iLeft, psLine->iTop, iRight - iLeft, psLine->iHeight, sColour);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box selection: a rectangle on each of its rows from iLeft to iRight,
// past the rows' text where they are short.  One with no width is a line
// a pixel wide, a caret on every row.
//
//////////////////////////////////////////////////////////////////////////
void CTextAreaShapes::AddBox(Ptr<CGeometryMap> pMap, size uiTopRow, size uiBottomRow, int32 iLeft, int32 iRight, ARGB32 sColour)
{
	size				uiRow;
	STextLayoutLine*	psLine;

	for (uiRow = uiTopRow; uiRow <= uiBottomRow; uiRow++)
	{
		psLine = mpcLayout->GetLayoutLine(uiRow);
		pMap->AddRectangle(iLeft, psLine->iTop, (iRight > iLeft) ? iRight - iLeft : 1, psLine->iHeight, sColour);
	}
}

