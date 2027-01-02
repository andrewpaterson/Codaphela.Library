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
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "PlayingSound.h"


//////////////////////////////////////////////////////////////////////////
//
// bMerges is false for a sound the game holds: another made part of it
// would stop and move with it.
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::Init(Ptr<CSoundDefinition> pDefinition, Ptr<CSoundCelVoice> pVoice, int64 iStarted, float64 fPlayVolume, float64 fPlayPitch, float64 fVolume, bool bMerges)
{
	PreInit();
	mpDefinition = pDefinition;
	mpVoice = pVoice;
	miStarted = iStarted;
	mfPlayVolume = fPlayVolume;
	mfPlayPitch = fPlayPitch;
	mfVolume = 1.0;
	mfPitch = 1.0;
	mfPower = fVolume * fVolume;
	mfLoudestCopy = fVolume;
	mbMerges = bMerges;
	UpdateVolume();
	UpdatePitch();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::Class(void)
{
	Transient();  //What's playing is made as the game goes: never saved.
	M_Pointer(mpDefinition);
	M_Pointer(mpVoice);
	U_Int64(miStarted);
	U_Float64(mfPlayVolume);
	U_Float64(mfPlayPitch);
	U_Float64(mfVolume);
	U_Float64(mfPitch);
	U_Float64(mfPower);
	U_Float64(mfLoudestCopy);
	U_Bool(mbMerges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::SetVolume(float64 fVolume)
{
	mfVolume = fVolume;
	UpdateVolume();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::SetPitch(float64 fPitch)
{
	mfPitch = fPitch;
	UpdatePitch();
}


//////////////////////////////////////////////////////////////////////////
//
// Different sounds' powers add up, not their heights, so two copies are 3
// dB louder and four 6 dB.  The most they come to is twice the loudest: a
// hundred at once would otherwise be ten times as loud as one.
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::UpdateVolume(void)
{
	float64		fCopies;

	fCopies = fmin(sqrt(mfPower), mfLoudestCopy * PLAYING_SOUND_MOST_COPIES_GAIN);
	mpVoice->SetVolume(mfPlayVolume * mfVolume * fCopies);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::UpdatePitch(void)
{
	mpVoice->SetPitch(mfPlayPitch * mfPitch);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcDefinition played at iTime is to be part of this one rather
// than another.
//
//////////////////////////////////////////////////////////////////////////
bool CPlayingSound::CanMerge(CSoundDefinition* pcDefinition, int64 iTime)
{
	return mbMerges && (&mpDefinition == pcDefinition) && IsPlaying() && (iTime - miStarted < (int64)pcDefinition->GetSettings()->uiGapMs * 1000);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::AddCopy(float64 fVolume)
{
	mfPower += fVolume * fVolume;
	mfLoudestCopy = fmax(mfLoudestCopy, fVolume);
	UpdateVolume();
}


//////////////////////////////////////////////////////////////////////////
//
// It's heard, or will be: it hasn't finished and isn't on its way out.
//
//////////////////////////////////////////////////////////////////////////
bool CPlayingSound::IsPlaying(void)
{
	return !mpVoice->IsFinished() && !mpVoice->IsFadingOut();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::SetPaused(bool bPaused) { mpVoice->SetPaused(bPaused); }
void CPlayingSound::Stop(void) { mpVoice->FadeOut(PLAYING_SOUND_STOP_MS); }
void CPlayingSound::FadeOut(uint32 uiMilliseconds) { mpVoice->FadeOut(uiMilliseconds); }
bool CPlayingSound::IsFinished(void) { return mpVoice->IsFinished(); }
float64 CPlayingSound::GetVolume(void) const { return mfVolume; }
float64 CPlayingSound::GetPitch(void) const { return mfPitch; }
float64 CPlayingSound::GetLoudness(void) { return mpVoice->GetVolume() * mpVoice->GetDistance(); }
Ptr<CSoundDefinition> CPlayingSound::GetDefinition(void) const { return mpDefinition; }
Ptr<CSoundCelVoice> CPlayingSound::GetVoice(void) const { return mpVoice; }

