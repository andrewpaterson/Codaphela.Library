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
#include "BehaviourTime.h"


//////////////////////////////////////////////////////////////////////////
//
// Minutes are counted in 16 bits and begin again after 45 days, so one is
// past if it's in the half of them before now.
//
//////////////////////////////////////////////////////////////////////////
bool IsMinutePast(uint16 uiNow, uint16 uiMinute)
{
	return (uint16)(uiNow - uiMinute) < 0x8000;
}


//////////////////////////////////////////////////////////////////////////
//
// Days are counted in 16 bits too.  The day itself is past from its midnight on.
//
//////////////////////////////////////////////////////////////////////////
bool IsDayPast(uint16 uiToday, uint16 uiDay)
{
	return (uint16)(uiToday - uiDay) < 0x8000;
}

