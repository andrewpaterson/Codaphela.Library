/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "SoundGroup.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::Init(const char* szName, Ptr<CSoundGroup> pParent)
{
	PreInit();
	mszName.Init(szName);
	mpParent = pParent;
	msControls.fVolume = 1.0;
	msControls.fFade = 1.0;
	msControls.bPaused = false;
	mcControlsMutex.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_String(mszName);
	M_Pointer(mpParent);
	U_Unknown(SSoundGroupControls, msControls);
	U_Unknown(CMutex, mcControlsMutex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::Free(void)
{
	mcControlsMutex.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::SetVolume(float64 fVolume)
{
	mcControlsMutex.Lock();
	msControls.fVolume = fVolume;
	mcControlsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::SetFade(float64 fFade)
{
	mcControlsMutex.Lock();
	msControls.fFade = fFade;
	mcControlsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::SetPaused(bool bPaused)
{
	mcControlsMutex.Lock();
	msControls.bPaused = bPaused;
	mcControlsMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// For the mixer's thread: a copy of them all, as they were at one moment,
// with what its parent does to it.
//
//////////////////////////////////////////////////////////////////////////
void CSoundGroup::GetControls(SSoundGroupControls* psControls)
{
	SSoundGroupControls		sParent;

	mcControlsMutex.Lock();
	*psControls = msControls;
	mcControlsMutex.Unlock();

	if (mpParent.IsNotNull())
	{
		mpParent->GetControls(&sParent);
		psControls->fVolume *= sParent.fVolume;
		psControls->fFade *= sParent.fFade;
		psControls->bPaused |= sParent.bPaused;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only the window's thread changes the controls, so it reads them without
// the lock.
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundGroup::GetVolume(void) const { return msControls.fVolume; }
float64 CSoundGroup::GetFade(void) const { return msControls.fFade; }
bool CSoundGroup::IsPaused(void) const { return msControls.bPaused; }
const char* CSoundGroup::GetName(void) const { return mszName.Text(); }
Ptr<CSoundGroup> CSoundGroup::GetParent(void) const { return mpParent; }

