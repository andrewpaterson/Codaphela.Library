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
#include "Float64Vec2.h"
#include "Float32Vec4.h"
#include "Float4x4.h"
#include "Float64Vec3.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec3::Normalize(void)
{
	float64 f;

	f = Magnitude();
	if (f != 0.0f)
	{
		f = 1.0f / f;
		x *= f;
		y *= f;
		z *= f;
	}
	else
	{
		x = y = z = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SFloat64Vec3::CloselyEqual(SFloat64Vec3* ps)
{
	if ((FloatEqual(x, ps->x)) &&
		(FloatEqual(y, ps->y)) &&
		(FloatEqual(z, ps->z)))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SFloat64Vec3::CloselyEqual(SFloat64Vec3* ps, float64 fTolerance)
{
	if ((FloatEqual(x, ps->x, fTolerance)) &&
		(FloatEqual(y, ps->y, fTolerance)) &&
		(FloatEqual(z, ps->z, fTolerance)))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec3::Copy(const SFloat32Vec4* ps)
{
	x = ps->x;
	y = ps->y;
	z = ps->z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec3::Copy(const SFloat64Vec3* ps)
{
	x = ps->x;
	y = ps->y;
	z = ps->z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec3::Copy(const SFloat64Vec2* ps)
{
	x = ps->x;
	y = ps->y;
	z = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec3::Fix(void)
{
	x = RoundFloat(x, (int64)BINARY_PRECISION);
	y = RoundFloat(y, (int64)BINARY_PRECISION);
	z = RoundFloat(z, (int64)BINARY_PRECISION);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SFloat64Vec3::WholeNumbers(void)
{
	int32 i[3];

	i[0] = (int)FloatWholeNumbers(x);
	i[1] = (int)FloatWholeNumbers(y);
	i[2] = (int)FloatWholeNumbers(z);

	return LargestInt(i, 3);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec3::Print(CChars* psx, int iWholeNumbers, int iDecimals)
{
	CChars		szzz;
	int			iWidth;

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
	psx->Append(',');
	szzz.Init();
	szzz.Append(z, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(']');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 Float64Vec3Dot(const SFloat64Vec3* psV1, const SFloat64Vec3* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Cross(SFloat64Vec3* psOut, const SFloat64Vec3* psV1, const SFloat64Vec3* psV2)
{
	SFloat64Vec3 v;

	v.x = psV1->y * psV2->z - psV1->z * psV2->y;
	v.y = psV1->z * psV2->x - psV1->x * psV2->z;
	v.z = psV1->x * psV2->y - psV1->y * psV2->x;

	*psOut = v;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Add(SFloat64Vec3* psOut, const SFloat64Vec3* psV1, const SFloat64Vec3* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	psOut->z = psV1->z + psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Subtract(SFloat64Vec3* psOut, const SFloat64Vec3* psV1, const SFloat64Vec3* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	psOut->z = psV1->z - psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Minimize(SFloat64Vec3* psOut, const SFloat64Vec3* psV1, const SFloat64Vec3* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z < psV2->z ? psV1->z : psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Maximize(SFloat64Vec3* psOut, const SFloat64Vec3* psV1, const SFloat64Vec3* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z > psV2->z ? psV1->z : psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Scale(SFloat64Vec3* psOut, const SFloat64Vec3* psV, float64 s)
{
	psOut->x = psV->x * s;
	psOut->y = psV->y * s;
	psOut->z = psV->z * s;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3Lerp(SFloat64Vec3* psOut, const SFloat64Vec3* psV1, const SFloat64Vec3* psV2, float64 s)
{
	psOut->x = psV1->x + s * (psV2->x - psV1->x);
	psOut->y = psV1->y + s * (psV2->y - psV1->y);
	psOut->z = psV1->z + s * (psV2->z - psV1->z);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
// psOut may be psV.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3TransformCoord(SFloat64Vec3* psOut, SFloat64Vec3* psV, SFloat4x4* psMat)
{
	float64	x;
	float64	y;
	float64	z;

	//noinspection DuplicatedCode: each vector type has its transforms written out, as the types share no base.
	x = psV->x;
	y = psV->y;
	z = psV->z;
	psOut->x = x * psMat->x.x + y * psMat->y.x + z * psMat->z.x + 1.0f * psMat->pos.x;
	psOut->y = x * psMat->x.y + y * psMat->y.y + z * psMat->z.y + 1.0f * psMat->pos.y;
	psOut->z = x * psMat->x.z + y * psMat->y.z + z * psMat->z.z + 1.0f * psMat->pos.z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
// psOut may be psV.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3* Float64Vec3TransformNormal(SFloat64Vec3* psOut, SFloat64Vec3* psV, SFloat4x4* psMat)
{
	float64	x;
	float64	y;
	float64	z;

	//noinspection DuplicatedCode: each vector type has its transforms written out, as the types share no base.
	x = psV->x;
	y = psV->y;
	z = psV->z;
	psOut->x = x * psMat->x.x + y * psMat->y.x + z * psMat->z.x;
	psOut->y = x * psMat->x.y + y * psMat->y.y + z * psMat->z.y;
	psOut->z = x * psMat->x.z + y * psMat->y.z + z * psMat->z.z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3TransformCoords(SFloat64Vec3* asOut, int iOutStride, SFloat64Vec3* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints)
{
	size		i;
	SFloat64Vec3*	psOut;
	SFloat64Vec3*	psIn;

	for (i = 0; i < iNumPoints; i++)
	{
		psOut = (SFloat64Vec3*)RemapSinglePointer(asOut, (lsize)i * iOutStride);
		psIn = (SFloat64Vec3*)RemapSinglePointer(asIn, (lsize)i * iInStride);
		Float64Vec3TransformCoord(psOut, psIn, psMat);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3TransformNormals(SFloat64Vec3* asOut, int iOutStride, SFloat64Vec3* asIn, int iInStride, SFloat4x4* psMat, size iNumPoints)
{
	size		i;
	SFloat64Vec3*	psOut;
	SFloat64Vec3*	psIn;

	for (i = 0; i < iNumPoints; i++)
	{
		psOut = (SFloat64Vec3*)RemapSinglePointer(asOut, (lsize)i * iOutStride);
		psIn = (SFloat64Vec3*)RemapSinglePointer(asIn, (lsize)i * iInStride);
		Float64Vec3TransformNormal(psOut, psIn, psMat);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3Swap(SFloat64Vec3* ps1, SFloat64Vec3* ps2)
{
	SFloat64Vec3 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3MinMax(SFloat64Vec3* psMin, SFloat64Vec3* psMax, SFloat64Vec3* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SFloat64Vec3*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SFloat64Vec3*)RemapSinglePointer(asIn, (lsize)i * iInStride);

			if (psIn->x < psMin->x)
			{
				psMin->x = psIn->x;
			}
			if (psIn->y < psMin->y)
			{
				psMin->y = psIn->y;
			}
			if (psIn->z < psMin->z)
			{
				psMin->z = psIn->z;
			}

			if (psIn->x > psMax->x)
			{
				psMax->x = psIn->x;
			}
			if (psIn->y > psMax->y)
			{
				psMax->y = psIn->y;
			}
			if (psIn->z > psMax->z)
			{
				psMax->z = psIn->z;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3Normalise(SFloat64Vec3* psOut, SFloat64Vec3* psV)
{
	float64	fLength;
	float64	fInvLen;

	fLength = psV->Magnitude();
	fInvLen = (fLength != 0.0) ? (1.0 / fLength) : 0.0;
	psOut->x = psV->x * fInvLen;
	psOut->y = psV->y * fInvLen;
	psOut->z = psV->z * fInvLen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3InterpolatePosition(SFloat64Vec3* psVecDest, const SFloat64Vec3* psVec1, const SFloat64Vec3* psVec2, float64 fWeight)
{
	SFloat64Vec3	sVec1;
	SFloat64Vec3	sVec2;

	Float64Vec3Scale(&sVec1, psVec1, 1.0f - fWeight);
	Float64Vec3Scale(&sVec2, psVec2, fWeight);
	Float64Vec3Add(psVecDest, &sVec1, &sVec2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3InterpolateNormal(SFloat64Vec3* psVecDest, const SFloat64Vec3* psVec1, const SFloat64Vec3* psVec2, float64 fWeight)
{
	SFloat64Vec3	sVec1;
	SFloat64Vec3	sVec2;

	Float64Vec3Scale(&sVec1, psVec1, 1.0f - fWeight);
	Float64Vec3Scale(&sVec2, psVec2, fWeight);
	Float64Vec3Add(&sVec1, &sVec1, &sVec2);

	//Should possibly check for zero length vectors.
	Float64Vec3Normalise(psVecDest, &sVec1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec3RotateAboutNormalisedAxis(SFloat64Vec3* psVecDest, SFloat64Vec3 p, float64 fTheta, SFloat64Vec3 r)
{
	float64		fCosTheta;
	float64		fSinTheta;
	float64		fInvCosTheta;

	psVecDest->Zero();
	fCosTheta = cos(fTheta);
	fSinTheta = sin(fTheta);
	fInvCosTheta = 1.0f - fCosTheta;

	psVecDest->x += (fCosTheta + fInvCosTheta * r.x * r.x) * p.x;
	psVecDest->x += (fInvCosTheta * r.x * r.y - r.z * fSinTheta) * p.y;
	psVecDest->x += (fInvCosTheta * r.x * r.z + r.y * fSinTheta) * p.z;

	psVecDest->y += (fInvCosTheta * r.x * r.y + r.z * fSinTheta) * p.x;
	psVecDest->y += (fCosTheta + fInvCosTheta * r.y * r.y) * p.y;
	psVecDest->y += (fInvCosTheta * r.y * r.z - r.x * fSinTheta) * p.z;

	psVecDest->z += (fInvCosTheta * r.x * r.z - r.y * fSinTheta) * p.x;
	psVecDest->z += (fInvCosTheta * r.y * r.z + r.x * fSinTheta) * p.y;
	psVecDest->z += (fCosTheta + fInvCosTheta * r.z * r.z) * p.z;
}

