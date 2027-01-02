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
#include <float.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MODReader.h"
#include "SupportLib/WAVReader.h"
#include "SupportLib/XMReader.h"
#include "SoundSettingsReader.h"
#include "SoundBank.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundBank::Init(void)
{
	PreInit();
	maDefinitions.Init();
	mcDefinitionIndices.Init();
	maSongs.Init();
	mcSongIndices.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundBank::Class(void)
{
	Transient();  //Read from its file each time the program runs: never saved.
	M_Embedded(maDefinitions);
	U_Unknown(CHashMapString<size>, mcDefinitionIndices);
	M_Embedded(maSongs);
	U_Unknown(CHashMapString<size>, mcSongIndices);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundBank::Free(void)
{
	mcSongIndices.Kill();
	mcDefinitionIndices.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the file's sounds to those it has.  False, with the reason logged,
// if any can't be read; those before it are kept.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::Read(const char* szFilename)
{
	CXMLFile		cFile;
	CFileUtil		cFileUtil;
	CMarkupTag*		pcRoot;
	CChars			szDirectory;
	CChars			szError;
	bool			bResult;

	szError.Init();
	szDirectory.Init(szFilename);
	cFileUtil.RemoveLastFromPath(&szDirectory);
	cFile.Init();
	pcRoot = cFile.ReadIfThere(szFilename, "Sounds");
	if (pcRoot)
	{
		bResult = ReadTags(pcRoot, szDirectory.Text(), &szError);
	}
	else
	{
		szError.Set("There is no such file, or it isn't a <Sounds>.");
		bResult = false;
	}
	cFile.Kill();

	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " Could not read [", szFilename, "]: ", szError.Text(), NULL);
	}
	szDirectory.Kill();
	szError.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::ReadTags(CMarkupTag* pcRoot, const char* szDirectory, CChars* pszError)
{
	CMarkupTag*		pcTag;
	STagIterator	sIterator;

	for (pcTag = pcRoot->GetTag(&sIterator); pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
	{
		if (pcTag->Is("Sound"))
		{
			if (!ReadSound(pcTag, szDirectory, pszError))
			{
				return false;
			}
		}
		else if (pcTag->Is("Song"))
		{
			if (!ReadSong(pcTag, szDirectory, pszError))
			{
				return false;
			}
		}
		else
		{
			return pcTag->Error(pszError, "This tag isn't known", NULL);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::ReadSound(CMarkupTag* pcTag, const char* szDirectory, CChars* pszError)
{
	CSoundSettingsReader	cReader;
	Ptr<CSoundDefinition>	pDefinition;
	SSoundSettings*			psSettings;
	const char*				szName;

	cReader.Init(pcTag, pszError);
	szName = cReader.ReadName();
	if (szName == NULL)
	{
		return false;
	}
	pDefinition = OTMalloc<CSoundDefinition>(szName);
	psSettings = pDefinition->GetSettings();
	cReader.Read("Volume", &psSettings->fVolume, 0.0, SOUND_VOICE_MAX_GAIN);
	cReader.Read("VolumeVariation", &psSettings->fVolumeVariation, 0.0, 1.0);
	cReader.Read("Pitch", &psSettings->fPitch, SOUND_VOICE_MIN_PITCH, SOUND_VOICE_MAX_PITCH);
	cReader.Read("PitchVariation", &psSettings->fPitchVariation, 0.0, 0.9);
	cReader.ReadKind("Kind", &psSettings->eKind);
	cReader.Read("Priority", &psSettings->iPriority);
	cReader.Read("Limit", &psSettings->uiLimit);
	cReader.ReadGivesWay("GivesWay", &psSettings->eGivesWay);
	cReader.Read("GapMs", &psSettings->uiGapMs);
	cReader.Read("Loop", &psSettings->bLoop);
	cReader.Read("Music", &psSettings->fMusic, 0.0, 1.0);
	cReader.Read("Range", &psSettings->fRange, 0.0, FLT_MAX);
	psSettings->fNear = psSettings->fRange / 10.0;
	cReader.Read("Near", &psSettings->fNear, 0.0, FLT_MAX);
	if (!cReader.Finish() || !ReadWaves(pcTag, &pDefinition, szDirectory, pszError))
	{
		return false;
	}
	if (!Add(pDefinition))
	{
		return pcTag->Error(pszError, "There is a sound of this name already: ", szName);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::ReadWaves(CMarkupTag* pcTag, CSoundDefinition* pcDefinition, const char* szDirectory, CChars* pszError)
{
	CMarkupTag*		pcWave;
	STagIterator	sIterator;
	CFileUtil		cFileUtil;
	CChars			szFile;
	CChars			szPath;
	Ptr<CSound>		pSound;

	for (pcWave = pcTag->GetTag(&sIterator); pcWave; pcWave = pcTag->GetNextTag(&sIterator))
	{
		if (!pcWave->Is("Wave"))
		{
			return pcWave->Error(pszError, "This tag isn't known", NULL);
		}
		szFile.Init();
		pcWave->GetText(&szFile);
		szPath.Init(szDirectory);
		cFileUtil.AppendToPath(&szPath, szFile.Text());
		pSound = LoadWAV(LT_Transient, szPath.Text());
		szPath.Kill();
		if (pSound.IsNull())
		{
			pcWave->Error(pszError, "Could not read the WAV ", szFile.Text());
			szFile.Kill();
			return false;
		}
		szFile.Kill();
		pcDefinition->AddSound(pSound);
	}
	if (pcDefinition->NumSounds() == 0)
	{
		return pcTag->Error(pszError, "This sound has no <Wave>: ", pcDefinition->GetName());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::ReadSong(CMarkupTag* pcTag, const char* szDirectory, CChars* pszError)
{
	CSoundSettingsReader	cReader;
	CFileUtil				cFileUtil;
	CChars					szFile;
	CChars					szPath;
	Ptr<CSongDefinition>	pSong;
	const char*				szName;
	float64					fVolume;
	bool					bLoop;

	fVolume = 1.0;
	bLoop = true;
	cReader.Init(pcTag, pszError);
	szName = cReader.ReadName();
	cReader.Read("Volume", &fVolume, 0.0, SOUND_VOICE_MAX_GAIN);
	cReader.Read("Loop", &bLoop);
	if (!cReader.Finish())
	{
		return false;
	}

	szFile.Init();
	pcTag->GetText(&szFile);
	szPath.Init(szDirectory);
	cFileUtil.AppendToPath(&szPath, szFile.Text());
	pSong = LoadSong(szName, szPath.Text());
	szPath.Kill();
	if (pSong.IsNull())
	{
		pcTag->Error(pszError, "Could not read the song (an .xm or a .mod) ", szFile.Text());
		szFile.Kill();
		return false;
	}
	szFile.Kill();
	pSong->SetVolume(fVolume);
	pSong->SetLoop(bLoop);
	if (!AddSong(pSong))
	{
		return pcTag->Error(pszError, "There is a song of this name already: ", szName);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't a song or can't be read.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSongDefinition> CSoundBank::LoadSong(const char* szName, const char* szPath)
{
	CFileUtil		cFileUtil;
	Ptr<CXMSong>	pXMSong;
	Ptr<CModSong>	pModSong;

	if (cFileUtil.IsExtension(szPath, "xm", true))
	{
		pXMSong = LoadXM(LT_Transient, (char*)szPath);
		if (pXMSong.IsNotNull())
		{
			return OTMalloc<CSongDefinition>(szName, pXMSong);
		}
	}
	else if (cFileUtil.IsExtension(szPath, "mod", true))
	{
		pModSong = LoadMOD(LT_Transient, (char*)szPath);
		if (pModSong.IsNotNull())
		{
			return OTMalloc<CSongDefinition>(szName, pModSong);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// False if there is one of its name already.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::Add(Ptr<CSoundDefinition> pDefinition)
{
	size	uiIndex;

	if (mcDefinitionIndices.Get(pDefinition->GetName()))
	{
		return false;
	}
	uiIndex = maDefinitions.NumElements();
	maDefinitions.Add(pDefinition);
	return mcDefinitionIndices.Put(pDefinition->GetName(), &uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSoundDefinition> CSoundBank::Find(const char* szName)
{
	size*	puiIndex;

	puiIndex = mcDefinitionIndices.Get(szName);
	if (puiIndex == NULL)
	{
		return NULL;
	}
	return maDefinitions.Get(*puiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// False if there is one of its name already.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundBank::AddSong(Ptr<CSongDefinition> pSong)
{
	size	uiIndex;

	if (mcSongIndices.Get(pSong->GetName()))
	{
		return false;
	}
	uiIndex = maSongs.NumElements();
	maSongs.Add(pSong);
	return mcSongIndices.Put(pSong->GetName(), &uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSongDefinition> CSoundBank::FindSong(const char* szName)
{
	size*	puiIndex;

	puiIndex = mcSongIndices.Get(szName);
	if (puiIndex == NULL)
	{
		return NULL;
	}
	return maSongs.Get(*puiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSoundBank::NumDefinitions(void) { return maDefinitions.NumElements(); }
Ptr<CSoundDefinition> CSoundBank::GetDefinition(size uiIndex) { return maDefinitions.Get(uiIndex); }
size CSoundBank::NumSongs(void) { return maSongs.NumElements(); }
Ptr<CSongDefinition> CSoundBank::GetSong(size uiIndex) { return maSongs.Get(uiIndex); }

