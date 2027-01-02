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
#ifndef __SOUND_DEFINITION_H__
#define __SOUND_DEFINITION_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/Sound.h"


//What a game's sounds are turned down and paused by.  Each is a CSoundGroup, all in the player's master.
enum ESoundKind
{
	SK_Music,
	SK_Effects,
	SK_Ambience,
	SK_Interface,

	SK_Count
};


//What stops when one more of a sound than its limit is asked for.
enum ESoundGivesWay
{
	SGW_Oldest,
	SGW_Quietest,
	SGW_New,		//The one asked for: it isn't played.

	SGW_Count
};


//How a sound is played, each time it is.
struct SSoundSettings
{
	float64			fVolume;
	float64			fVolumeVariation;	//Each play's volume is up to this share of it more or less.
	float64			fPitch;
	float64			fPitchVariation;	//And its pitch.
	ESoundKind		eKind;
	int32			iPriority;			//The more, the later it gives way to other sounds.
	uint32			uiLimit;			//How many of it play at once: 0 for any number.
	ESoundGivesWay	eGivesWay;
	uint32			uiGapMs;			//Played again within this, it's made louder rather than played over itself.
	bool			bLoop;
	float64			fRange;				//How far off it can be heard: 0.0 from anywhere.
	float64			fNear;				//It's at full volume this near.
	float64			fMusic;				//While it's heard the music is turned down to this: 1.0 not to be.

	void	Init(void);
};


//One of a game's sounds: the recordings of it, one of which is picked at random each time it's played, and how it's
//played.  A CSoundBank reads them from a file, or a program makes its own.
//Design page: Docs/libraries/soundlib/index.md
class CSoundDefinition : public CObject
{
CONSTRUCTABLE(CSoundDefinition);
DESTRUCTABLE(CSoundDefinition);
protected:
	CChars				mszName;
	SSoundSettings		msSettings;
	CArray<CSound>		maSounds;

public:
	void					Init(const char* szName);
	void					Init(const char* szName, Ptr<CSound> pSound);
	void					Class(void) override;
	void					Free(void) override;

	void					AddSound(Ptr<CSound> pSound);
	size					NumSounds(void);
	Ptr<CSound>				GetSound(size uiIndex);

	const char*				GetName(void) const;
	SSoundSettings*			GetSettings(void);
};


#endif // __SOUND_DEFINITION_H__

