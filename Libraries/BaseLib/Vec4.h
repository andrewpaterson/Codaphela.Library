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
#ifndef __VEC4_H__
#define __VEC4_H__
#include "Constructable.h"
#include "IntegerHelper.h"
#include "FloatHelper.h"
#include "Vec3.h"


class CFileWriter;
class CFileReader;


//Four numbers, x, y, z and w, of one type: what a vector of four is made from.
template<class M, class N>
class SVec4
{
public:
	MSVC_ALIGN(M) M x;
	MSVC_ALIGN(M) M y;
	MSVC_ALIGN(M) M z;
	MSVC_ALIGN(M) M w;

public:
							SVec4() {};
							SVec4<M, N>(const M*);
							SVec4<M, N>(const SVec4<M, N>& v);
							SVec4<M, N>(const SVec3<M, N>& v, M w);
							SVec4<M, N>(M x, M y, M z, M w);

			SVec4<M, N>&	operator = (const SVec4<M, N>& v);
			SVec4<M, N>&	operator += (const SVec4<M, N>&);
			SVec4<M, N>&	operator -= (const SVec4<M, N>&);
			SVec4<M, N>&	operator *= (M);
			SVec4<M, N>&	operator /= (M);

			SVec4<M, N>		operator + () const;
			SVec4<M, N>		operator - () const;

			SVec4<M, N>		operator + (const SVec4<M, N>&) const;
			SVec4<M, N>		operator - (const SVec4<M, N>&) const;
			SVec4<M, N>		operator * (M) const;
			SVec4<M, N>		operator / (M) const;

			bool			operator == (const SVec4<M, N>&) const;
			bool			operator != (const SVec4<M, N>&) const;

			void			Init(M x, M y, M z, M w);
			void			Init(const SVec4<M, N>& v);
			void			Init(SVec4* pv);
			void			Zero(void);

			bool			Save(CFileWriter* pcFileWriter);
			bool			Load(CFileReader* pcFileReader);

