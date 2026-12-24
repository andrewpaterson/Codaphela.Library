#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SupportLib/XMReader.h"
#include "SupportLib/XMPlayer.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/DiskFile.h"
#include "SupportLib/WAVWriter.h"
#include "TestLib/AssertFile.h"
#include "TestLib/Assert.h"


//The modules are made by Input/XM/MakeXM.py, which documents what each row does.  Each was checked against libopenmpt
//when written (CommonLibraries' Tools/RenderSong/RenderSong/CompareXM.py), channel by channel: every one matched but Instruments.xm's
//L08, where libopenmpt fades the note and FastTracker 2 (and this player) holds it at the envelope's sustain point.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMReader(void)
{
	Ptr<CXMSong>	pcSong;
	Ptr<CSoundCel>	pcCel;
	SXMInstrument*	psInstrument;
	SXMSample*		psSample;
	SLogConfig		sLogConfig;
	size			uiRow;

	pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Instruments.xm");
	AssertTrue(pcSong.IsNotNull());
	if (pcSong.IsNull())
	{
		return;
	}
	AssertString("Instruments", pcSong->GetTitle());
	AssertString("MakeXM.py", pcSong->GetTracker());
	AssertSize(2, pcSong->NumChannels());
	AssertSize(3, pcSong->NumInstruments());
	AssertSize(3, pcSong->NumSamples());
	AssertSize(2, pcSong->NumPatterns());
	AssertSize(64, pcSong->NumRows(0));
	AssertSize(32, pcSong->NumRows(1));
	AssertSize(2, pcSong->GetSongLength());
	AssertInt(1, pcSong->GetOrder(1));
	AssertTrue(pcSong->IsLinear());
	AssertSize(6, pcSong->GetSpeed());
	AssertSize(125, pcSong->GetTempo());

	//Instrument 1: two samples, a sample map, envelopes, auto vibrato and fadeout.
	psInstrument = pcSong->GetInstrument(1);
	AssertString("Two samples", psInstrument->szName);
	AssertSize(0, psInstrument->uiFirstSample);
	AssertSize(2, psInstrument->uiNumSamples);
	AssertSize(0, pcSong->GetInstrumentSample(1, 48));
	AssertSize(1, pcSong->GetInstrumentSample(1, 49));
	AssertInt(4, psInstrument->sVolume.uiNumPoints);
	AssertInt(8, psInstrument->sVolume.auiTicks[2]);
	AssertInt(32, psInstrument->sVolume.auiValues[2]);
	AssertInt(2, psInstrument->sVolume.uiSustain);
	AssertInt(2, psInstrument->sVolume.uiLoopStart);
	AssertInt(3, psInstrument->sVolume.uiLoopEnd);
	AssertInt(XM_ENVELOPE_ON | XM_ENVELOPE_SUSTAIN | XM_ENVELOPE_LOOP, psInstrument->sVolume.uiFlags);
	AssertInt(2, psInstrument->sPan.uiNumPoints);
	AssertInt(XM_ENVELOPE_ON, psInstrument->sPan.uiFlags);
	AssertInt(8, psInstrument->uiVibratoDepth);
	AssertInt(16, psInstrument->uiVibratoRate);
	AssertInt(4096, psInstrument->uiFadeout);

	//The samples are cels in one signed 16 bit bank: the 8 bit square shifted up 8, the 16 bit ramp ping-pong looped.
	AssertInt(PT_int16, pcSong->GetSampleBank()->GetSound()->GetPrimitiveType());
	psSample = pcSong->GetSample(0);
	AssertString("Square", psSample->szName);
	AssertFalse(psSample->b16Bit);
	pcCel = pcSong->GetSampleBank()->GetCel(psSample->uiCel);
	AssertLSize(32, pcCel->GetNumFrames());
	AssertLSize(0, pcCel->GetLoopFrame());
	AssertDouble(0.5, pcCel->GetSample(0, 0), 12);
	AssertDouble(-0.5, pcCel->GetSample(16, 0), 12);
	psSample = pcSong->GetSample(1);
	AssertTrue(psSample->b16Bit);
	AssertTrue(psSample->bPingPong);
	pcCel = pcSong->GetSampleBank()->GetCel(psSample->uiCel);
	AssertLSize(256, pcCel->GetNumFrames());
	AssertLSize(128, pcCel->GetLoopFrame());
	AssertDouble(-1.0, pcCel->GetSample(0, 0), 12);
	AssertDouble(0.0, pcCel->GetSample(128, 0), 12);

	//Instrument 2's sample is ModPlug ADPCM, an octave up, panned left.
	psSample = pcSong->GetSample(2);
	AssertInt(12, psSample->iRelativeNote);
	AssertInt(16, psSample->iFineTune);
	AssertInt(0, psSample->uiPan);
	pcCel = pcSong->GetSampleBank()->GetCel(psSample->uiCel);
	AssertLSize(32, pcCel->GetNumFrames());
	AssertDouble(60.0 / 128.0, pcCel->GetSample(3, 0), 12);
	AssertDouble(-60.0 / 128.0, pcCel->GetSample(20, 0), 12);

	AssertSize(0, pcSong->GetInstrument(3)->uiNumSamples);
	AssertSize(XM_NO_SAMPLE, pcSong->GetInstrumentSample(3, 48));

	AssertInt(37, pcSong->GetNote(0, 0, 0)->uiNote);
	AssertInt(1, pcSong->GetNote(0, 0, 0)->uiInstrument);
	AssertInt(XM_NOTE_KEY_OFF, pcSong->GetNote(0, 4, 0)->uiNote);
	AssertInt(XM_EFFECT_ENVELOPE_POSITION, pcSong->GetNote(0, 14, 0)->uiEffect);
	AssertInt(8, pcSong->GetNote(0, 14, 0)->uiParam);
	AssertInt(0, pcSong->GetNote(0, 1, 0)->uiNote);
	for (uiRow = 0; uiRow < 32; uiRow++)
	{
		AssertInt(0, pcSong->GetNote(1, uiRow, 1)->uiNote);
	}

	pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Amiga.xm");
	AssertTrue(pcSong.IsNotNull());
	AssertFalse(pcSong->IsLinear());

	sLogConfig = gcLogger.SetSilent();
	AssertTrue(LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Truncated.xm").IsNull());
	AssertTrue(LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Version.xm").IsNull());
	AssertTrue(LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Garbage.xm").IsNull());
	AssertTrue(LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Missing.xm").IsNull());
	gcLogger.SetConfig(&sLogConfig);

	pcSong = NULL;
	pcCel = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Linear periods are 64 a semitone from C-4's 4608; Amiga periods are
// 1712 at C-4 and halve each octave up.
//
//////////////////////////////////////////////////////////////////////////
void TestXMPlayerPeriods(void)
{
	CXMPlayer		cPlayer;
	Ptr<CXMSong>	pcSong;

	pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Basic.xm");
	cPlayer.Init(pcSong);
	AssertInt(4608, cPlayer.GetNotePeriod(49, 0));
	AssertInt(4544, cPlayer.GetNotePeriod(50, 0));
	AssertInt(3840, cPlayer.GetNotePeriod(61, 0));
	AssertInt(3832, cPlayer.GetNotePeriod(61, 16));
	AssertInt(4612, cPlayer.GetNotePeriod(49, -8));
	AssertDouble(8363.0, cPlayer.GetFrequency(4608), 6);
	AssertDouble(16726.0, cPlayer.GetFrequency(3840), 6);
	cPlayer.Kill();

	pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Amiga.xm");
	cPlayer.Init(pcSong);
	AssertInt(1712, cPlayer.GetNotePeriod(49, 0));
	AssertInt(856, cPlayer.GetNotePeriod(61, 0));
	AssertInt(3424, cPlayer.GetNotePeriod(37, 0));
	AssertDouble(8363.0, cPlayer.GetFrequency(1712), 6);
	AssertDouble(16726.0, cPlayer.GetFrequency(856), 6);
	cPlayer.Kill();

	pcSong = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A looped square wave note on channel 0 for 64 rows of 6 ticks.
//
//////////////////////////////////////////////////////////////////////////
void TestXMPlayerBasic(void)
{
	CXMPlayer		cPlayer;
	Ptr<CSound>		pcSound;
	SXMChannel*		psChannel;
	size			i;
	int				iCrossings;
	float64			fPrevious;
	float64			fSample;
	float64			afStereo[2 * 2];
	int16			aiStereo[882 * 2];

	Ptr<CXMSong> pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Basic.xm");

	cPlayer.Init(pcSong, 44100);
	AssertLSize(882, cPlayer.SkipTick());
	psChannel = cPlayer.GetChannel(0);
	AssertInt(4608, psChannel->iPeriod);
	AssertInt(64, psChannel->iVolume);
	AssertInt(XM_FINAL_VOLUME_ONE, psChannel->iFinalVolume);
	AssertInt(128, psChannel->iFinalPan);
	AssertTrue(psChannel->sVoice.bPlaying);
	AssertFalse(cPlayer.GetChannel(1)->sVoice.bPlaying);
	cPlayer.Kill();

	cPlayer.Init(pcSong, 44100);
	pcSound = cPlayer.RenderSong(LT_Persistent, PT_float32);
	AssertTrue(cPlayer.IsFinished());
	cPlayer.Kill();
	AssertLSize((lsize)64 * 6 * 882, pcSound->GetNumFrames());
	AssertInt((int32)44100, pcSound->GetSampleRate());

	//C-4 plays the 32 frame square at 8363 Hz: 261 Hz.
	iCrossings = 0;
	fPrevious = pcSound->GetSample(0, 0);
	for (i = 1; i < 44100; i++)
	{
		fSample = pcSound->GetSample(i, 0);
		if ((fSample >= 0.0) != (fPrevious >= 0.0))
		{
			iCrossings++;
		}
		fPrevious = fSample;
	}
	AssertTrue(fabs(iCrossings - 2.0 * 8363.0 / 32.0) <= 2.0);

	//Full volume in the middle: the square's half scale * the gain (0.375) * half on each side.
	AssertDouble(0.09375, fabs(pcSound->GetSample(1000, 0)), 6);
	AssertDouble(0.09375, fabs(pcSound->GetSample(1000, 1)), 6);

	//Ramped, the note starts from silence.  Without ramping it starts at once, and the gain scales it.
	cPlayer.Init(pcSong, 44100);
	AssertLSize(2, cPlayer.Render(afStereo, 2));
	AssertDouble(0.0, afStereo[0], 12);
	cPlayer.Kill();
	cPlayer.Init(pcSong, 44100);
	cPlayer.SetVolumeRamping(false);
	cPlayer.SetGain(0.75);
	AssertLSize(2, cPlayer.Render(afStereo, 2));
	AssertDouble(0.1875, afStereo[0], 6);
	AssertDouble(0.1875, afStereo[1], 6);
	AssertLSize(882, cPlayer.Render(aiStereo, 882));
	AssertInt(6144, aiStereo[100]);

	//Restart goes back to the start.
	AssertLSize(884, cPlayer.GetFramesPlayed());
	cPlayer.Restart();
	AssertLSize(0, cPlayer.GetFramesPlayed());
	AssertSize(0, cPlayer.GetRow());
	AssertLSize(882, cPlayer.SkipTick());
	AssertSize(0, cPlayer.GetTick());
	cPlayer.Kill();

	pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Amiga.xm");
	cPlayer.Init(pcSong, 44100);
	cPlayer.SkipTick();
	AssertInt(1712, cPlayer.GetChannel(0)->iPeriod);
	cPlayer.Kill();

	pcSong = NULL;
	pcSound = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Plays one tick (mixing it so samples move) and checks it was the
// expected order, row and tick.
//
//////////////////////////////////////////////////////////////////////////
SXMChannel* PlayXMTick(CXMPlayer* pcPlayer, size uiOrder, size uiRow, size uiTick, size uiFrames)
{
	float64	afStereo[882 * 2];

	AssertLSize(uiFrames, pcPlayer->Render(afStereo, uiFrames));
	AssertSize(uiOrder, pcPlayer->GetOrder());
	AssertSize(uiRow, pcPlayer->GetRow());
	AssertSize(uiTick, pcPlayer->GetTick());
	return pcPlayer->GetChannel(0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMPlayerEffects(void)
{
	CXMPlayer		cPlayer;
	SXMChannel*		psChannel;
	size			uiTick;
	size			uiRow;
	int				aiArpeggio[6] = { 4480, 4032, 4224, 4480, 4032, 4224 };
	bool			bVibrato;
	bool			bTremolo;
	lsize			uiFramesBefore;

	Ptr<CXMSong> pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Effects.xm");
	cPlayer.Init(pcSong, 44100);

	//Row 0: C-4 and volume 32 from the volume column.
	psChannel = PlayXMTick(&cPlayer, 0, 0, 0, 882);
	AssertInt(32, psChannel->iVolume);
	AssertInt(4608, psChannel->iPeriod);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 0, uiTick, 882);
	}

	//Row 1: A04.
	psChannel = PlayXMTick(&cPlayer, 0, 1, 0, 882);
	AssertInt(32, psChannel->iVolume);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 1, uiTick, 882);
		AssertInt(32 - 4 * (int)uiTick, psChannel->iVolume);
	}

	//Row 2: 102, 4 a step on linear periods.
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 2, uiTick, 882);
		AssertInt(4608 - 8 * (int)uiTick, psChannel->iPeriod);
	}

	//Row 3: 203.
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 3, uiTick, 882);
		AssertInt(4568 + 12 * (int)uiTick, psChannel->iPeriod);
	}

	//Rows 4 and 5: tone portamento to D-4 (4480) by 16, without starting the note again.
	psChannel = PlayXMTick(&cPlayer, 0, 4, 0, 882);
	AssertInt(4628, psChannel->iPeriod);
	AssertInt(4480, psChannel->iPortaTarget);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 4, uiTick, 882);
		AssertInt(4628 - 16 * (int)uiTick, psChannel->iPeriod);
	}
	PlayXMTick(&cPlayer, 0, 5, 0, 882);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 5, uiTick, 882);
		AssertInt(uiTick < 5 ? 4548 - 16 * (int)uiTick : 4480, psChannel->iPeriod);
	}

	//Row 6: arpeggio 047, in FastTracker 2's order.
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 6, uiTick, 882);
		AssertInt(aiArpeggio[uiTick], psChannel->iOutPeriod);
		AssertInt(4480, psChannel->iPeriod);
	}

	//Row 7: E13.
	psChannel = PlayXMTick(&cPlayer, 0, 7, 0, 882);
	AssertInt(4468, psChannel->iPeriod);
	AssertInt(4468, psChannel->iOutPeriod);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 7, uiTick, 882);
	}

	//Row 8: vibrato moves the period played, not the period.
	bVibrato = false;
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 8, uiTick, 882);
		AssertInt(4468, psChannel->iPeriod);
		bVibrato |= psChannel->iOutPeriod != 4468;
	}
	AssertTrue(bVibrato);

	//Row 9: volume 12 from the volume column and a tremolo on it.
	bTremolo = false;
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 9, uiTick, 882);
		AssertInt(12, psChannel->iVolume);
		bTremolo |= psChannel->iOutVolume != 12;
	}
	AssertTrue(bTremolo);

	//Row 10: EC3.  The tremolo stopping leaves the volume it changed.
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 10, uiTick, 882);
		AssertInt(uiTick < 3 ? 12 : 0, psChannel->iVolume);
		AssertInt(uiTick < 3 ? 12 : 0, psChannel->iOutVolume);
	}

	//Row 11: ED2 plays the row's note, instrument and all, on tick 2.
	psChannel = PlayXMTick(&cPlayer, 0, 11, 0, 882);
	AssertInt(0, psChannel->iVolume);
	AssertInt(4468, psChannel->iPeriod);
	psChannel = PlayXMTick(&cPlayer, 0, 11, 1, 882);
	AssertInt(0, psChannel->iVolume);
	cPlayer.SkipTick();
	psChannel = cPlayer.GetChannel(0);
	AssertSize(2, cPlayer.GetTick());
	AssertInt(64, psChannel->iVolume);
	AssertInt(4608, psChannel->iPeriod);
	AssertLSize(0, (lsize)psChannel->sVoice.uiPosition);
	for (uiTick = 3; uiTick < 6; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 11, uiTick, 882);
	}

	//Row 12: R03 plays the note again on tick 3.
	PlayXMTick(&cPlayer, 0, 12, 0, 882);
	PlayXMTick(&cPlayer, 0, 12, 1, 882);
	psChannel = PlayXMTick(&cPlayer, 0, 12, 2, 882);
	AssertTrue(psChannel->sVoice.uiPosition > 0);
	cPlayer.SkipTick();
	AssertSize(3, cPlayer.GetTick());
	AssertLSize(0, (lsize)cPlayer.GetChannel(0)->sVoice.uiPosition);
	PlayXMTick(&cPlayer, 0, 12, 4, 882);
	PlayXMTick(&cPlayer, 0, 12, 5, 882);

	//Row 13: instrument 2's sample from 256.
	cPlayer.SkipTick();
	AssertSize(13, cPlayer.GetRow());
	psChannel = cPlayer.GetChannel(0);
	AssertSize(1, psChannel->uiSample);
	AssertLSize((lsize)256 << 16, (lsize)psChannel->sVoice.uiPosition);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 13, uiTick, 882);
	}

	//Row 14: speed 3, and channel 1 panned.
	PlayXMTick(&cPlayer, 0, 14, 0, 882);
	AssertSize(3, cPlayer.GetSpeed());
	AssertInt(0x40, cPlayer.GetChannel(1)->iPan);
	PlayXMTick(&cPlayer, 0, 14, 1, 882);
	PlayXMTick(&cPlayer, 0, 14, 2, 882);

	//Row 15: tempo 250 halves the ticks.
	PlayXMTick(&cPlayer, 0, 15, 0, 441);
	AssertSize(250, cPlayer.GetTempo());
	PlayXMTick(&cPlayer, 0, 15, 1, 441);
	PlayXMTick(&cPlayer, 0, 15, 2, 441);

	//Rows 16 and 17: global volume 32, then down 2 a tick.
	PlayXMTick(&cPlayer, 0, 16, 0, 441);
	AssertInt(32, cPlayer.GetGlobalVolume());
	AssertInt(128, cPlayer.GetChannel(0)->iFinalVolume);
	PlayXMTick(&cPlayer, 0, 16, 1, 441);
	PlayXMTick(&cPlayer, 0, 16, 2, 441);
	for (uiTick = 0; uiTick < 3; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 17, uiTick, 441);
		AssertInt(32 - 2 * (int)uiTick, cPlayer.GetGlobalVolume());
	}

	//Row 18: X12.
	psChannel = PlayXMTick(&cPlayer, 0, 18, 0, 441);
	AssertInt(4606, psChannel->iPeriod);
	PlayXMTick(&cPlayer, 0, 18, 1, 441);
	PlayXMTick(&cPlayer, 0, 18, 2, 441);

	//Row 19: the volume column slides down 2 a tick.
	for (uiTick = 0; uiTick < 3; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 19, uiTick, 441);
		AssertInt(64 - 2 * (int)uiTick, psChannel->iVolume);
	}

	//Row 20: a fine volume slide up 3 on tick 0, and channel 1's pan slides right 4 a tick.
	for (uiTick = 0; uiTick < 3; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 20, uiTick, 441);
		AssertInt(63, psChannel->iVolume);
		AssertInt(0x40 + 4 * (int)uiTick, cPlayer.GetChannel(1)->iPan);
	}

	//Row 21: pan $40 from the volume column.
	psChannel = PlayXMTick(&cPlayer, 0, 21, 0, 441);
	AssertInt(0x40, psChannel->iPan);
	PlayXMTick(&cPlayer, 0, 21, 1, 441);
	PlayXMTick(&cPlayer, 0, 21, 2, 441);

	//Row 22: pattern delay; 9 ticks.
	for (uiTick = 0; uiTick < 9; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 22, uiTick, 441);
	}

	//Rows 23 and 24 three times.
	for (uiRow = 0; uiRow < 6; uiRow++)
	{
		for (uiTick = 0; uiTick < 3; uiTick++)
		{
			PlayXMTick(&cPlayer, 0, 23 + uiRow % 2, uiTick, 441);
		}
	}

	//Row 25 breaks to order 1 row 5, which jumps to order 0 row 0 and ends the song.
	for (uiTick = 0; uiTick < 3; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 25, uiTick, 441);
	}
	for (uiTick = 0; uiTick < 3; uiTick++)
	{
		PlayXMTick(&cPlayer, 1, 5, uiTick, 441);
	}
	AssertFalse(cPlayer.IsFinished());
	uiFramesBefore = cPlayer.GetFramesPlayed();
	AssertLSize(0, cPlayer.SkipTick());
	AssertTrue(cPlayer.IsFinished());
	AssertLSize(uiFramesBefore, cPlayer.GetFramesPlayed());
	cPlayer.Kill();

	//The whole song: 14 rows of 6 x 882, 1 of 3 x 882, then 7 rows of 3 x 441 and 9 + 18 + 3 + 3 ticks of 441.
	cPlayer.Init(pcSong, 44100);
	Ptr<CSound> pcSound = cPlayer.RenderSong(LT_Persistent, PT_float32);
	cPlayer.Kill();
	AssertLSize((lsize)14 * 6 * 882 + 3 * 882 + (7 * 3 + 9 + 18 + 3 + 3) * 441, pcSound->GetNumFrames());
	AssertTrue(SaveWAV(pcSound, "Output" _FS_ "XMEffects.wav"));

	pcSong = NULL;
	pcSound = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Instruments: sample maps, envelopes, key off and fadeout.
