#pragma once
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
#ifndef __VEC2_H__
#define __VEC2_H__
#include "Define.h"
#include "FileWriter.h"
#include "FileReader.h"
#include "Constructable.h"
#include "IntegerHelper.h"
#include "FloatHelper.h"


//Two numbers, x and y, of one type: what every vector of two is made from.
//Design page: Docs/libraries/baselib/geometry.md
template<class M, class N>
class SVec2
{
public:
	MSVC_ALIGN(M) M x;
	MSVC_ALIGN(M) M y;

public:
							SVec2() {};
							SVec2<M, N>(const M*);
							SVec2<M, N>(const SVec2<M, N>& v);
							SVec2<M, N>(M x, M y);

			SVec2<M, N>&	operator = (const SVec2<M, N>& v);
			SVec2<M, N>&	operator += (const SVec2<M, N>&);
			SVec2<M, N>&	operator -= (const SVec2<M, N>&);
			SVec2<M, N>&	operator *= (M);
			SVec2<M, N>&	operator /= (M);

			SVec2<M, N>		operator + () const;
			SVec2<M, N>		operator - () const;

			SVec2<M, N>		operator + (const SVec2<M, N>&) const;
			SVec2<M, N>		operator - (const SVec2<M, N>&) const;
			SVec2<M, N>		operator * (M) const;
			SVec2<M, N>		operator / (M) const;

			bool			operator == (const SVec2<M, N>&) const;
			bool			operator != (const SVec2<M, N>&) const;

			void			Init(M x, M y);
			void			Init(const SVec2<M, N>& v);
			void			Init(SVec2* pv);
			void			Zero(void);

			bool			Save(CFileWriter* pcFileWriter);
			bool			Load(CFileReader* pcFileReader);

			void			Add(const SVec2<M, N>& v);
			void			Add(SVec2<M, N>* pv);
			void			Subtract(const SVec2<M, N>& v);
			void			Subtract(SVec2<M, N>* pv);
			N				SquareMagnitude(void);
	typename SVecLength<M>::Length	Magnitude(void);
			void			Maximise(const SVec2<M, N>& v);
			void			Maximise(SVec2<M, N>* pv);
			void			Maximise(M x, M y);
			bool			Contains(M x, M y);
};


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N>::SVec2(const M* pf)
{
	x = pf[0];
	y = pf[1];
}

template<class M, class N>
SVec2<M, N>::SVec2(const SVec2<M, N>& v)
{
	x = v.x;
	y = v.y;
}

template<class M, class N>
SVec2<M, N>& SVec2<M, N>::operator = (const SVec2<M, N>& v)
{
	x = v.x;
	y = v.y;
	return *this;
}

