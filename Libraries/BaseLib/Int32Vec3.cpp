#include "Numbers.h"
#include "Int32Vec3.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SInt32Vec3::Print(CChars* psx, int iWholeNumbers)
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
int SInt32Vec3::WholeNumbers(void)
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
int32 Int32Vec3Dot(const SInt32Vec3* psV1, const SInt32Vec3* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3* Int32Vec3Cross(SInt32Vec3* psOut, const SInt32Vec3* psV1, const SInt32Vec3* psV2)
{
	SInt32Vec3 v;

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
SInt32Vec3* Int32Vec3Add(SInt32Vec3* psOut, const SInt32Vec3* psV1, const SInt32Vec3* psV2)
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
SInt32Vec3* Int32Vec3Subtract(SInt32Vec3* psOut, const SInt32Vec3* psV1, const SInt32Vec3* psV2)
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
SInt32Vec3* Int32Vec3Minimize(SInt32Vec3* psOut, const SInt32Vec3* psV1, const SInt32Vec3* psV2)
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
SInt32Vec3* Int32Vec3Maximize(SInt32Vec3* psOut, const SInt32Vec3* psV1, const SInt32Vec3* psV2)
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
SInt32Vec3* Int32Vec3Scale(SInt32Vec3 *psOut, const SInt32Vec3 *psV, float32 s)
{
	psOut->x = (int32)(psV->x * s);
	psOut->y = (int32)(psV->y * s);
	psOut->z = (int32)(psV->z * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3* Int32Vec3Lerp(SInt32Vec3 *psOut, const SInt32Vec3 *psV1, const SInt32Vec3 *psV2, float32 s)
{
	psOut->x = (int32)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (int32)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (int32)(psV1->z + s * (psV2->z - psV1->z));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec3Swap(SInt32Vec3* ps1, SInt32Vec3* ps2)
{
	SInt32Vec3 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec3MinMax(SInt32Vec3* psMin, SInt32Vec3* psMax, SInt32Vec3* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SInt32Vec3*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SInt32Vec3*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
void Int32Vec3InterpolatePosition(SInt32Vec3* psVecDest, const SInt32Vec3* psVec1, const SInt32Vec3* psVec2, float32 fWeight)
{
	SInt32Vec3	sVec1;
	SInt32Vec3	sVec2;

	Int32Vec3Scale(&sVec1, psVec1, 1.0f - fWeight);
	Int32Vec3Scale(&sVec2, psVec2, fWeight);
	Int32Vec3Add(psVecDest, &sVec1, &sVec2);
}

