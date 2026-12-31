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
#ifndef __BEHAVIOUR_TIME_H__
#define __BEHAVIOUR_TIME_H__
#include "BaseLib/PrimitiveTypes.h"


#define DAYS_IN_WEEK		7
#define DAYS_IN_YEAR		365
#define MINUTES_IN_DAY		1440
#define TICKS_IN_MINUTE		30		//20 of them are a second to whoever's watching, so a day is 36 minutes.


bool	IsMinutePast(uint16 uiNow, uint16 uiMinute);
bool	IsDayPast(uint16 uiToday, uint16 uiDay);


#endif // __BEHAVIOUR_TIME_H__

