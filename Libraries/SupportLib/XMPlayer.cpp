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
#include <math.h>
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "XMPlayer.h"


#define XM_RENDER_BLOCK			4096
#define XM_MAX_SONG_MINUTES		30
#define XM_PLAYED_ROWS			((lsize)XM_MAX_ORDERS * XM_MAX_ROWS)  //65536: more than a 16 bit int or size holds.
#define XM_DEFAULT_GAIN			0.375		//libopenmpt's level.
#define XM_MAX_GAIN				32767		//A voice's gain stays under 2 (Q14) so it fits 32 bits shifted up 16.
#define XM_LINEAR_PERIOD_C4		4608		//Linear and Amiga periods of C-4, which plays a sample at its own rate (8363 Hz).
#define XM_AMIGA_PERIOD_C4		1712
#define XM_C4_RATE				8363.0
#define XM_PERIOD_INDEX_C4		784			//The period table's C-4 at finetune 0.


//ProTracker's vibrato and tremolo sine, which FastTracker 2 uses too: half a cycle.
static const uint8 gauiXMVibratoSine[32] =
{
	0x00, 0x18, 0x31, 0x4A, 0x61, 0x78, 0x8D, 0xA1,
	0xB4, 0xC5, 0xD4, 0xE0, 0xEB, 0xF4, 0xFA, 0xFD,
	0xFF, 0xFD, 0xFA, 0xF4, 0xEB, 0xE0, 0xD4, 0xC5,
	0xB4, 0xA1, 0x8D, 0x78, 0x61, 0x4A, 0x31, 0x18
};


