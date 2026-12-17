#include "Numbers.h"
#include "Int16Vec4.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
SInt16Vec4::SInt16Vec4(int16 x, int16 y, int16 z, int16 w)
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
void SInt16Vec4::Print(CChars* psx, int iWholeNumbers)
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
int SInt16Vec4::WholeNumbers(void)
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
int16 Int16Vec4Dot(const SInt16Vec4* psV1, const SInt16Vec4* psV2)
{
	return psV1->x * psV2->x + psV1->y * psV2->y + psV1->z * psV2->z + psV1->w * psV2->w;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt16Vec4* Int16Vec4Add(SInt16Vec4* psOut, const SInt16Vec4* psV1, const SInt16Vec4* psV2)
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
SInt16Vec4* Int16Vec4Subtract(SInt16Vec4* psOut, const SInt16Vec4* psV1, const SInt16Vec4* psV2)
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
SInt16Vec4* Int16Vec4Minimize(SInt16Vec4* psOut, const SInt16Vec4* psV1, const SInt16Vec4* psV2)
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
SInt16Vec4* Int16Vec4Maximize(SInt16Vec4* psOut, const SInt16Vec4* psV1, const SInt16Vec4* psV2)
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
SInt16Vec4* Int16Vec4Scale(SInt16Vec4 *psOut, const SInt16Vec4 *psV, float32 s)
{
	psOut->x = (int16)(psV->x * s);
	psOut->y = (int16)(psV->y * s);
	psOut->z = (int16)(psV->z * s);
	psOut->w = (int16)(psV->w * s);
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt16Vec4* Int16Vec4Lerp(SInt16Vec4 *psOut, const SInt16Vec4 *psV1, const SInt16Vec4 *psV2, float32 s)
{
	psOut->x = (int16)(psV1->x + s * (psV2->x - psV1->x));
	psOut->y = (int16)(psV1->y + s * (psV2->y - psV1->y));
	psOut->z = (int16)(psV1->z + s * (psV2->z - psV1->z));
	psOut->w = (int16)(psV1->w + s * (psV2->w - psV1->w));
	return psOut;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int16Vec4Swap(SInt16Vec4* ps1, SInt16Vec4* ps2)
{
	SInt16Vec4 temp;

	temp = *ps2;
	*ps2 = *ps1;
	*ps1 = temp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void Int16Vec4MinMax(SInt16Vec4* psMin, SInt16Vec4* psMax, SInt16Vec4* asIn, int iInStride, size iNumPoints)
{
	size		i;
	SInt16Vec4*	psIn;

	if (iNumPoints > 0)
	{
		psIn = asIn;
		*psMin = *psIn;
		*psMax = *psIn;

		for (i = 1; i < iNumPoints; i++)
		{
			psIn = (SInt16Vec4*)RemapSinglePointer(asIn, (lsize)i * iInStride);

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
void Int16Vec4InterpolatePosition(SInt16Vec4* psVecDest, const SInt16Vec4* psVec1, const SInt16Vec4* psVec2, float32 fWeight)
{
	SInt16Vec4	sVec1;
	SInt16Vec4	sVec2;

	Int16Vec4Scale(&sVec1, psVec1, 1.0f - fWeight);
	Int16Vec4Scale(&sVec2, psVec2, fWeight);
	Int16Vec4Add(psVecDest, &sVec1, &sVec2);
}

