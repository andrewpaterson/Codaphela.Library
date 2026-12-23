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
#ifndef __PART_PINOUTS_H__
#define __PART_PINOUTS_H__
#include "BaseLib/Chars.h"


//A part's pinout as its maker's datasheet has it: szPart is what the makers' part numbers start with, up to the package
//where its packages differ, and szPins the names of its pins from pin 1 on.  Other names for a pin come after the
//datasheet's, "DQ0|D0", and "~" is before one that another pin has too without it, "1Q" and "~1Q"; active low pins
//haven't one otherwise.
struct SPartPinout
{
	const char*	szPart;
	const char*	szDatasheet;  //Its file's name in HCP65/Datasheets, without the ".pdf".
	const char*	szPins;

	bool	GetPin(const char* szNumber, CChars* pszNames) const;
	bool	HasPin(const char* szName) const;
	size	NumPins(void) const;
};


const SPartPinout*	FindPartPinout(const char* szPartNumber);
const SPartPinout*	GetPartPinout(size uiIndex);
size				NumPartPinouts(void);


#endif // __PART_PINOUTS_H__

