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
#ifndef __XM_SONG_H__
#define __XM_SONG_H__
#include "StandardLib/Object.h"
#include "SoundCelGroup.h"


#define XM_MAX_CHANNELS				32
#define XM_MAX_ORDERS				256
#define XM_MAX_PATTERNS				256
#define XM_MAX_ROWS					256
#define XM_MAX_INSTRUMENTS			128
#define XM_MAX_INSTRUMENT_SAMPLES	16
#define XM_MAX_ENVELOPE_POINTS		12
#define XM_NUM_NOTES				96			//C-0 to B-7, notes 1 to 96.
#define XM_NOTE_KEY_OFF				97
#define XM_NO_CEL					ARRAY_ELEMENT_NOT_FOUND
#define XM_NO_SAMPLE				ARRAY_ELEMENT_NOT_FOUND

//An envelope's flags, as the file has them.
#define XM_ENVELOPE_ON				0x01
#define XM_ENVELOPE_SUSTAIN			0x02
#define XM_ENVELOPE_LOOP			0x04

//The effects after F, as FastTracker 2 shows them: G is 16 and so on to Z, 35.
#define XM_EFFECT_GLOBAL_VOLUME			0x10	//G
#define XM_EFFECT_GLOBAL_VOLUME_SLIDE	0x11	//H
#define XM_EFFECT_KEY_OFF				0x14	//K
#define XM_EFFECT_ENVELOPE_POSITION		0x15	//L
#define XM_EFFECT_PANNING_SLIDE			0x19	//P
#define XM_EFFECT_MULTI_RETRIG			0x1B	//R
#define XM_EFFECT_TREMOR				0x1D	//T
#define XM_EFFECT_EXTRA_FINE_PORTA		0x21	//X
#define XM_NUM_EFFECTS					36


//One cell of a pattern.
struct SXMNote
{
	uint8	uiNote;			//1 to 96 (C-0 to B-7), XM_NOTE_KEY_OFF, zero for none.
	uint8	uiInstrument;	//1 to 128, zero for none.
	uint8	uiVolume;		//The volume column: $10 to $50 a volume, $60 to $FF a volume column effect, zero for none.
	uint8	uiEffect;		//0 to XM_NUM_EFFECTS - 1.
	uint8	uiParam;
};


//A volume or panning envelope: points of a tick and a value (0 to 64), a sustain point and a loop.
struct SXMEnvelope
{
	uint16	auiTicks[XM_MAX_ENVELOPE_POINTS];
	uint8	auiValues[XM_MAX_ENVELOPE_POINTS];
	uint8	uiNumPoints;
	uint8	uiSustain;
	uint8	uiLoopStart;
	uint8	uiLoopEnd;
	uint8	uiFlags;		//XM_ENVELOPE_ON, XM_ENVELOPE_SUSTAIN and XM_ENVELOPE_LOOP.
};


struct SXMSample
{
	char	szName[23];
	uint8	uiVolume;		//0 to 64.
	int8	iFineTune;		//-128 to 127, 128ths of a semitone.
	uint8	uiPan;			//0 left to 255 right.
	int8	iRelativeNote;	//Semitones added to every note.
	bool	b16Bit;			//The file's samples were 16 bit (every sample is 16 bit in the bank).
	bool	bPingPong;		//The loop plays forwards then backwards.
	size	uiCel;			//The sample's cel in the song's sample bank, XM_NO_CEL if it is empty.
};


struct SXMInstrument
{
	char		szName[23];
	size		uiFirstSample;							//The instrument's first sample in the song's samples.
	size		uiNumSamples;							//0 to XM_MAX_INSTRUMENT_SAMPLES.
	uint8		auiSampleMap[XM_NUM_NOTES];				//The instrument's sample (0 to uiNumSamples - 1) for each note.
	SXMEnvelope	sVolume;
	SXMEnvelope	sPan;
	uint8		uiVibratoType;							//0 sine, 1 square, 2 ramp down, 3 ramp up.
	uint8		uiVibratoSweep;							//Ticks for the vibrato to reach its depth.
	uint8		uiVibratoDepth;
	uint8		uiVibratoRate;
	uint16		uiFadeout;								//Taken off a volume of 32768 each tick after a key off.
};


//A FastTracker 2 extended module: instruments of up to 16 samples, each sample a cel in one signed 16 bit sound bank,
//patterns of up to 256 rows and the order list.
//Design page: Docs/libraries/supportlib/sound.md
class CXMSong : public CObject
{
CONSTRUCTABLE(CXMSong);
DESTRUCTABLE(CXMSong);
protected:
	char					mszTitle[21];
	char					mszTracker[21];
	size					muiNumChannels;
	size					muiNumInstruments;
	size					muiNumSamples;
	size					muiNumPatterns;
	size					muiSongLength;
	size					muiRestart;
	uint8					mauiOrders[XM_MAX_ORDERS];
	bool					mbLinear;			//Linear frequencies, otherwise Amiga periods.
	size					muiSpeed;			//Ticks a row at the start.
	size					muiTempo;			//Beats a minute at the start.
	SXMInstrument*			mpsInstruments;
	SXMSample*				mpsSamples;
	uint16*					mpuiPatternRows;
	lsize*					mpuiPatternNotes;	//Each pattern's first note in mpsNotes.
	SXMNote*				mpsNotes;			//Pattern, row, channel.
	Ptr<CSoundCelGroup>		mpSamples;

public:
	void					Init(size uiNumChannels, size uiNumInstruments, size uiNumSamples, size uiNumPatterns, uint16* puiPatternRows);
	void					Class(void) override;
	void					Free(void) override;

	bool					Save(CObjectWriter* pcFile) override;
	bool					Load(CObjectReader* pcFile) override;

	void					SetTitle(char* szTitle);
	char*					GetTitle(void);
	void					SetTracker(char* szTracker);
	char*					GetTracker(void);
	size					NumChannels(void) const;
	size					NumInstruments(void) const;
	size					NumSamples(void) const;
	size					NumPatterns(void) const;
	size					NumRows(size uiPattern) const;

	SXMInstrument*			GetInstrument(size uiInstrument);  //1 to NumInstruments.
	SXMSample*				GetSample(size uiSample);  //0 to NumSamples - 1.
	size					GetInstrumentSample(size uiInstrument, size uiNote);
	Ptr<CSoundCelGroup>		GetSampleBank(void) const;
	void					SetSampleBank(Ptr<CSoundCelGroup> pSamples);

	void					SetSongLength(size uiSongLength, size uiRestart);
	size					GetSongLength(void) const;
	size					GetRestart(void) const;
	void					SetOrder(size uiOrder, uint8 uiPattern);
	uint8					GetOrder(size uiOrder);
	void					SetLinear(bool bLinear);
	bool					IsLinear(void) const;
	void					SetSpeed(size uiSpeed, size uiTempo);
	size					GetSpeed(void) const;
	size					GetTempo(void) const;

	SXMNote*				GetNote(size uiPattern, size uiRow, size uiChannel);
};


#endif // __XM_SONG_H__

