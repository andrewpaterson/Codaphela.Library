#include "Numbers.h"
#include "Int32Vec4.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4::SInt32Vec4(int32 x, int32 y, int32 z, int32 w)
{
	this->x = x;
	this->y = y;
	this->z = z;
	this->w = w;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SInt32Vec4::Print(CChars* psx, int iWholeNumbers)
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
	psx->Append(',');
	szzz.Init();
	szzz.Append(w);
	szzz.RightAlign(' ', iWidth);
	psx->Append(szzz);
	szzz.Kill();
	psx->Append(']');
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int SInt32Vec4::WholeNumbers(void)
{
	int32 i[4];

	i[0] = (int)CountDigits(x);
	i[1] = (int)CountDigits(y);
	i[2] = (int)CountDigits(z);
	i[3] = (int)CountDigits(w);

	return LargestInt(i, 4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 Int32Vec4Dot(const SInt32Vec4* psV1, const SInt32Vec4* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z + psV1->w * psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4* Int32Vec4Add(SInt32Vec4* psOut, const SInt32Vec4* psV1, const SInt32Vec4* psV2)
{
	psOut->x = psV1->x + psV2->x;
	psOut->y = psV1->y + psV2->y;
	psOut->z = psV1->z + psV2->z;
	psOut->w = psV1->w + psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4* Int32Vec4Subtract(SInt32Vec4* psOut, const SInt32Vec4* psV1, const SInt32Vec4* psV2)
{
	psOut->x = psV1->x - psV2->x;
	psOut->y = psV1->y - psV2->y;
	psOut->z = psV1->z - psV2->z;
	psOut->w = psV1->w - psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4* Int32Vec4Minimize(SInt32Vec4* psOut, const SInt32Vec4* psV1, const SInt32Vec4* psV2)
{
	psOut->x = psV1->x < psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y < psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z < psV2->z ? psV1->z : psV2->z;
	psOut->w = psV1->w < psV2->w ? psV1->w : psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4* Int32Vec4Maximize(SInt32Vec4* psOut, const SInt32Vec4* psV1, const SInt32Vec4* psV2)
{
	psOut->x = psV1->x > psV2->x ? psV1->x : psV2->x;
	psOut->y = psV1->y > psV2->y ? psV1->y : psV2->y;
	psOut->z = psV1->z > psV2->z ? psV1->z : psV2->z;
	psOut->w = psV1->w > psV2->w ? psV1->w : psV2->w;
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4* Int32Vec4Scale(SInt32Vec4 *psOut, const SInt32Vec4 *psV, float32 s)
{
	psOut->x = (int32)(psV->x * s);
	psOut->y = (int32)(psV->y * s);
	psOut->z = (int32)(psV->z * s);
	psOut->w = (int32)(psV->w * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec4* Int32Vec4Lerp(SInt32Vec4 *psOut, const SInt32Vec4 *psV1, const SInt32Vec4 *psV2, float32 s)
{
	psOut->x = (int32)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (int32)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (int32)(psV1->z + s * (psV2->z - psV1->z));
	psOut->w = (int32)(psV1->w + s * (psV2->w - psV1->w));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec4Swap(SInt32Vec4* ps1, SInt32Vec4* ps2)
{
	SInt32Vec4 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec4MinMax(SInt32Vec4* psMin, SInt32Vec4* psMax, SInt32Vec4* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SInt32Vec4*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SInt32Vec4*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
			if (psIn->w < psMin->w)
			{
				psMin->w = psIn->w;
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
			if (psIn->w > psMax->w)
			{
				psMax->w = psIn->w;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int32Vec4InterpolatePosition(SInt32Vec4* psVecDest, const SInt32Vec4* psVec1, const SInt32Vec4* psVec2, float32 fWeight)
{
	SInt32Vec4	sVec1;
	SInt32Vec4	sVec2;

	Int32Vec4Scale(&sVec1, psVec1, 1.0f - fWeight);
	Int32Vec4Scale(&sVec2, psVec2, fWeight);
	Int32Vec4Add(psVecDest, &sVec1, &sVec2);
}

