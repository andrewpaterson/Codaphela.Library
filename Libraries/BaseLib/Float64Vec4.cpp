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
#include "Float64Vec3.h"
#include "Double4x4.h"
#include "Float64Vec4.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4::SFloat64Vec4(float64 x, float64 y, float64 z, float64 w)
{
	this->x = x;
	this->y = y;
	this->z = z;
	this->w = w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec4::Normalize(void)
{
	float64 f;

	f = Magnitude();
	if (f != 0.0f)
	{
		f = 1.0f / f;
		x *= f;
		y *= f;
		z *= f;
		w *= f;
	}
	else
	{
		x = y = z = w = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SFloat64Vec4::CloselyEqual(SFloat64Vec4* ps)
{
	if ((FloatEqual(x, ps->x)) &&
		(FloatEqual(y, ps->y)) &&
		(FloatEqual(z, ps->z)) &&
		(FloatEqual(w, ps->w)))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool SFloat64Vec4::CloselyEqual(SFloat64Vec4* ps, float64 fTolerance)
{
	if ((FloatEqual(x, ps->x, fTolerance)) &&
		(FloatEqual(y, ps->y, fTolerance)) &&
		(FloatEqual(z, ps->z, fTolerance)) &&
		(FloatEqual(w, ps->w, fTolerance)))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec4::Copy(const SFloat64Vec4* ps)
{
	x = ps->x;
	y = ps->y;
	z = ps->z;
	w = ps->w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec4::Copy(const SFloat64Vec3* ps)
{
	x = ps->x;
	y = ps->y;
	z = ps->z;
	w = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec4::Copy(const SFloat64Vec2* ps)
{
	x = ps->x;
	y = ps->y;
	z = 0.0f;
	w = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec4::Fix(void)
{
	x = RoundFloat(x, (int64)BINARY_PRECISION);
	y = RoundFloat(y, (int64)BINARY_PRECISION);
	z = RoundFloat(z, (int64)BINARY_PRECISION);
	w = RoundFloat(w, (int64)BINARY_PRECISION);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SFloat64Vec4::WholeNumbers(void)
{
	int32 i[4];

	i[0] = (int)FloatWholeNumbers(x);
	i[1] = (int)FloatWholeNumbers(y);
	i[2] = (int)FloatWholeNumbers(z);
	i[3] = (int)FloatWholeNumbers(w);

	return LargestInt(i, 4);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SFloat64Vec4::Print(CChars* psz, int iWholeNumbers, int iDecimals)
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

	psz->Append('[');
	szzz.Init();
	szzz.Append(x, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psz->Append(szzz);
	psz->Append(',');
	szzz.Clear();
	szzz.Append(y, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psz->Append(szzz);
	psz->Append(',');
	szzz.Clear();
	szzz.Append(z, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psz->Append(szzz);
	psz->Append(',');
	szzz.Clear();
	szzz.Append(w, iDecimals);
	szzz.RightAlign(' ', iWidth);
	psz->Append(szzz);
	psz->Append(']');
	szzz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 Float64Vec4Dot(const SFloat64Vec4 *psV1, const SFloat64Vec4 *psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z + psV1->w * psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4Add(SFloat64Vec4 *psOut, const SFloat64Vec4 *psV1, const SFloat64Vec4 *psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	psOut->z = psV1->z + psV2->z;
	psOut->w = psV1->w + psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4Subtract(SFloat64Vec4 *psOut, const SFloat64Vec4 *psV1, const SFloat64Vec4 *psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	psOut->z = psV1->z - psV2->z;
	psOut->w = psV1->w - psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4Minimize(SFloat64Vec4 *psOut, const SFloat64Vec4 *psV1, const SFloat64Vec4 *psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z < psV2->z ? psV1->z : psV2->z;
	psOut->w = psV1->w < psV2->w ? psV1->w : psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4Maximize(SFloat64Vec4 *psOut, const SFloat64Vec4 *psV1, const SFloat64Vec4 *psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z > psV2->z ? psV1->z : psV2->z;
	psOut->w = psV1->w > psV2->w ? psV1->w : psV2->w;
	return psOut;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4Scale(SFloat64Vec4 *psOut, const SFloat64Vec4 *psV, float64 s)
{
	psOut->x = psV->x * s;
	psOut->y = psV->y * s;
	psOut->z = psV->z * s;
	psOut->w = psV->w * s;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4Lerp(SFloat64Vec4 *psOut, const SFloat64Vec4 *psV1, const SFloat64Vec4 *psV2, float64 s)
{
	psOut->x = psV1->x + s * (psV2->x - psV1->x);
	psOut->y = psV1->y + s * (psV2->y - psV1->y);
	psOut->z = psV1->z + s * (psV2->z - psV1->z);
	psOut->w = psV1->w + s * (psV2->w - psV1->w);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
// psOut may be psV.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4TransformCoord(SFloat64Vec4* psOut, SFloat64Vec4* psV, SDouble4x4* psMat)
{
	float64	x;
	float64	y;
	float64	z;
	float64	w;

	//noinspection DuplicatedCode: each vector type has its transforms written out, as the types share no base.
	x = psV->x;
	y = psV->y;
	z = psV->z;
	w = psV->w;
	psOut->x = x * psMat->x.x + y * psMat->y.x + z * psMat->z.x + w * psMat->pos.x;
	psOut->y = x * psMat->x.y + y * psMat->y.y + z * psMat->z.y + w * psMat->pos.y;
	psOut->z = x * psMat->x.z + y * psMat->y.z + z * psMat->z.z + w * psMat->pos.z;
	psOut->w = x * psMat->x.w + y * psMat->y.w + z * psMat->z.w + w * psMat->pos.w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
// psOut may be psV.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec4* Float64Vec4TransformNormal(SFloat64Vec4* psOut, SFloat64Vec4* psV, SDouble4x4* psMat)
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
	psOut->w = 0.0f;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4TransformCoords(SFloat64Vec4* asOut, int iOutStride, SFloat64Vec4* asIn, int iInStride, SDouble4x4* psMat, size iNumPoints)
{
	size			i;
	SFloat64Vec4*	psOut;
	SFloat64Vec4*	psIn;

	for (i = 0; i < iNumPoints; i++)
	{
		psOut = (SFloat64Vec4*)RemapSinglePointer(asOut, (lsize)i * iOutStride);
		psIn = (SFloat64Vec4*)RemapSinglePointer(asIn, (lsize)i * iInStride);
		Float64Vec4TransformCoord(psOut, psIn, psMat);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4TransformNormals(SFloat64Vec4* asOut, int iOutStride, SFloat64Vec4* asIn, int iInStride, SDouble4x4* psMat, size iNumPoints)
{
	size		i;
	SFloat64Vec4*	psOut;
	SFloat64Vec4*	psIn;

	for (i = 0; i < iNumPoints; i++)
	{
		psOut = (SFloat64Vec4*)RemapSinglePointer(asOut, (lsize)i * iOutStride);
		psIn = (SFloat64Vec4*)RemapSinglePointer(asIn, (lsize)i * iInStride);
		Float64Vec4TransformNormal(psOut, psIn, psMat);
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4MinMax(SFloat64Vec4* psMin, SFloat64Vec4* psMax, SFloat64Vec4* asIn, int iInStride, size iNumPoints)
{
	size			i;
	SFloat64Vec4*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SFloat64Vec4*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
			if (psIn->w < psMin->w)
			{
				psMin->w = psIn->w;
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
			if (psIn->w > psMax->w)
			{
				psMax->w = psIn->w;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4Normalise(SFloat64Vec4 *psOut, SFloat64Vec4 *psV)
{
	float64	fLength;
	float64	fInvLen;

	//noinspection DuplicatedCode: each vector type has its functions written out, as the types share no base.
	fLength = psV->Magnitude();
	fInvLen = (fLength != 0.0) ? (1.0 / fLength) : 0.0;
	psOut->x = psV->x * fInvLen;
	psOut->y = psV->y * fInvLen;
	psOut->z = psV->z * fInvLen;
	psOut->w = psV->w * fInvLen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4InterpolatePosition(SFloat64Vec4* psVecDest, const SFloat64Vec4* psVec1, const SFloat64Vec4* psVec2, float64 fWeight)
{
	SFloat64Vec4	sVec1;
	SFloat64Vec4	sVec2;

	Float64Vec4Scale(&sVec1, psVec1, 1.0f - fWeight);
	Float64Vec4Scale(&sVec2, psVec2, fWeight);
	Float64Vec4Add(psVecDest, &sVec1, &sVec2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4InterpolateNormal(SFloat64Vec4* psVecDest, const SFloat64Vec4* psVec1, const SFloat64Vec4* psVec2, float64 fWeight)
{
	SFloat64Vec4	sVec1;
	SFloat64Vec4	sVec2;

	Float64Vec4Scale(&sVec1, psVec1, 1.0f - fWeight);
	Float64Vec4Scale(&sVec2, psVec2, fWeight);
	Float64Vec4Add(&sVec1, &sVec1, &sVec2);

	//Should possibly check for zero length vectors.
	Float64Vec4Normalise(psVecDest, &sVec1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Float64Vec4Swap(SFloat64Vec4* ps1, SFloat64Vec4* ps2)
{
	SFloat64Vec4 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}

