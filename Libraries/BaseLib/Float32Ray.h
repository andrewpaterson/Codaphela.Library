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
#include "Float32Bounds.h"


#define FLOAT32_RAY_ROUNDING	(1.0000004f)	//1 + 2 gamma(3), what a box's far side is pushed out by (Ize 2013): three float32 roundings either way.


//Where a ray met a triangle: how far along the ray, and where on the triangle.
struct SFloat32RayHit
{
	float32	fDistance;
	float32	fU;
	float32	fV;
};


//A ray from an origin along a direction, tested against triangles and bounds.
//Design page: Docs/libraries/baselib/geometry.md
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
	bool	MeetBounds(SFloat32Bounds* psBounds, float32 fFar, float32* pfNear);
	void	GetPoint(SFloat32Vec3* psDest, float32 fDistance);
};


#endif // __FLOAT32_RAY_H__
