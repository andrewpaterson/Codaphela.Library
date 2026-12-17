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
#include "BaseLib/FileBasic.h"
#include "BaseLib/Define.h"
#include "BaseLib/Float32Vec3.h"
#include "Assert.h"
#include "AssertStatistics.h"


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
	char	szExpected[32];
	char	szActual[32];

	if (eExpected != eActual)
	{
		ToTristateString(eExpected, szExpected, 32);
		ToTristateString(eActual, szActual, 32);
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
bool PrivateAssertBool(bool bExpected, bool bActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (!((((bExpected == 0) && (bActual == 0))) || (((bExpected != 0) && (bActual != 0)))))
	{
		ToBoolString(bExpected, szExpected, 32);
		ToBoolString(bActual, szActual, 32);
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
bool PrivateAssertChar(char cExpected, char cActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[5];
	char	szActual[5];

	if (cExpected != cActual)
	{
		ToCharString(cExpected, szExpected, 5);
		ToCharString(cActual, szActual, 5);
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
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToIntString(iExpected, szExpected, 32);
		ToIntString(iActual, szActual, 32);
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
bool PrivateAssertSize(size iExpected, size iActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		if (sizeof(size) == 2)
		{
			ToShortString((uint16)iExpected, szExpected, 32);
			ToShortString((uint16)iActual, szActual, 32);
			return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
		}
		else if (sizeof(size) == 4)
		{
			ToIntString((uint32)iExpected, szExpected, 32);
			ToIntString((uint32)iActual, szActual, 32);
			return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
		}
		else if (sizeof(size) == 8)
		{
			ToLongString((uint64)iExpected, szExpected, 32);
			ToLongString((uint64)iActual, szActual, 32);
			return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
		}
		else
		{
			return Failed("Valid size", "Invalid size", szPrefix, iLine, szFile, false);
		}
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
bool PrivateAssertLSize(lsize iExpected, lsize iActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToLongString((uint64)iExpected, szExpected, 32);
		ToLongString((uint64)iActual, szActual, 32);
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
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToIntHexString(iExpected, szExpected, 32);
		ToIntHexString(iActual, szActual, 32);
		return Failed((const char*)szExpected, (const char*)szActual, szPrefix, iLine, szFile, false);
	}
	else
	{
		return Pass();
	}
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
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToIntString(iExpected, szExpected, 32);
		ToIntString(iActual, szActual, 32);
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
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToByteHexString(iExpected, szExpected, 32);
		ToByteHexString(iActual, szActual, 32);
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
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToIntString(iExpected, szExpected, 32);
		ToIntString(iActual, szActual, 32);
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
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToShortHexString(iExpected, szExpected, 32);
		ToShortHexString(iActual, szActual, 32);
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
bool PrivateAssertLongLongInt(int64 iExpected, int64 iActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToLongString(iExpected, szExpected, 32);
		ToLongString(iActual, szActual, 32);
		strcat(szExpected, "LL");
		strcat(szActual, "LL");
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
bool PrivateAssertLongLongIntHex(int64 iExpected, int64 iActual, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToLongHexString(iExpected, szExpected, 32);
		ToLongHexString(iActual, szActual, 32);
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
bool PrivateAssertLongHex(int64 iExpected, int64 iActual, char* szPrefix, size iLine, char* szFile)
{
	char	szExpected[32];
	char	szActual[32];

	if (iExpected != iActual)
	{
		ToLongHexString(iExpected, szExpected, 32);
		ToLongHexString(iActual, szActual, 32);
		strcat(szExpected, "LL");
		strcat(szActual, "LL");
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
bool PrivateAssertFloat(float32 fExpected, float32 fActual, int iDecimals, char* szPrefix, size iLine, const char* szFile)
{
	char	szExpected[32];
	char	szActual[32];
	float32	fTolerance;

	fTolerance = Float32ToleranceForDecimals(iDecimals);
	if (!FloatEqual(fExpected, fActual, fTolerance))
	{
		ToFloatString(fExpected, szExpected, iDecimals);
		ToFloatString(fActual, szActual, iDecimals);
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
	float64	fTolerance;

	fTolerance = Float64ToleranceForDecimals(iDecimals);
	if (!FloatEqual(fExpected, fActual, fTolerance))
	{
		ToDoubleString(fExpected, szExpected, iDecimals);
		ToDoubleString(fActual, szActual, iDecimals);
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
		ToDoubleString(fExpected, szExpected, iDecimals);
		ToDoubleString(fActual, szActual, iDecimals);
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
	char	szExpected[32];
	char	szActual[32];

	if (pvExpected != pvActual)
	{
		ToPointerString(pvExpected, szExpected, 32);
		ToPointerString(pvActual, szActual, 32);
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

