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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "UnmanagedField.h"
#include "Channel.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannel::Init(size iChannel, EPrimitiveType eType, bool bReverse)
{
	memset(this, 0, sizeof(CChannel));
	this->iChannel = iChannel;
	this->eType = eType;
	this->bReverse = bReverse;  //If type is bit'ty then reverse all bits otherwise reverse endianness.
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CChannel::Init(size iChannel, EPrimitiveType eType, size iByteSize, size iBitSize, size iByteOffset, size iBitOffset, bool bReverse)
{
	memset(this, 0, sizeof(CChannel));
	this->iChannel = iChannel;
	this->eType = eType;
	this->bReverse = bReverse;  //If type is bit'ty then reverse all bits otherwise reverse endianness.
	miByteSize = iByteSize;  //CHANNEL_NON_ALIGNED_BYTES if bits not a multiple of 8.
	miBitSize = iBitSize;
	miByteOffset = iByteOffset;  //CHANNEL_NON_ALIGNED_BYTES if not byte aligned.
	miBitOffset = iBitOffset;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CChannel::Is8BitAligned(void) const
{
	return ((miByteSize != CHANNEL_NON_ALIGNED_BYTES) && (miByteOffset != CHANNEL_NON_ALIGNED_BYTES));
}


//////////////////////////////////////////////////////////////////////////
//
// CHANNEL_FILE_SIZE bytes on every build: its sizes eight bytes each,
// where all ones is CHANNEL_NON_ALIGNED_BYTES, its type four, and the
// three bytes of padding a 64 bit build has after bReverse, zero.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: writing and reading a channel go the opposite ways, member by member.
bool CChannel::Save(CFileWriter* pcFile)
{
	uint8	auiPadding[3];

	memset(auiPadding, 0, sizeof(auiPadding));
	ReturnOnFalse(WriteUnmanagedElements(pcFile, &iChannel, sizeof(size), sizeof(uint64), UD_Size, 1));
	ReturnOnFalse(pcFile->WriteInt32((int32)eType));
	ReturnOnFalse(pcFile->WriteInt8((uint8)(bReverse ? 1 : 0)));
	ReturnOnFalse(pcFile->WriteData(auiPadding, sizeof(auiPadding)));
	ReturnOnFalse(WriteUnmanagedElements(pcFile, &miByteSize, sizeof(size), sizeof(uint64), UD_Size, 1));
	ReturnOnFalse(WriteUnmanagedElements(pcFile, &miBitSize, sizeof(size), sizeof(uint64), UD_Size, 1));
	ReturnOnFalse(WriteUnmanagedElements(pcFile, &miByteOffset, sizeof(size), sizeof(uint64), UD_Size, 1));
	return WriteUnmanagedElements(pcFile, &miBitOffset, sizeof(size), sizeof(uint64), UD_Size, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// False too if one of its sizes is too big for this build's.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: writing and reading a channel go the opposite ways, member by member.
bool CChannel::Load(CFileReader* pcFile)
{
	uint8	auiPadding[3];
	int32	iType;
	uint8	uiReverse;
	bool	bTooBig;

	memset(this, 0, sizeof(CChannel));
	ReturnOnFalse(ReadUnmanagedElements(pcFile, &iChannel, sizeof(size), sizeof(uint64), UD_Size, 1, &bTooBig));
	ReturnOnFalse(pcFile->ReadInt32(&iType));
	eType = (EPrimitiveType)iType;
	ReturnOnFalse(pcFile->ReadInt8(&uiReverse));
	bReverse = uiReverse != 0;
	ReturnOnFalse(pcFile->ReadData(auiPadding, sizeof(auiPadding)));
	ReturnOnFalse(ReadUnmanagedElements(pcFile, &miByteSize, sizeof(size), sizeof(uint64), UD_Size, 1, &bTooBig));
	ReturnOnFalse(ReadUnmanagedElements(pcFile, &miBitSize, sizeof(size), sizeof(uint64), UD_Size, 1, &bTooBig));
	ReturnOnFalse(ReadUnmanagedElements(pcFile, &miByteOffset, sizeof(size), sizeof(uint64), UD_Size, 1, &bTooBig));
	return ReadUnmanagedElements(pcFile, &miBitOffset, sizeof(size), sizeof(uint64), UD_Size, 1, &bTooBig);
}

