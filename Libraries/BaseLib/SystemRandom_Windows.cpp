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
#ifdef _WIN32
#define _CRT_RAND_S		//Before stdlib.h: it declares rand_s.
#include <stdlib.h>
#include <string.h>
#include "SystemRandom.h"


//////////////////////////////////////////////////////////////////////////
//
// rand_s is the C library's name for the system's generator
// (RtlGenRandom), an unsigned int a call.
//
//////////////////////////////////////////////////////////////////////////
bool SystemRandomBytes(void* pvDest, size uiLength)
{
	uint8*			puiDest;
	unsigned int	uiRandom;
	size			uiCopy;

	puiDest = (uint8*)pvDest;
	while (uiLength > 0)
	{
		if (rand_s(&uiRandom) != 0)
		{
			return false;
		}
		uiCopy = (uiLength < sizeof(uiRandom)) ? uiLength : sizeof(uiRandom);
		memcpy(puiDest, &uiRandom, uiCopy);
		puiDest += uiCopy;
		uiLength -= uiCopy;
	}
	return true;
}


#endif // _WIN32

