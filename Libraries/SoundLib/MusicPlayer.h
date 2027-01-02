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
#ifndef __MUSIC_PLAYER_H__
#define __MUSIC_PLAYER_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/SoundGroup.h"
#include "WindowLib/SoundMixer.h"
#include "SongDefinition.h"
#include "SoundFade.h"


//A game's music: one song, or a cross-fade from one to another.  The fade keeps the music's power the same all the way
//over, as two songs each at half their height are quieter together than either was.  A song asked for while a fade goes
//on waits for it to end, and only the last asked for is played.
//
//The fades move on by the time given to Update, so they end with no mixer too: a game may wait for one before it closes.
//A CSoundPlayer has one and updates it.
//Design page: Docs/libraries/soundlib/music.md
class CMusicPlayer : public CObject
{
CONSTRUCTABLE(CMusicPlayer);
DESTRUCTABLE(CMusicPlayer);
protected:
	Ptr<CSoundMixer>		mpMixer;			//NULL for none.
	Ptr<CSoundGroup>		mpGroup;
	Ptr<CSongDefinition>	mpSong;				//Playing, or being faded to: NULL for none.
	Ptr<CModuleVoice>		mpVoice;
	Ptr<CModuleVoice>		mpFadingVoice;		//The song being faded from: NULL for none.
	CSoundFade				mcFade;				//From 0.0, all the old song, to 1.0, all the new.
	bool					mbWaiting;			//A song is to be faded to when this fade ends:
	Ptr<CSongDefinition>	mpWaitingSong;		//NULL for quiet.
	float64					mfWaitingSeconds;

public:
	void					Init(Ptr<CSoundMixer> pMixer, Ptr<CSoundGroup> pGroup);
	void					Class(void) override;
	void					Free(void) override;

	void					Play(Ptr<CSongDefinition> pSong, float64 fFadeSeconds);
	void					Stop(float64 fFadeSeconds);
	void					Update(float64 fSeconds);
	void					PlaySilently(float64* pfLeft, float64* pfRight, float64* pfBlock, lsize uiFrames, uint32 uiSampleRate);

	bool					IsQuiet(void) const;
	bool					IsFading(void) const;
	Ptr<CSongDefinition>	GetSong(void) const;
	Ptr<CModuleVoice>		GetVoice(void) const;
	Ptr<CModuleVoice>		GetFadingVoice(void) const;

protected:
	void					StartFade(Ptr<CSongDefinition> pSong, float64 fFadeSeconds);
	void					SetFades(void);
	void					EndFade(void);
};


#endif // __MUSIC_PLAYER_H__

