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
#ifndef __INPUT_CLOCK_H__
#define __INPUT_CLOCK_H__
#include "BaseLib/PrimitiveTypes.h"


//An input event read more than this many milliseconds after it was made is taken as made when it is read, as Windows'
//are (WIN_RAW_INPUT_MAX_AGE).
#define INPUT_CLOCK_MAX_AGE		5000


//The times another clock gives its input events, milliseconds in 32 bits as an X server's are, taken to
//GetDebugTickCount's (CInputDeviceValues::SetTick).  How far the other clock is from ours is learnt from the events
//themselves, as the least it can be: an event is read no sooner than it was made, so one read at once says it, and one
//read late (after a long paint) doesn't move it.  An event that would have been made after it was read says the other
//clock is nearer than was thought, and is taken from it.  One over INPUT_CLOCK_MAX_AGE old is taken from too: the
//other clock went back (a server restarted) or drifted (a remote display's), or the event was read long after it was
//made, and then the next event read at once is ahead of the match and puts it right.
struct SInputClock
{
	bool	bMatched;  //Nothing is known until the first event.
	uint32	uiTime;  //The other clock's time of the event they were matched by,
	int64	iTick;  //and ours as it was read.

	void	Init(void);
	int64	Tick(uint32 uiOtherTime, int64 iNow);
};


#endif // __INPUT_CLOCK_H__

