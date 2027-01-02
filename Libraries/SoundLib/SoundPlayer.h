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
#ifndef __SOUND_PLAYER_H__
#define __SOUND_PLAYER_H__
#include "BaseLib/StdRandom.h"
#include "StandardLib/Array.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/SoundGroup.h"
#include "WindowLib/SoundMixer.h"
#include "PlayingSound.h"


#define SOUND_PLAYER_DEFAULT_LIMIT		32		//How many sounds are heard at once.
#define SOUND_PLAYER_SILENT_FRAMES		512		//A block when there's no mixer to play them.


//A game's sounds: what it asks for is played through a window's mixer, and it calls Update each frame with the time
//since the last.
//
//Play is for a sound that's asked for and forgotten.  The same one asked for again within its gap is made part of the
//one playing, louder; later, it's another over the first, at a volume and pitch a little different.  Start is for one
//the game goes on changing or stops, such as an engine: it's never merged, and NULL if it isn't played.  A sound past
//its own limit, or the player's, takes the place of another or isn't played, as its definition says.
//
//Without a mixer (a test, or a game with no window) the sounds go on by the time given to Update, unheard, and finish
//as they would.  Its random numbers are its own: a game that replays itself isn't changed by what it sounds like.
//Design page: Docs/libraries/soundlib/index.md
class CSoundPlayer : public CObject
{
CONSTRUCTABLE(CSoundPlayer);
DESTRUCTABLE(CSoundPlayer);
protected:
	Ptr<CSoundMixer>		mpMixer;				//NULL for none.
	Ptr<CSoundGroup>		mpMaster;
	Ptr<CSoundGroup>		mapGroups[SK_Count];	//Each in the master.
	CArray<CPlayingSound>	maPlaying;				//In the order they started.
	size					muiLimit;
	CRandom					mcRandom;
	int64					miTime;					//Microseconds, the sum of Update's.
	float64					mfSilentFrames;			//Without a mixer: the part of a frame not played yet.
	float64*				mpfSilent;

public:
	void				Init(Ptr<CSoundMixer> pMixer);
	void				Init(Ptr<CSoundMixer> pMixer, uint32 uiSeed);
	void				Class(void) override;
	void				Free(void) override;

	void				Update(float64 fSeconds);

	void				Play(Ptr<CSoundDefinition> pDefinition, float64 fVolume = 1.0);
	Ptr<CPlayingSound>	Start(Ptr<CSoundDefinition> pDefinition, float64 fVolume = 1.0);
	void				StopAll(void);

	void				SetLimit(size uiLimit);
	Ptr<CSoundGroup>	GetMaster(void) const;
	Ptr<CSoundGroup>	GetGroup(ESoundKind eKind) const;
	size				NumPlaying(void);
	size				NumPlaying(CSoundDefinition* pcDefinition);
	Ptr<CPlayingSound>	GetPlaying(size uiIndex);

protected:
	void				PrivateInit(Ptr<CSoundMixer> pMixer);
	Ptr<CPlayingSound>	Add(Ptr<CSoundDefinition> pDefinition, float64 fVolume, bool bMerges);
	float64				Vary(float64 fValue, float64 fVariation);
	bool				MakeRoom(CSoundDefinition* pcDefinition);
	CPlayingSound*		FindToGiveWay(CSoundDefinition* pcDefinition);
	CPlayingSound*		FindLeast(void);
	void				PlaySilently(float64 fSeconds);
	void				RemoveFinished(void);
};


#endif // __SOUND_PLAYER_H__

