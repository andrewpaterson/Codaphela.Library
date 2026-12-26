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
#include "TextFile.h"
#include "IntelHex.h"


#define INTEL_HEX_DATA				0x00
#define INTEL_HEX_END				0x01
#define INTEL_HEX_SEGMENT_ADDRESS	0x02
#define INTEL_HEX_SEGMENT_START		0x03
#define INTEL_HEX_LINEAR_ADDRESS	0x04
#define INTEL_HEX_LINEAR_START		0x05

#define INTEL_HEX_WRITTEN_BYTES		32		//The most in a record WriteFile writes, which starts at a multiple of it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIntelHex::Init(void)
{
	macSegments.Init();
	mszError.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIntelHex::Kill(void)
{
	Clear();
	macSegments.Kill();
	mszError.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIntelHex::Clear(void)
{
	size	i;
	size	uiNumElements;

	uiNumElements = macSegments.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		macSegments.Get(i)->cBytes.Kill();
	}
	macSegments.Kill();
	macSegments.Init();
	mszError.Kill();
	mszError.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::Read(const char* szFilename)
{
	CTextFile	cFile;
	bool		bResult;

	cFile.Init();
	if (!cFile.Read(szFilename))
	{
		cFile.Kill();
		Clear();
		mszError.Append("Could not read ")->Append(szFilename);
		return false;
	}
	bResult = Parse(cFile.Text());
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the bytes with those of szText, one record a line.  Blank lines
// and the line ends of any platform are allowed.
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::Parse(const char* szText)
{
	const char*	szLine;
	size		uiLength;
	uint32		uiLine;
	uint32		uiBase;
	bool		bEnd;

	Clear();
	uiBase = 0;
	bEnd = false;
	uiLine = 1;
	szLine = szText;
	while (*szLine)
	{
		uiLength = 0;
		while ((szLine[uiLength] != '\0') && (szLine[uiLength] != '\n') && (szLine[uiLength] != '\r'))
		{
			uiLength++;
		}
		while ((uiLength > 0) && ((szLine[uiLength - 1] == ' ') || (szLine[uiLength - 1] == '\t')))
		{
			uiLength--;
		}
		if (uiLength != 0)
		{
			if (bEnd)
			{
				return Error(uiLine, "Record after the end of file record");
			}
			if (!ParseRecord(szLine, uiLength, uiLine, &uiBase, &bEnd))
			{
				return false;
			}
		}

		while ((*szLine != '\0') && (*szLine != '\n') && (*szLine != '\r'))
		{
			szLine++;
		}
		if ((szLine[0] == '\r') && (szLine[1] == '\n'))
		{
			szLine++;
		}
		if (*szLine)
		{
			szLine++;
		}
		uiLine++;
	}
	if (!bEnd)
	{
		return Error(uiLine, "No end of file record");
	}
	return Join();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int IntelHexDigit(char c)
{
	//noinspection DuplicatedCode: Libc65's scanf has its own, as the C library can't call BaseLib.
	if ((c >= '0') && (c <= '9'))
	{
		return c - '0';
	}
	if ((c >= 'A') && (c <= 'F'))
	{
		return c - 'A' + 10;
	}
	if ((c >= 'a') && (c <= 'f'))
	{
		return c - 'a' + 10;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// :LLAAAATTDD...CC
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::ParseRecord(const char* szLine, size uiLength, uint32 uiLine, uint32* puiBase, bool* pbEnd)
{
	uint8		auiBytes[260];
	size		uiBytes;
	size		i;
	int			iHigh;
	int			iLow;
	uint8		uiSum;
	uint8		uiCount;
	uint32		uiOffset;
	uint8		uiType;
	uint64		ulliAddress;

	if (szLine[0] != ':')
	{
		return Error(uiLine, "A record must start with ':'");
	}
	if (((uiLength - 1) % 2 != 0) || (uiLength < 11) || (uiLength > 1 + 2 * 260))
	{
		return Error(uiLine, "Bad record length");
	}
	uiBytes = (uiLength - 1) / 2;
	uiSum = 0;
	for (i = 0; i < uiBytes; i++)
	{
		iHigh = IntelHexDigit(szLine[1 + 2 * i]);
		iLow = IntelHexDigit(szLine[2 + 2 * i]);
		if ((iHigh < 0) || (iLow < 0))
		{
			return Error(uiLine, "Bad hex digit");
		}
		auiBytes[i] = (uint8)((iHigh << 4) | iLow);
		uiSum += auiBytes[i];
	}
	uiCount = auiBytes[0];
	if (uiBytes != (size)uiCount + 5)
	{
		return Error(uiLine, "Byte count does not match the record");
	}
	if (uiSum != 0)
	{
		return Error(uiLine, "Bad checksum");
	}

	uiOffset = ((uint32)auiBytes[1] << 8) | auiBytes[2];
	uiType = auiBytes[3];
	switch (uiType)
	{
	case INTEL_HEX_DATA:
		ulliAddress = (uint64)*puiBase + uiOffset;
		if (ulliAddress + uiCount > 0x100000000ULL)
		{
			return Error(uiLine, "Data past the end of a 32 bit address");
		}
		if (!Write((uint32)ulliAddress, &auiBytes[4], uiCount))
		{
			return Error(uiLine, "There is no memory for the data");
		}
		return true;

	case INTEL_HEX_END:
		*pbEnd = true;
		return true;

	case INTEL_HEX_SEGMENT_ADDRESS:
	case INTEL_HEX_LINEAR_ADDRESS:
		if (uiCount != 2)
		{
			return Error(uiLine, "An address record must have 2 bytes");
		}
		*puiBase = (((uint32)auiBytes[4] << 8) | auiBytes[5]) << ((uiType == INTEL_HEX_SEGMENT_ADDRESS) ? 4 : 16);
		return true;

	case INTEL_HEX_SEGMENT_START:
	case INTEL_HEX_LINEAR_START:
		return true;

	default:
		return Error(uiLine, "Unknown record type");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Records usually follow each other, so a record that starts where the last
// segment ends is added to it.
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::Write(uint32 uiAddress, uint8* puiBytes, size uiLength)
{
	SIntelHexSegment*	psSegment;
	lsize				uiOld;

	if (uiLength == 0)
	{
		return true;
	}
	psSegment = macSegments.Tail();
	if ((psSegment == NULL) || ((uint64)psSegment->uiAddress + psSegment->cBytes.NumElements() != uiAddress))
	{
		psSegment = macSegments.Add();
		if (psSegment == NULL)
		{
			return false;
		}
		psSegment->uiAddress = uiAddress;
		psSegment->cBytes.Init();
	}
	uiOld = psSegment->cBytes.NumElements();
	psSegment->cBytes.Resize(uiOld + uiLength);
	if (psSegment->cBytes.NumElements() != uiOld + uiLength)
	{
		return false;
	}
	memcpy(psSegment->cBytes.Get(uiOld), puiBytes, uiLength);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareIntelHexSegment(const void* pvLeft, const void* pvRight)
{
	SIntelHexSegment*	psLeft;
	SIntelHexSegment*	psRight;

	psLeft = (SIntelHexSegment*)pvLeft;
	psRight = (SIntelHexSegment*)pvRight;
	if (psLeft->uiAddress < psRight->uiAddress)
	{
		return -1;
	}
	if (psLeft->uiAddress > psRight->uiAddress)
	{
		return 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Sorts the segments by address and joins those that touch.
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::Join(void)
{
	size				i;
	SIntelHexSegment*	psLast;
	SIntelHexSegment*	psSegment;
	uint64				ulliLastEnd;
	uint32				uiAddress;

	macSegments.QuickSort(CompareIntelHexSegment);
	i = 1;
	while (i < macSegments.NumElements())
	{
		psLast = macSegments.Get(i - 1);
		psSegment = macSegments.Get(i);
		ulliLastEnd = (uint64)psLast->uiAddress + psLast->cBytes.NumElements();
		if (ulliLastEnd > psSegment->uiAddress)
		{
			uiAddress = psSegment->uiAddress;
			Clear();
			mszError.Append("Address ")->AppendHexHiLo(&uiAddress, 4)->Append(" is given more than once");
			return false;
		}
		if (ulliLastEnd == psSegment->uiAddress)
		{
			if (psLast->cBytes.InsertArrayAfterEnd(&psSegment->cBytes) == NULL)
			{
				uiAddress = psSegment->uiAddress;
				Clear();
				mszError.Append("There is no memory to join the data at ")->AppendHexHiLo(&uiAddress, 4);
				return false;
			}
			psSegment->cBytes.Kill();
			macSegments.RemoveAt(i, true);
		}
		else
		{
			i++;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::Error(uint32 uiLine, const char* szMessage)
{
	Clear();
	mszError.Append("Line ")->Append(uiLine)->Append(": ")->Append(szMessage);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIntelHex::GetError(void) const
{
	return mszError.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIntelHex::NumSegments(void) const
{
	return macSegments.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIntelHexSegment* CIntelHex::GetSegment(size uiIndex)
{
	return macSegments.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::IsEmpty(void) const
{
	return macSegments.NumElements() == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The lowest address with a byte (0 when there are none).
//
//////////////////////////////////////////////////////////////////////////
uint32 CIntelHex::GetLowAddress(void)
{
	if (macSegments.NumElements() == 0)
	{
		return 0;
	}
	return macSegments.Get(0)->uiAddress;
}


//////////////////////////////////////////////////////////////////////////
//
// The address after the highest byte (0 when there are none).
//
//////////////////////////////////////////////////////////////////////////
uint64 CIntelHex::GetEndAddress(void)
{
	SIntelHexSegment*	psSegment;

	psSegment = macSegments.Tail();
	if (psSegment == NULL)
	{
		return 0;
	}
	return (uint64)psSegment->uiAddress + psSegment->cBytes.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::Get(uint32 uiAddress, uint8* puiByte)
{
	size				i;
	SIntelHexSegment*	psSegment;
	size				uiNumElements;

	uiNumElements = macSegments.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psSegment = macSegments.Get(i);
		if ((uiAddress >= psSegment->uiAddress) && ((uint64)uiAddress < (uint64)psSegment->uiAddress + psSegment->cBytes.NumElements()))
		{
			*puiByte = psSegment->cBytes.GetValue(uiAddress - psSegment->uiAddress);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The uiLength bytes from uiAddress, with uiFill where the file has none.
//
//////////////////////////////////////////////////////////////////////////
void CIntelHex::Fill(uint32 uiAddress, uint32 uiLength, uint8 uiFill, uint8* puiDest)
{
	size				i;
	SIntelHexSegment*	psSegment;
	uint64				ulliStart;
	uint64				ulliEnd;
	uint64				ulliSegmentEnd;
	size				uiNumElements;

	memset(puiDest, uiFill, uiLength);
	ulliEnd = (uint64)uiAddress + uiLength;
	uiNumElements = macSegments.NumElements();
	for (i = 0; i < uiNumElements; i++)
	{
		psSegment = macSegments.Get(i);
		ulliSegmentEnd = (uint64)psSegment->uiAddress + psSegment->cBytes.NumElements();
		ulliStart = (psSegment->uiAddress > uiAddress) ? psSegment->uiAddress : uiAddress;
		if (ulliSegmentEnd > ulliEnd)
		{
			ulliSegmentEnd = ulliEnd;
		}
		if (ulliStart < ulliSegmentEnd)
		{
			memcpy(&puiDest[ulliStart - uiAddress], psSegment->cBytes.Get((lsize)(ulliStart - psSegment->uiAddress)), (lsize)(ulliSegmentEnd - ulliStart));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A record of uiLength bytes, at the low 16 bits of uiAddress.
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::AppendRecord(CLargeChars* pszDest, uint8 uiType, uint32 uiAddress, const uint8* puiBytes, uint32 uiLength)
{
	uint8	uiSum;
	uint32	i;
	lsize	uiOld;

	uiOld = pszDest->Length();
	pszDest->Append(':');
	pszDest->AppendHex(uiLength, 2);
	pszDest->AppendHex(uiAddress & 0xFFFF, 4);
	pszDest->AppendHex(uiType, 2);
	uiSum = (uint8)(uiLength + (uiAddress >> 8) + uiAddress + uiType);
	for (i = 0; i < uiLength; i++)
	{
		pszDest->AppendHex(puiBytes[i], 2);
		uiSum = (uint8)(uiSum + puiBytes[i]);
	}
	pszDest->AppendHex((uint8)(0 - uiSum), 2);
	pszDest->Append('\n');

	//The colon, the count, the address, the type, the checksum and the line's end are 12 characters.
	return pszDest->Length() == uiOld + 12 + 2 * (lsize)uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// The uiLength bytes at puiBytes as a file of them from uiAddress.  Where
// they are all uiFill (an erased ROM's 0xFF) they are left out, a record's
// worth at a time.
//
//////////////////////////////////////////////////////////////////////////
bool CIntelHex::WriteFile(const char* szFilename, uint32 uiAddress, const uint8* puiBytes, uint32 uiLength, uint8 uiFill)
{
	CLargeChars	szText;
	CTextFile	cFile;
	uint8		auiBank[2];
	uint32		uiBank;
	uint32		uiCount;
	uint32		uiDone;
	uint32		i;
	bool		bResult;

	szText.Init();
	bResult = true;
	uiBank = 0;
	for (uiDone = 0; uiDone < uiLength; uiDone += uiCount)
	{
		uiCount = INTEL_HEX_WRITTEN_BYTES - (uiAddress + uiDone) % INTEL_HEX_WRITTEN_BYTES;
		if (uiCount > uiLength - uiDone)
		{
			uiCount = uiLength - uiDone;
		}
		for (i = 0; (i < uiCount) && (puiBytes[uiDone + i] == uiFill); i++)
		{
		}
		if (i == uiCount)
		{
			continue;
		}
		if ((uiAddress + uiDone) >> 16 != uiBank)
		{
			uiBank = (uiAddress + uiDone) >> 16;
			auiBank[0] = (uint8)(uiBank >> 8);
			auiBank[1] = (uint8)uiBank;
			bResult &= AppendRecord(&szText, INTEL_HEX_LINEAR_ADDRESS, 0, auiBank, 2);
		}
		bResult &= AppendRecord(&szText, INTEL_HEX_DATA, uiAddress + uiDone, &puiBytes[uiDone], uiCount);
	}
	bResult &= AppendRecord(&szText, INTEL_HEX_END, 0, NULL, 0);
	if (!bResult)
	{
		szText.Kill();
		return false;
	}

	cFile.Init(szText.Text());
	bResult = (cFile.Length() == szText.Length()) && cFile.Write(szFilename);
	cFile.Kill();
	szText.Kill();
	return bResult;
}
