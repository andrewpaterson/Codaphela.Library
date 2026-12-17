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

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#ifndef __FLOAT32_VEC2_H__
#define __FLOAT32_VEC2_H__
#include "Chars.h"
#include "Vec2.h"


class SFloat32Vec4;
class SFloat32Vec3;
class SFloat4x4;
//Two float32s, x and y: a point, a direction or a texture coordinate in 2D.
class SFloat32Vec2 : public SVec2<float32, float64>
{
NAMED_CLASS(SFloat32Vec2);
public:
	using SVec2<float32, float64>::SVec2;
	using SVec2<float32, float64>::operator=;

	void	Fix(void);

	int		WholeNumbers(void);
	void	Print(CChars* psx, int iWholeNumbers = -1, int iDecimals = 2);

	void	Normalize(void);
	bool	CloselyEqual(SFloat32Vec2* ps);
	bool	CloselyEqual(SFloat32Vec2* ps, float32 fTolerance);
};


typedef CArrayTemplate<SFloat32Vec2>		CArrayFloat32Vec2;
typedef CArrayLargeTemplate<SFloat32Vec2>	CArrayLargeFloat32Vec2;  //Can pass 64KB with a 16 bit size (a mesh's UVs).


float32 		Float32Vec2Dot(const SFloat32Vec2* psV1, const SFloat32Vec2* psV2);
float32			Float32Vec2Cross(const SFloat32Vec2* psV1, const SFloat32Vec2* psV2);
SFloat32Vec2* 	Float32Vec2Add(SFloat32Vec2* psOut, const SFloat32Vec2* psV1, const SFloat32Vec2* psV2);
SFloat32Vec2* 	Float32Vec2Subtract(SFloat32Vec2* psOut, const SFloat32Vec2* psV1, const SFloat32Vec2* psV2);
SFloat32Vec2* 	Float32Vec2Minimize(SFloat32Vec2* psOut, const SFloat32Vec2* psV1, const SFloat32Vec2* psV2);
SFloat32Vec2* 	Float32Vec2Maximize(SFloat32Vec2* psOut, const SFloat32Vec2* psV1, const SFloat32Vec2* psV2);
SFloat32Vec2* 	Float32Vec2Scale(SFloat32Vec2* psOut, const SFloat32Vec2* psV, float32 s);
SFloat32Vec2* 	Float32Vec2Lerp(SFloat32Vec2* psOut, const SFloat32Vec2* psV1, const SFloat32Vec2* psV2, float32 s);
SFloat32Vec2*	Float32Vec2TransformCoord(SFloat32Vec2* psOut, SFloat32Vec2* psV, SFloat4x4* psMat);
void			Float32Vec2TransformCoords(SFloat32Vec2* asOut, int iOutStride, SFloat32Vec2* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints);
SFloat32Vec2*	Float32Vec2TransformNormal(SFloat32Vec2* psOut, SFloat32Vec2* psV, SFloat4x4* psMat);
void			Float32Vec2TransformNormals(SFloat32Vec2* asOut, int iOutStride, SFloat32Vec2* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints);
void			Float32Vec2MinMax(SFloat32Vec2* psMin, SFloat32Vec2* psMax, SFloat32Vec2* asIn, int iInStride, size iNumPoints);
void			Float32Vec2Swap(SFloat32Vec2* ps1, SFloat32Vec2* ps2);
void 			Float32Vec2InterpolatePosition(SFloat32Vec2* psVecDest, const SFloat32Vec2* psVec1, const SFloat32Vec2* psVec2, float32 fWeight);
void 			Float32Vec2InterpolateNormal(SFloat32Vec2* psVecDest, const SFloat32Vec2* psVec1, const SFloat32Vec2* psVec2, float32 fWeight);
void 			Float32Vec2RotateAboutNormalisedAxis(SFloat32Vec3* psVecDest, SFloat32Vec3 p, float32 fTheta, SFloat32Vec2 r);
void 			Float32Vec2Normalise(SFloat32Vec2* psOut, SFloat32Vec2* psV);


#endif // __FLOAT32_VEC2_H__

