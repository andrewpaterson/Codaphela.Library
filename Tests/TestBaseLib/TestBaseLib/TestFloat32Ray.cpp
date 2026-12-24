#include <math.h>
#include "BaseLib/Float32Ray.h"
#include "BaseLib/Float32Triangle.h"
#include "BaseLib/StdRandom.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A number from fMin to fMax in steps of a millionth of the range.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestFloat32RayNumber(CRandom* pcRandom, float32 fMin, float32 fMax)
{
	return fMin + ((fMax - fMin) * (float32)pcRandom->Next(0, 1000000) / 1000000.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle on the z = 0 plane facing up +z: a ray down onto it meets its
// front, and one up from under it its back, only when asked for.  The
// distance is in lengths of the direction, and the barycentric
// coordinates are of the second and third corners.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32RayTriangleFront(void)
{
	SFloat32Ray			sRay;
	SFloat32Triangle	sTriangle;
	SFloat32RayHit		sHit;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sDirection;
	SFloat32Vec3		asCorners[3];
	SFloat32Vec3		sPoint;

	asCorners[0].Init(0, 0, 0);
	asCorners[1].Init(1, 0, 0);
	asCorners[2].Init(0, 1, 0);
	sTriangle.Init(&asCorners[0], &asCorners[1], &asCorners[2]);

	sOrigin.Init(0.2f, 0.3f, 10);
	sDirection.Init(0, 0, -1);
	AssertTrue(sRay.Init(&sOrigin, &sDirection));
	AssertTrue(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, false, &sHit));
	AssertFloat(10.0f, sHit.fDistance, 4);
	AssertFloat(0.2f, sHit.fU, 4);
	AssertFloat(0.3f, sHit.fV, 4);
	sRay.GetPoint(&sPoint, sHit.fDistance);
	AssertFloat(0.2f, sPoint.x, 4);
	AssertFloat(0.3f, sPoint.y, 4);
	AssertFloat(0.0f, sPoint.z, 4);

	//Too far, and behind it.
	AssertFalse(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 9.9f, false, &sHit));
	sOrigin.Init(0.2f, 0.3f, -10);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, true, &sHit));

	//Its back.
	sDirection.Init(0, 0, 1);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, false, &sHit));
	AssertTrue(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, true, &sHit));
	AssertFloat(10.0f, sHit.fDistance, 4);
	AssertFloat(0.2f, sHit.fU, 4);
	AssertFloat(0.3f, sHit.fV, 4);

	//A longer direction, and a slant.
	sOrigin.Init(0.2f, 0.3f, 10);
	sDirection.Init(0, 0, -4);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, false, &sHit));
	AssertFloat(2.5f, sHit.fDistance, 4);
	sOrigin.Init(-9.8f, 0.3f, 10);
	sDirection.Init(1, 0, -1);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, false, &sHit));
	AssertFloat(10.0f, sHit.fDistance, 4);
	AssertFloat(0.2f, sHit.fU, 4);

	//Outside it, along its plane, and with no direction.
	sOrigin.Init(0.8f, 0.8f, 10);
	sDirection.Init(0, 0, -1);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, true, &sHit));
	sOrigin.Init(-1, 0.2f, 0);
	sDirection.Init(1, 0, 0);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, true, &sHit));
	sDirection.Init(0, 0, 0);
	AssertFalse(sRay.Init(&sOrigin, &sDirection));
	AssertFalse(sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 100, true, &sHit));
}


