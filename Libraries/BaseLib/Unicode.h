#ifndef __UNICODE_H__
#define __UNICODE_H__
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
#include "PrimitiveTypes.h"
#include "Killable.h"


#define UNICODE_ZWJ 0x200D

#define UNICODE_LINE_FEED	((uint16)'\n')
#define UNICODE_CARRIAGE_RETURN	((uint16)'\r')
#define UNICODE_SPACE	((uint16)' ')

//What is returned in place of a code point or a length: halves of a surrogate pair, which no text's code points are.
#define UNICODE_ERROR		0xDFFF
#define UNICODE_TOO_SMALL	0xDFFE



#define UTF8_BOM				0xBFBBEF
#define UTF8_BOM_MASK			0xFFFFFF

#define UTF16_BIG_ENDIAN_BOM    0xFFFE
#define UTF16_LITTLE_ENDIAN_BOM 0xFEFF
#define UTF16_BOM_MASK			0xFFFF


enum EUnicodeEncoding
{
	UE_Unknown,
	UE_UTF8,
	UE_UTF8BOM,
	UE_UTF16LE,
	UE_UTF16BE,
	UE_Latin1,  //ISO 8859-1: each byte is the code point of the same value.  It has no byte order mark.
};


//The Unicode values and conversions the readers and the writer share.
class CUnicode : public CKillable
{
protected:
	uint16	muiError;
	uint16	muiTooSmall;

	uint16	muiZWJ;

public:
	void	Init(void);
	void	Kill(void) override;

	size	GetUnicodeCodePointLength(uint16 uiChar);
	size	GetUnicodeCodePointLength(uint32 uiChar);

	size	AppendCodePoint(uint16 uiCodePoint, size uiCodePointLength, uint8* puiBuffer, size uiBufferPos, size uiBufferLength);
	size	AppendCodePoint(uint32 uiCodePoint, size uiCodePointLength, uint8* puiBuffer, size uiBufferPos, size uiBufferLength);

	size	GetUTF16Length(uint32 uiCodePoint);
	uint16	GetUTF16ElementUint16(uint32 uiCodePoint);
	uint32	GetUTF16ElementUint32(uint32 uiCodePoint);

	size	GetUTF8Length(uint32 uiCodePoint);
	uint16	GetUTF8ElementUint16(uint32 uiCodePoint);
	uint32	GetUTF8ElementUint32(uint32 uiCodePoint);

	size	GetError(void) const;

	uint16	GetZWJCodePoint(void) const;
};


EUnicodeEncoding GetUnicodeEncoding(void* pvData, size uiDataLength);


#endif // __UNICODE_H__

