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
#include "MusicPlayer.h"
#include "PlayingSound.h"
#include "SoundFade.h"
#include "SoundListener.h"


#define SOUND_PLAYER_DEFAULT_LIMIT		32		//How many sounds are heard at once.
#define SOUND_PLAYER_SILENT_FRAMES		512		//A block when there's no mixer to play them.
#define SOUND_PLAYER_LOUDER				1.25	//How much louder one that waits must be than one heard to take its place.
#define SOUND_PLAYER_LOWER_SECONDS		0.1		//How long the music takes to go down under a sound that lowers it.
#define SOUND_PLAYER_RAISE_SECONDS		0.5		//And to come back up after it.


//A game's sounds and music: what it asks for is played through a window's mixer, and it calls Update each frame with the time
//since the last.
//
//Play is for a sound that's asked for and forgotten.  The same one asked for again within its gap is made part of the
//one playing, louder; later, it's another over the first, at a volume and pitch a little different.  Start is for one
//the game goes on changing or stops, such as an engine: it's never merged, and NULL if it isn't played.  A sound past
//its own limit, or the player's, takes the place of another or isn't played, as its definition says.  One that loops is
//always given: while there's no room for it, or it's out of range, it goes on unheard.
//
//PlayAt and StartAt are for a sound that is somewhere, which the listener hears from there.  Listener and sounds may
//both move, and are heard where they are at each Update.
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
	Ptr<CSoundGroup>		mpLowered;				//In the master, with the music in it: turned down under a sound that lowers it.
	Ptr<CSoundGroup>		mapGroups[SK_Count];	//The others are in the master.
	CSoundFade				mcMasterFade;
	CSoundFade				macFades[SK_Count];		//Each group's.
	CSoundFade				mcLowered;
	Ptr<CMusicPlayer>		mpMusic;
	CArray<CPlayingSound>	maPlaying;				//In the order they started.
	size					muiLimit;
	CSoundListener			mcListener;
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
	void				PlayAt(Ptr<CSoundDefinition> pDefinition, const SFloat32Vec3* psPosition, float64 fVolume = 1.0);
	Ptr<CPlayingSound>	StartAt(Ptr<CSoundDefinition> pDefinition, const SFloat32Vec3* psPosition, float64 fVolume = 1.0);
	void				StopAll(void);
	CSoundListener*		GetListener(void);

	Ptr<CMusicPlayer>	GetMusic(void) const;
	void				FadeMaster(float64 fTo, float64 fSeconds);
	void				FadeGroup(ESoundKind eKind, float64 fTo, float64 fSeconds);

	void				SetLimit(size uiLimit);
	Ptr<CSoundGroup>	GetMaster(void) const;
	Ptr<CSoundGroup>	GetGroup(ESoundKind eKind) const;
	size				NumPlaying(void);
	size				NumPlaying(CSoundDefinition* pcDefinition);
	Ptr<CPlayingSound>	GetPlaying(size uiIndex);

protected:
	void				PrivateInit(Ptr<CSoundMixer> pMixer);
	Ptr<CPlayingSound>	Add(Ptr<CSoundDefinition> pDefinition, const SFloat32Vec3* psPosition, float64 fVolume, bool bMerges);
	bool				IsInRange(CSoundDefinition* pcDefinition, const SFloat32Vec3* psPosition) const;
	float64				Vary(float64 fValue, float64 fVariation);
	bool				MakeRoom(CSoundDefinition* pcDefinition);
	bool				TakePlace(CPlayingSound* pcWaiting);
	void				Hear(void);
	CPlayingSound*		FindToGiveWay(CSoundDefinition* pcDefinition, ESoundGivesWay eGivesWay);
	CPlayingSound*		FindLeast(void);
	void				UpdateFades(float64 fSeconds);
	void				LowerMusic(void);
	void				PlaySilently(float64 fSeconds);
	void				RemoveFinished(void);
};


#endif // __SOUND_PLAYER_H__

