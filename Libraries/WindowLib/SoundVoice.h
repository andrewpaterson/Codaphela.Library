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
#ifndef __SOUND_VOICE_H__
#define __SOUND_VOICE_H__
#include "BaseLib/Mutex.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/Sound.h"
#include "SoundGlide.h"
#include "SoundGroup.h"


#define SOUND_VOICE_GLIDE_MS		5		//The least time a voice's gain takes to change.
#define SOUND_VOICE_MIN_PITCH		0.0625
#define SOUND_VOICE_MAX_PITCH		16.0
#define SOUND_VOICE_MAX_GAIN		16.0	//Of each of its three gains.


//What a voice is asked to do, which the mixer's thread takes a copy of as it begins a block.  The three gains are
//multiplied: they are apart so that a cross-fade, a change of volume and a sound that moves don't undo each other.
struct SSoundControls
{
	float64		fVolume;
	float64		fDistance;		//How much of it gets to the listener.
	float64		fFade;
	float64		fPan;			//-1.0 left, 0.0 the middle, 1.0 right.
	float64		fPitch;			//How much faster than it was recorded: 2.0 is an octave up.
	bool		bMono;			//A stereo sound's two sides are heard as one, from where the pan puts it.
	bool		bPaused;
	bool		bFadeOut;
	uint32		uiFadeOutMs;

	void	Init(void);
};


//One of the sounds a sound mixer plays, as a canvas draw is what a canvas shows.  Play adds the voice's next frames,
//at the mixer's sample rate and the voice's pitch, to a block the mixer gives it; Mix then puts the block in the mix at
//the voice's gain and pan, so every kind of voice has them.  One that can't be heard is moved on by Skip instead, so it
//costs little and is where it should be when it's heard again.  A voice that has finished is taken out of the mixer.
//
//The controls may be set at any time, on the window's thread, and are heard from the next block mixed: the gain glides
//there over the block, and over at least SOUND_VOICE_GLIDE_MS.  A voice starts at the gain it was given before its
//first block.  Stop is at once, which may click; FadeOut isn't.  In a group, the group's gain multiplies the voice's.
//
//Play is called on the mixer's thread, under its lock (see CSoundMixer), so it mustn't make, copy or let go of a
//Ptr, nor make or free objects: the object graph isn't safe to use from two threads.  It reads the voice's objects
//through their Ptrs' -> and raw pointers.
//Design page: Docs/libraries/windowlib/sound.md
class CSoundVoice : public CObject
{
CONSTRUCTABLE(CSoundVoice);
DESTRUCTABLE(CSoundVoice);
protected:
	SSoundControls		msControls;			//Under mcControlsMutex.
	CMutex				mcControlsMutex;	//Held only while the controls are set or copied, never while mixing.
	Ptr<CSoundGroup>	mpGroup;			//NULL for none.
	int32				miFinished;			//Read and written whole, by either thread.

	//The thread's that plays it: the mixer's, or its player's own when there's no mixer.
	//noinspection LockConsistency: only one thread plays a voice, the mixer's or its player's.
	bool			mbStarted;
	//noinspection LockConsistency: only one thread plays a voice, the mixer's or its player's.
	float64			mfPlayingPitch;
	//noinspection LockConsistency: only one thread plays a voice, the mixer's or its player's.
	CSoundGlide		mcLeft;
	//noinspection LockConsistency: only one thread plays a voice, the mixer's or its player's.
	CSoundGlide		mcRight;
	//noinspection LockConsistency: only one thread plays a voice, the mixer's or its player's.
	CSoundGlide		mcFadeOut;

public:
			void	Init(void);
			void	Class(void) override;
			void	Free(void) override;

	virtual void	Play(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate) =0;
	virtual void	Skip(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate);
	virtual bool	IsStereo(void) =0;  //On the mixer's thread: whether its two sides are different.
			void	Mix(float64* pfLeft, float64* pfRight, float64* pfBlock, lsize uiFrames, uint32 uiSampleRate);

			void	SetVolume(float64 fVolume);
			float64	GetVolume(void) const;
			void	SetDistance(float64 fDistance);
			float64	GetDistance(void) const;
			void	SetFade(float64 fFade);
			float64	GetFade(void) const;
			void	SetPan(float64 fPan);
			float64	GetPan(void) const;
			void	SetPitch(float64 fPitch);
			float64	GetPitch(void) const;
			void	SetMono(bool bMono);
			void	SetPaused(bool bPaused);
			bool	IsPaused(void) const;
			void	SetGroup(Ptr<CSoundGroup> pGroup);  //Before it's added to a mixer, or under the mixer's lock.
			Ptr<CSoundGroup>	GetGroup(void) const;
			void	FadeOut(uint32 uiMilliseconds);
			bool	IsFadingOut(void) const;
			void	Stop(void);
			bool	IsFinished(void) const;

	static	void	GetStereoChannelIndices(CSound* pcSound, size* puiLeft, size* puiRight);
	static	float64	Interpolate(float64* pfSamples, float64 fPosition);
	static	void	GetPanGains(float64 fPan, bool bStereo, float64* pfLeft, float64* pfRight);

protected:
			void	SetFinished(void);
			void	SetControl(float64* pfControl, float64 fValue, float64 fMin, float64 fMax);
			void	SetControl(bool* pbControl, bool bValue);
			void	GetControls(SSoundControls* psControls);
			bool	IsSilent(void) const;
			lsize	Glide(SSoundControls* psControls, bool bStereo, lsize uiFrames, uint32 uiSampleRate);
			void	MultiplyFadeOut(float64* pfLeft, float64* pfRight, lsize uiFrames);
	static	void	FoldToMono(float64* pfLeft, float64* pfRight, lsize uiFrames);
};


#endif // __SOUND_VOICE_H__

