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
#ifndef __GUID_CLASS_H__
#define __GUID_CLASS_H__
#include "PrimitiveTypes.h"
#include "TextParser.h"


class CChars;


//A GUID in Windows' layout, read from text in three forms.
class CGuidClass
{
public:
	uint32	muiData1;
	uint16	muiData2;
	uint16	muiData3;
	uint8	mauiData4[8];

	ETristate	Init(char8* sz);
	void		Init(uint32 uiData1, uint16 uiData2, uint16 uiData3, uint8* puiData4);
	void		Clear(void);
	bool		Get32Format(CTextParser* pcParser, uint64 uiValue);
	bool		Get8_4_4_4_12Format(CTextParser* pcParser, uint32 uiValue);
	bool		Get0xFormat(CTextParser* pcParser, uint32 uiValue);
	void		Append(CChars* psz);

protected:
	void		SetData4(uint64 uiValue);
	bool		GetDashAndDigits(CTextParser* pcParser, uint64* puiValue, uint16 uiNumDigits);
};


#endif // __GUID_CLASS_H__

