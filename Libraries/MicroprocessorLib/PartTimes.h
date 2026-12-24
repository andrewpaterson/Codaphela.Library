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
#ifndef __PART_TIMES_H__
#define __PART_TIMES_H__
#include "BaseLib/PrimitiveTypes.h"


#define PART_NO_TIME	-1.0f


//The least times a clocked part's inputs need, in nanoseconds, from its maker's datasheet for a range of supplies, over -40 to
//85 degrees.  A time the datasheet doesn't give, or that the part has no use for, is PART_NO_TIME.  The clock of a latch is its
//latch enable, and of a 74HCT193's data its load.
struct SPartTimes
{
	const char*		szPart;
	float32			fSupplyLeast;
	float32			fSupplyMost;
	float32			fSetup;  //Of the data, before the clock,
	float32			fHold;  //and of every input after it.
	float32			fLoadSetup;  //Of a load on the clock, and a reset on it.
	float32			fEnableSetup;  //Of what enables counting.
	float32			fStoreSetup;  //Of the first clock before the storage clock.
	float32			fClockHigh;
	float32			fClockLow;
	float32			fResetPulse;  //Of a set too.
	float32			fLoadPulse;
	float32			fRecovery;  //From a reset, set or load ending to the clock.
};


const SPartTimes*	FindPartTimes(const char* szPart, float32 fSupply);


#endif // __PART_TIMES_H__

