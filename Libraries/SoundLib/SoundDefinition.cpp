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
#include "SoundDefinition.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSoundSettings::Init(void)
{
	fVolume = 1.0;
	fVolumeVariation = 0.05;
	fPitch = 1.0;
	fPitchVariation = 0.03;
	eKind = SK_Effects;
	iPriority = 0;
	uiLimit = 4;
	eGivesWay = SGW_Oldest;
	uiGapMs = 30;
	bLoop = false;
	fRange = 0.0;
	fNear = 0.0;
	fMusic = 1.0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundDefinition::Init(const char* szName)
{
	PreInit();
	mszName.Init(szName);
	msSettings.Init();
	maSounds.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundDefinition::Init(const char* szName, Ptr<CSound> pSound)
{
	PreInit();
	mszName.Init(szName);
	msSettings.Init();
	maSounds.Init();
	maSounds.Add(pSound);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundDefinition::Class(void)
{
	Transient();  //Read from its file, or made by code, each time the program runs: never saved.
	U_String(mszName);
	U_Unknown(SSoundSettings, msSettings);
	M_Embedded(maSounds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundDefinition::Free(void)
{
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundDefinition::AddSound(Ptr<CSound> pSound) { maSounds.Add(pSound); }
size CSoundDefinition::NumSounds(void) { return maSounds.NumElements(); }
Ptr<CSound> CSoundDefinition::GetSound(size uiIndex) { return maSounds.Get(uiIndex); }
const char* CSoundDefinition::GetName(void) const { return mszName.Text(); }
SSoundSettings* CSoundDefinition::GetSettings(void) { return &msSettings; }

