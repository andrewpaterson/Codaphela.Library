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
#include "MODReader.h"


#define MOD_SAMPLE_HEADER_SIZE		30
#define MOD_NOTE_SIZE				4
#define MOD_BANK_SAMPLE_RATE		8363	//The rate of an untuned sample played at C-2.  Each note plays it at its own rate.


//////////////////////////////////////////////////////////////////////////
//
// The number of channels for a 31 sample signature, zero if the
// signature isn't known.
//
//////////////////////////////////////////////////////////////////////////
size MODGetSignatureChannels(uint8* puiSignature)
{
	char	sz[5];

	memcpy(sz, puiSignature, 4);
	sz[4] = '\0';
	if ((StringCompare(sz, "M.K.") == 0) || (StringCompare(sz, "M!K!") == 0) || (StringCompare(sz, "M&K!") == 0) || (StringCompare(sz, "N.T.") == 0) || (StringCompare(sz, "FLT4") == 0))
	{
		return 4;
	}
	if ((StringCompare(sz, "CD81") == 0) || (StringCompare(sz, "OKTA") == 0))
	{
		return 8;
	}
	if ((sz[0] >= '1') && (sz[0] <= '9') && (StringCompare(&sz[1], "CHN") == 0))
	{
		return (size)(sz[0] - '0');
	}
	if ((sz[0] >= '1') && (sz[0] <= '3') && (sz[1] >= '0') && (sz[1] <= '9') && (sz[2] == 'C') && (sz[3] == 'H'))
	{
		return (size)((sz[0] - '0') * 10 + (sz[1] - '0'));
	}
	if ((sz[0] == 'T') && (sz[1] == 'D') && (sz[2] == 'Z') && (sz[3] >= '1') && (sz[3] <= '9'))
	{
		return (size)(sz[3] - '0');
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The sizes from the sample headers, in bytes.
//
//////////////////////////////////////////////////////////////////////////
struct SMODSampleHeader
{
	char	szName[23];
	uint8	uiFineTune;
	uint8	uiVolume;
	lsize	uiLength;
	lsize	uiLoopStart;
	lsize	uiLoopLength;
};


//////////////////////////////////////////////////////////////////////////
//
// Reads the 22 byte name, the length, finetune, volume and loop of a
// sample.  Lengths are in words in the file.
//
//////////////////////////////////////////////////////////////////////////
bool MODReadSampleHeader(CFileBasic* pcFile, SMODSampleHeader* psHeader)
{
	uint16	uiLength;
	uint16	uiLoopStart;
	uint16	uiLoopLength;

	if (!pcFile->ReadData(psHeader->szName, 22) || !pcFile->ReadBigEndianInt16(&uiLength) || !pcFile->ReadInt8(&psHeader->uiFineTune) ||
		!pcFile->ReadInt8(&psHeader->uiVolume) || !pcFile->ReadBigEndianInt16(&uiLoopStart) || !pcFile->ReadBigEndianInt16(&uiLoopLength))
	{
		return false;
	}
	psHeader->szName[22] = '\0';
	psHeader->uiLength = (lsize)uiLength * 2;
	psHeader->uiLoopStart = (lsize)uiLoopStart * 2;
	psHeader->uiLoopLength = (lsize)uiLoopLength * 2;

	//Every tracker writes the finetune in the low four bits and volumes up to 64.  Anything else is most likely not a module.
	return ((psHeader->uiFineTune & 0xF0) == 0) && (psHeader->uiVolume <= 64);
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the patterns into pcSong, a pattern at a time: the file has its
// notes in the order CModSong keeps them (row by row, channel by channel).
// A note is 4 bytes: sample high nibble and period high nibble, period low
// byte, sample low nibble and effect, parameter.
//
//////////////////////////////////////////////////////////////////////////
bool MODReadPatterns(CFileBasic* pcFile, Ptr<CModSong> pSong)
{
	size		uiPattern;
	size		uiNumPatterns;
	size		uiNote;
	size		uiNumNotes;
	uint8*		puiPattern;
	uint8*		puiNote;
	SModNote*	psNote;
	bool		bResult;

	uiNumPatterns = pSong->NumPatterns();
	uiNumNotes = MOD_ROWS_PER_PATTERN * pSong->NumChannels();
	puiPattern = (uint8*)malloc(uiNumNotes * MOD_NOTE_SIZE);
	if (puiPattern == NULL)
	{
		return false;
	}

	bResult = true;
	for (uiPattern = 0; (uiPattern < uiNumPatterns) && bResult; uiPattern++)
	{
		bResult = pcFile->ReadData(puiPattern, uiNumNotes * MOD_NOTE_SIZE);
		psNote = pSong->GetNote(uiPattern, 0, 0);
		puiNote = puiPattern;
		for (uiNote = 0; (uiNote < uiNumNotes) && bResult; uiNote++)
		{
			psNote->uiSample = (uint8)((puiNote[0] & 0xF0) | (puiNote[2] >> 4));
			psNote->uiPeriod = (uint16)(((puiNote[0] & 0x0F) << 8) | puiNote[1]);
			psNote->uiEffect = (uint8)(puiNote[2] & 0x0F);
			psNote->uiParam = puiNote[3];
			psNote++;
			puiNote += MOD_NOTE_SIZE;
		}
	}
	free(puiPattern);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts every sample in one signed 8 bit bank, a cel each.  Sample data
// cut off by the end of the file is left silent.
//
//////////////////////////////////////////////////////////////////////////
bool MODReadSamples(ELifetime eLifetime, CFileBasic* pcFile, lsize uiFileSize, Ptr<CModSong> pSong, SMODSampleHeader* pasHeaders)
{
	size					i;
	lsize					uiTotalFrames;
	lsize					uiBankFrame;
	lsize					uiAvailable;
	lsize					uiRead;
	lsize					uiCelFrames;
	lsize					uiLoop;
	Ptr<CSound>				pBank;
	Ptr<CSoundCelGroup>		pGroup;
	SModSample*				psSample;
	SMODSampleHeader*		psHeader;
	uint8*					puiBank;

	uiTotalFrames = 0;
	for (i = 0; i < pSong->NumSamples(); i++)
	{
		uiTotalFrames += pasHeaders[i].uiLength;
	}

	pBank = OLMalloc<CSound>(eLifetime, MOD_BANK_SAMPLE_RATE, uiTotalFrames, PT_int8, SOUND_MONO, CHANNEL_STOP);
	puiBank = (uint8*)pBank->GetData();
	if ((uiTotalFrames > 0) && (puiBank == NULL))
	{
		return false;
	}
	pBank->Silence();
	pGroup = OLMalloc<CSoundCelGroup>(eLifetime, pBank);

	uiBankFrame = 0;
	for (i = 0; i < pSong->NumSamples(); i++)
	{
		psHeader = &pasHeaders[i];
		//noinspection UnboundedIndex: a module's samples count from 1.
		psSample = pSong->GetSample(i + 1);
		StrCpySafe(psSample->szName, psHeader->szName, sizeof(psSample->szName));
		psSample->iFineTune = (int8)((psHeader->uiFineTune & 0x08) ? (int)psHeader->uiFineTune - 16 : (int)psHeader->uiFineTune);
		psSample->uiVolume = psHeader->uiVolume;

		//A file cut short has as much of its samples as it holds, the rest silent; a read that fails fails the module.
		uiAvailable = (lsize)(uiFileSize - pcFile->Tell());
		uiRead = (uiAvailable < psHeader->uiLength) ? uiAvailable : psHeader->uiLength;
		if ((uiRead > 0) && !pcFile->ReadData(&puiBank[uiBankFrame], uiRead))
		{
			return false;
		}

		if (psHeader->uiLength > 0)
		{
			//A loop of one word (or none) means the sample plays once.  A loop past the end is cut at the end.
			uiCelFrames = psHeader->uiLength;
			uiLoop = SOUND_CEL_NO_LOOP;
			if ((psHeader->uiLoopLength > 2) && (psHeader->uiLoopStart < psHeader->uiLength))
			{
				uiLoop = psHeader->uiLoopStart;
				if (psHeader->uiLoopStart + psHeader->uiLoopLength < psHeader->uiLength)
				{
					uiCelFrames = psHeader->uiLoopStart + psHeader->uiLoopLength;
				}
			}
			psSample->uiCel = pGroup->AddCel(uiBankFrame, uiCelFrames, uiLoop);
		}
		uiBankFrame += psHeader->uiLength;
	}

	pSong->SetSampleBank(pGroup);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CModSong> MODRead(ELifetime eLifetime, CFileBasic* pcFile, lsize uiFileSize)
{
	uint8					auiSignature[4];
	size					uiNumSamples;
	size					uiNumChannels;
	size					uiOrdersPos;
	uint8					uiSongLength;
	uint8					uiRestart;
	uint8					auiOrders[MOD_MAX_ORDERS];
	size					uiNumPatterns;
	lsize					uiPatternsSize;
	size					i;
	char					szTitle[21];
	SMODSampleHeader		asHeaders[MOD_MAX_SAMPLES];
	Ptr<CModSong>			pSong;

	uiNumChannels = 0;
	if ((uiFileSize >= 1084) && pcFile->Seek(1080) && pcFile->ReadData(auiSignature, 4))
	{
		uiNumChannels = MODGetSignatureChannels(auiSignature);
	}
	if (uiNumChannels != 0)
	{
		uiNumSamples = 31;
		uiOrdersPos = 950;
	}
	else
	{
		//Soundtracker modules have 15 samples, 4 channels and no signature.
		uiNumSamples = 15;
		uiNumChannels = 4;
		uiOrdersPos = 470;
	}
	if (uiNumChannels > MOD_MAX_CHANNELS)
	{
		return NULL;
	}

	if (!pcFile->Seek(0) || !pcFile->ReadData(szTitle, 20))
	{
		return NULL;
	}
	szTitle[20] = '\0';
	for (i = 0; i < uiNumSamples; i++)
	{
		if (!MODReadSampleHeader(pcFile, &asHeaders[i]))
		{
			return NULL;
		}
	}

	if (!pcFile->Seek(uiOrdersPos) || !pcFile->ReadInt8(&uiSongLength) || !pcFile->ReadInt8(&uiRestart) || !pcFile->ReadData(auiOrders, MOD_MAX_ORDERS))
	{
		return NULL;
	}
	if ((uiSongLength == 0) || (uiSongLength > MOD_MAX_ORDERS))
	{
		return NULL;
	}

	//Every order counts towards the number of patterns, not just those in the song, as ProTracker does.
	uiNumPatterns = 0;
	for (i = 0; i < MOD_MAX_ORDERS; i++)
	{
		if (auiOrders[i] >= uiNumPatterns)
		{
			uiNumPatterns = auiOrders[i] + 1;
		}
	}
	if ((uiNumSamples == 15) && (uiNumPatterns > 64))
	{
		return NULL;
	}

	uiPatternsSize = (lsize)uiNumPatterns * MOD_ROWS_PER_PATTERN * uiNumChannels * MOD_NOTE_SIZE;
	if ((uiNumSamples == 31) && !pcFile->Seek(1084))
	{
		return NULL;
	}
	if ((lsize)pcFile->Tell() + uiPatternsSize > uiFileSize)
	{
		return NULL;
	}

	pSong = OLMalloc<CModSong>(eLifetime, uiNumChannels, uiNumSamples, uiNumPatterns);
	pSong->SetTitle(szTitle);
	pSong->SetSongLength(uiSongLength, uiRestart);
	for (i = 0; i < MOD_MAX_ORDERS; i++)
	{
		pSong->SetOrder(i, auiOrders[i]);
	}

	if (!MODReadPatterns(pcFile, pSong) || !MODReadSamples(eLifetime, pcFile, uiFileSize, pSong, asHeaders))
	{
		return NULL;
	}
	return pSong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CModSong> LoadMOD(ELifetime eLifetime, void* pvFile, lsize uiFileSize)
{
	CFileBasic		cFile;
	Ptr<CModSong>	pSong;

	cFile.Init(MemoryFile(pvFile, uiFileSize));
	if (cFile.Open(EFM_Read))
	{
		pSong = MODRead(eLifetime, &cFile, uiFileSize);
		cFile.Close();
	}
	cFile.Kill();
	return pSong;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CModSong> LoadMOD(ELifetime eLifetime, char* szFilename)
{
	CNaiveFile		cNaiveFile;
	Ptr<CModSong>	pSong;

	cNaiveFile.Init();
	if (!cNaiveFile.Read(szFilename))
	{
		cNaiveFile.Kill();
		gcLogger.Error2(__METHOD__, " Could not read [", szFilename, "].", NULL);
		return NULL;
	}

	pSong = LoadMOD(eLifetime, cNaiveFile.Get(), (lsize)cNaiveFile.Size());
	cNaiveFile.Kill();

	if (pSong.IsNull())
	{
		gcLogger.Error2(__METHOD__, " [", szFilename, "] is not a supported module.", NULL);
	}
	return pSong;
}

