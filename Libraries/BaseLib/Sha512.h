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
#ifndef __SHA_512_H__
#define __SHA_512_H__
#include "PrimitiveTypes.h"


#define SHA_512_BLOCK_SIZE		128
#define SHA_512_DIGEST_SIZE		64


//The SHA-512 hash (FIPS 180-4) of uiLength bytes, written as SHA_512_DIGEST_SIZE bytes.
void	Sha512(const void* pvData, size uiLength, uint8* auiDigest);


#endif // __SHA_512_H__
