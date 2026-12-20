/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __XM_PLAYER_H__
#define __XM_PLAYER_H__
#include "XMSong.h"
#include "ModPlayer.h"


#define XM_DEFAULT_SPEED			6
#define XM_DEFAULT_TEMPO			125
#define XM_MAX_GLOBAL_VOLUME		64
#define XM_FADEOUT_ONE				32768		//A note's fadeout volume before its key off.
#define XM_MAX_PERIOD				31999		//FastTracker 2's highest period.
#define XM_NUM_PERIODS				1936		//Ten octaves of 16 steps a semitone, and one semitone below them.
#define XM_FINAL_VOLUME_ONE			256			//A channel's final volume at full volume.
#define XM_MIX_BLOCK				256			//Frames mixed at a time.
#define XM_GAIN_ONE					16384		//A voice's gain of 1 (Q14).
#define XM_RAMP_UP_MICROSECONDS		363			//A gain going up is ramped over this long, and one going down over
#define XM_RAMP_DOWN_MICROSECONDS	952			//this long (libopenmpt's).
#define XM_MAX_SMOOTH_RAMP			2048		//A change within a playing note ramps over its tick, but no more frames than this.


//A sample the mixer plays: where it is in the bank, where it has got to and how loud each side is.  A voice's gains
//ramp to their targets, so changes of volume don't click.
struct SXMVoice
{
	bool		bPlaying;
	lsize		uiFirstFrame;		//The sample's cel in the bank.
	lsize		uiLength;
	lsize		uiLoopFrame;		//SOUND_CEL_NO_LOOP if the sample plays once.
	bool		bPingPong;
	bool		bBackwards;			//In a ping-pong loop, going back.
	uint64		uiPosition;			//Frames into the cel, 48.16.
	uint32		uiStep;				//Frames a frame of the mix, 16.16.
	int32		iLeft;				//The gains now, Q14 shifted up 16.
	int32		iRight;
	int32		iLeftTarget;		//The gains ramped to, Q14.
	int32		iRightTarget;
	int32		iLeftStep;			//Each frame's change while ramping, Q14 shifted up 16.
	int32		iRightStep;
	lsize		uiRampFrames;		//Frames of ramping left.
};


//Where an envelope is, as FastTracker 2 counts it: its tick, the point it is going to and its value (Q8).
struct SXMEnvelopeState
{
	int			iTick;
	size		uiPoint;
	int			iValue;
	int			iDelta;				//Added to the value each tick between points.
};


struct SXMChannel
{
	//The instrument and sample.
	size				uiInstrument;		//1 to 128, zero for none.
	size				uiSample;			//In the song's samples, XM_NO_SAMPLE for none.
	int					iNote;				//The last note, 1 to 96.
	int					iRelativeNote;
	int					iFineTune;			//-128 to 127.
	int					iSampleVolume;		//The sample's volume and pan, given to the channel by an instrument number.
	int					iSamplePan;

	//The note.
	int					iPeriod;			//As effects leave it.
	int					iOutPeriod;			//After arpeggio and vibrato.
	int					iFinalPeriod;		//After auto vibrato: what is played.
	int					iVolume;			//0 to 64.
	int					iOutVolume;			//After tremolo and tremor.
	int					iFinalVolume;		//0 to XM_FINAL_VOLUME_ONE, after envelope, fadeout and global volume.
	int					iPan;				//0 left to 255 right.
	int					iFinalPan;			//After the panning envelope.
	bool				bKeyOn;				//False after a key off: envelopes leave their sustain and the fadeout starts.
	int					iFadeout;			//XM_FADEOUT_ONE down to zero.
	int					iFadeoutSpeed;
	SXMEnvelopeState	sVolumeEnvelope;
	SXMEnvelopeState	sPanEnvelope;
	int					iAutoVibratoPosition;
	int					iAutoVibratoAmp;
	int					iAutoVibratoSweep;

	//The row's note and effects.
	SXMNote				sNote;
	uint8				uiVolumeColumn;
	uint8				uiEffect;
	uint8				uiParam;

