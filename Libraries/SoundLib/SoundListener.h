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
#ifndef __SOUND_LISTENER_H__
#define __SOUND_LISTENER_H__
#include "BaseLib/Float32Vec3.h"


#define SOUND_LISTENER_LEAST_DOPPLER	0.5
#define SOUND_LISTENER_MOST_DOPPLER		2.0


struct SSoundSettings;


//What a listener makes of a sound at a place.
struct SHeardSound
{
	float64		fDistance;		//How much of it gets there, 0.0 for none.
	float64		fPan;
	float64		fPitch;
};


//Who a game's sounds are heard by: where they are and which way is their right.  In a flat game the listener is the
//middle of the screen, and a sound's pan is how far across it the sound is.
//
//Lengths are in the game's own units.  How far a sound carries is the sound's (SSoundSettings::fRange).
//Design page: Docs/libraries/soundlib/positions.md
class CSoundListener
{
protected:
	SFloat32Vec3	msPosition;
	SFloat32Vec3	msRight;			//Of length 1.
	SFloat32Vec3	msVelocity;
	float32			mfHalfWidth;		//A flat game's, from the middle of the screen to a sound that's hard to one side.  0 in 3D.
	float32			mfSpeedOfSound;		//0 for no Doppler shift.

public:
	void			Init(void);

	void			Set(const SFloat32Vec3* psPosition, const SFloat32Vec3* psRight);
	void			SetFlat(float32 fX, float32 fY, float32 fHalfWidth);
	void			SetVelocity(const SFloat32Vec3* psVelocity);
	void			SetSpeedOfSound(float32 fSpeed);

	void			Hear(const SFloat32Vec3* psPosition, const SFloat32Vec3* psVelocity, const SSoundSettings* psSettings, SHeardSound* psHeard) const;
	bool			AreTogether(const SFloat32Vec3* ps1, const SFloat32Vec3* ps2, const SSoundSettings* psSettings) const;

protected:
	static float64	GetDistanceGain(float64 fDistance, const SSoundSettings* psSettings);
	float64			GetDoppler(const SFloat32Vec3* psTo, float64 fDistance, const SFloat32Vec3* psVelocity) const;
};


#endif // __SOUND_LISTENER_H__

