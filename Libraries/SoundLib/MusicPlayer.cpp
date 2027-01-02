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
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "PlayingSound.h"
#include "MusicPlayer.h"


//////////////////////////////////////////////////////////////////////////
//
// Playing through pMixer, NULL for none, in pGroup.
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::Init(Ptr<CSoundMixer> pMixer, Ptr<CSoundGroup> pGroup)
{
	PreInit();
	mpMixer = pMixer;
	mpGroup = pGroup;
	mpSong = NULL;
	mpVoice = NULL;
	mpFadingVoice = NULL;
	mcFade.Init(1.0);
	mbWaiting = false;
	mpWaitingSong = NULL;
	mfWaitingSeconds = 0.0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::Class(void)
{
	Transient();  //What's playing is made as the game goes: never saved.
	M_Pointer(mpMixer);
	M_Pointer(mpGroup);
	M_Pointer(mpSong);
	M_Pointer(mpVoice);
	M_Pointer(mpFadingVoice);
	U_Unknown(CSoundFade, mcFade);
	U_Bool(mbWaiting);
	M_Pointer(mpWaitingSong);
	U_Float64(mfWaitingSeconds);
}


//////////////////////////////////////////////////////////////////////////
//
// The voices are the mixer's to let go of.
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Cross-fades to pSong from its start, even if it's the one playing, or to
// quiet for NULL.  If a fade is going on it waits for it, in place of any
// already waiting.
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::Play(Ptr<CSongDefinition> pSong, float64 fFadeSeconds)
{
	if (IsFading())
	{
		mbWaiting = true;
		mpWaitingSong = pSong;
		mfWaitingSeconds = fFadeSeconds;
	}
	else
	{
		StartFade(pSong, fFadeSeconds);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::Stop(float64 fFadeSeconds)
{
	Play(NULL, fFadeSeconds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::Update(float64 fSeconds)
{
	if (mcFade.Update(fSeconds))
	{
		SetFades();
		if (!IsFading())
		{
			EndFade();
		}
	}
	if (mpVoice.IsNotNull() && mpVoice->IsFinished())
	{
		mpVoice = NULL;
		mpSong = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::StartFade(Ptr<CSongDefinition> pSong, float64 fFadeSeconds)
{
	uint32	uiSampleRate;

	mpFadingVoice = mpVoice;
	mpVoice = NULL;
	mpSong = pSong;
	mcFade.Init(0.0);
	mcFade.SetTarget(1.0, fFadeSeconds);

	if (pSong.IsNotNull())
	{
		uiSampleRate = mpMixer.IsNotNull() ? mpMixer->GetSampleRate() : SOUND_MIXER_DEFAULT_SAMPLE_RATE;
		mpVoice = pSong->MakeVoice(uiSampleRate);
		mpVoice->SetGroup(mpGroup);
		SetFades();
		if (mpMixer.IsNotNull())
		{
			mpMixer->AddVoice(mpVoice);
		}
	}
	if (!IsFading())
	{
		EndFade();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The gains' squares add up to one, so the power stays the same.
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::SetFades(void)
{
	float64		fAngle;

	fAngle = mcFade.GetValue() * (N_PI_64 / 2.0);
	if (mpVoice.IsNotNull())
	{
		mpVoice->SetFade((mcFade.GetValue() < 1.0) ? sin(fAngle) : 1.0);
	}
	if (mpFadingVoice.IsNotNull())
	{
		mpFadingVoice->SetFade((mcFade.GetValue() < 1.0) ? cos(fAngle) : 0.0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The old song is let go, over a moment as it's still heard if there was no
// time to fade it, and the song waiting starts its own fade.
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::EndFade(void)
{
	Ptr<CSongDefinition>	pSong;

	if (mpFadingVoice.IsNotNull())
	{
		mpFadingVoice->FadeOut(PLAYING_SOUND_STOP_MS);
		mpFadingVoice = NULL;
	}
	if (mbWaiting)
	{
		mbWaiting = false;
		pSong = mpWaitingSong;
		mpWaitingSong = NULL;
		StartFade(pSong, mfWaitingSeconds);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With no mixer: a song that's played once is mixed, and the mix thrown
// away, so that it ends.  One that loops needn't be.
//
//////////////////////////////////////////////////////////////////////////
void CMusicPlayer::PlaySilently(float64* pfLeft, float64* pfRight, float64* pfBlock, lsize uiFrames, uint32 uiSampleRate)
{
	if (mpVoice.IsNotNull() && !mpSong->IsLoop())
	{
		mpVoice->Mix(pfLeft, pfRight, pfBlock, uiFrames, uiSampleRate);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No song plays and none is fading or waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CMusicPlayer::IsQuiet(void) const
{
	return mpVoice.IsNull() && !IsFading() && !mbWaiting;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMusicPlayer::IsFading(void) const { return mcFade.IsFading(); }
Ptr<CSongDefinition> CMusicPlayer::GetSong(void) const { return mpSong; }
Ptr<CModuleVoice> CMusicPlayer::GetVoice(void) const { return mpVoice; }
Ptr<CModuleVoice> CMusicPlayer::GetFadingVoice(void) const { return mpFadingVoice; }

