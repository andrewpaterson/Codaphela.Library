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
#include "Number.h"
#include <stdio.h>
#include "DataTypes.h"
#include <string.h>
#include "IntegerHelper.h"
#include "FloatHelper.h"
#include "NumberControl.h"
#include "StackMemory.h"


#define NUMBER_TRIGONOMETRY_GUARD_DECIMALS	6	//The decimals the trigonometric and hyperbolic functions work to beyond the number's own.


#define ZERO '0'
#define NINE '9'
#define DOT '.'


//The bits of a word's nibbles from nibble n up, and from nibble 0 up to nibble n (constant masks: a W65C816 shifts by
//a variable count a bit at a time).
static const uint16 gauiNumberNibblesFrom[4] = { 0xFFFF, 0xFFF0, 0xFF00, 0xF000 };
static const uint16 gauiNumberNibblesTo[4] = { 0x000F, 0x00FF, 0x0FFF, 0xFFFF };


//////////////////////////////////////////////////////////////////////////
//
// BCDAdd, or BCDSubtract when bSubtract.
//
//////////////////////////////////////////////////////////////////////////
static uint16 NumberBCD(uint16* pauiDest, uint16* pauiSource, size uiWords, uint16 uiCarry, bool bSubtract)
{
	return bSubtract ? BCDSubtract(pauiDest, pauiSource, uiWords, uiCarry) : BCDAdd(pauiDest, pauiSource, uiWords, uiCarry);
}


