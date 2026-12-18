#ifndef __FLOAT32_RAY_H__
#define __FLOAT32_RAY_H__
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
#include "Float32Triangle.h"


#define FLOAT32_RAY_ROUNDING	(1.0000004f)	//1 + 2 gamma(3), what a box's far side is pushed out by (Ize 2013): three float32 roundings either way.


//Where a ray met a triangle: how far along it, in lengths of its direction, and the point's barycentric coordinates, fU of
//the triangle's second corner and fV of its third (the first's is 1 - fU - fV).
struct SFloat32RayHit
{
	float32	fDistance;
	float32	fU;
	float32	fV;
};


//A ray from sOrigin along sDirection, which needn't be a unit vector: distances along it are in its lengths.  Init works out
//what its tests use again for every triangle and box.
//
//A ray meets a triangle by the watertight test (Woop, Benthin and Wald 2013): the triangle is moved so the ray starts at the
//origin and sheared so it runs along an axis, and the 2D edge functions there say where it crossed.  Edges two triangles
//share give each the other's negated (worked out in float64, so a fused multiply and subtract can't break that), so a ray
//down one meets one of them or both, never neither.  A triangle's front is the side its plane's normal, (B - A) x (C - A), is on (SFloat32Plane),
//and its back is only met when bBackFaces says so.  A ray meets a box by the slab test, an axis it doesn't move along taken
//as a case of its own rather than through an infinity.
class SFloat32Ray
{
public:
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sDirection;
	int				iAxisX;  //The watertight test's axes, sheared and turned so the ray runs along iAxisZ, the axis it moves most along.
	int				iAxisY;
	int				iAxisZ;
	float32			fShearX;
	float32			fShearY;
	float32			fShearZ;

	bool	Init(SFloat32Vec3* psOrigin, SFloat32Vec3* psDirection);  //False for a direction of no length.

	bool	MeetTriangle(SFloat32Vec3* psA, SFloat32Vec3* psB, SFloat32Vec3* psC, float32 fFar, bool bBackFaces, SFloat32RayHit* psHit);
	bool	MeetTriangle(SFloat32Triangle* psTriangle, float32 fFar, bool bBackFaces, SFloat32RayHit* psHit);
	bool	MeetBounds(SFloat32Bounds* psBounds, float32 fFar, float32* pfNear);
	void	GetPoint(SFloat32Vec3* psDest, float32 fDistance);
};


#endif // __FLOAT32_RAY_H__
