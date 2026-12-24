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
#include "UInt32Vec2.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SUInt32Vec2::Print(CChars* psx, uint32 uiWholeNumbers)
{
	CChars			szzz;
	uint32			iWidth;

	if (uiWholeNumbers == MAX_UINT32)
	{
		uiWholeNumbers = WholeNumbers();
		uiWholeNumbers++;
		if (uiWholeNumbers < 2)
		{
			uiWholeNumbers = 2;
		}
	}

	iWidth = uiWholeNumbers + 1;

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
uint32 SUInt32Vec2::WholeNumbers(void)
{
	int32 i[2];

	i[0] = (int32)CountDigits((int64)x);
	i[1] = (int32)CountDigits((int64)y);

	return LargestInt(i, 2);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
//noinspection UnusedLibraryFunction: each vector type has the same functions, for the programs that use the library.
uint64 UInt32Vec2LengthSq(const SUInt32Vec2 *psV)
{
	return (uint64)psV->x * psV->x + (uint64)psV->y * psV->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SUInt32Vec2* UInt32Vec2Add(SUInt32Vec2 *psOut, const SUInt32Vec2* psV1, const SUInt32Vec2* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SUInt32Vec2* UInt32Vec2Subtract(SUInt32Vec2 *psOut, const SUInt32Vec2* psV1, const SUInt32Vec2* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SUInt32Vec2* UInt32Vec2Minimize(SUInt32Vec2 *psOut, const SUInt32Vec2* psV1, const SUInt32Vec2* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SUInt32Vec2* UInt32Vec2Maximize(SUInt32Vec2 *psOut, const SUInt32Vec2* psV1, const SUInt32Vec2* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SUInt32Vec2* UInt32Vec2Scale(SUInt32Vec2 *psOut, const SUInt32Vec2 *psV, float32 s)
{
	psOut->x = (uint32)(psV->x * s);
	psOut->y = (uint32)(psV->y * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SUInt32Vec2* UInt32Vec2Lerp(SUInt32Vec2 *psOut, const SUInt32Vec2* psV1, const SUInt32Vec2* psV2, float32 s)
{
	psOut->x = (uint32)LerpInteger(psV1->x, psV2->x, s);
	psOut->y = (uint32)LerpInteger(psV1->y, psV2->y, s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void UInt32Vec2Swap(SUInt32Vec2* ps1, SUInt32Vec2* ps2)
{
	SUInt32Vec2 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void UInt32Vec2MinMax(SUInt32Vec2* psMin, SUInt32Vec2* psMax, SUInt32Vec2* asIn, uint32 uiInStride, uint32 uiNumPoints)
{
	uint32			i;
	SUInt32Vec2*	psIn;

	if (uiNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < uiNumPoints; i++)
		{
			psIn = (SUInt32Vec2*)RemapSinglePointer(asIn, i * uiInStride);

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
void UInt32Vec2InterpolatePosition(SUInt32Vec2* psVecDest, const SUInt32Vec2* psVec1, const SUInt32Vec2* psVec2, float32 fWeight)
{
	UInt32Vec2Lerp(psVecDest, psVec1, psVec2, fWeight);
}

