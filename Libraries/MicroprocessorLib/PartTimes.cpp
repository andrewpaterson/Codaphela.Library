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
#include "BaseLib/StringHelper.h"
#include "PartTimes.h"


//Read from the datasheets in HCP65/Datasheets.  Those for 4.5V are the range's: the part is faster above it.
static const SPartTimes gasPartTimes[] =
{
	{ "74HC590", 4.5f, 5.5f, PART_NO_TIME, 0.0f, PART_NO_TIME, 25.0f, 25.0f, 25.0f, 25.0f, 19.0f, PART_NO_TIME, 19.0f },
	{ "74HCT193", 4.5f, 5.5f, 20.0f, 0.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 31.0f, 31.0f, 25.0f, 25.0f, 13.0f },
	{ "74HCT40105", 4.5f, 5.5f, 0.0f, 31.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 20.0f, 20.0f, 30.0f, PART_NO_TIME, 19.0f },
	{ "74HCT4040", 4.5f, 5.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 20.0f, 20.0f, 20.0f, PART_NO_TIME, 13.0f },
	{ "74LVC161", 3.0f, 3.6f, 2.5f, 0.5f, 3.0f, 5.0f, PART_NO_TIME, 4.0f, 4.0f, 3.0f, PART_NO_TIME, 0.5f },
	{ "74LVC163", 3.0f, 3.6f, 2.5f, 0.5f, 3.0f, 5.0f, PART_NO_TIME, 4.0f, 4.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC16373", 3.0f, 3.6f, 2.0f, 0.9f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 3.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC16374", 3.0f, 3.6f, 1.9f, 1.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 3.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC1G79", 3.0f, 3.6f, 1.3f, 0.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 2.5f, 2.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC1G79", 4.5f, 5.5f, 1.2f, 0.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 2.0f, 2.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC273", 3.0f, 3.6f, 1.0f, 1.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 4.0f, 4.0f, 4.0f, PART_NO_TIME, 2.0f },
	{ "74LVC2G74", 3.0f, 3.6f, 1.3f, 1.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 2.7f, 2.7f, 2.7f, PART_NO_TIME, 1.2f },
	{ "74LVC2G74", 4.5f, 5.5f, 1.1f, 1.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 2.0f, 2.0f, 2.0f, PART_NO_TIME, 1.0f },
	{ "74LVC543", 3.0f, 3.6f, 1.6f, 2.1f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 3.3f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC573", 3.0f, 3.6f, 1.7f, 1.4f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 3.2f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC574", 3.0f, 3.6f, 2.0f, 1.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 3.3f, 3.3f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
	{ "74LVC595", 3.0f, 3.6f, 2.0f, 1.0f, PART_NO_TIME, PART_NO_TIME, 4.0f, 4.0f, 4.0f, 2.5f, PART_NO_TIME, 2.0f },
	{ "74LVC74", 3.0f, 3.6f, 2.0f, 1.0f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 3.3f, 3.3f, 3.3f, PART_NO_TIME, 1.0f },
	{ "74VHCT573", 4.5f, 5.5f, 1.5f, 3.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, 8.5f, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME, PART_NO_TIME },
};


//////////////////////////////////////////////////////////////////////////
//
// The part's times at the supply, NULL if its datasheet has none for it.
//
//////////////////////////////////////////////////////////////////////////
const SPartTimes* FindPartTimes(const char* szPart, float32 fSupply)
{
	const SPartTimes*	psTimes;
	size				i;

	for (i = 0; i < sizeof(gasPartTimes) / sizeof(gasPartTimes[0]); i++)
	{
		psTimes = &gasPartTimes[i];
		//noinspection HelperBypassed: names of parts, where IsSamePath is of files.
		if ((StringCompare(psTimes->szPart, szPart) == 0) && (fSupply >= psTimes->fSupplyLeast) && (fSupply <= psTimes->fSupplyMost))
		{
			return psTimes;
		}
	}
	return NULL;
}

