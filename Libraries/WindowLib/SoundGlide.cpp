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
#include "SoundGlide.h"


//////////////////////////////////////////////////////////////////////////
//
// Still, at fValue.
//
//////////////////////////////////////////////////////////////////////////
void CSoundGlide::Init(float64 fValue)
{
	mfValue = fValue;
	mfTarget = fValue;
	mfStep = 0.0;
	muiFrames = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// It gets to fTarget after uiFrames frames.  Already going there, it goes on
// as it was.
//
//////////////////////////////////////////////////////////////////////////
void CSoundGlide::SetTarget(float64 fTarget, lsize uiFrames)
{
	if (fTarget == mfTarget)
	{
		return;
	}
	if (uiFrames == 0)
	{
		Init(fTarget);
		return;
	}
	mfTarget = fTarget;
	mfStep = (fTarget - mfValue) / (float64)uiFrames;
	muiFrames = uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// The samples, one a frame, are multiplied by the gain as it goes.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: each is the mixer's inner loop, so the one thing they do differently isn't asked about in it.
void CSoundGlide::Multiply(float64* pfSamples, lsize uiFrames)
{
	lsize	uiMoving;
	lsize	i;

	uiMoving = (muiFrames < uiFrames) ? muiFrames : uiFrames;
	for (i = 0; i < uiMoving; i++)
	{
		pfSamples[i] *= mfValue + (float64)i * mfStep;
	}
	Advance(uiMoving);
	if (mfValue != 1.0)
	{
		for (; i < uiFrames; i++)
		{
			pfSamples[i] *= mfValue;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The source's samples, one a frame, are multiplied by the gain as it goes
// and added to the destination's.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: see Multiply.
void CSoundGlide::Add(float64* pfDest, float64* pfSource, lsize uiFrames)
{
	lsize	uiMoving;
	lsize	i;

	uiMoving = (muiFrames < uiFrames) ? muiFrames : uiFrames;
	for (i = 0; i < uiMoving; i++)
	{
		pfDest[i] += pfSource[i] * (mfValue + (float64)i * mfStep);
	}
	Advance(uiMoving);
	for (; i < uiFrames; i++)
	{
		pfDest[i] += pfSource[i] * mfValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// uiFrames of those left have gone by.  The last leaves it exactly at its
// target.
//
//////////////////////////////////////////////////////////////////////////
void CSoundGlide::Advance(lsize uiFrames)
{
	if (uiFrames == 0)
	{
		return;
	}
	muiFrames -= uiFrames;
	if (muiFrames == 0)
	{
		mfValue = mfTarget;
	}
	else
	{
		mfValue += (float64)uiFrames * mfStep;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundGlide::GetValue(void) const { return mfValue; }
float64 CSoundGlide::GetTarget(void) const { return mfTarget; }
lsize CSoundGlide::NumFrames(void) const { return muiFrames; }

