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
#include "WinRefSoundMixer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefSoundMixer::Init(CSoundMixer* pcMixer, CNativeSoundFactory* pcSoundFactory, bool bOpens)
{
	CNativeSoundMixer::Init(pcMixer, pcSoundFactory);
	maiWritten.Init();
	muiQueuedFrames = 0;
	mbOpens = bOpens;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefSoundMixer::Kill(void)
{
	maiWritten.Kill();
	CNativeSoundMixer::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWinRefSoundMixer::Open(uint32 uiSampleRate)
{
	if (mbOpens)
	{
		muiSampleRate = uiSampleRate;
	}
	return mbOpens;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefSoundMixer::Close(void)
{
	muiSampleRate = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWinRefSoundMixer::Write(int16* paiFrames, lsize uiFrames)
{
	maiWritten.InsertBlockAfterEnd(paiFrames, (size)uiFrames * 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CWinRefSoundMixer::NumQueuedFrames(void) { return muiQueuedFrames; }
void CWinRefSoundMixer::SetQueuedFrames(lsize uiQueuedFrames) { muiQueuedFrames = uiQueuedFrames; }
lsize CWinRefSoundMixer::NumWrittenFrames(void) const { return maiWritten.NumElements() / 2; }
int16 CWinRefSoundMixer::GetLeft(lsize uiFrame) { return *maiWritten.Get((size)uiFrame * 2); }
int16 CWinRefSoundMixer::GetRight(lsize uiFrame) { return *maiWritten.Get((size)uiFrame * 2 + 1); }

