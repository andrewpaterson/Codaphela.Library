/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "JedecFile.h"


#define JEDEC_MAX_FUSES		0x100000
#define JEDEC_FIELD_END		'*'
#define JEDEC_START			0x02  //The transmission starts and ends with these.
#define JEDEC_END			0x03


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJedecFile::Init(void) { mabFuses.Init(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CJedecFile::Kill(void) { mabFuses.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
// The number at szText in the base, at most uiLength characters.  Returns how
// many it took, none if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
static size ReadJedecNumber(const char* szText, size uiLength, uint32 uiBase, uint32* puiValue)
{
	size	i;
	size	uiDigit;

	*puiValue = 0;
	for (i = 0; i < uiLength; i++)
	{
		uiDigit = GetCharHex(szText[i]);
		if ((uiDigit == MAX_SIZE) || (uiDigit >= uiBase) || (*puiValue > 0x0fffffff))
		{
			break;
		}
		*puiValue = *puiValue * uiBase + (uint32)uiDigit;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The first field is the file's heading, whatever its text.  False if it isn't
// such a file, or its checksum isn't its fuses'.
//
//////////////////////////////////////////////////////////////////////////
bool CJedecFile::Read(const char* szText, size uiSize)
{
	size	uiStart;
	size	uiEnd;
	bool	bDefault;
	int64	iChecksum;
	bool	bHeading;

	mabFuses.ReInit();
	bDefault = false;
	iChecksum = -1;
	bHeading = true;
	uiStart = 0;
	for (uiEnd = 0; uiEnd < uiSize; uiEnd++)
	{
		if (szText[uiEnd] == JEDEC_END)
		{
			break;
		}
		if (szText[uiEnd] != JEDEC_FIELD_END)
		{
			continue;
		}
		if (!bHeading && !ReadField(&szText[uiStart], uiEnd - uiStart, &bDefault, &iChecksum))
		{
			return false;
		}
		bHeading = false;
		uiStart = uiEnd + 1;
	}
	if (NumFuses() == 0)
	{
		return gcLogger.Error2(__METHOD__, " A JEDEC file needs its number of fuses, a [QF] field.", NULL);
	}
	if ((iChecksum >= 0) && ((uint32)iChecksum != CalculateChecksum()))
	{
		return gcLogger.Error2(__METHOD__, " The JEDEC file's checksum isn't its fuses'.", NULL);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CJedecFile::ReadField(const char* szField, size uiLength, bool* pbDefault, int64* piChecksum)
{
	uint32	uiValue;
	size	i;

	while ((uiLength > 0) && ((*szField == ' ') || (*szField == '\t') || (*szField == '\r') || (*szField == '\n')))
	{
		szField++;
		uiLength--;
	}
	if ((uiLength >= 3) && (szField[0] == 'Q') && (szField[1] == 'F'))
	{
		if ((ReadJedecNumber(&szField[2], uiLength - 2, 10, &uiValue) == 0) || (uiValue == 0) || (uiValue > JEDEC_MAX_FUSES))
		{
			return gcLogger.Error2(__METHOD__, " A JEDEC file's number of fuses isn't one.", NULL);
		}
		mabFuses.GrowTo(uiValue);
	}
	else if ((uiLength >= 2) && (szField[0] == 'F'))
	{
		*pbDefault = (szField[1] == '1');
		for (i = 0; i < NumFuses(); i++)
		{
			mabFuses.Set(i, *pbDefault);
		}
	}
	else if ((uiLength >= 2) && (szField[0] == 'L'))
	{
		return ReadFuses(&szField[1], uiLength - 1);
	}
	else if ((uiLength >= 2) && (szField[0] == 'C'))
	{
		if (ReadJedecNumber(&szField[1], uiLength - 1, 16, &uiValue) == 0)
		{
			return gcLogger.Error2(__METHOD__, " A JEDEC file's checksum isn't a hexadecimal number.", NULL);
		}
		*piChecksum = uiValue;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An address, and then a 0 or 1 for each fuse from it up.
//
//////////////////////////////////////////////////////////////////////////
bool CJedecFile::ReadFuses(const char* szField, size uiLength)
{
	uint32	uiFuse;
	size	i;

	i = ReadJedecNumber(szField, uiLength, 10, &uiFuse);
	if (i == 0)
	{
		return gcLogger.Error2(__METHOD__, " A JEDEC file's fuses have no address.", NULL);
	}
	for (; i < uiLength; i++)
	{
		if ((szField[i] != '0') && (szField[i] != '1'))
		{
			continue;
		}
		if (uiFuse >= NumFuses())
		{
			return gcLogger.Error2(__METHOD__, " A JEDEC file has more fuses than its number of them.", NULL);
		}
		mabFuses.Set(uiFuse, szField[i] == '1');
		uiFuse++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The sum of the fuses' bytes, the first fuse each one's lowest bit, in 16
// bits.
//
//////////////////////////////////////////////////////////////////////////
uint32 CJedecFile::CalculateChecksum(void)
{
	size	i;
	uint32	uiSum;

	uiSum = 0;
	for (i = 0; i < NumFuses(); i++)
	{
		uiSum += mabFuses.Get(i) ? (1 << (i % 8)) : 0;
	}
	return uiSum & 0xffff;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CJedecFile::NumFuses(void) const { return (size)mabFuses.NumElements(); }
bool CJedecFile::GetFuse(size uiFuse) { return mabFuses.Get(uiFuse); }