	//What effects remember.
	int					iPortaUpSpeed;
	int					iPortaDownSpeed;
	int					iPortaTarget;
	int					iPortaDirection;	//0 at the target, 1 the period going up, 2 down.
	int					iPortaSpeed;
	bool				bGlissando;
	uint8				uiFinePortaUp;
	uint8				uiFinePortaDown;
	uint8				uiExtraFinePortaUp;
	uint8				uiExtraFinePortaDown;
	uint8				uiVolumeSlide;
	uint8				uiFineVolumeUp;
	uint8				uiFineVolumeDown;
	uint8				uiPanSlide;
	uint8				uiGlobalVolumeSlide;
	uint8				uiWaveControl;		//The vibrato's wave in the low nybble, the tremolo's in the high.
	int					iVibratoPosition;	//0 to 255.
	int					iVibratoSpeed;
	int					iVibratoDepth;
	int					iTremoloPosition;
	int					iTremoloSpeed;
	int					iTremoloDepth;
	uint8				uiSampleOffset;
	int					iRetrigCount;
	int					iRetrigSpeed;
	int					iRetrigVolume;
	uint8				uiTremorParam;
	uint8				uiTremorPosition;
	int					iLoopRow;
	int					iLoopCount;

	//What the mixer is told.
	bool				bTrigger;			//Start the sample again this tick,
	lsize				uiStartFrame;		//this far in.
	int					iMixPeriod;
	SXMVoice			sVoice;
	SXMVoice			sFade;				//The note before, fading out over the ramp frames.
};


//Where a sample is in the bank, found when the player starts so nothing playing needs the song's objects.
struct SXMSampleCel
{
	bool		bHasData;
	lsize		uiFirstFrame;
	lsize		uiLength;
	lsize		uiLoopFrame;
	bool		bPingPong;
};


//Plays a FastTracker 2 extended module as FastTracker 2 does: instruments with sample maps, volume and panning envelopes
//with sustain and loops, fadeout, auto vibrato, linear and Amiga frequencies, the volume column and every effect.  The
//song ends when it would play a row it has already played (outside a pattern loop) or at F00, unless it is set to loop.
//The mixer is fixed point: 16 bit samples, and Q14 gains ramped on every change (up over XM_RAMP_UP_MICROSECONDS, down over
//XM_RAMP_DOWN_MICROSECONDS, as libopenmpt does), the note before a new one fading out as a gain going down.  A sample that
//plays once holds its last frame at its end, which then dies away.
//Design page: Docs/libraries/supportlib/sound.md
class CXMPlayer
{
protected:
	CXMSong*			mpcSong;  //The caller keeps the song alive while it plays.
	uint32				muiSampleRate;
	EModInterpolation	meInterpolation;
	float64				mfGain;
	lsize				muiRampUpFrames;
	lsize				muiRampDownFrames;
	bool				mbLoop;

	int16*				mpiBank;			//The song's sample bank's own samples when they are 16 bit mono, otherwise a copy.
	bool				mbBankCopied;
	SXMSampleCel*		mpsCels;			//Each of the song's samples.
	uint16				mauiPeriods[XM_NUM_PERIODS];
	int32*				mpiMixLeft;
	int32*				mpiMixRight;
	SXMChannel			masChannels[XM_MAX_CHANNELS];

	size				muiOrder;
	size				muiRow;
	size				muiTick;			//Within the row, including pattern delay rows.
	size				muiSpeed;
	size				muiTempo;
	int					miGlobalVolume;
	size				muiPatternDelay;
	bool				mbBreak;
	size				muiBreakRow;
	bool				mbPositionJump;
	size				muiJumpOrder;
	bool				mbLoopJump;
	size				muiLoopRow;
	bool				mbFinished;
	bool				mbStarted;
	uint8*				mpuiPlayedRows;		//One for each order and row played.