//////////////////////////////////////////////////////////////////////////
//
// Random triangles and rays along every axis either way: a ray meets a
// triangle's front exactly when it runs against the triangle's plane's
// normal, the point its barycentric coordinates make is the point that
// far along it, and backs are met only when asked for.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32RayTriangleRandom(void)
{
	CRandom				cRandom;
	SFloat32Ray			sRay;
	SFloat32Triangle	sTriangle;
	SFloat32Plane		sPlane;
	SFloat32RayHit		sHit;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sDirection;
	SFloat32Vec3		sTarget;
	SFloat32Vec3		sOnRay;
	SFloat32Vec3		sBarycentric;
	float32				fU;
	float32				fV;
	int					i;
	int					k;
	int					iFront;
	int					iBack;
	int					iWrong;
	int					iFar;

	cRandom.Init(1234);
	iFront = 0;
	iBack = 0;
	iWrong = 0;
	iFar = 0;
	for (i = 0; i < 2000; i++)
	{
		for (k = 0; k < 3; k++)
		{
			sTriangle.asPositions[k].Init(TestFloat32RayNumber(&cRandom, -10, 10), TestFloat32RayNumber(&cRandom, -10, 10), TestFloat32RayNumber(&cRandom, -10, 10));
		}
		if (!sTriangle.GetPlane(&sPlane))
		{
			continue;
		}

		//At a point well inside it, from anywhere.
		fU = TestFloat32RayNumber(&cRandom, 0.05f, 0.45f);
		fV = TestFloat32RayNumber(&cRandom, 0.05f, 0.45f);
		sTarget = (sTriangle.asPositions[0] * (1.0f - fU - fV)) + (sTriangle.asPositions[1] * fU) + (sTriangle.asPositions[2] * fV);
		sOrigin.Init(TestFloat32RayNumber(&cRandom, -30, 30), TestFloat32RayNumber(&cRandom, -30, 30), TestFloat32RayNumber(&cRandom, -30, 30));
		sDirection = sTarget - sOrigin;
		if (fabsf(Float32Vec3Dot(&sDirection, &sPlane.sNormal)) < 0.2f * (float32)sDirection.Magnitude())
		{
			continue;  //Glancing, where rounding moves the point along the triangle further than the test's tolerance.
		}
		sRay.Init(&sOrigin, &sDirection);

		if (Float32Vec3Dot(&sDirection, &sPlane.sNormal) < 0.0f)
		{
			iFront++;
			if (!sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 2.0f, false, &sHit))
			{
				iWrong++;
				continue;
			}
		}
		else
		{
			iBack++;
			if (sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 2.0f, false, &sHit) || !sRay.MeetTriangle(&sTriangle.asPositions[0], &sTriangle.asPositions[1], &sTriangle.asPositions[2], 2.0f, true, &sHit))
			{
				iWrong++;
				continue;
			}
		}

		sRay.GetPoint(&sOnRay, sHit.fDistance);
		sBarycentric = (sTriangle.asPositions[0] * (1.0f - sHit.fU - sHit.fV)) + (sTriangle.asPositions[1] * sHit.fU) + (sTriangle.asPositions[2] * sHit.fV);
		if ((fabsf(sHit.fDistance - 1.0f) > 0.001f) || ((sOnRay - sBarycentric).Magnitude() > 0.001f) || (fabsf(sHit.fU - fU) > 0.001f))
		{
			iFar++;
		}
	}
	AssertTrue(iFront > 400);
	AssertTrue(iBack > 400);
	AssertInt(0, iWrong);
	AssertInt(0, iFar);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Watertight: rays down the edge two triangles share, and through the
