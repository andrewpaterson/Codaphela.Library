#ifndef __FLOAT32_VEC4_H__
#define __FLOAT32_VEC4_H__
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
#include "Chars.h"
#include "Vec4.h"


class SFloat32Vec2;
class SFloat32Vec3;
class SFloat4x4;
//Four float32s, x, y, z and w: a row of a 4x4 matrix, or a point with its w.
class SFloat32Vec4 : public SVec4<float32, float64>
{
NAMED_CLASS(SFloat32Vec4);
public:
			SFloat32Vec4() {};
			SFloat32Vec4(float32 x, float32 y, float32 z, float32 w);

	using SVec4<float32, float64>::SVec4;
	using SVec4<float32, float64>::operator=;

	void	Fix(void);
	int		WholeNumbers(void);
	void	Print(CChars* psz, int iWholeNumbers = -1, int iDecimals = 2);

	void	Copy(const SFloat32Vec4* ps);
	void	Copy(const SFloat32Vec3* ps);
	void	Copy(const SFloat32Vec2* ps);

	void	Normalize(void);
	bool	CloselyEqual(SFloat32Vec4* ps);
	bool	CloselyEqual(SFloat32Vec4* ps, float32 fTolerance);
};


typedef CArrayTemplate<SFloat32Vec4>		CArrayFloat32Vec4;


float32 		Float32Vec4Dot(const SFloat32Vec4* psV1, const SFloat32Vec4* psV2);
//SFloat32Vec4* Float32Vec4Cross(SFloat32Vec4* psOut, const SFloat32Vec4* psV1, const SFloat32Vec4* psV2);
SFloat32Vec4* 	Float32Vec4Add(SFloat32Vec4* psOut, const SFloat32Vec4* psV1, const SFloat32Vec4* psV2);
SFloat32Vec4* 	Float32Vec4Subtract(SFloat32Vec4* psOut, const SFloat32Vec4* psV1, const SFloat32Vec4* psV2);
SFloat32Vec4* 	Float32Vec4Minimize(SFloat32Vec4* psOut, const SFloat32Vec4* psV1, const SFloat32Vec4* psV2);
SFloat32Vec4* 	Float32Vec4Maximize(SFloat32Vec4* psOut, const SFloat32Vec4* psV1, const SFloat32Vec4* psV2);
SFloat32Vec4* 	Float32Vec4Scale(SFloat32Vec4* psOut, const SFloat32Vec4* psV, float32 s);
SFloat32Vec4* 	Float32Vec4Lerp(SFloat32Vec4* psOut, const SFloat32Vec4* psV1, const SFloat32Vec4* psV2, float32 s);
SFloat32Vec4*   Float32Vec4TransformCoord(SFloat32Vec4* psOut, SFloat32Vec4* psV, SFloat4x4* psMat);
void			Float32Vec4TransformCoords(SFloat32Vec4* asOut, int iOutStride, SFloat32Vec4* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints);
SFloat32Vec4*	Float32Vec4TransformNormal(SFloat32Vec4* psOut, SFloat32Vec4* psV, SFloat4x4* psMat);
void			Float32Vec4TransformNormals(SFloat32Vec4* asOut, int iOutStride, SFloat32Vec4* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints);
void			Float32Vec4MinMax(SFloat32Vec4* psMin, SFloat32Vec4* psMax, SFloat32Vec4* asIn, int iInStride, size iNumPoints);
void			Float32Vec4Swap(SFloat32Vec4* ps1, SFloat32Vec4* ps2);
void 			Float32Vec4InterpolatePosition(SFloat32Vec4* psVecDest, const SFloat32Vec4* psVec1, const SFloat32Vec4* psVec2, float32 fWeight);
void 			Float32Vec4InterpolateNormal(SFloat32Vec4* psVecDest, const SFloat32Vec4* psVec1, const SFloat32Vec4* psVec2, float32 fWeight);
//void 			Float32Vec4RotateAboutNormalisedAxis(SFloat32Vec4* psVecDest, SFloat32Vec4 p, float32 fTheta, SFloat32Vec4 r);
void 			Float32Vec4Normalise(SFloat32Vec4* psOut, SFloat32Vec4* psV);


#endif // __FLOAT32_VEC4_H__

