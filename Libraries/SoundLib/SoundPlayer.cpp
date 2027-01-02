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
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SoundPlayer.h"


#define SOUND_PLAYER_RANDOM_STEPS	10000


//////////////////////////////////////////////////////////////////////////
//
// Playing through pMixer, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Init(Ptr<CSoundMixer> pMixer)
{
	PreInit();
	mcRandom.Init();
	PrivateInit(pMixer);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The same sounds asked for at the same times are then played the same.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Init(Ptr<CSoundMixer> pMixer, uint32 uiSeed)
{
	PreInit();
	mcRandom.Init(uiSeed);
	PrivateInit(pMixer);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::PrivateInit(Ptr<CSoundMixer> pMixer)
{
	size	i;

	mpMixer = pMixer;
	mpMaster = OTMalloc<CSoundGroup>("Master");
	mpLowered = OTMalloc<CSoundGroup>("Lowered", mpMaster);
	mapGroups[SK_Music] = OTMalloc<CSoundGroup>("Music", mpLowered);
	mapGroups[SK_Effects] = OTMalloc<CSoundGroup>("Effects", mpMaster);
	mapGroups[SK_Ambience] = OTMalloc<CSoundGroup>("Ambience", mpMaster);
	mapGroups[SK_Interface] = OTMalloc<CSoundGroup>("Interface", mpMaster);
	mcMasterFade.Init(1.0);
	for (i = 0; i < SK_Count; i++)
	{
		macFades[i].Init(1.0);
	}
	mcLowered.Init(1.0);
	mpMusic = OTMalloc<CMusicPlayer>(pMixer, mapGroups[SK_Music]);
	maPlaying.Init();
	muiLimit = SOUND_PLAYER_DEFAULT_LIMIT;
	mcListener.Init();
	miTime = 0;
	mfSilentFrames = 0.0;
	mpfSilent = pMixer.IsNull() ? (float64*)malloc(SOUND_PLAYER_SILENT_FRAMES * 4 * sizeof(float64)) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Class(void)
{
	size	i;

	Transient();  //What's playing is made as the game goes: never saved.
	M_Pointer(mpMixer);
	M_Pointer(mpMaster);
	M_Pointer(mpLowered);
	for (i = 0; i < SK_Count; i++)
	{
		Pointer(mapGroups[i].This(), "mapGroups");
		U_Unknown(CSoundFade, macFades[i]);
	}
	U_Unknown(CSoundFade, mcMasterFade);
	U_Unknown(CSoundFade, mcLowered);
	M_Pointer(mpMusic);
	M_Embedded(maPlaying);
	U_Size(muiLimit);
	U_Unknown(CSoundListener, mcListener);
	U_Unknown(CRandom, mcRandom);
	U_Int64(miTime);
	U_Float64(mfSilentFrames);
	U_Pointer(mpfSilent);
}


//////////////////////////////////////////////////////////////////////////
//
// The voices are the mixer's to let go of.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Free(void)
{
	free(mpfSilent);
	mcRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// fSeconds on from the last.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Update(float64 fSeconds)
{
	miTime += (int64)(fSeconds * 1000000.0 + 0.5);
	if (mpMixer.IsNull())
	{
		PlaySilently(fSeconds);
	}
	RemoveFinished();
	Hear();
	mpMusic->Update(fSeconds);
	LowerMusic();
	UpdateFades(fSeconds);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::UpdateFades(float64 fSeconds)
{
	size	i;

	if (mcMasterFade.Update(fSeconds))
	{
		mpMaster->SetFade(mcMasterFade.GetValue());
	}
	for (i = 0; i < SK_Count; i++)
	{
		if (macFades[i].Update(fSeconds))
		{
			mapGroups[i]->SetFade(macFades[i].GetValue());
		}
	}
	if (mcLowered.Update(fSeconds))
	{
		mpLowered->SetFade(mcLowered.GetValue());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The music goes to the least that what's heard turns it down to, quickly
// down and slowly back up.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::LowerMusic(void)
{
	CPlayingSound*	pcPlaying;
	float64			fMusic;
	size			i;

	fMusic = 1.0;
	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		pcPlaying = maPlaying.GetPlain(i);
		if (pcPlaying->IsHeard())
		{
			fMusic = fmin(fMusic, pcPlaying->GetDefinition()->GetSettings()->fMusic);
		}
	}
	if (fMusic != mcLowered.GetTarget())
	{
		mcLowered.SetTarget(fMusic, (fMusic < mcLowered.GetValue()) ? SOUND_PLAYER_LOWER_SECONDS : SOUND_PLAYER_RAISE_SECONDS);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How loud all of it is goes to fTo over fSeconds, apart from the master's
// volume.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::FadeMaster(float64 fTo, float64 fSeconds)
{
	mcMasterFade.SetTarget(fTo, fSeconds);
	mpMaster->SetFade(mcMasterFade.GetValue());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::FadeGroup(ESoundKind eKind, float64 fTo, float64 fSeconds)
{
	macFades[eKind].SetTarget(fTo, fSeconds);
	mapGroups[eKind]->SetFade(macFades[eKind].GetValue());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Play(Ptr<CSoundDefinition> pDefinition, float64 fVolume)
{
	PlayAt(pDefinition, NULL, fVolume);
}


//////////////////////////////////////////////////////////////////////////
//
// At psPosition, or nowhere for NULL.  Nothing if it's out of range.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::PlayAt(Ptr<CSoundDefinition> pDefinition, const SFloat32Vec3* psPosition, float64 fVolume)
{
	CPlayingSound*	pcPlaying;
	size			i;

	for (i = maPlaying.NumElements(); i > 0; i--)
	{
		pcPlaying = maPlaying.GetPlain(i - 1);
		if (pcPlaying->CanMerge(&pDefinition, miTime, psPosition, &mcListener))
		{
			pcPlaying->AddCopy(fVolume);
			return;
		}
	}
	Add(pDefinition, psPosition, fVolume, true);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't played.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPlayingSound> CSoundPlayer::Start(Ptr<CSoundDefinition> pDefinition, float64 fVolume)
{
	return Add(pDefinition, NULL, fVolume, false);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it isn't played, as when it's out of range and doesn't loop.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPlayingSound> CSoundPlayer::StartAt(Ptr<CSoundDefinition> pDefinition, const SFloat32Vec3* psPosition, float64 fVolume)
{
	return Add(pDefinition, psPosition, fVolume, false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CPlayingSound> CSoundPlayer::Add(Ptr<CSoundDefinition> pDefinition, const SFloat32Vec3* psPosition, float64 fVolume, bool bMerges)
{
	SSoundSettings*			psSettings;
	Ptr<CSoundCelVoice>		pVoice;
	Ptr<CPlayingSound>		pPlaying;
	size					uiSound;
	bool					bHeard;

	if (pDefinition->NumSounds() == 0)
	{
		return NULL;
	}

	psSettings = pDefinition->GetSettings();
	bHeard = IsInRange(&pDefinition, psPosition) && MakeRoom(&pDefinition);
	if (!bHeard && !psSettings->bLoop)
	{
		return NULL;
	}

	uiSound = (size)mcRandom.Next(0, (int32)pDefinition->NumSounds() - 1);
	pVoice = OTMalloc<CSoundCelVoice>(pDefinition->GetSound(uiSound), psSettings->bLoop ? (lsize)0 : (lsize)SOUND_CEL_NO_LOOP);
	pVoice->SetGroup(mapGroups[psSettings->eKind]);
	pPlaying = OTMalloc<CPlayingSound>(pDefinition, pVoice, miTime, Vary(psSettings->fVolume, psSettings->fVolumeVariation), Vary(psSettings->fPitch, psSettings->fPitchVariation), fVolume, bMerges);
	if (psPosition)
	{
		pPlaying->SetPosition(psPosition);
		pPlaying->Hear(&mcListener);
	}
	pPlaying->SetWaiting(!bHeard);
	maPlaying.Add(pPlaying);
	if (mpMixer.IsNotNull())
	{
		mpMixer->AddVoice(pVoice);
	}
	return pPlaying;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CSoundPlayer::Vary(float64 fValue, float64 fVariation)
{
	float64		fShare;

	fShare = (float64)mcRandom.Next(-SOUND_PLAYER_RANDOM_STEPS, SOUND_PLAYER_RANDOM_STEPS) / SOUND_PLAYER_RANDOM_STEPS;
	return fValue * (1.0 + fShare * fVariation);
}


//////////////////////////////////////////////////////////////////////////
//
// psPosition is NULL for a sound that's nowhere, which is always heard.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundPlayer::IsInRange(CSoundDefinition* pcDefinition, const SFloat32Vec3* psPosition) const
{
	SHeardSound		sHeard;
	SFloat32Vec3	sStill;

	if (psPosition == NULL)
	{
		return true;
	}
	sStill.Init(0.0f, 0.0f, 0.0f);
	mcListener.Hear(psPosition, &sStill, pcDefinition->GetSettings(), &sHeard);
	return sHeard.fDistance > 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
// Each that's somewhere is heard from where it is now.  One that loops and
// has come into range then waits, as one that gave way does, for room.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::Hear(void)
{
	CPlayingSound*	pcPlaying;
	size			i;

	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		pcPlaying = maPlaying.GetPlain(i);
		pcPlaying->Hear(&mcListener);
		if (!pcPlaying->IsInRange() && pcPlaying->GetDefinition()->GetSettings()->bLoop)
		{
			pcPlaying->SetWaiting(true);
		}
	}

	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		pcPlaying = maPlaying.GetPlain(i);
		if (pcPlaying->IsWaiting() && pcPlaying->IsPlaying() && pcPlaying->IsInRange() && TakePlace(pcPlaying))
		{
			pcPlaying->SetWaiting(false);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's room for one that waits, after taking the place of a
// quieter one of the same at its limit, or of one of a lower priority or
// quieter at the player's.  It must be a good deal louder, or two much alike
// would take it in turns.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundPlayer::TakePlace(CPlayingSound* pcWaiting)
{
	CSoundDefinition*	pcDefinition;
	SSoundSettings*		psSettings;
	CPlayingSound*		pcGivesWay;
	int32				iPriority;

	pcDefinition = &pcWaiting->GetDefinition();
	psSettings = pcDefinition->GetSettings();
	iPriority = psSettings->iPriority;
	if ((psSettings->uiLimit > 0) && (NumPlaying(pcDefinition) >= psSettings->uiLimit))
	{
		pcGivesWay = FindToGiveWay(pcDefinition, (psSettings->eGivesWay == SGW_New) ? SGW_New : SGW_Quietest);
	}
	else if (NumPlaying() >= muiLimit)
	{
		pcGivesWay = FindLeast();
	}
	else
	{
		return true;
	}

	if (pcGivesWay == NULL)
	{
		return false;
	}
	if ((pcGivesWay->GetDefinition()->GetSettings()->iPriority > iPriority) ||
		((pcGivesWay->GetDefinition()->GetSettings()->iPriority == iPriority) && (pcWaiting->GetLoudness() < pcGivesWay->GetLoudness() * SOUND_PLAYER_LOUDER)))
	{
		return false;
	}
	pcGivesWay->GiveWay();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether another of pcDefinition may be played, after what gives way to it
// has: one of the same at its own limit, and the least of them all at the
// player's.
//
//////////////////////////////////////////////////////////////////////////
bool CSoundPlayer::MakeRoom(CSoundDefinition* pcDefinition)
{
	SSoundSettings*		psSettings;
	CPlayingSound*		pcGivesWay;

	psSettings = pcDefinition->GetSettings();
	if ((psSettings->uiLimit > 0) && (NumPlaying(pcDefinition) >= psSettings->uiLimit))
	{
		pcGivesWay = FindToGiveWay(pcDefinition, psSettings->eGivesWay);
		if (pcGivesWay == NULL)
		{
			return false;
		}
		pcGivesWay->GiveWay();
	}

	if (NumPlaying() >= muiLimit)
	{
		pcGivesWay = FindLeast();
		if ((pcGivesWay == NULL) || (pcGivesWay->GetDefinition()->GetSettings()->iPriority > psSettings->iPriority))
		{
			return false;
		}
		pcGivesWay->GiveWay();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of pcDefinition's gives way to another of it, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: FindLeast looks through them in the same way for something else.
CPlayingSound* CSoundPlayer::FindToGiveWay(CSoundDefinition* pcDefinition, ESoundGivesWay eGivesWay)
{
	CPlayingSound*		pcPlaying;
	CPlayingSound*		pcFound;
	size				i;

	if (eGivesWay == SGW_New)
	{
		return NULL;
	}

	pcFound = NULL;
	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		pcPlaying = maPlaying.GetPlain(i);
		if (!pcPlaying->IsHeard() || (&pcPlaying->GetDefinition() != pcDefinition))
		{
			continue;
		}
		if ((pcFound == NULL) || ((eGivesWay == SGW_Quietest) && (pcPlaying->GetLoudness() < pcFound->GetLoudness())))
		{
			pcFound = pcPlaying;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Of those of the lowest priority the quietest, and of those the oldest.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: see FindToGiveWay.
CPlayingSound* CSoundPlayer::FindLeast(void)
{
	CPlayingSound*		pcPlaying;
	CPlayingSound*		pcFound;
	int32				iPriority;
	int32				iLeast;
	size				i;

	pcFound = NULL;
	iLeast = 0;
	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		pcPlaying = maPlaying.GetPlain(i);
		if (!pcPlaying->IsHeard())
		{
			continue;
		}
		iPriority = pcPlaying->GetDefinition()->GetSettings()->iPriority;
		if ((pcFound == NULL) || (iPriority < iLeast) || ((iPriority == iLeast) && (pcPlaying->GetLoudness() < pcFound->GetLoudness())))
		{
			pcFound = pcPlaying;
			iLeast = iPriority;
		}
	}
	return pcFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Each voice is mixed as the mixer would, and the mix thrown away, so
// pauses, fades and pitches take as long as they would have.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::PlaySilently(float64 fSeconds)
{
	size		i;
	lsize		uiFrames;
	lsize		uiBlock;

	mfSilentFrames += fSeconds * SOUND_MIXER_DEFAULT_SAMPLE_RATE;
	uiFrames = (lsize)mfSilentFrames;
	mfSilentFrames -= (float64)uiFrames;
	while (uiFrames > 0)
	{
		uiBlock = (uiFrames < SOUND_PLAYER_SILENT_FRAMES) ? uiFrames : SOUND_PLAYER_SILENT_FRAMES;
		memset(mpfSilent, 0, SOUND_PLAYER_SILENT_FRAMES * 2 * sizeof(float64));
		for (i = 0; i < maPlaying.NumElements(); i++)
		{
			maPlaying.GetPlain(i)->GetVoice()->Mix(mpfSilent, &mpfSilent[SOUND_PLAYER_SILENT_FRAMES], &mpfSilent[SOUND_PLAYER_SILENT_FRAMES * 2], uiBlock, SOUND_MIXER_DEFAULT_SAMPLE_RATE);
		}
		mpMusic->PlaySilently(mpfSilent, &mpfSilent[SOUND_PLAYER_SILENT_FRAMES], &mpfSilent[SOUND_PLAYER_SILENT_FRAMES * 2], uiBlock, SOUND_MIXER_DEFAULT_SAMPLE_RATE);
		uiFrames -= uiBlock;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From the player's list: the mixer's voices are taken out by its window.
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::RemoveFinished(void)
{
	size	i;

	for (i = maPlaying.NumElements(); i > 0; i--)
	{
		if (maPlaying.GetPlain(i - 1)->IsFinished())
		{
			maPlaying.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::StopAll(void)
{
	size	i;

	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		maPlaying.GetPlain(i)->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of those heard: one that's fading out to make room, is out of range or
// waits isn't counted.
//
//////////////////////////////////////////////////////////////////////////
size CSoundPlayer::NumPlaying(void)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		uiCount += maPlaying.GetPlain(i)->IsHeard() ? 1 : 0;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CSoundPlayer::NumPlaying(CSoundDefinition* pcDefinition)
{
	CPlayingSound*	pcPlaying;
	size			i;
	size			uiCount;

	uiCount = 0;
	for (i = 0; i < maPlaying.NumElements(); i++)
	{
		pcPlaying = maPlaying.GetPlain(i);
		uiCount += (pcPlaying->IsHeard() && (&pcPlaying->GetDefinition() == pcDefinition)) ? 1 : 0;
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSoundPlayer::SetLimit(size uiLimit) { muiLimit = uiLimit; }
CSoundListener* CSoundPlayer::GetListener(void) { return &mcListener; }
Ptr<CMusicPlayer> CSoundPlayer::GetMusic(void) const { return mpMusic; }
Ptr<CSoundGroup> CSoundPlayer::GetMaster(void) const { return mpMaster; }
Ptr<CSoundGroup> CSoundPlayer::GetGroup(ESoundKind eKind) const { return mapGroups[eKind]; }
Ptr<CPlayingSound> CSoundPlayer::GetPlaying(size uiIndex) { return maPlaying.Get(uiIndex); }

