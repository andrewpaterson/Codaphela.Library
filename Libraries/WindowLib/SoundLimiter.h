/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SOUND_LIMITER_H__
#define __SOUND_LIMITER_H__
#include "BaseLib/PrimitiveTypes.h"


#define SOUND_LIMITER_HOLD_MS			10		//How long it stays turned down after the last peak.
#define SOUND_LIMITER_RELEASE_MS		250		//How long it takes to come back up from nothing.


//Keeps a mix within full scale by turning all of it down, rather than cutting the tops off its waves.  It turns down at
//the frame that would pass full scale, by just enough, holds that for a cycle of a low note, and comes back up slowly.
//It looks at no frame before its time, so it adds no delay.  A mix that stays within full scale isn't changed at all.
//Design page: Docs/libraries/windowlib/sound.md
class CSoundLimiter
{
protected:
	float64		mfGain;
	lsize		muiHold;		//Frames left to hold.

public:
	void		Init(void);

	void		Limit(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate);

	float64		GetGain(void) const;
};


#endif // __SOUND_LIMITER_H__

