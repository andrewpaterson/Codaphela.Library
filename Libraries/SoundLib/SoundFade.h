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
#ifndef __SOUND_FADE_H__
#define __SOUND_FADE_H__
#include "BaseLib/PrimitiveTypes.h"


//A value on its way to another in a straight line, moved on by the time given to Update: a song's fade, a group's, and
//how far the music is lowered.  A voice's own glide (CSoundGlide) joins up the steps it goes in.
//Design page: Docs/libraries/soundlib/music.md
class CSoundFade
{
protected:
	float64		mfValue;
	float64		mfTarget;
	float64		mfSeconds;		//Left to go: 0.0 when it's there.

public:
	void		Init(float64 fValue);

	void		SetTarget(float64 fTarget, float64 fSeconds);
	bool		Update(float64 fSeconds);

	bool		IsFading(void) const;
	float64		GetValue(void) const;
	float64		GetTarget(void) const;
};


#endif // __SOUND_FADE_H__

