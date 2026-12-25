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
#include "GuidClass.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGuidClass::Init(uint32 uiData1, uint16 uiData2, uint16 uiData3, uint8* puiData4)
{
	muiData1 = uiData1;
	muiData2 = uiData2;
	muiData3 = uiData3;
	memcpy(mauiData4, puiData4, 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ETristate CGuidClass::Init(char8* sz)
{
	CTextParser	cParser;
	ETristate	tOpenCurly;
	ETristate	tOpenRound;
	ETristate	tResult;
	uint64		uiValue;
	uint16		iLength;
	bool		bResult;

	cParser.Init(sz);
	tOpenCurly = cParser.GetExactCharacter('{');
	tOpenRound = TRIERROR;
	if (tOpenCurly == TRIERROR)
	{
		cParser.Kill();
		Clear();
		return TRIFALSE;
	}
	else if (tOpenCurly == TRIFALSE)
	{
		tOpenRound = cParser.GetExactCharacter('(');
	}

	tResult = cParser.GetHexadecimal(&uiValue, &iLength);
	if (tResult == TRITRUE)
	{
		bResult = Get0xFormat(&cParser, (uint32)uiValue);
		if (!bResult)
		{
			Clear();
			cParser.Kill();
			return TRIERROR;
		}
	}
	else
	{
		tResult = cParser.GetHexadecimalPart(&uiValue, &iLength);
		if (tResult == TRITRUE)
		{
			if (iLength == 16)
			{
				bResult = Get32Format(&cParser, uiValue);
				if (!bResult)
				{
					Clear();
					cParser.Kill();
					return TRIERROR;
				}
			}
			else if (iLength == 8)
			{
				bResult = Get8_4_4_4_12Format(&cParser, (uint32)uiValue);
				if (!bResult)
				{
					Clear();
					cParser.Kill();
					return TRIERROR;
				}
			}
			else
			{
				Clear();
				cParser.Kill();
				return TRIERROR;
			}
		}
	}

	if (tOpenCurly == TRITRUE)
	{
		tResult = cParser.GetExactCharacter('}');
		if (tResult != TRITRUE)
		{
			cParser.Kill();
			Clear();
			return TRIERROR;
		}
	}
	else if (tOpenRound == TRITRUE)
	{
		tResult = cParser.GetExactCharacter(')');
		if (tResult != TRITRUE)
		{
			cParser.Kill();
			Clear();
			return TRIERROR;
		}
	}

	cParser.Kill();
	return TRITRUE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGuidClass::Clear(void)
{
	memset(this, 0, sizeof(CGuidClass));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuidClass::Get0xFormat(CTextParser* pcParser, uint32 uiValue1)
{
	ETristate	tResult;
	uint64		uiValue2;
	uint64		uiValue3;
	uint64		uiSmallRight;
	uint16		iLength;
	uint16		i;
	ETristate	tOpenCurly;
	ETristate	tOpenRound;

	tResult = pcParser->GetExactCharacter(',');
	if (tResult != TRITRUE)
	{
		return false;
	}
	tResult = pcParser->GetHexadecimal(&uiValue2, &iLength);
	if (tResult != TRITRUE)
	{
		return false;
	}
	tResult = pcParser->GetExactCharacter(',');
	if (tResult != TRITRUE)
	{
		return false;
	}
	tResult = pcParser->GetHexadecimal(&uiValue3, &iLength);
	if (tResult != TRITRUE)
	{
		return false;
	}
	tResult = pcParser->GetExactCharacter(',');
	if (tResult != TRITRUE)
	{
		return false;
	}

	muiData1 = uiValue1;
	muiData2 = (uint16)uiValue2;
	muiData3 = (uint16)uiValue3;

	tOpenCurly = pcParser->GetExactCharacter('{');
	tOpenRound = TRIERROR;
	if (tOpenCurly == TRIERROR)
	{
		return false;
	}
	else if (tOpenCurly == TRIFALSE)
	{
		tOpenRound = pcParser->GetExactCharacter('(');
	}

	for (i = 0; i < 8; i++)
	{
		tResult = pcParser->GetHexadecimal(&uiSmallRight, &iLength);
		if (tResult != TRITRUE)
		{
			return false;
		}
		if (i != 7)
		{
			tResult = pcParser->GetExactCharacter(',');
			if (tResult != TRITRUE)
			{
				return false;
			}
		}
		mauiData4[i] = (uint8)uiSmallRight;
	}

	if (tOpenCurly == TRITRUE)
	{
		tResult = pcParser->GetExactCharacter('}');
		if (tResult != TRITRUE)
		{
			return false;
		}
	}
	else if (tOpenRound == TRITRUE)
	{
		tResult = pcParser->GetExactCharacter(')');
		if (tResult != TRITRUE)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The last eight bytes, from their sixteen digits as a number: the first digits are
// the first byte.
//
//////////////////////////////////////////////////////////////////////////
void CGuidClass::SetData4(uint64 uiValue)
{
	size	i;

	for (i = 0; i < 8; i++)
	{
		mauiData4[i] = ((uint8*)&uiValue)[7 - i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuidClass::Get32Format(CTextParser* pcParser, uint64 uiLeft)
{
	uint64		uiRight;
	ETristate	tResult;
	uint16		iLength;

	tResult = pcParser->GetHexadecimalPart(&uiRight, &iLength);
	if (tResult == TRITRUE)
	{
		if (iLength == 16)
		{
			muiData1 = (uint32)(uiLeft >> 32);
			muiData2 = (uint16)((uiLeft & 0x00000000ffff0000LL) >> 16);
			muiData3 = (uint16)(uiLeft & 0x000000000000ffffLL);
			SetData4(uiRight);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads a - and exactly uiNumDigits hexadecimal digits.
//
//////////////////////////////////////////////////////////////////////////
bool CGuidClass::GetDashAndDigits(CTextParser* pcParser, uint64* puiValue, uint16 uiNumDigits)
{
	ETristate	tResult;
	uint16		uiLength;

	tResult = pcParser->GetExactCharacter('-');
	if (tResult != TRITRUE)
	{
		return false;
	}
	tResult = pcParser->GetHexadecimalPart(puiValue, &uiLength, uiNumDigits);
	return (tResult == TRITRUE) && (uiLength == uiNumDigits);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CGuidClass::Get8_4_4_4_12Format(CTextParser* pcParser, uint32 uiValue1)
{
	uint64		uiValue2;
	uint64		uiValue3;
	uint64		uiRight1;
	uint64		uiRight2;

	if (!GetDashAndDigits(pcParser, &uiValue2, 4))
	{
		return false;
	}
	if (!GetDashAndDigits(pcParser, &uiValue3, 4))
	{
		return false;
	}
	if (!GetDashAndDigits(pcParser, &uiRight1, 4))
	{
		return false;
	}
	if (!GetDashAndDigits(pcParser, &uiRight2, 12))
	{
		return false;
	}

	muiData1 = uiValue1;
	muiData2 = (uint16)uiValue2;
	muiData3 = (uint16)uiValue3;
	SetData4((uiRight1 << 48) | uiRight2);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGuidClass::Append(CChars* psz)
{
	psz->Append('{');
	psz->AppendHexHiLo(&muiData1, 4);
	psz->Append('-');
	psz->AppendHexHiLo(&muiData2, 2);
	psz->Append('-');
	psz->AppendHexHiLo(&muiData3, 2);
	psz->Append('-');
	psz->AppendHexLoHi(mauiData4, 2);
	psz->Append('-');
	psz->AppendHexLoHi(&mauiData4[2], 6);
	psz->Append('}');
}

