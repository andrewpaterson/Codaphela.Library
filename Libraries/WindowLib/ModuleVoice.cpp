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
#include "StandardLib/Objects.h"
#include "ModuleVoice.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModuleVoice::Init(Ptr<CModSong> pSong, uint32 uiSampleRate, bool bLoop)
{
	PreInit();
	CSoundStreamVoice::Init(uiSampleRate, MODULE_VOICE_BUFFER_FRAMES, PT_int16, true);
	mpModSong = pSong;
	mpXMSong = NULL;
	mbXM = false;
	mcModPlayer.Init(pSong, uiSampleRate);
	mcModPlayer.SetLooping(bLoop);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModuleVoice::Init(Ptr<CXMSong> pSong, uint32 uiSampleRate, bool bLoop)
{
	PreInit();
	CSoundStreamVoice::Init(uiSampleRate, MODULE_VOICE_BUFFER_FRAMES, PT_int16, true);
	mpModSong = NULL;
	mpXMSong = pSong;
	mbXM = true;
	mcXMPlayer.Init(pSong, uiSampleRate);
	mcXMPlayer.SetLooping(bLoop);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModuleVoice::Class(void)
{
	CSoundStreamVoice::Class();
	M_Pointer(mpModSong);
	M_Pointer(mpXMSong);
	U_Unknown(CModPlayer, mcModPlayer);
	U_Unknown(CXMPlayer, mcXMPlayer);
	U_Bool(mbXM);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CModuleVoice::Free(void)
{
	if (IsXM())
	{
		mcXMPlayer.Kill();
	}
	else
	{
		mcModPlayer.Kill();
	}
	CSoundStreamVoice::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A song played once finishes when what it rendered has been played; a
// tail shorter than the stream's latency is played without waiting for
// more.
//
//////////////////////////////////////////////////////////////////////////
void CModuleVoice::Play(float64* pfLeft, float64* pfRight, lsize uiFrames, uint32 uiSampleRate)
{
	CSoundStreamVoice::Play(pfLeft, pfRight, uiFrames, uiSampleRate);
	if (IsSongFinished())
	{
		if (muiWaitingFrames < 2)
		{
			mbFinished = true;
		}
		else
		{
			mbStarting = false;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Renders up to the middle of the stream's latency and its most.
//
//////////////////////////////////////////////////////////////////////////
lsize CModuleVoice::Fill(CSound* pcBuffer)
{
	lsize	uiTarget;
	lsize	uiFrames;
	int16*	piStereo;

	uiTarget = ((lsize)pcBuffer->GetSampleRate() * (muiLatencyMs + muiMaxLatencyMs)) / 2000;
	if (muiWaitingFrames >= uiTarget)
	{
		return 0;
	}
	uiFrames = uiTarget - muiWaitingFrames;
	if (uiFrames > pcBuffer->GetNumFrames())
	{
		uiFrames = pcBuffer->GetNumFrames();
	}
	piStereo = (int16*)pcBuffer->GetData();
	if (IsXM())
	{
		return mcXMPlayer.Render(piStereo, uiFrames);
	}
	else
	{
		return mcModPlayer.Render(piStereo, uiFrames);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CModuleVoice::IsSongFinished(void)
{
	if (IsXM())
	{
		return mcXMPlayer.IsFinished();
	}
	else
	{
		return mcModPlayer.IsFinished();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CModuleVoice::IsXM(void)
{
	return mbXM;
}

