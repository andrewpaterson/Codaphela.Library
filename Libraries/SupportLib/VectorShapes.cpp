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
#include <stdlib.h>
#include "BaseLib/Numbers.h"
#include "VectorShapes.h"
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void RotateVectorPoint(SFloat64Vec2* psPoint, float64 fDegrees)
{
	SFloat64Vec2	sOrigin;

	sOrigin.Init(0, 0);
	psPoint->Transform(false, false, fDegrees, 1, &sOrigin);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddVectorStroke(CVectorPath* pcPath, SFloat64Vec2* psStart, SFloat64Vec2* psEnd, float64 fRadius)
{
	SFloat64Vec2	sDirection;
	SFloat64Vec2	sNormal;
	SFloat64Vec2	sPoint;
	float64			fLength;

	//A draw with a circle is a stadium; a zero length draw is a circle.  Counterclockwise.
	if (fRadius <= 0)
	{
		return;
	}
	fLength = hypot(psEnd->x - psStart->x, psEnd->y - psStart->y);
	if (fLength == 0)
	{
		pcPath->AddCircle(psStart, fRadius, false);
		return;
	}

	sDirection.Init((psEnd->x - psStart->x) / fLength, (psEnd->y - psStart->y) / fLength);
	sNormal.Init(-sDirection.y * fRadius, sDirection.x * fRadius);

	sPoint.Init(psStart->x - sNormal.x, psStart->y - sNormal.y);
	pcPath->MoveTo(&sPoint);
	sPoint.Init(psEnd->x - sNormal.x, psEnd->y - sNormal.y);
	pcPath->LineTo(&sPoint);
	sPoint.Init(psEnd->x + sNormal.x, psEnd->y + sNormal.y);
	pcPath->ArcTo(&sPoint, psEnd, false);
	sPoint.Init(psStart->x + sNormal.x, psStart->y + sNormal.y);
	pcPath->LineTo(&sPoint);
	sPoint.Init(psStart->x - sNormal.x, psStart->y - sNormal.y);
	pcPath->ArcTo(&sPoint, psStart, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the contour winding counterclockwise (y up) whichever way the
// points go, so contours that overlap add up under the non-zero rule
// instead of cancelling.  A contour with no area isn't added.
//
//////////////////////////////////////////////////////////////////////////
static void AddVectorContour(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiNumPoints)
{
	float64		fArea;
	size		i;
	size		j;

	fArea = 0;
	for (i = 0; i < uiNumPoints; i++)
	{
		j = (i + 1) % uiNumPoints;
		fArea += asPoints[i].x * asPoints[j].y - asPoints[j].x * asPoints[i].y;
	}
	if (fArea == 0)
	{
		return;
	}
	pcPath->AddPolygon(asPoints, uiNumPoints, fArea < 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The half circle closing a stroke at psPoint, bulging along psOutward (a
// unit vector).  Counterclockwise.
//
//////////////////////////////////////////////////////////////////////////
static void AddVectorRoundCap(CVectorPath* pcPath, SFloat64Vec2* psPoint, SFloat64Vec2* psOutward, float64 fRadius)
{
	SFloat64Vec2	sNormal;
	SFloat64Vec2	sPoint;

	sNormal.Init(-psOutward->y * fRadius, psOutward->x * fRadius);
	sPoint.Init(psPoint->x - sNormal.x, psPoint->y - sNormal.y);
	pcPath->MoveTo(&sPoint);
	sPoint.Init(psPoint->x + sNormal.x, psPoint->y + sNormal.y);
	pcPath->ArcTo(&sPoint, psPoint, false);
	sPoint.Init(psPoint->x - sNormal.x, psPoint->y - sNormal.y);
	pcPath->LineTo(&sPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// The piece filling the outside of the corner at psPoint, between the
// segment arriving along psIn and the one leaving along psOut (unit
// vectors).  Counterclockwise.
//
//////////////////////////////////////////////////////////////////////////
static void AddVectorJoin(CVectorPath* pcPath, SFloat64Vec2* psPoint, SFloat64Vec2* psIn, SFloat64Vec2* psOut, float64 fRadius, EVectorJoin eJoin)
{
	SFloat64Vec2	sInNormal;
	SFloat64Vec2	sOutNormal;
	SFloat64Vec2	sSum;
	SFloat64Vec2	asCorners[4];
	float64			fTurn;
	float64			fSide;
	float64			fSumLengthSquared;

	sInNormal.Init(-psIn->y, psIn->x);
	sOutNormal.Init(-psOut->y, psOut->x);

	//The outside of the join is on the side the next segment turns away from.  A segment going straight on needs
	//nothing; one turning straight back needs a half circle when round and nothing otherwise.
	fTurn = sInNormal.x * psOut->x + sInNormal.y * psOut->y;
	if (fTurn == 0)
	{
		if ((eJoin == VJ_Round) && ((psIn->x * psOut->x + psIn->y * psOut->y) < 0))
		{
			AddVectorRoundCap(pcPath, psPoint, psIn, fRadius);
		}
		return;
	}
	fSide = (fTurn > 0) ? -fRadius : fRadius;

	asCorners[0] = *psPoint;
	asCorners[1].Init(psPoint->x + sInNormal.x * fSide, psPoint->y + sInNormal.y * fSide);
	asCorners[3].Init(psPoint->x + sOutNormal.x * fSide, psPoint->y + sOutNormal.y * fSide);

	if (eJoin == VJ_Round)
	{
		//Turning left the outside is on the right, and its arc turns counterclockwise from the arriving segment's side.
		pcPath->MoveTo(psPoint);
		if (fTurn > 0)
		{
			pcPath->LineTo(&asCorners[1]);
			pcPath->ArcTo(&asCorners[3], psPoint, false);
		}
		else
		{
			pcPath->LineTo(&asCorners[3]);
			pcPath->ArcTo(&asCorners[1], psPoint, false);
		}
		pcPath->LineTo(psPoint);
		return;
	}

	//|n1 + n2| is 2 cos(half the turn) and the mitre tip is 1 / cos(half the turn) radii out.  Past a mitre limit of ten
	//the join is bevelled.
	sSum.Init(sInNormal.x + sOutNormal.x, sInNormal.y + sOutNormal.y);
	fSumLengthSquared = sSum.x * sSum.x + sSum.y * sSum.y;
	if ((eJoin == VJ_Mitre) && (fSumLengthSquared >= 4.0 / 100.0))
	{
		asCorners[2].Init(psPoint->x + sSum.x * fSide * 2 / fSumLengthSquared, psPoint->y + sSum.y * fSide * 2 / fSumLengthSquared);
		AddVectorContour(pcPath, asCorners, 4);
	}
	else
	{
		asCorners[2] = asCorners[3];
		AddVectorContour(pcPath, asCorners, 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line through the points, fRadius either side of them: a quadrilateral
// per segment, a piece per join and a cap at each end of an open one, all
// in the one path and all winding the same way, so the non-zero rule
// fills where they overlap once.  A point repeating the one before is
// dropped (it has no direction), as is a closed polyline's last point
// repeating its first.  A polyline that goes nowhere is a dot: a circle
// when its cap is round, a square when it's square, nothing when butt.  An
// open polyline of two points with round caps is AddVectorStroke's stadium.
//
//////////////////////////////////////////////////////////////////////////
void AddVectorPolylineStroke(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fRadius, EVectorCap eCap, EVectorJoin eJoin)
{
	SFloat64Vec2*	asUnique;
	SFloat64Vec2*	asDirections;
	size			uiNumUnique;
	size			uiNumSegments;
	size			i;
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	SFloat64Vec2	sNormal;
	SFloat64Vec2	sBackwards;
	SFloat64Vec2	asCorners[4];
	float64			fLength;

	if ((uiNumPoints == 0) || (fRadius <= 0))
	{
		return;
	}

	asUnique = (SFloat64Vec2*)malloc((lsize)sizeof(SFloat64Vec2) * uiNumPoints * 2);
	asDirections = &asUnique[uiNumPoints];
	uiNumUnique = 0;
	for (i = 0; i < uiNumPoints; i++)
	{
		if ((uiNumUnique == 0) || (asPoints[i].x != asUnique[uiNumUnique - 1].x) || (asPoints[i].y != asUnique[uiNumUnique - 1].y))
		{
			asUnique[uiNumUnique] = asPoints[i];
			uiNumUnique++;
		}
	}
	if (bClosed && (uiNumUnique > 1) && (asUnique[0].x == asUnique[uiNumUnique - 1].x) && (asUnique[0].y == asUnique[uiNumUnique - 1].y))
	{
		uiNumUnique--;
	}

	if (uiNumUnique == 1)
	{
		if (eCap == VC_Round)
		{
			pcPath->AddCircle(&asUnique[0], fRadius, false);
		}
		else if (eCap == VC_Square)
		{
			asCorners[0].Init(asUnique[0].x - fRadius, asUnique[0].y - fRadius);
			asCorners[1].Init(asUnique[0].x + fRadius, asUnique[0].y - fRadius);
			asCorners[2].Init(asUnique[0].x + fRadius, asUnique[0].y + fRadius);
			asCorners[3].Init(asUnique[0].x - fRadius, asUnique[0].y + fRadius);
			AddVectorContour(pcPath, asCorners, 4);
		}
		free(asUnique);
		return;
	}
	if (!bClosed && (uiNumUnique == 2) && (eCap == VC_Round))
	{
		AddVectorStroke(pcPath, &asUnique[0], &asUnique[1], fRadius);
		free(asUnique);
		return;
	}

	//A closed polyline of two points is the line there and back.
	uiNumSegments = bClosed ? uiNumUnique : uiNumUnique - 1;
	for (i = 0; i < uiNumSegments; i++)
	{
		sStart = asUnique[i];
		sEnd = asUnique[(i + 1) % uiNumUnique];
		fLength = hypot(sEnd.x - sStart.x, sEnd.y - sStart.y);
		asDirections[i].Init((sEnd.x - sStart.x) / fLength, (sEnd.y - sStart.y) / fLength);
		sNormal.Init(-asDirections[i].y * fRadius, asDirections[i].x * fRadius);

		if (!bClosed && (eCap == VC_Square) && (i == 0))
		{
			sStart.Init(sStart.x - asDirections[i].x * fRadius, sStart.y - asDirections[i].y * fRadius);
		}
		if (!bClosed && (eCap == VC_Square) && (i == uiNumSegments - 1))
		{
			sEnd.Init(sEnd.x + asDirections[i].x * fRadius, sEnd.y + asDirections[i].y * fRadius);
		}
		asCorners[0].Init(sStart.x - sNormal.x, sStart.y - sNormal.y);
		asCorners[1].Init(sEnd.x - sNormal.x, sEnd.y - sNormal.y);
		asCorners[2].Init(sEnd.x + sNormal.x, sEnd.y + sNormal.y);
		asCorners[3].Init(sStart.x + sNormal.x, sStart.y + sNormal.y);
		AddVectorContour(pcPath, asCorners, 4);
	}

	for (i = 0; i < uiNumUnique; i++)
	{
		if (bClosed)
		{
			AddVectorJoin(pcPath, &asUnique[i], &asDirections[(i + uiNumSegments - 1) % uiNumSegments], &asDirections[i], fRadius, eJoin);
		}
		else if ((i > 0) && (i < uiNumUnique - 1))
		{
			AddVectorJoin(pcPath, &asUnique[i], &asDirections[i - 1], &asDirections[i], fRadius, eJoin);
		}
	}

	if (!bClosed && (eCap == VC_Round))
	{
		sBackwards.Init(-asDirections[0].x, -asDirections[0].y);
		AddVectorRoundCap(pcPath, &asUnique[0], &sBackwards, fRadius);
		AddVectorRoundCap(pcPath, &asUnique[uiNumUnique - 1], &asDirections[uiNumSegments - 1], fRadius);
	}
	free(asUnique);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddVectorArcStroke(CVectorPath* pcPath, SFloat64Vec2* psStart, SFloat64Vec2* psEnd, SFloat64Vec2* psCenter, bool bClockwise, float64 fRadius)
{
	float64			fArcRadius;
	float64			fEndRadius;
	SFloat64Vec2	sStartRadial;
	SFloat64Vec2	sEndRadial;
	SFloat64Vec2	sOuterStart;
	SFloat64Vec2	sOuterEnd;
	SFloat64Vec2	sInnerStart;
	SFloat64Vec2	sInnerEnd;
	SFloat64Vec2	sEndCap;
	float64			fInner;

	if (fRadius <= 0)
	{
		return;
	}

	fArcRadius = hypot(psStart->x - psCenter->x, psStart->y - psCenter->y);
	if (fArcRadius == 0)
	{
		pcPath->AddCircle(psStart, fRadius, false);
		return;
	}

	if ((psStart->x == psEnd->x) && (psStart->y == psEnd->y))
	{
		//A full circle is a ring; the inner circle winds the other way.
		pcPath->AddCircle(psCenter, fArcRadius + fRadius, false);
		if (fArcRadius > fRadius)
		{
			pcPath->AddCircle(psCenter, fArcRadius - fRadius, true);
		}
		return;
	}

	//The end is put on the start radius; the specification allows them to differ slightly.
	fEndRadius = hypot(psEnd->x - psCenter->x, psEnd->y - psCenter->y);
	sStartRadial.Init((psStart->x - psCenter->x) / fArcRadius, (psStart->y - psCenter->y) / fArcRadius);
	if (fEndRadius == 0)
	{
		sEndRadial = sStartRadial;
	}
	else
	{
		sEndRadial.Init((psEnd->x - psCenter->x) / fEndRadius, (psEnd->y - psCenter->y) / fEndRadius);
	}

	sOuterStart.Init(psCenter->x + sStartRadial.x * (fArcRadius + fRadius), psCenter->y + sStartRadial.y * (fArcRadius + fRadius));
	sOuterEnd.Init(psCenter->x + sEndRadial.x * (fArcRadius + fRadius), psCenter->y + sEndRadial.y * (fArcRadius + fRadius));
	sEndCap.Init(psCenter->x + sEndRadial.x * fArcRadius, psCenter->y + sEndRadial.y * fArcRadius);

	fInner = fArcRadius - fRadius;
	if (fInner > 0)
	{
		//Outer arc, the end cap, the inner arc back and the start cap; all turning the same way.
		sInnerStart.Init(psCenter->x + sStartRadial.x * fInner, psCenter->y + sStartRadial.y * fInner);
		sInnerEnd.Init(psCenter->x + sEndRadial.x * fInner, psCenter->y + sEndRadial.y * fInner);
		pcPath->MoveTo(&sOuterStart);
		pcPath->ArcTo(&sOuterEnd, psCenter, bClockwise);
		pcPath->ArcTo(&sInnerEnd, &sEndCap, bClockwise);
		pcPath->ArcTo(&sInnerStart, psCenter, !bClockwise);
		pcPath->ArcTo(&sOuterStart, psStart, bClockwise);
	}
	else
	{
		//The stroke is wider than the arc radius; a sector to the center and the two caps, all winding the same way.
		pcPath->MoveTo(&sOuterStart);
		pcPath->ArcTo(&sOuterEnd, psCenter, bClockwise);
		pcPath->LineTo(psCenter);
		pcPath->LineTo(&sOuterStart);
		pcPath->AddCircle(psStart, fRadius, bClockwise);
		pcPath->AddCircle(&sEndCap, fRadius, bClockwise);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddVectorObround(CVectorPath* pcPath, float64 fWidth, float64 fHeight)
{
	SFloat64Vec2	sCenter;
	SFloat64Vec2	sPoint;
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;
	float64			fRadius;

	if (fWidth == fHeight)
	{
		sCenter.Init(0, 0);
		pcPath->AddCircle(&sCenter, fWidth / 2, false);
		return;
	}

	//A stadium along the longer side.
	if (fWidth > fHeight)
	{
		fRadius = fHeight / 2;
		sStart.Init(-(fWidth - fHeight) / 2, 0);
		sEnd.Init((fWidth - fHeight) / 2, 0);
	}
	else
	{
		fRadius = fWidth / 2;
		sStart.Init(0, -(fHeight - fWidth) / 2);
		sEnd.Init(0, (fHeight - fWidth) / 2);
	}
	AddVectorStroke(pcPath, &sStart, &sEnd, fRadius);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddVectorRegularPolygon(CVectorPath* pcPath, SFloat64Vec2* psCenter, float64 fDiameter, size iVertices, float64 fRotation, float64 fPrimitiveRotation)
{
	SFloat64Vec2	asPoints[12];
	size			i;

	//The first vertex is on the positive X axis through the center, then the polygon is rotated about its center
	//and, for a macro primitive, the whole primitive about the macro origin.
	for (i = 0; i < iVertices; i++)
	{
		asPoints[i].Init(fDiameter / 2, 0);
		RotateVectorPoint(&asPoints[i], fRotation + 360.0 * i / iVertices);
		asPoints[i].x += psCenter->x;
		asPoints[i].y += psCenter->y;
		RotateVectorPoint(&asPoints[i], fPrimitiveRotation);
	}
	pcPath->AddPolygon(asPoints, iVertices, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddVectorRectangle(CVectorPath* pcPath, SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum)
{
	SFloat64Vec2	asPoints[4];

	asPoints[0].Init(psMinimum->x, psMinimum->y);
	asPoints[1].Init(psMaximum->x, psMinimum->y);
	asPoints[2].Init(psMaximum->x, psMaximum->y);
	asPoints[3].Init(psMinimum->x, psMaximum->y);
	pcPath->AddPolygon(asPoints, 4, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// A rectangle with quarter circle corners.  The radius is limited to half
// the shorter side, which makes an obround.
//
//////////////////////////////////////////////////////////////////////////
void AddVectorRoundedRectangle(CVectorPath* pcPath, SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum, float64 fRadius)
{
	AddVectorRoundedRectangle(pcPath, psMinimum, psMaximum, fRadius, fRadius);
}


//////////////////////////////////////////////////////////////////////////
//
// A rectangle whose two corners at the minimum y are quarter circles
// fMinimumYRadius round and whose two at the maximum y are fMaximumYRadius
// round.  Each radius is limited to half the width, and both together to
// the height, keeping their proportion.
//
//////////////////////////////////////////////////////////////////////////
void AddVectorRoundedRectangle(CVectorPath* pcPath, SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum, float64 fMinimumYRadius, float64 fMaximumYRadius)
{
	float64			fHalfWidth;
	float64			fHeight;
	float64			fMinimum;
	float64			fMaximum;
	SFloat64Vec2	sPoint;
	SFloat64Vec2	sCenter;

	fHalfWidth = (psMaximum->x - psMinimum->x) / 2;
	fHeight = psMaximum->y - psMinimum->y;
	fMinimum = (fMinimumYRadius > fHalfWidth) ? fHalfWidth : fMinimumYRadius;
	fMaximum = (fMaximumYRadius > fHalfWidth) ? fHalfWidth : fMaximumYRadius;
	if (fMinimum < 0)
	{
		fMinimum = 0;
	}
	if (fMaximum < 0)
	{
		fMaximum = 0;
	}
	if (fMinimum + fMaximum > fHeight)
	{
		fMinimum = fMinimum * fHeight / (fMinimum + fMaximum);
		fMaximum = fHeight - fMinimum;
	}
	if ((fMinimum <= 0) && (fMaximum <= 0))
	{
		AddVectorRectangle(pcPath, psMinimum, psMaximum);
		return;
	}

	//A corner with no radius is where the edges before and after it meet.
	sPoint.Init(psMinimum->x + fMinimum, psMinimum->y);
	pcPath->MoveTo(&sPoint);
	sPoint.Init(psMaximum->x - fMinimum, psMinimum->y);
	pcPath->LineTo(&sPoint);
	if (fMinimum > 0)
	{
		sCenter.Init(psMaximum->x - fMinimum, psMinimum->y + fMinimum);
		sPoint.Init(psMaximum->x, psMinimum->y + fMinimum);
		pcPath->ArcTo(&sPoint, &sCenter, false);
	}
	sPoint.Init(psMaximum->x, psMaximum->y - fMaximum);
	pcPath->LineTo(&sPoint);
	if (fMaximum > 0)
	{
		sCenter.Init(psMaximum->x - fMaximum, psMaximum->y - fMaximum);
		sPoint.Init(psMaximum->x - fMaximum, psMaximum->y);
		pcPath->ArcTo(&sPoint, &sCenter, false);
	}
	sPoint.Init(psMinimum->x + fMaximum, psMaximum->y);
	pcPath->LineTo(&sPoint);
	if (fMaximum > 0)
	{
		sCenter.Init(psMinimum->x + fMaximum, psMaximum->y - fMaximum);
		sPoint.Init(psMinimum->x, psMaximum->y - fMaximum);
		pcPath->ArcTo(&sPoint, &sCenter, false);
	}
	sPoint.Init(psMinimum->x, psMinimum->y + fMinimum);
	pcPath->LineTo(&sPoint);
	if (fMinimum > 0)
	{
		sCenter.Init(psMinimum->x + fMinimum, psMinimum->y + fMinimum);
		sPoint.Init(psMinimum->x + fMinimum, psMinimum->y);
		pcPath->ArcTo(&sPoint, &sCenter, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// The part of a circle counterclockwise from the start angle to the end
// angle, a pie slice.  An end 360 or more past the start is the whole
// circle.
//
//////////////////////////////////////////////////////////////////////////
void AddVectorSector(CVectorPath* pcPath, SFloat64Vec2* psCenter, float64 fRadius, float64 fStartAngle, float64 fEndAngle)
{
	SFloat64Vec2	sStart;
	SFloat64Vec2	sEnd;

	if (fRadius <= 0)
	{
		return;
	}
	if (fEndAngle - fStartAngle >= 360)
	{
		pcPath->AddCircle(psCenter, fRadius, false);
		return;
	}

	sStart.Init(fRadius, 0);
	RotateVectorPoint(&sStart, fStartAngle);
	sStart.x += psCenter->x;
	sStart.y += psCenter->y;
	sEnd.Init(fRadius, 0);
	RotateVectorPoint(&sEnd, fEndAngle);
	sEnd.x += psCenter->x;
	sEnd.y += psCenter->y;

	pcPath->MoveTo(psCenter);
	pcPath->LineTo(&sStart);
	pcPath->ArcTo(&sEnd, psCenter, false);
	pcPath->LineTo(psCenter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// The part of a ring between two radii counterclockwise from the start
// angle to the end angle; its ends are straight.  An end 360 or more past
// the start is the whole ring.  No inner radius is a sector.
//
//////////////////////////////////////////////////////////////////////////
void AddVectorRing(CVectorPath* pcPath, SFloat64Vec2* psCenter, float64 fOuterRadius, float64 fInnerRadius, float64 fStartAngle, float64 fEndAngle)
{
	SFloat64Vec2	sOuterStart;
	SFloat64Vec2	sOuterEnd;
	SFloat64Vec2	sInnerStart;
	SFloat64Vec2	sInnerEnd;

	if (fInnerRadius <= 0)
	{
		AddVectorSector(pcPath, psCenter, fOuterRadius, fStartAngle, fEndAngle);
		return;
	}
	if (fOuterRadius <= fInnerRadius)
	{
		return;
	}
	if (fEndAngle - fStartAngle >= 360)
	{
		pcPath->AddCircle(psCenter, fOuterRadius, false);
		pcPath->AddCircle(psCenter, fInnerRadius, true);
		return;
	}

	sOuterStart.Init(fOuterRadius, 0);
	RotateVectorPoint(&sOuterStart, fStartAngle);
	sOuterEnd.Init(fOuterRadius, 0);
	RotateVectorPoint(&sOuterEnd, fEndAngle);
	sInnerStart.Init(fInnerRadius, 0);
	RotateVectorPoint(&sInnerStart, fStartAngle);
	sInnerEnd.Init(fInnerRadius, 0);
	RotateVectorPoint(&sInnerEnd, fEndAngle);
	sOuterStart.x += psCenter->x;
	sOuterStart.y += psCenter->y;
	sOuterEnd.x += psCenter->x;
	sOuterEnd.y += psCenter->y;
	sInnerStart.x += psCenter->x;
	sInnerStart.y += psCenter->y;
	sInnerEnd.x += psCenter->x;
	sInnerEnd.y += psCenter->y;

	pcPath->MoveTo(&sOuterStart);
	pcPath->ArcTo(&sOuterEnd, psCenter, false);
	pcPath->LineTo(&sInnerEnd);
	pcPath->ArcTo(&sInnerStart, psCenter, true);
	pcPath->LineTo(&sOuterStart);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void VectorLevelCubic(SFloat64Vec2* psStart, SFloat64Vec2* psEnd, float64 fReach, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2)
{
	psControl1->Init(psStart->x + fReach, psStart->y);
	psControl2->Init(psEnd->x - fReach, psEnd->y);
}


//////////////////////////////////////////////////////////////////////////
//
// The point fAlong the cubic Bezier, by its Bernstein weights.
//
//////////////////////////////////////////////////////////////////////////
void VectorCubicPoint(SFloat64Vec2* psDest, SFloat64Vec2* psStart, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2, SFloat64Vec2* psEnd, float64 fAlong)
{
	float64		fLeft;
	float64		fStart;
	float64		fControl1;
	float64		fControl2;
	float64		fEnd;

	fLeft = 1.0 - fAlong;
	fStart = fLeft * fLeft * fLeft;
	fControl1 = 3.0 * fLeft * fLeft * fAlong;
	fControl2 = 3.0 * fLeft * fAlong * fAlong;
	fEnd = fAlong * fAlong * fAlong;
	psDest->Init(fStart * psStart->x + fControl1 * psControl1->x + fControl2 * psControl2->x + fEnd * psEnd->x, fStart * psStart->y + fControl1 * psControl1->y + fControl2 * psControl2->y + fEnd * psEnd->y);
}



//////////////////////////////////////////////////////////////////////////
//
// The points after psStart of straight edges along a cubic Bezier curve
// no further than fTolerance from it, appended to pasPoints; the last is
// psEnd exactly.  How many edges is Wang's formula: the square root of
// 3/4 of the larger second difference of the control points over the
// tolerance, at least one and at most VECTOR_PATH_MAX_CUBIC_LINES.  The
// tolerance is in the points' units.
//
//////////////////////////////////////////////////////////////////////////
void FlattenVectorCubic(SFloat64Vec2* psStart, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2, SFloat64Vec2* psEnd, float64 fTolerance, CArrayTemplate<SFloat64Vec2>* pasPoints)
{
	float64		fX;
	float64		fY;
	float64		fDifference1;
	float64		fDifference2;
	size		uiLines;
	size		i;

	fX = psStart->x - 2 * psControl1->x + psControl2->x;
	fY = psStart->y - 2 * psControl1->y + psControl2->y;
	fDifference1 = sqrt(fX * fX + fY * fY);
	fX = psControl1->x - 2 * psControl2->x + psEnd->x;
	fY = psControl1->y - 2 * psControl2->y + psEnd->y;
	fDifference2 = sqrt(fX * fX + fY * fY);
	uiLines = (size)ceil(sqrt(0.75 * ((fDifference1 > fDifference2) ? fDifference1 : fDifference2) / fTolerance));
	if (uiLines < 1)
	{
		uiLines = 1;
	}
	else if (uiLines > VECTOR_PATH_MAX_CUBIC_LINES)
	{
		uiLines = VECTOR_PATH_MAX_CUBIC_LINES;
	}

	for (i = 1; i < uiLines; i++)
	{
		VectorCubicPoint(pasPoints->Add(), psStart, psControl1, psControl2, psEnd, (float64)i / (float64)uiLines);
	}
	*pasPoints->Add() = *psEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The points from the start angle to the end, both included, appended to
// pasPoints.  Enough edges that none strays more than fTolerance from the
// circle of the larger radius (each spans 2 acos(1 - tolerance / radius)),
// at least one and at most VECTOR_ELLIPSE_MAX_SEGMENTS.  A point at angle
// a is the centre plus (x radius cos a, y radius sin a).
//
//////////////////////////////////////////////////////////////////////////
void VectorEllipseArcPoints(SFloat64Vec2* psCentre, float64 fRadiusX, float64 fRadiusY, float64 fStartAngle, float64 fSweep, float64 fTolerance, CArrayTemplate<SFloat64Vec2>* pasPoints)
{
	float64		fRadius;
	float64		fStep;
	float64		fSegments;
	size		uiSegments;
	size		i;
	float64		fAngle;

	fRadius = (fRadiusX > fRadiusY) ? fRadiusX : fRadiusY;
	uiSegments = 1;
	if (fRadius > fTolerance)
	{
		fStep = 2 * acos(1 - fTolerance / fRadius) * 180.0 / N_PI_64;
		fSegments = ceil(fabs(fSweep) / fStep);
		if (fSegments > VECTOR_ELLIPSE_MAX_SEGMENTS)
		{
			uiSegments = VECTOR_ELLIPSE_MAX_SEGMENTS;
		}
		else if (fSegments > 1)
		{
			uiSegments = (size)fSegments;
		}
	}

	for (i = 0; i <= uiSegments; i++)
	{
		fAngle = (fStartAngle + fSweep * (float64)i / (float64)uiSegments) * N_PI_64 / 180.0;
		pasPoints->Add()->Init(psCentre->x + fRadiusX * cos(fAngle), psCentre->y + fRadiusY * sin(fAngle));
	}
}
