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
#include "Int64Vec2.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SInt64Vec2::Print(CChars* psx, int iWholeNumbers)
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

	iWidth = iWholeNumbers + 1;

	psx->Append('[');
	szzz.Init();
	szzz.Append(x);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(',');
	szzz.Init();
	szzz.Append(y);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(']');
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SInt64Vec2::WholeNumbers(void)
{
	int32 i[2];

	i[0] = (int)CountDigits(x);
	i[1] = (int)CountDigits(y);

	return LargestInt(i, 2);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int64 Int64Vec2LengthSq(const SInt64Vec2 *psV)
{
	return psV->x * psV->x + psV->y * psV->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int64 Int64Vec2Dot(const SInt64Vec2* psV1, const SInt64Vec2* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int64 Int64Vec2Cross(const SInt64Vec2* psV1, const SInt64Vec2* psV2)
{
	return psV1->x * psV2->y - psV1->y * psV2->x;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt64Vec2* Int64Vec2Add(SInt64Vec2 *psOut, const SInt64Vec2* psV1, const SInt64Vec2* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt64Vec2* Int64Vec2Subtract(SInt64Vec2 *psOut, const SInt64Vec2* psV1, const SInt64Vec2* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt64Vec2* Int64Vec2Minimize(SInt64Vec2 *psOut, const SInt64Vec2* psV1, const SInt64Vec2* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt64Vec2* Int64Vec2Maximize(SInt64Vec2 *psOut, const SInt64Vec2* psV1, const SInt64Vec2* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt64Vec2* Int64Vec2Scale(SInt64Vec2 *psOut, const SInt64Vec2 *psV, float32 s)
{
	psOut->x = (int64)(psV->x * s);
	psOut->y = (int64)(psV->y * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt64Vec2* Int64Vec2Lerp(SInt64Vec2 *psOut, const SInt64Vec2* psV1, const SInt64Vec2* psV2, float32 s)
{
	psOut->x = psV1->x + (int64)(s * (psV2->x - psV1->x));
	psOut->y = psV1->y + (int64)(s * (psV2->y - psV1->y));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int64Vec2Swap(SInt64Vec2* ps1, SInt64Vec2* ps2)
{
	SInt64Vec2 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int64Vec2MinMax(SInt64Vec2* psMin, SInt64Vec2* psMax, SInt64Vec2* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SInt64Vec2*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SInt64Vec2*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
void Int64Vec2InterpolatePosition(SInt64Vec2* psVecDest, const SInt64Vec2* psVec1, const SInt64Vec2* psVec2, float32 fWeight)
{
	SInt64Vec2		sVec1;
	SInt64Vec2		sVec2;

	Int64Vec2Scale(&sVec1, psVec1, 1.0f - fWeight);
	Int64Vec2Scale(&sVec2, psVec2, fWeight);
	Int64Vec2Add(psVecDest, &sVec1, &sVec2);
}

