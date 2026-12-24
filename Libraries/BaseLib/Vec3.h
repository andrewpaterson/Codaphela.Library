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
#ifndef __VEC3_H__
#define __VEC3_H__
#include "Constructable.h"
#include "IntegerHelper.h"
#include "FloatHelper.h"


class CFileWriter;
class CFileReader;


//Three numbers, x, y and z, of one type: what every vector of three is made from.
template<class M, class N>
class SVec3
{
public:
	MSVC_ALIGN(M) M x;
	MSVC_ALIGN(M) M y;
	MSVC_ALIGN(M) M z;

public:
							SVec3() {};
							SVec3<M, N>(const M*);
							SVec3<M, N>(const SVec3<M, N>& v);
							SVec3<M, N>(M x, M y, M z);

			SVec3<M, N>&	operator = (const SVec3<M, N>& v);
			SVec3<M, N>&	operator += (const SVec3<M, N>&);
			SVec3<M, N>&	operator -= (const SVec3<M, N>&);
			SVec3<M, N>&	operator *= (M);
			SVec3<M, N>&	operator /= (M);

			SVec3<M, N>		operator + () const;
			SVec3<M, N>		operator - () const;

			SVec3<M, N>		operator + (const SVec3<M, N>&) const;
			SVec3<M, N>		operator - (const SVec3<M, N>&) const;
			SVec3<M, N>		operator * (M) const;
			SVec3<M, N>		operator / (M) const;

			bool			operator == (const SVec3<M, N>&) const;
			bool			operator != (const SVec3<M, N>&) const;

			void			Init(M x, M y, M z);
			void			Init(const SVec3<M, N>& v);
			void			Init(SVec3* pv);
			void			Zero(void);

			bool			Save(CFileWriter* pcFileWriter);
			bool			Load(CFileReader* pcFileReader);

