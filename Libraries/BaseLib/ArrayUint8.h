#ifndef __ARRAY_UINT8_H__
#define __ARRAY_UINT8_H__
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
#include "ArrayTemplatePrimitive.h"


//An array of bytes (CArrayTemplatePrimitive); CArrayLargeUint8 past 64KB on the W65C816.
class CArrayUint8 : public CArrayTemplatePrimitive<uint8>
{
public:
	void	Dump(void);
};


//Bytes that can pass 64KB with a 16 bit size (decompressed data).
typedef CArrayLargeTemplatePrimitive<uint8>	CArrayLargeUint8;


#endif // __ARRAY_UINT8_H__

