#include <math.h>
#include "BaseLib/Numbers.h"
#include "SupportLib/VectorPath.h"
#include "SupportLib/VectorRasteriser.h"
#include "SupportLib/VectorShapes.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The point at fT along a cubic Bezier curve.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2 TestCubicPoint(SFloat64Vec2* psStart, SFloat64Vec2* psControl1, SFloat64Vec2* psControl2, SFloat64Vec2* psEnd, float64 fT)
{
	SFloat64Vec2	sPoint;
	float64			fU;

	fU = 1 - fT;
	sPoint.x = fU * fU * fU * psStart->x + 3 * fU * fU * fT * psControl1->x + 3 * fU * fT * fT * psControl2->x + fT * fT * fT * psEnd->x;
	sPoint.y = fU * fU * fU * psStart->y + 3 * fU * fU * fT * psControl1->y + 3 * fU * fT * fT * psControl2->y + fT * fT * fT * psEnd->y;
	return sPoint;
}


//////////////////////////////////////////////////////////////////////////
//
// A cubic is straight edges on its curve, as many as Wang's formula says,
// each no further from the curve than the tolerance.  A straight cubic is
// one edge, and one with nothing before it is a move.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathCubic(void)
{
	CVectorPath		cPath;
	SFloat64Vec2	sStart;
	SFloat64Vec2	sControl1;
	SFloat64Vec2	sControl2;
	SFloat64Vec2	sEnd;
	SFloat64Vec2	sCurve;
	SFloat64Vec2*	psFrom;
	SFloat64Vec2*	psTo;
	float64			fDistance;
	float64			fFurthest;
	size			i;
	size			uiLines;

	//An arch: the larger second difference is 100 * sqrt(2), so sqrt(0.75 * 141.42 / 0.1) = 32.6 rounds up to 33 edges.
	sStart.Init(0, 0);
	sControl1.Init(0, 100);
	sControl2.Init(100, 100);
	sEnd.Init(100, 0);
	cPath.Init();
	cPath.MoveTo(&sStart);
	cPath.CubicTo(&sControl1, &sControl2, &sEnd);
	uiLines = cPath.NumSegments() - 1;
	AssertSize(33, uiLines);
	AssertInt(VS_Line, cPath.GetSegment(1)->eType);
	AssertDouble(100, cPath.GetSegment(33)->sPoint.x, 9);
	AssertDouble(0, cPath.GetSegment(33)->sPoint.y, 9);

	//Each corner is on the curve and each edge's middle is within the tolerance of the curve's middle between them.
	fFurthest = 0;
	for (i = 1; i <= uiLines; i++)
	{
		psFrom = &cPath.GetSegment(i - 1)->sPoint;
		psTo = &cPath.GetSegment(i)->sPoint;
		sCurve = TestCubicPoint(&sStart, &sControl1, &sControl2, &sEnd, (float64)i / uiLines);
		AssertDouble(sCurve.x, psTo->x, 9);
		AssertDouble(sCurve.y, psTo->y, 9);
		sCurve = TestCubicPoint(&sStart, &sControl1, &sControl2, &sEnd, (i - 0.5) / uiLines);
		fDistance = sqrt(((psFrom->x + psTo->x) / 2 - sCurve.x) * ((psFrom->x + psTo->x) / 2 - sCurve.x) + ((psFrom->y + psTo->y) / 2 - sCurve.y) * ((psFrom->y + psTo->y) / 2 - sCurve.y));
		if (fDistance > fFurthest)
		{
			fFurthest = fDistance;
		}
	}
	AssertTrue(fFurthest <= VECTOR_PATH_CUBIC_TOLERANCE);
	AssertTrue(fFurthest > 0);

	//A looser tolerance needs fewer edges: sqrt(0.75 * 141.42 / 1) = 10.3, 11.
	cPath.Kill();
	cPath.Init();
	cPath.MoveTo(&sStart);
	cPath.CubicTo(&sControl1, &sControl2, &sEnd, 1);
	AssertSize(12, cPath.NumSegments());

	//Controls a third and two thirds along the line make a straight edge.  (Elsewhere on the line the curve is straight
	//but goes along it unevenly, and the formula still asks for edges.)
	cPath.Kill();
	cPath.Init();
	cPath.MoveTo(&sStart);
	sControl1.Init(100.0 / 3, 0);
	sControl2.Init(200.0 / 3, 0);
	cPath.CubicTo(&sControl1, &sControl2, &sEnd);
	AssertSize(2, cPath.NumSegments());
	cPath.Kill();

	//Nothing before it: a move.
	cPath.Init();
	cPath.CubicTo(&sControl1, &sControl2, &sEnd);
	AssertSize(1, cPath.NumSegments());
	AssertInt(VS_Move, cPath.GetSegment(0)->eType);
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// FlattenVectorCubic gives the points CubicTo adds, appended after what
// the array holds, the last the end exactly.  Its tolerance is in the
// points' units: the arch ten times bigger with ten times the tolerance
// is as many edges.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathFlattenCubic(void)
{
	CVectorPath						cPath;
	CArrayTemplate<SFloat64Vec2>	asPoints;
	SFloat64Vec2					sStart;
	SFloat64Vec2					sControl1;
	SFloat64Vec2					sControl2;
	SFloat64Vec2					sEnd;
	size							i;

	sStart.Init(0, 0);
	sControl1.Init(0, 100);
	sControl2.Init(100, 100);
	sEnd.Init(100.3, 0.7);
	cPath.Init();
	cPath.MoveTo(&sStart);
	cPath.CubicTo(&sControl1, &sControl2, &sEnd);

	asPoints.Init();
	asPoints.Add()->Init(-1, -1);
	FlattenVectorCubic(&sStart, &sControl1, &sControl2, &sEnd, VECTOR_PATH_CUBIC_TOLERANCE, &asPoints);
	AssertSize(34, asPoints.NumElements());
	AssertSize(34, cPath.NumSegments());
	AssertDouble(-1, asPoints.Get(0)->x, 9);
	for (i = 1; i < 34; i++)
	{
		AssertDouble(cPath.GetSegment(i)->sPoint.x, asPoints.Get(i)->x, 9);
		AssertDouble(cPath.GetSegment(i)->sPoint.y, asPoints.Get(i)->y, 9);
	}
	AssertTrue(asPoints.Get(33)->x == 100.3);
	AssertTrue(asPoints.Get(33)->y == 0.7);
	cPath.Kill();

	asPoints.ReInit();
	sControl1.Init(0, 1000);
	sControl2.Init(1000, 1000);
	sEnd.Init(1000, 0);
	FlattenVectorCubic(&sStart, &sControl1, &sControl2, &sEnd, VECTOR_PATH_CUBIC_TOLERANCE * 10, &asPoints);
	AssertSize(33, asPoints.NumElements());

	//Straight and even: one edge, the end.
	asPoints.ReInit();
	sControl1.Init(100.0 / 3, 0);
	sControl2.Init(200.0 / 3, 0);
	sEnd.Init(100, 0);
	FlattenVectorCubic(&sStart, &sControl1, &sControl2, &sEnd, VECTOR_PATH_CUBIC_TOLERANCE, &asPoints);
	AssertSize(1, asPoints.NumElements());
	AssertDouble(100, asPoints.Get(0)->x, 9);
	asPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An ellipse's arc as points: as many edges as the larger radius needs
// to stay within the tolerance, every point on the ellipse, every edge's
// middle within the tolerance of it, the ends exact.  A negative sweep
// goes clockwise.  A radius no bigger than the tolerance is one edge; a
// huge one is capped.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathEllipseArc(void)
{
	CArrayTemplate<SFloat64Vec2>	asPoints;
	SFloat64Vec2					sCentre;
	SFloat64Vec2*					psPoint;
	SFloat64Vec2*					psNext;
	float64							fX;
	float64							fY;
	float64							fDistance;
	size							i;

	//The larger radius 100 at 0.1: each edge spans 2 acos(0.999) = 5.125 degrees, so 90 degrees is 18 edges.
	sCentre.Init(10, -20);
	asPoints.Init();
	VectorEllipseArcPoints(&sCentre, 100, 40, 30, 90, 0.1, &asPoints);
	AssertSize(19, asPoints.NumElements());
	//The ends are the arc's start and end angles' points, to the last bits a float64 keeps: not ==, as an optimised build
	//may contract a * b + c (FMA) in one expression and not in the other.
	AssertDouble(10 + 100 * cos(30 * N_PI_64 / 180), asPoints.Get(0)->x, 12);
	AssertDouble(-20 + 40 * sin(30 * N_PI_64 / 180), asPoints.Get(0)->y, 12);
	AssertDouble(10 + 100 * cos(120 * N_PI_64 / 180), asPoints.Get(18)->x, 12);
	AssertDouble(-20 + 40 * sin(120 * N_PI_64 / 180), asPoints.Get(18)->y, 12);
	for (i = 0; i < asPoints.NumElements(); i++)
	{
		psPoint = asPoints.Get(i);
		fX = (psPoint->x - 10) / 100;
		fY = (psPoint->y + 20) / 40;
		AssertDouble(1, fX * fX + fY * fY, 9);
	}
	asPoints.Kill();

	//A circle's edges' middles are within the tolerance inside it.  Clockwise from 90 degrees, down the right side.
	sCentre.Init(0, 0);
	asPoints.Init();
	VectorEllipseArcPoints(&sCentre, 50, 50, 90, -180, 0.1, &asPoints);
	AssertSize(1 + (size)ceil(180 / (2 * acos(1 - 0.1 / 50) * 180 / N_PI_64)), asPoints.NumElements());
	AssertTrue(asPoints.Get(1)->x > 0);
	AssertTrue(asPoints.Get(1)->y < 50);
	for (i = 0; i + 1 < asPoints.NumElements(); i++)
	{
		psPoint = asPoints.Get(i);
		psNext = asPoints.Get(i + 1);
		fDistance = hypot((psPoint->x + psNext->x) / 2, (psPoint->y + psNext->y) / 2);
		AssertTrue(fDistance < 50);
		AssertTrue(fDistance >= 50 - 0.1);
		AssertTrue(psPoint->x >= -1e-9);
	}
	asPoints.Kill();

	asPoints.Init();
	asPoints.Add()->Init(-1, -1);
	VectorEllipseArcPoints(&sCentre, 0.1, 0.05, 0, 360, 0.1, &asPoints);
	AssertSize(3, asPoints.NumElements());
	AssertDouble(0.1, asPoints.Get(1)->x, 9);
	AssertDouble(0.1, asPoints.Get(2)->x, 9);
	asPoints.ReInit();
	VectorEllipseArcPoints(&sCentre, 1e9, 1e9, 0, 360, 0.1, &asPoints);
	AssertSize(VECTOR_ELLIPSE_MAX_SEGMENTS + 1, asPoints.NumElements());
	asPoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A quarter circle drawn as a cubic (controls 0.5523 of the radius along
// the tangents) has nearly the quarter circle's area, a little less as
// its straight edges cut inside the curve.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathCubicArea(void)
{
	CVectorPath		cPath;
	SFloat64Vec2	sPoint;
	SFloat64Vec2	sControl1;
	SFloat64Vec2	sControl2;
	float64			fArea;

	cPath.Init();
	sPoint.Init(0, 0);
	cPath.MoveTo(&sPoint);
	sPoint.Init(100, 0);
	cPath.LineTo(&sPoint);
	sControl1.Init(100, 55.228475);
	sControl2.Init(55.228475, 100);
	sPoint.Init(0, 100);
	cPath.CubicTo(&sControl1, &sControl2, &sPoint);
	fArea = cPath.Area();
	//The edges cut inside the curve by no more than the tolerance along its 157 or so length: under 16 short.
	AssertTrue(fArea < N_PI_64 * 10000 / 4);
	AssertTrue(fArea > N_PI_64 * 10000 / 4 - 157 * VECTOR_PATH_CUBIC_TOLERANCE);
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The area a stroke covers in pixels: its coverage rasterised, y down, one
// pixel a unit, added up.  Where its pieces overlap a pixel is covered
// once.
//
//////////////////////////////////////////////////////////////////////////
float64 StrokeCoverageArea(SFloat64Vec2* asPoints, size uiNumPoints, bool bClosed, float64 fRadius, EVectorCap eCap, EVectorJoin eJoin)
{
	CVectorPath			cPath;
	CVectorRasteriser	cRasteriser;
	SFloat64Vec2		sOrigin;
	int					iLeft;
	int					iTop;
	int					iRight;
	int					iBottom;
	size				i;
	uint32				uiSum;  //Not size: the W65C816's is 16 bits, and a stroke's coverage adds up past 65,535.
	uint8*				puiCoverage;

	cPath.Init();
	AddVectorPolylineStroke(&cPath, asPoints, uiNumPoints, bClosed, fRadius, eCap, eJoin);
	cPath.CalculateBounds();
	cRasteriser.Init();
	sOrigin.Init(0, 0);
	cRasteriser.SetTransform(&sOrigin, 1, false);
	uiSum = 0;
	if (cRasteriser.GetPixelBounds(&cPath, &iLeft, &iTop, &iRight, &iBottom))
	{
		AssertTrue(cRasteriser.Rasterise(&cPath, iLeft, iTop, iRight - iLeft, iBottom - iTop));
		puiCoverage = cRasteriser.GetCoverage();
		for (i = 0; i < (size)cRasteriser.GetWidth() * (size)cRasteriser.GetHeight(); i++)
		{
			uiSum += puiCoverage[i];
		}
	}
	cRasteriser.Kill();
	cPath.Kill();
	return (float64)uiSum / 255;
}


//////////////////////////////////////////////////////////////////////////
//
// A stroke covers its length times its width, and its caps: nothing for
// butt, a square of the half width for square and a half circle for round
// at each end.  An L ten wide with arms of forty.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathStrokeCaps(void)
{
	SFloat64Vec2	asPoints[3];

	asPoints[0].Init(10, 10);
	asPoints[1].Init(50, 10);
	asPoints[2].Init(50, 50);
	AssertDouble(800, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(900, StrokeCoverageArea(asPoints, 3, false, 5, VC_Square, VJ_Mitre), 0);
	AssertDouble(800 + N_PI_64 * 25, StrokeCoverageArea(asPoints, 3, false, 5, VC_Round, VJ_Mitre), 0);

	//Two points: the same, and round is AddVectorStroke's stadium.
	AssertDouble(400, StrokeCoverageArea(asPoints, 2, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(500, StrokeCoverageArea(asPoints, 2, false, 5, VC_Square, VJ_Mitre), 0);
	AssertDouble(400 + N_PI_64 * 25, StrokeCoverageArea(asPoints, 2, false, 5, VC_Round, VJ_Mitre), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The quadrilaterals overlap inside a corner by r^2 tan(turn / 2) and
// leave as much open outside it; a mitre fills it all, a round join the
// sector r^2 turn / 2 and a bevel the triangle r^2 sin(turn) / 2.  Turns
// of a right angle and of ten degrees; and of 170 degrees, past the mitre
// limit, so bevelled.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathStrokeJoins(void)
{
	SFloat64Vec2	asPoints[3];
	float64			fTurn;
	float64			fBevel;

	asPoints[0].Init(10, 10);
	asPoints[1].Init(50, 10);
	asPoints[2].Init(50, 50);
	AssertDouble(800, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(800 - 25 + 25 * N_PI_64 / 4, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Round), 0);
	AssertDouble(800 - 25 + 25.0 / 2, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Bevel), 0);

	//Turning ten degrees the formulas hold too.
	fTurn = 10 * N_PI_64 / 180;
	asPoints[0].Init(10, 40);
	asPoints[1].Init(70, 40);
	asPoints[2].Init(70 + 60 * cos(fTurn), 40 + 60 * sin(fTurn));
	AssertDouble(1200, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(1200 - 25 * tan(fTurn / 2) + 25 * sin(fTurn) / 2, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Bevel), 0);
	AssertDouble(1200 - 25 * tan(fTurn / 2) + 25 * fTurn / 2, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Round), 0);

	//Turning 170 degrees the mitre's tip would be 11.5 radii out, so it is bevelled.  The arms overlap far past the
	//corner, but the round join is the bevel and the sector beyond its triangle.
	fTurn = 170 * N_PI_64 / 180;
	asPoints[2].Init(70 + 60 * cos(fTurn), 40 + 60 * sin(fTurn));
	fBevel = StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Bevel);
	AssertDouble(fBevel, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Mitre), 6);
	AssertDouble(fBevel + 25 * (fTurn - sin(fTurn)) / 2, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Round), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A closed square is the frame between its outer and inner squares when
// mitred; it has no caps, whatever its cap.  Its last point repeating its
// first is dropped, as is a point repeating the one before.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathStrokeClosed(void)
{
	SFloat64Vec2	asPoints[6];

	asPoints[0].Init(10, 10);
	asPoints[1].Init(50, 10);
	asPoints[2].Init(50, 50);
	asPoints[3].Init(10, 50);
	asPoints[4].Init(10, 10);
	AssertDouble(2500 - 900, StrokeCoverageArea(asPoints, 4, true, 5, VC_Round, VJ_Mitre), 0);
	AssertDouble(2500 - 900, StrokeCoverageArea(asPoints, 5, true, 5, VC_Square, VJ_Mitre), 0);
	AssertDouble(1600 - 4 * (25 - 25 * N_PI_64 / 4), StrokeCoverageArea(asPoints, 4, true, 5, VC_Butt, VJ_Round), 0);
	AssertDouble(1600 - 4 * 25.0 / 2, StrokeCoverageArea(asPoints, 4, true, 5, VC_Butt, VJ_Bevel), 0);

	//Open, the same points are a square with its first corner capped twice over, not joined.
	AssertDouble(1600 - 25, StrokeCoverageArea(asPoints, 5, false, 5, VC_Butt, VJ_Mitre), 0);

	asPoints[0].Init(10, 10);
	asPoints[1].Init(50, 10);
	asPoints[2].Init(50, 10);
	asPoints[3].Init(50, 50);
	AssertDouble(800, StrokeCoverageArea(asPoints, 4, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(900, StrokeCoverageArea(asPoints, 4, false, 5, VC_Square, VJ_Mitre), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A polyline turning straight back on itself covers the line once; a round
// join puts a half circle on the turn.  A polyline that goes nowhere is a
// dot, or nothing when butt capped.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathStrokeDegenerate(void)
{
	SFloat64Vec2	asPoints[3];

	asPoints[0].Init(10, 10);
	asPoints[1].Init(50, 10);
	asPoints[2].Init(30, 10);
	AssertDouble(400, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(400, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Bevel), 0);
	AssertDouble(400 + 25 * N_PI_64 / 2, StrokeCoverageArea(asPoints, 3, false, 5, VC_Butt, VJ_Round), 0);

	asPoints[1].Init(10, 10);
	asPoints[2].Init(10, 10);
	AssertDouble(25 * N_PI_64, StrokeCoverageArea(asPoints, 3, false, 5, VC_Round, VJ_Mitre), 0);
	AssertDouble(100, StrokeCoverageArea(asPoints, 1, true, 5, VC_Square, VJ_Mitre), 0);
	AssertDouble(0, StrokeCoverageArea(asPoints, 2, false, 5, VC_Butt, VJ_Mitre), 0);
	AssertDouble(0, StrokeCoverageArea(asPoints, 0, false, 5, VC_Round, VJ_Mitre), 0);
	AssertDouble(0, StrokeCoverageArea(asPoints, 3, false, 0, VC_Round, VJ_Mitre), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The bounds of a path that is one arc about 100, 50, all from there.
//
//////////////////////////////////////////////////////////////////////////
//noinspection LongParameterList: the arc's two ends and the bounds expected, a line of numbers in each check.
static void AssertArcBounds(float64 fStartX, float64 fStartY, float64 fEndX, float64 fEndY, bool bClockwise, float64 fMinX, float64 fMinY, float64 fMaxX, float64 fMaxY)
{
	CVectorPath		cPath;
	SFloat64Vec2	sPoint;
	SFloat64Vec2	sCenter;

	cPath.Init();
	sCenter.Init(100, 50);
	sPoint.Init(100 + fStartX, 50 + fStartY);
	cPath.MoveTo(&sPoint);
	sPoint.Init(100 + fEndX, 50 + fEndY);
	cPath.ArcTo(&sPoint, &sCenter, bClockwise);
	cPath.CalculateBounds();
	AssertDouble(100 + fMinX, cPath.GetMinimum()->x, 9);
	AssertDouble(50 + fMinY, cPath.GetMinimum()->y, 9);
	AssertDouble(100 + fMaxX, cPath.GetMaximum()->x, 9);
	AssertDouble(50 + fMaxY, cPath.GetMaximum()->y, 9);
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An arc's bounds are its ends and where it passes right, up, left and
// down of its centre, whichever way round it goes: less than a quarter
// turn, a half, more, and all of it.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathArcBounds(void)
{
	CVectorPath		cPath;
	SFloat64Vec2	sPoint;
	SFloat64Vec2	sCenter;

	//From axis to axis.
	AssertArcBounds(10, 0, 0, 10, false, 0, 0, 10, 10);
	AssertArcBounds(10, 0, 0, 10, true, -10, -10, 10, 10);
	AssertArcBounds(0, 10, -10, 0, false, -10, 0, 0, 10);
	AssertArcBounds(0, -10, -10, 0, true, -10, -10, 0, 0);
	AssertArcBounds(10, 0, -10, 0, false, -10, 0, 10, 10);
	AssertArcBounds(10, 0, -10, 0, true, -10, -10, 10, 0);

	//Past one axis, and past the other three.
	AssertArcBounds(3, 4, -3, 4, false, -3, 4, 3, 5);
	AssertArcBounds(3, 4, -3, 4, true, -5, -5, 5, 4);
	AssertArcBounds(4, 3, 4, -3, true, 4, -3, 5, 3);
	AssertArcBounds(4, 3, 4, -3, false, -5, -5, 4, 5);

	//Half a turn between the axes.
	AssertArcBounds(3, 4, -3, -4, false, -5, -4, 3, 5);
	AssertArcBounds(3, 4, -3, -4, true, -3, -5, 5, 4);

	//Within a quarter, and all the way round to just before the start.
	AssertArcBounds(3, 4, 4, 3, true, 3, 3, 4, 4);
	AssertArcBounds(3, 4, 4, 3, false, -5, -5, 5, 5);

	//Ends the same are a full circle.
	AssertArcBounds(3, 4, 3, 4, false, -5, -5, 5, 5);
	AssertArcBounds(3, 4, 3, 4, true, -5, -5, 5, 5);
	AssertArcBounds(5, 0, 5, 0, false, -5, -5, 5, 5);

	//An arc from an axis to an axis reaches them and no further, so it touches no more pixels.
	cPath.Init();
	sCenter.Init(0, 7);
	sPoint.Init(0, 0);
	cPath.MoveTo(&sPoint);
	sPoint.Init(7, 7);
	cPath.ArcTo(&sPoint, &sCenter, false);
	cPath.CalculateBounds();
	AssertTrue(cPath.GetMinimum()->x == 0);
	AssertTrue(cPath.GetMinimum()->y == 0);
	AssertTrue(cPath.GetMaximum()->x == 7);
	AssertTrue(cPath.GetMaximum()->y == 7);
	cPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A circle's coverage on 24 by 24 pixels, about their middle.
//
//////////////////////////////////////////////////////////////////////////
static uint8* RasteriseCircle(CVectorRasteriser* pcRasteriser, float64 fRadius)
{
	CVectorPath		cPath;
	SFloat64Vec2	sCenter;

	cPath.Init();
	sCenter.Init(12, 12);
	cPath.AddCircle(&sCenter, fRadius, false);
	AssertTrue(pcRasteriser->Rasterise(&cPath, 0, 0, 24, 24));
	cPath.Kill();
	return pcRasteriser->GetCoverage();
}


//////////////////////////////////////////////////////////////////////////
//
// A rasteriser keeps what it worked out for the last arc's radius: circles
// of other sizes drawn between don't change what one covers.
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPathArcRadii(void)
{
	CVectorRasteriser	cKept;
	CVectorRasteriser	cFresh;
	float64				afRadii[8];
	size				i;

	afRadii[0] = 2;
	afRadii[1] = 11;
	afRadii[2] = 10.5;
	afRadii[3] = 2.01;
	afRadii[4] = 1.99;
	afRadii[5] = 0.04;		//Under the tolerance.
	afRadii[6] = 11;
	afRadii[7] = 2;
	cKept.Init();
	for (i = 0; i < 8; i++)
	{
		cFresh.Init();
		AssertMemory(RasteriseCircle(&cFresh, afRadii[i]), RasteriseCircle(&cKept, afRadii[i]), 24 * 24);
		cFresh.Kill();
	}
	cKept.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVectorPath(void)
{
	BeginTests();

	TestVectorPathCubic();
	TestVectorPathCubicArea();
	TestVectorPathFlattenCubic();
	TestVectorPathEllipseArc();
	TestVectorPathArcBounds();
	TestVectorPathArcRadii();
	TestVectorPathStrokeCaps();
	TestVectorPathStrokeJoins();
	TestVectorPathStrokeClosed();
	TestVectorPathStrokeDegenerate();

	TestStatistics();
}