			void			Add(const SVec3<M, N>& v);
			void			Add(SVec3<M, N>* pv);
			void			Subtract(const SVec3<M, N>& v);
			void			Subtract(SVec3<M, N>* pv);
			N				SquareMagnitude(void);
	typename SVecLength<M>::Length	Magnitude(void);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>::SVec3(const M* pf)
{
	x = pf[0];
	y = pf[1];
	z = pf[2];
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>::SVec3(const SVec3<M, N>& v)
{
	x = v.x;
	y = v.y;
	z = v.z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>& SVec3<M, N>::operator = (const SVec3<M, N>& v)
{
	x = v.x;
	y = v.y;
	z = v.z;
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>::SVec3(M x, M y, M z)
{
	this->x = x;
	this->y = y;
	this->z = z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>& SVec3<M, N>::operator += (const SVec3<M, N>& v)
{
	x += v.x;
	y += v.y;
	z += v.z;
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>& SVec3<M, N>::operator -= (const SVec3<M, N>& v)
{
	x -= v.x;
	y -= v.y;
	z -= v.z;
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>& SVec3<M, N>::operator *= (M f)
{
	x *= f;
	y *= f;
	z *= f;
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N>& SVec3<M, N>::operator /= (M f)
{
	M	fInv;

	//One over a whole number is 0 as a whole number.
	if ((M)0.5f == (M)0)
	{
		x /= f;
		y /= f;
		z /= f;
	}
	else
	{
		fInv = (M)(1.0f / f);
		x *= fInv;
		y *= fInv;
		z *= fInv;
	}
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> SVec3<M, N>::operator + () const
{
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> SVec3<M, N>::operator - () const
{
	return SVec3(-x, -y, -z);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> SVec3<M, N>::operator + (const SVec3<M, N>& v) const
{
	return SVec3(x + v.x, y + v.y, z + v.z);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> SVec3<M, N>::operator - (const SVec3<M, N>& v) const
{
	return SVec3(x - v.x, y - v.y, z - v.z);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> SVec3<M, N>::operator * (M f) const
{
	return SVec3(x * f, y * f, z * f);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> SVec3<M, N>::operator / (M f) const
{
	SVec3<M, N>	v(*this);

	v /= f;
	return v;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec3<M, N> operator * (M f, const SVec3<M, N>& v)
{
	return SVec3<M, N>(f * v.x, f * v.y, f * v.z);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec3<M, N>::operator == (const SVec3<M, N>& v) const
{
	return x == v.x && y == v.y && z == v.z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec3<M, N>::operator != (const SVec3<M, N>& v) const
{
	return x != v.x || y != v.y || z != v.z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Init(M x, M y, M z)
{
	this->x = x;
	this->y = y;
	this->z = z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Init(const SVec3<M, N>& v)
{
	x = v.x;
	y = v.y;
	z = v.z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Init(SVec3<M, N>* pv)
{
	x = pv->x;
	y = pv->y;
	z = pv->z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Zero(void)
{
	x = y = z = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Add(const SVec3<M, N>& v)
{
	x += v.x;
	y += v.y;
	z += v.z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Add(SVec3<M, N>* pv)
{
	x += pv->x;
	y += pv->y;
	z += pv->z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Subtract(const SVec3<M, N>& v)
{
	x -= v.x;
	y -= v.y;
	z -= v.z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec3<M, N>::Subtract(SVec3<M, N>* pv)
{
	x -= pv->x;
	y -= pv->y;
	z -= pv->z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
typename SVecLength<M>::Length SVec3<M, N>::Magnitude(void)
{
	typedef typename SVecLength<M>::Sum		Sum;

	return (typename SVecLength<M>::Length)SquareRoot((Sum)x * (Sum)x + (Sum)y * (Sum)y + (Sum)z * (Sum)z);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
N SVec3<M, N>::SquareMagnitude(void)
{
	return (N)x*(N)x + (N)y*(N)y + (N)z*(N)z;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec3<M, N>::Save(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = pcFileWriter->WritePrimitive<M>(x);
	bResult &= pcFileWriter->WritePrimitive<M>(y);
	bResult &= pcFileWriter->WritePrimitive<M>(z);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec3<M, N>::Load(CFileReader* pcFileReader)
{
	bool	bResult;

	bResult = pcFileReader->ReadPrimitive<M>(&x);
	bResult &= pcFileReader->ReadPrimitive<M>(&y);
	bResult &= pcFileReader->ReadPrimitive<M>(&z);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What the vectors of each type (SFloat32Vec3, SInt32Vec3...) have in common.
// psOut may be psV1 or psV2.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec3Add(SVec3<M, N>* psOut, const SVec3<M, N>* psV1, const SVec3<M, N>* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	psOut->z = psV1->z + psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec3Subtract(SVec3<M, N>* psOut, const SVec3<M, N>* psV1, const SVec3<M, N>* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	psOut->z = psV1->z - psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec3Minimize(SVec3<M, N>* psOut, const SVec3<M, N>* psV1, const SVec3<M, N>* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z < psV2->z ? psV1->z : psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void Vec3Maximize(SVec3<M, N>* psOut, const SVec3<M, N>* psV1, const SVec3<M, N>* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z > psV2->z ? psV1->z : psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
void Vec3Scale(SVec3<M, N>* psOut, const SVec3<M, N>* psV, S s)
{
	psOut->x = (M)(psV->x * s);
	psOut->y = (M)(psV->y * s);
	psOut->z = (M)(psV->z * s);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
void Vec3Lerp(SVec3<M, N>* psOut, const SVec3<M, N>* psV1, const SVec3<M, N>* psV2, S s)
{
	psOut->x = (M)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (M)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (M)(psV1->z + s * (psV2->z - psV1->z));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool Vec3CloselyEqual(const SVec3<M, N>* psV1, const SVec3<M, N>* psV2)
{
	return FloatEqual(psV1->x, psV2->x) && FloatEqual(psV1->y, psV2->y) && FloatEqual(psV1->z, psV2->z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
bool Vec3CloselyEqual(const SVec3<M, N>* psV1, const SVec3<M, N>* psV2, S fTolerance)
{
	return FloatEqual(psV1->x, psV2->x, fTolerance) && FloatEqual(psV1->y, psV2->y, fTolerance) && FloatEqual(psV1->z, psV2->z, fTolerance);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits before the point of the number with the most, for floats.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
int Vec3WholeNumbers(const SVec3<M, N>* psV)
{
	int32	i[3];

	i[0] = (int32)FloatWholeNumbers(psV->x);
	i[1] = (int32)FloatWholeNumbers(psV->y);
	i[2] = (int32)FloatWholeNumbers(psV->z);

	return LargestInt(i, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits of the number with the most, for integers.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
int Vec3CountDigits(const SVec3<M, N>* psV)
{
	int32	i[3];

	i[0] = (int32)CountDigits(psV->x);
	i[1] = (int32)CountDigits(psV->y);
	i[2] = (int32)CountDigits(psV->z);

	return LargestInt(i, 3);
}


#endif // __VEC3_H__

