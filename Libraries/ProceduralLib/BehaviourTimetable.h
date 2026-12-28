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
#ifndef __BEHAVIOUR_TIMETABLE_H__
#define __BEHAVIOUR_TIMETABLE_H__
#include "BaseLib/PrimitiveTypes.h"


#define DAYS_IN_WEEK		7
#define DAYS_ALL			0x7f
#define TIMETABLE_CERTAIN	255


//Something that has its hours in a day: a shift, a coffee at three.
struct STimetableEntry
{
	uint16	uiFrom;		//Minutes of the day.  One that ends no later than it begins is over the next day,
	uint16	uiTo;		//and the minute it ends is not one of its own.
	uint8	uiDays;		//Those of the week it begins on, a bit each.
	uint8	uiWhat;		//The layer's own number for it.
	uint8	uiStrength;	//Of the want it is.
	uint8	uiChance;	//Of happening on a day, in 256, or TIMETABLE_CERTAIN.
	uint8	uiVary;		//How many minutes sooner or later than its hours it may be on a day.
	uint8	uiPad = 0;
};


const STimetableEntry*	FindInTimetable(const STimetableEntry* asEntries, uint8 uiEntries, uint16 uiDay, uint16 uiMinute, uint32 uiSeed);


#endif // __BEHAVIOUR_TIMETABLE_H__