//
//////////////////////////////////////////////////////////////////////////
void TestXMPlayerInstruments(void)
{
	CXMPlayer		cPlayer;
	SXMChannel*		psChannel;
	size			uiTick;
	int				aiEnvelope[6] = { 0, 16, 32, 48, 64, 56 };

	Ptr<CXMSong> pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Instruments.xm");
	cPlayer.Init(pcSong, 44100);

	//Rows 0 and 1: C-3 plays the 8 bit square.  The volume envelope rises to 64 by tick 4 then falls; the pan envelope
	//swings right, to 256 at its tick 10.
	psChannel = NULL;
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 0, uiTick, 882);
		AssertSize(0, psChannel->uiSample);
		AssertInt(aiEnvelope[uiTick] * 4, psChannel->iFinalVolume);
	}
	AssertInt(188, psChannel->iFinalPan);
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 1, uiTick, 882);
	}
	AssertInt(256, psChannel->iFinalPan);

	//Rows 2 and 3: C-5 plays the 16 bit ramp, its envelope from the start again, held at its sustain point (32).
	psChannel = PlayXMTick(&cPlayer, 0, 2, 0, 882);
	AssertSize(1, psChannel->uiSample);
	AssertInt(0, psChannel->iFinalVolume);
	AssertInt(3840, psChannel->iPeriod);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 2, uiTick, 882);
	}
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 3, uiTick, 882);
	}
	AssertInt(128, psChannel->iFinalVolume);
	AssertTrue(psChannel->bKeyOn);

	//Row 4: key off.  The fadeout takes 4096 a tick off 32768, and the envelope goes on from its sustain point (32) towards
	//48, 2 a tick, then loops.
	psChannel = PlayXMTick(&cPlayer, 0, 4, 0, 882);
	AssertFalse(psChannel->bKeyOn);
	AssertInt((int)(32768 - 4096), psChannel->iFadeout);
	AssertInt((32 * 4 * 7) / 8, psChannel->iFinalVolume);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		psChannel = PlayXMTick(&cPlayer, 0, 4, uiTick, 882);
		AssertInt((int)(32768 - 4096 * (1 + (int)uiTick)), psChannel->iFadeout);
		AssertInt(((32 + 2 * (int)uiTick) * 4 * (7 - (int)uiTick)) / 8, psChannel->iFinalVolume);
	}
	PlayXMTick(&cPlayer, 0, 5, 0, 882);
	psChannel = PlayXMTick(&cPlayer, 0, 5, 1, 882);
	AssertInt(0, psChannel->iFadeout);
	AssertInt(0, psChannel->iFinalVolume);

	//Row 12: instrument 2's ADPCM sample, an octave up and finetuned, panned left by the sample.
	for (uiTick = 2; uiTick < 6; uiTick++)
	{
		PlayXMTick(&cPlayer, 0, 5, uiTick, 882);
	}
	while (cPlayer.GetRow() < 11)
	{
		cPlayer.SkipTick();
	}
	while (cPlayer.GetRow() == 11)
	{
		cPlayer.SkipTick();
	}
	psChannel = cPlayer.GetChannel(0);
	AssertSize(12, cPlayer.GetRow());
	AssertSize(2, psChannel->uiSample);
	AssertInt(3832, psChannel->iPeriod);
	AssertInt(0, psChannel->iPan);
	AssertTrue(psChannel->bKeyOn);
	AssertTrue(psChannel->sVoice.bPlaying);

	//Row 13: an instrument without samples stops the note.
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		cPlayer.SkipTick();
	}
	AssertSize(13, cPlayer.GetRow());
	AssertFalse(cPlayer.GetChannel(0)->sVoice.bPlaying);
	for (uiTick = 1; uiTick < 6; uiTick++)
	{
		cPlayer.SkipTick();
	}

	//Row 14: L08 puts the volume envelope on its sustain point, where it stays.
	for (uiTick = 0; uiTick < 6; uiTick++)
	{
		cPlayer.SkipTick();
		AssertSize(14, cPlayer.GetRow());
		AssertInt(128, cPlayer.GetChannel(0)->iFinalVolume);
	}

	//Row 15: K02 is a key off on tick 2.
	cPlayer.SkipTick();
	cPlayer.SkipTick();
	AssertTrue(cPlayer.GetChannel(0)->bKeyOn);
	cPlayer.SkipTick();
	AssertSize(15, cPlayer.GetRow());
	AssertFalse(cPlayer.GetChannel(0)->bKeyOn);
	for (uiTick = 3; uiTick < 6; uiTick++)
	{
		cPlayer.SkipTick();
	}

	//Row 16: F00 ends the song before the row plays.
	AssertFalse(cPlayer.IsFinished());
	AssertLSize(0, cPlayer.SkipTick());
	AssertTrue(cPlayer.IsFinished());
	AssertLSize((lsize)16 * 6 * 882, cPlayer.GetFramesPlayed());
	cPlayer.Kill();

	pcSong = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The RMS level of each side for every row: a small fingerprint of a
