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
#ifndef __BIT_READER_H__
#define __BIT_READER_H__


//The most bits one ReadBits can read: up to seven are left from the byte before, and they share a uint32.
#define BIT_READER_MAX_BITS		24
#include "BaseLib/FileReader.h"
#include "BaseLib/FileBasic.h"


//The bytes a reader of a file that can seek reads from it at once.
#define BIT_READER_BUFFER_SIZE	256


//Reads bits least significant first, as deflate packs them.  Given a CFileReader, bytes are only read from the file
//as they are needed, so after AlignToByte the file is positioned at the next whole byte.  Given a CFileBasic, which
//can seek, it reads the file a buffer at a time (a read a byte is slow), so the file is ahead of the reader until
//GiveBack puts it at the byte after the last one used: bytes between the bits are then read with ReadBytes, not from
//the file.
class CBitReader
{
protected:
	CFileReader*	mpcFile;
	CFileBasic*		mpcSeekable;
	uint32			muiBits;
	int				miNumBits;
	size			muiBufferPos;
	size			muiBufferUsed;
	uint8			mauiBuffer[BIT_READER_BUFFER_SIZE];

public:
	void	Init(CFileReader* pcFile);
	void	Init(CFileBasic* pcFile);
	void	Kill(void);

	bool	ReadBytes(void* pvDest, lsize uiLength);
	void	GiveBack(void);

	bool	ReadBits(int iCount, uint32* puiValue);
	bool	ReadBit(uint32* puiValue);
	void	AlignToByte(void);

	bool	FillByte(void);
	uint32	GetBits(void) const;
	int		NumBits(void) const;
	void	SkipBits(int iCount);

protected:
	bool	ReadByte(uint8* puiByte);
	bool	FillBuffer(void);
};


#endif // __BIT_READER_H__
