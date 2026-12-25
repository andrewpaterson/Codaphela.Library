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
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "DebugOutput.h"
#include "DataTypes.h"
#include "PointerRemapper.h"
#include "IntegerHelper.h"
#include "ArrayChars.h"
#include "StringHelper.h"
#include "EscapeCodes.h"
#include "ErrorHandler.h"
#include "Newline.h"
#include "FileWriter.h"
#include "FileReader.h"
#include "FileUtil.h"
#include "NullAllocator.h"
#include "SystemAllocator.h"
#include "FloatPrinter.h"
#include "Chars.h"
#include "Memory32.h"
#include "PointerFunctions.h"
#include "ArrayInt.h"
#include "ExternalString.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareChars(const void* pv1, const void* pv2)
{
	CChars*	szString1;
	CChars*	szString2;

	szString1 = (CChars*)pv1;
	szString2 = (CChars*)pv2;

	return szString1->Compare(szString2);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
int CompareCharsIgnoreCase(const void* pv1, const void* pv2)
{
	CChars*	szString1;
	CChars*	szString2;

	szString1 = (CChars*)pv1;
	szString2 = (CChars*)pv2;

	return szString1->CompareIgnoreCase(szString2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char GetNumberAs1DigitHex(size nybble)
{
	if (nybble <= 15)
	{
		return gszDigits[nybble];
	}
	return '?';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::_Init(void)
{
	//This makes it safe to call kill.
	//It does not make 'this' usable.  It will - rightly - NULL pointer.
	mcText._Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::InitLength(Count iLength)
{
	if (iLength != 0)
	{
		mcText.Init();
		mcText.Resize(iLength + 1);
		if (mcText.NumElements() == iLength + 1)
		{
			mcText.SetValue(iLength, '\0');
		}
		KeepText();
		return (STRING*)this;
	}
	else
	{
		InitEmpty();
		return (STRING*)this;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::InitLength(CMallocator* pcMalloc, Count iLength)
{
	if (iLength != 0)
	{
		mcText.Init(pcMalloc);
		mcText.Resize(iLength + 1);
		if (mcText.NumElements() == iLength + 1)
		{
			mcText.SetValue(iLength, '\0');
		}
		KeepText();
		return (STRING*)this;
	}
	else
	{
		return Init(pcMalloc);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(void)
{
	InitEmpty();
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
// An empty string whose memory comes from pcMalloc.  Unless pcMalloc is the system allocator the string is never
// faked empty (which would drop pcMalloc): empty, it is the one zero, in pcMalloc's memory.  With a
// CReuseAllocator emptying and refilling the string then reuses the same memory.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(CMallocator* pcMalloc)
{
	if ((pcMalloc == NULL) || (pcMalloc == &gcSystemAllocator))
	{
		InitEmpty();
	}
	else
	{
		mcText.Init(pcMalloc);
		mcText.Add('\0');
		KeepText();
	}
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(const char* szString)
{
	mcText.Init();
	Set(szString);
	KeepText();
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(STRING szString, Count iStartInclusive, Count iEndExclusive)
{
	if ((iEndExclusive > iStartInclusive) && (iEndExclusive != TEXT::SizePolicy::Max))
	{
		mcText.Init();
		AppendSubString(szString, iStartInclusive, iEndExclusive);
		CleanIfEmpty();
	}
	else
	{
		InitEmpty();
	}
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(const char* szString, Count iStartInclusive, Count iEndExclusive)
{
	if (iEndExclusive > iStartInclusive)
	{
		mcText.Init();
		AppendSubString(szString, iStartInclusive, iEndExclusive);
		CleanIfEmpty();
	}
	else
	{
		InitEmpty();
	}
	return (STRING*)this;
}



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(const char* szString, Count iStartInclusive)
{
	mcText.Init();
	Set(&szString[iStartInclusive]);
	KeepText();
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(STRING szString)
{
	if (!szString.Empty())
	{
		mcText.Init();
		mcText.Copy(&(szString.mcText));
		KeepText();
		EndCopy();
	}
	else
	{
		InitEmpty();
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(STRING* psz)
{
	if (psz && !psz->Empty())
	{
		mcText.Init();
		mcText.Copy(&(psz->mcText));
		KeepText();
		EndCopy();
	}
	else
	{
		InitEmpty();
	}
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the zero at the end of a copy: the text copied may be a part of
// another (Fake), which goes on where the zero would be.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::EndCopy(void)
{
	if (!IsFakeEmpty())
	{
		*mcText.Tail() = '\0';
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(char cPadCharacter, Count iNumber)
{
	if (iNumber != 0)
	{
		mcText.Init();
		Append(cPadCharacter, iNumber);
		KeepText();
	}
	else
	{
		InitEmpty();
	}
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Init(CExternalString* pcString)
{
	return Init(pcString->msz, 0, pcString->miLen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::InitList(const char* szFirst, ...)
{
	InitEmpty();

	va_list		vaMarker;
	const char*	pc;

	if (szFirst)
	{
		pc = szFirst;

		va_start(vaMarker, szFirst);
		while (pc)
		{
			Append(pc);
			pc = va_arg(vaMarker, char*);
		}
		va_end(vaMarker);
	}

	CleanIfEmpty();
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::InitList(STRING* szFirst, ...)
{
	InitEmpty();

	va_list	vaMarker;
	STRING*	pc;

	if (szFirst)
	{
		pc = szFirst;

		va_start(vaMarker, szFirst);
		while (pc && pc->Length() != 0)
		{
			Append(pc->Text());
			pc = va_arg(vaMarker, STRING*);
		}
		va_end(vaMarker);
	}
	CleanIfEmpty();
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::InitData2(const char* szData, Count iDataLength)
{
	InitEmpty();

	return AppendData2(szData, iDataLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Kill(void)
{
	if (!IsFakeEmpty())
	{
		mcText.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::DumpKill(void)
{
	Dump();
	Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Fake(const char* szString)
{
	if (szString)
	{
		mcText.Fake((char*)szString, CStringLength(szString) + 1);
	}
	else
	{
		InitEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Fake(const char* szString, Count iStartInclusive, Count iEndExclusive)
{
	char* pcPosition;

	if (iEndExclusive > iStartInclusive)
	{
		pcPosition = (char*)RemapSinglePointer(szString, iStartInclusive);
		mcText.Fake(pcPosition, iEndExclusive - iStartInclusive + 1);
	}
	else
	{
		InitEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::ReInit(void)
{
	Kill();
	return Init();
}


//////////////////////////////////////////////////////////////////////////
//
// szString's length if it fits (TEXT::SizePolicy::Max - 1 characters and the zero).
// A longer one is an overflow (SizePolicy::CheckSize): reported in debug, and
// treated as empty rather than cut short.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::CStringLength(const char* szString) const
{
	lsize	uiLength;

	uiLength = strlen32(szString);
	if (TEXT::SizePolicy::CheckSize && (uiLength >= TEXT::SizePolicy::Max))
	{
#ifdef _DEBUG
		gcUserError.Set("A string counted with size can't hold a C string of MAX_SIZE characters or more.  Use CLargeChars.");
#endif // _DEBUG
		return 0;
	}
	return (Count)uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Length(void) const
{
	//Don't include the zero char at the end of the string.
	if (mcText.IsEmpty() || IsFakeEmpty())
	{
		return 0;
	}
	return mcText.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Set(STRING szString)
{
	Count uiLen;

	uiLen = szString.Length() + 1;
	if (uiLen > 1)
	{
		SetNonNull(szString.Text(), uiLen);
	}
	else
	{
		SetEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Set(STRING* psz)
{
	Count uiLen;

	uiLen = psz->Length() + 1;
	if (uiLen > 1)
	{
		SetNonNull(psz->Text(), uiLen);
	}
	else
	{
		SetEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Set(const char* szString)
{
	Count uiLen;

	uiLen = StrEmpty(szString) ? 0 : CStringLength(szString);  //A text too long has length 0 too.
	if (uiLen != 0)
	{
		SetNonNull(szString, uiLen + 1);
	}
	else
	{
		SetEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An Init whose text couldn't be allocated leaves an empty string, not one
// with no text at all.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::KeepText(void)
{
	if (mcText.IsEmpty())
	{
		mcText.Kill();
		InitEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::SetNonNull(const char* szString, Count uiLen)
{
	if (!IsFakeEmpty())
	{
		mcText.Resize(uiLen);
	}
	else
	{
		Unfake();
		mcText.Resize(uiLen);
	}
	if ((mcText.NumElements() == uiLen) && !mcText.IsMalloc(&gcNullAllocator))
	{
		TEXT::SizePolicy::Copy(mcText.GetData(), szString, uiLen);
		EndCopy();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::SetEmpty(void)
{
	if (!IsFakeEmpty())
	{
		if (KeepsArray())
		{
			mcText.Resize(1);
			if (mcText.NumElements() == 1)
			{
				mcText.SetValue(0, '\0');
			}
		}
		else
		{
			mcText.Resize(0);
			InitEmpty();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::SetChar(Count iIndex, char c)
{
	if (iIndex < Length())
	{
		mcText.SetValue(iIndex, c);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(const char* szString)
{
	Count	uiLen;
	char*	pcPosition;

	if (!StrEmpty(szString))
	{
		//0 is a text too long for the string to count, which is left as it was.
		uiLen = CStringLength(szString);
		pcPosition = (uiLen != 0) ? PrivateGrow(uiLen) : NULL;
		if (pcPosition)
		{
			TEXT::SizePolicy::Copy(pcPosition, szString, uiLen);
			pcPosition[uiLen] = '\0';
		}
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(CExternalString* pcString)
{
	char*	pcPosition;

	if (pcString && pcString->miLen > 0)
	{
		pcPosition = PrivateGrow(pcString->miLen);
		if (pcPosition)
		{
			TEXT::SizePolicy::Copy(pcPosition, pcString->msz, pcString->miLen);
			pcPosition[pcString->miLen] = '\0';
		}
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(const char* szString, Count uiLen)
{
	char*	pcPosition;
	char*	pcZero;

	if (szString && uiLen > 0)
	{
		pcPosition = PrivateGrow(uiLen);
		if (pcPosition)
		{
			TEXT::SizePolicy::Copy(pcPosition, szString, uiLen);
			pcZero = mcText.Tail();
			*pcZero = '\0';
		}
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(char cPadCharacter)
{
	Count	iZero;
	char*	pcText;

	UnfakeIfFakeEmpty();

	//The new character goes where the zero was, and only once there is room for the zero after it.
	iZero = mcText.AddNum(1);
	if (iZero != TEXT::SizePolicy::NotFound)
	{
		pcText = mcText.GetData();
		pcText[iZero - 1] = cPadCharacter;
		pcText[iZero] = '\0';
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(STRING szString)
{
	Append(szString.Text());
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(STRING* psz)
{
	Append(psz->Text());
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(CCharsImmutable* psz)
{
	Append(psz->Text());
	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(int32 i)
{
	char szString[32];

	IntToString(szString, 32, i);
	return Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(int32 i, uint16 uiBase)
{
	char szString[33];

	IntToString(szString, 33, i, uiBase);
	return Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(uint64 ulli)
{
	char szString[64];

	LongToString(szString, 64, ulli);
	return Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(int64 lli)
{
	char szString[64];

	LongToString(szString, 64, lli);
	return Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(uint32 ui)
{
	char szString[32];

	IntToString(szString, 32, ui);
	return Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(uint32 ui, uint16 uiBase)
{
	char szString[33];

	IntToString(szString, 33, ui, uiBase);
	return Append(szString);
}


#ifdef __W65C816__
//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(int16 i)
{
	return Append((int32)i);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(int16 i, uint16 iBase)
{
	return Append((int32)i, iBase);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(uint16 ui)
{
	return Append((uint32)ui);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(uint16 ui, uint16 iBase)
{
	return Append((uint32)ui, iBase);
}
#endif // __W65C816__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(float f, Count iMaxDecimals, bool bAppendF)
{
	char szString[32];

	if (!FloatToString(szString, 32, f, (int)iMaxDecimals, bAppendF))
	{
		return (STRING*)this;
	}
	return  Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(double d, Count iMaxDecimals, bool bAppendD)
{
	char	szString[128];

	if (!DoubleToString(szString, 128, d, (int)iMaxDecimals, bAppendD))
	{
		return (STRING*)this;
	}
	return Append(szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendQuoted(const char* szString)
{
	Append('"');
	Append(szString);
	Append('"');

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendQuoted(char c)
{
	Append('\'');
	Append(c);
	Append('\'');

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendNewLine(void)
{
	return Append("\n");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendCarriageReturn(void)
{
	return Append("\r");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendNewLine(STRING szString)
{
	Append(&szString);
	return AppendNewLine();
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::AppendHexByte(char c)
{
	Append(GetNumberAs1DigitHex(GetHighNybble(c)));
	Append(GetNumberAs1DigitHex(GetLowNybble(c)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendHexHiLo(void* pv, Count iNumBytes)
{
	Count	i;

	if (iNumBytes != 0)
	{
		i = iNumBytes;
		do
		{
			i--;
			AppendHexByte(((char*)pv)[i]);
		}
		while (i != 0);
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendHex(uint64 ulliValue, Count uiMinDigits)
{
	return PrivateAppendHex(ulliValue, uiMinDigits, 'A');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendHexLower(uint64 ulliValue, Count uiMinDigits)
{
	return PrivateAppendHex(ulliValue, uiMinDigits, 'a');
}


//////////////////////////////////////////////////////////////////////////
//
// A number's hexadecimal digits, its most significant first, with zeros
// before them if they are fewer than uiMinDigits.  cTen is the digit of
// ten, 'A' or 'a'.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::PrivateAppendHex(uint64 ulliValue, Count uiMinDigits, char cTen)
{
	char	szDigits[17];
	size	uiPos;
	size	uiDigits;
	uint8	uiNybble;

	uiPos = 16;
	szDigits[16] = '\0';
	do
	{
		uiNybble = (uint8)ulliValue & 0xf;
		uiPos--;
		szDigits[uiPos] = (uiNybble < 10) ? (char)('0' + uiNybble) : (char)(cTen + (uiNybble - 10));
		ulliValue >>= 4;
	}
	while (ulliValue != 0);

	uiDigits = 16 - uiPos;
	if ((size)uiMinDigits > uiDigits)
	{
		Append('0', (Count)(uiMinDigits - uiDigits));
	}
	return Append(&szDigits[uiPos]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendHexLoHi(void* pv, Count iNumBytes)
{
	Count	i;

	if (iNumBytes != 0)
	{
		for (i = 0; i < iNumBytes; i++)
		{
			AppendHexByte(((char*)pv)[i]);
		}
	}

	return (STRING*)this;
}


///////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendBool(bool bValue)
{
	return AppendBool(bValue, "True", "False");
}


/////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendBool(bool bValue, const char* szTrue, const char* szFalse)
{
	if (bValue)
	{
		return Append(szTrue);
	}
	else
	{
		return Append(szFalse);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Insert(Count iPos, char c)
{
	if (iPos >= mcText.NumElements())
	{
		return;
	}

	UnfakeIfFakeEmpty();

	mcText.InsertAt(c, iPos);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Insert(Count iPos, char c, Count uiCount)
{
	Count i;

	if ((uiCount == 0) || (iPos >= mcText.NumElements()))
	{
		return;
	}

	UnfakeIfFakeEmpty();
	if (mcText.InsertNumAt(uiCount, iPos) == NULL)
	{
		return;
	}
	for (i = 0; i < uiCount; i++)
	{
		mcText.Set(iPos + i, &c);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Insert(Count iPos, const char* szString)
{
	char*	pcNew;
	Count	uiInsertLen;

	if (StrEmpty(szString) || (iPos >= mcText.NumElements()))
	{
		return;
	}

	UnfakeIfFakeEmpty();
	uiInsertLen = CStringLength(szString);
	pcNew = mcText.InsertNumAt(uiInsertLen, iPos);
	if (pcNew)
	{
		TEXT::SizePolicy::Copy(pcNew, szString, uiInsertLen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Insert(Count iPos, STRING* pszString)
{
	char*	pcNew;
	Count	uiInsertLen;

	if ((pszString == NULL) || pszString->Empty() || (iPos >= mcText.NumElements()))
	{
		return;
	}

	UnfakeIfFakeEmpty();
	uiInsertLen = pszString->Length();
	pcNew = mcText.InsertNumAt(uiInsertLen, iPos);
	if (pcNew)
	{
		TEXT::SizePolicy::Copy(pcNew, pszString->Text(), uiInsertLen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Minimize(void)
{
	if (!IsFakeEmpty())
	{
		mcText.Finalise();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
char* CCharsBase<STRING, TEXT>::Text(void)
{
	return (char*)((const CCharsBase*)this)->Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
const char* CCharsBase<STRING, TEXT>::Text(void) const
{
	return mcText.GetData();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
char* CCharsBase<STRING, TEXT>::Text(Count iIndex)
{
	return (char*)((const CCharsBase*)this)->Text(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The character at iIndex, or the zero at the end of the string if iIndex is past it.  NULL for a string with no array.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
const char* CCharsBase<STRING, TEXT>::Text(Count iIndex) const
{
	const char*	szText;
	Count		iNumElements;

	szText = mcText.GetData();
	if (iIndex < Length())
	{
		return &szText[iIndex];
	}

	iNumElements = mcText.NumElements();
	if (iNumElements == 0)
	{
		return NULL;
	}
	return &szText[iNumElements - 1];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Empty(void) const
{
	if (Length() == 0)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendList(const char* szFirst, ...)
{
	va_list		vaMarker;
	const char*	pc;

	pc = szFirst;

	va_start(vaMarker, szFirst);
	while (pc != NULL)
	{
		Append(pc);
		pc = va_arg(vaMarker, char*);
	}
	va_end(vaMarker);

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
char* CCharsBase<STRING, TEXT>::PrivateGrow(Count iNumberOfCharacters)
{
	char*	pszPosition;
	Count	iPosition;

	if (mcText.IsEmpty())
	{
		if (iNumberOfCharacters != 0)
		{
			if (mcText.AddNum(iNumberOfCharacters + 1) == TEXT::SizePolicy::NotFound)  //To include trailing zero.
			{
				return NULL;
			}
		}
		else
		{
			SetEmpty();
		}
		return mcText.GetData();
	}
	else
	{
		if (iNumberOfCharacters != 0)
		{
			if (IsFakeEmpty())
			{
				Unfake();
			}
			iPosition = mcText.AddNum(iNumberOfCharacters);
			if (iPosition == TEXT::SizePolicy::NotFound)
			{
				return NULL;
			}
			pszPosition = (char*)RemapSinglePointer(mcText.GetData(), iPosition - 1);
			return pszPosition;
		}
		else
		{
			SetEmpty();
			return mcText.GetData();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::Append(char cPadCharacter, Count iNumber)
{
	char*	pcPosition;

	if ((iNumber != 0) && (iNumber != TEXT::SizePolicy::NotFound))
	{
		pcPosition = PrivateGrow(iNumber);
		if (pcPosition)
		{
			TEXT::SizePolicy::Set(pcPosition, cPadCharacter, iNumber);
			pcPosition = mcText.Tail();
			*pcPosition = '\0';
		}
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::LeftAlign(const char* szString, char cPadCharacter, Count uiWidth)
{
	Count	uiLen;

	uiLen = CStringLength(szString);
	if (uiLen <= uiWidth)
	{
		Append(szString);
		Append(cPadCharacter, uiWidth - uiLen);
	}
	else
	{
		AppendSubString(szString, 0, uiWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RightAlign(const char* szString, char cPadCharacter, Count uiWidth)
{
	Count	uiLen;

	uiLen = CStringLength(szString);
	if (uiLen <= uiWidth)
	{
		Append(cPadCharacter, uiWidth - uiLen);
		Append(szString);
	}
	else
	{
		AppendSubString(szString, 0, uiWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::LeftAlign(STRING szString, char cPadCharacter, Count uiWidth)
{
	if (szString.Length() <= uiWidth)
	{
		Append(szString);
		Append(cPadCharacter, uiWidth - szString.Length());
	}
	else
	{
		AppendSubString(szString, 0, uiWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RightAlign(STRING szString, char cPadCharacter, Count uiWidth)
{
	if (szString.Length() <= uiWidth)
	{
		Append(cPadCharacter, uiWidth - szString.Length());
		Append(szString);
	}
	else
	{
		AppendSubString(szString, 0, uiWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RightAlign(Count uiOffset, char cPadCharacter, Count uiWidth)
{
	Count	uiLen;

	uiLen = Length() - uiOffset;
	if (uiLen != 0)
	{
		if (uiLen <= uiWidth)
		{
			Insert(uiOffset, cPadCharacter, uiWidth - uiLen);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RightAlign(char cPadCharacter, Count uiWidth)
{
	Count	iLength;
	char*	pcDest;
	Count	iOldWidth;

	if (Length() < uiWidth)
	{
		iLength = uiWidth - Length();
		iOldWidth = Length();
		if (PrivateGrow(iLength))
		{
			pcDest = (char*)RemapSinglePointer(mcText.GetData(), iLength);
			TEXT::SizePolicy::Move(pcDest, mcText.GetData(), iOldWidth);
			TEXT::SizePolicy::Set(mcText.GetData(), cPadCharacter, iLength);
			(*mcText.Tail()) = '\0';
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendSubString(const char* szString, Count iLength)
{
	char*	pcPosition;

	if ((szString) && (iLength != 0))
	{
		pcPosition = PrivateGrow(iLength);
		if (pcPosition)
		{
			TEXT::SizePolicy::Copy(pcPosition, szString, iLength);
			(*mcText.Tail()) = '\0';
		}
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendSubString(STRING szString, Count iStartInclusive, Count iEndExclusive)
{
	const char* pcPosition;

	pcPosition = (char*)RemapSinglePointer((void*)szString.Text(), iStartInclusive);
	return AppendSubString(pcPosition, iEndExclusive - iStartInclusive);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendSubString(STRING* pszString, Count iStartInclusive, Count iEndExclusive)
{
	const char* pcPosition;

	pcPosition = (char*)RemapSinglePointer((void*)pszString->Text(), iStartInclusive);
	return AppendSubString(pcPosition, iEndExclusive - iStartInclusive);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendSubString(const char* szString, Count iStartInclusive, Count iEndExclusive)
{
	const char* pcPosition;

	pcPosition = (char*)RemapSinglePointer((void*)szString, iStartInclusive);
	return AppendSubString(pcPosition, iEndExclusive - iStartInclusive);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendSubString(const char* szStartInclusive, const char* szEndExclusive)
{
	return AppendSubString(szStartInclusive, (Count)(szEndExclusive - szStartInclusive));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RemoveLastCharacter(void)
{
	char*	pcPosition;

	if (Length() != 0)
	{
		mcText.RemoveTail();
		if (mcText.NumElements() > 1)
		{
			pcPosition = mcText.Tail();
			*pcPosition = '\0';
		}
		else
		{
			SetEmpty();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RemoveFromStart(Count iNumChars)
{
	Remove(0, iNumChars);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RemoveFromEnd(Count iNumChars)
{
	Count iLength;

	iLength = Length();
	if (iNumChars >= iLength)
	{
		SetEmpty();
	}

	Remove(iLength - iNumChars, iLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Remove(Count iStartInclusive, Count iEndExclusive)
{
	Count	iLength;

	if (!Empty())
	{
		iLength = Length();
		if (iEndExclusive > iLength)
		{
			iEndExclusive = iLength;
		}
		mcText.RemoveRange(iStartInclusive, iEndExclusive);
		CleanIfEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RemoveEnd(Count iIndex)
{
	Count	iToRemove;
	Count	uiLength;

	uiLength = Length();
	if (uiLength >= iIndex)
	{
		iToRemove = uiLength - iIndex;
		if (iToRemove != 0)
		{
			if (iIndex != 0)
			{
				mcText.RemoveRange(iIndex, uiLength);
			}
			else
			{
				SetEmpty();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::RemoveCharacter(Count iPos)
{
	if (iPos < Length())
	{
		mcText.RemoveAt(iPos, true);
		CleanIfEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Split(CArrayChars* aszDest, char cSplitter) const
{
	lsize		iPos;
	const char*	pszPos;
	Count		iMax;

	pszPos = Text();
	iMax = Length();
	for (;;)
	{
		//FindFirstByte counts with lsize whatever the size type.
		iPos = FindFirstByte((uint8*)pszPos, cSplitter, iMax);
		if (iPos != ARRAY_LARGE_ELEMENT_NOT_FOUND)
		{
			AddPart(aszDest, pszPos, iPos);
			iPos++;
			pszPos = (char*)RemapSinglePointer((void*)pszPos, iPos);
			iMax -= (Count)iPos;
		}
		else
		{
			AddPart(aszDest, pszPos, iMax);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szText's first uiLength characters as a CChars, or an empty one if they
// are more than it can count.
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::AddPart(CArrayChars* aszDest, const char* szText, lsize uiLength) const
{
	if (SArrayNaturalSize::CheckSize && (uiLength >= SArrayNaturalSize::Max))
	{
#ifdef _DEBUG
		gcUserError.Set("A part of a split string has MAX_SIZE characters or more, which a CChars can't hold.");
#endif // _DEBUG
		uiLength = 0;
	}
	aszDest->Add(szText, 0, (size)uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::SplitLines(CArrayChars* aszDest) const
{
	//This assumes new lines are passified.
	Split(aszDest, '\n');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Equals(const char* szString) const
{
	if (szString)
	{
		if (StringCompare(Text(), szString) == 0)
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
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Equals(const char* szString, Count uiLen) const
{
	if (uiLen == Length())
	{
		if (TEXT::SizePolicy::Compare(Text(), szString, uiLen) == 0)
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
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Equals(STRING szString) const
{
	return Equals(szString.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Equals(STRING* pszString) const
{
	return Equals(pszString->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::EqualsIgnoreCase(const char* szString) const
{
	if (StringInsensitiveCompare(Text(), szString) == 0)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::EqualsIgnoreCase(STRING szString) const
{
	return EqualsIgnoreCase(szString.Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Contains(const char* szString) const
{
	const char*	pc;

	if (!szString)
	{
		return false;
	}

	pc = strstr(Text(), szString);
	if (pc)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::ContainsIgnoreCase(const char* szString) const
{
	const char*	pc;

	pc = StrIStr(Text(), szString);
	if (pc)
	{
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::Contains(char c) const
{
	return Find(0, c) != TEXT::SizePolicy::NotFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Occurrences(const char* szString) const
{
	Count	iCount;
	Count	iIndex;
	Count	iFindLen;

	iFindLen = CStringLength(szString);
	if (iFindLen == 0)
	{
		return 0;
	}

	iIndex = Find(0, szString);
	if (iIndex == TEXT::SizePolicy::NotFound)
	{
		return 0;
	}

	iCount = 0;
	for (;;)
	{
		iCount++;
		iIndex += iFindLen;
		iIndex = Find(iIndex, szString);
		if (iIndex == TEXT::SizePolicy::NotFound)
		{
			return iCount;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::StartsWith(const char* szString) const
{
	if (szString == NULL)
	{
		return false;
	}

	return SubStringEquals(0, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::StartsWithIgnoreCase(const char* szString) const
{
	if (szString == NULL)
	{
		return false;
	}

	return SubStringEqualsIgnoreCase(0, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::StartsWith(char c) const
{
	Count	iLength;

	iLength = Length();
	if (iLength != 0)
	{
		if (Text()[0] == c)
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
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::EndsWith(const char* szString) const
{
	Count	uiLen;

	if (szString == NULL)
	{
		return false;
	}

	if (StrEmpty(szString))
	{
		return true;
	}

	uiLen = CStringLength(szString);
	if (uiLen > Length())
	{
		return false;
	}

	return SubStringEquals(Length() - uiLen, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::EndsWith(char c) const
{
	Count	iLength;

	iLength = Length();
	if (iLength != 0)
	{
		if (Text()[iLength - 1] == c)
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
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::EndsWithIgnoreCase(const char* szString) const
{
	Count	uiLen;

	if (szString == NULL)
	{
		return false;
	}

	uiLen = CStringLength(szString);
	if (uiLen > Length())
	{
		return false;
	}

	return SubStringEqualsIgnoreCase(Length() - CStringLength(szString), szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::SubStringEquals(Count iStart, const char* szString) const
{
	Count		i;
	Count		j;
	Count		uiLen;
	Count		iSubLen;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	if (uiLen == 0)
	{
		iSubLen = CStringLength(szString);
		if (iSubLen != 0)
		{
			return false;
		}
		else
		{
			return iStart == 0;
		}
	}

	if (iStart >= uiLen)
	{
		return false;
	}

	for (i = iStart, j = 0; i < uiLen; i++, j++)
	{
		if (szString[j] != 0)
		{
			if (szText[i] != szString[j])
			{
				return false;
			}
		}
		else
		{
			break;
		}
	}

	//The text ran out first: szString is longer than what's left of it.
	return szString[j] == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::SubStringEqualsIgnoreCase(Count iStart, const char* szString) const
{
	Count	i;
	Count	j;
	Count	uiLen;
	Count	c1;
	Count	c2;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	for (i = iStart, j = 0; i < uiLen; i++, j++)
	{
		if (szString[j] != 0)
		{
			c1 = ToLower(szText[i]);
			c2 = ToLower(szString[j]);
			if (c1 != c2)
			{
				return false;
			}
		}
		else
		{
			break;
		}
	}

	//The text ran out first: szString is longer than what's left of it.
	return szString[j] == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindFromEnd(const char* szString) const
{
	Count iOtherLen;

	iOtherLen = CStringLength(szString);
	return FindFromEnd(Length() - iOtherLen, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindFromEnd(Count iIndex, const char* szString) const
{
	Count	i;

	if (iIndex > Length())
	{
		return TEXT::SizePolicy::NotFound;
	}

	i = iIndex + 1;
	do
	{
		i--;
		if (SubStringEquals(i, szString))
		{
			return i;
		}
	}
	while (i != 0);
	return TEXT::SizePolicy::NotFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindFromEnd(char c) const
{
	if (mcText.IsEmpty() || IsFakeEmpty())
	{
		return TEXT::SizePolicy::NotFound;
	}

	return FindFromEnd(Length() - 1, c);

}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindFromEnd(Count iIndex, char c) const
{
	Count		i;
	const char*	szText;
	Count		uiLength;

	//An index past the end starts at the last character.
	uiLength = Length();
	if (uiLength == 0)
	{
		return TEXT::SizePolicy::NotFound;
	}
	if (iIndex >= uiLength)
	{
		iIndex = uiLength - 1;
	}

	szText = Text();
	i = iIndex + 1;
	do
	{
		i--;
		if (szText[i] == c)
		{
			return i;
		}
	}
	while (i != 0);
	return TEXT::SizePolicy::NotFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Find(const char* szString) const
{
	return Find(0, szString);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Find(Count iIndex, const char* szString) const
{
	Count	iOtherLen;
	Count	i;
	Count	uiLen;
	Count	iDiff;

	uiLen = Length();
	if (iIndex > uiLen)
	{
		return TEXT::SizePolicy::NotFound;
	}

	iOtherLen = CStringLength(szString);
	if (iOtherLen > uiLen - iIndex)
	{
		return TEXT::SizePolicy::NotFound;
	}

	iDiff = uiLen - iOtherLen;
	for (i = iIndex; i <= iDiff; i++)
	{
		if (SubStringEquals(i, szString))
		{
			return i;
		}
	}
	return TEXT::SizePolicy::NotFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Find(Count iIndex, char c) const
{
	Count		i;
	Count		uiLen;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	for (i = iIndex; i < uiLen; i++)
	{
		if (szText[i] == c)
		{
			return i;
		}
	}
	return TEXT::SizePolicy::NotFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Find(char c) const
{
	return Find(0, c);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindDigit(Count iIndex) const
{
	Count		i;
	char		c;
	Count		uiLen;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	for (i = iIndex; i < uiLen; i++)
	{
		c = szText[i];
		if ((c >= '0') && (c <= '9'))
		{
			return i;
		}
	}
	return TEXT::SizePolicy::NotFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
char CCharsBase<STRING, TEXT>::GetChar(Count iIndex) const
{
	if (iIndex < mcText.NumElements())
	{
		return Text()[iIndex];
	}
	return '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Difference(CArrayInt* paiNewToOldIndices, CArrayInt* paiOldToNewIndices, STRING szOldString) const
{
	Count	i;
	Count	j;
	char	cNew;
	Count	uiLen;
	Count	iOldLen;

	uiLen = Length();

	//This will find the index of each character in this string in the old string.

	paiOldToNewIndices->SetUsedElements(szOldString.Length());
	paiOldToNewIndices->SetArrayValues(-1);

	paiNewToOldIndices->SetUsedElements(uiLen);
	paiNewToOldIndices->SetArrayValues(-1);

	iOldLen = szOldString.Length();
	if ((paiOldToNewIndices->NumElements() != iOldLen) || (paiNewToOldIndices->NumElements() != uiLen))
	{
		return;
	}

	for (j = 0; j < uiLen; j++)
	{
		cNew = GetChar(j);
		for (i = 0; i < iOldLen; i++)
		{
			if ((szOldString.GetChar(i) == cNew) && (paiOldToNewIndices->GetValue(i) == -1))
			{
				paiOldToNewIndices->SetValue(i, (int)j);
				paiNewToOldIndices->SetValue(j, (int)i);
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::IsWhitespace(Count iPos, bool bIncludeNewLines) const
{
	char	c;

	c = GetChar(iPos);
	return ::IsWhitespace(c, bIncludeNewLines);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::IsWhitespace(void) const
{
	Count	i;
	Count	uiLen;

	uiLen = Length();
	for (i = 0; i < uiLen; i++)
	{
		if (!IsWhitespace(i, true))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::SetLength(Count iLength)
{
	if (iLength != 0)
	{
		UnfakeIfFakeEmpty();

		//This assumes you'll fill mcText with iLengths count of non-zero characters.
		mcText.Resize(iLength + 1);
		if (mcText.NumElements() == iLength + 1)
		{
			mcText.SetValue(iLength, '\0');
		}
	}
	else
	{
		SetEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindEndOfLeadingWhitespace(bool bIncludeNewLines) const
{
	Count	iLength;
	Count	iStart;

	iLength = Length();
	for (iStart = 0; iStart < iLength; iStart++)
	{
		if (!IsWhitespace(iStart, bIncludeNewLines))
		{
			break;
		}
	}
	return iStart;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::FindStartOfTrailingWhitespace(bool bIncludeNewLines) const
{
	Count	iLength;
	Count	iEnd;

	iLength = Length();
	if (iLength != 0)
	{
		iEnd = iLength;
		do
		{
			iEnd--;
			if (!IsWhitespace(iEnd, bIncludeNewLines))
			{
				break;
			}
		}
		while (iEnd != 0);

		return iEnd;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::StripWhitespace(bool bIncludeNewLines)
{
	Count	iLength;
	Count	iStart;
	Count	iEnd;

	iStart = FindEndOfLeadingWhitespace(bIncludeNewLines);
	iEnd = FindStartOfTrailingWhitespace(bIncludeNewLines);

	if (iEnd < iStart)
	{
		SetEmpty();
	}
	else
	{
		iLength = Length();
		Remove(iEnd + 1, iLength);
		Remove(0, iStart);
	}
	return iStart;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
int CCharsBase<STRING, TEXT>::Compare(STRING* szOther) const
{
	return StringCompare(Text(), szOther->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
int CCharsBase<STRING, TEXT>::CompareIgnoreCase(STRING* szOther) const
{
	return StringInsensitiveCompare(Text(), szOther->Text());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
int CCharsBase<STRING, TEXT>::Compare(const char* szOther) const
{
	return StringCompare(Text(), szOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
int CCharsBase<STRING, TEXT>::CompareIgnoreCase(const char* szOther) const
{
	return StringInsensitiveCompare(Text(), szOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Replace(char cFind, char cReplace)
{
	Count	i;
	Count	iLength;
	Count	iCount;

	iLength = Length();
	iCount = 0;
	for (i = 0; i < iLength; i++)
	{
		if (mcText.GetValue(i) == cFind)
		{
			mcText.SetValue(i, cReplace);
			iCount++;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Replace(const char* szFind, const char* szReplace)
{
	Count	iReplaceLen;
	Count	iFindLen;

	if (szFind == NULL)
	{
		return 0;
	}

	iFindLen = CStringLength(szFind);
	if (iFindLen == 0)
	{
		return 0;
	}

	if (szReplace == NULL)
	{
		iReplaceLen = 0;
	}
	else
	{
		iReplaceLen = CStringLength(szReplace);
	}

	if (iReplaceLen > iFindLen)
	{
		return ReplaceWithLonger(szFind, szReplace, iFindLen, iReplaceLen - iFindLen);
	}
	else if (iFindLen > iReplaceLen)
	{
		return ReplaceWithShorter(szFind, szReplace, iReplaceLen, iFindLen, iFindLen - iReplaceLen);
	}
	else
	{
		return ReplaceWithEqualLength(szFind, szReplace, iFindLen);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::ReplaceWithEqualLength(const char* szFind, const char* szReplace, Count iFindLen)
{
	Count	iCount;
	Count	iIndex;

	iCount = 0;
	iIndex = Find(0, szFind);
	while (iIndex != TEXT::SizePolicy::NotFound)
	{
		Overwrite(iIndex, szReplace);
		iCount++;
		iIndex = Find(iIndex + iFindLen, szFind);
	}
	return iCount;}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::ReplaceWithShorter(const char* szFind, const char* szReplace, Count iReplaceLen, Count iFindLen, Count iDifference)
{
	Count	iCount;
	Count	iIndex;
	Count	iTotalDifference;
	Count	iOldIndex;
	Count	iDestPos;
	Count	iSize;
	Count	iEnd;

	//Remember that iDifference is Positive!
	iCount = 0;
	iIndex = Find(0, szFind);
	if (iIndex == TEXT::SizePolicy::NotFound)
	{
		return 0;
	}

	iOldIndex = 0;
	iDestPos = 0;  // iDestPos will be correctly initialised after iCount loops once
	for (;;)
	{
		iSize = iIndex - iOldIndex - iDifference;

		if (iReplaceLen != 0)
		{
			if (iCount != 0)
			{
				TEXT::SizePolicy::Move(mcText.Get(iDestPos), mcText.Get(iOldIndex + iFindLen), iSize - 1);
			}
			Overwrite(iIndex - (iCount * iDifference), szReplace);
		}
		else
		{
			if (iCount != 0)
			{
				TEXT::SizePolicy::Move(mcText.Get(iDestPos), mcText.Get(iOldIndex + iFindLen), iSize);
			}
		}
		iCount++;
		iOldIndex = iIndex;
		iDestPos = iOldIndex + iReplaceLen - (iDifference * (iCount - 1));
		iIndex = Find(iIndex + iFindLen, szFind);
		if (iIndex == TEXT::SizePolicy::NotFound)
		{
			iTotalDifference = iDifference * iCount;
			iEnd = Length() - iTotalDifference;
			iSize = Length() - iOldIndex - iFindLen;
			if (iEnd != iDestPos)
			{
				if (iCount != 0)
				{
					TEXT::SizePolicy::Move(mcText.Get(iDestPos), mcText.Get(iOldIndex + iFindLen), iSize);
				}
			}
			break;
		}
	}

	mcText.RemoveNum(iTotalDifference);
	(*mcText.Tail()) = '\0';
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::ReplaceWithLonger(const char* szFind, const char* szReplace, Count iFindLen, Count iDifference)
{
	Count	iCount;
	Count	iIndex;
	Count	i;
	Count	iTotalDifference;
	Count	iOldIndex;
	lsize	uiTotalDifference;

	iCount = Occurrences(szFind);
	if (iCount == 0)
	{
		return 0;
	}

	//More than Count holds is asked for as the most it does, which AddNum refuses.
	uiTotalDifference = (lsize)iDifference * iCount;
	iTotalDifference = (uiTotalDifference > TEXT::SizePolicy::Max) ? TEXT::SizePolicy::Max : (Count)uiTotalDifference;
	if (mcText.AddNum(iTotalDifference) == TEXT::SizePolicy::NotFound)
	{
		return 0;
	}
	(*mcText.Tail()) = '\0';

	iIndex = Length() - (iFindLen + iTotalDifference);
	i = iCount;
	do
	{
		i--;
		iOldIndex = iIndex;
		iIndex = FindFromEnd(iIndex, szFind);
		TEXT::SizePolicy::Move(mcText.Get(iIndex + iFindLen + (iDifference * (i + 1))), mcText.Get(iIndex + iFindLen), iOldIndex - iIndex);
		Overwrite(iIndex + (iDifference * i), szReplace);
		iIndex -= iFindLen;
	}
	while (i != 0);

	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Overwrite(Count iIndex, const char* szReplace)
{
	Count	i;
	Count	j;
	Count	uiLen;

	if (StrEmpty(szReplace))
	{
		return;
	}

	uiLen = Length();
	for (i = iIndex, j = 0; i < uiLen; i++, j++)
	{
		if (szReplace[j] == 0)
		{
			return;
		}
		mcText.SetValue(i, szReplace[j]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Reverse(void)
{
	char*	szText;
	Count	i;
	Count	j;
	char	c;

	//StrRev in this string's size (a CLargeChars can be longer than a size counts), leaving the zero at the end.
	if (Length() > 1)
	{
		szText = mcText.GetData();
		for (i = 0, j = Length() - 1; i < j; i++, j--)
		{
			c = szText[j];
			szText[j] = szText[i];
			szText[i] = c;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Clear(void)
{
	if (!IsFakeEmpty())
	{
		SetEmpty();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendData(const char* szData, Count iMaxLength)
{
	Count	i;
	Count	iLength;

	iLength = iMaxLength;
	for (i = 0; i < iMaxLength; i++)
	{
		if (szData[i] == 0)
		{
			iLength = i;
			break;
		}
	}

	return Append(szData, iLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendData(const char* szData, Count iDataLength, Count iMaxLength)
{
	Count	i;
	Count	iLength;
	uint8	c;
	bool	bLastReadable;

	if (iDataLength > iMaxLength)
	{
		iLength = iMaxLength;
	}
	else
	{
		iLength = iDataLength;
	}

	bLastReadable = true;
	for (i = 0; i < iLength; i++)
	{
		if (!bLastReadable)
		{
			Append(",");
		}

		c = szData[i];
		if (c == 0)
		{
			if ((bLastReadable) && (i != 0))
			{
				Append("\\0");
			}
			else
			{
				Append(" 0x00");
			}
			bLastReadable = false;
		}
		else if (c == '\n')
		{
			if (bLastReadable)
			{
				Append("\\n");
			}
			else
			{
				Append(" 0x0a");
			}
			bLastReadable = false;
		}
		else if ((c >= 32) && (c <= 126))
		{
			if (!bLastReadable)
			{
				Append(' ');
			}
			bLastReadable = true;
			Append((char)c);
		}
		else
		{
			bLastReadable = false;
			Append(" 0x");
			AppendHexHiLo(&c, 1);
		}
	}

	if (iDataLength > iMaxLength)
	{
		Append("...");
	}

	return (STRING*)this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::AppendData2(const char* szData, Count iDataLength)
{
	Count	i;
	Count	iPrintable;
	uint8	c;
	float	fPrintable;
	STRING	szString;

	if ((szData == NULL) || (iDataLength == 0))
	{
		return false;
	}

	//StrPrintable in this string's size.
	iPrintable = 0;
	for (i = 0; i < iDataLength; i++)
	{
		c = szData[i];
		if ((c >= 32) && (c <= 126))
		{
			iPrintable++;
		}
	}
	fPrintable = (float)iPrintable / (float)iDataLength;

	if (fPrintable >= 0.9f)
	{
		Append(szData, iDataLength);
		return false;
	}
	else
	{
		Append("0x");

		szString.Init();

		for (i = 0; i < iDataLength; i++)
		{
			c = szData[i];

			szString.Clear();
			szString.Append((int32)c, (uint16)16);
			szString.RightAlign('0', 2);

			Append(szString);
			if (i != iDataLength - 1)
			{
				Append(' ');
			}
		}

		szString.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
STRING* CCharsBase<STRING, TEXT>::AppendPointer(void* pv)
{
	Append("0x");
	return AppendHexHiLo(&pv, sizeof(void*));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::AppendFlag(uint32 uiFlags, uint32 uiFlag, const char* szFlagName, bool bAppendComma)
{
	if (uiFlags & uiFlag)
	{
		if (bAppendComma)
		{
			Append(", ");
		}
		Append(szFlagName);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::CountNewLines(void) const
{
	return ::CountNewLines(mcText.GetData(), mcText.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
typename TEXT::Count CCharsBase<STRING, TEXT>::Occurrences(char c) const
{
	Count		i;
	char		cAt;
	Count		iCount;
	Count		uiLen;
	const char*	szText;

	szText = Text();
	uiLen = Length();
	iCount = 0;
	for (i = 0; i < uiLen; i++)
	{
		cAt = szText[i];
		if (cAt == c)
		{
			iCount ++;
		}
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::LowerCase(void)
{
	ToLower(mcText.GetData());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::UpperCase(void)
{
	ToUpper(mcText.GetData());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::ReplaceNonTabsWithSpace(void)
{
	Count	i;
	char	c;
	Count	uiLen;

	uiLen = Length();
	for (i = 0; i < uiLen; i++)
	{
		c = mcText.GetValue(i);
		if (c != '\t')
		{
			mcText.SetValue(i, ' ');
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::PassifyNewlines(void)
{
	lsize	iNewLen;

	//::PassifyNewlines counts with lsize whatever the array's size type.
	iNewLen = ::PassifyNewlines(mcText.GetData());
	if (iNewLen != MAX_LSIZE)
	{
		mcText.Resize((Count)iNewLen + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::MakeCPlusPlus(void)
{
	Count	iIndex;
	bool	bStartOfLine;
	char	c;
	char	szEscaped[5];

	bStartOfLine = true;
	iIndex = 0;
	for (;;)
	{
		if (bStartOfLine)
		{
			Insert(iIndex, '"');
			iIndex++;
			bStartOfLine = false;
		}

		if (iIndex >= Length())
		{
			Insert(iIndex, '"');
			break;
		}
		c = GetChar(iIndex);
		if (c == '\n')
		{
			Insert(iIndex, "\\n\"");
			iIndex += 4;
			bStartOfLine = true;
			if (iIndex >= Length())
			{
				RemoveCharacter(iIndex - 1);
				break;
			}
		}
		else if ((c == '"') || (c == '\\') || (c == '\t') || (c == '\r'))
		{
			RemoveCharacter(iIndex);
			Insert(iIndex, GetEscapeString(c, szEscaped));
			iIndex += 2;
		}
		else if (((uint8)c < 32) || (c == 127))
		{
			//Three octal digits: a digit after them is a character of its own.
			szEscaped[0] = '\\';
			szEscaped[1] = '0' + ((uint8)c >> 6);
			szEscaped[2] = '0' + (((uint8)c >> 3) & 7);
			szEscaped[3] = '0' + (c & 7);
			szEscaped[4] = '\0';
			RemoveCharacter(iIndex);
			Insert(iIndex, szEscaped);
			iIndex += 4;
		}
		else
		{
			iIndex++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::WriteString(CFileWriter* pcWriter)
{
	TEXT	c;
	STRING	szOwn;
	bool	bResult;

	if (IsFakeEmpty())
	{
		c.Fake(NULL, 0);
		return c.Write(pcWriter);
	}
	if (mcText.IsMalloc(&gcNullAllocator))
	{
		//Borrowed: its array's mallocator couldn't allocate what is read, and it may have no zero.
		szOwn.Init((STRING*)this);
		bResult = (szOwn.Length() == Length()) && szOwn.WriteString(pcWriter);
		szOwn.Kill();
		return bResult;
	}
	return mcText.Write(pcWriter);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::ReadString(CFileReader* pcReader)
{
	bool	bResult;

	bResult = mcText.Read(pcReader);
	if (bResult)
	{
		//A text must end: everything that reads it looks for the zero.
		if ((mcText.NumElements() != 0) && (*mcText.Tail() != '\0'))
		{
			mcText.Kill();
			return false;
		}
		if (mcText.NumElements() == 0)
		{
			mcText.Kill();
			InitEmpty();
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::ReadChars(CFileReader* pcReader)
{
	Count	iLength;

	if (!pcReader->ReadStringLength(&iLength))
	{
		return false;
	}

	if (iLength == 0)
	{
		Init();
		return true;
	}

	//The length is the file's, and counts the zero at the text's end, which must be there.
	mcText.Init();
	if (!mcText.ReadElements(pcReader, iLength) || (*mcText.Tail() != '\0'))
	{
		mcText.Kill();
		return false;
	}
	if (iLength == 1)
	{
		mcText.Kill();
		InitEmpty();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::CleanIfEmpty(void)
{
	if (mcText.NumElements() <= 1)
	{
		if (!IsFakeEmpty())
		{
			SetEmpty();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::InitEmpty(void)
{
	mcText.Fake(gszEmptyString, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::IsFakeEmpty(void) const
{
	return mcText.GetData() == gszEmptyString;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the string keeps its array (and so its allocator) when it is emptied: it does when its memory is not the
// system allocator's (see Init(CMallocator*)).
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
bool CCharsBase<STRING, TEXT>::KeepsArray(void) const
{
	return !mcText.IsMalloc(&gcSystemAllocator) && !mcText.IsMalloc(&gcNullAllocator);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Unfake(void)
{
	mcText.Init();
	mcText.Add('\0');
	KeepText();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::UnfakeIfFakeEmpty(void)
{
	if (IsFakeEmpty())
	{
		Unfake();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
char* CCharsBase<STRING, TEXT>::CopyIntoBuffer(char* szDest, Count iDestLength) const
{
	Count	iLength;

	if (iDestLength == TEXT::SizePolicy::NotFound)
	{
		TEXT::SizePolicy::Copy(szDest, Text(), Length() + 1);
		return szDest;
	}
	else if (iDestLength == 0)
	{
		return szDest;
	}
	else
	{
		iLength = Length();
		if (iLength < iDestLength)
		{
			TEXT::SizePolicy::Copy(szDest, Text(), iLength + 1);
		}
		else
		{
			TEXT::SizePolicy::Copy(szDest, Text(), iDestLength - 1);
			szDest[iDestLength - 1] = '\0';
		}
		return szDest;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Dump(void) const
{
	STRING	szString;
	Count	i;
	Count	uiLen;

	uiLen = Length();
	if (uiLen <= 10000)
	{
		if (uiLen != 0)
		{
			EngineOutput(Text());
		}
		return;
	}

	for (i = 0; i < uiLen - 10000; i += 10000)
	{
		szString.Init(Text(), i, i + 10000);
		EngineOutput(szString.Text());
		szString.Kill();
	}

	szString.Init(Text(), i, uiLen);
	EngineOutput(szString.Text());
	szString.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class STRING, class TEXT>
void CCharsBase<STRING, TEXT>::Dump(const char* szString)
{
	EngineOutput(szString);
}


//The only instances: Chars.h declares them extern.
template class CCharsBase<CChars, CArrayChar>;
template class CCharsBase<CLargeChars, CArrayLargeChar>;


//////////////////////////////////////////////////////////////////////////
//
// A large string appends a natural one.
//
//////////////////////////////////////////////////////////////////////////
CLargeChars* CLargeChars::Append(CChars szString)
{
	Append(szString.Text());
	return this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CLargeChars* CLargeChars::Append(CChars* psz)
{
	Append(psz->Text());
	return this;
}