// render that changes if the player plays anything differently.
//
//////////////////////////////////////////////////////////////////////////
void PrintXMRowLevels(Ptr<CSound> pcSound, size uiRowFrames, CChars* psz)
{
	size	uiRow;
	size	uiNumRows;
	lsize	i;
	size	c;
	float64	fSample;
	float64	afSum[2];

	uiNumRows = (size)(pcSound->GetNumFrames() / uiRowFrames);
	for (uiRow = 0; uiRow < uiNumRows; uiRow++)
	{
		afSum[0] = 0.0;
		afSum[1] = 0.0;
		for (i = (lsize)uiRow * uiRowFrames; i < ((lsize)uiRow + 1) * uiRowFrames; i++)
		{
			for (c = 0; c < 2; c++)
			{
				fSample = pcSound->GetSample(i, c);
				afSum[c] += fSample * fSample;
			}
		}
		//Millionths, as integers.
		psz->Append((int32)uiRow);
		psz->Append(" ");
		psz->Append((int32)floor(sqrt(afSum[0] / uiRowFrames) * 1000000.0 + 0.5));
		psz->Append(" ");
		psz->Append((int32)floor(sqrt(afSum[1] / uiRowFrames) * 1000000.0 + 0.5));
		psz->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The original tune in Input/XM/MakeXM.py: orders 0, 1, 1 of 64 rows at
// speed 6 and 140 BPM.  Written to Output/XMTune.wav.
//
//////////////////////////////////////////////////////////////////////////
void TestXMPlayerTune(void)
{
	CXMPlayer	cPlayer;
	CChars		sz;
	CFileBasic	cFile;
	lsize		i;
	size		c;
	float64		fPeak;
	float64		fSample;
	float64		afSum[2];
	size		uiOrders;
	size		uiLastOrder;

	Ptr<CXMSong> pcSong = LoadXM(LT_Persistent, "Input" _FS_ "XM" _FS_ "Tune.xm");
	AssertString("Codaphela XM Tune", pcSong->GetTitle());
	AssertSize(3, pcSong->GetSongLength());
	AssertSize(1, pcSong->GetRestart());

	//32000 Hz 16 bit keeps the sound under the tests' 4MB allocation limit.  A tick is 571 frames.
	cPlayer.Init(pcSong, 32000);
	Ptr<CSound> pcSound = cPlayer.RenderSong(LT_Persistent, PT_int16);
	AssertTrue(cPlayer.IsFinished());
	cPlayer.Kill();
	AssertLSize((lsize)3 * 64 * 6 * 571, pcSound->GetNumFrames());

	//No clipping, and both sides are playing.
	fPeak = 0.0;
	afSum[0] = 0.0;
	afSum[1] = 0.0;
	for (i = 0; i < pcSound->GetNumFrames(); i++)
	{
		for (c = 0; c < 2; c++)
		{
			fSample = fabs(pcSound->GetSample(i, c));
			fPeak = fSample > fPeak ? fSample : fPeak;
			afSum[c] += fSample;
		}
	}
	AssertTrue(fPeak < 1.0);
	AssertTrue(afSum[0] / pcSound->GetNumFrames() > 0.02);
	AssertTrue(afSum[1] / pcSound->GetNumFrames() > 0.02);

	AssertTrue(SaveWAV(pcSound, "Output" _FS_ "XMTune.wav"));

	sz.Init();
	PrintXMRowLevels(pcSound, 6 * 571, &sz);
	cFile.Init(DiskFile("Output" _FS_ "XMTune-levels.txt"));
	if (cFile.Open(EFM_Write_Create))
	{
		cFile.WriteData(sz.Text(), sz.Length());
		cFile.Close();
	}
	cFile.Kill();
	AssertFileString("Input" _FS_ "XM" _FS_ "Tune-levels-expected.txt", sz.Text());
	sz.Kill();

	//Looping, the song goes back to its restart order (1) where it would have ended, and on.
	cPlayer.Init(pcSong, 32000);
	cPlayer.SetLooping(true);
	uiOrders = 0;
	uiLastOrder = 0;
	while (cPlayer.GetFramesPlayed() < (lsize)8 * 64 * 6 * 571)
	{
		AssertLSize(571, cPlayer.SkipTick());
		if (cPlayer.GetOrder() != uiLastOrder)
		{
			uiOrders++;
			uiLastOrder = cPlayer.GetOrder();
		}
	}
	AssertFalse(cPlayer.IsFinished());
	AssertSize(7, uiOrders);
	AssertSize(1, cPlayer.GetOrder());
	cPlayer.Kill();

	pcSong = NULL;
	pcSound = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestXMPlayer(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestXMReader();
	TestXMPlayerPeriods();
	TestXMPlayerBasic();
	TestXMPlayerEffects();
	TestXMPlayerInstruments();
	TestXMPlayerTune();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
