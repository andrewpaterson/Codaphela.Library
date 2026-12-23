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
#ifndef __PART_DATASHEETS_H__
#define __PART_DATASHEETS_H__
#include "BaseLib/Chars.h"


//The voltages a part works at, 0 for one the datasheet doesn't give.  Its two levels may be a fraction of its supply,
//which is below zero here.  Those of the 74 series' parts aren't here, as they are their family's
//(CFamilyVoltageConfigurationStore).
struct SPartVoltages
{
	float32	fSupplyLeast;
	float32	fSupplyMost;
	float32	fOtherSupplyMost;  //The second supply's of a level translator, VCCB.
	float32	fInputMost;  //At a digital input, more than the supply if its absolute maximum doesn't depend on it; 0 if it's the supply.
	float32	fInputHigh;
	float32	fOutputHigh;

	float32	GetInputHigh(float32 fSupply) const;
	float32	GetOutputHigh(float32 fSupply) const;
};


//What a part's maker's datasheet says of it: szPart is what the makers' part numbers start with, up to the package where
//its packages differ, and szPins the names of its pins from pin 1 on.  Other names for a pin come after the datasheet's,
//"DQ0|D0", and "~" is before one that another pin has too without it, "1Q" and "~1Q"; active low pins haven't one
//otherwise.
struct SPartDatasheet
{
	const char*		szPart;
	const char*		szDatasheet;  //Its file's name in HCP65/Datasheets, without the ".pdf".
	SPartVoltages	sVoltages;
	const char*		szPins;

	bool	GetPin(const char* szNumber, CChars* pszNames) const;
	bool	HasPin(const char* szName) const;
	size	NumPins(void) const;
};


const SPartDatasheet*	FindPartDatasheet(const char* szPartNumber);
const SPartDatasheet*	GetPartDatasheet(size uiIndex);
size					NumPartDatasheets(void);


#endif // __PART_DATASHEETS_H__

