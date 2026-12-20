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
#ifndef __MOD_PLAYER_H__
#define __MOD_PLAYER_H__
#include "ModSong.h"
#include "ModMixer.h"


#define MOD_PAULA_CLOCK_PAL			7093789.2	//The PAL Amiga's clock.  A sample at period p plays at clock / (2 * p) Hz.
#define MOD_DEFAULT_SPEED			6			//Ticks a row.
#define MOD_DEFAULT_TEMPO			125			//Beats a minute; a tick is 2.5 / tempo seconds.
#define MOD_MIN_PERIOD				113			//B-3, the highest note ProTracker slides to.
#define MOD_MAX_PERIOD				856			//C-1, the lowest.

//The mixer is fixed point, so it is the same and fast enough on every target (the W65C816 and 65C64 have no floating
//point hardware): samples are Q8 (an 8 bit sample shifted up 8), gains Q12 (4096 is 1), positions frames and a 16 bit
//fraction.  A frame of the mix is 16 bits: the sum of each channel's sample * gain >> MOD_MIX_SHIFT (ModMixer.h), so
//MOD_MIX_ONE is full scale.  The gains of all the channels (2 / channels each, at most) add up to at most 2.0, which
//keeps the sum in 16 bits.  8 bit samples played nearest (a MOD's, as the Amiga plays them) are mixed through tables
//of sample * gain (ModMixNearest8).
#define MOD_GAIN_ONE				4096
#define MOD_MIX_ONE					((int32)128 * 256 * MOD_GAIN_ONE >> MOD_MIX_SHIFT)


enum EModInterpolation
{
	MI_Nearest,		//What the Amiga does.
	MI_Linear,
};


struct SModChannel
{
	//The sample playing.
	size		uiSample;			//1 to 31, zero for none.
	bool		bHasData;
	lsize		uiFirstFrame;		//The sample's cel in the bank.
	lsize		uiLength;
	lsize		uiLoopFrame;		//SOUND_CEL_NO_LOOP if the sample plays once.
	bool		bPlaying;
	lsize		uiPosition;			//Frames into the cel,
	uint16		uiFraction;			//and the fraction of a frame (65536ths).

	//The note.
	int			iPeriod;
	int			iVolume;			//0 to 64.
	int			iFineTune;			//-8 to 7.
	float64		fPan;				//-1 left to 1 right.

	//What this tick plays, after arpeggio, vibrato and tremolo.
	int			iOutPeriod;
	int			iOutVolume;

	//The mixer's step and gains, worked out again when the period, volume or pan they came from change.
	int			iMixPeriod;
	uint32		uiStep;				//Frames a frame of the mix, 16.16.
	float64		fMixPan;
	uint32		uiPanLeft;			//Each side's gain for a volume of 1, Q8.
	uint32		uiPanRight;
	int			iMixVolume;
	int16		iLeft;				//The gains, Q12.
	int16		iRight;
	int16		iTableLeft;			//The gains the channel's gain tables hold, -1 for none.
	int16		iTableRight;

	//Effects.
	uint8		uiEffect;
	uint8		uiParam;
	int			iPortaTarget;
	int			iPortaSpeed;
	int			iVibratoPosition;
	int			iVibratoSpeed;
	int			iVibratoDepth;
	int			iVibratoWave;
	int			iTremoloPosition;
	int			iTremoloSpeed;
	int			iTremoloDepth;
	int			iTremoloWave;
	lsize		uiSampleOffset;
	int			iLoopRow;
	int			iLoopCount;
	SModNote	sDelayedNote;
};


//Where a sample is in the bank, found when the player starts so nothing playing needs the song's objects.
struct SModSampleCel
{
	bool		bHasData;
	lsize		uiFirstFrame;
	lsize		uiLength;
	lsize		uiLoopFrame;
};


//Plays a ProTracker module the way ProTracker 2 does: speed and tempo (CIA) timing, the ProTracker period table and every
//effect (arpeggio, slides, tone portamento, vibrato, tremolo, sample offset, volume slides, jumps, breaks, pattern loops and
//delays, retriggers, note cuts and delays, fine slides and finetune), plus 8xx and E8x panning which ProTracker ignores.
//Channels are panned left, right, right, left as on the Amiga, scaled by the stereo separation.  The song ends when it
//would play a row it has already played (outside a pattern loop), or at F00, unless it is set to loop.
//Design page: Docs/libraries/supportlib/sound.md
class CModPlayer
{
protected:
	CModSong*			mpcSong;  //The caller keeps the song alive while it plays.
	uint32				muiSampleRate;
	EModInterpolation	meInterpolation;
	float64				mfStereoSeparation;
	float64				mfGain;

