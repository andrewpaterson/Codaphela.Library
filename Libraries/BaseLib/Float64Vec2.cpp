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
#include "Numbers.h"
#include "IntegerHelper.h"
#include "FloatHelper.h"
#include "Float32Vec4.h"
#include "Float4x4.h"
#include "Float64Vec3.h"
#include "Float64Vec2.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec2::Fix(void)
{
	x = RoundFloat(x, (int64)BINARY_PRECISION);
	y = RoundFloat(y, (int64)BINARY_PRECISION);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SFloat64Vec2::WholeNumbers(void)
{
	int32 i[2];

	i[0] = (int)FloatWholeNumbers(x);
	i[1] = (int)FloatWholeNumbers(y);

	return LargestInt(i, 2);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec2::Print(CChars* psx, int iWholeNumbers, int iDecimals)
{
	CChars	szzz;
	int		iWidth;

	if (iWholeNumbers == -1)
	{
		iWholeNumbers = WholeNumbers();
		iWholeNumbers++;
		if (iWholeNumbers < 2)
		{
			iWholeNumbers = 2;
		}
	}

	iWidth = iWholeNumbers + 1 + iDecimals;

	psx->Append('[');
	szzz.Init();
	szzz.Append(x, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(',');
	szzz.Init();
	szzz.Append(y, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(']');
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec2::Normalize(void)
{
	float64 f;

	f = Magnitude();
	if (f != 0.0f)
	{
		f = 1.0f / f;
		x *= f;
		y *= f;
	}
	else
	{
		x = y = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SFloat64Vec2::CloselyEqual(SFloat64Vec2* ps)
{
	if ((FloatEqual(x, ps->x)) &&
		(FloatEqual(y, ps->y)))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SFloat64Vec2::CloselyEqual(SFloat64Vec2* ps, float64 fTolerance)
{
	if ((FloatEqual(x, ps->x, fTolerance)) &&
		(FloatEqual(y, ps->y, fTolerance)))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
float64 Float64Vec2Dot(const SFloat64Vec2* psV1, const SFloat64Vec2* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
float64 Float64Vec2Cross(const SFloat64Vec2* psV1, const SFloat64Vec2* psV2)
{
	return psV1->x * psV2->y - psV1->y * psV2->x;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2Add(SFloat64Vec2 *psOut, const SFloat64Vec2* psV1, const SFloat64Vec2* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2Subtract(SFloat64Vec2 *psOut, const SFloat64Vec2* psV1, const SFloat64Vec2* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2Minimize(SFloat64Vec2 *psOut, const SFloat64Vec2* psV1, const SFloat64Vec2* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2Maximize(SFloat64Vec2 *psOut, const SFloat64Vec2* psV1, const SFloat64Vec2* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2Scale(SFloat64Vec2 *psOut, const SFloat64Vec2 *psV, float64 s)
{
	psOut->x = psV->x * s;
	psOut->y = psV->y * s;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2Lerp(SFloat64Vec2 *psOut, const SFloat64Vec2* psV1, const SFloat64Vec2* psV2, float64 s)
{
	psOut->x = psV1->x + s * (psV2->x - psV1->x);
	psOut->y = psV1->y + s * (psV2->y - psV1->y);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
// psOut may be psV.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2TransformCoord(SFloat64Vec2 *psOut, SFloat64Vec2* psV, SFloat4x4* psMat)
{
	float64	x;
	float64	y;

	x = psV->x;
	y = psV->y;
	psOut->x = x * psMat->x.x + y * psMat->y.x + 1.0f * psMat->pos.x;
	psOut->y = x * psMat->x.y + y * psMat->y.y + 1.0f * psMat->pos.y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
// psOut may be psV.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec2* Float64Vec2TransformNormal(SFloat64Vec2 *psOut, SFloat64Vec2* psV, SFloat4x4* psMat)
{
	float64	x;
	float64	y;

	x = psV->x;
	y = psV->y;
	psOut->x = x * psMat->x.x + y * psMat->y.x;
	psOut->y = x * psMat->x.y + y * psMat->y.y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2TransformCoords(SFloat64Vec2* asOut, int iOutStride, SFloat64Vec2* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints)
{
	size			i;
	SFloat64Vec2*	psOut;
	SFloat64Vec2*	psIn;

	for (i = 0; i < iNumPoints; i++)
	{
		psOut = (SFloat64Vec2*)RemapSinglePointer(asOut, (lsize)i * iOutStride);
		psIn = (SFloat64Vec2*)RemapSinglePointer(asIn, (lsize)i * iInStride);
		Float64Vec2TransformCoord(psOut, psIn, psMat);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2TransformNormals(SFloat64Vec2* asOut, int iOutStride, SFloat64Vec2* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints)
{
	size			i;
	SFloat64Vec2*	psOut;
	SFloat64Vec2*	psIn;

	for (i = 0; i < iNumPoints; i++)
	{
		psOut = (SFloat64Vec2*)RemapSinglePointer(asOut, (lsize)i * iOutStride);
		psIn = (SFloat64Vec2*)RemapSinglePointer(asIn, (lsize)i * iInStride);
		Float64Vec2TransformNormal(psOut, psIn, psMat);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2Swap(SFloat64Vec2* ps1, SFloat64Vec2* ps2)
{
	SFloat64Vec2 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2MinMax(SFloat64Vec2* psMin, SFloat64Vec2* psMax, SFloat64Vec2* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SFloat64Vec2*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SFloat64Vec2*)RemapSinglePointer(asIn, (lsize)i * iInStride);

			if (psIn->x < psMin->x)
			{
				psMin->x = psIn->x;
			}
			if (psIn->y < psMin->y)
			{
				psMin->y = psIn->y;
			}

			if (psIn->x > psMax->x)
			{
				psMax->x = psIn->x;
			}
			if (psIn->y > psMax->y)
			{
				psMax->y = psIn->y;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2Normalise(SFloat64Vec2* psOut, SFloat64Vec2* psV)
{
	float64	fLength;
	float64	fInvLen;

	fLength = psV->Magnitude();
	//noinspection RepeatedExpression: each vector type has its functions written out, as the types share no base.
	fInvLen = (fLength != 0.0) ? (1.0 / fLength) : 0.0;
	psOut->x = psV->x * fInvLen;
	psOut->y = psV->y * fInvLen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2InterpolatePosition(SFloat64Vec2* psVecDest, const SFloat64Vec2* psVec1, const SFloat64Vec2* psVec2, float64 fWeight)
{
	SFloat64Vec2		sVec1;
	SFloat64Vec2		sVec2;

	Float64Vec2Scale(&sVec1, psVec1, 1.0f - fWeight);
	Float64Vec2Scale(&sVec2, psVec2, fWeight);
	Float64Vec2Add(psVecDest, &sVec1, &sVec2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2InterpolateNormal(SFloat64Vec2* psVecDest, const SFloat64Vec2* psVec1, const SFloat64Vec2* psVec2, float64 fWeight)
{
	SFloat64Vec2		sVec1;
	SFloat64Vec2		sVec2;

	Float64Vec2Scale(&sVec1, psVec1, 1.0f - fWeight);
	Float64Vec2Scale(&sVec2, psVec2, fWeight);
	Float64Vec2Add(&sVec1, &sVec1, &sVec2);

	//Should possibly check for zero length vectors.
	Float64Vec2Normalise(psVecDest, &sVec1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec2RotateAboutNormalisedAxis(SFloat64Vec3* psVecDest, SFloat64Vec3 p, float64 fTheta, SFloat64Vec2 r)
{
	float64		fCosTheta;
	float64		fSinTheta;
	float64		fInvCosTheta;

	psVecDest->Zero();
	fCosTheta = cos(fTheta);
	fSinTheta = sin(fTheta);
	fInvCosTheta = 1.0f - fCosTheta;

	psVecDest->x += (fCosTheta + fInvCosTheta * r.x * r.x) * p.x;
	psVecDest->x += (fInvCosTheta * r.x * r.y ) * p.y;
	psVecDest->x += (r.y * fSinTheta) * p.z;

	psVecDest->y += (fInvCosTheta * r.x * r.y ) * p.x;
	psVecDest->y += (fCosTheta + fInvCosTheta * r.y * r.y) * p.y;
	psVecDest->y += (-r.x * fSinTheta) * p.z;

	psVecDest->z += (-r.y * fSinTheta) * p.x;
	psVecDest->z += (r.x * fSinTheta) * p.y;
	psVecDest->z += (fCosTheta) * p.z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// The counterclockwise or clockwise angle (radians) from the start to
// the end around the center, in (0, 2 pi].  Equal points are a full
// circle.
//
//////////////////////////////////////////////////////////////////////////
float64 Float64Vec2ArcSweep(SFloat64Vec2* psStart, SFloat64Vec2* psEnd, SFloat64Vec2* psCenter, bool bClockwise)
{
	float64	fStart;
	float64	fEnd;
	float64	fSweep;

	if ((psStart->x == psEnd->x) && (psStart->y == psEnd->y))
	{
		return 2 * N_PI_64;
	}

	fStart = atan2(psStart->y - psCenter->y, psStart->x - psCenter->x);
	fEnd = atan2(psEnd->y - psCenter->y, psEnd->x - psCenter->x);
	fSweep = bClockwise ? fStart - fEnd : fEnd - fStart;
	while (fSweep <= 0)
	{
		fSweep += 2 * N_PI_64;
	}
	while (fSweep > 2 * N_PI_64)
	{
		fSweep -= 2 * N_PI_64;
	}
	return fSweep;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//
// Mirror (x = -x, y = -y), then rotate (degrees counterclockwise), then
// scale, then translate.  Rotations by multiples of 90 degrees are exact.
//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec2::Transform(bool bMirrorX, bool bMirrorY, float64 fRotation, float64 fScale, SFloat64Vec2* psTranslation)
{
	float64	fCos;
	float64	fSin;
	float64	fX;
	float64	fY;

	fX = bMirrorX ? -x : x;
	fY = bMirrorY ? -y : y;
	CosSinDegrees(fRotation, &fCos, &fSin);
	x = (fX * fCos - fY * fSin) * fScale + psTranslation->x;
	y = (fX * fSin + fY * fCos) * fScale + psTranslation->y;
}