template<class M, class N>
SVec2<M, N>::SVec2(M fx, M fy)
{
	x = fx;
	y = fy;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N>& SVec2<M, N>::operator += (const SVec2<M, N>& v)
{
	x += v.x;
	y += v.y;
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N>& SVec2<M, N>::operator -= (const SVec2<M, N>& v)
{
	x -= v.x;
	y -= v.y;
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N>& SVec2<M, N>::operator *= (M f)
{
	x *= f;
	y *= f;
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N>& SVec2<M, N>::operator /= (M f)
{
	M	fInv;

	//One over a whole number is 0 as a whole number.
	if ((M)0.5f == (M)0)
	{
		//noinspection RepeatedExpression: how each size of vector divides; they share no base.
		x /= f;
		y /= f;
	}
	else
	{
		fInv = (M)(1.0f / f);
		x *= fInv;
		y *= fInv;
	}
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> SVec2<M, N>::operator + () const
{
	return *this;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> SVec2<M, N>::operator - () const
{
	return SVec2(-x, -y);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> SVec2<M, N>::operator + (const SVec2<M, N>& v) const
{
	return SVec2(x + v.x, y + v.y);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> SVec2<M, N>::operator - (const SVec2<M, N>& v) const
{
	return SVec2(x - v.x, y - v.y);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> SVec2<M, N>::operator * (M f) const
{
	return SVec2(x * f, y * f);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> SVec2<M, N>::operator / (M f) const
{
	SVec2<M, N>	v(*this);

	v /= f;
	return v;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
SVec2<M, N> operator * (M f, const SVec2<M, N>& v)
{
	return SVec2<M, N>(f * v.x, f * v.y);
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec2<M, N>::operator == (const SVec2<M, N>& v) const
{
	return x == v.x && y == v.y;
}

//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec2<M, N>::operator != (const SVec2<M, N>& v) const
{
	return x != v.x || y != v.y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Init(M x, M y)
{
	this->x = x;
	this->y = y;
}


template<class M, class N>
void SVec2<M, N>::Init(const SVec2<M, N>& v)
{
	x = v.x;
	y = v.y;
}


template<class M, class N>
void SVec2<M, N>::Init(SVec2* pv)
{
	x = pv->x;
	y = pv->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Zero(void)
{
	x = 0;
	y = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec2<M, N>::Save(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = pcFileWriter->WritePrimitive<M>(x);
	bResult &= pcFileWriter->WritePrimitive<M>(y);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec2<M, N>::Load(CFileReader* pcFileReader)
{
	bool	bResult;

	bResult = pcFileReader->ReadPrimitive<M>(&x);
	bResult &= pcFileReader->ReadPrimitive<M>(&y);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Add(const SVec2<M, N>& v)
{
	x += v.x;
	y += v.y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Add(SVec2<M, N>* pv)
{
	x += pv->x;
	y += pv->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Subtract(const SVec2<M, N>& v)
{
	x -= v.x;
	y -= v.y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Subtract(SVec2<M, N>* pv)
{
	x -= pv->x;
	y -= pv->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
N SVec2<M, N>::SquareMagnitude(void)
{
	return (N)x*(N)x + (N)y*(N)y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
typename SVecLength<M>::Length SVec2<M, N>::Magnitude(void)
{
	typedef typename SVecLength<M>::Sum		Sum;

	return (typename SVecLength<M>::Length)SquareRoot((Sum)x * (Sum)x + (Sum)y * (Sum)y);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Maximise(const SVec2<M, N>& v)
{
	Maximise(v.x, v.y);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Maximise(SVec2<M, N>* pv)
{
	Maximise(pv->x, pv->y);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
void SVec2<M, N>::Maximise(M x, M y)
{
	if (x > this->x)
	{
		this->x = x;
	}
	if (y > this->y)
	{
		this->y = y;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool SVec2<M, N>::Contains(M x, M y)
{
	if ((x >= 0) && (y >= 0) && (x < this->x) && (y < this->y))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What the vectors of each type (SFloat32Vec2, SInt32Vec2...) have in common.
// psOut may be psV1 or psV2.
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N>
void Vec2Add(SVec2<M, N>* psOut, const SVec2<M, N>* psV1, const SVec2<M, N>* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N>
void Vec2Subtract(SVec2<M, N>* psOut, const SVec2<M, N>* psV1, const SVec2<M, N>* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N>
void Vec2Minimize(SVec2<M, N>* psOut, const SVec2<M, N>* psV1, const SVec2<M, N>* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N>
void Vec2Maximize(SVec2<M, N>* psOut, const SVec2<M, N>* psV1, const SVec2<M, N>* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N, class S>
void Vec2Scale(SVec2<M, N>* psOut, const SVec2<M, N>* psV, S s)
{
	psOut->x = (M)(psV->x * s);
	psOut->y = (M)(psV->y * s);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N, class S>
void Vec2Lerp(SVec2<M, N>* psOut, const SVec2<M, N>* psV1, const SVec2<M, N>* psV2, S s)
{
	psOut->x = (M)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (M)(psV1->y + s * (psV2->y - psV1->y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N>
bool Vec2CloselyEqual(const SVec2<M, N>* psV1, const SVec2<M, N>* psV2)
{
	return FloatEqual(psV1->x, psV2->x) && FloatEqual(psV1->y, psV2->y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, class N, class S>
bool Vec2CloselyEqual(const SVec2<M, N>* psV1, const SVec2<M, N>* psV2, S fTolerance)
{
	return FloatEqual(psV1->x, psV2->x, fTolerance) && FloatEqual(psV1->y, psV2->y, fTolerance);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits before the point of the number with the most, for floats.
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N>
int Vec2WholeNumbers(const SVec2<M, N>* psV)
{
	int32	i[2];

	i[0] = (int32)FloatWholeNumbers(psV->x);
	i[1] = (int32)FloatWholeNumbers(psV->y);

	return LargestInt(i, 2);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits of the number with the most, for integers.
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedExpression: a vector of three's and of four's first two numbers are done the same, each its own struct.
template<class M, class N>
int Vec2CountDigits(const SVec2<M, N>* psV)
{
	int32	i[2];

	i[0] = (int32)CountDigits(psV->x);
	i[1] = (int32)CountDigits(psV->y);

	return LargestInt(i, 2);
}


#endif // __VEC2_H__

