/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SoundLib

Codaphela SoundLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SoundLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SoundLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SoundFade.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundFade::Init(float64 fValue)
{
	mfValue = fValue;
	mfTarget = fValue;
	mfSeconds = 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
// From where it is now, over fSeconds: at once for none.
//
//////////////////////////////////////////////////////////////////////////
void CSoundFade::SetTarget(float64 fTarget, float64 fSeconds)
{
	mfTarget = fTarget;
	mfSeconds = (fSeconds > 0.0) ? fSeconds : 0.0;
	if (mfSeconds == 0.0)
	{
		mfValue = fTarget;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it moved.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundFade::Update(float64 fSeconds)
{
	if (!IsFading())
	{
		return false;
	}

	if (fSeconds >= mfSeconds)
	{
		mfValue = mfTarget;
		mfSeconds = 0.0;
	}
	else
	{
		mfValue += (mfTarget - mfValue) * (fSeconds / mfSeconds);
		mfSeconds -= fSeconds;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSoundFade::IsFading(void) const { return mfSeconds > 0.0; }
float64 CSoundFade::GetValue(void) const { return mfValue; }
float64 CSoundFade::GetTarget(void) const { return mfTarget; }

