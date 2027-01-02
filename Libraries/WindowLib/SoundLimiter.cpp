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
#include <math.h>
#include "SoundLimiter.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundLimiter::Init(void)
{
	mfGain = 1.0;
	muiHold = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Both sides are turned down alike, so what's louder on one side stays
// where it is.
//
//////////////////////////////////////////////////////////////////////////
void CSoundLimiter::Limit(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate)
{
	float64		fStep;
	float64		fPeak;
	lsize		uiHold;
	lsize		i;

	fStep = 1000.0 / ((float64)SOUND_LIMITER_RELEASE_MS * (float64)uiSampleRate);
	uiHold = ((lsize)uiSampleRate * SOUND_LIMITER_HOLD_MS) / 1000;
	for (i = 0; i < uiFrames; i++)
	{
		fPeak = fmax(fabs(pfLeft[i]), fabs(pfRight[i]));
		if (fPeak * mfGain > 1.0)
		{
			mfGain = 1.0 / fPeak;
			muiHold = uiHold;
		}
		else if (muiHold > 0)
		{
			muiHold--;
		}
		else if (mfGain < 1.0)
		{
			mfGain += fStep;
			if (mfGain * fPeak > 1.0)
			{
				mfGain = 1.0 / fPeak;
			}
			if (mfGain > 1.0)
			{
				mfGain = 1.0;
			}
		}

		if (mfGain != 1.0)
		{
			pfLeft[i] *= mfGain;
			pfRight[i] *= mfGain;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundLimiter::GetGain(void) const { return mfGain; }

