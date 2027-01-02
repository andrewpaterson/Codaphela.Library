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
#include <math.h>
#include "SoundDefinition.h"
#include "SoundListener.h"


//////////////////////////////////////////////////////////////////////////
//
// At the middle of things, in 3D, with x to the right.
//
//////////////////////////////////////////////////////////////////////////
void CSoundListener::Init(void)
{
	msPosition.Init(0.0f, 0.0f, 0.0f);
	msRight.Init(1.0f, 0.0f, 0.0f);
	msVelocity.Init(0.0f, 0.0f, 0.0f);
	mfHalfWidth = 0.0f;
	mfSpeedOfSound = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// For a game in 3D.
//
//////////////////////////////////////////////////////////////////////////
void CSoundListener::Set(const SFloat32Vec3* psPosition, const SFloat32Vec3* psRight)
{
	msPosition = *psPosition;
	msRight = *psRight;
	msRight.Normalize();
	mfHalfWidth = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// For a flat game: the middle of its screen, and how far to its side a
// sound is heard from that side only.
//
//////////////////////////////////////////////////////////////////////////
void CSoundListener::SetFlat(float32 fX, float32 fY, float32 fHalfWidth)
{
	msPosition.Init(fX, fY, 0.0f);
	msRight.Init(1.0f, 0.0f, 0.0f);
	mfHalfWidth = fHalfWidth;
}


//////////////////////////////////////////////////////////////////////////
//
// What's heard of a sound at psPosition.
//
//////////////////////////////////////////////////////////////////////////
void CSoundListener::Hear(const SFloat32Vec3* psPosition, const SFloat32Vec3* psVelocity, const SSoundSettings* psSettings, SHeardSound* psHeard) const
{
	SFloat32Vec3	sTo;
	float64			fDistance;
	float64			fAcross;
	float64			fWhole;

	Float32Vec3Subtract(&sTo, psPosition, &msPosition);
	fDistance = sqrt((float64)Float32Vec3Dot(&sTo, &sTo));
	fAcross = (float64)Float32Vec3Dot(&sTo, &msRight);

	//In 3D a sound passing through the listener would jump from one side to the other, so within its near distance its
	//pan is drawn in to the middle.
	fWhole = (mfHalfWidth > 0.0f) ? (float64)mfHalfWidth : fmax(fDistance, psSettings->fNear);
	psHeard->fPan = (fWhole > 0.0) ? fmax(-1.0, fmin(1.0, fAcross / fWhole)) : 0.0;
	psHeard->fDistance = GetDistanceGain(fDistance, psSettings);
	psHeard->fPitch = GetDoppler(&sTo, fDistance, psVelocity);
}


//////////////////////////////////////////////////////////////////////////
//
// All of it within the near distance, and past that as the distance over
// the near distance, which is how sound spreads, brought down to nothing at
// the range.
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundListener::GetDistanceGain(float64 fDistance, const SSoundSettings* psSettings)
{
	float64		fAtRange;

	if ((psSettings->fRange <= 0.0) || (fDistance <= psSettings->fNear))
	{
		return 1.0;
	}
	if (fDistance >= psSettings->fRange)
	{
		return 0.0;
	}
	fAtRange = psSettings->fNear / psSettings->fRange;
	return (psSettings->fNear / fDistance - fAtRange) / (1.0 - fAtRange);
}


//////////////////////////////////////////////////////////////////////////
//
// psTo is from the listener to the sound.
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundListener::GetDoppler(const SFloat32Vec3* psTo, float64 fDistance, const SFloat32Vec3* psVelocity) const
{
	float64		fListener;
	float64		fSound;

	if ((mfSpeedOfSound <= 0.0f) || (fDistance <= 0.0))
	{
		return 1.0;
	}
	fListener = (float64)mfSpeedOfSound + (float64)Float32Vec3Dot(&msVelocity, psTo) / fDistance;
	fSound = (float64)mfSpeedOfSound + (float64)Float32Vec3Dot(psVelocity, psTo) / fDistance;
	if (fSound <= 0.0)
	{
		return SOUND_LISTENER_MOST_DOPPLER;
	}
	return fmax(SOUND_LISTENER_LEAST_DOPPLER, fmin(SOUND_LISTENER_MOST_DOPPLER, fListener / fSound));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two of a sound are close enough together to be one: within a
// tenth of its range, or of a flat game's half width if it's heard from
// anywhere.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundListener::AreTogether(const SFloat32Vec3* ps1, const SFloat32Vec3* ps2, const SSoundSettings* psSettings) const
{
	SFloat32Vec3	sBetween;
	float64			fMost;

	fMost = ((psSettings->fRange > 0.0) ? psSettings->fRange : (float64)mfHalfWidth) / 10.0;
	if (fMost <= 0.0)
	{
		return true;
	}
	Float32Vec3Subtract(&sBetween, ps1, ps2);
	return (float64)Float32Vec3Dot(&sBetween, &sBetween) < fMost * fMost;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundListener::SetVelocity(const SFloat32Vec3* psVelocity) { msVelocity = *psVelocity; }
void CSoundListener::SetSpeedOfSound(float32 fSpeed) { mfSpeedOfSound = fSpeed; }

