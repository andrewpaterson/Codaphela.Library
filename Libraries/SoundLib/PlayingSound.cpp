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
	mbWaiting = false;
	mbPlaced = false;
	msPosition.Init(0.0f, 0.0f, 0.0f);
	msVelocity.Init(0.0f, 0.0f, 0.0f);
	msHeard.fDistance = 1.0;
	msHeard.fPan = 0.0;
	msHeard.fPitch = 1.0;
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
	U_Bool(mbWaiting);
	U_Bool(mbPlaced);
	U_Unknown(SFloat32Vec3, msPosition);
	U_Unknown(SFloat32Vec3, msVelocity);
	U_Unknown(SHeardSound, msHeard);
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
	mpVoice->SetPitch(mfPlayPitch * mfPitch * msHeard.fPitch);
}


//////////////////////////////////////////////////////////////////////////
//
// Where it is from now on: heard so from the player's next Update.  A
// stereo sound becomes one from that place.
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::SetPosition(const SFloat32Vec3* psPosition)
{
	msPosition = *psPosition;
	if (!mbPlaced)
	{
		mbPlaced = true;
		mpVoice->SetMono(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::Hear(const CSoundListener* pcListener)
{
	if (!mbPlaced)
	{
		return;
	}
	pcListener->Hear(&msPosition, &msVelocity, mpDefinition->GetSettings(), &msHeard);
	mpVoice->SetPan(msHeard.fPan);
	UpdatePitch();
	UpdateDistance();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::UpdateDistance(void)
{
	mpVoice->SetDistance(mbWaiting ? 0.0 : msHeard.fDistance);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::SetWaiting(bool bWaiting)
{
	mbWaiting = bWaiting;
	UpdateDistance();
}


//////////////////////////////////////////////////////////////////////////
//
// To another.  One that loops goes on unheard: an engine whose ship comes
// near again is then still running.
//
//////////////////////////////////////////////////////////////////////////
void CPlayingSound::GiveWay(void)
{
	if (mpDefinition->GetSettings()->bLoop)
	{
		SetWaiting(true);
	}
	else
	{
		Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcDefinition played at iTime, at psPosition or NULL for nowhere,
// is to be part of this one rather than another.
//
//////////////////////////////////////////////////////////////////////////
bool CPlayingSound::CanMerge(CSoundDefinition* pcDefinition, int64 iTime, const SFloat32Vec3* psPosition, const CSoundListener* pcListener)
{
	if (mbPlaced != (psPosition != NULL))
	{
		return false;
	}
	if (mbPlaced && !pcListener->AreTogether(&msPosition, psPosition, pcDefinition->GetSettings()))
	{
		return false;
	}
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
// It hasn't finished and isn't on its way out, though it may not be heard.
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
float64 CPlayingSound::GetLoudness(void) { return mpVoice->GetVolume() * msHeard.fDistance; }
void CPlayingSound::SetVelocity(const SFloat32Vec3* psVelocity) { msVelocity = *psVelocity; }
bool CPlayingSound::IsInRange(void) const { return msHeard.fDistance > 0.0; }
bool CPlayingSound::IsWaiting(void) const { return mbWaiting; }
bool CPlayingSound::IsHeard(void) { return IsPlaying() && IsInRange() && !mbWaiting; }
Ptr<CSoundDefinition> CPlayingSound::GetDefinition(void) const { return mpDefinition; }
Ptr<CSoundCelVoice> CPlayingSound::GetVoice(void) const { return mpVoice; }

