#ifndef __LATIN_1_H__
#define __LATIN_1_H__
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


//Reads Latin-1 (ISO 8859-1) text, every byte a code point.
class CLatin1 : public CUnicodeReader
{
protected:
	uint8*		mszText;
	size		muiTextLength;
	size		muiPos;

public:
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
};


//Appends the UTF-8 text szUTF8 as Latin-1.  False, nothing appended, if it isn't valid or has a character Latin-1 hasn't.
bool UTF8ToLatin1(const char* szUTF8, CChars* pszLatin1);

//Appends the Latin-1 text szLatin1 as UTF-8.
void Latin1ToUTF8(const char* szLatin1, CChars* pszUTF8);


#endif // __LATIN_1_H__

