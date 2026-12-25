/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/HashOf.h"
#include "BehaviourTimetable.h"
#include "BehaviourWorld.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether an entry is on that began uiDay, uiMinute minutes after that day's
// first.  Its chance and how early or late it is are the same however often
// it's asked, as they come from whose it is and the day and not from a throw.
//
//////////////////////////////////////////////////////////////////////////
static bool IsEntryOn(const STimetableEntry* psEntry, uint8 uiEntry, uint16 uiDay, uint16 uiMinute, uint32 uiSeed)
{
	uint32	uiChance;
	int16	iFrom;
	int16	iTo;

	if ((psEntry->uiDays & (1 << (uiDay % DAYS_IN_WEEK))) == 0)
	{
		return false;
	}
	uiChance = HashMix32(uiSeed ^ (((uint32)uiDay << 8) | uiEntry));
	uiChance = HashMix32(uiChance + 1);
	if ((psEntry->uiChance != TIMETABLE_CERTAIN) && ((uint8)uiChance >= psEntry->uiChance))
	{
		return false;
	}
	iFrom = (int16)((int16)((uint16)(uiChance >> 8) % (uint16)(psEntry->uiVary * 2 + 1)) - (int16)psEntry->uiVary);
	iTo = (int16)(iFrom + (int16)psEntry->uiTo);
	iFrom = (int16)(iFrom + (int16)psEntry->uiFrom);
	if (psEntry->uiTo <= psEntry->uiFrom)
	{
		iTo = (int16)(iTo + MINUTES_IN_DAY);
	}
	return ((int16)uiMinute >= iFrom) && ((int16)uiMinute < iTo);
}


//////////////////////////////////////////////////////////////////////////
//
// The strongest that's on, the first of those that are as strong, or NULL.
// uiSeed is whose timetable it is.
//
//////////////////////////////////////////////////////////////////////////
const STimetableEntry* FindInTimetable(const STimetableEntry* asEntries, uint8 uiEntries, uint16 uiDay, uint16 uiMinute, uint32 uiSeed)
{
	const STimetableEntry*	psFound;
	uint8					ui;

	psFound = NULL;
	for (ui = 0; ui < uiEntries; ui++)
	{
		if ((psFound != NULL) && (asEntries[ui].uiStrength <= psFound->uiStrength))
		{
			continue;
		}
		if (IsEntryOn(&asEntries[ui], ui, uiDay, uiMinute, uiSeed) || ((uiDay > 0) && IsEntryOn(&asEntries[ui], ui, (uint16)(uiDay - 1), (uint16)(uiMinute + MINUTES_IN_DAY), uiSeed)))
		{
			psFound = &asEntries[ui];
		}
	}
	return psFound;
}

