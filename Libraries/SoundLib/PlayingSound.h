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
#ifndef __PLAYING_SOUND_H__
#define __PLAYING_SOUND_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/SoundCelVoice.h"
#include "SoundDefinition.h"
#include "SoundListener.h"


#define PLAYING_SOUND_STOP_MS			20		//How long one takes to fade when it's stopped, so it doesn't click.
#define PLAYING_SOUND_MOST_COPIES_GAIN	2.0		//6 dB.


//A sound a CSoundPlayer is playing, for a game to change while it does: its volume and pitch, where it is, and to stop
//it.  Its voice's volume is the product of what the definition, this play's variation, the game and its copies each make it, so
//none undoes another.
//
//One that loops and is out of range, or has given way to others, goes on unheard until there's room for it again.
//Design page: Docs/libraries/soundlib/index.md
class CPlayingSound : public CObject
{
CONSTRUCTABLE(CPlayingSound);
DESTRUCTABLE(CPlayingSound);
protected:
	Ptr<CSoundDefinition>	mpDefinition;
	Ptr<CSoundCelVoice>		mpVoice;
	int64					miStarted;			//The player's time when it did, in microseconds.
	float64					mfPlayVolume;		//The definition's with this play's variation.
	float64					mfPlayPitch;
	float64					mfVolume;			//The game's.
	float64					mfPitch;
	float64					mfPower;			//The sum of its copies' volumes squared.
	float64					mfLoudestCopy;
	bool					mbMerges;			//Another play of it may be added to it.
	bool					mbWaiting;			//It loops, and has no room to be heard.
	bool					mbPlaced;			//It has a position.
	SFloat32Vec3			msPosition;
	SFloat32Vec3			msVelocity;
	SHeardSound				msHeard;			//What the listener makes of it.

public:
	void					Init(Ptr<CSoundDefinition> pDefinition, Ptr<CSoundCelVoice> pVoice, int64 iStarted, float64 fPlayVolume, float64 fPlayPitch, float64 fVolume, bool bMerges);
	void					Class(void) override;
	void					Free(void) override;

	void					SetVolume(float64 fVolume);
	float64					GetVolume(void) const;
	void					SetPitch(float64 fPitch);
	float64					GetPitch(void) const;
	void					SetPosition(const SFloat32Vec3* psPosition);
	void					SetVelocity(const SFloat32Vec3* psVelocity);
	void					SetPaused(bool bPaused);
	void					Stop(void);
	void					FadeOut(uint32 uiMilliseconds);
	bool					IsPlaying(void);
	bool					IsFinished(void);
	bool					IsHeard(void);
	bool					IsWaiting(void) const;

	void					Hear(const CSoundListener* pcListener);
	void					SetWaiting(bool bWaiting);
	void					GiveWay(void);

	bool					CanMerge(CSoundDefinition* pcDefinition, int64 iTime, const SFloat32Vec3* psPosition, const CSoundListener* pcListener);
	void					AddCopy(float64 fVolume);
	float64					GetLoudness(void);
	bool					IsInRange(void) const;

	Ptr<CSoundDefinition>	GetDefinition(void) const;
	Ptr<CSoundCelVoice>		GetVoice(void) const;

protected:
	void					UpdateVolume(void);
	void					UpdatePitch(void);
	void					UpdateDistance(void);
};


#endif // __PLAYING_SOUND_H__