//////////////////////////////////////////////////////////////////////////
//
// The word uiHigh moved up iNibbles nibbles (0 to 3) with the top of uiLow
// coming in below it.  The shifts are constants (a W65C816 shifts by a
// variable count a bit at a time).
//
//////////////////////////////////////////////////////////////////////////
static uint16 NumberCombineNibbles(uint16 uiHigh, uint16 uiLow, int16 iNibbles)
{
	switch (iNibbles)
	{
	case 1:
		return (uint16)((uiHigh << 4) | (uiLow >> 12));
	case 2:
		return (uint16)((uiHigh << 8) | (uiLow >> 8));
	case 3:
		return (uint16)((uiHigh << 12) | (uiLow >> 4));
	default:
		return uiHigh;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateInit(void)
{
	memset(this, 0, NUMBER_SIZE(DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS));
	miMaxWholeNumbers = DEFAULT_WHOLE_NUMBERS;
	miMaxDecimals = DEFAULT_DECIMALS;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateInit(size uiWholeNumbers, size uiMaxDecimals)
{
	memset(this, 0, NUMBER_SIZE(uiWholeNumbers, uiMaxDecimals));
	miMaxWholeNumbers = (int16)uiWholeNumbers;
	miMaxDecimals = (int16)uiMaxDecimals;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	PrivateInit(iMaxWholeNumbers, iMaxDecimals);
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetSign(1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(void)
{
	PrivateInit();
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetSign(1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int32 iNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	uint32		uiNumber;

	PrivateInit(iMaxWholeNumbers, iMaxDecimals);
	SetLastNonZeroDigit(1);
	uiNumber = (uint32)iNumber;
	if (iNumber < 0)
	{
		uiNumber = 0 - uiNumber;
		SetSign(-1);
	}
	else
	{
		SetSign(1);
	}
	return PrivateWholeDigits(uiNumber, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int64 iNumber)
{
	return Init(iNumber, DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int64 iNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	uint64	uiNumber;
	int16	iCount;

	PrivateInit(iMaxWholeNumbers, iMaxDecimals);
	SetLastNonZeroDigit(1);
	uiNumber = (iNumber < 0) ? (uint64)0 - (uint64)iNumber : (uint64)iNumber;
	SetSign((int16)((iNumber < 0) ? -1 : 1));

	//The lowest digits, until what is left fits in 32 bits.
	for (iCount = 0; uiNumber > 0xffffffff; iCount++)
	{
		if (iCount >= miMaxWholeNumbers)
		{
			return Overflow(GetSign());
		}
		SetDigitUnsafe(iCount + 1, (char)(uiNumber % 10));
		uiNumber = uiNumber / 10;
	}
	return PrivateWholeDigits((uint32)uiNumber, iCount);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts uiNumber's digits above the iCount whole digits already set, and
// finishes a number whose sign and last digit are set.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::PrivateWholeDigits(uint32 uiNumber, int16 iCount)
{
	for (;;)
	{
		if (iCount >= miMaxWholeNumbers)
		{
			return Overflow(GetSign());
		}
		SetDigitUnsafe(iCount + 1, (char)(uiNumber % 10));
		uiNumber = uiNumber / 10;
		iCount ++;
		if (uiNumber == 0)
		{
			break;
		}
	}

	SetFirstNonZerotDigit(iCount);
	CleanRight();

	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int32 iNumber)
{
	return Init(iNumber, DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS);
}


#ifdef __W65C816__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int16 iNumber)
{
	return Init((int32)iNumber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(int16 iNumber, int16 cMaxWholeNumbers, int16 cMaxDecimals)
{
	return Init((int32)iNumber, cMaxWholeNumbers, cMaxDecimals);
}
#endif // __W65C816__


//////////////////////////////////////////////////////////////////////////
//
// ff to eight digits, as many as a float32 has.  Its value is worked out
// whole first: a whole number of 24 bits times a power of two.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(float32 ff, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	uint32		ui;
	int16		iExponent;
	int32		iMantissa;
	int16		iSign;
	int16		iExactWholeNumbers;
	int16		iExactDecimals;
	CNumber*	pcExact;
	CNumber*	pcPower;

	PrivateInit(iMaxWholeNumbers, iMaxDecimals);

	memcpy(&ui, &ff, sizeof(uint32));
	iSign = (ui & 0x80000000) ? -1 : 1;
	iExponent = (int16)((ui >> 23) & 0xFF);
	iMantissa = (int32)(ui & 0x007FFFFF);

	if (iExponent == 255)
	{
		return (iMantissa != 0) ? NotANumber() : Overflow(iSign);
	}
	if ((iExponent == 0) && (iMantissa == 0))
	{
		return Zero(iMaxWholeNumbers, iMaxDecimals);
	}

	if (iExponent != 0)
	{
		iMantissa |= 0x00800000;
	}
	else
	{
		//A number too small for the leading 1 has the smallest exponent.
		iExponent = 1;
	}
	iExponent = (int16)(iExponent - 150);

	//2 to the power -n has n decimals, and the biggest float has 39 whole numbers.
	iExactWholeNumbers = (iExponent > 0) ? 40 : 10;
	iExactDecimals = (iExponent < 0) ? (int16)-iExponent : 0;
	pcExact = gcNumberControl.Add(iExactWholeNumbers, iExactDecimals);
	pcPower = gcNumberControl.Add(iExactWholeNumbers, iExactDecimals);
	pcExact->Init(iMantissa, iExactWholeNumbers, iExactDecimals);
	pcExact->Multiply(pcPower->BinaryOne(iExponent, iExactWholeNumbers, iExactDecimals));
	pcExact->SetSign(iSign);
	pcExact->RoundSignificant(8);
	PrivateRounded(pcExact);
	gcNumberControl.Remove(1 + 1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(float32 ff)
{
	return Init(ff, DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS);
}


//////////////////////////////////////////////////////////////////////////
//
// 2 to the power iBinaryExponent, cut to iMaxDecimals.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::BinaryOne(int16 iBinaryExponent, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	CNumber*	pcExact;

	if ((iBinaryExponent >= 0) && (iBinaryExponent < 31))
	{
		return Init((int32)1 << iBinaryExponent, iMaxWholeNumbers, iMaxDecimals);
	}
	else if (iBinaryExponent >= 31)
	{
		Init((int32)2, iMaxWholeNumbers, iMaxDecimals);
		PrivateIntegerExponent((int32)iBinaryExponent);
		return this;
	}

	//2 to the power -n has n decimals.
	pcExact = gcNumberControl.Add(1, -iBinaryExponent);
	pcExact->Half(1, -iBinaryExponent);
	pcExact->PrivateIntegerExponent(-(int32)iBinaryExponent);
	Init(pcExact, iMaxWholeNumbers, iMaxDecimals);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(const char* szNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals, size iLen)
{
	CStackMemory<64>	cStack;
	char*	cDigits;
	int16	iSign;
	int16	iDecimalPoint;
	size	i;
	char	c;
	int16	iPos;
	bool	bAnyDigits;
	int16	iNonZero;

	PrivateInit(iMaxWholeNumbers, iMaxDecimals);

	if (iLen == 0)
	{
		iLen = StrLen(szNumber);
	}
	if (iLen >= MAX_INT16)
	{
		return NotANumber();
	}
	cDigits = (char*)cStack.Init(iLen + 1);  //Each digit, and a 0 before a leading point.  Usually on the stack.

	iPos = 0;
	bAnyDigits = false;
	iNonZero = -1;
	iDecimalPoint = 0;
	iSign = 1;
	for (i = 0; i < iLen; i++)
	{
		c = szNumber[i];
		if ((c >= ZERO) && (c <= NINE))
		{
			bAnyDigits = true;
			if ((c != ZERO) && (iNonZero == -1))
			{
				iNonZero = iPos;
			}
			cDigits[iPos] = c - ZERO;
			iPos++;
		}
		else if (c == DOT)
		{
			if (iDecimalPoint != 0)
			{
				cStack.Kill();
				SetFlag(NUMBER_FLAGS_NAN);
				return this;
			}
			if (!bAnyDigits)
			{
				cDigits[iPos] = 0;
				iPos++;
			}
			iDecimalPoint = iPos;
		}
		else if (c == '-')
		{
			if (!bAnyDigits && (iDecimalPoint == 0))
			{
				iSign = -1;
			}
			else
			{
				cStack.Kill();
				SetFlag(NUMBER_FLAGS_NAN);
				return this;
			}
		}
	}

	if (!bAnyDigits)
	{
		cStack.Kill();
		return NotANumber();
	}

	if (iNonZero == -1)
	{
		cStack.Kill();
		Zero(miMaxWholeNumbers, miMaxDecimals);
		return this;
	}

	if (iDecimalPoint == 0)
	{
		iDecimalPoint = iPos;
	}

	if (iDecimalPoint - iNonZero > miMaxWholeNumbers)
	{
		cStack.Kill();
		return Overflow(iSign);
	}

	if (iPos - iDecimalPoint > miMaxDecimals)
	{
		//Only digits that aren't 0 are lost.
		for (i = (size)(iDecimalPoint + miMaxDecimals); i < (size)iPos; i++)
		{
			if (cDigits[i] != 0)
			{
				SetFlag(NUMBER_FLAGS_UNDERFLOW);
				break;
			}
		}
		iPos = iPos - (iPos - iDecimalPoint - miMaxDecimals);
	}

	for (i = (size)((iDecimalPoint > miMaxWholeNumbers) ? (iDecimalPoint - miMaxWholeNumbers) : 0); i < (size)iPos; i++)
	{
		//cDigits[0] is the digit iDecimalPoint (the digits after the point skip 0); leading zeros past the biggest
		//whole number are left out.
		SetDigitUnsafe((int16)(((int16)i < iDecimalPoint) ? (iDecimalPoint - (int16)i) : (iDecimalPoint - (int16)i - 1)), cDigits[i]);
	}
	cStack.Kill();
	SetFirstNonZerotDigit(iDecimalPoint);
	SetLastNonZeroDigit(-(iPos - iDecimalPoint));
	SetSign(iSign);

	Clean();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(const char* szNumber, size iLen)
{
	return Init(szNumber, DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS, iLen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(CNumber* pcNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	CNumber*	pcTemp;

	if ((iMaxWholeNumbers == pcNumber->miMaxWholeNumbers) && (iMaxDecimals == pcNumber->miMaxDecimals))
	{
		memcpy(this, pcNumber, NUMBER_SIZE(iMaxWholeNumbers, iMaxDecimals));
		return this;
	}
	else if (pcNumber == this)
	{
		//noinspection RepeatedExpression: a copy on the number stack, with its number's own size.
		pcTemp = gcNumberControl.Add(pcNumber->miMaxWholeNumbers, pcNumber->miMaxDecimals);
		pcTemp->Init(pcNumber, pcNumber->miMaxWholeNumbers, pcNumber->miMaxDecimals);
		PrivateCopy(pcTemp, iMaxWholeNumbers, iMaxDecimals);
		gcNumberControl.Remove();
		return this;
	}
	else
	{
		PrivateCopy(pcNumber, iMaxWholeNumbers, iMaxDecimals);
		return this;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Init(CNumber* pcNumber)
{
	return Init(pcNumber, DEFAULT_WHOLE_NUMBERS, DEFAULT_DECIMALS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Zero(int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	return Init(iMaxWholeNumbers, iMaxDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Zero(void)
{
	return Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::One(int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive)
{
	PrivateInit(iMaxWholeNumbers, iMaxDecimals);
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetDigitUnsafe(1, 1);
	SetPositive(bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::One(bool bPositive)
{
	PrivateInit();
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetDigitUnsafe(1, 1);
	SetPositive(bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Two(int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive)
{
	PrivateInit(iMaxWholeNumbers, iMaxDecimals);
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetDigitUnsafe(1, 2);
	SetPositive(bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Two(bool bPositive)
{
	PrivateInit();
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetDigitUnsafe(1, 2);
	SetPositive(bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Half(int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive)
{
	Zero(iMaxWholeNumbers, iMaxDecimals);
	SetDigit(-1, 5);
	SetPositive(bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Half(bool bPositive)
{
	PrivateInit();
	SetFirstNonZerotDigit(-1);
	SetLastNonZeroDigit(-1);
	SetDigitUnsafe(-1, 5);
	SetPositive(bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Pi(int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive)
{
	gcNumberControl.Pi(this, iMaxWholeNumbers, iMaxDecimals, bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Pi(bool bPositive)
{
	gcNumberControl.Pi(this, bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::E(int16 iMaxWholeNumbers, int16 iMaxDecimals, bool bPositive)
{
	gcNumberControl.E(this, iMaxWholeNumbers, iMaxDecimals, bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::E(bool bPositive)
{
	gcNumberControl.E(this, bPositive);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Copy(CNumber* pcNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	return Init(pcNumber, iMaxWholeNumbers, iMaxDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Copy(CNumber* pcNumber)
{
	return Init(pcNumber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::NotANumber(void)
{
	miFirstDigit = 0;
	miLastDigit = 0;
	SetFlag(NUMBER_FLAGS_NAN);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::DivisionByZero(void)
{
	miFirstDigit = 0;
	miLastDigit = 0;
	SetFlag(NUMBER_FLAGS_DIVISION_BY_ZERO);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Overflow(int16 iSign)
{
	miFirstDigit = 0;
	miLastDigit = 0;
	SetSign(iSign);
	SetFlag(NUMBER_FLAGS_OVERFLOW);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Digit(char cValue, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	Zero(iMaxWholeNumbers, iMaxDecimals);
	if ((cValue >= 0) && (cValue <= 9))
	{
		SetDigitUnsafe(1, cValue);
	}
	else if ((cValue < 0) && (cValue >= -9))
	{
		SetDigitUnsafe(1, -cValue);
		SetSign(-1);
	}
	else
	{
		return NotANumber();
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Digit(char cValue)
{
	Zero();
	if ((cValue >= 0) && (cValue <= 9))
	{
		SetDigitUnsafe(1, cValue);
	}
	else if ((cValue < 0) && (cValue >= -9))
	{
		SetDigitUnsafe(1, -cValue);
		SetSign(-1);
	}
	else
	{
		return NotANumber();
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Digit(int16 iDigit, char cValue, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	Zero(iMaxWholeNumbers, iMaxDecimals);
	if ((cValue >= 0) && (cValue <= 9))
	{
		SetDigit(iDigit, cValue);
	}
	else if ((cValue < 0) && (cValue >= -9))
	{
		SetDigit(iDigit, -cValue);
		SetSign(-1);
	}
	else
	{
		return NotANumber();
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Digit(int16 iDigit, char cValue)
{
	Zero();
	if ((cValue >= 0) && (cValue <= 9))
	{
		SetDigit(iDigit, cValue);
	}
	else if ((cValue < 0) && (cValue >= -9))
	{
		SetDigit(iDigit, -cValue);
		SetSign(-1);
	}
	else
	{
		return NotANumber();
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetFirstNonZerotDigit(int16 iDigit)
{
	miFirstDigit = iDigit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetLastNonZeroDigit(int16 iDigit)
{
	miLastDigit = iDigit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::GetFirstNonZeroDigit(void)
{
	return miFirstDigit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::GetLastNonZeroDigit(void)
{
	return miLastDigit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetSign(int16 iSign)
{
	if (iSign < 0)
	{
		SetFlag(NUMBER_FLAGS_NEGATIVE);
	}
	else
	{
		ClearFlag(NUMBER_FLAGS_NEGATIVE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetPositive(bool bPositive)
{
	if (bPositive)
	{
		ClearFlag(NUMBER_FLAGS_NEGATIVE);
	}
	else
	{
		SetFlag(NUMBER_FLAGS_NEGATIVE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::GetSign(void) const
{
	if (IsNegative())
	{
		return -1;
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsZero(void)
{
	int16	iLast;
	int16	iFirst;

	iFirst = GetFirstNonZeroDigit();
	iLast = GetLastNonZeroDigit();

	if ((iFirst == 1) && (iLast == 1) && (GetDigitUnsafe(1) == 0))
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsOdd(void)
{
	int16	iLast;
	char	cDigit;

	if (IsError())
	{
		return false;
	}

	iLast = GetLastNonZeroDigit();
	if (iLast > 1)
	{
		return false;
	}
	if (iLast <= -1)
	{
		return false;
	}
	cDigit = GetDigitUnsafe(1);
	return (cDigit % 2) == 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsDivisionByZero(void) const
{
	return miFlags & NUMBER_FLAGS_DIVISION_BY_ZERO;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsError(void) const
{
	if (IsOverflow())
	{
		return true;
	}
	if (IsNAN())
	{
		return true;
	}
	if (IsDivisionByZero())
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetFlag(int16 iFlag)
{
	miFlags |= iFlag;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::ClearFlag(int16 iFlag)
{
	miFlags &= ~iFlag;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::GetMaxWholeNumbers(void) const
{
	return miMaxWholeNumbers;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::GetMaxDecimals(void) const
{
	return miMaxDecimals;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::CleanLeft(void)
{
	int16	iPosition;

	iPosition = PrivateFindNonZero(true);
	if (iPosition < 0)
	{
		PrivateNoDigits();
		return;
	}
	SetFirstNonZerotDigit(PositionDigit(iPosition));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::CleanRight(void)
{
	int16	iPosition;

	iPosition = PrivateFindNonZero(false);
	if (iPosition < 0)
	{
		PrivateNoDigits();
		return;
	}
	SetLastNonZeroDigit(PositionDigit(iPosition));
}


//////////////////////////////////////////////////////////////////////////
//
// Every digit is 0: zero's first and last digit and sign.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateNoDigits(void)
{
	SetFirstNonZerotDigit(1);
	SetLastNonZeroDigit(1);
	SetSign(1);
}


//////////////////////////////////////////////////////////////////////////
//
// The position of the first digit that isn't 0 between the first and last
// non zero digits (the biggest whole number and smallest decimal at most):
// the highest (bDown) or the lowest.  A word that is 0 is passed over at
// once.  -1 if all are 0.
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::PrivateFindNonZero(bool bDown)
{
	int16	iFirst;
	int16	iLast;
	int16	iHigh;
	int16	iLow;
	int16	i;

	iFirst = GetFirstNonZeroDigit();
	iLast = GetLastNonZeroDigit();
	if (iFirst > miMaxWholeNumbers)
	{
		iFirst = miMaxWholeNumbers;
	}
	if (iLast < -miMaxDecimals)
	{
		iLast = -miMaxDecimals;
	}
	if (iFirst < iLast)
	{
		return -1;
	}
	iHigh = DigitPosition(iFirst);
	iLow = DigitPosition(iLast);
	if (bDown)
	{
		for (i = iHigh; i >= iLow;)
		{
			if (((i & 3) == 3) && (i - 3 >= iLow) && (mauiDigits[i >> 2] == 0))
			{
				i = (int16)(i - 4);
			}
			else if (GetNibble(i) != 0)
			{
				return i;
			}
			else
			{
				i--;
			}
		}
	}
	else
	{
		for (i = iLow; i <= iHigh;)
		{
			if (((i & 3) == 0) && (i + 3 <= iHigh) && (mauiDigits[i >> 2] == 0))
			{
				i = (int16)(i + 4);
			}
			else if (GetNibble(i) != 0)
			{
				return i;
			}
			else
			{
				i++;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The digit in the nibble iPosition (DigitPosition's inverse).
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::PositionDigit(int16 iPosition)
{
	iPosition = (int16)(iPosition - NUMBER_WORD_DIGITS(miMaxDecimals));
	return (int16)((iPosition >= 0) ? (iPosition + 1) : iPosition);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::Clean(void)
{
	//The digits left in an error aren't a number's, and finding none would make its sign positive.
	if (IsError())
	{
		return;
	}
	PrivateFindEnds();
	PrivateZeroEnds();
}


//////////////////////////////////////////////////////////////////////////
//
// The first and last non zero digits found again (between the ones set).
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateFindEnds(void)
{
	CleanLeft();
	CleanRight();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::OffsetDigit(int16 iCurrentDigit, int16 iOffset)
{
	if (iCurrentDigit < 0)
	{
		iCurrentDigit += iOffset;
		if (iCurrentDigit >= 0)
		{
			iCurrentDigit++;
		}
		return iCurrentDigit;
	}
	else if (iCurrentDigit > 0)
	{
		iCurrentDigit += iOffset;
		if (iCurrentDigit <= 0)
		{
			iCurrentDigit--;
		}
		return iCurrentDigit;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNumber::GetDigitsBetween(int16 iFirst, int16 iLast)
{
	if (iFirst < iLast)
	{
		return 0;
	}
	if (((iFirst > 0) && (iLast > 0)) || ((iFirst < 0) && (iLast < 0)))
	{
		return iFirst - iLast + 1;
	}
	else if ((iFirst > 0) && (iLast < 0))
	{
		return iFirst - iLast;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::RoundSignificant(int16 iSignificantDigits)
{
	int16		iDigits;
	int16		iDifference;
	int16		iLast;
	int16		iNewLast;
	char		cBeyondDigit;
	CNumber*	pcRound;
	int16		iBeyondLast;

	if (iSignificantDigits <= 0)
	{
		return;
	}

	iDigits = (int16)GetDigitsBetween();
	if (iDigits > iSignificantDigits)
	{
		iLast = GetLastNonZeroDigit();
		iDifference = iDigits - iSignificantDigits;
		iNewLast = OffsetDigit(iLast, iDifference);
		iBeyondLast = OffsetDigit(iNewLast, -1);
		cBeyondDigit = GetDigitUnsafe(iBeyondLast);
		if (cBeyondDigit >= 5)
		{
			pcRound = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
			pcRound->Digit(iNewLast, 1 * GetSign(), miMaxWholeNumbers, miMaxDecimals);
			Add(pcRound);
			gcNumberControl.Remove();
		}
		SetLastNonZeroDigit(iNewLast);
		PrivateZeroDigits(iBeyondLast, iLast);
		Clean();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateZeroDigits(int16 iFirst, int16 iLast)
{
	if (GetDigitsBetween(iFirst, iLast) != 0)
	{
		PrivateZeroPositions(DigitPosition(iFirst), DigitPosition(iLast));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The digits in the nibbles from iHigh down to iLow (DigitPosition) are 0.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateZeroPositions(int16 iHigh, int16 iLow)
{
	int16	iLowWord;
	int16	iHighWord;
	uint16	i;

	if (iHigh < iLow)
	{
		return;
	}
	iLowWord = (int16)(iLow >> 2);
	iHighWord = (int16)(iHigh >> 2);
	if (iLowWord == iHighWord)
	{
		mauiDigits[iLowWord] &= (uint16)~(gauiNumberNibblesFrom[iLow & 3] & gauiNumberNibblesTo[iHigh & 3]);
		return;
	}
	mauiDigits[iLowWord] &= (uint16)~gauiNumberNibblesFrom[iLow & 3];
	mauiDigits[iHighWord] &= (uint16)~gauiNumberNibblesTo[iHigh & 3];
	for (i = (uint16)(iLowWord + 1); i < (uint16)iHighWord; i++)
	{
		mauiDigits[i] = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateZeroEnds(void)
{
	int16	iFirst;
	int16	iLast;

	iFirst = OffsetDigit(GetFirstNonZeroDigit(), 1);
	if (iFirst <= miMaxWholeNumbers)
	{
		PrivateZeroPositions(DigitPosition(miMaxWholeNumbers), DigitPosition(iFirst));
	}

	iLast = GetLastNonZeroDigit();
	if (iLast > -miMaxDecimals)
	{
		iLast = OffsetDigit(iLast, -1);
		PrivateZeroDigits(iLast, -miMaxDecimals);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsInteger(void)
{
	int16		iLast;

	iLast = GetLastNonZeroDigit();
	if (iLast > 0)
	{
		return true;
	}
	return false;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Integer(void)
{
	return Truncate(-1);
}


//////////////////////////////////////////////////////////////////////////
//
// The smallest whole number that isn't less than this.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Ceiling(void)
{
	bool	bIncrement;

	bIncrement = !IsError() && !IsInteger() && !IsNegative();
	Integer();
	return bIncrement ? Increment() : this;
}


//////////////////////////////////////////////////////////////////////////
//
// The biggest whole number that isn't more than this.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Floor(void)
{
	bool	bDecrement;

	bDecrement = !IsError() && !IsInteger() && IsNegative();
	Integer();
	return bDecrement ? Decrement() : this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Fractional(void)
{
	return TruncateHigh(1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Shift(int16 iOffset)
{
	int16	iFirst;
	int16	iLast;
	int16	iOldFirst;
	int16	iOldLast;

	if (iOffset == 0)
	{
		return this;
	}

	if (IsError())
	{
		return this;
	}

	if (IsZero())
	{
		return this;
	}

	iOldFirst = GetFirstNonZeroDigit();
	iOldLast = GetLastNonZeroDigit();

	iFirst = OffsetDigit(iOldFirst, iOffset);
	if (iFirst > miMaxWholeNumbers)
	{
		return Overflow(GetSign());
	}
	if (iFirst < -miMaxDecimals)
	{
		//Every digit is shifted past the smallest decimal.
		Init(miMaxWholeNumbers, miMaxDecimals);
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
		return this;
	}

	iLast = OffsetDigit(iOldLast, iOffset);
	if (iLast < -miMaxDecimals)
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
		iLast = -miMaxDecimals;
	}
	PrivateShiftNibbles(iOffset, iOldFirst, iOldLast);
	SetFirstNonZerotDigit(iFirst);
	SetLastNonZeroDigit(iLast);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Truncate(int16 iDigitToTruncateInclusive)
{
	int16		iLast;

	iLast = GetLastNonZeroDigit();
	if (iDigitToTruncateInclusive >= iLast)
	{
		if (iDigitToTruncateInclusive > miMaxWholeNumbers)
		{
			iDigitToTruncateInclusive = miMaxWholeNumbers;
		}
		PrivateZeroDigits(iDigitToTruncateInclusive, iLast);
		CleanRight();
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::TruncateHigh(int16 iDigit)
{
	int16		iFirst;

	iFirst = GetFirstNonZeroDigit();
	if (iDigit <= iFirst)
	{
		if (iDigit < -miMaxDecimals)
		{
			iDigit = -miMaxDecimals;
		}
		PrivateZeroDigits(iFirst, iDigit);
		CleanLeft();
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsClean(void)
{
	CNumber*	pcTest;
	bool		bResult;

	pcTest = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcTest->Init(this, miMaxWholeNumbers, miMaxDecimals);
	pcTest->Clean();
	bResult = Equals(pcTest);
	gcNumberControl.Remove();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::GetWholeNumbers(void)
{
	int16	iFirst;

	iFirst = GetFirstNonZeroDigit();
	if (iFirst > 0)
	{
		return iFirst;
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNumber::GetDigitsBetween(void)
{
	int16	iLast;
	int16	iFirst;

	iFirst = GetFirstNonZeroDigit();
	iLast = GetLastNonZeroDigit();

	return GetDigitsBetween(iFirst, iLast);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsNAN(void) const
{
	return miFlags & NUMBER_FLAGS_NAN;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsUnderflow(void) const
{
	return miFlags & NUMBER_FLAGS_UNDERFLOW;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsOverflow(void) const
{
	return miFlags & NUMBER_FLAGS_OVERFLOW;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsNegative(void) const
{
	return FixBool(miFlags & NUMBER_FLAGS_NEGATIVE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsPositive(void)
{
	return !IsNegative() && !IsZero();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::IsPositiveOrZero(void) const
{
	return !IsNegative();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateEquals(CNumber* pcNumber, int16 iDecimals)
{
	int16	iThisLastDigit;
	int16	iOtherLastDigit;
	int16	iThisFirstDigit;
	int16	iOtherFirstDigit;
	int32	iResult;

	if (IsError() || pcNumber->IsError())
	{
		return false;
	}

	iThisFirstDigit = GetFirstNonZeroDigit();
	iThisLastDigit = GetLastNonZeroDigit();

	iOtherFirstDigit = pcNumber->GetFirstNonZeroDigit();
	iOtherLastDigit = pcNumber->GetLastNonZeroDigit();

	if (IsNegative() != pcNumber->IsNegative())
	{
		return false;
	}

	if (iThisLastDigit < -iDecimals)
	{
		iThisLastDigit = -iDecimals;
	}
	if (iOtherLastDigit < -iDecimals)
	{
		iOtherLastDigit = -iDecimals;
	}

	if ((iThisFirstDigit != iOtherFirstDigit) || (iThisLastDigit != iOtherLastDigit))
	{
		return false;
	}

	iResult = PrivateCompareDigits(pcNumber, iThisFirstDigit, iOtherFirstDigit, GetDigitsBetween(iThisFirstDigit, iThisLastDigit));
	return iResult == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::Equals(CNumber* pcNumber)
{
	//To the decimals of whichever has more, so that it doesn't matter which is asked.
	return PrivateEquals(pcNumber, (miMaxDecimals > pcNumber->miMaxDecimals) ? miMaxDecimals : pcNumber->miMaxDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
// -1 for a number below zero, 0 for zero and 1 for a number above it.
//
//////////////////////////////////////////////////////////////////////////
int CNumber::PrivateGetSign(void)
{
	if (IsZero())
	{
		return 0;
	}
	return IsNegative() ? -1 : 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateIsAbove(CNumber* pcNumber, bool bOrEqual)
{
	int	iThisSign;
	int	iOtherSign;

	if (IsError() || pcNumber->IsError())
	{
		return false;
	}

	iThisSign = PrivateGetSign();
	iOtherSign = pcNumber->PrivateGetSign();
	if (iThisSign != iOtherSign)
	{
		return iThisSign > iOtherSign;
	}
	if (iThisSign == 0)
	{
		return bOrEqual;
	}
	if (iThisSign < 0)
	{
		//Two negative numbers are in the other order than their digits.
		return bOrEqual ? !PrivateGreaterThan(pcNumber) : !PrivateGreaterThanOrEquals(pcNumber);
	}
	return bOrEqual ? PrivateGreaterThanOrEquals(pcNumber) : PrivateGreaterThan(pcNumber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::GreaterThan(CNumber* pcNumber)
{
	return PrivateIsAbove(pcNumber, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::GreaterThanOrEquals(CNumber* pcNumber)
{
	return PrivateIsAbove(pcNumber, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::LessThan(CNumber* pcNumber)
{
	return pcNumber->GreaterThan(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::LessThanOrEquals(CNumber* pcNumber)
{
	return pcNumber->GreaterThanOrEquals(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateGreaterThan(CNumber* pcNumber)
{
	int16	iThisLastDigit;
	int16	iOtherLastDigit;
	int16	iThisFirstDigit;
	int16	iOtherFirstDigit;
	int32	iResult;

	//Zero's first digit is the units digit so it would look bigger than any number below one.
	if (IsZero())
	{
		return false;
	}
	if (pcNumber->IsZero())
	{
		return true;
	}

	iThisFirstDigit = GetFirstNonZeroDigit();
	iThisLastDigit = GetLastNonZeroDigit();

	iOtherFirstDigit = pcNumber->GetFirstNonZeroDigit();
	iOtherLastDigit = pcNumber->GetLastNonZeroDigit();

	if (iOtherLastDigit > iThisLastDigit)
	{
	}

	if (iThisFirstDigit > iOtherFirstDigit)
	{
		return true;
	}
	else if (iOtherFirstDigit > iThisFirstDigit)
	{
		return false;
	}

	iResult = PrivateCompareDigits(pcNumber, iThisFirstDigit, iThisFirstDigit, GetDigitsBetween(iThisFirstDigit, iThisLastDigit));
	if (iResult > 0)
	{
		return true;
	}
	else if (iResult < 0)
	{
		return false;
	}
	else if (iThisLastDigit < iOtherLastDigit)
	{
		return true;
	}
	else
	{
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateGreaterThanOrEquals(CNumber* pcNumber)
{
	int16		iThisLastDigit;
	int16		iOtherLastDigit;
	int16		iThisFirstDigit;
	int16		iOtherFirstDigit;
	int32		iResult;

	//Zero's first digit is the units digit so it would look bigger than any number below one.
	if (pcNumber->IsZero())
	{
		return true;
	}
	if (IsZero())
	{
		return false;
	}

	iThisFirstDigit = GetFirstNonZeroDigit();
	iThisLastDigit = GetLastNonZeroDigit();

	iOtherFirstDigit = pcNumber->GetFirstNonZeroDigit();
	iOtherLastDigit = pcNumber->GetLastNonZeroDigit();

	if (iOtherLastDigit > iThisLastDigit)
	{
	}

	if (iThisFirstDigit > iOtherFirstDigit)
	{
		return true;
	}
	else if (iOtherFirstDigit > iThisFirstDigit)
	{
		return false;
	}

	iResult = PrivateCompareDigits(pcNumber, iThisFirstDigit, iThisFirstDigit, GetDigitsBetween(iThisFirstDigit, iThisLastDigit));
	if (iResult > 0)
	{
		return true;
	}
	else if (iResult < 0)
	{
		return false;
	}
	else if (iThisLastDigit > iOtherLastDigit)
	{
		return false;
	}
	else
	{
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Add(CNumber* pcNumber)
{
	bool		bThisNegative;
	bool		bOtherNegative;
	CNumber*	pcTemp;

	if (IsError() || pcNumber->IsError())
	{
		PrivateError(pcNumber);
		return this;
	}

	bThisNegative = IsNegative();
	bOtherNegative = pcNumber->IsNegative();

	if (!bThisNegative && !bOtherNegative)
	{
		PrivateAdd(pcNumber);
	}
	else if (bThisNegative && bOtherNegative)
	{
		PrivateAdd(pcNumber);
		SetSign(-1);
	}
	else if (!bThisNegative && bOtherNegative)
	{
		if (PrivateGreaterThanOrEquals(pcNumber))
		{
			PrivateSubtract(pcNumber);
		}
		else
		{
			pcTemp = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
			pcTemp->Init(pcNumber, miMaxWholeNumbers, miMaxDecimals);
			pcTemp->PrivateSubtract(this);
			Copy(pcTemp, miMaxWholeNumbers, miMaxDecimals);
			gcNumberControl.Remove();
			SetSign(IsZero() ? 1 : -1);  //Zero has no sign.
		}
	}
	else if (bThisNegative && !bOtherNegative)
	{
		if (PrivateGreaterThanOrEquals(pcNumber))
		{
			PrivateSubtract(pcNumber);
			SetSign(IsZero() ? 1 : -1);  //Zero has no sign.
		}
		else
		{
			pcTemp = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
			pcTemp->Init(pcNumber, miMaxWholeNumbers, miMaxDecimals);
			pcTemp->PrivateSubtract(this);
			Copy(pcTemp, miMaxWholeNumbers, miMaxDecimals);
			gcNumberControl.Remove();
		}
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Subtract(CNumber* pcNumber)
{
	bool		bThisNegative;
	bool		bOtherNegative;
	CNumber*	pcTemp;

	if (IsError() || pcNumber->IsError())
	{
		PrivateError(pcNumber, true);
		return this;
	}

	bThisNegative = IsNegative();
	bOtherNegative = pcNumber->IsNegative();

	if (!bThisNegative && bOtherNegative)
	{
		PrivateAdd(pcNumber);
	}
	else if (bThisNegative && !bOtherNegative)
	{
		PrivateAdd(pcNumber);
		SetSign(-1);
	}
	else if (bThisNegative && bOtherNegative)
	{
		if (PrivateGreaterThanOrEquals(pcNumber))
		{
			PrivateSubtract(pcNumber);
			SetSign(IsZero() ? 1 : -1);  //Zero has no sign.
		}
		else
		{
			pcTemp = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
			pcTemp->Init(pcNumber, miMaxWholeNumbers, miMaxDecimals);
			pcTemp->PrivateSubtract(this);
			Copy(pcTemp, miMaxWholeNumbers, miMaxDecimals);
			gcNumberControl.Remove();
			SetSign(1);
		}
	}
	else if (!bThisNegative && !bOtherNegative)
	{
		if (PrivateGreaterThanOrEquals(pcNumber))
		{
			PrivateSubtract(pcNumber);
		}
		else
		{
			pcTemp = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
			pcTemp->Init(pcNumber, miMaxWholeNumbers, miMaxDecimals);
			pcTemp->PrivateSubtract(this);
			Copy(pcTemp, miMaxWholeNumbers, miMaxDecimals);
			gcNumberControl.Remove();
			SetSign(IsZero() ? 1 : -1);  //Zero has no sign.
		}
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateError(CNumber* pcNumber, bool bNegate)
{
	if (PrivateNAN(pcNumber))
	{
		return true;
	}
	if (PrivateOverflow(pcNumber, bNegate))
	{
		return true;
	}
	if (PrivateDivisionByZero(pcNumber))
	{
		return true;
	}
	PrivateUnderflow(pcNumber);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An error in a product or a quotient: an overflow has the sign of both
// numbers' signs multiplied.
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateProductError(CNumber* pcNumber)
{
	int16	iSign;

	iSign = GetSign() * pcNumber->GetSign();
	if (PrivateNAN(pcNumber))
	{
		return true;
	}
	if (IsOverflow() || pcNumber->IsOverflow())
	{
		Overflow(iSign);
		return true;
	}
	return PrivateError(pcNumber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateAdd(CNumber* pcNumber)
{
	int16	iLast;
	int16	iFirst;
	int16	iThisFirstDigit;
	int16	iOtherFirstDigit;

	if (PrivateError(pcNumber)) return;

	iLast = PrivateLowestLast(pcNumber);

	iThisFirstDigit = GetFirstNonZeroDigit();
	iOtherFirstDigit = pcNumber->GetFirstNonZeroDigit();

	iFirst = iThisFirstDigit;
	if (iThisFirstDigit < iOtherFirstDigit)
	{
		iFirst = iOtherFirstDigit;
	}
	if (iFirst > miMaxWholeNumbers)
	{
		Overflow(GetSign());
		return;
	}

	//A carry out of the top word, or into the nibbles above the biggest whole number, is too big.
	if ((PrivateAddWords(pcNumber, iFirst, iLast, false) != 0) || PrivateAboveMaximum())
	{
		Overflow(GetSign());
		return;
	}

	if (iFirst < miMaxWholeNumbers)
	{
		iFirst = OffsetDigit(iFirst, 1);
	}
	SetFirstNonZerotDigit(iFirst);

	//The digits outside first and last are still 0: only first and last are found again.
	PrivateFindEnds();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds (or subtracts, bSubtract) pcNumber's digits from iFirst down to
// iLast to this one's, a packed BCD word at a time, and returns the carry
// (or borrow) out of this one's top word.  The words of the two line up
// (the decimal point is on a word boundary in both); pcNumber's digits
// below this one's smallest decimal are left out.  The digits of both
// outside their first and last non zero digits must be 0.
//
//////////////////////////////////////////////////////////////////////////
uint16 CNumber::PrivateAddWords(CNumber* pcNumber, int16 iFirst, int16 iLast, bool bSubtract)
{
	int16	iLow;
	int16	iHigh;
	int16	iDelta;
	int16	iMinimum;
	uint16	uiCarry;
	uint16	uiWord;

	iLow = (int16)(DigitPosition(iLast) >> 2);
	iHigh = (int16)(DigitPosition(iFirst) >> 2);
	iDelta = (int16)((NUMBER_WORD_DIGITS(miMaxDecimals) - NUMBER_WORD_DIGITS(pcNumber->miMaxDecimals)) >> 2);

	//The words pcNumber has.
	if (iLow < iDelta)
	{
		iLow = iDelta;
	}
	if (iHigh > iDelta + pcNumber->NumWords() - 1)
	{
		iHigh = iDelta + pcNumber->NumWords() - 1;
	}
	if (iLow > iHigh)
	{
		return 0;
	}

	uiCarry = 0;
	iMinimum = MinimumPosition();
	if ((iLow == (iMinimum >> 2)) && ((iMinimum & 3) != 0))
	{
		uiWord = (uint16)(pcNumber->mauiDigits[iLow - iDelta] & gauiNumberNibblesFrom[iMinimum & 3]);
		uiCarry = NumberBCD(&mauiDigits[iLow], &uiWord, 1, 0, bSubtract);
		iLow++;
	}
	if (iLow <= iHigh)
	{
		uiCarry = NumberBCD(&mauiDigits[iLow], &pcNumber->mauiDigits[iLow - iDelta], iHigh - iLow + 1, uiCarry, bSubtract);
	}

	return PrivateRipple((int16)(iHigh + 1), uiCarry, bSubtract);
}


//////////////////////////////////////////////////////////////////////////
//
// A carry (or a borrow, bSubtract) of uiCarry into the word iWord, on up
// the words while it goes on: a word of 9999 carries out to 0, a 0 borrows
// to 9999; the first word that doesn't takes the 1.  Returns the carry (or
// borrow) out of the top word.
//
//////////////////////////////////////////////////////////////////////////
uint16 CNumber::PrivateRipple(int16 iWord, uint16 uiCarry, bool bSubtract)
{
	int16	iWords;
	uint16	uiOne;
	uint16*	puiWord;

	if (uiCarry == 0)
	{
		return 0;
	}
	iWords = NumWords();
	puiWord = &mauiDigits[iWord];
	for (; iWord < iWords; iWord++)
	{
		if (*puiWord != (bSubtract ? 0 : 0x9999))
		{
			uiOne = 1;
			return NumberBCD(puiWord, &uiOne, 1, 0, bSubtract);
		}
		*puiWord = bSubtract ? 0x9999 : 0;
		puiWord++;
	}
	return 1;
}


//////////////////////////////////////////////////////////////////////////
//
// This is at least pcNumber (both without their signs).
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateSubtract(CNumber* pcNumber)
{
	int16	iLast;

	if (PrivateError(pcNumber)) return;

	iLast = PrivateLowestLast(pcNumber);
	PrivateAddWords(pcNumber, GetFirstNonZeroDigit(), iLast, true);

	//The digits outside first and last are still 0: only first and last are found again.
	PrivateFindEnds();
}


//////////////////////////////////////////////////////////////////////////
//
// The lower of this number's last non zero digit and pcNumber's, which
// becomes this one's last.  pcNumber's digits below this one's smallest
// decimal are lost (underflow).
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::PrivateLowestLast(CNumber* pcNumber)
{
	int16	iLast;

	iLast = pcNumber->GetLastNonZeroDigit();
	if (iLast < -miMaxDecimals)
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
		iLast = -miMaxDecimals;
	}
	if (iLast < GetLastNonZeroDigit())
	{
		SetLastNonZeroDigit(iLast);
	}
	return GetLastNonZeroDigit();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a digit above the biggest whole number (in the top word's spare
// nibbles) isn't 0: a carry went past it.
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateAboveMaximum(void)
{
	int16	i;

	for (i = (int16)(DigitPosition(miMaxWholeNumbers) + 1); i < NumWords() * 4; i++)
	{
		if (GetNibble(i) != 0)
		{
			return true;
		}
	}
	return false;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Multiply(CNumber* pcMultiplicand)
{
	int16		iThisLastDigit;
	int16		iMultiplicandLastDigit;
	int16		iThisFirstDigit;
	int16		iMultiplicandFirstDigit;
	char		cOtherDigit;
	char		cMost;
	int16		j;
	int16		iOtherDigit;
	int16		iThisWords;
	int16		iShift;
	CNumber*	pcResult;
	CNumber*	pcPlaced;
	CNumber*	pcMultiples;
	uint16*		pauiMultiple;
	int16		iDecimals;
	bool		bUnderflow;

	if (PrivateProductError(pcMultiplicand)) return this;
	bUnderflow = IsUnderflow();

	if ((pcMultiplicand->IsZero()) || (IsZero()))
	{
		Zero(miMaxWholeNumbers, miMaxDecimals);
		if (bUnderflow)
		{
			SetFlag(NUMBER_FLAGS_UNDERFLOW);
		}
		return this;
	}

	iThisLastDigit = GetLastNonZeroDigit();
	iThisFirstDigit = GetFirstNonZeroDigit();

	iMultiplicandLastDigit = pcMultiplicand->GetLastNonZeroDigit();
	iMultiplicandFirstDigit = pcMultiplicand->GetFirstNonZeroDigit();

	iDecimals = miMaxDecimals + 3;

	//The result has three more decimals than this.  The multiples of this (by 1 to 9, each a word longer than this
	//to take the carries) are made one from the one before as the multiplicand's digits need them.
	iThisWords = NumWords();
	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	if (!pcResult)
	{
		return NULL;
	}
	pcPlaced = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcMultiples = gcNumberControl.Add((int16)(9 * 4 * (iThisWords + 1)), 0);
	pcResult->Init(miMaxWholeNumbers, iDecimals);
	memset(pcMultiples->mauiDigits, 0, (size_t)(iThisWords + 1) * sizeof(uint16));
	memcpy(pcMultiples->mauiDigits, mauiDigits, (size_t)iThisWords * sizeof(uint16));
	cMost = 1;

	for (j = iMultiplicandLastDigit; j <= iMultiplicandFirstDigit; j++)
	{
		if (j == 0)
		{
			continue;
		}
		cOtherDigit = pcMultiplicand->GetDigitUnsafe(j);
		if (cOtherDigit == 0)
		{
			continue;
		}
		iOtherDigit = (j > 0) ? (j - 1) : j;

		//The line is this times the digit, moved up by the digit's power of ten.  Its first digit past the biggest
		//whole number overflows; when its last is past the result's smallest decimal the digits beyond are lost.
		if (OffsetDigit(iThisFirstDigit, iOtherDigit) > miMaxWholeNumbers)
		{
			gcNumberControl.Remove(3);
			return Overflow(GetSign() * pcMultiplicand->GetSign());
		}
		if (((iThisLastDigit > 0) ? (iThisLastDigit - 1) : iThisLastDigit) + iOtherDigit < -iDecimals)
		{
			pcResult->SetFlag(NUMBER_FLAGS_UNDERFLOW);
		}

		for (; cMost < cOtherDigit; cMost++)
		{
			pauiMultiple = &pcMultiples->mauiDigits[cMost * (iThisWords + 1)];
			memcpy(pauiMultiple, &pcMultiples->mauiDigits[(cMost - 1) * (iThisWords + 1)], (size_t)(iThisWords + 1) * sizeof(uint16));
			BCDAdd(pauiMultiple, pcMultiples->mauiDigits, iThisWords + 1, 0);
		}

		//A nibble of this at position p is at p + iShift in the result.
		iShift = (int16)(NUMBER_WORD_DIGITS(iDecimals) - NUMBER_WORD_DIGITS(miMaxDecimals) + iOtherDigit);
		pauiMultiple = &pcMultiples->mauiDigits[(cOtherDigit - 1) * (iThisWords + 1)];
		if (!pcResult->PrivateAddPlaced(pauiMultiple, iThisWords + 1, iShift, pcPlaced->mauiDigits))
		{
			gcNumberControl.Remove(3);
			return Overflow(GetSign() * pcMultiplicand->GetSign());
		}
	}

	pcResult->SetFirstNonZerotDigit(miMaxWholeNumbers);
	pcResult->SetLastNonZeroDigit(-iDecimals);
	pcResult->SetSign(GetSign() * pcMultiplicand->GetSign());
	pcResult->PrivateFindEnds();
	Init(pcResult, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
	if (bUnderflow)
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the packed BCD words pauiSource, moved up iShift nibbles (it may be
// negative), to this number's.  The nibbles that land below the smallest
// decimal are left out.  The moved words are put together in pauiPlaced
// (as many words as this).  False if a digit lands above the biggest
// whole number, or a carry goes past it.
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateAddPlaced(uint16* pauiSource, int16 iSourceWords, int16 iShift, uint16* pauiPlaced)
{
	uint16*	puiSource;
	uint16*	puiPlaced;
	int16	iWords;
	int16	iNibbles;
	int16	iWordShift;
	int16	iMinimum;
	int16	iLow;
	int16	iHigh;
	int16	i;
	int16	iSource;
	uint16	uiLow;
	uint16	uiHigh;
	uint16	uiWord;
	uint16	uiCarry;

	iWords = NumWords();
	iNibbles = (int16)(iShift & 3);
	iWordShift = (int16)((iShift - iNibbles) >> 2);
	iMinimum = MinimumPosition();

	//The words the source reaches: from its first word's, to its last word's (and the one its top nibbles go to).
	iLow = iWordShift;
	if (iLow < (iMinimum >> 2))
	{
		iLow = (int16)(iMinimum >> 2);
	}
	iHigh = (int16)(iWordShift + iSourceWords - ((iNibbles == 0) ? 1 : 0));

	//The source words from iLow's on (iLow is at least iWordShift, so the first is in the source).  Words past this
	//number's top must be 0.
	iSource = (int16)(iLow - iWordShift);
	puiSource = &pauiSource[iSource];
	puiPlaced = &pauiPlaced[iLow];
	uiLow = (iSource >= 1) ? puiSource[-1] : 0;
	for (i = iLow; i <= iHigh; i++)
	{
		//This word's high source is the next one's low.
		uiHigh = (iSource < iSourceWords) ? *puiSource : 0;
		uiWord = NumberCombineNibbles(uiHigh, uiLow, iNibbles);
		uiLow = uiHigh;
		puiSource++;
		iSource++;
		if (i < iWords)
		{
			*puiPlaced = uiWord;
			puiPlaced++;
		}
		else if (uiWord != 0)
		{
			return false;
		}
	}
	if (iLow == (iMinimum >> 2))
	{
		pauiPlaced[iLow] &= gauiNumberNibblesFrom[iMinimum & 3];
	}
	if (iHigh >= iWords)
	{
		iHigh = (int16)(iWords - 1);
	}
	if (iLow > iHigh)
	{
		return true;
	}

	uiCarry = BCDAdd(&mauiDigits[iLow], &pauiPlaced[iLow], iHigh - iLow + 1, 0);
	uiCarry = PrivateRipple((int16)(iHigh + 1), uiCarry, false);
	return (uiCarry == 0) && !PrivateAboveMaximum();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Divide(CNumber* pcDivisorIn)
{
	CNumber*	pcDivisor;
	CNumber*	pcPartialDividend;
	char		cThisDigit;
	char		cPartialQuotient;
	CNumber*	pcQuotient;
	int16		iDividendDigit;
	int16		iQuotientDigit;
	bool		bExact;
	int16		iLastDigit;
	int16		iLastDivisorDigit;
	int16		iDecimals;
	bool		bUnderflow;

	if (PrivateProductError(pcDivisorIn)) return this;
	if (pcDivisorIn->IsZero()) return DivisionByZero();
	bUnderflow = IsUnderflow();

	iDecimals = miMaxDecimals + 3;

	pcDivisor = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcPartialDividend = gcNumberControl.Add(miMaxWholeNumbers + 1, iDecimals);
	pcQuotient = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);

	pcDivisor->Init(pcDivisorIn, miMaxWholeNumbers, iDecimals);
	pcDivisor->Absolute();
	iLastDivisorDigit = pcDivisor->GetLastNonZeroDigit();

	iDividendDigit = GetFirstNonZeroDigit();
	iLastDigit = GetLastNonZeroDigit();
	cThisDigit = GetDigitUnsafe(iDividendDigit);
	pcPartialDividend->Digit(iLastDivisorDigit, cThisDigit, miMaxWholeNumbers + 1, iDecimals);

	if (iLastDivisorDigit > 0)
	{
		iLastDivisorDigit--;
	}
	iQuotientDigit = OffsetDigit(iDividendDigit, -iLastDivisorDigit);
	iLastDivisorDigit = pcDivisor->GetLastNonZeroDigit();

	pcQuotient->Init(miMaxWholeNumbers, iDecimals);
	for (;;)
	{
		cPartialQuotient = pcPartialDividend->PrivateDivide(pcDivisor, &bExact);

		if (!((iQuotientDigit > miMaxWholeNumbers) && (cPartialQuotient == 0)))
		{
			pcQuotient->SetDigit(iQuotientDigit, cPartialQuotient);
			if (pcQuotient->IsOverflow())
			{
				gcNumberControl.Remove(3);
				return Overflow(GetSign()*pcDivisorIn->GetSign());
			}
		}

		iDividendDigit = OffsetDigit(iDividendDigit, -1);
		iQuotientDigit = OffsetDigit(iQuotientDigit, -1);

		if (iQuotientDigit < -iDecimals)
		{
			pcQuotient->SetFlag(NUMBER_FLAGS_UNDERFLOW);
			break;
		}

		cThisDigit = GetDigitUnsafe(iDividendDigit);
		if (bExact)
		{
			if (iDividendDigit < iLastDigit)
			{
				break;
			}
			pcPartialDividend->Digit(iLastDivisorDigit, cThisDigit, miMaxWholeNumbers + 1, iDecimals);
		}
		else
		{
			pcPartialDividend->Shift(1);
			pcPartialDividend->SetDigit(iLastDivisorDigit, cThisDigit);
		}
	}

	pcQuotient->SetSign(GetSign() * pcDivisorIn->GetSign());
	pcQuotient->Clean();
	Init(pcQuotient, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
	if (bUnderflow)
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char CNumber::PrivateDivide(CNumber* pcDivisor, bool* pbExact)
{
	char	cDigit;
	int16	iFirst;
	int16	iLast;

	//"this" will contain the remainder.  The divisor is taken off until that borrows (this was smaller), and then put
	//back once: a borrow wraps the words to its top, and adding back carries out of it again.  Both are positive,
	//with the same decimals.
	cDigit = 0;
	if (!IsZero())
	{
		iFirst = GetFirstNonZeroDigit();
		if (pcDivisor->GetFirstNonZeroDigit() > iFirst)
		{
			iFirst = pcDivisor->GetFirstNonZeroDigit();
		}
		iLast = GetLastNonZeroDigit();
		if (pcDivisor->GetLastNonZeroDigit() < iLast)
		{
			iLast = pcDivisor->GetLastNonZeroDigit();
		}
		SetFirstNonZerotDigit(iFirst);
		SetLastNonZeroDigit(iLast);
		while (PrivateAddWords(pcDivisor, iFirst, iLast, true) == 0)
		{
			cDigit++;
		}
		PrivateAddWords(pcDivisor, iFirst, iLast, false);
		PrivateFindEnds();
	}
	*pbExact = IsZero();
	return cDigit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateUnderflow(CNumber* pcNumber)
{
	if (pcNumber->IsUnderflow())
	{
		this->SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateNAN(CNumber* pcNumber)
{
	if (pcNumber->IsNAN())
	{
		NotANumber();
		return true;
	}
	else if (IsNAN())
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateDivisionByZero(CNumber* pcNumber)
{
	if (pcNumber->IsDivisionByZero())
	{
		DivisionByZero();
		return true;
	}
	else if (IsDivisionByZero())
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrivateOverflow(CNumber* pcNumber, bool bNegate)
{
	bool	bOtherNegative;

	bOtherNegative = (pcNumber->IsNegative() != bNegate);
	if (pcNumber->IsOverflow() && IsOverflow())
	{
		if (IsNegative() != bOtherNegative)
		{
			NotANumber();
		}
		return true;
	}
	else if (pcNumber->IsOverflow())
	{
		Overflow(bOtherNegative ? -1 : 1);
		return true;
	}
	else if (IsOverflow())
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateIntegerFactorial(int16 iN, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	CNumber*	pcI;
	uint16		i;

	if (iN < 0)
	{
		NotANumber();
		return;
	}

	One(iMaxWholeNumbers, iMaxDecimals);
	if (iN == 1)
	{
		return;
	}

	pcI = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcI->One(miMaxWholeNumbers, miMaxDecimals);
	for (i = 1; i <= (uint16)iN; i++)
	{
		Multiply(pcI);
		if (IsOverflow())
		{
			break;
		}
		pcI->Increment();
	}
	gcNumberControl.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// The iRoot'th root (2 to 9) of this, which is more than 0, by Newton's
// method.  The first guess is a power of ten that isn't below the root, so
// every step is smaller than the one before until they run out of digits.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateIntegerRoot(int16 iRoot)
{
	CNumber*	pcX;
	CNumber*	pcNext;
	CNumber*	pcOver;
	CNumber*	pcPower;
	CNumber*	pcRootMinusOne;
	CNumber*	pcOneOverRoot;
	int16		iWhole;
	int16		iDecimals;
	int16		iPower;

	//The guess's power has at most a digit more than this for each time it is multiplied.
	iWhole = (int16)(miMaxWholeNumbers + iRoot);
	iDecimals = miMaxDecimals;
	pcX = gcNumberControl.Add(iWhole, iDecimals);
	pcNext = gcNumberControl.Add(iWhole, iDecimals);
	pcOver = gcNumberControl.Add(iWhole, iDecimals);
	pcPower = gcNumberControl.Add(iWhole, iDecimals);
	pcRootMinusOne = gcNumberControl.Add(iWhole, iDecimals);
	pcOneOverRoot = gcNumberControl.Add(iWhole, iDecimals);

	pcRootMinusOne->Init((int32)iRoot - 1, iWhole, iDecimals);
	pcOneOverRoot->Init((int32)iRoot, iWhole, iDecimals)->Inverse();

	//This is less than 10 to the power iPower, so its root is no more than 10 to the power iPower / iRoot, rounded up.
	iPower = GetFirstNonZeroDigit();
	if (iPower > 0)
	{
		iPower = (int16)((iPower + iRoot - 1) / iRoot);
	}
	else
	{
		iPower = (int16)-((-iPower - 1) / iRoot);
	}
	pcX->Digit((int16)((iPower >= 0) ? (iPower + 1) : iPower), 1, iWhole, iDecimals);

	for (;;)
	{
		pcPower->Init(pcX, iWhole, iDecimals)->PrivateIntegerExponent((int32)iRoot - 1);
		pcOver->Init(this, iWhole, iDecimals)->Divide(pcPower);
		pcNext->Init(pcX, iWhole, iDecimals)->Multiply(pcRootMinusOne);
		pcNext->Add(pcOver);
		pcNext->Multiply(pcOneOverRoot);
		if (pcNext->IsError() || !pcNext->LessThan(pcX))
		{
			break;
		}
		pcX->Init(pcNext, iWhole, iDecimals);
	}

	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(6);
}


//////////////////////////////////////////////////////////////////////////
//
// The pcRoot'th root of this, worked out with decimals to spare and
// rounded.  A negative number has only the odd whole roots.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::PrivateRoot(CNumber* pcRoot)
{
	CNumber*	pcResult;
	CNumber*	pcPositiveRoot;
	int16		iDecimals;
	bool		bNegative;

	if (PrivateError(pcRoot)) return this;
	if (pcRoot->IsZero()) return DivisionByZero();
	if (IsZero()) return pcRoot->IsNegative() ? DivisionByZero() : this;

	bNegative = IsNegative();
	if (bNegative && !pcRoot->IsOdd())
	{
		return NotANumber();
	}

	if (pcRoot->IsInteger() && (pcRoot->GetFirstNonZeroDigit() == 1))
	{
		//The power a small number is divided by is smaller still: it needs as many decimals again.
		iDecimals = (int16)(((pcRoot->IntValue() == 2) ? miMaxDecimals : (miMaxDecimals * 2)) + 3);
	}
	else
	{
		iDecimals = (int16)(miMaxDecimals + miMaxWholeNumbers + 5);
	}
	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcPositiveRoot = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult->Init(this, miMaxWholeNumbers, iDecimals)->Absolute();
	pcPositiveRoot->Init(pcRoot, miMaxWholeNumbers, iDecimals)->Absolute();

	if (!pcPositiveRoot->IsInteger() || (pcPositiveRoot->GetFirstNonZeroDigit() != 1))
	{
		pcResult->NaturalLogarithm()->Divide(pcPositiveRoot)->Exponential();
	}
	else if (pcPositiveRoot->IntValue() != 1)
	{
		pcResult->PrivateIntegerRoot((int16)pcPositiveRoot->IntValue());
	}

	if (pcRoot->IsNegative())
	{
		pcResult->Inverse();
	}
	if (bNegative)
	{
		pcResult->Negate();
	}
	PrivateRounded(pcResult);
	gcNumberControl.Remove(1 + 1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// pcNumber, which is left changed, rounded to this one's decimals.  This
// keeps its size.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateRounded(CNumber* pcNumber)
{
	CNumber*	pcHalf;
	int16		iDigit;
	bool		bUnderflow;

	bUnderflow = false;
	if (!pcNumber->IsError() && (pcNumber->miMaxDecimals > miMaxDecimals))
	{
		bUnderflow = pcNumber->GetLastNonZeroDigit() < -miMaxDecimals;
		iDigit = (int16)-(miMaxDecimals + 1);
		pcHalf = gcNumberControl.Add(pcNumber->miMaxWholeNumbers, pcNumber->miMaxDecimals);
		pcHalf->Digit(iDigit, 5, pcNumber->miMaxWholeNumbers, pcNumber->miMaxDecimals);
		pcHalf->SetSign(pcNumber->GetSign());
		pcNumber->Add(pcHalf)->Truncate(iDigit);
		gcNumberControl.Remove();
	}
	Init(pcNumber, miMaxWholeNumbers, miMaxDecimals);
	if (bUnderflow && !IsError())
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateCopy(CNumber* pcNumber, int16 iMaxWholeNumbers, int16 iMaxDecimals)
{
	int16	iThisPosition;
	int16	iOtherPosition;
	size	i;
	int16	iOtherFirst;
	int16	iOtherLast;
	size	iLength;

	//This function assumes that pcNumber is a different size to this.
	miMaxWholeNumbers = iMaxWholeNumbers;
	miMaxDecimals = iMaxDecimals;
	miFlags = 0;
	memset(mauiDigits, 0, (size_t)NumWords() * sizeof(uint16));
	if (pcNumber->IsError())
	{
		miFlags = pcNumber->miFlags;
		miFirstDigit = 0;
		miLastDigit = 0;
		return;
	}

	iOtherFirst = pcNumber->GetFirstNonZeroDigit();
	iOtherLast = pcNumber->GetLastNonZeroDigit();

	if (iOtherFirst > miMaxWholeNumbers)
	{
		Overflow(pcNumber->GetSign());
		return;
	}

	if (iOtherFirst < -(miMaxDecimals))
	{
		//Every digit is smaller than this number can hold.
		Init(iMaxWholeNumbers, iMaxDecimals);
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
		return;
	}

	if (iOtherLast < -(miMaxDecimals))
	{
		iOtherLast = -(miMaxDecimals);
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}

	iLength = GetDigitsBetween(iOtherFirst, iOtherLast);
	iThisPosition = DigitPosition(iOtherFirst);
	iOtherPosition = pcNumber->DigitPosition(iOtherFirst);
	for (i = 0; i < iLength; i++)
	{
		SetNibble(iThisPosition - (int16)i, pcNumber->GetNibble(iOtherPosition - (int16)i));
	}

	SetFirstNonZerotDigit(iOtherFirst);
	SetLastNonZeroDigit(iOtherLast);

	SetSign(pcNumber->GetSign());
	if (pcNumber->IsUnderflow())
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}
	Clean();
}


//////////////////////////////////////////////////////////////////////////
//
// this^iExponent.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateIntegerExponent(int32 iExponent)
{
	if (iExponent == 0)
	{
		One(miMaxWholeNumbers, miMaxDecimals);
	}
	else if (iExponent == 2)
	{
		Squared();
	}
	else if (iExponent == 3)
	{
		Cubed();
	}
	else if (iExponent > 1)
	{
		PrivateWholePower((uint32)iExponent, NULL);
	}
	else if (iExponent < 0)
	{
		PrivateInversePower(0 - (uint32)iExponent, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// this^pcExponentIn, which is a whole number.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateIntegerExponent(CNumber* pcExponentIn)
{
	CNumber*	pcExponent;
	int16		iMaxWholeNumbers;
	int16		iMaxDecimals;

	if (pcExponentIn->GetFirstNonZeroDigit() <= 9)
	{
		PrivateIntegerExponent(pcExponentIn->IntValue());
		return;
	}

	iMaxWholeNumbers = pcExponentIn->miMaxWholeNumbers;
	iMaxDecimals = (int16)((pcExponentIn->miMaxDecimals > 0) ? pcExponentIn->miMaxDecimals : 1);  //To halve it.
	pcExponent = gcNumberControl.Add(iMaxWholeNumbers, iMaxDecimals);
	pcExponent->Init(pcExponentIn, iMaxWholeNumbers, iMaxDecimals)->Absolute();
	if (pcExponentIn->IsNegative())
	{
		PrivateInversePower(0, pcExponent);
	}
	else
	{
		PrivateWholePower(0, pcExponent);
	}
	gcNumberControl.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// this^uiExponent, or this^pcExponent when it isn't NULL, a whole number
// above zero which is left 0.  It is squared once for each of the
// exponent's bits, with decimals to spare for what the squarings lose.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateWholePower(uint32 uiExponent, CNumber* pcExponent)
{
	CNumber*	pcResult;
	CNumber*	pcBase;
	CNumber*	pcHalf;
	int16		iDecimals;
	uint32		i;
	bool		bOdd;

	iDecimals = (int16)(miMaxDecimals + 3);
	if (pcExponent)
	{
		iDecimals = (int16)(iDecimals + pcExponent->GetWholeNumbers());
	}
	else
	{
		for (i = uiExponent; i != 0; i /= 10)
		{
			iDecimals++;
		}
	}

	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcBase = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcHalf = gcNumberControl.Add(1, 1);
	pcResult->One(miMaxWholeNumbers, iDecimals);
	pcBase->Init(this, miMaxWholeNumbers, iDecimals);
	pcHalf->Half(1, 1);
	for (;;)
	{
		bOdd = pcExponent ? pcExponent->IsOdd() : ((uiExponent & 1) != 0);
		if (bOdd)
		{
			pcResult->Multiply(pcBase);
		}

		if (pcExponent)
		{
			if (bOdd)
			{
				pcExponent->Decrement();
			}
			pcExponent->Multiply(pcHalf);
		}
		uiExponent >>= 1;
		if (pcExponent ? pcExponent->IsZero() : (uiExponent == 0))
		{
			break;
		}
		pcBase->Squared();
	}
	Init(pcResult, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
}


//////////////////////////////////////////////////////////////////////////
//
// 1 / this^uiExponent, or 1 / this^pcExponent when it isn't NULL, as
// PrivateWholePower takes them.  A number below one is turned over first,
// since its power has few digits left or none.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateInversePower(uint32 uiExponent, CNumber* pcExponent)
{
	CNumber*	pcPower;
	int16		iDecimals;
	bool		bBelowOne;

	if (IsError())
	{
		return;
	}
	if (IsZero())
	{
		DivisionByZero();
		return;
	}

	bBelowOne = GetFirstNonZeroDigit() < 0;
	iDecimals = (int16)(miMaxDecimals + (bBelowOne ? miMaxWholeNumbers : 0) + 3);
	//noinspection RepeatedExpression: a scratch number is taken and given back in the function that uses it.
	pcPower = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcPower->Init(this, miMaxWholeNumbers, iDecimals);
	if (bBelowOne)
	{
		pcPower->Inverse();
	}
	pcPower->PrivateWholePower(uiExponent, pcExponent);
	if (!bBelowOne)
	{
		if (pcPower->IsOverflow())
		{
			//One over it is smaller than this number can hold.
			pcPower->Zero(miMaxWholeNumbers, iDecimals);
			pcPower->SetFlag(NUMBER_FLAGS_UNDERFLOW);
		}
		else
		{
			pcPower->Inverse();
		}
	}
	//noinspection RepeatedExpression: a scratch number is taken and given back in the function that uses it.
	Init(pcPower, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove();
}


//////////////////////////////////////////////////////////////////////////
//
// What is left of this when pcNumber is taken from it as many whole times
// as it goes, with this one's sign, as C's % has it.  It is worked out by
// long division, so it is exact however many times that is.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Modulus(CNumber* pcNumber)
{
	CNumber*	pcRemainder;
	CNumber*	pcDivisor;
	CNumber*	pcShifted;
	int16		iMaxWholeNumbers;
	int16		iMaxDecimals;
	int16		iShift;

	if (PrivateError(pcNumber)) return this;
	if (pcNumber->IsZero()) return DivisionByZero();
	if (IsZero()) return this;

	iMaxWholeNumbers = (miMaxWholeNumbers > pcNumber->miMaxWholeNumbers) ? miMaxWholeNumbers : pcNumber->miMaxWholeNumbers;
	iMaxDecimals = (miMaxDecimals > pcNumber->miMaxDecimals) ? miMaxDecimals : pcNumber->miMaxDecimals;
	pcRemainder = gcNumberControl.Add(iMaxWholeNumbers, iMaxDecimals);
	pcDivisor = gcNumberControl.Add(iMaxWholeNumbers, iMaxDecimals);
	pcShifted = gcNumberControl.Add(iMaxWholeNumbers, iMaxDecimals);
	pcRemainder->Init(this, iMaxWholeNumbers, iMaxDecimals)->Absolute();
	pcDivisor->Init(pcNumber, iMaxWholeNumbers, iMaxDecimals)->Absolute();

	iShift = (int16)(pcRemainder->DigitPosition(pcRemainder->GetFirstNonZeroDigit()) - pcDivisor->DigitPosition(pcDivisor->GetFirstNonZeroDigit()));
	for (; iShift >= 0; iShift--)
	{
		pcShifted->Init(pcDivisor, iMaxWholeNumbers, iMaxDecimals)->Shift(iShift);
		while (pcRemainder->PrivateGreaterThanOrEquals(pcShifted))
		{
			pcRemainder->PrivateSubtract(pcShifted);
		}
	}

	if (IsNegative())
	{
		pcRemainder->Negate();
	}
	Init(pcRemainder, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Inverse(void)
{
	CNumber*	pcOne;

	pcOne = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcOne->One(miMaxWholeNumbers, miMaxDecimals)->Divide(this);
	Copy(pcOne, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Negate(void)
{
	//Zero has no sign.
	SetSign((IsNegative() || IsZero()) ? 1 : -1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Absolute(void)
{
	ClearFlag(NUMBER_FLAGS_NEGATIVE);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Decrement(void)
{
	CNumber*	pcOne;

	pcOne = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	Subtract(pcOne->One(miMaxWholeNumbers, miMaxDecimals));
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::LogicalNot(void)
{
	CNumber*	pcZero;

	pcZero = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	if (Equals(pcZero->Zero(miMaxWholeNumbers, miMaxDecimals)))
	{
		One(miMaxWholeNumbers, miMaxDecimals);
	}
	else
	{
		Zero(miMaxWholeNumbers, miMaxDecimals);
	}
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::LogicalOr(CNumber* pcRight)
{
	CNumber*	pcZero;
	bool		bLeftZero;
	bool		bRightZero;

	pcZero = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	bLeftZero = Equals(pcZero->Zero(miMaxWholeNumbers, miMaxDecimals));
	bRightZero = pcRight->Equals(pcZero);
	if (bLeftZero && bRightZero)
	{
		Zero(miMaxWholeNumbers, miMaxDecimals);
	}
	else
	{
		One(miMaxWholeNumbers, miMaxDecimals);
	}
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::LogicalAnd(CNumber* pcRight)
{
	CNumber*	pcZero;
	bool		bLeftZero;
	bool		bRightZero;

	pcZero = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	bLeftZero = Equals(pcZero->Zero(miMaxWholeNumbers, miMaxDecimals));
	bRightZero = pcRight->Equals(pcZero);
	if (bLeftZero || bRightZero)
	{
		Zero(miMaxWholeNumbers, miMaxDecimals);
	}
	else
	{
		One(miMaxWholeNumbers, miMaxDecimals);
	}
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Increment(void)
{
	CNumber*	pcOne;

	pcOne = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	Add(pcOne->One(miMaxWholeNumbers, miMaxDecimals));
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// this^pcExponentIn.  A power that isn't a whole number is worked out from
// the natural logarithm, with decimals to spare for a result of many whole
// numbers, and rounded.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Power(CNumber* pcExponentIn)
{
	CNumber*	pcResult;
	int16		iDecimals;

	if (PrivateError(pcExponentIn))
	{
		return this;
	}
	if (pcExponentIn->IsInteger())
	{
		PrivateIntegerExponent(pcExponentIn);
		return this;
	}
	if (IsZero())
	{
		return pcExponentIn->IsNegative() ? DivisionByZero() : this;
	}
	if (IsNegative())
	{
		return NotANumber();
	}

	iDecimals = (int16)(miMaxDecimals + miMaxWholeNumbers + 5);
	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult->Init(this, miMaxWholeNumbers, iDecimals);
	pcResult->NaturalLogarithm()->Multiply(pcExponentIn)->Exponential();
	PrivateRounded(pcResult);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Root(CNumber* pcRoot)
{
	return PrivateRoot(pcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::ArithmeticGeometricMean(CNumber* pcOther)
{
	CNumber*	pcAn;
	CNumber*	pcGn;
	CNumber*	pcAn_1;
	CNumber*	pcGn_1;
	int32		iDecimals;
	CNumber*	pcTwo;
	bool		bFirst;

	if (PrivateError(pcOther)) return this;
	if (IsNegative() || pcOther->IsNegative()) return NotANumber();

	iDecimals = miMaxDecimals + 3;
	pcAn = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcGn = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcAn_1 = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcGn_1 = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcTwo = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);

	pcTwo->Init(2, miMaxWholeNumbers, iDecimals);

	pcAn->Init(this, miMaxWholeNumbers, iDecimals);
	pcGn->Init(pcOther, miMaxWholeNumbers, iDecimals);

	bFirst = true;
	for (;;)
	{
		pcAn_1->Init(pcAn, miMaxWholeNumbers, iDecimals);
		pcAn_1->Add(pcGn);
		pcAn_1->Divide(pcTwo);

		pcGn_1->Init(pcAn, miMaxWholeNumbers, iDecimals);
		pcGn_1->Multiply(pcGn);
		pcGn_1->SquareRoot();

		//After the first step the arithmetic mean is the bigger and falls: once it doesn't, the digits have run out.
		if (pcAn_1->IsError() || pcAn_1->Equals(pcGn_1) || (!bFirst && !pcAn_1->LessThan(pcAn)))
		{
			break;
		}
		bFirst = false;

		pcAn->Init(pcAn_1, miMaxWholeNumbers, iDecimals);
		pcGn->Init(pcGn_1, miMaxWholeNumbers, iDecimals);
	}

	PrivateRounded(pcAn_1);
	gcNumberControl.Remove(5);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Exponential(void)  //e^this
{
	//Also	=	cosh(x)+sinh(x)
	uint32		i;
	CNumber*	pcFractional;
	CNumber*	pcIntegral;
	CNumber*	pcOne;
	CNumber*	pcPart;
	CNumber*	pcNumber;
	CNumber*	pcE;
	CNumber*	pcResult;
	int32		iDecimals;

	if (IsError())
	{
		return this;
	}

	//e^integral can have up to miMaxWholeNumbers digits before the point so miMaxDecimals decimal places
	//are not enough precision for the last decimal place of the result to be correct.
	iDecimals = miMaxDecimals + miMaxWholeNumbers + 3;
	pcFractional = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcIntegral = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcOne = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);

	pcResult->Init(this, miMaxWholeNumbers, iDecimals);
	pcIntegral->Init(this, miMaxWholeNumbers, iDecimals);
	pcFractional->Init(this, miMaxWholeNumbers, iDecimals);
	pcFractional->Fractional();
	pcIntegral->Integer();
	pcOne->One(miMaxWholeNumbers, iDecimals);

	if (IsZero())
	{
		gcNumberControl.Remove(4);
		return One(miMaxWholeNumbers, miMaxDecimals);
	}

	pcPart = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcNumber = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcE = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);

	pcResult->One(miMaxWholeNumbers, iDecimals);
	for (i = (uint32)iDecimals; i > 0; i--)
	{
		pcPart->Init(pcFractional, miMaxWholeNumbers, iDecimals);
		pcNumber->Init((int32)i, miMaxWholeNumbers, iDecimals);
		pcPart->Divide(pcNumber);
		pcResult->Multiply(pcPart);
		pcResult->Increment();
	}

	pcE->E(miMaxWholeNumbers, iDecimals);
	pcE->PrivateIntegerExponent(pcIntegral);
	pcResult->Multiply(pcE);
	PrivateRounded(pcResult);
	gcNumberControl.Remove(7);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// The logarithm of this, which is more than 0, to the base pcBase, which is
// more than 1: its whole number and then a bit at a time.  Neither is an
// error, and nothing is rounded.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateLogarithm(CNumber* pcBase)
{
	//Read the wiki for a faster implementation.

	CNumber*	pcOne;
	int32		iInteger;
	CNumber*	pcInverseBase;
	CNumber*	pcDecimal;
	CNumber*	pcPartial;
	CNumber*	pcPointFive;
	CNumber*	pcResult;
	int32		iSign;
	int32		iDecimals;
	int16		iWholeNumbers;

	iDecimals = miMaxDecimals;

	//One over a number below 1 has as many whole number digits as it has decimals to its first digit, and one more.
	//A number less than the base is squared.
	iWholeNumbers = miMaxWholeNumbers;
	if (1 - GetFirstNonZeroDigit() > iWholeNumbers)
	{
		iWholeNumbers = (int16)(1 - GetFirstNonZeroDigit());
	}
	if (2 * pcBase->GetFirstNonZeroDigit() > iWholeNumbers)
	{
		iWholeNumbers = (int16)(2 * pcBase->GetFirstNonZeroDigit());
	}

	pcOne = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcOne->One(iWholeNumbers, iDecimals);
	pcResult = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcResult->Copy(this, iWholeNumbers, iDecimals);

	if (pcResult->Equals(pcOne))
	{
		gcNumberControl.Remove(1 + 1);
		Zero(miMaxWholeNumbers, miMaxDecimals);
		return;
	}

	iSign = 1;
	if (pcResult->LessThan(pcOne))
	{
		iSign = -1;
		pcResult->Inverse();
	}

	iInteger = 0;

	pcInverseBase = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcInverseBase->Init(pcBase, iWholeNumbers, iDecimals);
	pcInverseBase->Inverse();

	while (pcResult->LessThan(pcOne))
	{
		iInteger--;
		pcResult->Multiply(pcBase);
	}

	while (pcResult->GreaterThanOrEquals(pcBase))
	{
		iInteger++;
		pcResult->Multiply(pcInverseBase);
	}

	pcPointFive = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcPartial = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcDecimal = gcNumberControl.Add(iWholeNumbers, iDecimals);

	pcPointFive->Init("0.5", iWholeNumbers, iDecimals);
	pcPartial->Init(pcPointFive, iWholeNumbers, iDecimals);
	pcDecimal->Zero(iWholeNumbers, iDecimals);
	pcResult->Squared();

	for (;;)
	{
		if (pcResult->GreaterThanOrEquals(pcBase))
		{
			pcDecimal->Add(pcPartial);
			pcResult->Divide(pcBase);
		}
		pcPartial->Multiply(pcPointFive);
		if (pcPartial->IsZero() || (pcPartial->GetFirstNonZeroDigit() <= -miMaxDecimals))
		{
			break;
		}
		pcResult->Squared();
	}
	pcResult->Init(iInteger, iWholeNumbers, iDecimals);
	pcResult->Add(pcDecimal);
	pcResult->SetSign(pcResult->IsZero() ? 1 : iSign);
	Copy(pcResult, miMaxWholeNumbers, miMaxDecimals);

	gcNumberControl.Remove(6);
}


//////////////////////////////////////////////////////////////////////////
//
// How many decimals a logarithm is worked out to, to be right in the last
// of this one's.
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::PrivateLogarithmDecimals(void) const
{
	if (miMaxDecimals > 100)
	{
		return (int16)(miMaxDecimals + 7);
	}
	return (int16)(miMaxDecimals + ((miMaxDecimals > 50) ? 6 : 5));
}


//////////////////////////////////////////////////////////////////////////
//
// log_pcBase(this).  There is none to a base of 1 or less.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Logarithm(CNumber* pcBase)
{
	CNumber*	pcResult;
	CNumber*	pcWideBase;
	int16		iDecimals;
	bool		bBelowTwo;

	if (PrivateError(pcBase))
	{
		return this;
	}
	if (IsZero() || IsNegative() || pcBase->IsZero() || pcBase->IsNegative())
	{
		return NotANumber();
	}

	//Dividing by a base near 1 until it goes no more could take for ever.  Its natural logarithm is as near 0, and what
	//this one's is divided by needs its decimals twice over.
	bBelowTwo = pcBase->GetFirstNonZeroDigit() < 0;
	iDecimals = PrivateLogarithmDecimals();
	if (!bBelowTwo && (pcBase->IntValue() == 1) && (pcBase->GetFirstNonZeroDigit() == 1))
	{
		pcWideBase = gcNumberControl.Add(pcBase->miMaxWholeNumbers, pcBase->miMaxDecimals);
		pcWideBase->Init(pcBase, pcBase->miMaxWholeNumbers, pcBase->miMaxDecimals)->Fractional();
		if (!pcWideBase->IsZero())
		{
			bBelowTwo = true;
			iDecimals = (int16)(iDecimals - 2 * pcWideBase->GetFirstNonZeroDigit());
		}
		else
		{
			gcNumberControl.Remove();
			return NotANumber();
		}
		gcNumberControl.Remove();
	}
	else if (bBelowTwo)
	{
		return NotANumber();
	}

	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcWideBase = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult->Init(this, miMaxWholeNumbers, iDecimals);
	pcWideBase->Init(pcBase, miMaxWholeNumbers, iDecimals);
	if (bBelowTwo)
	{
		pcResult->NaturalLogarithm()->Divide(pcWideBase->NaturalLogarithm());
	}
	else if (pcWideBase->IsError())
	{
		pcResult->Copy(pcWideBase, miMaxWholeNumbers, iDecimals);
	}
	else
	{
		pcResult->PrivateLogarithm(pcWideBase);
	}
	PrivateRounded(pcResult);
	gcNumberControl.Remove(1 + 1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::NaturalLogarithm(void)
{
	CNumber*	pcE;
	CNumber*	pcResult;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	if (IsZero() || IsNegative())
	{
		return NotANumber();
	}

	iDecimals = PrivateLogarithmDecimals();
	pcE = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult->Init(this, miMaxWholeNumbers, iDecimals);
	pcResult->PrivateLogarithm(pcE->E(miMaxWholeNumbers, iDecimals));
	PrivateRounded(pcResult);
	gcNumberControl.Remove(1 + 1);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::PrivateLogarithmTo(int32 iBase)
{
	CNumber*	pcBase;

	pcBase = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	Logarithm(pcBase->Init(iBase, miMaxWholeNumbers, miMaxDecimals));
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::CommonLogarithm(void)
{
	return PrivateLogarithmTo(10);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::BinaryLogarithm(void)
{
	return PrivateLogarithmTo(2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::PrivateWholeRoot(int32 iRoot)
{
	CNumber*	pcRoot;

	pcRoot = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	PrivateRoot(pcRoot->Init(iRoot, miMaxWholeNumbers, miMaxDecimals));
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::SquareRoot(void)
{
	return PrivateWholeRoot(2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::CubeRoot(void)
{
	return PrivateWholeRoot(3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Squared(void)
{
	CNumber*	pcTemp;

	pcTemp = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	Multiply(pcTemp->Init(this, miMaxWholeNumbers, miMaxDecimals));
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Cubed(void)
{
	CNumber*	pcTemp;

	pcTemp = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	Multiply(pcTemp->Init(this, miMaxWholeNumbers, miMaxDecimals));
	Multiply(pcTemp);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// sin(this), this in radians.  It works to the whole numbers' digits more
// decimals than its own (and guard decimals), so that a large angle keeps
// its decimals when whole turns are taken from it.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Sine(void)
{
	CNumber*	pcX;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + miMaxWholeNumbers + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcX = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcX->Init(this, miMaxWholeNumbers, iDecimals);
	pcX->PrivateSine();
	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// cos(this), this in radians, worked as Sine.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Cosine(void)
{
	CNumber*	pcX;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + miMaxWholeNumbers + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcX = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcX->Init(this, miMaxWholeNumbers, iDecimals);
	pcX->PrivateCosine();
	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// tan(this), this in radians: sin(this) / cos(this), worked as Sine.
// Division by zero where the cosine is zero to the working decimals.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::Tangent(void)
{
	CNumber*	pcSine;
	CNumber*	pcCosine;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + miMaxWholeNumbers + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcSine = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcCosine = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcSine->Init(this, miMaxWholeNumbers, iDecimals)->PrivateSine();
	pcCosine->Init(this, miMaxWholeNumbers, iDecimals)->PrivateCosine();
	pcSine->Divide(pcCosine);
	Init(pcSine, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(2);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// sin(this) to this number's own decimals (the callers add guard decimals
// and the whole numbers' digits).
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::PrivateSine(void)
{
	PrivateTrigonometricSeries(false);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// cos(this) to this number's own decimals, as PrivateSine.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::PrivateCosine(void)
{
	PrivateTrigonometricSeries(true);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// sin(this) or cos(this) to this number's own decimals.  Whole turns are
// taken from the angle, bringing it to -pi to pi, then x = +-pi - x brings
// it to -pi/2 to pi/2 (the sine is the same, the cosine negated), where
// the series converge: x - x^3/3! + x^5/5! ... and 1 - x^2/2! + x^4/4! ...
// The cosine of 0 is then exactly 1.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateTrigonometricSeries(bool bCosine)
{
	CNumber*	pcPi;
	CNumber*	pcHalfPi;
	CNumber*	pcTurn;
	CNumber*	pcXSquared;
	CNumber*	pcTerm;
	CNumber*	pcSum;
	CNumber*	pcDivisor;
	int32		i;
	int32		iFirst;
	bool		bNegate;

	pcPi = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcHalfPi = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcTurn = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcXSquared = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcTerm = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcSum = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcDivisor = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);

	pcPi->Pi(miMaxWholeNumbers, miMaxDecimals);
	pcDivisor->Two(miMaxWholeNumbers, miMaxDecimals);
	pcHalfPi->Init(pcPi, miMaxWholeNumbers, miMaxDecimals)->Divide(pcDivisor);
	pcTurn->Init(pcPi, miMaxWholeNumbers, miMaxDecimals)->Multiply(pcDivisor);

	pcTerm->Init(this, miMaxWholeNumbers, miMaxDecimals)->Divide(pcTurn)->Integer()->Multiply(pcTurn);
	Subtract(pcTerm);
	pcTerm->Init(this, miMaxWholeNumbers, miMaxDecimals)->Absolute();
	if (pcTerm->GreaterThan(pcPi))
	{
		pcTurn->SetPositive(!IsNegative());
		Subtract(pcTurn);
	}
	bNegate = false;
	pcTerm->Init(this, miMaxWholeNumbers, miMaxDecimals)->Absolute();
	if (pcTerm->GreaterThan(pcHalfPi))
	{
		pcPi->SetPositive(!IsNegative());
		Negate()->Add(pcPi);
		bNegate = bCosine;
	}

	pcXSquared->Init(this, miMaxWholeNumbers, miMaxDecimals)->Squared()->Negate();
	if (bCosine)
	{
		pcTerm->One(miMaxWholeNumbers, miMaxDecimals);
		iFirst = 1;
	}
	else
	{
		pcTerm->Init(this, miMaxWholeNumbers, miMaxDecimals);
		iFirst = 2;
	}
	pcSum->Init(pcTerm, miMaxWholeNumbers, miMaxDecimals);
	for (i = 0; i <= miMaxDecimals; i++)
	{
		pcTerm->Multiply(pcXSquared);
		pcTerm->Divide(pcDivisor->Init((2 * i + iFirst) * (2 * i + iFirst + 1), miMaxWholeNumbers, miMaxDecimals));
		if (pcTerm->IsZero())
		{
			break;
		}
		pcSum->Add(pcTerm);
	}
	if (bNegate)
	{
		pcSum->Negate();
	}
	Init(pcSum, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(7);
}


//////////////////////////////////////////////////////////////////////////
//
// asin(this) in radians, from -pi/2 to pi/2: atan(x / sqrt(1 - x^2)).
// Not a number outside -1 to 1.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::ArcSine(void)
{
	CNumber*	pcX;
	CNumber*	pcRoot;
	int16		iDecimals;
	int16		iCompare;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcX = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcRoot = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcX->Init(this, miMaxWholeNumbers, iDecimals);
	pcRoot->Init(this, miMaxWholeNumbers, iDecimals)->Absolute();
	iCompare = pcRoot->PrivateCompareToOne();
	if (iCompare > 0)
	{
		gcNumberControl.Remove(2);
		return NotANumber();
	}
	if (iCompare == 0)
	{
		pcX->Pi(miMaxWholeNumbers, iDecimals, !IsNegative());
		pcRoot->Two(miMaxWholeNumbers, iDecimals);
		pcX->Divide(pcRoot);
	}
	else
	{
		pcRoot->Init(this, miMaxWholeNumbers, iDecimals)->Squared()->Negate()->Increment()->SquareRoot();
		pcX->Divide(pcRoot);
		pcX->PrivateArcTangent();
	}
	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(2);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// acos(this) in radians, from 0 to pi: pi/2 - asin(this).  Not a number
// outside -1 to 1.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::ArcCosine(void)
{
	CNumber*	pcArcSine;
	CNumber*	pcResult;
	CNumber*	pcTwo;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcArcSine = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcResult = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcTwo = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcArcSine->Init(this, miMaxWholeNumbers, iDecimals)->ArcSine();
	if (pcArcSine->IsError())
	{
		gcNumberControl.Remove(3);
		return NotANumber();
	}
	pcResult->Pi(miMaxWholeNumbers, iDecimals)->Divide(pcTwo->Two(miMaxWholeNumbers, iDecimals));
	pcResult->Subtract(pcArcSine);
	Init(pcResult, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// atan(this) in radians, from -pi/2 to pi/2.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::ArcTangent(void)
{
	CNumber*	pcX;

	if (IsError())
	{
		return this;
	}
	pcX = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS);
	pcX->Init(this, miMaxWholeNumbers, miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS);
	pcX->PrivateArcTangent();
	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove();
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// atan(this) in radians, to this number's own decimals (the callers add
// guard decimals).  Above 1 it is sign*pi/2 - atan(1/x); then the angle is
// halved three times, x / (1 + sqrt(1 + x^2)), so that x is below 0.1 and
// the series x - x^3/3 + x^5/5 ... gains two digits a term.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateArcTangent(void)
{
	CNumber*	pcX;
	CNumber*	pcXSquared;
	CNumber*	pcPower;
	CNumber*	pcTerm;
	CNumber*	pcSum;
	CNumber*	pcDivisor;
	bool		bInverted;
	bool		bNegative;
	int32		i;
	int32		iHalvings;

	if (IsZero())
	{
		return;
	}
	pcX = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcXSquared = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcPower = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcTerm = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcSum = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcDivisor = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);

	bNegative = IsNegative();
	pcX->Init(this, miMaxWholeNumbers, miMaxDecimals)->Absolute();
	bInverted = pcX->PrivateCompareToOne() > 0;
	if (bInverted)
	{
		pcX->Inverse();
	}
	for (iHalvings = 0; iHalvings < 3; iHalvings++)
	{
		pcDivisor->Init(pcX, miMaxWholeNumbers, miMaxDecimals)->Squared()->Increment()->SquareRoot()->Increment();
		pcX->Divide(pcDivisor);
	}

	pcXSquared->Init(pcX, miMaxWholeNumbers, miMaxDecimals)->Squared();
	pcPower->Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	pcSum->Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	for (i = 1; i <= miMaxDecimals; i++)
	{
		pcPower->Multiply(pcXSquared)->Negate();
		pcTerm->Init(pcPower, miMaxWholeNumbers, miMaxDecimals);
		pcTerm->Divide(pcDivisor->Init(2 * i + 1, miMaxWholeNumbers, miMaxDecimals));
		if (pcTerm->IsZero())
		{
			break;
		}
		pcSum->Add(pcTerm);
	}
	pcSum->Multiply(pcDivisor->Init(8, miMaxWholeNumbers, miMaxDecimals));

	if (bInverted)
	{
		pcTerm->Pi(miMaxWholeNumbers, miMaxDecimals)->Divide(pcDivisor->Two(miMaxWholeNumbers, miMaxDecimals));
		pcTerm->Subtract(pcSum);
		pcSum->Init(pcTerm, miMaxWholeNumbers, miMaxDecimals);
	}
	if (bNegative)
	{
		pcSum->Negate();
	}
	Init(pcSum, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(6);
}


//////////////////////////////////////////////////////////////////////////
//
// The sign of |this| - 1: -1 below one, 0 at one, 1 above.
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::PrivateCompareToOne(void)
{
	CNumber*	pcOne;
	CNumber*	pcAbsolute;
	int16		iCompare;

	pcOne = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcAbsolute = gcNumberControl.Add(miMaxWholeNumbers, miMaxDecimals);
	pcOne->One(miMaxWholeNumbers, miMaxDecimals);
	pcAbsolute->Init(this, miMaxWholeNumbers, miMaxDecimals)->Absolute();
	if (pcAbsolute->Equals(pcOne))
	{
		iCompare = 0;
	}
	else if (pcAbsolute->GreaterThan(pcOne))
	{
		iCompare = 1;
	}
	else
	{
		iCompare = -1;
	}
	gcNumberControl.Remove(2);
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// sinh(this): (e^this - e^-this) / 2.
// It works to one whole number more, as e^this can be twice the answer.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::HyperbolicSine(void)
{
	CNumber*	pcExp;
	CNumber*	pcInverse;
	CNumber*	pcTwo;
	int16		iDecimals;
	int16		iWholeNumbers;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	iWholeNumbers = miMaxWholeNumbers + 1;
	pcExp = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcInverse = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcTwo = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcExp->Init(this, iWholeNumbers, iDecimals)->Exponential();
	pcInverse->Init(this, iWholeNumbers, iDecimals)->Negate()->Exponential();
	pcTwo->Two(iWholeNumbers, iDecimals);
	pcExp->Subtract(pcInverse)->Divide(pcTwo);
	Init(pcExp, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// cosh(this): (e^this + e^-this) / 2.
// It works to one whole number more, as e^this can be twice the answer.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::HyperbolicCosine(void)
{
	CNumber*	pcExp;
	CNumber*	pcInverse;
	CNumber*	pcTwo;
	int16		iDecimals;
	int16		iWholeNumbers;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	iWholeNumbers = miMaxWholeNumbers + 1;
	pcExp = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcInverse = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcTwo = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcExp->Init(this, iWholeNumbers, iDecimals)->Exponential();
	pcInverse->Init(this, iWholeNumbers, iDecimals)->Negate()->Exponential();
	pcTwo->Two(iWholeNumbers, iDecimals);
	pcExp->Add(pcInverse)->Divide(pcTwo);
	Init(pcExp, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(3);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// tanh(this): (1 - e^-2|this|) / (1 + e^-2|this|), with this's sign, so
// that a large number doesn't overflow.  Past the working decimals'
// reach, |this| above 1.2 times them (e^-2|this| is then below their last
// digit), it is 1 less that last digit: below 1, as tanh is.  It works to
// the whole numbers e^2|this| needs below that.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::HyperbolicTangent(void)
{
	CNumber*	pcExp;
	CNumber*	pcDenominator;
	bool		bNegative;
	int16		iDecimals;
	int16		iWholeNumbers;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	iWholeNumbers = (iDecimals * 11) / 10 + 2;
	if (iWholeNumbers < miMaxWholeNumbers)
	{
		iWholeNumbers = miMaxWholeNumbers;
	}
	pcExp = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcDenominator = gcNumberControl.Add(iWholeNumbers, iDecimals);
	pcExp->Init(this, iWholeNumbers, iDecimals)->Absolute();
	bNegative = IsNegative();
	if (pcExp->GreaterThan(pcDenominator->Init((int32)((iDecimals * 6) / 5 + 1), iWholeNumbers, iDecimals)))
	{
		pcDenominator->Digit(-iDecimals, 1, iWholeNumbers, iDecimals);
		pcExp->One(iWholeNumbers, iDecimals)->Subtract(pcDenominator);
	}
	else
	{
		pcExp->Multiply(pcDenominator->Two(iWholeNumbers, iDecimals))->Negate()->Exponential();
		pcDenominator->Init(pcExp, iWholeNumbers, iDecimals)->Increment();
		pcExp->Negate()->Increment()->Divide(pcDenominator);
	}
	pcExp->SetPositive(!bNegative);
	Init(pcExp, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(2);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// this degrees in radians: this * pi / 180, pi to the whole numbers'
// digits more decimals than its own.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::DegreesToRadians(void)
{
	CNumber*	pcX;
	CNumber*	pcFactor;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + miMaxWholeNumbers + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcX = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcFactor = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcX->Init(this, miMaxWholeNumbers, iDecimals);
	pcX->Multiply(pcFactor->Pi(miMaxWholeNumbers, iDecimals));
	pcX->Divide(pcFactor->Init(180, miMaxWholeNumbers, iDecimals));
	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(2);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
// this radians in degrees: this * 180 / pi, pi to the whole numbers'
// digits more decimals than its own.
//
//////////////////////////////////////////////////////////////////////////
CNumber* CNumber::RadiansToDegrees(void)
{
	CNumber*	pcX;
	CNumber*	pcFactor;
	int16		iDecimals;

	if (IsError())
	{
		return this;
	}
	iDecimals = miMaxDecimals + miMaxWholeNumbers + NUMBER_TRIGONOMETRY_GUARD_DECIMALS;
	pcX = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcFactor = gcNumberControl.Add(miMaxWholeNumbers, iDecimals);
	pcX->Init(this, miMaxWholeNumbers, iDecimals);
	pcX->Multiply(pcFactor->Init(180, miMaxWholeNumbers, iDecimals));
	pcX->Divide(pcFactor->Pi(miMaxWholeNumbers, iDecimals));
	Init(pcX, miMaxWholeNumbers, miMaxDecimals);
	gcNumberControl.Remove(2);
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CNumber::IntValue(void)
{
	int16	i;
	uint32	uiLimit;
	uint32	uiResult;
	uint32	uiDigit;

	if (IsError())
	{
		return 0;
	}

	uiLimit = IsNegative() ? 0x80000000 : 0x7fffffff;
	uiResult = 0;
	for (i = GetFirstNonZeroDigit(); i >= 1; i--)
	{
		uiDigit = GetDigitUnsafe(i);
		if (uiResult > (uiLimit - uiDigit) / 10)
		{
			uiResult = uiLimit;
			break;
		}
		uiResult = uiResult * 10 + uiDigit;
	}
	return (int32)(IsNegative() ? (uint32)0 - uiResult : uiResult);
}


//////////////////////////////////////////////////////////////////////////
//
// The whole part, or the nearest that an int64 holds.
//
//////////////////////////////////////////////////////////////////////////
int64 CNumber::LongValue(void)
{
	int16	i;
	int16	iFirst;
	uint64	uiLimit;
	uint64	uiResult;

	if (IsError())
	{
		return 0;
	}

	//Any number of 19 digits fits in a uint64.
	uiLimit = (uint64)INT64_MAX + (IsNegative() ? 1 : 0);
	uiResult = uiLimit;
	iFirst = GetFirstNonZeroDigit();
	if (iFirst <= NUMBER_UINT64_DIGITS)
	{
		uiResult = 0;
		for (i = iFirst; i >= 1; i--)
		{
			uiResult = uiResult * 10 + (uint64)GetDigitUnsafe(i);
		}
		uiResult = (uiResult > uiLimit) ? uiLimit : uiResult;
	}
	return (int64)(IsNegative() ? (uint64)0 - uiResult : uiResult);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CNumber::ULongValue(void)
{
	int16	iFirst;
	uint32	i;
	uint64	iTimes;
	char	iValue;
	uint64	iResult;

	iFirst = GetFirstNonZeroDigit();

	if ((iFirst < 0) || (IsZero()))
	{
		return 0;
	}

	iTimes = 1;
	iResult = 0;

	for (i = 1; i <= (uint32)iFirst; i++)
	{
		iValue = GetDigitUnsafe(i);
		iResult += (iValue * iTimes);
		iTimes *= 10;
	}
	iResult *= GetSign();

	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CNumber::DecimalValue(uint16* puiNumDecimals)
{
	int16	iLast;
	int32	i;
	uint64	iTimes;
	char	iValue;
	uint64	iResult;
	uint16	uiNumDecimals;

	iLast = GetLastNonZeroDigit();

	if ((iLast > 0) || (IsZero()))
	{
		SafeAssign(puiNumDecimals, (uint16)0);
		return 0;
	}

	iTimes = 1;
	iResult = 0;

	for (i = iLast; i <= -1; i++)
	{
		iValue = GetDigitUnsafe(i);
		iResult += (iValue * iTimes);
		iTimes *= 10;
	}

	if (iLast <= -1)
	{
		uiNumDecimals = (uint16)-iLast;
	}
	else
	{
		uiNumDecimals = 0;
	}

	SafeAssign(puiNumDecimals, uiNumDecimals);

	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CNumber::FloatValue(void)
{
	return (float32)PrivateFloatValue();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CNumber::DoubleValue(void)
{
	return (float64)PrivateFloatValue();
}


//////////////////////////////////////////////////////////////////////////
//
// The value as the biggest float there is.  A number whose whole part or
// decimals are more digits than a uint64 holds is taken to its first 19,
// which is more than a float64 has.
//
//////////////////////////////////////////////////////////////////////////
float128 CNumber::PrivateFloatValue(void)
{
	float128	fValue;
	uint64		uiWholeNumbers;
	uint64		uiDecimalNumbers;
	uint16		uiNumDecimals;
	int16		iDigit;
	int16		iLast;
	int			i;

	iDigit = GetFirstNonZeroDigit();
	iLast = GetLastNonZeroDigit();
	if ((iDigit <= NUMBER_UINT64_DIGITS) && (iLast >= -NUMBER_UINT64_DIGITS))
	{
		//ULongValue includes the sign; the conversion needs the magnitude.
		uiWholeNumbers = ULongValue();
		if (IsNegative())
		{
			uiWholeNumbers = (uint64)0 - uiWholeNumbers;
		}
		uiDecimalNumbers = DecimalValue(&uiNumDecimals);
		fValue = ConvertDecimalFixedPointToLongDouble(uiWholeNumbers, uiDecimalNumbers, uiNumDecimals, 0);
	}
	else
	{
		uiWholeNumbers = GetDigitUnsafe(iDigit);
		for (i = 1; (i < NUMBER_UINT64_DIGITS) && (iDigit > iLast); i++)
		{
			iDigit = OffsetDigit(iDigit, -1);
			uiWholeNumbers = uiWholeNumbers * 10 + GetDigitUnsafe(iDigit);
		}

		//The units are digit 1 and the tenths digit -1.
		fValue = ConvertDecimalFixedPointToLongDouble(uiWholeNumbers, 0, 0, (iDigit > 0) ? iDigit - 1 : iDigit);
	}
	return IsNegative() ? -fValue : fValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char CNumber::SafeGetDigit(int16 iDigit)
{
	if (iDigit <= miFirstDigit && iDigit >= miLastDigit)
	{
		if (((iDigit > 0) && (iDigit <= miMaxWholeNumbers)) || ((iDigit >= -miMaxDecimals) && (iDigit < 0)))
		{
			return GetNibble(DigitPosition(iDigit));
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char CNumber::GetDigitUnsafe(int16 iDigit)
{
	if (((iDigit > 0) && (iDigit <= miMaxWholeNumbers)) || ((iDigit >= -miMaxDecimals) && (iDigit < 0)))
	{
		return GetNibble(DigitPosition(iDigit));
	}
	else
	{
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetDigit(int16 iDigit, char cValue)
{
	int16	iFirstDigit;
	int16	iLastDigit;
	bool	bWasZero;

	if (iDigit > miMaxWholeNumbers)
	{
		Overflow(GetSign());
	}
	else if (iDigit < -miMaxDecimals)
	{
		SetFlag(NUMBER_FLAGS_UNDERFLOW);
	}
	else if (iDigit == 0)
	{
		if (cValue != DOT)
		{
			SetFlag(NUMBER_FLAGS_NAN);
		}
	}
	else
	{
		if ((cValue >= 1) && (cValue <= 9))
		{
			bWasZero = IsZero();
			SetNibble(DigitPosition(iDigit), cValue);

			iFirstDigit = GetFirstNonZeroDigit();
			if (iDigit > iFirstDigit)
			{
				SetFirstNonZerotDigit(iDigit);
			}
			iLastDigit = GetLastNonZeroDigit();
			if (iDigit < iLastDigit)
			{
				SetLastNonZeroDigit(iDigit);
			}

			if (bWasZero)
			{
				Clean();
			}
		}
		else if (cValue == 0)
		{
			SetNibble(DigitPosition(iDigit), cValue);

			iFirstDigit = GetFirstNonZeroDigit();
			if (iDigit == iFirstDigit)
			{
				CleanLeft();
			}
			iLastDigit = GetLastNonZeroDigit();
			if (iDigit == iLastDigit)
			{
				CleanRight();
			}
		}
		else
		{
			NotANumber();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetDigitUnsafe(int16 iDigit, char cValue)
{
	if (iDigit != 0)
	{
		SetNibble(DigitPosition(iDigit), cValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nibble iDigit is in (not 0): the decimals rounded up to whole words
// are below the point (NUMBER_WORD_DIGITS), the whole numbers above it.
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::DigitPosition(int16 iDigit)
{
	if (iDigit > 0)
	{
		return (int16)(NUMBER_WORD_DIGITS(miMaxDecimals) + iDigit - 1);
	}
	return (int16)(NUMBER_WORD_DIGITS(miMaxDecimals) + iDigit);
}


//////////////////////////////////////////////////////////////////////////
//
// The digits from iFirst down to iLast (the others are 0) moved up iShift
// nibbles (down when it is negative), a word at a time: each word is put
// together from the two it gets its nibbles from, from the top down when
// moving up (the bottom up when moving down) so no word is written before
// it is read.  Zeros come in behind them; digits moved below the smallest
// decimal are lost.  The caller checks for overflow first.
//
//////////////////////////////////////////////////////////////////////////
void CNumber::PrivateShiftNibbles(int16 iShift, int16 iFirst, int16 iLast)
{
	uint16*	puiSource;
	uint16*	puiDest;
	int16	iWords;
	int16	iNibbles;
	int16	iWordShift;
	int16	iMinimum;
	int16	iLow;
	int16	iHigh;
	int16	i;
	int16	iSource;
	uint16	uiLow;
	uint16	uiHigh;

	iWords = NumWords();
	iNibbles = (int16)(iShift & 3);
	iWordShift = (int16)((iShift - iNibbles) >> 2);

	//The words the digits from iFirst to iLast are in, before and after they move.
	iLow = (int16)(DigitPosition(iLast) >> 2);
	iHigh = (int16)(DigitPosition(iFirst) >> 2);
	if (iShift > 0)
	{
		iHigh = (int16)(iHigh + iWordShift + ((iNibbles != 0) ? 1 : 0));
	}
	else
	{
		iLow = (int16)(iLow + iWordShift);
	}
	if (iLow < 0)
	{
		iLow = 0;
	}
	if (iHigh >= iWords)
	{
		iHigh = (int16)(iWords - 1);
	}

	//Pointers walk the words (an index would be scaled each time); the counters say when a source word is outside
	//the number (0 then).
	iSource = (int16)(((iShift > 0) ? iHigh : iLow) - iWordShift);
	puiSource = &mauiDigits[iSource];
	if (iShift > 0)
	{
		//Down from the top: this word's low source is the next one's high.
		puiDest = &mauiDigits[iHigh];
		uiHigh = ((iSource >= 0) && (iSource < iWords)) ? *puiSource : 0;
		for (i = iHigh; i >= iLow; i--)
		{
			iSource--;
			puiSource--;
			uiLow = ((iSource >= 0) && (iSource < iWords)) ? *puiSource : 0;
			*puiDest = NumberCombineNibbles(uiHigh, uiLow, iNibbles);
			puiDest--;
			uiHigh = uiLow;
		}
	}
	else
	{
		//Up from the bottom: this word's high source is the next one's low.
		puiDest = &mauiDigits[iLow];
		uiLow = ((iSource >= 1) && (iSource <= iWords)) ? puiSource[-1] : 0;
		for (i = iLow; i <= iHigh; i++)
		{
			uiHigh = ((iSource >= 0) && (iSource < iWords)) ? *puiSource : 0;
			*puiDest = NumberCombineNibbles(uiHigh, uiLow, iNibbles);
			puiDest++;
			puiSource++;
			iSource++;
			uiLow = uiHigh;
		}
	}
	iMinimum = MinimumPosition();
	if (iLow * 4 < iMinimum)
	{
		PrivateZeroPositions((int16)(iMinimum - 1), (int16)(iLow * 4));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The digit in the nibble iPosition: the low nibble of byte iPosition / 2
// for an even position, the high nibble for an odd one.
//
//////////////////////////////////////////////////////////////////////////
char CNumber::GetNibble(int16 iPosition)
{
	uint8	ucByte;

	ucByte = ((uint8*)mauiDigits)[iPosition >> 1];
	return (char)((iPosition & 1) ? (ucByte >> 4) : (ucByte & 0xF));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::SetNibble(int16 iPosition, char cValue)
{
	uint8*	pucByte;

	pucByte = &((uint8*)mauiDigits)[iPosition >> 1];
	if (iPosition & 1)
	{
		*pucByte = (uint8)((*pucByte & 0x0F) | (cValue << 4));
	}
	else
	{
		*pucByte = (uint8)((*pucByte & 0xF0) | cValue);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::NumWords(void) const
{
	return NUMBER_WORDS(miMaxWholeNumbers, miMaxDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
// The position of the smallest decimal (the nibbles below it are 0).
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::MinimumPosition(void)
{
	return (int16)(NUMBER_WORD_DIGITS(miMaxDecimals) - miMaxDecimals);
}


//////////////////////////////////////////////////////////////////////////
//
// As memcmp of uiDigits digits from this one's iFirst and pcOther's
// iOtherFirst down: the sign of the first that differs, else 0.
//
//////////////////////////////////////////////////////////////////////////
int16 CNumber::PrivateCompareDigits(CNumber* pcOther, int16 iFirst, int16 iOtherFirst, size uiDigits)
{
	int16	iThis;
	int16	iOther;
	size	i;
	char	cThis;
	char	cOther;

	iThis = DigitPosition(iFirst);
	iOther = pcOther->DigitPosition(iOtherFirst);
	for (i = 0; i < uiDigits; i++)
	{
		cThis = GetNibble(iThis - (int16)i);
		cOther = pcOther->GetNibble(iOther - (int16)i);
		if (cThis != cOther)
		{
			return (cThis > cOther) ? 1 : -1;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CNumber::PrintFloating(CChars* pcChars)
{
	int32	iFirstDigit;
	int32	iLastDigit;
	int32	i;
	char	c;
	int32	iStart;
	int32	iStop;

	if (IsNAN())
	{
		pcChars->Append(NUMBER_NOT_A_NUMBER);
		return false;
	}
	if (IsDivisionByZero())
	{
		pcChars->Append(NUMBER_NOT_A_NUMBER);
		return false;
	}

	if (IsNegative())
	{
		pcChars->Append("-");
	}

	if (IsOverflow())
	{
		pcChars->Append(NUMBER_INFINITE_STRING);
		return false;
	}

	iFirstDigit = GetFirstNonZeroDigit();
	iLastDigit = GetLastNonZeroDigit();

	iStart = iFirstDigit;
	iStop = iLastDigit;

	if ((iStart >= 1) && (iStop <= -1))
	{
		for (i = iStart; i >= iStop; i--)
		{
			if (i != 0)
			{
				c = GetDigitUnsafe(i) + ZERO;
				pcChars->Append(c);
			}
			else
			{
				pcChars->Append(DOT);
			}
		}
	}
	else if ((iStart >= 1) && (iStop == 1))
	{
		for (i = iStart; i >= iStop; i--)
		{
			c = GetDigitUnsafe(i) + ZERO;
			pcChars->Append(c);
		}
		pcChars->Append(DOT);
	}
	else if ((iStart >= 1)  && (iStart <= 8) && (iStop >= 1) && (iStop <= 4))
	{
		for (i = iStart; i >= iStop; i--)
		{
			c = GetDigitUnsafe(i) + ZERO;
			pcChars->Append(c);
		}
		pcChars->Append(ZERO, iStop - 1);
		pcChars->Append(DOT);
	}
	else if ((iStart >= 1) && (iStop >= 1))
	{
		for (i = iStart; i >= iStop; i--)
		{
			c = GetDigitUnsafe(i) + ZERO;
			pcChars->Append(c);
			if (i == iStart)
			{
				pcChars->Append(DOT);
			}
		}
		pcChars->Append('e');
		pcChars->Append('+');
		pcChars->Append(iStart - 1);
	}
	else if ((iStart <= -1) && (iStart >= -4)  && (iStop <= -1))
	{
		pcChars->Append(ZERO);
		pcChars->Append(DOT);
		pcChars->Append(ZERO, (-iStart) -1);

		for (i = iStart; i >= iStop; i--)
		{
			c = GetDigitUnsafe(i) + ZERO;
			pcChars->Append(c);
		}
	}
	else if ((iStart < 0) && (iStop < 0))
	{
		for (i = iStart; i >= iStop; i--)
		{
			c = GetDigitUnsafe(i) + ZERO;
			pcChars->Append(c);
			if (i == iStart)
			{
				pcChars->Append(DOT);
			}
		}
		pcChars->Append('e');
		pcChars->Append(iStart);
	}

	if (!IsClean())
	{
		pcChars->Append(" (Unclean!)");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::Print(CChars* pcChars)
{
	int32	iFirstDigit;
	int32	iLastDigit;
	int32	i;
	char	c;
	int32	iStart;
	int32	iStop;

	if (IsNAN())
	{
		pcChars->Append("Not a number");
		return;
	}
	if (IsDivisionByZero())
	{
		pcChars->Append("Division by zero");
		return;
	}

	if (IsOverflow())
	{
		if (!IsNegative())
		{
			pcChars->Append("Positive ");
		}
		else
		{
			pcChars->Append("Negative ");
		}
		pcChars->Append("overflow");
		return;
	}

	if (IsNegative())
	{
		pcChars->Append("-");
	}

	iFirstDigit = GetFirstNonZeroDigit();
	iLastDigit = GetLastNonZeroDigit();

	iStart = iFirstDigit;
	if (iFirstDigit < 0)
	{
		iStart = 1;
	}

	iStop = iLastDigit;
	if (iLastDigit > 0)
	{
		iStop = 1;
	}

	for (i = iStart; i >= iStop; i--)
	{
		if (i != 0)
		{
			c = SafeGetDigit(i) + ZERO;
			pcChars->Append(c);
		}
		else
		{
			pcChars->Append(DOT);
		}
	}

	if (!IsClean())
	{
		pcChars->Append(" (Unclean!)");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::Dump(void)
{
	Dump(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CNumber::Dump(bool bNewLine)
{
	CChars		sz;

	sz.Init();
	Print(&sz);
	if (bNewLine)
	{
		sz.AppendNewLine();
	}
	sz.Dump();
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CNumber::ByteSize(void) const
{
	return NUMBER_SIZE(miMaxWholeNumbers, miMaxDecimals);
}

