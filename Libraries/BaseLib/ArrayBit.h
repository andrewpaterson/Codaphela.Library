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
#ifndef __ARRAY_BIT_H__
#define __ARRAY_BIT_H__
#include "ChunkFile.h"
#include "Malloc.h"
#include "Chars.h"


//An array of bits, 96 held in the object, with scans for set and clear bits.
class CArrayBit : public CMalloc
{
protected:
	lsize	miNumBits;

	union
	{
		struct SLarge
		{
			void*	mpvData;
		} aLarge;

		struct SSmall
		{
			uint32	ui[3];
		} aSmall;
	} u;

public:
	void	Init(void);
	void	Init(CMallocator* pcMalloc);
	void	Kill(void);
	void	Zero(void);
	void	ReInit(void);
	bool	GrowBy(lsize iNumBits);
	bool	GrowTo(lsize iNumBits);

	bool	Get(lsize iBit);  //return 0 or not 0 (not necessarily 1).
	void	Get(void* pvDest, lsize iDestOffset, lsize iOffset, lsize iNumBits);

	bool	Add(bool bBit);
	//noinspection DataClump: bits are named by where they are and how many, as memcpy's bytes are.
	bool	Add(void* pvSource, lsize iSourceOffset, lsize iNumBits);

	void	Set(lsize iBit, bool bBit);  //bBit can only take 1 or 0.
	void	Set(lsize iOffset, void* pvSource, lsize iSourceOffset, lsize iNumBits);
	lsize	CountSet(void);
	lsize	CountClear(void);
	lsize	FindSet(lsize iStart);  //The first set bit at or after iStart, ARRAY_LARGE_ELEMENT_NOT_FOUND if there is none.
	lsize	FindClear(lsize iStart);

	bool	Read(CFileReader* pcFileReader, CLifeInit<CMallocator>* pcMallocLife = NULL);
	bool	Write(CFileWriter* pcFileWriter);

	lsize	NumElements(void) const;
	void*	GetData(void);
	lsize	ByteSize(lsize iNumBits);

	bool	IsLarge(void) const;

	void	Print(CChars* psz);
	void	Dump(void);
};


#endif // __ARRAY_BIT_H__

