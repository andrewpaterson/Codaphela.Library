/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "Float32Ray.h"


//////////////////////////////////////////////////////////////////////////
//
// A vector's part along axis 0, 1 or 2.
//
//////////////////////////////////////////////////////////////////////////
static float32 Float32RayAxis(SFloat32Vec3* ps, int iAxis)
{
	if (iAxis == 0)
	{
		return ps->x;
	}
	else if (iAxis == 1)
	{
		return ps->y;
	}
	return ps->z;
}


//////////////////////////////////////////////////////////////////////////
//
// The ray runs along iAxisZ, the axis it moves most along, and iAxisX and
// iAxisY are swapped when it runs down that axis, so the triangle's
// winding in the sheared plane is the same whichever way the ray points.
//
//////////////////////////////////////////////////////////////////////////
bool SFloat32Ray::Init(SFloat32Vec3* psOrigin, SFloat32Vec3* psDirection)
{
	float32	fX;
	float32	fY;
	float32	fZ;
	float32	fAlong;
	int		iSwap;

	sOrigin = *psOrigin;
	sDirection = *psDirection;
	fX = fabsf(psDirection->x);
	fY = fabsf(psDirection->y);
	fZ = fabsf(psDirection->z);
	iAxisZ = 2;
	if ((fX >= fY) && (fX >= fZ))
	{
		iAxisZ = 0;
	}
	else if (fY >= fZ)
	{
		iAxisZ = 1;
	}
	iAxisX = (iAxisZ + 1) % 3;
	iAxisY = (iAxisX + 1) % 3;

	fAlong = Float32RayAxis(psDirection, iAxisZ);
	if (fAlong == 0.0f)
	{
		fShearX = 0.0f;
		fShearY = 0.0f;
		fShearZ = 0.0f;
		return false;
	}
	if (fAlong < 0.0f)
	{
		iSwap = iAxisX;
		iAxisX = iAxisY;
		iAxisY = iSwap;
	}
	fShearX = Float32RayAxis(psDirection, iAxisX) / fAlong;
	fShearY = Float32RayAxis(psDirection, iAxisY) / fAlong;
	fShearZ = 1.0f / fAlong;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The edge functions U, V and W are the first, second and third corners'
// shares of the crossing times twice the sheared triangle's area, all
// positive for its front.  They are worked out in float64, where the
// products of float32s are exact, so each is rounded once and an edge two
// triangles share gives each the other's negated, even where an optimiser
// fuses a multiply and a subtract (in float32 that rounds one product and
// not the other).  The crossing must be on the ray, from its origin to
// fFar.
//
//////////////////////////////////////////////////////////////////////////
bool SFloat32Ray::MeetTriangle(SFloat32Vec3* psA, SFloat32Vec3* psB, SFloat32Vec3* psC, float32 fFar, bool bBackFaces, SFloat32RayHit* psHit)
{
	SFloat32Vec3	sA;
	SFloat32Vec3	sB;
	SFloat32Vec3	sC;
	float32			fAx;
	float32			fAy;
	float32			fBx;
	float32			fBy;
	float32			fCx;
	float32			fCy;
	float64			fU;
	float64			fV;
	float64			fW;
	float64			fDeterminant;
	float64			fT;
	float64			fScale;

	if (fShearZ == 0.0f)
	{
		return false;
	}

	Float32Vec3Subtract(&sA, psA, &sOrigin);
	Float32Vec3Subtract(&sB, psB, &sOrigin);
	Float32Vec3Subtract(&sC, psC, &sOrigin);
	fAx = Float32RayAxis(&sA, iAxisX) - (fShearX * Float32RayAxis(&sA, iAxisZ));
	fAy = Float32RayAxis(&sA, iAxisY) - (fShearY * Float32RayAxis(&sA, iAxisZ));
	fBx = Float32RayAxis(&sB, iAxisX) - (fShearX * Float32RayAxis(&sB, iAxisZ));
	fBy = Float32RayAxis(&sB, iAxisY) - (fShearY * Float32RayAxis(&sB, iAxisZ));
	fCx = Float32RayAxis(&sC, iAxisX) - (fShearX * Float32RayAxis(&sC, iAxisZ));
	fCy = Float32RayAxis(&sC, iAxisY) - (fShearY * Float32RayAxis(&sC, iAxisZ));

	fU = ((float64)fCx * (float64)fBy) - ((float64)fCy * (float64)fBx);
	fV = ((float64)fAx * (float64)fCy) - ((float64)fAy * (float64)fCx);
	fW = ((float64)fBx * (float64)fAy) - ((float64)fBy * (float64)fAx);

	if ((fU < 0.0) || (fV < 0.0) || (fW < 0.0))
	{
		if (!bBackFaces || (fU > 0.0) || (fV > 0.0) || (fW > 0.0))
		{
			return false;
		}
	}

	fDeterminant = fU + fV + fW;
	if (fDeterminant == 0.0)
	{
		return false;
	}

	fT = (float64)fShearZ * ((fU * Float32RayAxis(&sA, iAxisZ)) + (fV * Float32RayAxis(&sB, iAxisZ)) + (fW * Float32RayAxis(&sC, iAxisZ)));
	if (fDeterminant > 0.0)
	{
		if ((fT < 0.0) || (fT > fFar * fDeterminant))
		{
			return false;
		}
	}
	else
	{
		if ((fT > 0.0) || (fT < fFar * fDeterminant))
		{
			return false;
		}
	}

	fScale = 1.0 / fDeterminant;
	psHit->fDistance = (float32)(fT * fScale);
	psHit->fU = (float32)(fV * fScale);
	psHit->fV = (float32)(fW * fScale);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SFloat32Ray::MeetTriangle(SFloat32Triangle* psTriangle, float32 fFar, bool bBackFaces, SFloat32RayHit* psHit)
{
	return MeetTriangle(&psTriangle->asPositions[0], &psTriangle->asPositions[1], &psTriangle->asPositions[2], fFar, bBackFaces, psHit);
}


//////////////////////////////////////////////////////////////////////////
//
// Narrows *pfNear to *pfFar to where the ray is between one axis's two
// sides.  A ray not moving along the axis is between them all along, or
// never, which is false.
//
//////////////////////////////////////////////////////////////////////////
static bool Float32RaySlab(float32 fOrigin, float32 fDirection, float32 fMinimum, float32 fMaximum, float32* pfNear, float32* pfFar)
{
	float32	fScale;
	float32	fIn;
	float32	fOut;
	float32	fSwap;

	if (fDirection == 0.0f)
	{
		return (fOrigin >= fMinimum) && (fOrigin <= fMaximum);
	}

	fScale = 1.0f / fDirection;
	fIn = (fMinimum - fOrigin) * fScale;
	fOut = (fMaximum - fOrigin) * fScale;
	if (fIn > fOut)
	{
		fSwap = fIn;
		fIn = fOut;
		fOut = fSwap;
	}
	if (fIn > *pfNear)
	{
		*pfNear = fIn;
	}
	if (fOut < *pfFar)
	{
		*pfFar = fOut;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ray, from its origin to fFar, passes through the box (its
// sides count as in), and how far along it it goes in, 0 if it starts
// inside.  The far side is pushed out by a few float32 roundings
// (Ize 2013), so rounding never misses a triangle the box holds.
//
//////////////////////////////////////////////////////////////////////////
bool SFloat32Ray::MeetBounds(SFloat32Bounds* psBounds, float32 fFar, float32* pfNear)
{
	float32	fNear;
	float32	fOut;

	if (psBounds->IsEmpty())
	{
		return false;
	}

	fNear = 0.0f;
	fOut = fFar;
	if (!Float32RaySlab(sOrigin.x, sDirection.x, psBounds->sMinimum.x, psBounds->sMaximum.x, &fNear, &fOut) ||
		!Float32RaySlab(sOrigin.y, sDirection.y, psBounds->sMinimum.y, psBounds->sMaximum.y, &fNear, &fOut) ||
		!Float32RaySlab(sOrigin.z, sDirection.z, psBounds->sMinimum.z, psBounds->sMaximum.z, &fNear, &fOut))
	{
		return false;
	}
	if (fNear > fOut * FLOAT32_RAY_ROUNDING)
	{
		return false;
	}
	*pfNear = fNear;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SFloat32Ray::GetPoint(SFloat32Vec3* psDest, float32 fDistance)
{
	psDest->x = sOrigin.x + (sDirection.x * fDistance);
	psDest->y = sOrigin.y + (sDirection.y * fDistance);
	psDest->z = sOrigin.z + (sDirection.z * fDistance);
}
