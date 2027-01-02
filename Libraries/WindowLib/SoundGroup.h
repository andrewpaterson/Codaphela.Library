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
#ifndef __SOUND_GROUP_H__
#define __SOUND_GROUP_H__
#include "BaseLib/Chars.h"
#include "BaseLib/Mutex.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"


//What a group does to its voices, which the mixer's thread takes a copy of as it begins each one's block.
struct SSoundGroupControls
{
	//noinspection LockConsistency: each thread fills in one of its own (GetControls).
	float64		fVolume;
	//noinspection LockConsistency: each thread fills in one of its own (GetControls).
	float64		fFade;
	//noinspection LockConsistency: each thread fills in one of its own (GetControls).
	bool		bPaused;
};


//Voices turned down, faded and paused together, as a game's music or its effects are (CSoundVoice::SetGroup).  Its gain
//multiplies each voice's own, so it glides as theirs do, and a voice is paused if it is or its group is.  A group may be
//in another, its parent, which does the same to it.  Set at any time, on the window's thread.
//Design page: Docs/libraries/windowlib/sound.md
class CSoundGroup : public CObject
{
CONSTRUCTABLE(CSoundGroup);
DESTRUCTABLE(CSoundGroup);
protected:
	CChars					mszName;
	Ptr<CSoundGroup>		mpParent;			//NULL for none.
	SSoundGroupControls		msControls;			//Under mcControlsMutex.
	CMutex					mcControlsMutex;

public:
	void			Init(const char* szName, Ptr<CSoundGroup> pParent = NULL);
	void			Class(void) override;
	void			Free(void) override;

	void			SetVolume(float64 fVolume);
	float64			GetVolume(void) const;
	void			SetFade(float64 fFade);
	float64			GetFade(void) const;
	void			SetPaused(bool bPaused);
	bool			IsPaused(void) const;
	const char*		GetName(void) const;
	Ptr<CSoundGroup>	GetParent(void) const;

	void			GetControls(SSoundGroupControls* psControls);
};


#endif // __SOUND_GROUP_H__

