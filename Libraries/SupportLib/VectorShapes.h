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
#ifndef __VECTOR_SHAPES_H__
#define __VECTOR_SHAPES_H__
#include "VectorPath.h"


#define VECTOR_ELLIPSE_MAX_SEGMENTS	1024	//The most straight edges VectorEllipseArcPoints makes an arc of.


//A stroke's ends and corners.  A butt cap ends the stroke at its end point; a square one half the width beyond it; a
//round one with a half circle.  A mitred join is sharp to a mitre ten times the half width, then bevelled; a bevelled
//one cuts the corner straight; a round one is an arc.
enum EVectorCap
{
	VC_Butt,
	VC_Square,
	VC_Round
};

enum EVectorJoin
{
	VJ_Mitre,
	VJ_Round,
	VJ_Bevel
};


//Contours added to the current part of a path.  Angles are degrees counterclockwise, y up.  Each shape winds
//counterclockwise unless it says otherwise.
void	RotateVectorPoint(SFloat64Vec2* psPoint, float64 fDegrees);
void	AddVectorStroke(CVectorPath* pcPath, SFloat64Vec2* psStart, SFloat64Vec2* psEnd, float64 fRadius);
void	AddVectorPolylineStroke(CVectorPath* pcPath, SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fRadius, EVectorCap eCap, EVectorJoin eJoin);
void	AddVectorArcStroke(CVectorPath* pcPath, SFloat64Vec2* psStart, SFloat64Vec2* psEnd, SFloat64Vec2* psCenter, bool bClockwise, float64 fRadius);
void	AddVectorObround(CVectorPath* pcPath, float64 fWidth, float64 fHeight);
void	AddVectorRegularPolygon(CVectorPath* pcPath, SFloat64Vec2* psCenter, float64 fDiameter, size iVertices, float64 fRotation, float64 fPrimitiveRotation);
void	AddVectorRectangle(CVectorPath* pcPath, SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum);
void	AddVectorRoundedRectangle(CVectorPath* pcPath, SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum, float64 fRadius);
void	AddVectorRoundedRectangle(CVectorPath* pcPath, SFloat64Vec2* psMinimum, SFloat64Vec2* psMaximum, float64 fMinimumYRadius, float64 fMaximumYRadius);
void	AddVectorSector(CVectorPath* pcPath, SFloat64Vec2* psCenter, float64 fRadius, float64 fStartAngle, float64 fEndAngle);
void	AddVectorRing(CVectorPath* pcPath, SFloat64Vec2* psCenter, float64 fOuterRadius, float64 fInnerRadius, float64 fStartAngle, float64 fEndAngle);

//A level cubic: a cubic Bezier from psStart to psEnd that leaves and arrives along x, its controls fReach along x from
//its ends (towards +x from the start and back towards -x from the end; a negative reach is the other way, for a curve
//drawn right to left).  It's the S a diff view's blocks and a node editor's links are drawn with.
void	VectorLevelCubic(SFloat64Vec2* psStart, SFloat64Vec2* psEnd, float64 fReach, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2);
void	FlattenVectorCubic(SFloat64Vec2* psStart, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2, SFloat64Vec2* psEnd, float64 fTolerance, CArrayTemplate<SFloat64Vec2>* pasPoints);

//An arc of an ellipse (radii along x and y, not turned) as points along it, the edges between them no further from it
//than fTolerance (in the radii's units), its ends exact.  Angles are degrees counterclockwise, y up, as above; a
//negative sweep goes clockwise.  A circular arc in a path is CVectorPath::ArcTo: this is for ellipses, which paths
//can't hold.
void	VectorEllipseArcPoints(SFloat64Vec2* psCentre, float64 fRadiusX, float64 fRadiusY, float64 fStartAngle, float64 fSweep, float64 fTolerance, CArrayTemplate<SFloat64Vec2>* pasPoints);
void	VectorCubicPoint(SFloat64Vec2* psDest, SFloat64Vec2* psStart, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2, SFloat64Vec2* psEnd, float64 fAlong);  //fAlong 0 at the start to 1 at the end.


#endif // __VECTOR_SHAPES_H__