			void			Add(const SVec4<M, N>& v);
			void			Add(SVec4<M, N>* pv);
			void			Subtract(const SVec4<M, N>& v);
			void			Subtract(SVec4<M, N>* pv);
			N				SquareMagnitude(void);
	typename SVecLength<M>::Length	Magnitude(void);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>::SVec4(const M *pf)
{
	x = pf[0];
	y = pf[1];
	z = pf[2];
	w = pf[3];
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>::SVec4(const SVec4<M, N>& v)
{
	x = v.x;
	y = v.y;
	z = v.z;
	w = v.w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>& SVec4<M, N>::operator = (const SVec4<M, N>& v)
{
	x = v.x;
	y = v.y;
	z = v.z;
	w = v.w;
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>::SVec4(const SVec3<M, N>& v, M w)
{
	x = v.x;
	y = v.y;
	z = v.z;
	this->w = w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>::SVec4(M fx, M fy, M fz, M fw)
{
	x = fx;
	y = fy;
	z = fz;
	w = fw;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>& SVec4<M, N>::operator += (const SVec4<M, N>& v)
{
	x += v.x;
	y += v.y;
	z += v.z;
	w += v.w;
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>& SVec4<M, N>::operator -= (const SVec4<M, N>& v)
{
	x -= v.x;
	y -= v.y;
	z -= v.z;
	w -= v.w;
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>& SVec4<M, N>::operator *= (M f)
{
	x *= f;
	y *= f;
	z *= f;
	w *= f;
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N>& SVec4<M, N>::operator /= (M f)
{
	M	fInv;

	//One over a whole number is 0 as a whole number.
	if ((M)0.5f == (M)0)
	{
		x /= f;
		y /= f;
		z /= f;
		w /= f;
	}
	else
	{
		fInv = (M)(1.0f / f);
		x *= fInv;
		y *= fInv;
		z *= fInv;
		w *= fInv;
	}
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> SVec4<M, N>::operator + () const
{
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> SVec4<M, N>::operator - () const
{
	return SVec4(-x, -y, -z, -w);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> SVec4<M, N>::operator + (const SVec4<M, N>& v) const
{
	return SVec4(x + v.x, y + v.y, z + v.z, w + v.w);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> SVec4<M, N>::operator - (const SVec4<M, N>& v) const
{
	return SVec4(x - v.x, y - v.y, z - v.z, w - v.w);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> SVec4<M, N>::operator * (M f) const
{
	return SVec4(x * f, y * f, z * f, w * f);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> SVec4<M, N>::operator / (M f) const
{
	SVec4<M, N>	v(*this);

	v /= f;
	return v;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec4<M, N> operator * (M f, const SVec4<M, N>& v)
{
	return SVec4<M, N>(f * v.x, f * v.y, f * v.z, f * v.w);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec4<M, N>::operator == (const SVec4<M, N>& v) const
{
	return x == v.x && y == v.y && z == v.z && w == v.w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec4<M, N>::operator != (const SVec4<M, N>& v) const
{
	return x != v.x || y != v.y || z != v.z || w != v.w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Init(M x, M y, M z, M w)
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
template<class M, class N>
void SVec4<M, N>::Init(const SVec4<M, N>& v)
{
	x = v.x;
	y = v.y;
	z = v.z;
	w = v.w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Init(SVec4* pv)
{
	x = pv->x;
	y = pv->y;
	z = pv->z;
	w = pv->w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Zero(void)
{
	x = 0.0f;
	y = 0.0f;
	z = 0.0f;
	w = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec4<M, N>::Save(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = pcFileWriter->WritePrimitive<M>(x);
	bResult &= pcFileWriter->WritePrimitive<M>(y);
	bResult &= pcFileWriter->WritePrimitive<M>(z);
	bResult &= pcFileWriter->WritePrimitive<M>(w);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec4<M, N>::Load(CFileReader* pcFileReader)
{
	bool	bResult;

	bResult = pcFileReader->ReadPrimitive<M>(&x);
	bResult &= pcFileReader->ReadPrimitive<M>(&y);
	bResult &= pcFileReader->ReadPrimitive<M>(&z);
	bResult &= pcFileReader->ReadPrimitive<M>(&w);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Add(const SVec4<M, N>& v)
{
	x += v.x;
	y += v.y;
	z += v.z;
	w += v.w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Add(SVec4<M, N>* pv)
{
	x += pv->x;
	y += pv->y;
	z += pv->z;
	w += pv->w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Subtract(const SVec4<M, N>& v)
{
	x -= v.x;
	y -= v.y;
	z -= v.z;
	w -= v.w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec4<M, N>::Subtract(SVec4<M, N>* pv)
{
	x -= pv->x;
	y -= pv->y;
	z -= pv->z;
	w -= pv->w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
typename SVecLength<M>::Length SVec4<M, N>::Magnitude(void)
{
	typedef typename SVecLength<M>::Sum		Sum;

	return (typename SVecLength<M>::Length)SquareRoot((Sum)x * (Sum)x + (Sum)y * (Sum)y + (Sum)z * (Sum)z + (Sum)w * (Sum)w);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
N SVec4<M, N>::SquareMagnitude(void)
{
	return (N)x * (N)x + (N)y * (N)y + (N)z * (N)z + (N)w * (N)w;
}


//////////////////////////////////////////////////////////////////////////
//
// What the vectors of each type (SFloat32Vec4, SInt32Vec4...) have in common.
// psOut may be psV1 or psV2.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec4Add(SVec4<M, N>* psOut, const SVec4<M, N>* psV1, const SVec4<M, N>* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	psOut->z = psV1->z + psV2->z;
	psOut->w = psV1->w + psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec4Subtract(SVec4<M, N>* psOut, const SVec4<M, N>* psV1, const SVec4<M, N>* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	psOut->z = psV1->z - psV2->z;
	psOut->w = psV1->w - psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec4Minimize(SVec4<M, N>* psOut, const SVec4<M, N>* psV1, const SVec4<M, N>* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z < psV2->z ? psV1->z : psV2->z;
	psOut->w = psV1->w < psV2->w ? psV1->w : psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec4Maximize(SVec4<M, N>* psOut, const SVec4<M, N>* psV1, const SVec4<M, N>* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z > psV2->z ? psV1->z : psV2->z;
	psOut->w = psV1->w > psV2->w ? psV1->w : psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
void Vec4Scale(SVec4<M, N>* psOut, const SVec4<M, N>* psV, S s)
{
	psOut->x = (M)(psV->x * s);
	psOut->y = (M)(psV->y * s);
	psOut->z = (M)(psV->z * s);
	psOut->w = (M)(psV->w * s);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
void Vec4Lerp(SVec4<M, N>* psOut, const SVec4<M, N>* psV1, const SVec4<M, N>* psV2, S s)
{
	psOut->x = (M)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (M)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (M)(psV1->z + s * (psV2->z - psV1->z));
	psOut->w = (M)(psV1->w + s * (psV2->w - psV1->w));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool Vec4CloselyEqual(const SVec4<M, N>* psV1, const SVec4<M, N>* psV2)
{
	return FloatEqual(psV1->x, psV2->x) && FloatEqual(psV1->y, psV2->y) && FloatEqual(psV1->z, psV2->z) && FloatEqual(psV1->w, psV2->w);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
bool Vec4CloselyEqual(const SVec4<M, N>* psV1, const SVec4<M, N>* psV2, S fTolerance)
{
	return FloatEqual(psV1->x, psV2->x, fTolerance) && FloatEqual(psV1->y, psV2->y, fTolerance) && FloatEqual(psV1->z, psV2->z, fTolerance) && FloatEqual(psV1->w, psV2->w, fTolerance);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits before the point of the number with the most, for floats.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
int Vec4WholeNumbers(const SVec4<M, N>* psV)
{
	int32	i[4];

	i[0] = (int32)FloatWholeNumbers(psV->x);
	i[1] = (int32)FloatWholeNumbers(psV->y);
	i[2] = (int32)FloatWholeNumbers(psV->z);
	i[3] = (int32)FloatWholeNumbers(psV->w);

	return LargestInt(i, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits of the number with the most, for integers.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
int Vec4CountDigits(const SVec4<M, N>* psV)
{
	int32	i[4];

	i[0] = (int32)CountDigits(psV->x);
	i[1] = (int32)CountDigits(psV->y);
	i[2] = (int32)CountDigits(psV->z);
	i[3] = (int32)CountDigits(psV->w);

	return LargestInt(i, 4);
}


#endif // __VEC4_H__

