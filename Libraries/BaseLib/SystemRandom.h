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
#ifndef __SYSTEM_RANDOM_H__
#define __SYSTEM_RANDOM_H__
#include "PrimitiveTypes.h"


//Fills pvDest with uiLength random bytes from the operating system's own source, which can't be predicted: for a key or
//a token, where CRandom's, which a seed gives, would be guessed.  False, with pvDest not to be used, if the system
//couldn't.  Not on the 65C64 or the W65C816, which have no operating system to ask.
bool	SystemRandomBytes(void* pvDest, size uiLength);


#endif // __SYSTEM_RANDOM_H__

