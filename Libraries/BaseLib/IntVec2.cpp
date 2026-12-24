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
#include "IntVec2.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SIntVec2::Print(CChars* psx, int iWholeNumbers)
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
int SIntVec2::WholeNumbers(void)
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
longint IntVec2LengthSq(const SIntVec2 *psV)
{
	return (longint)psV->x * psV->x + (longint)psV->y * psV->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
longint IntVec2Dot(const SIntVec2* psV1, const SIntVec2* psV2)
{
	return (longint)psV1->x * psV2->x + (longint)psV1->y * psV2->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
longint IntVec2Cross(const SIntVec2* psV1, const SIntVec2* psV2)
{
	return (longint)psV1->x * psV2->y - (longint)psV1->y * psV2->x;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Add(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Subtract(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Minimize(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Maximize(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Scale(SIntVec2 *psOut, const SIntVec2 *psV, float32 s)
{
	psOut->x = (int)(psV->x * s);
	psOut->y = (int)(psV->y * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Lerp(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2, float32 s)
{
	//noinspection RepeatedExpression: each vector type has its functions written out, as the types share no base.
	psOut->x = (int)LerpInteger(psV1->x, psV2->x, s);
	psOut->y = (int)LerpInteger(psV1->y, psV2->y, s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void IntVec2Swap(SIntVec2* ps1, SIntVec2* ps2)
{
	SIntVec2 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void IntVec2MinMax(SIntVec2* psMin, SIntVec2* psMax, SIntVec2* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SIntVec2*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SIntVec2*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
void IntVec2InterpolatePosition(SIntVec2* psVecDest, const SIntVec2* psVec1, const SIntVec2* psVec2, float32 fWeight)
{
	IntVec2Lerp(psVecDest, psVec1, psVec2, fWeight);
}

