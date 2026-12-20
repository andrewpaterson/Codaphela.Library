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
#include "BaseLib/MemoryFile.h"
#include "BaseLib/NaiveFile.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "XMReader.h"


#define XM_HEADER_START				60		//The header's size counts from here.
#define XM_VERSION					0x0104
#define XM_BANK_SAMPLE_RATE			8363	//The rate of an untuned sample played at C-4.  Each note plays it at its own rate.
#define XM_ADPCM					0xAD	//ModPlug's mark, in a sample header's reserved byte, for 4 bit ADPCM samples.
#define XM_SAMPLE_16_BIT			0x10


//////////////////////////////////////////////////////////////////////////
//
// Where a pattern's packed notes are in the file.
//
//////////////////////////////////////////////////////////////////////////
struct SXMPatternHeader
{
	filePos		iData;
	uint16		uiPackedSize;
};


//////////////////////////////////////////////////////////////////////////
//
// A sample header as the file has it, lengths in bytes, and where its
// data is.
//
//////////////////////////////////////////////////////////////////////////
struct SXMSampleHeader
{
	uint32		uiLength;
	uint32		uiLoopStart;
	uint32		uiLoopLength;
	uint8		uiVolume;
	int8		iFineTune;
	uint8		uiType;
	uint8		uiPan;
	int8		iRelativeNote;
	uint8		uiReserved;
	char		szName[23];
	filePos		iData;
};


