#ifndef __UTF_8_H__
#define __UTF_8_H__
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
#include "Chars.h"
#include "UnicodeReader.h"


//Reads UTF-8 text, a code point or a joined character at a time.
//Facility: Text
class CUTF8 : public CUnicodeReader
{
protected:
	uint8*		mszText;  //underlying byte array.
	size		muiTextLength;

	size		muiPos;

public:
	void	Init(CChars* sz);
	void	Init(const char* sz);
	void	Init(uint8* sz, size uiLength);
	void	Kill(void) override;

	bool	GetByteOrderMark(void) override;
	void*	GetCurrentData(void) const override;

	uint16	GetCodePointUint16(void) override;
	uint32	GetCodePointUint32(void) override;
	size	GetCodePointMulti(uint8* puiBuffer, size uiBufferLength) override;

	size	PeekUTFBytes(void) override;

	size	GetPosition(void) const override;

protected:
	uint32	ReadCodePoint(size* puiLength) const;
	size	GetUTF8ElementLength(void) const;
};


#endif // __UTF_8_H__

