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
#ifndef __SOUND_GLIDE_H__
#define __SOUND_GLIDE_H__
#include "BaseLib/PrimitiveTypes.h"


//A gain on its way from one value to another in a straight line, a frame at a time, so that a change of volume isn't
//heard as a click.  Still, it multiplies by its value and nothing else.
//Design page: Docs/libraries/windowlib/sound.md
class CSoundGlide
{
protected:
	float64		mfValue;
	float64		mfTarget;
	float64		mfStep;			//Added each frame.
	lsize		muiFrames;		//Left until it is at its target.

public:
	void		Init(float64 fValue);

	void		SetTarget(float64 fTarget, lsize uiFrames);
	void		Multiply(float64* pfSamples, lsize uiFrames);
	void		Add(float64* pfDest, float64* pfSource, lsize uiFrames);

	float64		GetValue(void) const;
	float64		GetTarget(void) const;
	lsize		NumFrames(void) const;

protected:
	void		Advance(lsize uiFrames);
};


#endif // __SOUND_GLIDE_H__

