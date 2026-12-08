/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InputLib

Codaphela InputLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InputLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InputLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "InputClock.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SInputClock::Init(void)
{
	bMatched = false;
	uiTime = 0;
	iTick = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// When an event the other clock says was made at uiOtherTime was made,
// on GetDebugTickCount's clock; it is read at iNow.
//
//////////////////////////////////////////////////////////////////////////
int64 SInputClock::Tick(uint32 uiOtherTime, int64 iNow)
{
	int32	iSince;
	int64	iMade;

	if (bMatched)
	{
		iSince = (int32)(uiOtherTime - uiTime);
		iMade = iTick + iSince;
		if ((iMade <= iNow) && ((iNow - iMade) <= INPUT_CLOCK_MAX_AGE))
		{
			return iMade;
		}
	}

	//The first event, one made after it was read, or one too old (the other clock gone back or drifted, or read late).
	bMatched = true;
	uiTime = uiOtherTime;
	iTick = iNow;
	return iNow;
}

