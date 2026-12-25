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
#include "VectorPath.h"
#include "VectorShapes.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::Init(void)
{
	masSegments.Init();
	msMinimum.Init(0, 0);
	msMaximum.Init(0, 0);
	mbBounds = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::Init(CVectorPath* pcSource)
{
	size	i;
	size	uiNumSegments;

	Init();
	uiNumSegments = pcSource->masSegments.NumElements();
	for (i = 0; i < uiNumSegments; i++)
	{
		*masSegments.Add() = *pcSource->masSegments.Get(i);
	}
	msMinimum = pcSource->msMinimum;
	msMaximum = pcSource->msMaximum;
	mbBounds = pcSource->mbBounds;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::Kill(void)
{
	masSegments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::BeginPart(bool bExposure)
{
	SVectorSegment*	psSegment;

	psSegment = masSegments.Add();
	psSegment->eType = VS_Part;
	psSegment->bExposure = bExposure;
	psSegment->bClockwise = false;
	psSegment->sPoint.Init(0, 0);
	psSegment->sCenter.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::MoveTo(SFloat64Vec2* psPoint)
{
	SVectorSegment*	psSegment;

	psSegment = masSegments.Add();
	psSegment->eType = VS_Move;
	psSegment->bExposure = true;
	psSegment->bClockwise = false;
	psSegment->sPoint = *psPoint;
	psSegment->sCenter.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::LineTo(SFloat64Vec2* psPoint)
{
	SVectorSegment*	psSegment;

	psSegment = masSegments.Add();
	psSegment->eType = VS_Line;
	psSegment->bExposure = true;
	psSegment->bClockwise = false;
	psSegment->sPoint = *psPoint;
	psSegment->sCenter.Init(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A cubic Bezier curve from the last point to psPoint pulled towards
// psControl1 and psControl2, added as straight edges no further than
// fTolerance from the curve (FlattenVectorCubic's).  The tolerance is in
// the path's units, not pixels.  With no last point it is a move to
// psPoint.
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::CubicTo(SFloat64Vec2* psControl1, SFloat64Vec2* psControl2, SFloat64Vec2* psPoint, float64 fTolerance)
{
	SFloat64Vec2					sStart;
	CArrayTemplate<SFloat64Vec2>	asPoints;
	size							i;

	if (masSegments.NumElements() == 0)
	{
		MoveTo(psPoint);
		return;
	}
	sStart = masSegments.Get(masSegments.NumElements() - 1)->sPoint;

	asPoints.Init();
	FlattenVectorCubic(&sStart, psControl1, psControl2, psPoint, fTolerance, &asPoints);
	for (i = 0; i < asPoints.NumElements(); i++)
	{
		LineTo(asPoints.Get(i));
	}
	asPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::ArcTo(SFloat64Vec2* psPoint, SFloat64Vec2* psCenter, bool bClockwise)
{
	SVectorSegment*	psSegment;

	psSegment = masSegments.Add();
	psSegment->eType = VS_Arc;
	psSegment->bExposure = true;
	psSegment->bClockwise = bClockwise;
	psSegment->sPoint = *psPoint;
	psSegment->sCenter = *psCenter;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::AddCircle(SFloat64Vec2* psCenter, float64 fRadius, bool bClockwise)
{
	SFloat64Vec2	sStart;

	sStart.Init(psCenter->x + fRadius, psCenter->y);
	MoveTo(&sStart);
	ArcTo(&sStart, psCenter, bClockwise);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::AddPolygon(SFloat64Vec2* asPoints, size uiNumPoints, bool bReverse)
{
	size	i;

	if (uiNumPoints == 0)
	{
		return;
	}
	if (!bReverse)
	{
		MoveTo(&asPoints[0]);
		for (i = 1; i < uiNumPoints; i++)
		{
			LineTo(&asPoints[i]);
		}
		LineTo(&asPoints[0]);
	}
	else
	{
		MoveTo(&asPoints[uiNumPoints - 1]);
		for (i = uiNumPoints - 1; i > 0; i--)
		{
			LineTo(&asPoints[i - 1]);
		}
		LineTo(&asPoints[uiNumPoints - 1]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::Transform(bool bMirrorX, bool bMirrorY, float64 fRotation, float64 fScale, SFloat64Vec2* psTranslation)
{
	size					i;
	size					uiNumSegments;
	SVectorSegment*			psSegment;
	bool					bFlip;

	//Mirroring in one axis turns clockwise into counterclockwise.
	bFlip = bMirrorX != bMirrorY;
	uiNumSegments = masSegments.NumElements();
	for (i = 0; i < uiNumSegments; i++)
	{
		psSegment = masSegments.Get(i);
		if (psSegment->eType != VS_Part)
		{
			psSegment->sPoint.Transform(bMirrorX, bMirrorY, fRotation, fScale, psTranslation);
		}
		if (psSegment->eType == VS_Arc)
		{
			psSegment->sCenter.Transform(bMirrorX, bMirrorY, fRotation, fScale, psTranslation);
			if (bFlip)
			{
				psSegment->bClockwise = !psSegment->bClockwise;
			}
		}
	}
	CalculateBounds();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void IncludeVectorPoint(SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum, bool* pbBounds, float64 x, float64 y)
{
	SFloat64Vec2	sPoint;

	sPoint.Init(x, y);
	if (!*pbBounds)
	{
		*psMinimum = sPoint;
		*psMaximum = sPoint;
		*pbBounds = true;
		return;
	}
	Float64Vec2Minimize(psMinimum, psMinimum, &sPoint);
	Float64Vec2Maximize(psMaximum, psMaximum, &sPoint);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the arc from psFrom counterclockwise to psTo, both from its
// centre, passes the x axis to the right (an end on it does).  Which side
// of each other they are says so, without their angles.
//
//////////////////////////////////////////////////////////////////////////
static bool VectorArcPassesRight(SFloat64Vec2* psFrom, SFloat64Vec2* psTo)
{
	float64	fCross;
	bool	bAxisFar;
	bool	bEndFar;

	//The start is on it, or the ends are the same: a full circle.
	if (((psFrom->y == 0) && (psFrom->x > 0)) || ((psFrom->x == psTo->x) && (psFrom->y == psTo->y)))
	{
		return true;
	}

	//Far is half a turn or more from the start.  An end in the start's direction is a whole turn from it.
	fCross = psFrom->x * psTo->y - psFrom->y * psTo->x;
	if ((fCross == 0) && (psFrom->x * psTo->x + psFrom->y * psTo->y > 0))
	{
		return true;
	}
	bEndFar = fCross <= 0;
	bAxisFar = psFrom->y >= 0;
	if (bAxisFar != bEndFar)
	{
		return bEndFar;
	}
	return psTo->y >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An arc reaches past its ends only where it passes straight right, up,
// left or down of its centre, a radius from it.
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::IncludeArcBounds(SFloat64Vec2* psStart, SVectorSegment* psSegment)
{
	SFloat64Vec2	sFrom;
	SFloat64Vec2	sTo;
	SFloat64Vec2	sCenter;
	float64			fRadius;
	float64			fTurned;
	uint			iQuarter;
	bool			bPasses;

	sCenter = psSegment->sCenter;
	sFrom.Init(psStart->x - sCenter.x, psStart->y - sCenter.y);
	sTo.Init(psSegment->sPoint.x - sCenter.x, psSegment->sPoint.y - sCenter.y);
	fRadius = hypot(sFrom.x, sFrom.y);
	for (iQuarter = 0; iQuarter < 4; iQuarter++)
	{
		bPasses = psSegment->bClockwise ? VectorArcPassesRight(&sTo, &sFrom) : VectorArcPassesRight(&sFrom, &sTo);
		if (bPasses)
		{
			switch (iQuarter)
			{
			case 0: IncludeVectorPoint(&msMinimum, &msMaximum, &mbBounds, sCenter.x + fRadius, sCenter.y);	break;
			case 1: IncludeVectorPoint(&msMinimum, &msMaximum, &mbBounds, sCenter.x, sCenter.y + fRadius);	break;
			case 2: IncludeVectorPoint(&msMinimum, &msMaximum, &mbBounds, sCenter.x - fRadius, sCenter.y);	break;
			default: IncludeVectorPoint(&msMinimum, &msMaximum, &mbBounds, sCenter.x, sCenter.y - fRadius);	break;
			}
		}

		//A quarter turn clockwise brings the next axis to the right.
		fTurned = sFrom.x;
		sFrom.Init(sFrom.y, -fTurned);
		fTurned = sTo.x;
		sTo.Init(sTo.y, -fTurned);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVectorPath::CalculateBounds(void)
{
	size					i;
	size					uiNumSegments;
	SVectorSegment*			psSegment;
	SFloat64Vec2			sCurrent;

	mbBounds = false;
	sCurrent.Init(0, 0);
	uiNumSegments = masSegments.NumElements();
	for (i = 0; i < uiNumSegments; i++)
	{
		psSegment = masSegments.Get(i);
		if (psSegment->eType == VS_Part)
		{
			continue;
		}

		IncludeVectorPoint(&msMinimum, &msMaximum, &mbBounds, psSegment->sPoint.x, psSegment->sPoint.y);
		if (psSegment->eType == VS_Arc)
		{
			IncludeArcBounds(&sCurrent, psSegment);
		}
		sCurrent = psSegment->sPoint;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVectorPath::NumSegments(void) const
{
	return masSegments.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SVectorSegment* CVectorPath::GetSegment(size uiIndex)
{
	return masSegments.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVectorPath::HasBounds(void) const
{
	return mbBounds;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* CVectorPath::GetMinimum(void)
{
	return &msMinimum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* CVectorPath::GetMaximum(void)
{
	return &msMaximum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVectorPath::HasExposureOff(void)
{
	size	i;
	size	uiNumSegments;

	uiNumSegments = masSegments.NumElements();
	for (i = 0; i < uiNumSegments; i++)
	{
		if ((masSegments.Get(i)->eType == VS_Part) && !masSegments.Get(i)->bExposure)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CVectorPath::Area(void)
{
	size					i;
	size					uiNumSegments;
	SVectorSegment*			psSegment;
	SFloat64Vec2			sCurrent;
	float64					fArea;
	float64					fRadius;
	float64					fSweep;
	float64					fSegment;

	//The signed area of all the contours (shoelace), counterclockwise positive.  An arc adds the circular segment between
	//its chord and the arc.  Overlapping parts and exposure are not taken into account.
	fArea = 0;
	sCurrent.Init(0, 0);
	uiNumSegments = masSegments.NumElements();
	for (i = 0; i < uiNumSegments; i++)
	{
		psSegment = masSegments.Get(i);
		if ((psSegment->eType == VS_Line) || (psSegment->eType == VS_Arc))
		{
			fArea += (sCurrent.x * psSegment->sPoint.y - psSegment->sPoint.x * sCurrent.y) / 2;
		}
		if (psSegment->eType == VS_Arc)
		{
			fRadius = hypot(sCurrent.x - psSegment->sCenter.x, sCurrent.y - psSegment->sCenter.y);
			fSweep = Float64Vec2ArcSweep(&sCurrent, &psSegment->sPoint, &psSegment->sCenter, psSegment->bClockwise);
			fSegment = fRadius * fRadius * (fSweep - sin(fSweep)) / 2;
			fArea += psSegment->bClockwise ? -fSegment : fSegment;
		}
		if (psSegment->eType != VS_Part)
		{
			sCurrent = psSegment->sPoint;
		}
	}
	return fArea;
}