//FastTracker 2's auto vibrato sine: a whole cycle, starting downwards.
static const int8 gaiXMAutoVibratoSine[256] =
{
	0, -2, -3, -5, -6, -8, -9, -11, -12, -14, -16, -17, -19, -20, -22, -23,
	-24, -26, -27, -29, -30, -32, -33, -34, -36, -37, -38, -39, -41, -42, -43, -44,
	-45, -46, -47, -48, -49, -50, -51, -52, -53, -54, -55, -56, -56, -57, -58, -59,
	-59, -60, -60, -61, -61, -62, -62, -62, -63, -63, -63, -64, -64, -64, -64, -64,
	-64, -64, -64, -64, -64, -64, -63, -63, -63, -62, -62, -62, -61, -61, -60, -60,
	-59, -59, -58, -57, -56, -56, -55, -54, -53, -52, -51, -50, -49, -48, -47, -46,
	-45, -44, -43, -42, -41, -39, -38, -37, -36, -34, -33, -32, -30, -29, -27, -26,
	-24, -23, -22, -20, -19, -17, -16, -14, -12, -11, -9, -8, -6, -5, -3, -2,
	0, 2, 3, 5, 6, 8, 9, 11, 12, 14, 16, 17, 19, 20, 22, 23,
	24, 26, 27, 29, 30, 32, 33, 34, 36, 37, 38, 39, 41, 42, 43, 44,
	45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 56, 57, 58, 59,
	59, 60, 60, 61, 61, 62, 62, 62, 63, 63, 63, 64, 64, 64, 64, 64,
	64, 64, 64, 64, 64, 64, 63, 63, 63, 62, 62, 62, 61, 61, 60, 60,
	59, 59, 58, 57, 56, 56, 55, 54, 53, 52, 51, 50, 49, 48, 47, 46,
	45, 44, 43, 42, 41, 39, 38, 37, 36, 34, 33, 32, 30, 29, 27, 26,
	24, 23, 22, 20, 19, 17, 16, 14, 12, 11, 9, 8, 6, 5, 3, 2,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int XMClampVolume(int iVolume)
{
	return iVolume < 0 ? 0 : (iVolume > 64 ? 64 : iVolume);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int XMClampPan(int iPan)
{
	return iPan < 0 ? 0 : (iPan > 255 ? 255 : iPan);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void XMSlideVolume(SXMChannel* psChannel, int iBy)
{
	psChannel->iVolume = XMClampVolume(psChannel->iVolume + iBy);
	psChannel->iOutVolume = psChannel->iVolume;
}


//////////////////////////////////////////////////////////////////////////
//
// A finetune (-128 to 127) in the period table's sixteenths of a
// semitone, rounded down: -16 to 15.
//
//////////////////////////////////////////////////////////////////////////
int XMFineTuneStep(int iFineTune)
{
	return (iFineTune + 128) / 8 - 16;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::Init(Ptr<CXMSong> pSong, uint32 uiSampleRate, EModInterpolation eInterpolation)
{
	size	i;
	float64	fPeriod;

	mpcSong = &pSong;
	muiSampleRate = uiSampleRate;
	meInterpolation = eInterpolation;
	mfGain = XM_DEFAULT_GAIN;
	mbLoop = false;
	SetVolumeRamping(true);

	//Index i is note i / 16 (C-0 is 1) a sixteenth of a semitone at a time, from a semitone below C-0.
	for (i = 0; i < XM_NUM_PERIODS; i++)
	{
		if (pSong->IsLinear())
		{
			mauiPeriods[i] = (uint16)(XM_LINEAR_PERIOD_C4 + (XM_PERIOD_INDEX_C4 - (int)i) * 4);
		}
		else
		{
			fPeriod = floor(XM_AMIGA_PERIOD_C4 * pow(2.0, (float64)(XM_PERIOD_INDEX_C4 - (int)i) / 192.0) + 0.5);
			mauiPeriods[i] = (uint16)(fPeriod > 65535.0 ? 65535.0 : fPeriod);
		}
	}

	MakeBank();
	mpiMixLeft = (int32*)malloc(sizeof(int32) * XM_MIX_BLOCK);
	mpiMixRight = (int32*)malloc(sizeof(int32) * XM_MIX_BLOCK);
	mpuiPlayedRows = (uint8*)malloc(XM_PLAYED_ROWS);
	Restart();
}


//////////////////////////////////////////////////////////////////////////
//
// Finds where each sample is in the bank, so the player needn't touch the
// song's objects while it plays (perhaps on another thread).  A 16 bit
// mono bank (an XM's) is read where it is; any other is copied as 16 bit
// samples.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::MakeBank(void)
{
	Ptr<CSoundCelGroup>	pGroup;
	Ptr<CSound>			pBank;
	Ptr<CSoundCel>		pCel;
	CChannel*			pcChannel;
	lsize				uiBankFrames;
	lsize				uiFrame;
	float64				fSample;
	size				i;
	SXMSample*			psSample;
	SXMSampleCel*		psCel;

	mpsCels = (SXMSampleCel*)malloc(sizeof(SXMSampleCel) * (mpcSong->NumSamples() + 1));
	memset(mpsCels, 0, sizeof(SXMSampleCel) * (mpcSong->NumSamples() + 1));
	mpiBank = NULL;
	mbBankCopied = false;

	pGroup = mpcSong->GetSampleBank();
	if (pGroup.IsNull())
	{
		return;
	}
	pBank = pGroup->GetSound();
	pcChannel = pBank->GetChannelAtIndex(0);
	if ((pcChannel != NULL) && (pcChannel->eType == PT_int16) && pcChannel->Is8BitAligned() && (pBank->GetFrameByteStride() == 2))
	{
		mpiBank = (int16*)((uint8*)pBank->GetData() + pcChannel->miByteOffset);
	}
	else
	{
		uiBankFrames = pBank->GetNumFrames();
		mpiBank = (int16*)malloc((lsize)sizeof(int16) * (uiBankFrames + 1));
		mbBankCopied = true;
		for (uiFrame = 0; uiFrame < uiBankFrames; uiFrame++)
		{
			fSample = pBank->GetSample(uiFrame, 0) * 32768.0;
			fSample = (fSample > 32767.0) ? 32767.0 : ((fSample < -32768.0) ? -32768.0 : fSample);
			mpiBank[uiFrame] = (int16)fSample;
		}
	}

	for (i = 0; i < mpcSong->NumSamples(); i++)
	{
		psSample = mpcSong->GetSample(i);
		psCel = &mpsCels[i];
		if (psSample->uiCel != XM_NO_CEL)
		{
			pCel = pGroup->GetCel(psSample->uiCel);
			if (pCel.IsNotNull() && (pCel->GetNumFrames() > 0))
			{
				psCel->bHasData = true;
				psCel->uiFirstFrame = pCel->GetFirstFrame();
				psCel->uiLength = pCel->GetNumFrames();
				psCel->uiLoopFrame = pCel->GetLoopFrame();
				psCel->bPingPong = psSample->bPingPong && (psCel->uiLoopFrame != SOUND_CEL_NO_LOOP);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Back to the start of the song, every channel silent.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the MOD and XM players share no base to write it once in.
void CXMPlayer::Restart(void)
{
	size			uiChannel;
	SXMChannel*		psChannel;

	memset(masChannels, 0, sizeof(masChannels));
	for (uiChannel = 0; uiChannel < XM_MAX_CHANNELS; uiChannel++)
	{
		psChannel = &masChannels[uiChannel];
		psChannel->uiSample = XM_NO_SAMPLE;
		psChannel->iPan = 128;
		psChannel->iFinalPan = 128;
		psChannel->iSamplePan = 128;
		psChannel->bKeyOn = true;
		psChannel->iFadeout = XM_FADEOUT_ONE;
		psChannel->iMixPeriod = -1;
		psChannel->sVolumeEnvelope.iTick = 0xFFFF;
		psChannel->sPanEnvelope.iTick = 0xFFFF;
	}

	muiOrder = 0;
	muiRow = 0;
	muiTick = 0;
	muiSpeed = mpcSong->GetSpeed() > 0 ? mpcSong->GetSpeed() : XM_DEFAULT_SPEED;
	muiTempo = mpcSong->GetTempo() >= 32 ? mpcSong->GetTempo() : XM_DEFAULT_TEMPO;
	miGlobalVolume = XM_MAX_GLOBAL_VOLUME;
	muiPatternDelay = 0;
	mbBreak = false;
	muiBreakRow = 0;
	mbPositionJump = false;
	muiJumpOrder = 0;
	mbLoopJump = false;
	muiLoopRow = 0;
	mbFinished = mpcSong->GetSongLength() == 0;
	mbStarted = false;
	memset(mpuiPlayedRows, 0, XM_PLAYED_ROWS);

	muiTickFrames = 0;
	muiFramesPlayed = 0;
	miClickLeft = 0;
	miClickRight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::Kill(void)
{
	if (mbBankCopied)
	{
		SafeFree(mpiBank);
	}
	mpiBank = NULL;
	SafeFree(mpsCels);
	SafeFree(mpiMixLeft);
	SafeFree(mpiMixRight);
	SafeFree(mpuiPlayedRows);
	mpcSong = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A looping song plays a row it has played before and goes on, and goes
// back to its restart order at F00, so it never finishes.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::SetLooping(bool bLoop)
{
	mbLoop = bLoop;
}


//////////////////////////////////////////////////////////////////////////
//
// Without ramping a change of volume is heard at once, and a note cuts off
// the note before.  Ramping is on to start with.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::SetVolumeRamping(bool bRamp)
{
	muiRampUpFrames = bRamp ? ((lsize)muiSampleRate * XM_RAMP_UP_MICROSECONDS + 500000) / 1000000 : 0;
	muiRampDownFrames = bRamp ? ((lsize)muiSampleRate * XM_RAMP_DOWN_MICROSECONDS + 500000) / 1000000 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The level of a channel playing at full volume, panned to one side.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::SetGain(float64 fGain)
{
	mfGain = fGain;
}


//////////////////////////////////////////////////////////////////////////
//
// Mixes uiNumFrames (at most XM_MIX_BLOCK) stereo frames into the mix.
// Returns the frames mixed, fewer if the song ended.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the MOD and XM players share no base to write it once in.
lsize CXMPlayer::RenderMix(lsize uiNumFrames)
{
	lsize	uiWritten;
	lsize	uiCount;

	uiWritten = 0;
	while (uiWritten < uiNumFrames)
	{
		if (muiTickFrames == 0)
		{
			StartTick();
			if (mbFinished)
			{
				break;
			}
			if (muiTickFrames == 0)
			{
				continue;
			}
		}

		uiCount = muiTickFrames;
		if (uiCount > uiNumFrames - uiWritten)
		{
			uiCount = uiNumFrames - uiWritten;
		}
		Mix(uiWritten, uiCount);
		muiTickFrames -= uiCount;
		uiWritten += uiCount;
	}
	muiFramesPlayed += uiWritten;
	return uiWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// Mixes uiNumFrames stereo frames (left, right) into pfStereo, 1.0 full
// scale (not clipped).  Returns the frames mixed, fewer if the song ended.
//
//////////////////////////////////////////////////////////////////////////
lsize CXMPlayer::Render(float64* pfStereo, lsize uiNumFrames)
{
	lsize	uiWritten;
	lsize	uiCount;
	lsize	uiMixed;
	lsize	i;

	uiWritten = 0;
	while (uiWritten < uiNumFrames)
	{
		uiCount = (uiNumFrames - uiWritten < XM_MIX_BLOCK) ? (uiNumFrames - uiWritten) : XM_MIX_BLOCK;
		uiMixed = RenderMix(uiCount);
		for (i = 0; i < uiMixed; i++)
		{
			pfStereo[(uiWritten + i) * 2] = (float64)mpiMixLeft[i] / 32768.0;
			pfStereo[(uiWritten + i) * 2 + 1] = (float64)mpiMixRight[i] / 32768.0;
		}
		uiWritten += uiMixed;
		if (uiMixed < uiCount)
		{
			break;
		}
	}
	return uiWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// Mixes uiNumFrames stereo frames (left, right) into piStereo, 16 bit
// full scale (clipped).  Returns the frames mixed, fewer if the song
// ended.
//
//////////////////////////////////////////////////////////////////////////
lsize CXMPlayer::Render(int16* piStereo, lsize uiNumFrames)
{
	lsize	uiWritten;
	lsize	uiCount;
	lsize	uiMixed;
	lsize	i;
	int32	iLeft;
	int32	iRight;

	uiWritten = 0;
	while (uiWritten < uiNumFrames)
	{
		uiCount = (uiNumFrames - uiWritten < XM_MIX_BLOCK) ? (uiNumFrames - uiWritten) : XM_MIX_BLOCK;
		uiMixed = RenderMix(uiCount);
		for (i = 0; i < uiMixed; i++)
		{
			iLeft = mpiMixLeft[i];
			iRight = mpiMixRight[i];
			piStereo[(uiWritten + i) * 2] = (int16)((iLeft > 32767) ? 32767 : ((iLeft < -32768) ? -32768 : iLeft));
			piStereo[(uiWritten + i) * 2 + 1] = (int16)((iRight > 32767) ? 32767 : ((iRight < -32768) ? -32768 : iRight));
		}
		uiWritten += uiMixed;
		if (uiMixed < uiCount)
		{
			break;
		}
	}
	return uiWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// The whole song (from its start, at most uiMaxFrames, or
// XM_MAX_SONG_MINUTES if 0) as a sound of eType samples, played once even
// if the player loops.  The song is played through without mixing first to
// find its length.  NULL if there isn't the memory.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the MOD and XM players share no base to write it once in.
Ptr<CSound> CXMPlayer::RenderSong(ELifetime eLifetime, EPrimitiveType eType, lsize uiMaxFrames)
{
	float64*	pfStereo;
	float64*	pfChannel;
	lsize		uiFrames;
	lsize		uiRendered;
	lsize		uiCount;
	bool		bEnded;
	bool		bLoop;
	size		uiRequest;
	size		i;
	size		c;
	Ptr<CSound>	pSound;

	if (uiMaxFrames == 0)
	{
		uiMaxFrames = (lsize)muiSampleRate * 60 * XM_MAX_SONG_MINUTES;
	}
	bLoop = mbLoop;
	mbLoop = false;

	Restart();
	uiFrames = 0;
	bEnded = false;
	while (uiFrames < uiMaxFrames)
	{
		uiCount = SkipTick();
		if (uiCount == 0)
		{
			bEnded = true;
			break;
		}
		uiFrames += uiCount;
	}
	if (uiFrames > uiMaxFrames)
	{
		uiFrames = uiMaxFrames;
	}
	Restart();

	pSound = OLMalloc<CSound>(eLifetime, muiSampleRate, uiFrames, eType, SOUND_LEFT, SOUND_RIGHT, CHANNEL_STOP);
	pfStereo = (float64*)malloc((lsize)sizeof(float64) * 2 * XM_RENDER_BLOCK);
	pfChannel = (float64*)malloc((lsize)sizeof(float64) * XM_RENDER_BLOCK);
	if ((pfStereo == NULL) || (pfChannel == NULL) || ((uiFrames > 0) && (pSound->GetData() == NULL)))
	{
		SafeFree(pfStereo);
		SafeFree(pfChannel);
		mbLoop = bLoop;
		return NULL;
	}

	uiRendered = 0;
	while (uiRendered < uiFrames)
	{
		uiRequest = (uiFrames - uiRendered < XM_RENDER_BLOCK) ? (size)(uiFrames - uiRendered) : XM_RENDER_BLOCK;
		uiCount = Render(pfStereo, uiRequest);
		for (c = 0; c < 2; c++)
		{
			for (i = 0; i < (size)uiCount; i++)
			{
				pfChannel[i] = pfStereo[i * 2 + c];
			}
			pSound->SetSamples(c, uiRendered, uiCount, pfChannel);
		}
		uiRendered += uiCount;
		if (uiCount < uiRequest)
		{
			break;
		}
	}
	if (bEnded)
	{
		//The song's last tick is mixed; it ends at the next (IsFinished).
		SkipTick();
	}
	free(pfChannel);
	free(pfStereo);
	mbLoop = bLoop;
	return pSound;
}


//////////////////////////////////////////////////////////////////////////
//
// Plays the next tick without mixing it.  Returns its frames, zero if the
// song has ended.
//
//////////////////////////////////////////////////////////////////////////
lsize CXMPlayer::SkipTick(void)
{
	lsize	uiFrames;

	StartTick();
	if (mbFinished)
	{
		return 0;
	}
	uiFrames = muiTickFrames;
	muiTickFrames = 0;
	muiFramesPlayed += uiFrames;
	return uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves on to the next tick (unless this is the first) and plays it: the
// notes and tick 0 effects of a new row, otherwise the other ticks'
// effects, then every channel's envelopes and auto vibrato.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the MOD and XM players share no base to write it once in.
void CXMPlayer::StartTick(void)
{
	size	uiChannel;

	if (mbFinished)
	{
		return;
	}

	if (mbStarted)
	{
		muiTick++;
		if (muiTick >= muiSpeed * (1 + muiPatternDelay))
		{
			NextRow();
		}
	}
	mbStarted = true;

	if (muiTick == 0)
	{
		ProcessRow();
		if (mbFinished)
		{
			return;
		}
	}
	else
	{
		ProcessTickEffects();
	}

	//A tick is a whole number of frames, as in FastTracker 2: the rate * 5 / (2 * the tempo), rounded down.  The voices'
	//smooth ramps last the tick.
	muiTickFrames = ((lsize)muiSampleRate * 5) / (2 * (lsize)muiTempo);
	for (uiChannel = 0; uiChannel < mpcSong->NumChannels(); uiChannel++)
	{
		UpdateEnvelopes(&masChannels[uiChannel]);
		UpdateVoice(&masChannels[uiChannel]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// F00: the song ends, or a looping song goes back to its restart order.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::EndSong(void)
{
	if (mbLoop)
	{
		mbPositionJump = true;
		muiJumpOrder = mpcSong->GetRestart();
		mbBreak = false;
		memset(mpuiPlayedRows, 0, XM_PLAYED_ROWS);
	}
	else
	{
		mbFinished = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Goes to the row after the current one, or to where a pattern loop,
// break or position jump says.  A break to a row past the end of the next
// pattern goes to its first row.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::NextRow(void)
{
	size	uiOrder;
	size	uiRow;

	uiOrder = muiOrder;
	uiRow = muiRow;
	if (mbLoopJump)
	{
		uiRow = muiLoopRow;
	}
	else if (mbPositionJump || mbBreak)
	{
		uiOrder = mbPositionJump ? muiJumpOrder : muiOrder + 1;
		uiRow = mbBreak ? muiBreakRow : 0;
	}
	else
	{
		uiRow++;
		if (uiRow >= mpcSong->NumRows(mpcSong->GetOrder(muiOrder)))
		{
			uiRow = 0;
			uiOrder++;
		}
	}

	if (uiOrder >= mpcSong->GetSongLength())
	{
		uiOrder = mpcSong->GetRestart();
	}
	if (uiRow >= mpcSong->NumRows(mpcSong->GetOrder(uiOrder)))
	{
		uiRow = 0;
	}

	muiOrder = uiOrder;
	muiRow = uiRow;
	muiTick = 0;
	muiPatternDelay = 0;
	mbLoopJump = false;
	mbPositionJump = false;
	mbBreak = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Tick 0 of a row: notes, the volume column and the effects that happen
// once a row.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::ProcessRow(void)
{
	size			uiChannel;
	size			uiPattern;
	SXMNote*		psNote;
	SXMChannel*		psChannel;
	lsize			uiPlayed;

	uiPattern = mpcSong->GetOrder(muiOrder);
	if (uiPattern >= mpcSong->NumPatterns())
	{
		mbFinished = true;
		return;
	}
	uiPlayed = (lsize)muiOrder * XM_MAX_ROWS + muiRow;
	if (mpuiPlayedRows[uiPlayed])
	{
		if (!mbLoop)
		{
			mbFinished = true;
			return;
		}
		memset(mpuiPlayedRows, 0, XM_PLAYED_ROWS);
	}
	mpuiPlayedRows[uiPlayed] = 1;

	for (uiChannel = 0; uiChannel < mpcSong->NumChannels(); uiChannel++)
	{
		psChannel = &masChannels[uiChannel];
		psNote = mpcSong->GetNote(uiPattern, muiRow, uiChannel);

		//An arpeggio or a vibrato that stops leaves the period it changed, as in FastTracker 2.  A tremolo that stops leaves
		//the volume it changed too, as in libopenmpt.
		if (((psChannel->uiEffect == 0) && (psChannel->uiParam != 0)) ||
			(((psChannel->uiEffect == 0x4) || (psChannel->uiEffect == 0x6)) && (psNote->uiEffect != 0x4) && (psNote->uiEffect != 0x6)))
		{
			psChannel->iOutPeriod = psChannel->iPeriod;
		}
		if ((psChannel->uiEffect == 0x7) && (psNote->uiEffect != 0x7))
		{
			psChannel->iOutVolume = psChannel->iVolume;
		}

		psChannel->sNote = *psNote;
		psChannel->uiVolumeColumn = psNote->uiVolume;
		psChannel->uiEffect = psNote->uiEffect;
		psChannel->uiParam = psNote->uiParam;

		//A note delay plays nothing on tick 0, not even the volume column or the effect.
		if ((psNote->uiEffect == 0xE) && ((psNote->uiParam >> 4) == 0xD) && ((psNote->uiParam & 0x0F) != 0))
		{
			continue;
		}
		NewNote(psChannel, psNote);
		if (mbFinished)
		{
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A cell's note and instrument, as FastTracker 2's getNewNote plays them:
// a note starts its sample, and an instrument number gives the channel the
// sample's volume and pan and starts the instrument's envelopes.  A tone
// portamento slides to the note instead, and a key off releases it.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::NewNote(SXMChannel* psChannel, SXMNote* psNote)
{
	size	uiInstrument;
	int		iNote;
	bool	bCheckEffects;

	uiInstrument = psNote->uiInstrument;
	if (uiInstrument > 0)
	{
		psChannel->uiInstrument = uiInstrument;
	}
	iNote = psNote->uiNote;

	//E90 retriggers the note playing.
	bCheckEffects = !((psNote->uiEffect == 0xE) && (psNote->uiParam == 0x90));
	if (bCheckEffects)
	{
		if ((psNote->uiVolume & 0xF0) == 0xF0)
		{
			if ((psNote->uiVolume & 0x0F) != 0)
			{
				psChannel->iPortaSpeed = (psNote->uiVolume & 0x0F) << 6;
			}
			FixTonePorta(psChannel, iNote, uiInstrument);
			VolumeColumnTickZero(psChannel);
			EffectTickZero(psChannel);
			return;
		}
		if ((psNote->uiEffect == 0x3) || (psNote->uiEffect == 0x5))
		{
			if ((psNote->uiEffect == 0x3) && (psNote->uiParam != 0))
			{
				psChannel->iPortaSpeed = psNote->uiParam << 2;
			}
			FixTonePorta(psChannel, iNote, uiInstrument);
			VolumeColumnTickZero(psChannel);
			EffectTickZero(psChannel);
			return;
		}
		if ((psNote->uiEffect == XM_EFFECT_KEY_OFF) && (psNote->uiParam == 0))
		{
			KeyOff(psChannel);
			if (uiInstrument > 0)
			{
				ResetVolumes(psChannel);
			}
			VolumeColumnTickZero(psChannel);
			EffectTickZero(psChannel);
			return;
		}
		if (iNote == 0)
		{
			if (uiInstrument > 0)
			{
				ResetVolumes(psChannel);
				TriggerInstrument(psChannel);
			}
			VolumeColumnTickZero(psChannel);
			EffectTickZero(psChannel);
			return;
		}
	}

	if (iNote == XM_NOTE_KEY_OFF)
	{
		KeyOff(psChannel);
		if (uiInstrument > 0)
		{
			ResetVolumes(psChannel);
		}
	}
	else
	{
		StartTone(psChannel, iNote, psNote->uiEffect, psNote->uiParam);
		if (uiInstrument > 0)
		{
			ResetVolumes(psChannel);
			TriggerInstrument(psChannel);
		}
	}
	VolumeColumnTickZero(psChannel);
	EffectTickZero(psChannel);
}


//////////////////////////////////////////////////////////////////////////
//
// Starts iNote (or the last note if zero) with the channel's instrument:
// its sample for the note, the sample's relative note and finetune (or
// E5x's), and a sample offset if 9xx.  The volume and pan aren't changed;
// an instrument number does that (ResetVolumes).
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::StartTone(SXMChannel* psChannel, int iNote, uint8 uiEffect, uint8 uiParam)
{
	SXMSample*	psSample;
	size		uiSample;
	int			iRealNote;
	int			iPeriod;

	if (iNote == XM_NOTE_KEY_OFF)
	{
		KeyOff(psChannel);
		return;
	}
	if (iNote == 0)
	{
		iNote = psChannel->iNote;
		if (iNote == 0)
		{
			return;
		}
	}
	psChannel->iNote = iNote;

	uiSample = mpcSong->GetInstrumentSample(psChannel->uiInstrument, (size)(iNote > XM_NUM_NOTES ? XM_NUM_NOTES : iNote));
	psChannel->uiSample = uiSample;
	psSample = mpcSong->GetSample(uiSample);
	psChannel->iRelativeNote = psSample ? psSample->iRelativeNote : 0;
	iRealNote = iNote + psChannel->iRelativeNote;
	if ((iRealNote < 1) || (iRealNote >= 120))
	{
		return;
	}

	psChannel->iSampleVolume = psSample ? psSample->uiVolume : 0;
	psChannel->iSamplePan = psSample ? psSample->uiPan : 128;
	if ((uiEffect == 0xE) && ((uiParam >> 4) == 0x5))
	{
		psChannel->iFineTune = ((uiParam & 0x0F) << 4) - 128;
	}
	else
	{
		psChannel->iFineTune = psSample ? psSample->iFineTune : 0;
	}

	iPeriod = GetNotePeriod(iRealNote, psChannel->iFineTune);
	if (iPeriod != 0)
	{
		psChannel->iPeriod = iPeriod;
		psChannel->iOutPeriod = iPeriod;
	}

	psChannel->bTrigger = true;
	if (uiEffect == 0x9)
	{
		if (uiParam != 0)
		{
			psChannel->uiSampleOffset = uiParam;
		}
		psChannel->uiStartFrame = (lsize)psChannel->uiSampleOffset << 8;
	}
	else
	{
		psChannel->uiStartFrame = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The period of a note (1 to 119, after the sample's relative note) at a
// finetune.  Zero outside the table.
//
//////////////////////////////////////////////////////////////////////////
int CXMPlayer::GetNotePeriod(int iNote, int iFineTune)
{
	int		iIndex;

	iIndex = (iNote - 1) * 16 + XMFineTuneStep(iFineTune) + 16;
	if ((iIndex < 0) || (iIndex >= XM_NUM_PERIODS))
	{
		return 0;
	}
	return mauiPeriods[iIndex];
}


//////////////////////////////////////////////////////////////////////////
//
// The rate (Hz) a period plays a sample at.  C-4 plays it at 8363 Hz.
//
//////////////////////////////////////////////////////////////////////////
float64 CXMPlayer::GetFrequency(int iPeriod)
{
	if (iPeriod <= 0)
	{
		return 0.0;
	}
	if (mpcSong->IsLinear())
	{
		return XM_C4_RATE * pow(2.0, (float64)(XM_LINEAR_PERIOD_C4 - iPeriod) / 768.0);
	}
	return XM_C4_RATE * XM_AMIGA_PERIOD_C4 / (float64)iPeriod;
}


//////////////////////////////////////////////////////////////////////////
//
// A tone portamento's note becomes its target, without starting the
// sample.  An instrument number still resets the volume and envelopes.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::FixTonePorta(SXMChannel* psChannel, int iNote, size uiInstrument)
{
	int		iPeriod;

	if (iNote > 0)
	{
		if (iNote == XM_NOTE_KEY_OFF)
		{
			KeyOff(psChannel);
		}
		else
		{
			iPeriod = GetNotePeriod(iNote + psChannel->iRelativeNote, psChannel->iFineTune);
			if (iPeriod != 0)
			{
				psChannel->iPortaTarget = iPeriod;
				if (iPeriod == psChannel->iPeriod)
				{
					psChannel->iPortaDirection = 0;
				}
				else if (iPeriod > psChannel->iPeriod)
				{
					psChannel->iPortaDirection = 1;
				}
				else
				{
					psChannel->iPortaDirection = 2;
				}
			}
		}
	}

	if (uiInstrument > 0)
	{
		ResetVolumes(psChannel);
		if (iNote != XM_NOTE_KEY_OFF)
		{
			TriggerInstrument(psChannel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The volume and pan of the channel's last sample.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::ResetVolumes(SXMChannel* psChannel)
{
	psChannel->iVolume = psChannel->iSampleVolume;
	psChannel->iOutVolume = psChannel->iSampleVolume;
	psChannel->iPan = psChannel->iSamplePan;
}


//////////////////////////////////////////////////////////////////////////
//
// Starts the instrument's envelopes, fadeout and auto vibrato, and the
// channel's vibrato and tremolo unless their waves say not to.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::TriggerInstrument(SXMChannel* psChannel)
{
	SXMInstrument*	psInstrument;

	if ((psChannel->uiWaveControl & 0x04) == 0)
	{
		psChannel->iVibratoPosition = 0;
	}
	if ((psChannel->uiWaveControl & 0x40) == 0)
	{
		psChannel->iTremoloPosition = 0;
	}
	psChannel->iRetrigCount = 0;
	psChannel->uiTremorPosition = 0;
	psChannel->bKeyOn = true;
	psChannel->iFadeout = XM_FADEOUT_ONE;

	psInstrument = mpcSong->GetInstrument(psChannel->uiInstrument);
	if (psInstrument == NULL)
	{
		psChannel->iFadeoutSpeed = 0;
		return;
	}
	if (psInstrument->sVolume.uiFlags & XM_ENVELOPE_ON)
	{
		psChannel->sVolumeEnvelope.iTick = 0xFFFF;
		psChannel->sVolumeEnvelope.uiPoint = 0;
	}
	if (psInstrument->sPan.uiFlags & XM_ENVELOPE_ON)
	{
		psChannel->sPanEnvelope.iTick = 0xFFFF;
		psChannel->sPanEnvelope.uiPoint = 0;
	}
	psChannel->iFadeoutSpeed = psInstrument->uiFadeout;
	if (psInstrument->uiVibratoDepth > 0)
	{
		psChannel->iAutoVibratoPosition = 0;
		if (psInstrument->uiVibratoSweep > 0)
		{
			psChannel->iAutoVibratoAmp = 0;
			psChannel->iAutoVibratoSweep = (psInstrument->uiVibratoDepth << 8) / psInstrument->uiVibratoSweep;
		}
		else
		{
			psChannel->iAutoVibratoAmp = psInstrument->uiVibratoDepth << 8;
			psChannel->iAutoVibratoSweep = 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Releases the note: its envelopes go past their sustain points and its
// fadeout starts.  Without a volume envelope the note is silenced.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::KeyOff(SXMChannel* psChannel)
{
	SXMInstrument*		psInstrument;
	SXMEnvelopeState*	psState;
	int					iPointTick;

	psChannel->bKeyOn = false;
	psInstrument = mpcSong->GetInstrument(psChannel->uiInstrument);
	if ((psInstrument != NULL) && (psInstrument->sVolume.uiFlags & XM_ENVELOPE_ON))
	{
		//The envelope goes on from the point it was held at.
		psState = &psChannel->sVolumeEnvelope;
		iPointTick = psInstrument->sVolume.auiTicks[psState->uiPoint];
		if (psState->iTick >= iPointTick)
		{
			psState->iTick = (iPointTick - 1) & 0xFFFF;
		}
	}
	else
	{
		psChannel->iVolume = 0;
		psChannel->iOutVolume = 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The volume column's tick 0: set volume, fine volume slides, vibrato
// speed and depth, and set panning.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::VolumeColumnTickZero(SXMChannel* psChannel)
{
	int		iCommand;
	int		iValue;

	iCommand = psChannel->uiVolumeColumn >> 4;
	iValue = psChannel->uiVolumeColumn & 0x0F;
	if ((psChannel->uiVolumeColumn >= 0x10) && (psChannel->uiVolumeColumn <= 0x50))
	{
		psChannel->iVolume = psChannel->uiVolumeColumn - 0x10;
		psChannel->iOutVolume = psChannel->iVolume;
		return;
	}
	switch (iCommand)
	{
	case 0x8:
		XMSlideVolume(psChannel, -iValue);
		break;
	case 0x9:
		XMSlideVolume(psChannel, iValue);
		break;
	case 0xA:
		if (iValue != 0)
		{
			psChannel->iVibratoSpeed = iValue << 2;
		}
		break;
	case 0xB:
		if (iValue != 0)
		{
			psChannel->iVibratoDepth = iValue;
		}
		break;
	case 0xC:
		psChannel->iPan = iValue << 4;
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The effects that happen on tick 0.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::EffectTickZero(SXMChannel* psChannel)
{
	uint8			uiParam;
	size			uiRow;
	SXMInstrument*	psInstrument;

	uiParam = psChannel->uiParam;
	switch (psChannel->uiEffect)
	{
	case 0x8:
		psChannel->iPan = uiParam;
		break;
	case 0xB:
		mbPositionJump = true;
		muiJumpOrder = uiParam;
		break;
	case 0xC:
		psChannel->iVolume = XMClampVolume(uiParam);
		psChannel->iOutVolume = psChannel->iVolume;
		break;
	case 0xD:
		uiRow = (size)((uiParam >> 4) * 10 + (uiParam & 0x0F));
		mbBreak = true;
		muiBreakRow = uiRow;
		break;
	case 0xE:
		ExtendedTickZero(psChannel, uiParam >> 4, uiParam & 0x0F);
		break;
	case 0xF:
		if (uiParam == 0)
		{
			EndSong();
		}
		else if (uiParam < 32)
		{
			muiSpeed = uiParam;
		}
		else
		{
			muiTempo = uiParam;
		}
		break;
	case XM_EFFECT_GLOBAL_VOLUME:
		miGlobalVolume = uiParam > XM_MAX_GLOBAL_VOLUME ? XM_MAX_GLOBAL_VOLUME : uiParam;
		break;
	case XM_EFFECT_ENVELOPE_POSITION:
		//As in FastTracker 2, the panning envelope moves only if the volume envelope has a sustain point.
		psInstrument = mpcSong->GetInstrument(psChannel->uiInstrument);
		if (psInstrument != NULL)
		{
			SetEnvelopePosition(&psChannel->sVolumeEnvelope, &psInstrument->sVolume, uiParam);
			if (psInstrument->sVolume.uiFlags & XM_ENVELOPE_SUSTAIN)
			{
				SetEnvelopePosition(&psChannel->sPanEnvelope, &psInstrument->sPan, uiParam);
			}
		}
		break;
	case XM_EFFECT_MULTI_RETRIG:
		MultiRetrig(psChannel);
		break;
	case XM_EFFECT_EXTRA_FINE_PORTA:
		if ((uiParam >> 4) == 1)
		{
			if ((uiParam & 0x0F) != 0)
			{
				psChannel->uiExtraFinePortaUp = uiParam & 0x0F;
			}
			psChannel->iPeriod -= psChannel->uiExtraFinePortaUp;
			psChannel->iPeriod = psChannel->iPeriod < 1 ? 1 : psChannel->iPeriod;
			psChannel->iOutPeriod = psChannel->iPeriod;
		}
		else if ((uiParam >> 4) == 2)
		{
			if ((uiParam & 0x0F) != 0)
			{
				psChannel->uiExtraFinePortaDown = uiParam & 0x0F;
			}
			psChannel->iPeriod += psChannel->uiExtraFinePortaDown;
			psChannel->iPeriod = psChannel->iPeriod > XM_MAX_PERIOD ? XM_MAX_PERIOD : psChannel->iPeriod;
			psChannel->iOutPeriod = psChannel->iPeriod;
		}
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Exy on tick 0.  E8x (panning in other trackers) does nothing, as in
// FastTracker 2.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::ExtendedTickZero(SXMChannel* psChannel, int iCommand, int iValue)
{
	size	uiRow;

	switch (iCommand)
	{
	case 0x1:
		if (iValue != 0)
		{
			psChannel->uiFinePortaUp = (uint8)iValue;
		}
		psChannel->iPeriod -= psChannel->uiFinePortaUp << 2;
		psChannel->iPeriod = psChannel->iPeriod < 1 ? 1 : psChannel->iPeriod;
		psChannel->iOutPeriod = psChannel->iPeriod;
		break;
	case 0x2:
		if (iValue != 0)
		{
			psChannel->uiFinePortaDown = (uint8)iValue;
		}
		psChannel->iPeriod += psChannel->uiFinePortaDown << 2;
		psChannel->iPeriod = psChannel->iPeriod > XM_MAX_PERIOD ? XM_MAX_PERIOD : psChannel->iPeriod;
		psChannel->iOutPeriod = psChannel->iPeriod;
		break;
	case 0x3:
		psChannel->bGlissando = iValue != 0;
		break;
	case 0x4:
		psChannel->uiWaveControl = (uint8)((psChannel->uiWaveControl & 0xF0) | iValue);
		break;
	case 0x6:
		if (iValue == 0)
		{
			psChannel->iLoopRow = (int)muiRow;
		}
		else
		{
			if (psChannel->iLoopCount == 0)
			{
				psChannel->iLoopCount = iValue;
			}
			else
			{
				psChannel->iLoopCount--;
			}

			if (psChannel->iLoopCount != 0)
			{
				//The rows of the loop are played again so they don't end the song.
				mbLoopJump = true;
				muiLoopRow = (size)psChannel->iLoopRow;
				for (uiRow = muiLoopRow; uiRow <= muiRow; uiRow++)
				{
					mpuiPlayedRows[(lsize)muiOrder * XM_MAX_ROWS + uiRow] = 0;
				}
			}
		}
		break;
	case 0x7:
		psChannel->uiWaveControl = (uint8)((psChannel->uiWaveControl & 0x0F) | (iValue << 4));
		break;
	case 0xA:
		if (iValue != 0)
		{
			psChannel->uiFineVolumeUp = (uint8)iValue;
		}
		XMSlideVolume(psChannel, psChannel->uiFineVolumeUp);
		break;
	case 0xB:
		if (iValue != 0)
		{
			psChannel->uiFineVolumeDown = (uint8)iValue;
		}
		XMSlideVolume(psChannel, -psChannel->uiFineVolumeDown);
		break;
	case 0xC:
		if (iValue == 0)
		{
			psChannel->iVolume = 0;
			psChannel->iOutVolume = 0;
		}
		break;
	case 0xE:
		if (muiPatternDelay == 0)
		{
			muiPatternDelay = (size)iValue;
		}
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Ticks after the first of a row.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::ProcessTickEffects(void)
{
	size			uiChannel;
	SXMChannel*		psChannel;
	int				iTick;

	//Pattern delay repeats the row's ticks; the first tick of each repeat plays no notes or effects.
	iTick = (int)(muiTick % muiSpeed);
	if (iTick == 0)
	{
		return;
	}

	for (uiChannel = 0; uiChannel < mpcSong->NumChannels(); uiChannel++)
	{
		psChannel = &masChannels[uiChannel];
		VolumeColumnTick(psChannel);
		EffectTick(psChannel, iTick);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The volume column's other ticks: volume and pan slides, vibrato and
// tone portamento.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::VolumeColumnTick(SXMChannel* psChannel)
{
	int		iValue;

	iValue = psChannel->uiVolumeColumn & 0x0F;
	switch (psChannel->uiVolumeColumn >> 4)
	{
	case 0x6:
		XMSlideVolume(psChannel, -iValue);
		break;
	case 0x7:
		XMSlideVolume(psChannel, iValue);
		break;
	case 0xB:
		Vibrato(psChannel);
		break;
	case 0xD:
		psChannel->iPan = XMClampPan(psChannel->iPan - iValue);
		break;
	case 0xE:
		psChannel->iPan = XMClampPan(psChannel->iPan + iValue);
		break;
	case 0xF:
		TonePorta(psChannel);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The effects on the ticks after the first, iTick 1 to the speed - 1.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::EffectTick(SXMChannel* psChannel, int iTick)
{
	int		iX;
	int		iY;
	int		iSemitones;
	uint8	uiParam;

	uiParam = psChannel->uiParam;
	iX = uiParam >> 4;
	iY = uiParam & 0x0F;
	switch (psChannel->uiEffect)
	{
	case 0x0:
		if (uiParam != 0)
		{
			//FastTracker 2 counts the arpeggio from the row's end.
			iSemitones = ((int)muiSpeed - iTick) % 3;
			iSemitones = (iSemitones == 0) ? 0 : ((iSemitones == 1) ? iX : iY);
			psChannel->iOutPeriod = RelocatePeriod(psChannel, psChannel->iPeriod, iSemitones);
		}
		break;
	case 0x1:
		if (uiParam != 0)
		{
			psChannel->iPortaUpSpeed = uiParam << 2;
		}
		psChannel->iPeriod -= psChannel->iPortaUpSpeed;
		psChannel->iPeriod = psChannel->iPeriod < 1 ? 1 : psChannel->iPeriod;
		psChannel->iOutPeriod = psChannel->iPeriod;
		break;
	case 0x2:
		if (uiParam != 0)
		{
			psChannel->iPortaDownSpeed = uiParam << 2;
		}
		psChannel->iPeriod += psChannel->iPortaDownSpeed;
		psChannel->iPeriod = psChannel->iPeriod > XM_MAX_PERIOD ? XM_MAX_PERIOD : psChannel->iPeriod;
		psChannel->iOutPeriod = psChannel->iPeriod;
		break;
	case 0x3:
		TonePorta(psChannel);
		break;
	case 0x4:
		if (iX != 0)
		{
			psChannel->iVibratoSpeed = iX << 2;
		}
		if (iY != 0)
		{
			psChannel->iVibratoDepth = iY;
		}
		Vibrato(psChannel);
		break;
	case 0x5:
		TonePorta(psChannel);
		VolumeSlide(psChannel);
		break;
	case 0x6:
		Vibrato(psChannel);
		VolumeSlide(psChannel);
		break;
	case 0x7:
		if (iX != 0)
		{
			psChannel->iTremoloSpeed = iX << 2;
		}
		if (iY != 0)
		{
			psChannel->iTremoloDepth = iY;
		}
		Tremolo(psChannel);
		break;
	case 0xA:
		VolumeSlide(psChannel);
		break;
	case 0xE:
		if ((iX == 0x9) && (iY != 0) && (iTick % iY == 0))
		{
			StartTone(psChannel, 0, 0, 0);
			TriggerInstrument(psChannel);
		}
		else if ((iX == 0xC) && (iTick == iY))
		{
			psChannel->iVolume = 0;
			psChannel->iOutVolume = 0;
		}
		else if ((iX == 0xD) && (iTick == iY))
		{
			DelayedNote(psChannel);
		}
		break;
	case XM_EFFECT_GLOBAL_VOLUME_SLIDE:
		if (uiParam != 0)
		{
			psChannel->uiGlobalVolumeSlide = uiParam;
		}
		if ((psChannel->uiGlobalVolumeSlide & 0xF0) == 0)
		{
			miGlobalVolume -= psChannel->uiGlobalVolumeSlide;
			miGlobalVolume = miGlobalVolume < 0 ? 0 : miGlobalVolume;
		}
		else
		{
			miGlobalVolume += psChannel->uiGlobalVolumeSlide >> 4;
			miGlobalVolume = miGlobalVolume > XM_MAX_GLOBAL_VOLUME ? XM_MAX_GLOBAL_VOLUME : miGlobalVolume;
		}
		break;
	case XM_EFFECT_KEY_OFF:
		if (iTick == (uiParam & 0x1F))
		{
			KeyOff(psChannel);
		}
		break;
	case XM_EFFECT_PANNING_SLIDE:
		if (uiParam != 0)
		{
			psChannel->uiPanSlide = uiParam;
		}
		if ((psChannel->uiPanSlide & 0xF0) == 0)
		{
			psChannel->iPan = XMClampPan(psChannel->iPan - psChannel->uiPanSlide);
		}
		else
		{
			psChannel->iPan = XMClampPan(psChannel->iPan + (psChannel->uiPanSlide >> 4));
		}
		break;
	case XM_EFFECT_MULTI_RETRIG:
		MultiRetrig(psChannel);
		break;
	case XM_EFFECT_TREMOR:
		Tremor(psChannel);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// EDx's tick: the note, instrument and volume column's volume or pan.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::DelayedNote(SXMChannel* psChannel)
{
	SXMNote*	psNote;
	uint8		uiVolume;

	psNote = &psChannel->sNote;
	if (psNote->uiInstrument > 0)
	{
		psChannel->uiInstrument = psNote->uiInstrument;
	}
	if (psNote->uiNote == XM_NOTE_KEY_OFF)
	{
		KeyOff(psChannel);
		if (psNote->uiInstrument > 0)
		{
			ResetVolumes(psChannel);
		}
	}
	else
	{
		StartTone(psChannel, psNote->uiNote, 0, 0);
		if (psNote->uiInstrument > 0)
		{
			ResetVolumes(psChannel);
		}
		TriggerInstrument(psChannel);
	}

	uiVolume = psChannel->uiVolumeColumn;
	if ((uiVolume >= 0x10) && (uiVolume <= 0x50))
	{
		psChannel->iVolume = uiVolume - 0x10;
		psChannel->iOutVolume = psChannel->iVolume;
	}
	else if ((uiVolume >= 0xC0) && (uiVolume <= 0xCF))
	{
		psChannel->iPan = (uiVolume & 0x0F) << 4;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Axy, and 5xy and 6xy's slides, which share Axy's memory.  A slide up
// is taken if both are given.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::VolumeSlide(SXMChannel* psChannel)
{
	if (psChannel->uiParam != 0)
	{
		psChannel->uiVolumeSlide = psChannel->uiParam;
	}
	if ((psChannel->uiVolumeSlide & 0xF0) == 0)
	{
		psChannel->iVolume = XMClampVolume(psChannel->iVolume - psChannel->uiVolumeSlide);
	}
	else
	{
		psChannel->iVolume = XMClampVolume(psChannel->iVolume + (psChannel->uiVolumeSlide >> 4));
	}
	psChannel->iOutVolume = psChannel->iVolume;
}


//////////////////////////////////////////////////////////////////////////
//
// Slides the period to the target, by semitones with glissando (E31).
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::TonePorta(SXMChannel* psChannel)
{
	if (psChannel->iPortaDirection == 0)
	{
		return;
	}
	if (psChannel->iPortaDirection > 1)
	{
		psChannel->iPeriod -= psChannel->iPortaSpeed;
		if (psChannel->iPeriod <= psChannel->iPortaTarget)
		{
			psChannel->iPortaDirection = 1;
			psChannel->iPeriod = psChannel->iPortaTarget;
		}
	}
	else
	{
		psChannel->iPeriod += psChannel->iPortaSpeed;
		if (psChannel->iPeriod >= psChannel->iPortaTarget)
		{
			psChannel->iPortaDirection = 1;
			psChannel->iPeriod = psChannel->iPortaTarget;
		}
	}
	if (psChannel->bGlissando)
	{
		psChannel->iOutPeriod = RelocatePeriod(psChannel, psChannel->iPeriod, 0);
	}
	else
	{
		psChannel->iOutPeriod = psChannel->iPeriod;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The period iSemitones above the first note (at the channel's
// finetune) at or above iPeriod's pitch, as FastTracker 2 finds a
// glissando's or an arpeggio's note.
//
//////////////////////////////////////////////////////////////////////////
int CXMPlayer::RelocatePeriod(SXMChannel* psChannel, int iPeriod, int iSemitones)
{
	int		iFine;
	int		iNote;

	iFine = XMFineTuneStep(psChannel->iFineTune) + 16;
	for (iNote = 0; iNote < XM_NUM_NOTES - 1; iNote++)
	{
		if (mauiPeriods[iNote * 16 + iFine] <= iPeriod)
		{
			break;
		}
	}
	iNote += iSemitones;
	if (iNote >= XM_NUM_NOTES)
	{
		iNote = XM_NUM_NOTES - 1;
	}
	return mauiPeriods[iNote * 16 + iFine];
}


//////////////////////////////////////////////////////////////////////////
//
// A vibrato's or tremolo's wave, 0 to 255: a sine, a ramp or a square by
// iWave's low 2 bits.  The ramp falls in the second half of iRampPosition's
// cycle.
//
//////////////////////////////////////////////////////////////////////////
static int XMWave(int iWave, int iPosition, int iRampPosition)
{
	int		iStep;

	iStep = (iPosition >> 2) & 0x1F;
	switch (iWave & 0x03)
	{
	case 0:
		return gauiXMVibratoSine[iStep];
	case 1:
		return (iRampPosition & 0x80) ? 255 - (iStep << 3) : iStep << 3;
	default:
		return 255;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// FastTracker 2's vibrato: a position of 0 to 255 moved on by the speed
// each tick, and a depth of a 32nd of the period's units.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::Vibrato(SXMChannel* psChannel)
{
	int		iValue;

	iValue = XMWave(psChannel->uiWaveControl, psChannel->iVibratoPosition, psChannel->iVibratoPosition);
	iValue = (iValue * psChannel->iVibratoDepth) >> 5;
	if (psChannel->iVibratoPosition & 0x80)
	{
		psChannel->iOutPeriod = psChannel->iPeriod - iValue;
	}
	else
	{
		psChannel->iOutPeriod = psChannel->iPeriod + iValue;
	}
	psChannel->iVibratoPosition = (psChannel->iVibratoPosition + psChannel->iVibratoSpeed) & 0xFF;
}


//////////////////////////////////////////////////////////////////////////
//
// FastTracker 2's tremolo.  Its ramp follows the vibrato's position, as
// FastTracker 2's does.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::Tremolo(SXMChannel* psChannel)
{
	int		iValue;

	iValue = XMWave(psChannel->uiWaveControl >> 4, psChannel->iTremoloPosition, psChannel->iVibratoPosition);
	iValue = (iValue * psChannel->iTremoloDepth) >> 6;
	if (psChannel->iTremoloPosition & 0x80)
	{
		psChannel->iOutVolume = XMClampVolume(psChannel->iVolume - iValue);
	}
	else
	{
		psChannel->iOutVolume = XMClampVolume(psChannel->iVolume + iValue);
	}
	psChannel->iTremoloPosition = (psChannel->iTremoloPosition + psChannel->iTremoloSpeed) & 0xFF;
}


//////////////////////////////////////////////////////////////////////////
//
// Txy: on for x + 1 ticks, off for y + 1.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::Tremor(SXMChannel* psChannel)
{
	int		iOn;
	int		iCount;

	if (psChannel->uiParam != 0)
	{
		psChannel->uiTremorParam = psChannel->uiParam;
	}
	iOn = psChannel->uiTremorPosition & 0x80;
	iCount = (psChannel->uiTremorPosition & 0x7F) - 1;
	if (iCount < 0)
	{
		if (iOn)
		{
			iOn = 0;
			iCount = psChannel->uiTremorParam & 0x0F;
		}
		else
		{
			iOn = 0x80;
			iCount = psChannel->uiTremorParam >> 4;
		}
	}
	psChannel->uiTremorPosition = (uint8)(iOn | iCount);
	psChannel->iOutVolume = iOn ? psChannel->iVolume : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Rxy: the note again every y ticks, its volume changed by x, counted as
// libopenmpt counts FastTracker 2's: a count of y or more plays it again.
// On tick 0 an instrument number makes the count 1, a volume in the
// volume column holds it, and a note on the row isn't played again.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::MultiRetrig(SXMChannel* psChannel)
{
	int		iVolume;
	int		iCount;
	bool	bTickZero;
	uint8	uiVolumeColumn;

	if ((psChannel->uiParam & 0x0F) != 0)
	{
		psChannel->iRetrigSpeed = psChannel->uiParam & 0x0F;
	}
	if ((psChannel->uiParam >> 4) != 0)
	{
		psChannel->iRetrigVolume = psChannel->uiParam >> 4;
	}

	bTickZero = (muiTick % muiSpeed) == 0;
	uiVolumeColumn = psChannel->uiVolumeColumn;
	iCount = psChannel->iRetrigCount;
	if (bTickZero)
	{
		if ((psChannel->sNote.uiInstrument > 0) && (psChannel->sNote.uiNote != XM_NOTE_KEY_OFF))
		{
			iCount = 1;
		}
		if ((uiVolumeColumn > 0x10) && (uiVolumeColumn <= 0x50))
		{
			psChannel->iRetrigCount = iCount;
			return;
		}
	}

	if ((iCount < psChannel->iRetrigSpeed) || (bTickZero && (psChannel->sNote.uiNote != 0)))
	{
		psChannel->iRetrigCount = iCount + 1;
		return;
	}
	psChannel->iRetrigCount = 1;

	iVolume = psChannel->iVolume;
	switch (psChannel->iRetrigVolume)
	{
	case 0x1: iVolume -= 1; break;
	case 0x2: iVolume -= 2; break;
	case 0x3: iVolume -= 4; break;
	case 0x4: iVolume -= 8; break;
	case 0x5: iVolume -= 16; break;
	case 0x6: iVolume = (iVolume >> 1) + (iVolume >> 3) + (iVolume >> 4); break;
	case 0x7: iVolume >>= 1; break;
	case 0x9: iVolume += 1; break;
	case 0xA: iVolume += 2; break;
	case 0xB: iVolume += 4; break;
	case 0xC: iVolume += 8; break;
	case 0xD: iVolume += 16; break;
	case 0xE: iVolume = (iVolume >> 1) + iVolume; break;
	case 0xF: iVolume += iVolume; break;
	}
	psChannel->iVolume = XMClampVolume(iVolume);
	psChannel->iOutVolume = psChannel->iVolume;
	if ((uiVolumeColumn >= 0x10) && (uiVolumeColumn <= 0x50))
	{
		psChannel->iVolume = uiVolumeColumn - 0x10;
		psChannel->iOutVolume = psChannel->iVolume;
	}
	else if ((uiVolumeColumn >= 0xC0) && (uiVolumeColumn <= 0xCF))
	{
		psChannel->iPan = (uiVolumeColumn & 0x0F) << 4;
	}
	StartTone(psChannel, 0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Lxx: moves an envelope to a tick, its value where the envelope is then.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::SetEnvelopePosition(SXMEnvelopeState* psState, SXMEnvelope* psEnvelope, int iTick)
{
	size	i;
	int		iTicks;

	if ((psEnvelope == NULL) || !(psEnvelope->uiFlags & XM_ENVELOPE_ON))
	{
		return;
	}

	//The next tick (iTick) is found from the tick before it.  A position on a point arrives at the point, so it can be held
	//there if it is the sustain point.
	psState->iTick = (iTick - 1) & 0xFFFF;
	for (i = 1; i < psEnvelope->uiNumPoints; i++)
	{
		if (iTick <= psEnvelope->auiTicks[i])
		{
			break;
		}
	}
	if (i >= psEnvelope->uiNumPoints)
	{
		psState->uiPoint = psEnvelope->uiNumPoints - 1;
		psState->iValue = psEnvelope->auiValues[psState->uiPoint] << 8;
		psState->iDelta = 0;
		return;
	}
	psState->uiPoint = i;
	iTicks = psEnvelope->auiTicks[i] - psEnvelope->auiTicks[i - 1];
	psState->iDelta = (iTicks > 0) ? ((psEnvelope->auiValues[i] - psEnvelope->auiValues[i - 1]) << 8) / iTicks : 0;
	psState->iValue = (psEnvelope->auiValues[i - 1] << 8) + psState->iDelta * (iTick - 1 - psEnvelope->auiTicks[i - 1]);
}


//////////////////////////////////////////////////////////////////////////
//
// Moves an envelope on a tick, as FastTracker 2 does, and returns its
// value, 0 to 64.  It stops at its sustain point while the key is on and
// goes back to its loop's start from its loop's end.
//
//////////////////////////////////////////////////////////////////////////
int CXMPlayer::EnvelopeTick(SXMEnvelopeState* psState, SXMEnvelope* psEnvelope, bool bKeyOn)
{
	size	uiPoint;
	bool	bInterpolated;
	int		iTicks;

	bInterpolated = false;
	uiPoint = psState->uiPoint;
	psState->iTick = (psState->iTick + 1) & 0xFFFF;
	if ((uiPoint < psEnvelope->uiNumPoints) && (psState->iTick == psEnvelope->auiTicks[uiPoint]))
	{
		psState->iValue = psEnvelope->auiValues[uiPoint] << 8;
		uiPoint++;
		if (psEnvelope->uiFlags & XM_ENVELOPE_LOOP)
		{
			uiPoint--;
			if (uiPoint == psEnvelope->uiLoopEnd)
			{
				if (!(psEnvelope->uiFlags & XM_ENVELOPE_SUSTAIN) || (uiPoint != psEnvelope->uiSustain) || !bKeyOn)
				{
					uiPoint = psEnvelope->uiLoopStart;
					psState->iTick = psEnvelope->auiTicks[uiPoint];
					psState->iValue = psEnvelope->auiValues[uiPoint] << 8;
				}
			}
			uiPoint++;
		}

		if (uiPoint < psEnvelope->uiNumPoints)
		{
			if ((psEnvelope->uiFlags & XM_ENVELOPE_SUSTAIN) && bKeyOn && (uiPoint - 1 == psEnvelope->uiSustain))
			{
				//Held at the sustain point.
				psState->iDelta = 0;
			}
			else
			{
				psState->uiPoint = uiPoint;
				psState->iDelta = 0;
				iTicks = psEnvelope->auiTicks[uiPoint] - psEnvelope->auiTicks[uiPoint - 1];
				if (iTicks > 0)
				{
					psState->iDelta = ((psEnvelope->auiValues[uiPoint] - psEnvelope->auiValues[uiPoint - 1]) << 8) / iTicks;
				}
				bInterpolated = true;
			}
		}
		else
		{
			psState->iDelta = 0;
		}
	}

	if (!bInterpolated)
	{
		psState->iValue += psState->iDelta;
		if (psState->iValue < 0)
		{
			psState->iValue = 0;
			psState->iDelta = 0;
		}
		else if (psState->iValue > (64 << 8))
		{
			psState->iValue = 64 << 8;
			psState->iDelta = 0;
		}
	}
	return psState->iValue >> 8;
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick after its notes and effects: a released note's fadeout, the
// envelopes and the auto vibrato make the volume, pan and period played.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::UpdateEnvelopes(SXMChannel* psChannel)
{
	SXMInstrument*	psInstrument;
	int				iEnvelope;
	int				iRange;
	int				iAmp;
	int				iValue;
	int				iPeriod;

	if (!psChannel->bKeyOn)
	{
		if (psChannel->iFadeout >= psChannel->iFadeoutSpeed)
		{
			psChannel->iFadeout -= psChannel->iFadeoutSpeed;
		}
		else
		{
			psChannel->iFadeout = 0;
			psChannel->iFadeoutSpeed = 0;
		}
	}

	//The final volume is the volume (64) * the envelope (64) * the fadeout (32768) * the global volume (64), 256 at most.
	psInstrument = mpcSong->GetInstrument(psChannel->uiInstrument);
	iEnvelope = 64;
	if ((psInstrument != NULL) && (psInstrument->sVolume.uiFlags & XM_ENVELOPE_ON))
	{
		iEnvelope = EnvelopeTick(&psChannel->sVolumeEnvelope, &psInstrument->sVolume, psChannel->bKeyOn);
	}
	iValue = (iEnvelope * psChannel->iOutVolume * psChannel->iFadeout) >> 15;
	psChannel->iFinalVolume = (iValue * miGlobalVolume) >> 10;

	if ((psInstrument != NULL) && (psInstrument->sPan.uiFlags & XM_ENVELOPE_ON))
	{
		iEnvelope = EnvelopeTick(&psChannel->sPanEnvelope, &psInstrument->sPan, psChannel->bKeyOn);
		iRange = psChannel->iPan - 128;
		iRange = 128 - (iRange < 0 ? -iRange : iRange);
		//The envelope can take the pan to 256, all the way right, as in libopenmpt.
		iValue = psChannel->iPan + (((iEnvelope - 32) * (iRange << 3)) >> 8);
		psChannel->iFinalPan = (iValue < 0) ? 0 : ((iValue > 256) ? 256 : iValue);
	}
	else
	{
		psChannel->iFinalPan = psChannel->iPan;
	}

	if ((psInstrument != NULL) && (psInstrument->uiVibratoDepth > 0))
	{
		if (psChannel->iAutoVibratoSweep > 0)
		{
			iAmp = psChannel->iAutoVibratoSweep;
			if (psChannel->bKeyOn)
			{
				iAmp += psChannel->iAutoVibratoAmp;
				if ((iAmp >> 8) > psInstrument->uiVibratoDepth)
				{
					iAmp = psInstrument->uiVibratoDepth << 8;
					psChannel->iAutoVibratoSweep = 0;
				}
				psChannel->iAutoVibratoAmp = iAmp;
			}
		}
		else
		{
			iAmp = psChannel->iAutoVibratoAmp;
		}

		psChannel->iAutoVibratoPosition = (psChannel->iAutoVibratoPosition + psInstrument->uiVibratoRate) & 0xFF;
		switch (psInstrument->uiVibratoType)
		{
		case 1:
			iValue = (psChannel->iAutoVibratoPosition > 127) ? 64 : -64;
			break;
		case 2:
			iValue = (((psChannel->iAutoVibratoPosition >> 1) + 64) & 127) - 64;
			break;
		case 3:
			iValue = (((-(psChannel->iAutoVibratoPosition >> 1)) + 64) & 127) - 64;
			break;
		default:
			iValue = gaiXMAutoVibratoSine[psChannel->iAutoVibratoPosition];
			break;
		}
		iValue = (iValue * iAmp) >> 14;
		iPeriod = psChannel->iOutPeriod + iValue;
		psChannel->iFinalPeriod = (iPeriod > XM_MAX_PERIOD) ? 0 : iPeriod;
	}
	else
	{
		psChannel->iFinalPeriod = psChannel->iOutPeriod;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Tells the channel's voice what this tick plays: a new note starts its
// sample (the note before fading out in the channel's fade voice), and the
// step and gains follow the final period, volume and pan.  The pan is
// linear, as libopenmpt's: a channel in the middle is half on each side.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::UpdateVoice(SXMChannel* psChannel)
{
	SXMVoice*		psVoice;
	SXMSampleCel*	psCel;
	bool			bSmooth;
	float64			fVolume;
	float64			fLeft;
	float64			fRight;
	int32			iLeft;
	int32			iRight;

	psVoice = &psChannel->sVoice;
	bSmooth = true;
	if (psChannel->bTrigger)
	{
		psChannel->bTrigger = false;
		bSmooth = false;
		if ((muiRampDownFrames > 0) && psVoice->bPlaying)
		{
			psChannel->sFade = *psVoice;
			SetVoiceGains(&psChannel->sFade, 0, 0, false);
		}

		psCel = (psChannel->uiSample != XM_NO_SAMPLE) ? &mpsCels[psChannel->uiSample] : NULL;
		if ((psCel != NULL) && psCel->bHasData && (psChannel->uiStartFrame < psCel->uiLength))
		{
			psVoice->bPlaying = true;
			psVoice->uiFirstFrame = psCel->uiFirstFrame;
			psVoice->uiLength = psCel->uiLength;
			psVoice->uiLoopFrame = psCel->uiLoopFrame;
			psVoice->bPingPong = psCel->bPingPong && (psCel->uiLength - psCel->uiLoopFrame > 1);
			psVoice->bBackwards = false;
			psVoice->uiPosition = (uint64)psChannel->uiStartFrame << 16;
			psVoice->iLeft = 0;
			psVoice->iRight = 0;
			psVoice->iLeftTarget = 0;
			psVoice->iRightTarget = 0;
			psVoice->uiRampFrames = 0;
		}
		else
		{
			psVoice->bPlaying = false;
		}
		psChannel->iMixPeriod = -1;
	}

	if (psChannel->iMixPeriod != psChannel->iFinalPeriod)
	{
		psVoice->uiStep = (uint32)(GetFrequency(psChannel->iFinalPeriod) * 65536.0 / (float64)muiSampleRate + 0.5);
		psChannel->iMixPeriod = psChannel->iFinalPeriod;
	}

	fVolume = (float64)psChannel->iFinalVolume / (float64)XM_FINAL_VOLUME_ONE * mfGain * XM_GAIN_ONE;
	fLeft = (float64)(256 - psChannel->iFinalPan) / 256.0 * fVolume + 0.5;
	fRight = (float64)psChannel->iFinalPan / 256.0 * fVolume + 0.5;
	iLeft = (int32)(fLeft > XM_MAX_GAIN ? XM_MAX_GAIN : fLeft);
	iRight = (int32)(fRight > XM_MAX_GAIN ? XM_MAX_GAIN : fRight);
	SetVoiceGains(psVoice, iLeft, iRight, bSmooth);
}


//////////////////////////////////////////////////////////////////////////
//
// Ramps the voice's gains (Q14) to new targets, over the ramp up frames
// if they are louder than now, else the ramp down frames, or sets them at
// once without ramping.  A smooth change, from sound to sound in a note
// already playing (a volume slide, an envelope), ramps over the whole tick
// instead, as libopenmpt does, though never over more than
// XM_MAX_SMOOTH_RAMP frames.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::SetVoiceGains(SXMVoice* psVoice, int32 iLeft, int32 iRight, bool bSmooth)
{
	lsize	uiFrames;

	if ((psVoice->iLeftTarget == iLeft) && (psVoice->iRightTarget == iRight) && ((psVoice->uiRampFrames > 0) || ((psVoice->iLeft == (iLeft << 16)) && (psVoice->iRight == (iRight << 16)))))
	{
		return;
	}
	uiFrames = ((((int64)iLeft + iRight) << 16) > ((int64)psVoice->iLeft + psVoice->iRight)) ? muiRampUpFrames : muiRampDownFrames;
	if ((uiFrames > 0) && bSmooth && (((psVoice->iLeftTarget | psVoice->iRightTarget) != 0) && ((iLeft | iRight) != 0)))
	{
		uiFrames = (muiTickFrames < uiFrames) ? uiFrames : ((muiTickFrames > XM_MAX_SMOOTH_RAMP) ? XM_MAX_SMOOTH_RAMP : muiTickFrames);
	}
	psVoice->iLeftTarget = iLeft;
	psVoice->iRightTarget = iRight;
	if (uiFrames == 0)
	{
		psVoice->iLeft = iLeft << 16;
		psVoice->iRight = iRight << 16;
		psVoice->uiRampFrames = 0;
		return;
	}
	psVoice->iLeftStep = ((iLeft << 16) - psVoice->iLeft) / (int32)uiFrames;
	psVoice->iRightStep = ((iRight << 16) - psVoice->iRight) / (int32)uiFrames;
	psVoice->uiRampFrames = uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// Mixes every channel's voices into the mix's frames uiFirstFrame on.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::Mix(lsize uiFirstFrame, lsize uiNumFrames)
{
	size			uiChannel;
	SXMChannel*		psChannel;

	memset(&mpiMixLeft[uiFirstFrame], 0, sizeof(int32) * uiNumFrames);
	memset(&mpiMixRight[uiFirstFrame], 0, sizeof(int32) * uiNumFrames);
	if (mpiBank == NULL)
	{
		return;
	}
	MixClick(&miClickLeft, &mpiMixLeft[uiFirstFrame], uiNumFrames);
	MixClick(&miClickRight, &mpiMixRight[uiFirstFrame], uiNumFrames);
	for (uiChannel = 0; uiChannel < mpcSong->NumChannels(); uiChannel++)
	{
		psChannel = &masChannels[uiChannel];
		MixVoice(&psChannel->sVoice, uiFirstFrame, uiNumFrames, false);
		MixVoice(&psChannel->sFade, uiFirstFrame, uiNumFrames, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a click's level (Q8) to uiNumFrames frames of the mix, taking a
// 256th off it before each.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::MixClick(int32* piClick, int32* piMix, lsize uiNumFrames)
{
	lsize	i;
	int32	iClick;

	iClick = *piClick;
	for (i = 0; (i < uiNumFrames) && (iClick != 0); i++)
	{
		iClick -= iClick / 256;
		if ((iClick < 256) && (iClick > -256))
		{
			iClick = 0;
		}
		piMix[i] += iClick / 256;
	}
	*piClick = iClick;
}


//////////////////////////////////////////////////////////////////////////
//
// The frame of the voice's sample after uiFrame's end, for interpolation:
// round its loop, or held at a ping-pong loop's end or the end of one that
// doesn't loop.
//
//////////////////////////////////////////////////////////////////////////
int32 CXMPlayer::GetFrame(SXMVoice* psVoice, lsize uiFrame)
{
	if (uiFrame < psVoice->uiLength)
	{
		return mpiBank[psVoice->uiFirstFrame + uiFrame];
	}
	if ((psVoice->uiLoopFrame == SOUND_CEL_NO_LOOP) || psVoice->bPingPong)
	{
		return mpiBank[psVoice->uiFirstFrame + psVoice->uiLength - 1];
	}
	return mpiBank[psVoice->uiFirstFrame + psVoice->uiLoopFrame + (uiFrame - psVoice->uiLength) % (psVoice->uiLength - psVoice->uiLoopFrame)];
}


//////////////////////////////////////////////////////////////////////////
//
// Adds uiNumFrames frames of a voice to the mix: each sample (linearly
// interpolated, or nearest) * its gain >> 14, the gains moving by their
// ramp steps.  The voice loops (forwards, or back and forth) or stops at
// its sample's end, where what it played dies away (the player's click).
// A fade voice (bFade) stops when it has faded out; a voice at no volume
// goes on playing silently.
//
//////////////////////////////////////////////////////////////////////////
void CXMPlayer::MixVoice(SXMVoice* psVoice, lsize uiFirstFrame, lsize uiNumFrames, bool bFade)
{
	lsize	i;
	lsize	uiFrame;
	int32	iSample;
	int32	iNext;
	int32	iOutLeft;
	int32	iOutRight;
	int32	iClickLeft;
	int32	iClickRight;
	int32*	piLeft;
	int32*	piRight;
	int16*	piSamples;
	uint64	uiEnd;
	uint64	uiLoop;
	uint64	uiLoopLength;

	if (!psVoice->bPlaying)
	{
		return;
	}
	piLeft = &mpiMixLeft[uiFirstFrame];
	piRight = &mpiMixRight[uiFirstFrame];
	piSamples = &mpiBank[psVoice->uiFirstFrame];
	uiEnd = (uint64)psVoice->uiLength << 16;
	uiLoop = (uint64)psVoice->uiLoopFrame << 16;
	uiLoopLength = uiEnd - uiLoop;
	for (i = 0; i < uiNumFrames; i++)
	{
		if (bFade && (psVoice->uiRampFrames == 0))
		{
			psVoice->bPlaying = false;
			break;
		}

		uiFrame = (lsize)(psVoice->uiPosition >> 16);
		iSample = piSamples[uiFrame];
		if (meInterpolation == MI_Linear)
		{
			iNext = (uiFrame + 1 < psVoice->uiLength) ? piSamples[uiFrame + 1] : GetFrame(psVoice, uiFrame + 1);
			//A 15 bit fraction, so a difference of 65535 times it fits 32 bits.
			iSample += ((iNext - iSample) * (int32)((psVoice->uiPosition & 0xFFFF) >> 1)) >> 15;
		}
		iOutLeft = (iSample * (psVoice->iLeft >> 16)) >> 14;
		iOutRight = (iSample * (psVoice->iRight >> 16)) >> 14;
		piLeft[i] += iOutLeft;
		piRight[i] += iOutRight;

		if (psVoice->uiRampFrames > 0)
		{
			psVoice->uiRampFrames--;
			if (psVoice->uiRampFrames == 0)
			{
				psVoice->iLeft = psVoice->iLeftTarget << 16;
				psVoice->iRight = psVoice->iRightTarget << 16;
			}
			else
			{
				psVoice->iLeft += psVoice->iLeftStep;
				psVoice->iRight += psVoice->iRightStep;
			}
		}

		if (!psVoice->bBackwards)
		{
			psVoice->uiPosition += psVoice->uiStep;
			if (psVoice->uiPosition >= uiEnd)
			{
				if (psVoice->uiLoopFrame == SOUND_CEL_NO_LOOP)
				{
					psVoice->bPlaying = false;
					iClickLeft = iOutLeft * 256;
					iClickRight = iOutRight * 256;
					MixClick(&iClickLeft, &piLeft[i + 1], uiNumFrames - i - 1);
					MixClick(&iClickRight, &piRight[i + 1], uiNumFrames - i - 1);
					miClickLeft += iClickLeft;
					miClickRight += iClickRight;
					break;
				}
				if (psVoice->bPingPong)
				{
					//Back from the loop's end by as far as it went past it (just short of the end, to stay in the sample).
					psVoice->uiPosition = 2 * uiEnd - psVoice->uiPosition - 1;
					psVoice->bBackwards = true;
					if ((psVoice->uiPosition < uiLoop) || (psVoice->uiPosition >= uiEnd))
					{
						psVoice->uiPosition = uiLoop;
					}
				}
				else
				{
					psVoice->uiPosition = uiLoop + (psVoice->uiPosition - uiEnd) % uiLoopLength;
				}
			}
		}
		else
		{
			if (psVoice->uiPosition < uiLoop + psVoice->uiStep)
			{
				//Forwards from the loop's start by as far as it went before it.
				psVoice->uiPosition = 2 * uiLoop + psVoice->uiStep - psVoice->uiPosition;
				psVoice->bBackwards = false;
				if (psVoice->uiPosition >= uiEnd)
				{
					psVoice->uiPosition = uiLoop;
				}
			}
			else
			{
				psVoice->uiPosition -= psVoice->uiStep;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CXMPlayer::IsFinished(void) const
{
	return mbFinished;
}


//////////////////////////////////////////////////////////////////////////
//
// The order, row and tick last played.
//
//////////////////////////////////////////////////////////////////////////
size CXMPlayer::GetOrder(void) const
{
	return muiOrder;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CXMPlayer::GetRow(void) const
{
	return muiRow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CXMPlayer::GetTick(void) const
{
	return muiTick;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CXMPlayer::GetSpeed(void) const
{
	return muiSpeed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CXMPlayer::GetTempo(void) const
{
	return muiTempo;
}


//////////////////////////////////////////////////////////////////////////
//
// 0 to 64.
//
//////////////////////////////////////////////////////////////////////////
int CXMPlayer::GetGlobalVolume(void) const
{
	return miGlobalVolume;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
lsize CXMPlayer::GetFramesPlayed(void) const
{
	return muiFramesPlayed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SXMChannel* CXMPlayer::GetChannel(size uiChannel)
{
	if (uiChannel >= XM_MAX_CHANNELS)
	{
		return NULL;
	}
	return &masChannels[uiChannel];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CXMPlayer::NumChannels(void) const
{
	return mpcSong->NumChannels();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CXMPlayer::GetSampleRate(void) const
{
	return muiSampleRate;
}

