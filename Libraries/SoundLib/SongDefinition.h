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
#ifndef __SONG_DEFINITION_H__
#define __SONG_DEFINITION_H__
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/ModSong.h"
#include "SupportLib/XMSong.h"
#include "WindowLib/ModuleVoice.h"


//One of a game's songs, a MOD or an XM, and how it's played.  A CSoundBank reads them from a file, or a program makes
//its own.
//Design page: Docs/libraries/soundlib/music.md
class CSongDefinition : public CObject
{
CONSTRUCTABLE(CSongDefinition);
DESTRUCTABLE(CSongDefinition);
protected:
	CChars				mszName;
	Ptr<CModSong>		mpModSong;		//One of the two songs is played.
	Ptr<CXMSong>		mpXMSong;
	float64				mfVolume;
	bool				mbLoop;

public:
	void				Init(const char* szName, Ptr<CModSong> pSong);
	void				Init(const char* szName, Ptr<CXMSong> pSong);
	void				Class(void) override;
	void				Free(void) override;

	Ptr<CModuleVoice>	MakeVoice(uint32 uiSampleRate);

	const char*			GetName(void) const;
	void				SetVolume(float64 fVolume);
	float64				GetVolume(void) const;
	void				SetLoop(bool bLoop);
	bool				IsLoop(void) const;

protected:
	void				PrivateInit(const char* szName);
};


#endif // __SONG_DEFINITION_H__

