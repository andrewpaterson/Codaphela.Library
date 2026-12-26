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
#include "ArrayElementNotFound.h"
#include "ArrayBlock.h"
#include "IntegerHelper.h"
#include "GlobalMemory.h"
#include "ArrayBit.h"
#include "Chars.h"


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Init(void)
{
	Init(&gcSystemAllocator);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Init(CMallocator* pcMalloc)
{
	CMalloc::Init(pcMalloc);
	miNumBits = 0;
	u.aSmall.ui[0] = 0;
	u.aSmall.ui[1] = 0;
	u.aSmall.ui[2] = 0;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Kill(void)
{
	if (IsLarge())
	{
		Free(u.aLarge.mpvData);
	}
	miNumBits = 0;
	CMalloc::Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Zero(void)
{
	lsize	iAllocatedBytes;

	iAllocatedBytes = ByteSize(miNumBits);
	memset(GetData(), 0, iAllocatedBytes);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::ReInit(void)
{
	CMallocator* pcMalloc;

	pcMalloc = mpcMalloc;

	Kill();
	Init(pcMalloc);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::GrowBy(lsize iNumBits)
{
	lsize	uiOldByteSize;
	lsize	uiNewByteSize;
	lsize	uiTransitionSize;
	void*	pvData;

	uiOldByteSize = ByteSize(miNumBits);
	uiNewByteSize = ByteSize(miNumBits + iNumBits);

	uiTransitionSize = sizeof(uint32) * 3;
	if ((uiNewByteSize <= uiTransitionSize) || (uiOldByteSize == uiNewByteSize))
	{
		miNumBits += iNumBits;
		return true;
	}

	if ((uiOldByteSize <= uiTransitionSize) && (uiNewByteSize > uiTransitionSize))
	{
		pvData = Malloc(uiNewByteSize);
		if (pvData)
		{
			memcpy(pvData, GetData(), uiOldByteSize);
		}
	}
	else
	{
		pvData = Realloc(u.aLarge.mpvData, uiNewByteSize);
	}
	if (pvData == NULL)
	{
		return false;
	}
	u.aLarge.mpvData = pvData;
	miNumBits += iNumBits;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::GrowTo(lsize iNumBits)
{
	lsize	uiSize;
	lsize	uiDiff;

	uiSize = NumElements();
	if (iNumBits <= uiSize)
	{
		return true;
	}

	uiDiff = iNumBits - uiSize;
	return GrowBy(uiDiff);
}


//////////////////////////////////////////////////////////////////////////
//
// A bit past the end is false.
//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::Get(lsize iBit)
{
	if (iBit >= miNumBits)
	{
		return false;
	}
	return GetBitLarge(iBit, GetData());
}


//////////////////////////////////////////////////////////////////////////
//
// A bit past the end isn't set.  Up to 96 bits are kept in the array
// itself (u.aSmall); checking the bit is in the array also shows the
// compiler that a bit set there is in those 12 bytes.
//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Set(lsize iBit, bool bBit)
{
	if (iBit >= miNumBits)
	{
		return;
	}
	SetBitLarge(iBit, GetData(), bBit);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::Add(bool bBit)
{
	if (!GrowBy(1))
	{
		return false;
	}
	Set(miNumBits - 1, bBit);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Get(void* pvDest, lsize iDestOffset, lsize iOffset, lsize iNumBits)
{
	CopyBits(pvDest, iDestOffset, GetData(), iOffset, iNumBits, 1);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Set(lsize iOffset, void* pvSource, lsize iSourceOffset, lsize iNumBits)
{
	CopyBits(GetData(), iOffset, pvSource, iSourceOffset, iNumBits, 0);
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::Add(void* pvSource, lsize iSourceOffset, lsize iNumBits)
{
	lsize		iOldNumBits;

	iOldNumBits = miNumBits;
	if (!GrowBy(iNumBits))
	{
		return false;
	}
	Set(iOldNumBits, pvSource, iSourceOffset, iNumBits);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife)
{
	//Do not call .Init() before Read().

	lsize			iNumBits;
	lsize			uiRead;
	lsize			uiNum;
	CMallocator*	pcMalloc;

	pcMalloc = ReadMallocator(pcFileReader, pcMallocLife);
	if (pcMalloc == NULL)
	{
		return MallocLifeFailed(pcMallocLife);
	}

	Init(pcMalloc);
	//The count is the file's: near the largest an lsize holds, ByteSize's rounding up would wrap round to 0.
	if (!pcFileReader->ReadSize(&iNumBits) || (iNumBits > MAX_LSIZE - 7))
	{
		Kill();
		return MallocLifeFailed(pcMallocLife);
	}

	//The array grows as it is read, to no more than twice what has been: the count may be damaged.
	for (uiRead = 0; uiRead < iNumBits; uiRead += uiNum)
	{
		uiNum = (uiRead > ARRAY_READ_BYTES * 8) ? uiRead : ARRAY_READ_BYTES * 8;
		if (uiNum > iNumBits - uiRead)
		{
			uiNum = iNumBits - uiRead;
		}

		//An array that can't be read holds nothing: its caller, which mustn't Init it, can't know to Kill it.
		if (!GrowBy(uiNum) || !pcFileReader->ReadBits((uint8*)GetData() + uiRead / 8, ByteSize(uiNum)))
		{
			Kill();
			return MallocLifeFailed(pcMallocLife);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::Write(CFileWriter* pcFileWriter)
{
	bool	bResult;

	bResult = WriteMallocator(pcFileWriter, mpcMalloc);
	if (!bResult)
	{
		return false;
	}

	bResult = pcFileWriter->WriteSize(miNumBits);
	if (!bResult)
	{
		return false;
	}

	return pcFileWriter->WriteBits(GetData(), ByteSize(miNumBits));
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBit::NumElements(void) const
{
	return miNumBits;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
bool CArrayBit::IsLarge(void) const
{
	return miNumBits > sizeof(uint32)*3*8;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void* CArrayBit::GetData(void)
{
	if (IsLarge())
	{
		return u.aLarge.mpvData;
	}
	else
	{
		return u.aSmall.ui;
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBit::ByteSize(lsize iNumBits)
{
	return (iNumBits + 7) / 8;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Print(CChars* psz)
{
	lsize	ui;
	lsize	uiNumElements;
	bool	bBit;

	uiNumElements = NumElements();
	if (uiNumElements != 0)
	{
		ui = uiNumElements;
		do
		{
			ui--;
			bBit = Get(ui);
			if (bBit)
			{
				psz->Append('1');
			}
			else
			{
				psz->Append('0');
			}
		}
		while (ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CArrayBit::Dump(void)
{
	CChars	sz;

	sz.Init();
	Print(&sz);
	sz.DumpKill();
}


//The bits CountSet counts at a time: a whole number of 32 bit words that a size counts (where size is 16 bits too).
#define ARRAY_BIT_COUNT_CHUNK	((lsize)32768)


//////////////////////////////////////////////////////////////////////////
//
// How many bits are 1.
//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBit::CountSet(void)
{
	uint8*	puiBits;
	lsize	uiDone;
	lsize	uiBits;
	lsize	uiCount;

	puiBits = (uint8*)GetData();
	uiCount = 0;
	for (uiDone = 0; uiDone < miNumBits; uiDone += uiBits)
	{
		uiBits = miNumBits - uiDone;
		if (uiBits > ARRAY_BIT_COUNT_CHUNK)
		{
			uiBits = ARRAY_BIT_COUNT_CHUNK;
		}
		uiCount += CountBits(&puiBits[uiDone / 8], (size)uiBits);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// How many bits are 0.
//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBit::CountClear(void)
{
	return miNumBits - CountSet();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBit::FindSet(lsize iStart)
{
	if (iStart >= miNumBits)
	{
		return ARRAY_LARGE_ELEMENT_NOT_FOUND;
	}
	return FindNextSetBitLarge(GetData(), miNumBits, iStart);
}


//////////////////////////////////////////////////////////////////////////
//
// The first clear bit at or after iStart, ARRAY_LARGE_ELEMENT_NOT_FOUND
// if there is none.
//
//////////////////////////////////////////////////////////////////////////
lsize CArrayBit::FindClear(lsize iStart)
{
	if (iStart >= miNumBits)
	{
		return ARRAY_LARGE_ELEMENT_NOT_FOUND;
	}
	return FindNextClearBitLarge(GetData(), miNumBits, iStart);
}
