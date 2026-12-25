#ifndef __INT_VEC3_H__
#define __INT_VEC3_H__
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
#include "Vec3.h"


//Three ints, x, y and z, as wide as the target's int: a point in whole units.
class SIntVec3 : public SVec3<int, longint>
{
NAMED_CLASS(SIntVec3);
public:
	using SVec3<int, longint>::SVec3;
	using SVec3<int, longint>::operator=;

	void	Print(CChars* psx, int iWholeNumbers = -1);

	int		WholeNumbers(void);
};


typedef CArrayTemplate<SIntVec3>		CArrayIntVec3;


longint 		IntVec3Dot(const SIntVec3* psV1, const SIntVec3* psV2);
SIntVec3*	IntVec3Cross(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2);
SIntVec3* 	IntVec3Add(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2);
SIntVec3* 	IntVec3Subtract(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2);
SIntVec3* 	IntVec3Minimize(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2);
SIntVec3* 	IntVec3Maximize(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2);
SIntVec3*	IntVec3Scale(SIntVec3* psOut, const SIntVec3* psV, float32 s);
SIntVec3*	IntVec3Lerp(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2, float32 s);
void		IntVec3MinMax(SIntVec3* psMin, SIntVec3* psMax, SIntVec3* asIn, int iInStride, size iNumPoints);


#endif // __INT_VEC3_H__

