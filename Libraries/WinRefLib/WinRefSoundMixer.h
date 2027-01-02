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
#ifndef __WIN_REF_SOUND_MIXER_H__
#define __WIN_REF_SOUND_MIXER_H__
#include "BaseLib/ArrayTemplate.h"
#include "WindowLib/NativeSoundMixer.h"


typedef CArrayTemplate<int16>	CArraySoundSample;


//The reference sound output: it plays nothing, and keeps every frame written for a test to read.  On the W65C816 an
//array can't be longer than 64KB, so no more than that.  It says as many are queued as it is told to.  Made not to open,
//it's a host without a sound device.
class CWinRefSoundMixer : public CNativeSoundMixer
{
CONSTRUCTABLE(CWinRefSoundMixer);
protected:
	CArraySoundSample	maiWritten;		//Left and right pairs.
	lsize				muiQueuedFrames;
	bool				mbOpens;

public:
	void	Init(CSoundMixer* pcMixer, CNativeSoundFactory* pcSoundFactory, bool bOpens);
	void	Kill(void) override;

	bool	Open(uint32 uiSampleRate) override;
	void	Close(void) override;
	lsize	NumQueuedFrames(void) override;
	void	Write(int16* paiFrames, lsize uiFrames) override;

	void	SetQueuedFrames(lsize uiQueuedFrames);
	lsize	NumWrittenFrames(void) const;
	int16	GetLeft(lsize uiFrame);
	int16	GetRight(lsize uiFrame);
};


#endif // __WIN_REF_SOUND_MIXER_H__

