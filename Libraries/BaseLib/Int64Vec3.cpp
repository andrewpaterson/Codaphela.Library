#include "Numbers.h"
#include "Int64Vec3.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SInt64Vec3::Print(CChars* psx, int iWholeNumbers)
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
	psx->Append(',');
	szzz.Init();
	szzz.Append(z);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(']');
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SInt64Vec3::WholeNumbers(void)
{
	int32 i[3];

	i[0] = (int)CountDigits(x);
	i[1] = (int)CountDigits(y);
	i[2] = (int)CountDigits(z);

	return LargestInt(i, 3);
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int64 Int64Vec3Dot(const SInt64Vec3* psV1, const SInt64Vec3* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Cross(SInt64Vec3* psOut, const SInt64Vec3* psV1, const SInt64Vec3* psV2)
{
	SInt64Vec3 v;

	v.x = psV1->y * psV2->z - psV1->z * psV2->y;
	v.y = psV1->z * psV2->x - psV1->x * psV2->z;
	v.z = psV1->x * psV2->y - psV1->y * psV2->x;

	*psOut = v;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Add(SInt64Vec3* psOut, const SInt64Vec3* psV1, const SInt64Vec3* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	psOut->z = psV1->z + psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Subtract(SInt64Vec3* psOut, const SInt64Vec3* psV1, const SInt64Vec3* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	psOut->z = psV1->z - psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Minimize(SInt64Vec3* psOut, const SInt64Vec3* psV1, const SInt64Vec3* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z < psV2->z ? psV1->z : psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Maximize(SInt64Vec3* psOut, const SInt64Vec3* psV1, const SInt64Vec3* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z > psV2->z ? psV1->z : psV2->z;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Scale(SInt64Vec3 *psOut, const SInt64Vec3 *psV, float32 s)
{
	psOut->x = (int64)(psV->x * s);
	psOut->y = (int64)(psV->y * s);
	psOut->z = (int64)(psV->z * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt64Vec3* Int64Vec3Lerp(SInt64Vec3 *psOut, const SInt64Vec3 *psV1, const SInt64Vec3 *psV2, float32 s)
{
	psOut->x = (int64)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (int64)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (int64)(psV1->z + s * (psV2->z - psV1->z));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int64Vec3Swap(SInt64Vec3* ps1, SInt64Vec3* ps2)
{
	SInt64Vec3 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int64Vec3MinMax(SInt64Vec3* psMin, SInt64Vec3* psMax, SInt64Vec3* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SInt64Vec3*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SInt64Vec3*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int64Vec3InterpolatePosition(SInt64Vec3* psVecDest, const SInt64Vec3* psVec1, const SInt64Vec3* psVec2, float32 fWeight)
{
	SInt64Vec3	sVec1;
	SInt64Vec3	sVec2;

	Int64Vec3Scale(&sVec1, psVec1, 1.0f - fWeight);
	Int64Vec3Scale(&sVec2, psVec2, fWeight);
	Int64Vec3Add(psVecDest, &sVec1, &sVec2);
}

