/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "BitReader.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBitReader::Init(CFileReader* pcFile)
{
	mpcFile = pcFile;
	mpcSeekable = NULL;
	muiBits = 0;
	miNumBits = 0;
	muiBufferPos = 0;
	muiBufferUsed = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A file that can seek is read a buffer at a time.
//
//////////////////////////////////////////////////////////////////////////
void CBitReader::Init(CFileBasic* pcFile)
{
	Init((CFileReader*)pcFile);
	mpcSeekable = pcFile;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBitReader::Kill(void)
{
	GiveBack();
	mpcFile = NULL;
	mpcSeekable = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The next byte, from the buffer when the file is read through one.
// Returns false if the file ends.
//
//////////////////////////////////////////////////////////////////////////
bool CBitReader::ReadByte(uint8* puiByte)
{
	if (muiBufferPos < muiBufferUsed)
	{
		*puiByte = mauiBuffer[muiBufferPos];
		muiBufferPos++;
		return true;
	}
	if (mpcSeekable == NULL)
	{
		return mpcFile->ReadInt8(puiByte);
	}
	if (!FillBuffer())
	{
		return false;
	}
	*puiByte = mauiBuffer[0];
	muiBufferPos = 1;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the file's next bytes, as many as there are up to a buffer of
// them.  Returns false if there are none.
//
//////////////////////////////////////////////////////////////////////////
bool CBitReader::FillBuffer(void)
{
	muiBufferPos = 0;
	muiBufferUsed = (size)mpcSeekable->Read(mauiBuffer, 1, BIT_READER_BUFFER_SIZE);
	return muiBufferUsed != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whole bytes, for after AlignToByte: those the reader has read ahead and
// then the file's.  Returns false if the file ends first.
//
//////////////////////////////////////////////////////////////////////////
bool CBitReader::ReadBytes(void* pvDest, lsize uiLength)
{
	size	uiBuffered;

	uiBuffered = muiBufferUsed - muiBufferPos;
	if ((lsize)uiBuffered > uiLength)
	{
		uiBuffered = (size)uiLength;
	}
	if (uiBuffered != 0)
	{
		memcpy(pvDest, &mauiBuffer[muiBufferPos], uiBuffered);
		muiBufferPos += uiBuffered;
		uiLength -= uiBuffered;
		pvDest = (uint8*)pvDest + uiBuffered;
	}
	if (uiLength == 0)
	{
		return true;
	}
	return mpcFile->ReadData(pvDest, uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the file at the byte after the last one the reader used: what it
// read ahead is read again by whoever reads the file next.
//
//////////////////////////////////////////////////////////////////////////
void CBitReader::GiveBack(void)
{
	if ((mpcSeekable != NULL) && (muiBufferPos < muiBufferUsed))
	{
		mpcSeekable->Seek(-(filePos)(muiBufferUsed - muiBufferPos), EFSO_CURRENT);
	}
	muiBufferPos = 0;
	muiBufferUsed = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads up to 24 bits.  The first bit read is the least significant bit
// of the value.  Returns false if the file ends first.
//
//////////////////////////////////////////////////////////////////////////
bool CBitReader::ReadBits(int iCount, uint32* puiValue)
{
	uint8	uiByte;

	if ((iCount < 0) || (iCount > BIT_READER_MAX_BITS))
	{
		return gcLogger.Error2(__METHOD__, " Can't read [", IntToString(iCount), "] bits at once (at most 24).", NULL);
	}

	while (miNumBits < iCount)
	{
		if (!ReadByte(&uiByte))
		{
			return false;
		}
		muiBits |= (uint32)uiByte << miNumBits;
		miNumBits += 8;
	}

	*puiValue = muiBits & ((1u << iCount) - 1);
	muiBits >>= iCount;
	miNumBits -= iCount;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBitReader::ReadBit(uint32* puiValue)
{
	uint8	uiByte;

	if (miNumBits == 0)
	{
		if (!ReadByte(&uiByte))
		{
			return false;
		}
		muiBits = uiByte;
		miNumBits = 8;
	}

	*puiValue = muiBits & 1;
	muiBits >>= 1;
	miNumBits--;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Discards the rest of the current byte.  Fewer than 8 bits are ever
// buffered so the reader is then at the next byte.
//
//////////////////////////////////////////////////////////////////////////
void CBitReader::AlignToByte(void)
{
	muiBits = 0;
	miNumBits = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the next byte above the bits already buffered, for when a caller
// needs to look at more bits than NumBits.  Returns false if the file
// ends.
//
//////////////////////////////////////////////////////////////////////////
bool CBitReader::FillByte(void)
{
	uint8	uiByte;

	if (!ReadByte(&uiByte))
	{
		return false;
	}
	muiBits |= (uint32)uiByte << miNumBits;
	miNumBits += 8;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The buffered bits, the next to be read least significant.  Bits above
// NumBits are zero.
//
//////////////////////////////////////////////////////////////////////////
uint32 CBitReader::GetBits(void) const
{
	return muiBits;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CBitReader::NumBits(void) const
{
	return miNumBits;
}


//////////////////////////////////////////////////////////////////////////
//
// Discards iCount buffered bits.  There must be at least that many.
//
//////////////////////////////////////////////////////////////////////////
void CBitReader::SkipBits(int iCount)
{
	muiBits >>= iCount;
	miNumBits -= iCount;
}
