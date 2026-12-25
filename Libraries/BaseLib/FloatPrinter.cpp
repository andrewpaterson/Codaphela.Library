#include "LogString.h"
#include "IntegerHelper.h"
#include "Number.h"
#include "NumberControl.h"
#include "FloatPrinter.h"


int8	giPow2DigitsToPow10Digits[64] = { 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 6, 6, 6, 7, 7, 7, 7, 8, 8, 8, 9, 9, 9, 10, 10, 10, 10, 11, 11, 11, 12, 12, 12, 13, 13, 13, 13, 14, 14, 14, 15, 15, 15, 16, 16, 16, 16, 17, 17, 17, 18, 18, 18, 19, 19, 19, 19 };
char	szCommonLogarithmOfTwo[] = "0.3010299956639811952137388947244930267653"; 		//X.Init(2, 2, 40) X.CommonLogarithm();


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int GetPow2DigitsToPow10Digits(int iPow2)
{
	if (iPow2 < 0)
	{
		return -iPow2;  //The number of fractional digits in base 2 is the SAME as the number of fractional digits in base 10.
	}
	else if (iPow2 < 64)
	{
		return giPow2DigitsToPow10Digits[iPow2];
	}
	else
	{
		UNumber(5, 40)	cPow2;
		UNumber(5, 40)	cLog2;
		CNumber			cNum;

		cLog2.c.Init(szCommonLogarithmOfTwo, 5, 40);
		cPow2.c.Init(&cLog2.c);
		cNum.Init(iPow2);
		cPow2.c.Multiply(&cNum);
		cPow2.c.Ceiling();
		return cPow2.c.IntValue();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Makes the decimals up to iMaxDecimals with zeros, unless there is an
// exponent, and appends the type.  A point with nothing after it stays only
// before the type: 1.f.
//
//////////////////////////////////////////////////////////////////////////
static void EndNumberString(CChars* psz, bool bAppendType, const char* szType, int iMaxDecimals)
{
	size	uiIndex;
	int		iMissing;

	if (!psz->Contains("e"))
	{
		if (iMaxDecimals > 0)
		{
			uiIndex = psz->Find('.');
			if (uiIndex != ARRAY_ELEMENT_NOT_FOUND)
			{
				iMissing = iMaxDecimals - (int)(psz->Length() - uiIndex - 1);
				if (iMissing > 0)
				{
					psz->Append('0', (size)iMissing);
				}
			}
		}
		else if (!bAppendType && psz->EndsWith('.'))
		{
			psz->RemoveFromEnd(1);
		}
	}
	if (bAppendType)
	{
		psz->Append(szType);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A finite number's digits: a normal one's, whose mantissa has a 1 before
// it, or a subnormal one's (its exponent's bits 0), whose mantissa hasn't
// and whose exponent is the smallest there is.
//
//////////////////////////////////////////////////////////////////////////
template<class FLOAT, class INTEGER>
char* FiniteNumberToString(char* szDest, size iDestLength, FLOAT f, int iMaxDecimals, bool bAppendType, const char* szType, INTEGER iNegativeBit, INTEGER iMantissaMask, INTEGER iFirstMantisaBit, INTEGER iExponentMask, int iExponentShift, int iExponentBias, int iMaxSignificantDigits)
{
	uint8*		pui;
	INTEGER		iMantissa;
	bool		bNegative;
	bool		bNormal;
	int			iExponent;
	INTEGER		iValue;
	CNumber*	pcResult;
	CNumber*	pcTwoPower;
	int			iWholeDigits;
	int			iFractionalDigits;
	CNumber		cExponent;
	CNumber		cTwo;
	int			iLeftMost;
	CChars		sz;
	int			iFractionalPart;
	bool		bNumeric;
	int			iSignificantDigits;

	if (!gbNumberControl)
	{
		FailNumberControlInitialised(__METHOD__);
		return NULL;
	}

	pui = (uint8*)&f;
	iExponent = (int)((*((INTEGER*)pui) & iExponentMask) >> iExponentShift);
	iMantissa = *((INTEGER*)pui) & iMantissaMask;
	bNegative = FixBool((*((INTEGER*)pui) & iNegativeBit) == iNegativeBit);
	bNormal = iExponent != 0;

	if (bNormal)
	{
		iExponent = iExponent - iExponentBias;  //Convert by exponent bias.
		iValue = (iMantissa | iFirstMantisaBit);  //Add implied [1.fraction].
	}
	else
	{
		iExponent = 1 - iExponentBias;
		iValue = iMantissa;
	}

	cExponent.Init(iExponent);
	cTwo.Init(2, 1, 0);

	iWholeDigits = GetPow2DigitsToPow10Digits((iExponent >= 0) ? iExponent : -iExponent);
	iFractionalPart = iExponent;
	if (bNormal)
	{
		iWholeDigits += 2;
		iFractionalPart -= iExponentShift;
	}
	if (iFractionalPart >= 0)
	{
		iFractionalDigits = 0;
	}
	else
	{
		iFractionalDigits = GetPow2DigitsToPow10Digits(iFractionalPart);
		iFractionalDigits++;
	}

	pcResult = gcNumberControl.Add(iWholeDigits, iFractionalDigits);
	pcTwoPower = gcNumberControl.Add(iWholeDigits, iFractionalDigits);

	pcTwoPower->Init(2, iWholeDigits, iFractionalDigits);
	pcTwoPower->Power(&cExponent);

	pcResult->Zero(iWholeDigits, iFractionalDigits);

	INTEGER iDigit = iFirstMantisaBit;
	for (uint i = 0; i <= (uint)iExponentShift; i++)
	{
		if (iValue & iDigit)
		{
			pcResult->Add(pcTwoPower);
		}
		pcTwoPower->Divide(&cTwo);
		iDigit >>= 1;
	}

	iLeftMost = pcResult->GetFirstNonZeroDigit();
	iSignificantDigits = iMaxSignificantDigits;
	if (iMaxDecimals > iMaxSignificantDigits)
	{
		iMaxDecimals = iMaxSignificantDigits;
	}

	if (iMaxDecimals >= 0)
	{
		if (iLeftMost < iMaxSignificantDigits)
		{
			if (iLeftMost + iMaxDecimals <= iSignificantDigits)
			{
				iSignificantDigits = iLeftMost + iMaxDecimals;
			}

			if ((iLeftMost < 0) && (iSignificantDigits < iMaxSignificantDigits))
			{
				iSignificantDigits++;
			}
		}
	}

	if (iSignificantDigits > 0)
	{
		pcResult->RoundSignificant(iSignificantDigits);
	}
	else
	{
		pcResult->Zero(iWholeDigits, iFractionalDigits);
	}

	if ((!pcResult->IsError() || pcResult->IsOverflow()) && !pcResult->IsZero())
	{
		if (bNegative)
		{
			pcResult->SetSign(-1);
		}
	}

	sz.Init();
	bNumeric = pcResult->PrintFloating(&sz);
	EndNumberString(&sz, bNumeric && bAppendType, szType, iMaxDecimals);
	sz.CopyIntoBuffer(szDest, iDestLength);
	sz.Kill();

	gcNumberControl.Remove(2);
	return szDest;
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class FLOAT, class INTEGER>
char* NumberToString(char* szDest, size iDestLength, FLOAT f, int iMaxDecimals, bool bAppendType, const char* szType, INTEGER iNegativeBit, INTEGER iMantissaMask, INTEGER iFirstMantisaBit, INTEGER iExponentMask, int iExponentShift, int iReservedExponent, int iExponentBias, int iMaxSignificantDigits)
{
	uint8*		pui;
	INTEGER		iMantissa;
	bool		bNegative;
	int			iExponent;

	if (!gbNumberControl)
	{
		FailNumberControlInitialised(__METHOD__);
		return NULL;
	}

	pui = (uint8*)&f;
	iExponent = (int)((*((INTEGER*)pui) & iExponentMask) >> iExponentShift);

	if (iExponent == iReservedExponent)
	{
		CChars		sz;
		iMantissa = *((INTEGER*)pui) & iMantissaMask;
		bNegative = FixBool((*((INTEGER*)pui) & iNegativeBit) == iNegativeBit);

		sz.Init();
		if (iMantissa == 0)
		{
			if (bNegative)
			{
				sz.Append("-");
			}
			sz.Append(NUMBER_INFINITE_STRING);
		}
		else
		{
			sz.Append(NUMBER_NOT_A_NUMBER);
		}
		sz.CopyIntoBuffer(szDest, iDestLength);
		sz.Kill();

		return szDest;
	}

	if (f == 0)
	{
		//Neither sign prints one.  A power of 2 for each bit is slow to find that out.
		CChars		sz;

		sz.Init("0.");
		EndNumberString(&sz, bAppendType, szType, (iMaxDecimals > iMaxSignificantDigits) ? iMaxSignificantDigits : iMaxDecimals);
		sz.CopyIntoBuffer(szDest, iDestLength);
		sz.Kill();
		return szDest;
	}
	return FiniteNumberToString<FLOAT, INTEGER>(szDest, iDestLength, f, iMaxDecimals, bAppendType, szType, iNegativeBit, iMantissaMask, iFirstMantisaBit, iExponentMask, iExponentShift, iExponentBias, iMaxSignificantDigits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* FloatToString(char* szDest, size iDestLength, float f, int iMaxDecimals, bool bAppendType)
{
	return NumberToString<float, int32>(szDest, iDestLength, f, iMaxDecimals, bAppendType, "f", 0x80000000, 0x7fffff, 0x800000, 0x7f800000, 23, 255, 127, 9);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* DoubleToString(char* szDest, size iDestLength, double f, int iMaxDecimals, bool bAppendType)
{
	return NumberToString<double, int64>(szDest, iDestLength, f, iMaxDecimals, bAppendType, "", 0x8000000000000000, 0xfffffffffffff, 0x10000000000000, 0x7ff0000000000000, 52, 0x7ff, 1023, 17);
}

