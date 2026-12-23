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
#include "SizeVec2.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SSizeVec2::Print(CChars* psx, size iWholeNumbers)
{
	CChars			szzz;
	size			iWidth;

	if (iWholeNumbers == MAX_SIZE)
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
size SSizeVec2::WholeNumbers(void)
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
size SizeVec2LengthSq(const SSizeVec2 *psV)
{
	return psV->x * psV->x + psV->y * psV->y;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSizeVec2* SizeVec2Add(SSizeVec2 *psOut, const SSizeVec2* psV1, const SSizeVec2* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSizeVec2* SizeVec2Subtract(SSizeVec2 *psOut, const SSizeVec2* psV1, const SSizeVec2* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSizeVec2* SizeVec2Minimize(SSizeVec2 *psOut, const SSizeVec2* psV1, const SSizeVec2* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSizeVec2* SizeVec2Maximize(SSizeVec2 *psOut, const SSizeVec2* psV1, const SSizeVec2* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSizeVec2* SizeVec2Scale(SSizeVec2 *psOut, const SSizeVec2 *psV, float32 s)
{
	psOut->x = (size)(psV->x * s);
	psOut->y = (size)(psV->y * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SSizeVec2* SizeVec2Lerp(SSizeVec2 *psOut, const SSizeVec2* psV1, const SSizeVec2* psV2, float32 s)
{
	psOut->x = psV1->x + (size)(int64)(s * ((int64)psV2->x - (int64)psV1->x));
	psOut->y = psV1->y + (size)(int64)(s * ((int64)psV2->y - (int64)psV1->y));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SizeVec2Swap(SSizeVec2* ps1, SSizeVec2* ps2)
{
	SSizeVec2 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SizeVec2MinMax(SSizeVec2* psMin, SSizeVec2* psMax, SSizeVec2* asIn, size iInStride, size iNumPoints)
{
	size			i;
	SSizeVec2*		psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SSizeVec2*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
void SizeVec2InterpolatePosition(SSizeVec2* psVecDest, const SSizeVec2* psVec1, const SSizeVec2* psVec2, float32 fWeight)
{
	SSizeVec2		sVec1;
	SSizeVec2		sVec2;

	SizeVec2Scale(&sVec1, psVec1, 1.0f - fWeight);
	SizeVec2Scale(&sVec2, psVec2, fWeight);
	SizeVec2Add(psVecDest, &sVec1, &sVec2);
}

