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
#include "ConstructorCall.h"
#include "DataTypes.h"
#include "Int32Vec2.h"
#include "Int32Vec3.h"
#include "Int32Vec4.h"
#include "TypeParser.h"
#include "PointerFunctions.h"
#include "Numbers.h"
#include "Float32Vec3.h"
#include "Float32Vec4.h"
#include "Date.h"
#include "Float32Vec2.h"
#include "Number.h"
#include "TextParser.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTypeParser::Init(const char* szText, lsize iTextLen)
{
	AllocateParser();
	return mpcParser->Init(szText, iTextLen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTypeParser::Init(const char* szText)
{
	AllocateParser();
	return mpcParser->Init(szText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTypeParser::Init(CChars* pszText)
{
	AllocateParser();
	return mpcParser->Init(pszText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTypeParser::Init(CTextParser* pcParser)
{
	mpcParser = pcParser;
	mbFreeParser = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTypeParser::AllocateParser(void)
{
	mpcParser = NewMalloc<CTextParser>();
	mbFreeParser = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTypeParser::Kill(void)
{
	if (mbFreeParser && mpcParser)
	{
		mpcParser->Kill();
		SafeFree(mpcParser);
	}
	mpcParser = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::GetSmallIntegerValue(int64* plliValue, int64 lliMax, int64 lliMin)
{
	uint64		ulliValue;
	int64		lliValue;
	int16		iSign;
	ETristate	tResult;

	tResult = mpcParser->GetInteger(&ulliValue, &iSign);
	if (tResult == TRITRUE)
	{
		if (ulliValue > MAX_INT64)
		{
			return TRIFALSE;
		}
		else
		{
			lliValue = ulliValue*iSign;
		}
		if (lliValue > lliMax)
		{
			return TRIFALSE;
		}
		else if (lliValue < lliMin)
		{
			return TRIFALSE;
		}
		*plliValue = lliValue;
		return TRITRUE;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseInt(int32* piDest)
{
	ETristate	tResult;
	int64		lliValue;

	tResult = GetSmallIntegerValue(&lliValue, MAX_INT32, (int32)MIN_INT32);
	if (tResult == TRITRUE)
	{
		*piDest = (int32)lliValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseChar(char* szDest)
{
	ETristate	tResult;
	int64		lliValue;

	tResult = GetSmallIntegerValue(&lliValue, MAX_INT8, (int8)MIN_INT8);
	if (tResult == TRITRUE)
	{
		*szDest = (char)lliValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseShort(int16* piDest)
{
	ETristate	tResult;
	int64		lliValue;

	tResult = GetSmallIntegerValue(&lliValue, MAX_INT16, (int16)MIN_INT16);
	if (tResult == TRITRUE)
	{
		*piDest = (int16)lliValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseFloat(float* pfDest)
{
	ETristate	tResult;
	double		ldValue;

	tResult = mpcParser->GetFloat(&ldValue);
	if (tResult == TRITRUE)
	{
		*pfDest = (float)ldValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseDouble(double* pfDest)
{
	ETristate	tResult;
	double		ldValue;

	tResult = mpcParser->GetFloat(&ldValue);
	if (tResult == TRITRUE)
	{
		*pfDest = (double)ldValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseUInt(uint32* puiDest)
{
	ETristate	tResult;
	int64		lliValue;

	tResult = GetSmallIntegerValue(&lliValue, MAX_UINT32, MIN_UINT32);
	if (tResult == TRITRUE)
	{
		*puiDest = (uint32)lliValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseUShort(uint16* puiDest)
{
	ETristate	tResult;
	int64		lliValue;

	tResult = GetSmallIntegerValue(&lliValue, MAX_UINT16, MIN_UINT16);
	if (tResult == TRITRUE)
	{
		*puiDest = (uint16)lliValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseUChar(uint8* puiDest)
{
	ETristate	tResult;
	int64		lliValue;

	tResult = GetSmallIntegerValue(&lliValue, MAX_UINT8, MIN_UINT8);
	if (tResult == TRITRUE)
	{
		*puiDest = (uint8)lliValue;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseLong(int64* piDest)
{
	return GetSmallIntegerValue(piDest, MAX_INT64, MIN_INT64);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseULong(uint64* puiDest)
{
	int16		iSign;
	ETristate	tResult;

	tResult = mpcParser->GetInteger(puiDest, &iSign);
	if (tResult == TRITRUE)
	{
		if (iSign != 1)
		{
			return TRIFALSE;
		}
		return TRITRUE;
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::GetCharAndFloat(char c, float* pf)
{
	ETristate	tResult;

	if (c)
	{
		tResult = mpcParser->GetExactCharacter(c);
		if (tResult != TRITRUE)
		{
			return tResult;
		}
	}
	return ParseFloat(pf);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::GetCharAndInt(char c, int32* pi)
{
	ETristate	tResult;

	if (c)
	{
		tResult = mpcParser->GetExactCharacter(c);
		if (tResult != TRITRUE)
		{
			return tResult;
		}
	}
	return ParseInt(pi);
}


//////////////////////////////////////////////////////////////////////////
//
// uiNum numbers with cOpen before them, cSplit between them and cClose after
// them.  If one of the parts isn't there the position is put back.
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseNumbers(void* pvNumbers, bool bFloats, uint16 uiNum, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	uint16		i;
	char		c;

	mpcParser->PushPosition();
	tResult = TRITRUE;
	for (i = 0; (i < uiNum) && (tResult == TRITRUE); i++)
	{
		c = (i == 0) ? cOpen : cSplit;
		tResult = bFloats ? GetCharAndFloat(c, &((float32*)pvNumbers)[i]) : GetCharAndInt(c, &((int32*)pvNumbers)[i]);
	}
	if ((tResult == TRITRUE) && cClose)
	{
		tResult = mpcParser->GetExactCharacter(cClose);
	}

	if (tResult == TRITRUE)
	{
		mpcParser->PassPosition();
	}
	else
	{
		mpcParser->PopPosition();
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseFloats(float32* af, uint16 uiNum, char cOpen, char cSplit, char cClose)
{
	return ParseNumbers(af, true, uiNum, cOpen, cSplit, cClose);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseFloat2(SFloat32Vec2* psDest, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	float32		af[2];

	tResult = ParseFloats(af, 2, cOpen, cSplit, cClose);
	if (tResult == TRITRUE)
	{
		//noinspection RepeatedExpression: each vector type is filled a member at a time, and they share no base to fill it by.
		psDest->x = af[0];
		psDest->y = af[1];
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseFloat3(SFloat32Vec3* psDest, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	float32		af[3];

	tResult = ParseFloats(af, 3, cOpen, cSplit, cClose);
	if (tResult == TRITRUE)
	{
		psDest->x = af[0];
		psDest->y = af[1];
		psDest->z = af[2];
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseFloat4(SFloat32Vec4* psDest, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	float32		af[4];

	tResult = ParseFloats(af, 4, cOpen, cSplit, cClose);
	//noinspection DuplicatedCode: ParseInt4 fills another type of vector; the reading is shared already, in ParseNumbers.
	if (tResult == TRITRUE)
	{
		psDest->x = af[0];
		psDest->y = af[1];
		psDest->z = af[2];
		psDest->w = af[3];
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseInts(int32* ai, uint16 uiNum, char cOpen, char cSplit, char cClose)
{
	return ParseNumbers(ai, false, uiNum, cOpen, cSplit, cClose);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseInt2(SInt32Vec2* psDest, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	int32		ai[2];

	tResult = ParseInts(ai, 2, cOpen, cSplit, cClose);
	if (tResult == TRITRUE)
	{
		psDest->x = ai[0];
		psDest->y = ai[1];
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseInt3(SInt32Vec3* psDest, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	int32		ai[3];

	tResult = ParseInts(ai, 3, cOpen, cSplit, cClose);
	if (tResult == TRITRUE)
	{
		psDest->x = ai[0];
		psDest->y = ai[1];
		psDest->z = ai[2];
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseInt4(SInt32Vec4* psDest, char cOpen, char cSplit, char cClose)
{
	ETristate	tResult;
	int32		ai[4];

	tResult = ParseInts(ai, 4, cOpen, cSplit, cClose);
	//noinspection DuplicatedCode: ParseFloat4 fills another type of vector; the reading is shared already, in ParseNumbers.
	if (tResult == TRITRUE)
	{
		psDest->x = ai[0];
		psDest->y = ai[1];
		psDest->z = ai[2];
		psDest->w = ai[3];
	}
	return tResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseBool(bool* pbDest)
{
	ETristate	tResult;

	tResult = mpcParser->GetExactCaseInsensitiveCharacterSequence("0");
	if (tResult == TRITRUE)
	{
		*pbDest = false;
		return TRITRUE;
	}
	ReturnOnError(tResult);

	tResult = mpcParser->GetExactCaseInsensitiveCharacterSequence("1");
	if (tResult == TRITRUE)
	{
		*pbDest = true;
		return TRITRUE;
	}
	ReturnOnError(tResult);

	tResult = mpcParser->GetExactCaseInsensitiveCharacterSequence("true");
	if (tResult == TRITRUE)
	{
		*pbDest = true;
		return TRITRUE;
	}
	ReturnOnError(tResult);

	tResult = mpcParser->GetExactCaseInsensitiveCharacterSequence("false");
	if (tResult == TRITRUE)
	{
		*pbDest = false;
		return TRITRUE;
	}
	ReturnOnError(tResult);
	return TRIERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseString(CChars* pszDest)
{
	size		iLen;
	ETristate	tResult;

	mpcParser->PushPosition();
	tResult = mpcParser->GetString(NULL, 0, &iLen);
	mpcParser->PopPosition();

	if (tResult != TRITRUE)
	{
		return tResult;
	}

	pszDest->InitLength(iLen);
	if (pszDest->Length() != iLen)
	{
		return TRIERROR;
	}
	mpcParser->GetString(pszDest->Text(), iLen + 1);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseString(CCharsImmutable* pszDest)
{
	size		iLen;
	ETristate	tResult;

	mpcParser->PushPosition();
	tResult = mpcParser->GetString(NULL, 0, &iLen);
	mpcParser->PopPosition();

	if (tResult != TRITRUE)
	{
		return tResult;
	}

	pszDest->InitLength(iLen);
	if (pszDest->Length() != iLen)
	{
		return TRIERROR;
	}
	mpcParser->GetString(pszDest->Text(), iLen + 1);
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseNumber(CNumber* pcDest)
{
	return TRIERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::ParseDate(CDate* pcDest)
{
	return TRIERROR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CTypeParser::Parse(EPrimitiveType eType, void* pvDest, size iDestLength, char cOpen, char cSplit, char cClose)
{
	switch (eType)
	{
	case PT_int32:
		if (iDestLength >= INT_BYTE_SIZE)
		{
			return ParseInt((int32*)pvDest);
		}
		break;
	case PT_int16:
		if (iDestLength >= SHORT_BYTE_SIZE)
		{
			return ParseShort((int16*)pvDest);
		}
		break;
	case PT_char8:
		if (iDestLength >= CHAR_BYTE_SIZE)
		{
			return ParseChar((char8*)pvDest);
		}
		break;
	case PT_float32:
		if (iDestLength >= FLOAT_BYTE_SIZE)
		{
			return ParseFloat((float32*)pvDest);
		}
		break;
	case PT_float64:
		if (iDestLength >= DOUBLE_BYTE_SIZE)
		{
			return ParseDouble((float64*)pvDest);
		}
		break;
	case PT_uint32:
		if (iDestLength >= INT_BYTE_SIZE)
		{
			return ParseUInt((uint32*)pvDest);
		}
		break;
	case PT_uint16:
		if (iDestLength >= SHORT_BYTE_SIZE)
		{
			return ParseUShort((uint16*)pvDest);
		}
		break;
	case PT_uint8:
		if (iDestLength >= BYTE_BYTE_SIZE)
		{
			return ParseUChar((uint8*)pvDest);
		}
		break;
	case PT_int64:
		if (iDestLength >= LONG_BYTE_SIZE)
		{
			return ParseLong((int64*)pvDest);
		}
		break;
	case PT_uint64:
		if (iDestLength >= LONG_BYTE_SIZE)
		{
			return ParseULong((uint64*)pvDest);
		}
		break;
	case PT_M2float32:
		if (iDestLength >= FLOAT2_BYTE_SIZE)
		{
			return ParseFloat2((SFloat32Vec2*)pvDest, cOpen, cSplit, cClose);
		}
		break;
	case PT_M3float32:
		if (iDestLength >= FLOAT3_BYTE_SIZE)
		{
			return ParseFloat3((SFloat32Vec3*)pvDest, cOpen, cSplit, cClose);
		}
		break;
	case PT_M4float32:
		if (iDestLength >= FLOAT4_BYTE_SIZE)
		{
			return ParseFloat4((SFloat32Vec4*)pvDest, cOpen, cSplit, cClose);
		}
		break;
	case PT_M2int32:
		if (iDestLength >= INT2_BYTE_SIZE)
		{
			return ParseInt2((SInt32Vec2*)pvDest, cOpen, cSplit, cClose);
		}
		break;
	case PT_M3int32:
		if (iDestLength >= INT3_BYTE_SIZE)
		{
			return ParseInt3((SInt32Vec3*)pvDest, cOpen, cSplit, cClose);
		}
		break;
	case PT_M4int32:
		if (iDestLength >= INT4_BYTE_SIZE)
		{
			return ParseInt4((SInt32Vec4*)pvDest, cOpen, cSplit, cClose);
		}
		break;
	case PT_bool:
		if (iDestLength >= BOOL_BYTE_SIZE)
		{
			return ParseBool((bool*)pvDest);
		}
		break;
	case PT_String:
		if (iDestLength >= sizeof(CChars))
		{
			return ParseString((CChars*)pvDest);
		}
		break;
	case PT_StringImmutable:
		if (iDestLength >= sizeof(CCharsImmutable))
		{
			return ParseString((CCharsImmutable*)pvDest);
		}
		break;
	case PT_Number:
		if (iDestLength >= sizeof(CNumber))
		{
			return ParseNumber((CNumber*)pvDest);
		}
		break;
	case PT_Date:
		if (iDestLength >= sizeof(CDate))
		{
			return ParseDate((CDate*)pvDest);
		}
		break;
	case PT_bit:
	case PT_crumb:
	case PT_tribble:
	case PT_nybble:
	case PT_nickle:
	case PT_sixbits:
		if (iDestLength >= BYTE_BYTE_SIZE)
		{
			return ParseUChar((uint8*)pvDest);
		}
		break;

	default:
		break;
	}
	return TRIERROR;
}

