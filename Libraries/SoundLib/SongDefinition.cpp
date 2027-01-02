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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SongDefinition.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSongDefinition::Init(const char* szName, Ptr<CModSong> pSong)
{
	PreInit();
	PrivateInit(szName);
	mpModSong = pSong;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSongDefinition::Init(const char* szName, Ptr<CXMSong> pSong)
{
	PreInit();
	PrivateInit(szName);
	mpXMSong = pSong;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSongDefinition::PrivateInit(const char* szName)
{
	mszName.Init(szName);
	mpModSong = NULL;
	mpXMSong = NULL;
	mfVolume = 1.0;
	mbLoop = true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSongDefinition::Class(void)
{
	Transient();  //Read from its file, or made by code, each time the program runs: never saved.
	U_String(mszName);
	M_Pointer(mpModSong);
	M_Pointer(mpXMSong);
	U_Float64(mfVolume);
	U_Bool(mbLoop);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSongDefinition::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From its start, at its volume.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CModuleVoice> CSongDefinition::MakeVoice(uint32 uiSampleRate)
{
	Ptr<CModuleVoice>	pVoice;

	if (mpXMSong.IsNotNull())
	{
		pVoice = OTMalloc<CModuleVoice>(mpXMSong, uiSampleRate, mbLoop);
	}
	else
	{
		pVoice = OTMalloc<CModuleVoice>(mpModSong, uiSampleRate, mbLoop);
	}
	pVoice->SetVolume(mfVolume);
	return pVoice;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSongDefinition::GetName(void) const { return mszName.Text(); }
void CSongDefinition::SetVolume(float64 fVolume) { mfVolume = fVolume; }
float64 CSongDefinition::GetVolume(void) const { return mfVolume; }
void CSongDefinition::SetLoop(bool bLoop) { mbLoop = bLoop; }
bool CSongDefinition::IsLoop(void) const { return mbLoop; }

