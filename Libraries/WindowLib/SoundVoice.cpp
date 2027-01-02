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
#include <math.h>
#include <string.h>
#include "BaseLib/ArrayElementNotFound.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/Numbers.h"
#include "StandardLib/ClassDefines.h"
#include "SoundVoice.h"


#define SOUND_VOICE_ROOT_TWO	1.41421356237309504880


//////////////////////////////////////////////////////////////////////////
//
// A voice as it was recorded, in the middle.
//
//////////////////////////////////////////////////////////////////////////
void SSoundControls::Init(void)
{
	fVolume = 1.0;
	fDistance = 1.0;
	fFade = 1.0;
	fPan = 0.0;
	fPitch = 1.0;
	bMono = false;
	bPaused = false;
	bFadeOut = false;
	uiFadeOutMs = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::Init(void)
{
	PreInit();
	msControls.Init();
	mcControlsMutex.Init();
	mpGroup = NULL;
	miFinished = 0;
	mbStarted = false;
	mfPlayingPitch = 1.0;
	mcLeft.Init(1.0);
	mcRight.Init(1.0);
	mcFadeOut.Init(1.0);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Unknown(SSoundControls, msControls);
	U_Unknown(CMutex, mcControlsMutex);
	M_Pointer(mpGroup);
	U_Int32(miFinished);
	U_Bool(mbStarted);
	U_Float64(mfPlayingPitch);
	U_Unknown(CSoundGlide, mcLeft);
	U_Unknown(CSoundGlide, mcRight);
	U_Unknown(CSoundGlide, mcFadeOut);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::Free(void)
{
	mcControlsMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The voice's next uiFrames are played into pfBlock, which has room for
// them left then right, and added to the mix at its gain and pan.  Paused,
// it plays only while its gain goes down, and then stays where it is.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::Mix(float64* pfLeft, float64* pfRight, float64* pfBlock, lsize uiFrames, uint32 uiSampleRate)
{
	SSoundControls	sControls;
	bool			bStereo;
	lsize			uiPlayed;
	float64*		pfBlockRight;

	GetControls(&sControls);
	if (sControls.bFadeOut && !mbStarted)
	{
		SetFinished();
	}
	if (IsFinished() || (uiFrames == 0) || (sControls.bPaused && !mbStarted))
	{
		return;
	}

	bStereo = IsStereo();
	uiPlayed = Glide(&sControls, bStereo, uiFrames, uiSampleRate);
	if (uiPlayed > 0)
	{
		pfBlockRight = &pfBlock[uiPlayed];
		mfPlayingPitch = sControls.fPitch;
		memset(pfBlock, 0, uiPlayed * 2 * sizeof(float64));
		if (IsSilent())
		{
			Skip(pfBlock, pfBlockRight, uiPlayed, uiSampleRate);
			if (sControls.bFadeOut)
			{
				SetFinished();
			}
			return;
		}
		Play(pfBlock, pfBlockRight, uiPlayed, uiSampleRate);
		if (sControls.bMono && bStereo)
		{
			FoldToMono(pfBlock, pfBlockRight, uiPlayed);
		}
		if (sControls.bFadeOut)
		{
			MultiplyFadeOut(pfBlock, pfBlockRight, uiPlayed);
		}
		mcLeft.Add(pfLeft, pfBlock, uiPlayed);
		mcRight.Add(pfRight, pfBlockRight, uiPlayed);
	}
	if (sControls.bFadeOut && ((mcFadeOut.NumFrames() == 0) || (uiPlayed == 0)))
	{
		SetFinished();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Goes on as far as Play would, for a voice that isn't heard.  One that
// can't without making its frames makes them, in a block that's then
// thrown away.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::Skip(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate)
{
	Play(pfLeft, pfRight, uiFrames, uiSampleRate);
}


//////////////////////////////////////////////////////////////////////////
//
// It has no gain, nor is on its way from or to any.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundVoice::IsSilent(void) const
{
	return (mcLeft.GetValue() == 0.0) && (mcLeft.GetTarget() == 0.0) && (mcRight.GetValue() == 0.0) && (mcRight.GetTarget() == 0.0);
}


//////////////////////////////////////////////////////////////////////////
//
// Sets where each side's gain goes, over the block or SOUND_VOICE_GLIDE_MS
// if that's longer.  Returns how many of uiFrames to play: all of them
// unless it's paused.
//
//////////////////////////////////////////////////////////////////////////
lsize CSoundVoice::Glide(SSoundControls* psControls, bool bStereo, lsize uiFrames, uint32 uiSampleRate)
{
	float64		fLeft;
	float64		fRight;
	float64		fGain;
	lsize		uiShortest;
	lsize		uiGlide;

	uiShortest = ((lsize)uiSampleRate * SOUND_VOICE_GLIDE_MS) / 1000;
	if (psControls->bFadeOut)
	{
		uiGlide = (lsize)(((uint64)uiSampleRate * psControls->uiFadeOutMs) / 1000);
		mcFadeOut.SetTarget(0.0, (uiGlide > 0) ? uiGlide : 1);
	}

	if (psControls->bPaused)
	{
		mcLeft.SetTarget(0.0, uiShortest);
		mcRight.SetTarget(0.0, uiShortest);
		uiGlide = mcLeft.NumFrames();
		if (mcRight.NumFrames() > uiGlide)
		{
			uiGlide = mcRight.NumFrames();
		}
		return (uiGlide < uiFrames) ? uiGlide : uiFrames;
	}

	GetPanGains(psControls->fPan, bStereo && !psControls->bMono, &fLeft, &fRight);
	fGain = psControls->fVolume * psControls->fDistance * psControls->fFade;
	if (mbStarted)
	{
		uiGlide = (uiFrames > uiShortest) ? uiFrames : uiShortest;
		mcLeft.SetTarget(fLeft * fGain, uiGlide);
		mcRight.SetTarget(fRight * fGain, uiGlide);
	}
	else
	{
		mcLeft.Init(fLeft * fGain);
		mcRight.Init(fRight * fGain);
		mbStarted = true;
	}
	return uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// Sets the gains that put a sound fPan of the way from the middle to a
// side.  A mono sound's keep its power the same all the way across (left
// squared plus right squared is 2.0), so it's as loud in the middle, where
// both are 1.0, as at the sides.  A stereo sound's turn the far side down.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::GetPanGains(float64 fPan, bool bStereo, float64* pfLeft, float64* pfRight)
{
	float64		fAngle;

	*pfLeft = 1.0;
	*pfRight = 1.0;
	if (fPan == 0.0)
	{
		return;
	}
	if (!bStereo)
	{
		fAngle = (fPan + 1.0) * (N_PI_64 / 4.0);
		*pfLeft = cos(fAngle) * SOUND_VOICE_ROOT_TWO;
		*pfRight = sin(fAngle) * SOUND_VOICE_ROOT_TWO;
	}
	else if (fPan > 0.0)
	{
		*pfLeft = 1.0 - fPan;
	}
	else
	{
		*pfRight = 1.0 + fPan;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both sides become the middle of the two.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::FoldToMono(float64* pfLeft, float64* pfRight, lsize uiFrames)
{
	lsize	i;

	for (i = 0; i < uiFrames; i++)
	{
		pfLeft[i] = (pfLeft[i] + pfRight[i]) * 0.5;
		pfRight[i] = pfLeft[i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both sides fade alike, so the left goes by a copy.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::MultiplyFadeOut(float64* pfLeft, float64* pfRight, lsize uiFrames)
{
	CSoundGlide		cFadeOut;

	cFadeOut = mcFadeOut;
	cFadeOut.Multiply(pfLeft, uiFrames);
	mcFadeOut.Multiply(pfRight, uiFrames);
}


//////////////////////////////////////////////////////////////////////////
//
// The channels a sound plays on the left and right speakers: its left
// and right channels, otherwise its mono channel, otherwise its first.
// A sound with only one of them plays it on both.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::GetStereoChannelIndices(CSound* pcSound, size* puiLeft, size* puiRight)
{
	size	uiLeft;
	size	uiRight;

	uiLeft = pcSound->GetIndexOfChannel(SOUND_LEFT);
	uiRight = pcSound->GetIndexOfChannel(SOUND_RIGHT);
	if (uiLeft == ARRAY_ELEMENT_NOT_FOUND)
	{
		uiLeft = uiRight;
	}
	if (uiLeft == ARRAY_ELEMENT_NOT_FOUND)
	{
		uiLeft = pcSound->GetIndexOfChannel(SOUND_MONO);
		if (uiLeft == ARRAY_ELEMENT_NOT_FOUND)
		{
			uiLeft = 0;
		}
	}
	if (uiRight == ARRAY_ELEMENT_NOT_FOUND)
	{
		uiRight = uiLeft;
	}
	*puiLeft = uiLeft;
	*puiRight = uiRight;
}


//////////////////////////////////////////////////////////////////////////
//
// Linear between the samples either side of fPosition; the sample after
// it must be there.
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundVoice::Interpolate(float64* pfSamples, float64 fPosition)
{
	lsize	uiIndex;
	float64	fFraction;

	uiIndex = (lsize)fPosition;
	fFraction = fPosition - (float64)uiIndex;
	return pfSamples[uiIndex] + (pfSamples[uiIndex + 1] - pfSamples[uiIndex]) * fFraction;
}


//////////////////////////////////////////////////////////////////////////
//
// The pan is kept between the two sides.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::SetPan(float64 fPan)
{
	SetControl(&msControls.fPan, fPan, -1.0, 1.0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::SetPitch(float64 fPitch)
{
	SetControl(&msControls.fPitch, fPitch, SOUND_VOICE_MIN_PITCH, SOUND_VOICE_MAX_PITCH);
}


//////////////////////////////////////////////////////////////////////////
//
// It goes down to nothing over uiMilliseconds and has then finished.  One
// that hasn't been heard yet, or is paused, finishes at the next block.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::FadeOut(uint32 uiMilliseconds)
{
	mcControlsMutex.Lock();
	if (!msControls.bFadeOut)
	{
		msControls.bFadeOut = true;
		msControls.uiFadeOutMs = uiMilliseconds;
	}
	mcControlsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// The control is set to fValue, kept between fMin and fMax.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::SetControl(float64* pfControl, float64 fValue, float64 fMin, float64 fMax)
{
	if (fValue < fMin)
	{
		fValue = fMin;
	}
	else if (fValue > fMax)
	{
		fValue = fMax;
	}
	mcControlsMutex.Lock();
	*pfControl = fValue;
	mcControlsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::SetControl(bool* pbControl, bool bValue)
{
	mcControlsMutex.Lock();
	*pbControl = bValue;
	mcControlsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// On the mixer's thread: a copy of them all, as they were at one moment, with
// what the voice's group does to them.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::GetControls(SSoundControls* psControls)
{
	SSoundGroupControls		sGroup;

	mcControlsMutex.Lock();
	*psControls = msControls;
	mcControlsMutex.Unlock();

	if (mpGroup.IsNotNull())
	{
		mpGroup->GetControls(&sGroup);
		psControls->fVolume *= sGroup.fVolume * sGroup.fFade;
		psControls->bPaused |= sGroup.bPaused;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only the window's thread changes the controls, so it reads them without
// the lock.
//
//////////////////////////////////////////////////////////////////////////
void CSoundVoice::SetVolume(float64 fVolume) { SetControl(&msControls.fVolume, fVolume, 0.0, SOUND_VOICE_MAX_GAIN); }
float64 CSoundVoice::GetVolume(void) const { return msControls.fVolume; }
void CSoundVoice::SetDistance(float64 fDistance) { SetControl(&msControls.fDistance, fDistance, 0.0, SOUND_VOICE_MAX_GAIN); }
float64 CSoundVoice::GetDistance(void) const { return msControls.fDistance; }
void CSoundVoice::SetFade(float64 fFade) { SetControl(&msControls.fFade, fFade, 0.0, SOUND_VOICE_MAX_GAIN); }
float64 CSoundVoice::GetFade(void) const { return msControls.fFade; }
float64 CSoundVoice::GetPan(void) const { return msControls.fPan; }
float64 CSoundVoice::GetPitch(void) const { return msControls.fPitch; }
void CSoundVoice::SetMono(bool bMono) { SetControl(&msControls.bMono, bMono); }
bool CSoundVoice::IsMono(void) const { return msControls.bMono; }
void CSoundVoice::SetPaused(bool bPaused) { SetControl(&msControls.bPaused, bPaused); }
bool CSoundVoice::IsPaused(void) const { return msControls.bPaused; }
void CSoundVoice::SetGroup(Ptr<CSoundGroup> pGroup) { mpGroup = pGroup; }
Ptr<CSoundGroup> CSoundVoice::GetGroup(void) const { return mpGroup; }
bool CSoundVoice::IsFadingOut(void) const { return msControls.bFadeOut; }
void CSoundVoice::Stop(void) { SetFinished(); }
void CSoundVoice::SetFinished(void) { AtomicStore(&miFinished, 1); }
bool CSoundVoice::IsFinished(void) const { return AtomicLoad(const_cast<int32*>(&miFinished)) != 0; }