	int8*				mpiBank8;			//The song's sample bank's own samples when they are 8 bit mono (a MOD's are), read as they are
	int16*				mpiBank16;			//mixed, otherwise the bank as 16 bit samples.
	SModMix*			mpsMix;
	SModGainTable*		mpsGainTables;		//Each channel's left and right gain tables.
	uint32				muiStepNumerator;	//A period's step (16.16) is this / the period.
	SModChannel			masChannels[MOD_MAX_CHANNELS];
	SModSampleCel		masCels[MOD_MAX_SAMPLES + 1];	//Each sample's cel, 1 to 31.
	bool				mbLoop;

	size				muiOrder;
	size				muiRow;
	size				muiTick;			//Within the row, including pattern delay rows.
	size				muiSpeed;
	size				muiTempo;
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

	float64				mfFramesPerTick;
	lsize				muiTickFrames;		//Frames of the current tick still to mix.
	float64				mfFrameRemainder;
	lsize				muiFramesPlayed;

public:
	void			Init(Ptr<CModSong> pSong, uint32 uiSampleRate = 44100, EModInterpolation eInterpolation = MI_Linear, float64 fStereoSeparation = 1.0);
	void			Kill(void);

	void			Restart(void);
	void			SetLooping(bool bLoop);
	lsize			Render(float64* pfStereo, lsize uiNumFrames);
	lsize			Render(int16* piStereo, lsize uiNumFrames);
	lsize			Render8(SModUnsigned8* psOut, lsize uiNumFrames);
	//noinspection UnusedLibraryFunction: library API: tests and other programs call it, which the analysed solutions don't build.
	Ptr<CSound>		RenderSong(ELifetime eLifetime, EPrimitiveType eType = PT_int16, lsize uiMaxFrames = 0);
	lsize			SkipTick(void);

	bool			IsFinished(void) const;
	size			GetOrder(void) const;
	size			GetRow(void) const;
	size			GetTick(void) const;
	size			GetSpeed(void) const;
	size			GetTempo(void) const;
	lsize			GetFramesPlayed(void) const;
	SModChannel*	GetChannel(size uiChannel);
	size			NumChannels(void) const;

	static int		GetFineTunedPeriod(int iPeriod, int iFineTune);
	static int		GetArpeggioPeriod(int iPeriod, int iFineTune, int iSemitones);

protected:
	void			FindCels(void);
	void			StartTick(void);
	void			ProcessRow(void);
	void			ProcessTickEffects(void);
	void			NextRow(void);
	void			PlayNote(SModChannel* psChannel, SModNote* psNote, bool bStart);
	void			StartSample(SModChannel* psChannel, lsize uiOffset);
	void			SetSample(SModChannel* psChannel, size uiSample);
	void			ExtendedTickZero(SModChannel* psChannel, int iCommand, int iValue);
	void			VolumeSlide(SModChannel* psChannel, int iParam);
	void			TonePortamento(SModChannel* psChannel);
	void			Vibrato(SModChannel* psChannel);
	void			Tremolo(SModChannel* psChannel);
	int				GetWave(int iWave, int iPosition);
	lsize			RenderMix(SModMix* psMix, lsize uiNumFrames);
	void			Mix(SModMix* psMix, uint16 uiFirstFrame, uint16 uiNumFrames);
	void			UpdateMix(SModChannel* psChannel);
	void			MixNearest8(SModChannel* psChannel, SModMix* psMix, uint16 uiFirstFrame, uint16 uiNumFrames);
	void			MixNearest8Side(SModChannel* psChannel, SModMixSide* psMix, SModGainTable* psGains, uint16 uiFirstFrame, uint16 uiNumFrames, lsize* puiPosition, uint16* puiFraction, bool* pbPlaying);
	void			MixSamples(SModChannel* psChannel, SModMix* psMix, uint16 uiFirstFrame, uint16 uiNumFrames);
	int32			GetSampleAt(SModChannel* psChannel, lsize uiFrame);
	int32			GetBankSample(SModChannel* psChannel, lsize uiFrame);
};


#endif // __MOD_PLAYER_H__