	lsize				muiTickFrames;		//Frames of the current tick still to mix.
	int32				miClickLeft;		//What voices that came to their samples' ends were playing (Q8), dying away
	int32				miClickRight;		//by a 256th a frame so their ends don't click (libopenmpt's click removal).
	lsize				muiFramesPlayed;

public:
	void			Init(Ptr<CXMSong> pSong, uint32 uiSampleRate = 44100, EModInterpolation eInterpolation = MI_Linear);
	void			Kill(void);

	void			Restart(void);
	void			SetLooping(bool bLoop);
	void			SetVolumeRamping(bool bRamp);
	void			SetGain(float64 fGain);
	lsize			Render(float64* pfStereo, lsize uiNumFrames);
	lsize			Render(int16* piStereo, lsize uiNumFrames);
	//noinspection UnusedLibraryFunction: library API: tests and other programs call it, which the analysed solutions don't build.
	Ptr<CSound>		RenderSong(ELifetime eLifetime, EPrimitiveType eType = PT_int16, lsize uiMaxFrames = 0);
	lsize			SkipTick(void);

	bool			IsFinished(void) const;
	size			GetOrder(void) const;
	size			GetRow(void) const;
	size			GetTick(void) const;
	size			GetSpeed(void) const;
	size			GetTempo(void) const;
	int				GetGlobalVolume(void) const;
	lsize			GetFramesPlayed(void) const;
	SXMChannel*		GetChannel(size uiChannel);
	size			NumChannels(void) const;
	uint32			GetSampleRate(void) const;

	int				GetNotePeriod(int iNote, int iFineTune);
	float64			GetFrequency(int iPeriod);

protected:
	void			MakeBank(void);
	void			StartTick(void);
	void			EndSong(void);
	void			NextRow(void);
	void			ProcessRow(void);
	void			ProcessTickEffects(void);
	void			NewNote(SXMChannel* psChannel, SXMNote* psNote);
	void			StartTone(SXMChannel* psChannel, int iNote, uint8 uiEffect, uint8 uiParam);
	void			FixTonePorta(SXMChannel* psChannel, int iNote, size uiInstrument);
	void			ResetVolumes(SXMChannel* psChannel);
	void			TriggerInstrument(SXMChannel* psChannel);
	void			KeyOff(SXMChannel* psChannel);
	void			VolumeColumnTickZero(SXMChannel* psChannel);
	void			EffectTickZero(SXMChannel* psChannel);
	void			ExtendedTickZero(SXMChannel* psChannel, int iCommand, int iValue);
	void			VolumeColumnTick(SXMChannel* psChannel);
	void			EffectTick(SXMChannel* psChannel, int iTick);
	void			DelayedNote(SXMChannel* psChannel);
	void			VolumeSlide(SXMChannel* psChannel);
	void			TonePorta(SXMChannel* psChannel);
	void			Vibrato(SXMChannel* psChannel);
	void			Tremolo(SXMChannel* psChannel);
	void			Tremor(SXMChannel* psChannel);
	void			MultiRetrig(SXMChannel* psChannel);
	int				RelocatePeriod(SXMChannel* psChannel, int iPeriod, int iSemitones);
	void			SetEnvelopePosition(SXMEnvelopeState* psState, SXMEnvelope* psEnvelope, int iTick);
	int				EnvelopeTick(SXMEnvelopeState* psState, SXMEnvelope* psEnvelope, bool bKeyOn);
	void			UpdateEnvelopes(SXMChannel* psChannel);
	void			UpdateVoice(SXMChannel* psChannel);
	void			SetVoiceGains(SXMVoice* psVoice, int32 iLeft, int32 iRight, bool bSmooth);
	lsize			RenderMix(lsize uiNumFrames);
	void			Mix(lsize uiFirstFrame, lsize uiNumFrames);
	void			MixVoice(SXMVoice* psVoice, lsize uiFirstFrame, lsize uiNumFrames, bool bFade);
	void			MixClick(int32* piClick, int32* piMix, lsize uiNumFrames);
	int32			GetFrame(SXMVoice* psVoice, lsize uiFrame);
};


#endif // __XM_PLAYER_H__

