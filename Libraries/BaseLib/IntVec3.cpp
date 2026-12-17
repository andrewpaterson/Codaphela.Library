#include "Numbers.h"
#include "IntegerHelper.h"
#include "IntVec3.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SIntVec3::Print(CChars* psx, int iWholeNumbers)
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
int SIntVec3::WholeNumbers(void)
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
int Int32Vec3Dot(const SIntVec3* psV1, const SIntVec3* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIntVec3* Int32Vec3Cross(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2)
{
	SIntVec3 v;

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
SIntVec3* Int32Vec3Add(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2)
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
SIntVec3* Int32Vec3Subtract(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2)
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
SIntVec3* Int32Vec3Minimize(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2)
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
SIntVec3* Int32Vec3Maximize(SIntVec3* psOut, const SIntVec3* psV1, const SIntVec3* psV2)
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
SIntVec3* Int32Vec3Scale(SIntVec3 *psOut, const SIntVec3 *psV, float32 s)
{
	psOut->x = (int)(psV->x * s);
	psOut->y = (int)(psV->y * s);
	psOut->z = (int)(psV->z * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIntVec3* Int32Vec3Lerp(SIntVec3 *psOut, const SIntVec3 *psV1, const SIntVec3 *psV2, float32 s)
{
	psOut->x = (int)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (int)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (int)(psV1->z + s * (psV2->z - psV1->z));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec3Swap(SIntVec3* ps1, SIntVec3* ps2)
{
	SIntVec3 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec3MinMax(SIntVec3* psMin, SIntVec3* psMax, SIntVec3* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SIntVec3*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SIntVec3*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
void Int32Vec3InterpolatePosition(SIntVec3* psVecDest, const SIntVec3* psVec1, const SIntVec3* psVec2, float32 fWeight)
{
	SIntVec3	sVec1;
	SIntVec3	sVec2;

	Int32Vec3Scale(&sVec1, psVec1, 1.0f - fWeight);
	Int32Vec3Scale(&sVec2, psVec2, fWeight);
	Int32Vec3Add(psVecDest, &sVec1, &sVec2);
}

