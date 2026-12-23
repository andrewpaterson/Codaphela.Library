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
#ifndef __SCRATCH_PAD_H__
#define __SCRATCH_PAD_H__
#include "MemoryStackExtended.h"


#ifdef __W65C816__
#define SCRATCH_PAD_CHUNK_SIZE		(32 KB)		//Each chunk is allocated whole; the W65C816 has 16MB in all.
#define SCRATCH_PAD_MAX_CHUNK_SIZE	(1 MB)		//The largest read from a file: a damaged one would ask for more than there is.
#else
#define SCRATCH_PAD_CHUNK_SIZE		(6 MB)
#define SCRATCH_PAD_MAX_CHUNK_SIZE	(64 MB)
#endif // __W65C816__


//The header before each piece of a scratch pad: its size and whether it is used.
struct SSPNode
{
public:
	lsize			iSize;
	bool			bUsed;
};


//A scratch pad's settings as a file holds them: its chunk size.
struct SScratchPadParams
{
	int32	iChunkSize;	//Written to files: four bytes everywhere.
};


//Scratch memory for one pass: pieces added in turn and all given back together.
//Facility: Memory kept from use to use
class CScratchPad
{
protected:
	CMemoryStackExtended	mcScratchPad;
	lsize					miSourceChunkSize;

public:
	void	Init(void);
	void	Init(lsize uiChunkSize);
	void	Kill(void);

	void*	Add(lsize uiSize);
	void	Reset(void);
	void	Recycle(lsize uiMaxKept);

	lsize	GetMemorySize(void);
	lsize	GetUsedSize(void);

	void	GetParams(SScratchPadParams* psParams);
};


#endif // __SCRATCH_PAD_H__