// corner a fan of six shares, meet at least one of them, from slants
// that make the shared edge's edge functions round to nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32RayTriangleWatertight(void)
{
	CRandom			cRandom;
	SFloat32Ray		sRay;
	SFloat32RayHit	sHit;
	SFloat32Vec3	asSquare[4];
	SFloat32Vec3	asFan[7];
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sDirection;
	SFloat32Vec3	sTarget;
	float32			fAlong;
	float32			fAngle;
	int				i;
	int				k;
	int				iHits;
	int				iMissed;
	int				iTwice;

	//A square split along its diagonal, slightly tipped so nothing is on a grid.
	asSquare[0].Init(0.1f, 0.2f, 0.3f);
	asSquare[1].Init(7.3f, 0.5f, 0.1f);
	asSquare[2].Init(7.1f, 6.9f, 0.7f);
	asSquare[3].Init(0.3f, 7.2f, 0.9f);

	cRandom.Init(77);
	iMissed = 0;
	iTwice = 0;
	for (i = 0; i < 10000; i++)
	{
		fAlong = TestFloat32RayNumber(&cRandom, 0.01f, 0.99f);
		sTarget = asSquare[0] + ((asSquare[2] - asSquare[0]) * fAlong);
		sOrigin.Init(TestFloat32RayNumber(&cRandom, -20, 20), TestFloat32RayNumber(&cRandom, -20, 20), TestFloat32RayNumber(&cRandom, 5, 40));
		sDirection = sTarget - sOrigin;
		sRay.Init(&sOrigin, &sDirection);
		iHits = 0;
		if (sRay.MeetTriangle(&asSquare[0], &asSquare[1], &asSquare[2], 2.0f, false, &sHit))
		{
			iHits++;
		}
		if (sRay.MeetTriangle(&asSquare[0], &asSquare[2], &asSquare[3], 2.0f, false, &sHit))
		{
			iHits++;
		}
		if (iHits == 0)
		{
			iMissed++;
		}
		else if (iHits == 2)
		{
			iTwice++;
		}
	}
	AssertInt(0, iMissed);

	//Through the middle of a fan.
	asFan[0].Init(1.1f, 2.3f, 0.7f);
	for (k = 0; k < 6; k++)
	{
		fAngle = (float32)k * 3.14159265f / 3.0f;
		asFan[k + 1].Init(asFan[0].x + 5.0f * cosf(fAngle), asFan[0].y + 5.0f * sinf(fAngle), asFan[0].z + 0.3f * cosf(fAngle * 2.0f));
	}
	iMissed = 0;
	for (i = 0; i < 1000; i++)
	{
		sOrigin.Init(TestFloat32RayNumber(&cRandom, -20, 20), TestFloat32RayNumber(&cRandom, -20, 20), TestFloat32RayNumber(&cRandom, 5, 40));
		sDirection = asFan[0] - sOrigin;
		sRay.Init(&sOrigin, &sDirection);
		iHits = 0;
		for (k = 0; k < 6; k++)
		{
			if (sRay.MeetTriangle(&asFan[0], &asFan[k + 1], &asFan[((k + 1) % 6) + 1], 2.0f, false, &sHit))
			{
				iHits++;
			}
		}
		if (iHits == 0)
		{
			iMissed++;
		}
	}
	AssertInt(0, iMissed);
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box is met from outside, from inside (at 0), along a side (sides are
// in) and by a ray along an axis; it's missed beside, behind and past the
// far end, and an empty one always.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32RayBounds(void)
{
	SFloat32Ray		sRay;
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sMinimum;
	SFloat32Vec3	sMaximum;
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sDirection;
	float32			fNear;

	sMinimum.Init(1, 2, 3);
	sMaximum.Init(4, 6, 8);
	sBounds.Init(&sMinimum, &sMaximum);

	sOrigin.Init(-1, 3, 4);
	sDirection.Init(1, 0, 0);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetBounds(&sBounds, 100, &fNear));
	AssertFloat(2.0f, fNear, 4);
	AssertFalse(sRay.MeetBounds(&sBounds, 1.5f, &fNear));

	sDirection.Init(2, 1, 1);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetBounds(&sBounds, 100, &fNear));
	AssertFloat(1.0f, fNear, 4);

	sOrigin.Init(2, 3, 4);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetBounds(&sBounds, 100, &fNear));
	AssertFloat(0.0f, fNear, 4);

	//Along a side.
	sOrigin.Init(1, 0, 5);
	sDirection.Init(0, 1, 0);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetBounds(&sBounds, 100, &fNear));
	AssertFloat(2.0f, fNear, 4);

	//Beside it, along an axis, and behind it.
	sOrigin.Init(0.9f, 0, 5);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(sRay.MeetBounds(&sBounds, 100, &fNear));
	sOrigin.Init(2, 3, 10);
	sDirection.Init(0, 0, 1);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(sRay.MeetBounds(&sBounds, 100, &fNear));
	sDirection.Init(0, 0, -1);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(sRay.MeetBounds(&sBounds, 100, &fNear));
	AssertFloat(2.0f, fNear, 4);

	sBounds.Init();
	AssertFalse(sRay.MeetBounds(&sBounds, 100, &fNear));
}


//////////////////////////////////////////////////////////////////////////
//
// A ray of no length meets nothing, not even a bounds it is in.
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32RayNoLength(void)
{
	SFloat32Ray		sRay;
	SFloat32Vec3	sOrigin(0.5f, 0.5f, 0.5f);
	SFloat32Vec3	sDirection(0.0f, 0.0f, 0.0f);
	SFloat32Vec3	sMinimum(0.0f, 0.0f, 0.0f);
	SFloat32Vec3	sMaximum(1.0f, 1.0f, 1.0f);
	SFloat32Bounds	sBounds;
	float32			fNear;

	sBounds.Init(&sMinimum, &sMaximum);
	AssertFalse(sRay.Init(&sOrigin, &sDirection));
	fNear = 7.0f;
	AssertFalse(sRay.MeetBounds(&sBounds, 100, &fNear));
	AssertFloat(7.0f, fNear, 5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFloat32Ray(void)
{
	BeginTests();

	TestFloat32RayTriangleFront();
	TestFloat32RayTriangleRandom();
	TestFloat32RayTriangleWatertight();
	TestFloat32RayBounds();
	TestFloat32RayNoLength();

	TestStatistics();
}