//////////////////////////////////////////////////////////////////////////
//
// The bytes of a sample's data in the file.
//
//////////////////////////////////////////////////////////////////////////
lsize XMGetSampleDataSize(SXMSampleHeader* psHeader)
{
	if ((psHeader->uiReserved == XM_ADPCM) && !(psHeader->uiType & XM_SAMPLE_16_BIT))
	{
		return 16 + ((lsize)psHeader->uiLength + 1) / 2;
	}
	return psHeader->uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// A sample's frames: its length in bytes over the bytes a frame.
//
//////////////////////////////////////////////////////////////////////////
lsize XMGetSampleFrames(SXMSampleHeader* psHeader, uint32 uiBytes)
{
	if (psHeader->uiType & XM_SAMPLE_16_BIT)
	{
		return uiBytes / 2;
	}
	return uiBytes;
}


//////////////////////////////////////////////////////////////////////////
//
// The order list and the counts before the patterns.
//
//////////////////////////////////////////////////////////////////////////
struct SXMHeader
{
	char		szTitle[21];
	char		szTracker[21];
	uint16		uiSongLength;
	uint16		uiRestart;
	uint16		uiNumChannels;
	uint16		uiNumPatterns;
	uint16		uiNumInstruments;
	uint16		uiFlags;
	uint16		uiSpeed;
	uint16		uiTempo;
	uint8		auiOrders[XM_MAX_ORDERS];
};


//////////////////////////////////////////////////////////////////////////
//
// Ends a name at its last character that isn't a space: FastTracker 2
// pads names with spaces.
//
//////////////////////////////////////////////////////////////////////////
void XMTrimName(char* szName)
{
	size	uiLength;

	uiLength = strlen(szName);
	while ((uiLength > 0) && (szName[uiLength - 1] == ' '))
	{
		uiLength--;
	}
	szName[uiLength] = '\0';
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool XMReadHeader(CFileBasic* pcFile, SXMHeader* psHeader)
{
	char		szID[18];
	uint8		uiEnd;
	uint16		uiVersion;
	uint32		uiHeaderSize;
	uint32		uiOrdersSize;

	if (!pcFile->ReadData(szID, 17) || !pcFile->ReadData(psHeader->szTitle, 20) || !pcFile->ReadInt8(&uiEnd) ||
		!pcFile->ReadData(psHeader->szTracker, 20) || !pcFile->ReadInt16(&uiVersion) || !pcFile->ReadInt32(&uiHeaderSize))
	{
		return false;
	}
	szID[17] = '\0';
	psHeader->szTitle[20] = '\0';
	psHeader->szTracker[20] = '\0';
	XMTrimName(psHeader->szTitle);
	XMTrimName(psHeader->szTracker);
	if ((StringCompare(szID, "Extended Module: ") != 0) || (uiVersion != XM_VERSION) || (uiHeaderSize < 20))
	{
		return false;
	}

	if (!pcFile->ReadInt16(&psHeader->uiSongLength) || !pcFile->ReadInt16(&psHeader->uiRestart) || !pcFile->ReadInt16(&psHeader->uiNumChannels) ||
		!pcFile->ReadInt16(&psHeader->uiNumPatterns) || !pcFile->ReadInt16(&psHeader->uiNumInstruments) || !pcFile->ReadInt16(&psHeader->uiFlags) ||
		!pcFile->ReadInt16(&psHeader->uiSpeed) || !pcFile->ReadInt16(&psHeader->uiTempo))
	{
		return false;
	}
	memset(psHeader->auiOrders, 0, XM_MAX_ORDERS);
	uiOrdersSize = uiHeaderSize - 20;
	if (uiOrdersSize > XM_MAX_ORDERS)
	{
		uiOrdersSize = XM_MAX_ORDERS;
	}
	if (!pcFile->ReadData(psHeader->auiOrders, uiOrdersSize))
	{
		return false;
	}
	if ((psHeader->uiSongLength == 0) || (psHeader->uiSongLength > XM_MAX_ORDERS) || (psHeader->uiNumChannels == 0) || (psHeader->uiNumChannels > XM_MAX_CHANNELS) ||
		(psHeader->uiNumPatterns > XM_MAX_PATTERNS) || (psHeader->uiNumInstruments > XM_MAX_INSTRUMENTS))
	{
		return false;
	}
	return pcFile->Seek(XM_HEADER_START + (filePos)uiHeaderSize);
}


//////////////////////////////////////////////////////////////////////////
//
// Reads each pattern's rows and where its notes are, and steps over them.
//
//////////////////////////////////////////////////////////////////////////
bool XMReadPatternHeaders(CFileBasic* pcFile, lsize uiFileSize, size uiNumPatterns, uint16* puiRows, SXMPatternHeader* pasPatterns)
{
	size		i;
	filePos		iStart;
	uint32		uiHeaderLength;
	uint8		uiPacking;
	uint16		uiRows;

	for (i = 0; i < uiNumPatterns; i++)
	{
		iStart = pcFile->Tell();
		if (!pcFile->ReadInt32(&uiHeaderLength) || !pcFile->ReadInt8(&uiPacking) || !pcFile->ReadInt16(&uiRows) || !pcFile->ReadInt16(&pasPatterns[i].uiPackedSize))
		{
			return false;
		}
		if ((uiRows == 0) || (uiRows > XM_MAX_ROWS))
		{
			return false;
		}
		puiRows[i] = uiRows;
		pasPatterns[i].iData = iStart + (filePos)uiHeaderLength;
		if ((lsize)pasPatterns[i].iData + pasPatterns[i].uiPackedSize > uiFileSize)
		{
			return false;
		}
		if (!pcFile->Seek(pasPatterns[i].iData + pasPatterns[i].uiPackedSize))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A note is packed when its first byte has the top bit set: the low five
// bits say which of note, instrument, volume, effect and parameter follow.
// Otherwise the byte is the note and the other four follow.
//
//////////////////////////////////////////////////////////////////////////
bool XMUnpackPattern(uint8* puiPacked, size uiPackedSize, SXMNote* psNotes, size uiNumNotes)
{
	size		uiByte;
	size		uiNote;
	uint8		uiFlags;
	SXMNote*	psNote;

	uiByte = 0;
	for (uiNote = 0; (uiNote < uiNumNotes) && (uiByte < uiPackedSize); uiNote++)
	{
		psNote = &psNotes[uiNote];
		uiFlags = puiPacked[uiByte];
		if (uiFlags & 0x80)
		{
			uiByte++;
		}
		else
		{
			uiFlags = 0x1F;
		}
		if ((uiFlags & 0x01) && (uiByte < uiPackedSize))
		{
			psNote->uiNote = puiPacked[uiByte++];
		}
		if ((uiFlags & 0x02) && (uiByte < uiPackedSize))
		{
			psNote->uiInstrument = puiPacked[uiByte++];
		}
		if ((uiFlags & 0x04) && (uiByte < uiPackedSize))
		{
			psNote->uiVolume = puiPacked[uiByte++];
		}
		if ((uiFlags & 0x08) && (uiByte < uiPackedSize))
		{
			psNote->uiEffect = puiPacked[uiByte++];
		}
		if ((uiFlags & 0x10) && (uiByte < uiPackedSize))
		{
			psNote->uiParam = puiPacked[uiByte++];
		}
		//Notes past the key off and effects past Z are nothing.
		if (psNote->uiNote > XM_NOTE_KEY_OFF)
		{
			psNote->uiNote = 0;
		}
		if (psNote->uiEffect >= XM_NUM_EFFECTS)
		{
			psNote->uiEffect = 0;
			psNote->uiParam = 0;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool XMReadPatterns(CFileBasic* pcFile, Ptr<CXMSong> pSong, size uiNumPatterns, SXMPatternHeader* pasPatterns)
{
	size		i;
	uint8*		puiPacked;
	bool		bResult;

	puiPacked = (uint8*)malloc(0x10000);
	if (puiPacked == NULL)
	{
		return false;
	}
	bResult = true;
	for (i = 0; (i < uiNumPatterns) && bResult; i++)
	{
		if (pasPatterns[i].uiPackedSize > 0)
		{
			bResult = pcFile->Seek(pasPatterns[i].iData) && pcFile->ReadData(puiPacked, pasPatterns[i].uiPackedSize);
			if (bResult)
			{
				XMUnpackPattern(puiPacked, pasPatterns[i].uiPackedSize, pSong->GetNote(i, 0, 0), pSong->NumRows(i) * pSong->NumChannels());
			}
		}
	}
	free(puiPacked);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Twelve points of a tick and a value, each 16 bits.
//
//////////////////////////////////////////////////////////////////////////
bool XMReadEnvelopePoints(CFileBasic* pcFile, SXMEnvelope* psEnvelope)
{
	size		i;
	uint16		uiValue;

	for (i = 0; i < XM_MAX_ENVELOPE_POINTS; i++)
	{
		if (!pcFile->ReadInt16(&psEnvelope->auiTicks[i]) || !pcFile->ReadInt16(&uiValue))
		{
			return false;
		}
		psEnvelope->auiValues[i] = (uint8)(uiValue > 64 ? 64 : uiValue);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An envelope with no points is off, and its sustain and loop points are
// kept within its points.
//
//////////////////////////////////////////////////////////////////////////
void XMFixEnvelope(SXMEnvelope* psEnvelope)
{
	if (psEnvelope->uiNumPoints > XM_MAX_ENVELOPE_POINTS)
	{
		psEnvelope->uiNumPoints = XM_MAX_ENVELOPE_POINTS;
	}
	if (psEnvelope->uiNumPoints == 0)
	{
		psEnvelope->uiFlags = 0;
		return;
	}
	if (psEnvelope->uiSustain >= psEnvelope->uiNumPoints)
	{
		psEnvelope->uiSustain = (uint8)(psEnvelope->uiNumPoints - 1);
	}
	if (psEnvelope->uiLoopEnd >= psEnvelope->uiNumPoints)
	{
		psEnvelope->uiLoopEnd = (uint8)(psEnvelope->uiNumPoints - 1);
	}
	if (psEnvelope->uiLoopStart > psEnvelope->uiLoopEnd)
	{
		psEnvelope->uiLoopStart = psEnvelope->uiLoopEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The part of an instrument's header after its sample count, when it has
// samples: the sample map, envelopes, vibrato and fadeout.
//
//////////////////////////////////////////////////////////////////////////
bool XMReadInstrumentDetail(CFileBasic* pcFile, SXMInstrument* psInstrument)
{
	size		i;

	if (!pcFile->ReadData(psInstrument->auiSampleMap, XM_NUM_NOTES) || !XMReadEnvelopePoints(pcFile, &psInstrument->sVolume) || !XMReadEnvelopePoints(pcFile, &psInstrument->sPan))
	{
		return false;
	}
	if (!pcFile->ReadInt8(&psInstrument->sVolume.uiNumPoints) || !pcFile->ReadInt8(&psInstrument->sPan.uiNumPoints) ||
		!pcFile->ReadInt8(&psInstrument->sVolume.uiSustain) || !pcFile->ReadInt8(&psInstrument->sVolume.uiLoopStart) || !pcFile->ReadInt8(&psInstrument->sVolume.uiLoopEnd) ||
		!pcFile->ReadInt8(&psInstrument->sPan.uiSustain) || !pcFile->ReadInt8(&psInstrument->sPan.uiLoopStart) || !pcFile->ReadInt8(&psInstrument->sPan.uiLoopEnd) ||
		!pcFile->ReadInt8(&psInstrument->sVolume.uiFlags) || !pcFile->ReadInt8(&psInstrument->sPan.uiFlags) ||
		!pcFile->ReadInt8(&psInstrument->uiVibratoType) || !pcFile->ReadInt8(&psInstrument->uiVibratoSweep) ||
		!pcFile->ReadInt8(&psInstrument->uiVibratoDepth) || !pcFile->ReadInt8(&psInstrument->uiVibratoRate) || !pcFile->ReadInt16(&psInstrument->uiFadeout))
	{
		return false;
	}
	for (i = 0; i < XM_NUM_NOTES; i++)
	{
		psInstrument->auiSampleMap[i] &= 0x0F;
	}
	psInstrument->uiVibratoType &= 0x03;
	XMFixEnvelope(&psInstrument->sVolume);
	XMFixEnvelope(&psInstrument->sPan);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A sample header is 40 bytes: length, loop start and loop length (in
// bytes), volume, finetune, type, pan, relative note, a reserved byte and
// the name.
//
//////////////////////////////////////////////////////////////////////////
bool XMReadSampleHeader(CFileBasic* pcFile, SXMSampleHeader* psHeader)
{
	if (!pcFile->ReadInt32(&psHeader->uiLength) || !pcFile->ReadInt32(&psHeader->uiLoopStart) || !pcFile->ReadInt32(&psHeader->uiLoopLength) ||
		!pcFile->ReadInt8(&psHeader->uiVolume) || !pcFile->ReadInt8(&psHeader->iFineTune) || !pcFile->ReadInt8(&psHeader->uiType) ||
		!pcFile->ReadInt8(&psHeader->uiPan) || !pcFile->ReadInt8(&psHeader->iRelativeNote) || !pcFile->ReadInt8(&psHeader->uiReserved) ||
		!pcFile->ReadData(psHeader->szName, 22))
	{
		return false;
	}
	psHeader->szName[22] = '\0';
	XMTrimName(psHeader->szName);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads every instrument's header and its samples' headers, and steps
// over the sample data, noting where each sample's is.
//
//////////////////////////////////////////////////////////////////////////
bool XMReadInstruments(CFileBasic* pcFile, lsize uiFileSize, size uiNumInstruments, SXMInstrument* pasInstruments, SXMSampleHeader* pasSamples, size* puiNumSamples)
{
	size				i;
	size				s;
	filePos				iStart;
	filePos				iData;
	uint32				uiSize;
	uint32				uiSampleHeaderSize;
	uint8				uiType;
	uint16				uiNumSamples;
	SXMInstrument*		psInstrument;
	SXMSampleHeader*	psSample;

	*puiNumSamples = 0;
	for (i = 0; i < uiNumInstruments; i++)
	{
		psInstrument = &pasInstruments[i];
		iStart = pcFile->Tell();
		if (!pcFile->ReadInt32(&uiSize) || !pcFile->ReadData(psInstrument->szName, 22) || !pcFile->ReadInt8(&uiType) || !pcFile->ReadInt16(&uiNumSamples))
		{
			return false;
		}
		psInstrument->szName[22] = '\0';
		XMTrimName(psInstrument->szName);
		if (uiNumSamples > XM_MAX_INSTRUMENT_SAMPLES)
		{
			return false;
		}
		psInstrument->uiFirstSample = *puiNumSamples;
		psInstrument->uiNumSamples = uiNumSamples;

		uiSampleHeaderSize = 0;
		if (uiNumSamples > 0)
		{
			if (!pcFile->ReadInt32(&uiSampleHeaderSize) || !XMReadInstrumentDetail(pcFile, psInstrument))
			{
				return false;
			}
		}
		if ((lsize)uiSize > (lsize)(pcFile->Tell() - iStart))
		{
			if (!pcFile->Seek(iStart + (filePos)uiSize))
			{
				return false;
			}
		}

		for (s = 0; s < uiNumSamples; s++)
		{
			iData = pcFile->Tell();
			if (!XMReadSampleHeader(pcFile, &pasSamples[*puiNumSamples + s]))
			{
				return false;
			}
			if (uiSampleHeaderSize > 40)
			{
				pcFile->Seek(iData + (filePos)uiSampleHeaderSize);
			}
		}

		iData = pcFile->Tell();
		for (s = 0; s < uiNumSamples; s++)
		{
			psSample = &pasSamples[*puiNumSamples + s];
			psSample->iData = iData;
			iData += (filePos)XMGetSampleDataSize(psSample);
		}
		*puiNumSamples += uiNumSamples;
		if ((lsize)iData >= uiFileSize)
		{
			//The last samples may be cut off: what is there is read.
			pcFile->Seek((filePos)uiFileSize);
			if (i + 1 < uiNumInstruments)
			{
				return false;
			}
		}
		else if (!pcFile->Seek(iData))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Decodes a sample's delta coded (or ADPCM) data into 16 bit frames.  An
// 8 bit sample is shifted up 8.  Frames past the end of the file stay
// silent.
//
//////////////////////////////////////////////////////////////////////////
void XMDecodeSample(uint8* puiFile, lsize uiFileSize, SXMSampleHeader* psHeader, int16* piFrames, lsize uiNumFrames)
{
	lsize		uiAvailable;
	lsize		i;
	int8		iValue8;
	int16		iValue16;
	int8		aiTable[16];
	uint8*		puiData;
	uint8		uiByte;

	if ((lsize)psHeader->iData >= uiFileSize)
	{
		return;
	}
	puiData = &puiFile[psHeader->iData];
	uiAvailable = uiFileSize - (lsize)psHeader->iData;

	if (psHeader->uiType & XM_SAMPLE_16_BIT)
	{
		iValue16 = 0;
		for (i = 0; (i < uiNumFrames) && (i * 2 + 1 < uiAvailable); i++)
		{
			iValue16 = (int16)(iValue16 + (int16)(puiData[i * 2] | (puiData[i * 2 + 1] << 8)));
			piFrames[i] = iValue16;
		}
	}
	else if (psHeader->uiReserved == XM_ADPCM)
	{
		if (uiAvailable < 16)
		{
			return;
		}
		memcpy(aiTable, puiData, 16);
		iValue8 = 0;
		for (i = 0; (i < uiNumFrames) && (16 + i / 2 < uiAvailable); i++)
		{
			uiByte = puiData[16 + i / 2];
			iValue8 = (int8)(iValue8 + aiTable[(i & 1) ? (uiByte >> 4) : (uiByte & 0x0F)]);
			piFrames[i] = (int16)(iValue8 * 256);
		}
	}
	else
	{
		iValue8 = 0;
		for (i = 0; (i < uiNumFrames) && (i < uiAvailable); i++)
		{
			iValue8 = (int8)(iValue8 + (int8)puiData[i]);
			piFrames[i] = (int16)(iValue8 * 256);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frames of a sample the player can reach: up to its loop's end if
// it loops.  Its loop frame, SOUND_CEL_NO_LOOP if it doesn't.
//
//////////////////////////////////////////////////////////////////////////
lsize XMGetCelFrames(SXMSampleHeader* psHeader, lsize* puiLoop)
{
	lsize	uiFrames;
	lsize	uiLoopStart;
	lsize	uiLoopLength;

	uiFrames = XMGetSampleFrames(psHeader, psHeader->uiLength);
	uiLoopStart = XMGetSampleFrames(psHeader, psHeader->uiLoopStart);
	uiLoopLength = XMGetSampleFrames(psHeader, psHeader->uiLoopLength);
	*puiLoop = SOUND_CEL_NO_LOOP;
	if (((psHeader->uiType & 0x03) != 0) && (uiLoopLength > 0) && (uiLoopStart < uiFrames))
	{
		*puiLoop = uiLoopStart;
		if (uiLoopStart + uiLoopLength < uiFrames)
		{
			uiFrames = uiLoopStart + uiLoopLength;
		}
	}
	return uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts every sample in one signed 16 bit bank, a cel each.
//
//////////////////////////////////////////////////////////////////////////
bool XMReadSamples(ELifetime eLifetime, uint8* puiFile, lsize uiFileSize, Ptr<CXMSong> pSong, SXMSampleHeader* pasHeaders)
{
	size					i;
	lsize					uiTotalFrames;
	lsize					uiBankFrame;
	lsize					uiCelFrames;
	lsize					uiLoop;
	Ptr<CSound>				pBank;
	Ptr<CSoundCelGroup>		pGroup;
	SXMSample*				psSample;
	SXMSampleHeader*		psHeader;
	int16*					piBank;

	uiTotalFrames = 0;
	for (i = 0; i < pSong->NumSamples(); i++)
	{
		uiTotalFrames += XMGetCelFrames(&pasHeaders[i], &uiLoop);
	}

	pBank = OLMalloc<CSound>(eLifetime, XM_BANK_SAMPLE_RATE, uiTotalFrames, PT_int16, SOUND_MONO, CHANNEL_STOP);
	piBank = (int16*)pBank->GetData();
	if ((uiTotalFrames > 0) && (piBank == NULL))
	{
		return false;
	}
	pBank->Silence();
	pGroup = OLMalloc<CSoundCelGroup>(eLifetime, pBank);

	uiBankFrame = 0;
	for (i = 0; i < pSong->NumSamples(); i++)
	{
		psHeader = &pasHeaders[i];
		psSample = pSong->GetSample(i);
		StrCpySafe(psSample->szName, psHeader->szName, sizeof(psSample->szName));
		psSample->uiVolume = (uint8)(psHeader->uiVolume > 64 ? 64 : psHeader->uiVolume);
		psSample->iFineTune = psHeader->iFineTune;
		psSample->uiPan = psHeader->uiPan;
		psSample->iRelativeNote = psHeader->iRelativeNote;
		psSample->b16Bit = (psHeader->uiType & XM_SAMPLE_16_BIT) != 0;
		psSample->bPingPong = (psHeader->uiType & 0x02) != 0;

		uiCelFrames = XMGetCelFrames(psHeader, &uiLoop);
		if (uiCelFrames > 0)
		{
			XMDecodeSample(puiFile, uiFileSize, psHeader, &piBank[uiBankFrame], uiCelFrames);
			psSample->uiCel = pGroup->AddCel(uiBankFrame, uiCelFrames, uiLoop);
		}
		uiBankFrame += uiCelFrames;
	}

	pSong->SetSampleBank(pGroup);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The patterns the song has: the file's and any more the order list names.
//
//////////////////////////////////////////////////////////////////////////
size XMCountPatterns(SXMHeader* psHeader)
{
	size	i;
	size	uiNumPatterns;

	uiNumPatterns = psHeader->uiNumPatterns;
	for (i = 0; i < psHeader->uiSongLength; i++)
	{
		if ((size)psHeader->auiOrders[i] >= uiNumPatterns)
		{
			uiNumPatterns = (size)psHeader->auiOrders[i] + 1;
		}
	}
	return uiNumPatterns;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CXMSong> XMRead(ELifetime eLifetime, CFileBasic* pcFile, uint8* puiFile, lsize uiFileSize)
{
	SXMHeader			sHeader;
	size				i;
	size				uiNumPatterns;
	size				uiNumSamples;
	uint16				auiRows[XM_MAX_PATTERNS];
	SXMPatternHeader	asPatterns[XM_MAX_PATTERNS];
	SXMInstrument*		pasInstruments;
	SXMSampleHeader*	pasSamples;
	Ptr<CXMSong>		pSong;
	bool				bResult;

	if (!XMReadHeader(pcFile, &sHeader))
	{
		return NULL;
	}
	if (!XMReadPatternHeaders(pcFile, uiFileSize, sHeader.uiNumPatterns, auiRows, asPatterns))
	{
		return NULL;
	}
	uiNumPatterns = XMCountPatterns(&sHeader);
	for (i = sHeader.uiNumPatterns; i < uiNumPatterns; i++)
	{
		auiRows[i] = 64;
		asPatterns[i].iData = 0;
		asPatterns[i].uiPackedSize = 0;
	}

	pasInstruments = (SXMInstrument*)malloc(sizeof(SXMInstrument) * XM_MAX_INSTRUMENTS);
	pasSamples = (SXMSampleHeader*)malloc((lsize)sizeof(SXMSampleHeader) * XM_MAX_INSTRUMENTS * XM_MAX_INSTRUMENT_SAMPLES);
	if ((pasInstruments == NULL) || (pasSamples == NULL))
	{
		SafeFree(pasInstruments);
		SafeFree(pasSamples);
		return NULL;
	}
	memset(pasInstruments, 0, sizeof(SXMInstrument) * XM_MAX_INSTRUMENTS);

	bResult = XMReadInstruments(pcFile, uiFileSize, sHeader.uiNumInstruments, pasInstruments, pasSamples, &uiNumSamples);
	if (bResult)
	{
		pSong = OLMalloc<CXMSong>(eLifetime, sHeader.uiNumChannels, sHeader.uiNumInstruments, uiNumSamples, uiNumPatterns, auiRows);
		pSong->SetTitle(sHeader.szTitle);
		pSong->SetTracker(sHeader.szTracker);
		pSong->SetSongLength(sHeader.uiSongLength, sHeader.uiRestart);
		pSong->SetLinear((sHeader.uiFlags & 0x01) != 0);
		pSong->SetSpeed(sHeader.uiSpeed, sHeader.uiTempo);
		for (i = 0; i < XM_MAX_ORDERS; i++)
		{
			pSong->SetOrder(i, sHeader.auiOrders[i]);
		}
		for (i = 0; i < sHeader.uiNumInstruments; i++)
		{
			*pSong->GetInstrument(i + 1) = pasInstruments[i];
		}
		bResult = XMReadPatterns(pcFile, pSong, sHeader.uiNumPatterns, asPatterns) && XMReadSamples(eLifetime, puiFile, uiFileSize, pSong, pasSamples);
	}

	free(pasInstruments);
	free(pasSamples);
	if (!bResult)
	{
		return NULL;
	}
	return pSong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CXMSong> LoadXM(ELifetime eLifetime, void* pvFile, lsize uiFileSize)
{
	CFileBasic		cFile;
	Ptr<CXMSong>	pSong;

	cFile.Init(MemoryFile(pvFile, uiFileSize));
	if (cFile.Open(EFM_Read))
	{
		pSong = XMRead(eLifetime, &cFile, (uint8*)pvFile, uiFileSize);
		cFile.Close();
	}
	cFile.Kill();
	return pSong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CXMSong> LoadXM(ELifetime eLifetime, char* szFilename)
{
	CNaiveFile		cNaiveFile;
	Ptr<CXMSong>	pSong;

	cNaiveFile.Init();
	if (!cNaiveFile.Read(szFilename))
	{
		cNaiveFile.Kill();
		gcLogger.Error2(__METHOD__, " Could not read [", szFilename, "].", NULL);
		return NULL;
	}

	pSong = LoadXM(eLifetime, cNaiveFile.Get(), (lsize)cNaiveFile.Size());
	cNaiveFile.Kill();

	if (pSong.IsNull())
	{
		gcLogger.Error2(__METHOD__, " [", szFilename, "] is not a supported extended module.", NULL);
	}
	return pSong;
}

