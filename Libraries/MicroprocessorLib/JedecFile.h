/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MicroprocessorLib

Codaphela MicroprocessorLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MicroprocessorLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MicroprocessorLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __JEDEC_FILE_H__
#define __JEDEC_FILE_H__
#include "BaseLib/ArrayBit.h"


//The fuses of a programmable logic device, as a JEDEC file (".jed") has them: how many ("QF"), what those it doesn't list
//are ("F"), the fuses from an address up ("L") and their checksum ("C"), each a field that ends with "*".  Its other
//fields, its notes and its test vectors are left out.
class CJedecFile
{
protected:
	CArrayBit	mabFuses;

public:
	void	Init(void);
	void	Kill(void);

	bool	Read(const char* szText, size uiSize);

	size	NumFuses(void) const;
	bool	GetFuse(size uiFuse);

protected:
	bool	ReadField(const char* szField, size uiLength, bool* pbDefault, int64* piChecksum);
	bool	ReadFuses(const char* szField, size uiLength);
	uint32	CalculateChecksum(void);
};


#endif // __JEDEC_FILE_H__

