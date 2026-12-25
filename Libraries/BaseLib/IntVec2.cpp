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
//noinspection DuplicatedCode: each maths type has its functions written out, as the types share no base.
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
	return Vec2CountDigits(this);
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
	Vec2Add(psOut, psV1, psV2);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Subtract(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	Vec2Subtract(psOut, psV1, psV2);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Minimize(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	Vec2Minimize(psOut, psV1, psV2);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Maximize(SIntVec2 *psOut, const SIntVec2* psV1, const SIntVec2* psV2)
{
	Vec2Maximize(psOut, psV1, psV2);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SIntVec2* IntVec2Scale(SIntVec2 *psOut, const SIntVec2 *psV, float32 s)
{
	Vec2Scale(psOut, psV, s);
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
//noinspection DuplicatedCode: each maths type has its functions written out, as the types share no base.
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

