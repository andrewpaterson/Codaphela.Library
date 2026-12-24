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
#include "SupportLib/VectorShapes.h"
#include "Canvas.h"
#include "DiffDividerDraw.h"


//////////////////////////////////////////////////////////////////////////
//
// The bytes between the fields are zeroed, so two marks alike compare
// equal (SetMarks).
//
//////////////////////////////////////////////////////////////////////////
void SDiffDividerMark::Init(float64 fX, float64 fY, EDiffDividerMark eMark, lsize uiData, ARGB32 sColour)
{
	memset(this, 0, sizeof(SDiffDividerMark));
	this->fX = fX;
	this->fY = fY;
	this->eMark = eMark;
	this->uiData = uiData;
	this->sColour = sColour;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::Init(ARGB32 sBackground)
{
	PreInit();

	CCelCanvasDraw::Init();
	msBackground = sBackground;
	masShapes.Init();
	masMarks.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::Class(void)
{
	CCelCanvasDraw::Class();
	U_UInt32(msBackground);
	U_Unknown(CArrayDiffDividerShape, masShapes);
	U_Unknown(CArrayDiffDividerMark, masMarks);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::Free(void)
{
	masMarks.Kill();
	masShapes.Kill();
	CCelCanvasDraw::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the shapes.  True if they changed (the canvas should be drawn
// again); the same shapes again change nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CDiffDividerDraw::SetShapes(CArrayDiffDividerShape* pasShapes)
{
	if ((pasShapes->NumElements() == masShapes.NumElements()) && ((masShapes.NumElements() == 0) || (memcmp(pasShapes->GetData(), masShapes.GetData(), masShapes.NumElements() * sizeof(SDiffDividerShape)) == 0)))
	{
		return false;
	}
	masShapes.ReInit();
	masShapes.Copy(pasShapes);
	Repaint();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The background, then each shape's outline (the shape grown up and down
// by the outline's width) with the shape filled over it.
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::Paint(CImageDraw* pcDraw, SInt32Vec2 sSize)
{
	CVectorPath			cPath;
	SDiffDividerShape*	psShape;
	size				i;

	pcDraw->SetColour(msBackground);
	pcDraw->DrawRectangle(0, 0, sSize.x, sSize.y);

	for (i = 0; i < masShapes.NumElements(); i++)
	{
		psShape = masShapes.Get(i);

		pcDraw->SetColour(psShape->sOutline);
		cPath.Init();
		if (psShape->bDotted)
		{
			AddDottedEdge(&cPath, psShape->fLeftTop, psShape->fRightTop, sSize.x);
			if ((psShape->fLeftBottom != psShape->fLeftTop) || (psShape->fRightBottom != psShape->fRightTop))
			{
				AddDottedEdge(&cPath, psShape->fLeftBottom, psShape->fRightBottom, sSize.x);
			}
			pcDraw->DrawPath(&cPath);
			cPath.Kill();
			continue;
		}
		MakeShapePath(&cPath, psShape, sSize.x, DIFF_DIVIDER_OUTLINE);
		pcDraw->DrawPath(&cPath);
		cPath.Kill();

		pcDraw->SetColour(psShape->sFill);
		cPath.Init();
		MakeShapePath(&cPath, psShape, sSize.x, 0);
		pcDraw->DrawPath(&cPath);
		cPath.Kill();
	}

	for (i = 0; i < masMarks.NumElements(); i++)
	{
		pcDraw->SetColour(masMarks.Get(i)->sColour);
		cPath.Init();
		AddMarkStrokes(&cPath, masMarks.Get(i));
		pcDraw->DrawPath(&cPath);
		cPath.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the marks.  True if they changed (the canvas should be drawn
// again); the same marks again change nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CDiffDividerDraw::SetMarks(CArrayDiffDividerMark* pasMarks)
{
	if ((pasMarks->NumElements() == masMarks.NumElements()) && ((masMarks.NumElements() == 0) || (memcmp(pasMarks->GetData(), masMarks.GetData(), masMarks.NumElements() * sizeof(SDiffDividerMark)) == 0)))
	{
		return false;
	}
	masMarks.ReInit();
	masMarks.Copy(pasMarks);
	Repaint();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The mark a point of the divider is on, the nearest of those it is in
// reach of, or NULL if it is on none.
//
//////////////////////////////////////////////////////////////////////////
SDiffDividerMark* CDiffDividerDraw::FindMarkAt(int32 x, int32 y)
{
	SDiffDividerMark*	psMark;
	SDiffDividerMark*	psNearest;
	float64				fDistance;
	float64				fNearest;
	size				i;

	psNearest = NULL;
	fNearest = 0;
	for (i = 0; i < masMarks.NumElements(); i++)
	{
		psMark = masMarks.Get(i);
		if ((fabs(x - psMark->fX) <= DIFF_DIVIDER_MARK_REACH) && (fabs(y - psMark->fY) <= DIFF_DIVIDER_MARK_REACH))
		{
			fDistance = fabs(x - psMark->fX) + fabs(y - psMark->fY);
			if ((psNearest == NULL) || (fDistance < fNearest))
			{
				psNearest = psMark;
				fNearest = fDistance;
			}
		}
	}
	return psNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// A mark's strokes about its centre: a chevron's two, meeting at its
// point, or a cross's two.
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::AddMarkStrokes(CVectorPath* pcPath, SDiffDividerMark* psMark)
{
	SFloat64Vec2	asPoints[3];
	float64			fSize;
	float64			fPoint;

	fSize = DIFF_DIVIDER_MARK_SIZE;
	if (psMark->eMark == DDM_Cross)
	{
		asPoints[0].Init(psMark->fX - fSize, psMark->fY - fSize);
		asPoints[1].Init(psMark->fX + fSize, psMark->fY + fSize);
		AddVectorPolylineStroke(pcPath, asPoints, 2, false, DIFF_DIVIDER_MARK_STROKE, VC_Round, VJ_Round);
		asPoints[0].Init(psMark->fX - fSize, psMark->fY + fSize);
		asPoints[1].Init(psMark->fX + fSize, psMark->fY - fSize);
		AddVectorPolylineStroke(pcPath, asPoints, 2, false, DIFF_DIVIDER_MARK_STROKE, VC_Round, VJ_Round);
	}
	else
	{
		//The point is half as far across as the ends are apart.
		fPoint = (psMark->eMark == DDM_ChevronRight) ? fSize / 2 : -fSize / 2;
		asPoints[0].Init(psMark->fX - fPoint, psMark->fY - fSize);
		asPoints[1].Init(psMark->fX + fPoint, psMark->fY);
		asPoints[2].Init(psMark->fX - fPoint, psMark->fY + fSize);
		AddVectorPolylineStroke(pcPath, asPoints, 3, false, DIFF_DIVIDER_MARK_STROKE, VC_Round, VJ_Round);
	}

}


//////////////////////////////////////////////////////////////////////////
//
// The shape's outline grown fGrow pixels up and down: along the top from
// the left to the right, down the right edge, back along the bottom and
// up the left edge.  The curves are level cubics (VectorLevelCubic),
// their controls half way across.
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::MakeShapePath(CVectorPath* pcPath, SDiffDividerShape* psShape, float64 fWidth, float64 fGrow)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sPoint;
	SFloat64Vec2	sControl1;
	SFloat64Vec2	sControl2;
	float64			fLeftTop;
	float64			fLeftBottom;
	float64			fRightTop;
	float64			fRightBottom;

	fLeftTop = psShape->fLeftTop - fGrow;
	fLeftBottom = psShape->fLeftBottom + fGrow;
	fRightTop = psShape->fRightTop - fGrow;
	fRightBottom = psShape->fRightBottom + fGrow;

	sStart.Init(0, fLeftTop);
	pcPath->MoveTo(&sStart);
	sPoint.Init(fWidth, fRightTop);
	VectorLevelCubic(&sStart, &sPoint, fWidth / 2, &sControl1, &sControl2);
	pcPath->CubicTo(&sControl1, &sControl2, &sPoint);
	sStart.Init(fWidth, fRightBottom);
	pcPath->LineTo(&sStart);
	sPoint.Init(0, fLeftBottom);
	VectorLevelCubic(&sStart, &sPoint, -fWidth / 2, &sControl1, &sControl2);
	pcPath->CubicTo(&sControl1, &sControl2, &sPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// A dotted edge of a shape: the curve a filled shape's edge is, from
// fLeftY at the divider's left to fRightY at its right, as dashes each
// DIFF_DIVIDER_DASH long with as long a gap after it, two pixels thick.
// The curve is walked in straight pieces and the dashes measured along
// them, so they are as long on a steep edge as on a flat one.
//
//////////////////////////////////////////////////////////////////////////
void CDiffDividerDraw::AddDottedEdge(CVectorPath* pcPath, float64 fLeftY, float64 fRightY, float64 fWidth)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	SFloat64Vec2	sControl1;
	SFloat64Vec2	sControl2;
	SFloat64Vec2	sFrom;
	SFloat64Vec2	sTo;
	SFloat64Vec2	asDash[2];
	float64			fAlong;
	float64			fLength;
	float64			fDone;
	float64			fPhase;
	float64			fStep;
	size			i;

	sStart.Init(0, fLeftY);
	sEnd.Init(fWidth, fRightY);
	VectorLevelCubic(&sStart, &sEnd, fWidth / 2, &sControl1, &sControl2);
	fAlong = 0;
	sFrom = sStart;
	for (i = 1; i <= DIFF_DIVIDER_DASH_STEPS; i++)
	{
		VectorCubicPoint(&sTo, &sStart, &sControl1, &sControl2, &sEnd, (float64)i / DIFF_DIVIDER_DASH_STEPS);
		fLength = sqrt((sTo.x - sFrom.x) * (sTo.x - sFrom.x) + (sTo.y - sFrom.y) * (sTo.y - sFrom.y));
		fDone = 0;
		while (fDone < fLength)
		{
			//What is left of the dash or the gap the walk is in, or of this piece if that is less.
			fPhase = fmod(fAlong, 2 * DIFF_DIVIDER_DASH);
			fStep = ((fPhase < DIFF_DIVIDER_DASH) ? DIFF_DIVIDER_DASH : 2 * DIFF_DIVIDER_DASH) - fPhase;
			fStep = (fStep > 0.001) ? fStep : 0.001;
			fStep = (fStep < fLength - fDone) ? fStep : fLength - fDone;
			if (fPhase < DIFF_DIVIDER_DASH)
			{
				asDash[0].Init(sFrom.x + (sTo.x - sFrom.x) * fDone / fLength, sFrom.y + (sTo.y - sFrom.y) * fDone / fLength);
				asDash[1].Init(sFrom.x + (sTo.x - sFrom.x) * (fDone + fStep) / fLength, sFrom.y + (sTo.y - sFrom.y) * (fDone + fStep) / fLength);
				AddVectorPolylineStroke(pcPath, asDash, 2, false, DIFF_DIVIDER_OUTLINE, VC_Butt, VJ_Mitre);
			}
			fDone += fStep;
			fAlong += fStep;
		}
		sFrom = sTo;
	}
}


size CDiffDividerDraw::NumShapes(void) const { return masShapes.NumElements(); }
SDiffDividerShape* CDiffDividerDraw::GetShape(size uiIndex) { return masShapes.SafeGet(uiIndex); }
size CDiffDividerDraw::NumMarks(void) const { return masMarks.NumElements(); }
SDiffDividerMark* CDiffDividerDraw::GetMark(size uiIndex) { return masMarks.SafeGet(uiIndex); }

