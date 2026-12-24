/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestLib

Codaphela TestLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include <stdio.h>
#include "BaseLib/Newline.h"
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Float32Vec3.h"
#include "Assert.h"
#include "AssertStatistics.h"


//////////////////////////////////////////////////////////////////////////
//
// An assert of two values failed: each written as text by ToString, the
// type's To...String, then Failed.  A typed assert compares its values and
// calls this only when they differ, so a pass writes nothing.
//
//////////////////////////////////////////////////////////////////////////
template<class T>
//noinspection DataClump: an assert's prefix, line and file, as every TestLib macro passes them; a struct would change them all.
static bool FailedValues(T tExpected, T tActual, void (*ToString)(T, char*, size), const char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	ToString(tExpected, szExpected, 32);
	ToString(tActual, szActual, 32);
	return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the value is a NaN, by its bits: with fast floating point the
// compiler takes it that none is.
//
//////////////////////////////////////////////////////////////////////////
static bool IsNaNBits(float32 f)
{
	uint32	ui;

	memcpy(&ui, &f, sizeof(uint32));
	return (ui & 0x7fffffff) > 0x7f800000;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsNaNBits(float64 f)
{
	uint64	ui;

	memcpy(&ui, &f, sizeof(uint64));
	return (ui & 0x7fffffffffffffffULL) > 0x7ff0000000000000ULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A size as text, in the width a size has.
//
//////////////////////////////////////////////////////////////////////////
static void ToSizeString(size uiSize, char* szString, size uiStringLength)
{
	if (sizeof(size) == 2)
	{
		ToShortString((uint16)uiSize, szString, uiStringLength);
	}
	else if (sizeof(size) == 4)
	{
		ToIntString((uint32)uiSize, szString, uiStringLength);
	}
	else
	{
		ToLongString((uint64)uiSize, szString, uiStringLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A long size as text.
//
//////////////////////////////////////////////////////////////////////////
static void ToLSizeString(lsize uiSize, char* szString, size uiStringLength)
{
	ToLongString((uint64)uiSize, szString, uiStringLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A 64 bit int as text, with C's LL after it.
//
//////////////////////////////////////////////////////////////////////////
static void ToLongLongString(int64 iValue, char* szString, size uiStringLength)
{
	ToLongString(iValue, szString, uiStringLength);
	strcat(szString, "LL");
}


//////////////////////////////////////////////////////////////////////////
//
// A 64 bit int as hexadecimal text, with C's LL after it.
//
//////////////////////////////////////////////////////////////////////////
static void ToLongLongHexString(int64 iValue, char* szString, size uiStringLength)
{
	ToLongHexString(iValue, szString, uiStringLength);
	strcat(szString, "LL");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertString(const char* szExpected, const uint8* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertString(szExpected, (char*)szActual, bTestCase, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertString(const uint8* szExpected, const uint8* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertString((char*)szExpected, (char*)szActual, bTestCase, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertString(const char* szExpected, const char* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile)
{
	if ((szExpected == NULL) && (szActual == NULL))
	{
		return Pass();
	}
	else if (szActual == NULL)
	{
		return Failed(szExpected, "** NULL **", szPrefix, iLine, szFile, false);
	}
	else if (szExpected == NULL)
	{
		return Failed("** NULL **", szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		if (bTestCase)
		{
			if (StringCompare(szExpected, szActual) != 0)
			{
				return Failed(szExpected, szActual, szPrefix, iLine, szFile, IsMultiLine(szExpected, szActual));
			}
			else
			{
				return Pass();
			}
		}
		else
		{
			if (StringInsensitiveCompare(szExpected, szActual) != 0)
			{
				return Failed(szExpected, szActual, szPrefix, iLine, szFile, IsMultiLine(szExpected, szActual));
			}
			else
			{
				return Pass();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* GetNextLine(uint32* puiIndex, CArrayChars* pac)
{
	CChars*	pc;

	for (;;)
	{
		if (*puiIndex >= pac->NumElements())
		{
			return NULL;
		}
		else
		{
			pc = pac->Get(*puiIndex);
			pc->StripWhitespace();
			(*puiIndex)++;
			if (!pc->Empty())
			{
				return pc->Text();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertStringApproximate(const char* szExpected, const char* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile)
{
	CChars			cExpected;
	CArrayChars		acExpected;
	CChars			cActual;
	CArrayChars		acActual;
	uint32			iExpected;
	uint32			iActual;
	char*			szExpectedLine;
	char*			szActualLine;
	bool			bResult;

	cExpected.Init(szExpected);
	cExpected.PassifyNewlines();
	acExpected.Init();
	cExpected.SplitLines(&acExpected);
	cExpected.Kill();

	cActual.Init(szActual);
	cActual.PassifyNewlines();
	acActual.Init();
	cActual.SplitLines(&acActual);
	cActual.Kill();

	iExpected = 0;
	iActual = 0;
	bResult = true;
	for (; ;)
	{
		szActualLine = GetNextLine(&iActual, &acActual);
		szExpectedLine = GetNextLine(&iExpected, &acExpected);
		if ((szActualLine == NULL) && (szExpectedLine == NULL))
		{
			break;
		}
		bResult = PrivateAssertString(szExpectedLine, szActualLine, bTestCase, szPrefix, iLine, szFile);
		if (!bResult)
		{
			break;
		}
	}

	acExpected.Kill();
	acActual.Kill();

	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertStringStartsWith(const char* szExpected, const char* szActual, bool bTestCase, char* szPrefix, size iLine, const char* szFile)
{
	int		iStrLenExpected;
	int		iStrLenActual;
	int		i;

	if ((szExpected == NULL) && (szActual == NULL))
	{
		return Pass();
	}
	else if (szActual == NULL)
	{
		return Failed(szExpected, "** NULL **", szPrefix, iLine, szFile, false);
	}
	else if (szExpected == NULL)
	{
		return Failed("** NULL **", szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		iStrLenActual = (int)StrLen(szActual);
		iStrLenExpected = (int)StrLen(szExpected);

		if (iStrLenActual < iStrLenExpected)
		{
			return Failed(szExpected, szActual, NULL, iLine, szFile, IsMultiLine(szExpected, szActual));
		}

		if (bTestCase)
		{
			for (i = 0; i < iStrLenExpected; i++)
			{
				if (szExpected[i] != szActual[i])
				{
					return Failed(szExpected, szActual, NULL, iLine, szFile, IsMultiLine(szExpected, szActual));
				}
			}
		}
		else
		{
			for (i = 0; i < iStrLenExpected; i++)
			{
				if (ToLower(szExpected[i]) != ToLower(szActual[i]))
				{
					return Failed(szExpected, szActual, NULL, iLine, szFile, IsMultiLine(szExpected, szActual));
				}
			}
		}
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertTristate(ETristate eExpected, ETristate eActual, char* szPrefix, size iLine, const char* szFile)
{
	if (eExpected == eActual)
	{
		return Pass();
	}
	return FailedValues<ETristate>(eExpected, eActual, ToTristateString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertBool(bool bExpected, bool bActual, char* szPrefix, size iLine, const char* szFile)
{
	if (((bExpected == 0) && (bActual == 0)) || ((bExpected != 0) && (bActual != 0)))
	{
		return Pass();
	}
	return FailedValues<bool>(bExpected, bActual, ToBoolString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertChar(char cExpected, char cActual, char* szPrefix, size iLine, const char* szFile)
{
	if (cExpected == cActual)
	{
		return Pass();
	}
	return FailedValues<char>(cExpected, cActual, ToCharString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(int32 iExpected, uint32 uiActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt(iExpected, (int32)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(uint32 uiExpected, uint32 uiActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)uiExpected, (int32)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(int32 iExpected, int32 iActual, const char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int32>(iExpected, iActual, ToIntString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertSize(size iExpected, size iActual, char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<size>(iExpected, iActual, ToSizeString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertLSize(lsize iExpected, lsize iActual, char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<lsize>(iExpected, iActual, ToLSizeString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(int32 iExpected, uint32 uiActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex(iExpected, (int32)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(uint32 uiExpected, uint32 uiActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex((int32)uiExpected, (int32)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(int32 iExpected, int32 iActual, char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int32>(iExpected, iActual, ToIntHexString, szPrefix, iLine, szFile);
}


#ifdef __W65C816__
//////////////////////////////////////////////////////////////////////////
//
// The W65C816's 16 bit ints, checked as the 32 bit ones: a signed value is sign extended and an unsigned one zero
// extended (an unsigned actual against a signed expected is taken as signed, as the 32 bit ones do).
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(int16 iExpected, int16 iActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(int16 iExpected, uint16 iActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)iExpected, (int32)(int16)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(uint16 iExpected, uint16 iActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(int16 iExpected, int32 iActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)iExpected, iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertInt(int16 iExpected, uint32 iActual, const char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(int16 iExpected, int16 iActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(int16 iExpected, uint16 iActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex((int32)iExpected, (int32)(int16)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(uint16 iExpected, uint16 iActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(int16 iExpected, int32 iActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex((int32)iExpected, iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertIntHex(int16 iExpected, uint32 iActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertIntHex((int32)iExpected, iActual, szPrefix, iLine, szFile);
}
#endif // __W65C816__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertByte(uint8 uiExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile)
{
	return PrivateAssertByte((int8)uiExpected, (int8)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertByte(int8 iExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile)
{
	return PrivateAssertByte(iExpected, (int8)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertByte(int8 iExpected, int8 iActual, char* szPrefix, size iLine, char* szFile)
{
	return PrivateAssertInt((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertByteHex(int8 iExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile)
{
	return PrivateAssertByteHex(iExpected, (int8)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertByteHex(uint8 uiExpected, uint8 uiActual, char* szPrefix, size iLine, char* szFile)
{
	return PrivateAssertByteHex((int8)uiExpected, (int8)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertByteHex(int8 iExpected, int8 iActual, char* szPrefix, size iLine, char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int8>(iExpected, iActual, ToByteHexString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertShort(uint16 uiExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertShort((int16)uiExpected, (int16)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertShort(int16 iExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertShort(iExpected, (int16)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertShort(int16 iExpected, int16 iActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertInt((int32)iExpected, (int32)iActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertShortHex(int16 iExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertShortHex(iExpected, (int16)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertShortHex(uint16 uiExpected, uint16 uiActual, char* szPrefix, size iLine, const char* szFile)
{
	return PrivateAssertShortHex((int16)uiExpected, (int16)uiActual, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertShortHex(int16 iExpected, int16 iActual, char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int16>(iExpected, iActual, ToShortHexString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertLongLongInt(int64 iExpected, int64 iActual, char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int64>(iExpected, iActual, ToLongLongString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertLongLongIntHex(int64 iExpected, int64 iActual, char* szPrefix, size iLine, const char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int64>(iExpected, iActual, ToLongHexString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertLongHex(int64 iExpected, int64 iActual, char* szPrefix, size iLine, char* szFile)
{
	if (iExpected == iActual)
	{
		return Pass();
	}
	return FailedValues<int64>(iExpected, iActual, ToLongLongHexString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the value is the expected one, to so many decimals.  FloatEqual
// takes a NaN as equal to anything: here it's only as expected if a NaN is.
//
//////////////////////////////////////////////////////////////////////////
bool IsFloatExpected(float32 fExpected, float32 fActual, int iDecimals)
{
	if (IsNaNBits(fExpected) || IsNaNBits(fActual))
	{
		return IsNaNBits(fExpected) && IsNaNBits(fActual);
	}
	return FloatEqual(fExpected, fActual, Float32ToleranceForDecimals(iDecimals));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsDoubleExpected(float64 fExpected, float64 fActual, int iDecimals)
{
	if (IsNaNBits(fExpected) || IsNaNBits(fActual))
	{
		return IsNaNBits(fExpected) && IsNaNBits(fActual);
	}
	return FloatEqual(fExpected, fActual, Float64ToleranceForDecimals(iDecimals));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFloat(float32 fExpected, float32 fActual, int iDecimals, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (!IsFloatExpected(fExpected, fActual, iDecimals))
	{
		ToFloatString(fExpected, szExpected, sizeof(szExpected), iDecimals);
		ToFloatString(fActual, szActual, sizeof(szActual), iDecimals);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFloat(float32 fExpected, float32 fActual, char* szPrefix, size iLine, char* szFile)
{
	return PrivateAssertFloat(fExpected, fActual, 8, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertDouble(float64 fExpected, float64 fActual, int iDecimals, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (!IsDoubleExpected(fExpected, fActual, iDecimals))
	{
		ToDoubleString(fExpected, szExpected, sizeof(szExpected), iDecimals);
		ToDoubleString(fActual, szActual, sizeof(szActual), iDecimals);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertLongDouble(float128 fExpected, float128 fActual, int iDecimals, char* szPrefix, size iLine, char* szFile)
{
	char			szExpected[32];
	char			szActual[32];
	float128		fTolerance;

	fTolerance = Float64ToleranceForDecimals(iDecimals);
	if (!LongDoubleEqual(fExpected, fActual, fTolerance))
	{
		ToDoubleString(fExpected, szExpected, sizeof(szExpected), iDecimals);
		ToDoubleString(fActual, szActual, sizeof(szActual), iDecimals);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertFloat3(SFloat32Vec3 sExpected, SFloat32Vec3* psActual, int iDecimals, char* szPrefix, size iLine, char* szFile)
{
	char	szExpected[96];
	char	szActual[96];
	float32	fTolerance;
	int		iWholeNumbers;
	int		iOther;

	fTolerance = Float32ToleranceForDecimals(iDecimals);
	if (!sExpected.CloselyEqual(psActual, fTolerance))
	{
		iWholeNumbers = sExpected.WholeNumbers();
		iOther = psActual->WholeNumbers();
		if (iOther > iWholeNumbers)
		{
			iWholeNumbers = iOther;
		}
		iWholeNumbers++;
		if (iWholeNumbers < 2)
		{
			iWholeNumbers = 2;
		}

		ToFloat3String(&sExpected, szExpected, iWholeNumbers, iDecimals);
		ToFloat3String(psActual, szActual, iWholeNumbers, iDecimals);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertMemory(const void* pvExpected, void* pvActual, size iSize, char* szPrefix, size iLine, const char* szFile)
{
	size	i;
	char	szExpected[32];
	char	szActual[32];
	uint8	uiExpected;
	uint8	uiActual;

	//memcmp finds them the same fastest; only when they differ is the first different byte looked for.
	if (memcmp(pvExpected, pvActual, iSize) == 0)
	{
		return Pass();
	}
	for (i = 0; i < iSize; i++)
	{
		if (((uint8*)pvExpected)[i] != ((uint8*)pvActual)[i])
		{
			uiExpected = ((uint8*)pvExpected)[i];
			uiActual = ((uint8*)pvActual)[i];
			sprintf(szExpected, "mem[%i] == %u", (int)i, uiExpected);
			sprintf(szActual, "mem[%i] == %u", (int)i, uiActual);
			return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
		}
	}

	i = memcmp(pvExpected, pvActual, iSize);
	if (i != 0)
	{
		sprintf(szExpected, "memcmp() == 0");
		sprintf(szActual, "memcmp() == %i", (int)i);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int	zerocmp(void* pv, size iSize)
{
	size		i;

	for (i = 0; i < iSize; i++)
	{
		if (((int8*)pv)[i] > 0)
		{
			return 1;
		}
		if (((int8*)pv)[i] < 0)
		{
			return -1;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertZero(void* pvActual, size iSize, char* szPrefix, size iLine, const char* szFile)
{
	int		i;
	char	szExpected[32];
	char	szActual[32];

	i = zerocmp(pvActual, iSize);
	if (i != 0)
	{
		sprintf(szExpected, "zerocmp() == 0");
		sprintf(szActual, "zerocmp() == %i", i);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertNegative(int i, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (i >= 0)
	{
		sprintf(szExpected, ">= 0");
		ToIntString(i, szActual, 32);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertPositive(int i, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (i <= 0)
	{
		sprintf(szExpected, "<= 0");
		ToIntString(i, szActual, 32);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertNumber(const char* szExpected, CNumber* pcActual, char* szPrefix, size iLine, const char* szFile)
{
	CNumber*	pcExpected;
	CChars		szExpectedAsChars;
	CChars		szActual;
	CChars		szFake;
	int			iIndex;
	int16		iDecimals;
	bool		bResult;

	szFake.Fake((char*)szExpected);
	iIndex = (int)szFake.Find(0, '.');
	if (iIndex != -1)
	{
		iDecimals = (int16)(szFake.Length() - iIndex);
	}
	else
	{
		iDecimals = 0;
	}

	pcExpected = gcNumberControl.Add(pcActual->GetMaxWholeNumbers(), iDecimals);
	if (!pcExpected)
	{
		pcExpected = gcNumberControl.Add();
	}
	pcExpected->Init(szExpected, pcActual->GetMaxWholeNumbers(), iDecimals);
	if (!pcExpected->Equals(pcActual))
	{
		szExpectedAsChars.Init();
		pcExpected->Print(&szExpectedAsChars);

		szActual.Init();
		pcActual->Print(&szActual);

		bResult = Failed((const char*)szExpectedAsChars.Text(), (const char*)szActual.Text(), szPrefix, iLine, szFile, false);
		szExpectedAsChars.Kill();
		szActual.Kill();
	}
	else
	{
		bResult = Pass();
	}
	gcNumberControl.Remove();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertPointer(const void* pvExpected, const void* pvActual, char* szPrefix, size iLine, const char* szFile)
{
	if (pvExpected == pvActual)
	{
		return Pass();
	}
	return FailedValues<const void*>(pvExpected, pvActual, ToPointerString, szPrefix, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertNotPointer(const void* pvExpected, const void* pvActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (pvExpected == pvActual)
	{
		ToPointerString(pvExpected, szExpected, 32);
		ToPointerString(pvActual, &szActual[1], 32);
		szActual[0] = '!';
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertMD5(uint8* puiExpected, uint8* puiActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[33];
	char	szActual[33];

	if ((puiActual == NULL) && (puiExpected == NULL))
	{
		return Pass();
	}
	else if (puiActual == NULL)
	{
		ToMD5String(puiExpected, szExpected, 33);
		return Failed((const char*)szExpected, "** NULL **", szPrefix, iLine, szFile, false);
	}

	if (memcmp(puiExpected, puiActual, 16) != 0)
	{
		ToMD5String(puiExpected, szExpected, 33);
		ToMD5String(puiActual, szActual, 33);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertNotNull(const void* pvActual, char* szPrefix, size iLine, const char* szFile)
{
	if (NULL == pvActual)
	{
		return Failed((const char*)"Not NULL", (const char*)"NULL", szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool PrivateAssertNull(const void* pvActual, char* szPrefix, size iLine, const char* szFile)
{
	if (NULL != pvActual)
	{
		return Failed("NULL", "Not NULL", szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
}

