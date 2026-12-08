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
#ifndef __MODULE_VOICE_H__
#define __MODULE_VOICE_H__
#include "SupportLib/ModPlayer.h"
#include "SupportLib/XMPlayer.h"
#include "SoundStreamVoice.h"


#define MODULE_VOICE_BUFFER_FRAMES		1024


//Plays a tracker module, a ProTracker MOD (CModPlayer) or a FastTracker 2 XM (CXMPlayer), at the given sample rate,
//once or looping.  The player renders 16 bit stereo frames on the mixer's thread as a stream (CSoundStreamVoice),
//only enough each time to stay between the stream's latency and its most (their middle), since a song that loops never
//runs out.  A song played once finishes when its last frame has been played.  The voice keeps the song alive; the
//player reads it through raw pointers and its own copies, so nothing on the mixer's thread touches a Ptr.
//Design page: Docs/libraries/windowlib/backends.md
class CModuleVoice : public CSoundStreamVoice
{
CONSTRUCTABLE(CModuleVoice);
DESTRUCTABLE(CModuleVoice);
protected:
	Ptr<CModSong>	mpModSong;		//One of the two songs is played.
	Ptr<CXMSong>	mpXMSong;
	CModPlayer		mcModPlayer;
	CXMPlayer		mcXMPlayer;
	bool			mbXM;

public:
			void	Init(Ptr<CModSong> pSong, uint32 uiSampleRate = 44100, bool bLoop = true);
			void	Init(Ptr<CXMSong> pSong, uint32 uiSampleRate = 44100, bool bLoop = true);
			void	Class(void) override;
			void	Free(void) override;

			void	Play(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate) override;
			lsize	Fill(CSound* pcBuffer) override;

			bool	IsSongFinished(void);
			bool	IsXM(void);
};


#endif // __MODULE_VOICE_H__

