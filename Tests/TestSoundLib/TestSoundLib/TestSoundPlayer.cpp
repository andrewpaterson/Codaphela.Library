#include "BaseLib/NativeThread.h"
#include "StandardLib/Objects.h"
#include "SoundLib/SoundPlayer.h"
#include "TestLib/Assert.h"
#include "TestPlayer.h"


//////////////////////////////////////////////////////////////////////////
//
// uiPlays plays of one sound, iApart milliseconds apart: how many of it
// there are at the end, and the loudest it was.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerRepeats(int iPlays, int iApart, int iExpectedPlaying, int iExpectedPeak)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	int						i;
	int						iPeak;

	cTest.Init();
	pShot = MakeTestDefinition("Shot", TEST_PLAYER_LEVEL, 48000);
	pShot->GetSettings()->uiLimit = 0;
	iPeak = 0;
	for (i = 0; i < iPlays; i++)
	{
		cTest.mpPlayer->Play(pShot);
		if (iApart > 0)
		{
			cTest.Tick(iApart);
			iPeak = (cTest.Peak() > iPeak) ? cTest.Peak() : iPeak;
		}
	}
	cTest.Tick(20);
	iPeak = (cTest.Peak() > iPeak) ? cTest.Peak() : iPeak;
	AssertSize(iExpectedPlaying, cTest.mpPlayer->NumPlaying());
	AssertSize(iExpectedPlaying, cTest.mpMixer->NumVoices());
	AssertInt(iExpectedPeak, iPeak);

	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Together, copies are one voice: 3 dB louder for two, and 6 dB at most.
// Further apart than the gap they're voices of their own.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerMerges(void)
{
	TestSoundPlayerRepeats(1, 0, 1, 4096);
	TestSoundPlayerRepeats(2, 0, 1, 5793);
	TestSoundPlayerRepeats(4, 0, 1, 8192);
	TestSoundPlayerRepeats(10, 0, 1, 8192);

	TestSoundPlayerRepeats(2, 10, 1, 5793);
	TestSoundPlayerRepeats(10, 10, 4, 25379);  //Three at once at 0, 30 and 60ms, and one at 90.

	TestSoundPlayerRepeats(2, 40, 2, 8192);
	TestSoundPlayerRepeats(5, 40, 5, 20480);
	TestSoundPlayerRepeats(3, 100, 3, 12288);
}


//////////////////////////////////////////////////////////////////////////
//
// A quiet copy adds little, and whatever there are of them they're at most
// twice the loudest.  The game's own volume multiplies that.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerCopyVolumes(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CPlayingSound>		pPlaying;

	cTest.Init();
	pShot = MakeTestDefinition("Shot", TEST_PLAYER_LEVEL, 48000);
	cTest.mpPlayer->Play(pShot, 0.8);
	cTest.mpPlayer->Play(pShot, 0.6);
	AssertSize(1, cTest.mpPlayer->NumPlaying());
	pPlaying = cTest.mpPlayer->GetPlaying(0);
	AssertDouble(1.0, pPlaying->GetVoice()->GetVolume(), 6);
	pPlaying->SetVolume(0.5);
	AssertDouble(0.5, pPlaying->GetVoice()->GetVolume(), 6);
	cTest.mpPlayer->Play(pShot, 1.0);
	AssertDouble(0.707106, pPlaying->GetVoice()->GetVolume(), 5);

	pPlaying = NULL;
	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One the game holds is never merged, and is changed and stopped by it.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerStart(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pEngine;
	Ptr<CPlayingSound>		pFirst;
	Ptr<CPlayingSound>		pSecond;

	cTest.Init();
	pEngine = MakeTestDefinition("Engine", TEST_PLAYER_LEVEL, 100);
	pEngine->GetSettings()->bLoop = true;
	pFirst = cTest.mpPlayer->Start(pEngine);
	pSecond = cTest.mpPlayer->Start(pEngine, 0.5);
	AssertFalse(pFirst == pSecond);
	cTest.mpPlayer->Play(pEngine);
	AssertSize(3, cTest.mpPlayer->NumPlaying(&pEngine));
	cTest.Tick(20);
	AssertInt(4096 + 2048 + 4096, cTest.Left(0));
	AssertInt(4096 + 2048 + 4096, cTest.Left(959));

	pFirst->SetVolume(0.25);
	pFirst->SetPitch(2.0);
	AssertDouble(2.0, pFirst->GetVoice()->GetPitch(), 6);
	cTest.Tick(20);
	AssertTrue(cTest.LargestStep() <= 5);
	cTest.Tick(20);
	AssertInt(1024 + 2048 + 4096, cTest.Left(0));

	pFirst->Stop();
	AssertFalse(pFirst->IsPlaying());
	AssertFalse(pFirst->IsFinished());
	AssertSize(2, cTest.mpPlayer->NumPlaying());
	cTest.Tick(10);
	AssertInt(2048 + 4096 + 512, cTest.Left(479) - 1);
	AssertTrue(cTest.LargestStep() <= 2);
	cTest.Tick(20);
	AssertInt(2048 + 4096, cTest.Left(959));
	AssertTrue(pFirst->IsFinished());

	cTest.mpPlayer->StopAll();
	cTest.Tick(20);
	cTest.Tick(20);
	AssertInt(0, cTest.Left(0));
	AssertSize(0, cTest.mpPlayer->NumPlaying());
	AssertSize(0, cTest.mpMixer->NumVoices());

	pFirst = NULL;
	pSecond = NULL;
	pEngine = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At its limit a sound's oldest or quietest gives way, without a click, or
// the new one isn't played.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerLimit(ESoundGivesWay eGivesWay)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CPlayingSound>		apPlaying[3];
	Ptr<CPlayingSound>		pNew;
	int						i;

	cTest.Init();
	pShot = MakeTestDefinition("Shot", TEST_PLAYER_LEVEL, 48000);
	pShot->GetSettings()->uiLimit = 3;
	pShot->GetSettings()->eGivesWay = eGivesWay;
	apPlaying[0] = cTest.mpPlayer->Start(pShot, 0.5);
	apPlaying[1] = cTest.mpPlayer->Start(pShot, 0.25);
	apPlaying[2] = cTest.mpPlayer->Start(pShot, 1.0);
	cTest.Tick(20);

	pNew = cTest.mpPlayer->Start(pShot, 1.0);
	AssertSize(3, cTest.mpPlayer->NumPlaying());
	AssertBool(eGivesWay != SGW_New, pNew.IsNotNull());
	AssertBool(eGivesWay != SGW_Oldest, apPlaying[0]->IsPlaying());
	AssertBool(eGivesWay != SGW_Quietest, apPlaying[1]->IsPlaying());
	AssertTrue(apPlaying[2]->IsPlaying());
	cTest.Tick(20);
	AssertTrue(cTest.LargestStep() <= 3);
	cTest.Tick(20);
	AssertSize(3, cTest.mpMixer->NumVoices());

	for (i = 0; i < 3; i++)
	{
		apPlaying[i] = NULL;
	}
	pNew = NULL;
	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At the player's limit the lowest priority gives way, then the quietest;
// one of a lower priority than all of them isn't played.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerPriority(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pHigh;
	Ptr<CSoundDefinition>	pMiddle;
	Ptr<CSoundDefinition>	pLow;
	Ptr<CPlayingSound>		pFirst;
	Ptr<CPlayingSound>		pQuiet;
	Ptr<CPlayingSound>		pLoud;

	cTest.Init();
	pHigh = MakeTestDefinition("High", TEST_PLAYER_LEVEL, 48000);
	pHigh->GetSettings()->iPriority = 10;
	pMiddle = MakeTestDefinition("Middle", TEST_PLAYER_LEVEL, 48000);
	pLow = MakeTestDefinition("Low", TEST_PLAYER_LEVEL, 48000);
	pLow->GetSettings()->iPriority = -10;
	cTest.mpPlayer->SetLimit(3);

	pFirst = cTest.mpPlayer->Start(pHigh, 0.1);
	pLoud = cTest.mpPlayer->Start(pMiddle, 1.0);
	pQuiet = cTest.mpPlayer->Start(pMiddle, 0.5);
	AssertTrue(cTest.mpPlayer->Start(pLow).IsNull());
	AssertSize(3, cTest.mpPlayer->NumPlaying());

	AssertTrue(cTest.mpPlayer->Start(pMiddle).IsNotNull());
	AssertFalse(pQuiet->IsPlaying());
	AssertTrue(pFirst->IsPlaying());
	AssertTrue(cTest.mpPlayer->Start(pHigh).IsNotNull());
	AssertFalse(pLoud->IsPlaying());
	AssertTrue(cTest.mpPlayer->Start(pHigh).IsNotNull());
	AssertSize(3, cTest.mpPlayer->NumPlaying(&pHigh));
	AssertTrue(cTest.mpPlayer->Start(pMiddle).IsNull());
	AssertTrue(pFirst->IsPlaying());
	AssertTrue(cTest.mpPlayer->Start(pHigh).IsNotNull());
	AssertFalse(pFirst->IsPlaying());
	AssertSize(3, cTest.mpPlayer->NumPlaying());

	pFirst = NULL;
	pQuiet = NULL;
	pLoud = NULL;
	pHigh = NULL;
	pMiddle = NULL;
	pLow = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Pausing a game's effects leaves its menu heard, and the master turns
// them all down.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerGroups(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CSoundDefinition>	pClick;

	cTest.Init();
	pShot = MakeTestDefinition("Shot", 4096, 48000);
	pClick = MakeTestDefinition("Click", 1024, 48000);
	pClick->GetSettings()->eKind = SK_Interface;
	cTest.mpPlayer->Play(pShot);
	cTest.mpPlayer->Play(pClick);
	cTest.Tick(20);
	AssertInt(5120, cTest.Left(0));
	cTest.mpPlayer->GetGroup(SK_Effects)->SetPaused(true);
	cTest.Tick(20);
	cTest.Tick(20);
	AssertInt(1024, cTest.Left(0));
	cTest.mpPlayer->GetMaster()->SetVolume(0.5);
	cTest.Tick(20);
	cTest.Tick(20);
	AssertInt(512, cTest.Left(0));
	cTest.mpPlayer->GetGroup(SK_Effects)->SetPaused(false);
	cTest.Tick(20);
	cTest.Tick(20);
	AssertInt(2560, cTest.Left(0));

	pShot = NULL;
	pClick = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each play's volume and pitch are within what its definition allows, and
// every recording is used.  The same seed gives the same.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerVaries(void)
{
	Ptr<CSoundPlayer>		apPlayers[2];
	Ptr<CSoundDefinition>	pShot;
	Ptr<CPlayingSound>		pPlaying;
	Ptr<CPlayingSound>		pOther;
	float64					fVolume;
	float64					fPitch;
	float64					fLeast;
	float64					fMost;
	bool					bSame;
	bool					bWithin;
	int						aiUsed[2];
	int						i;

	pShot = OTMalloc<CSoundDefinition>("Shot");
	pShot->AddSound(MakeTestSound(1000, 100));
	pShot->AddSound(MakeTestSound(2000, 200));
	pShot->GetSettings()->uiLimit = 0;
	pShot->GetSettings()->fVolume = 0.5;
	pShot->GetSettings()->fVolumeVariation = 0.2;
	pShot->GetSettings()->fPitchVariation = 0.1;
	apPlayers[0] = OTMalloc<CSoundPlayer>(Ptr<CSoundMixer>(), (uint32)77);
	apPlayers[1] = OTMalloc<CSoundPlayer>(Ptr<CSoundMixer>(), (uint32)77);
	apPlayers[0]->SetLimit(1000);
	apPlayers[1]->SetLimit(1000);

	aiUsed[0] = 0;
	aiUsed[1] = 0;
	fLeast = 10.0;
	fMost = 0.0;
	bSame = true;
	bWithin = true;
	for (i = 0; i < 200; i++)
	{
		pPlaying = apPlayers[0]->Start(pShot);
		pOther = apPlayers[1]->Start(pShot);
		fVolume = pPlaying->GetVoice()->GetVolume();
		fPitch = pPlaying->GetVoice()->GetPitch();
		bSame = bSame && (fVolume == pOther->GetVoice()->GetVolume()) && (fPitch == pOther->GetVoice()->GetPitch());
		bWithin = bWithin && (fVolume >= 0.4 - 0.000001) && (fVolume <= 0.6 + 0.000001) && (fPitch >= 0.9 - 0.000001) && (fPitch <= 1.1 + 0.000001);
		fLeast = (fVolume < fLeast) ? fVolume : fLeast;
		fMost = (fVolume > fMost) ? fVolume : fMost;
		aiUsed[(pPlaying->GetVoice()->GetCel()->GetNumFrames() == 100) ? 0 : 1]++;
	}
	AssertTrue(bSame);
	AssertTrue(bWithin);
	AssertTrue(fLeast < 0.42);
	AssertTrue(fMost > 0.58);
	AssertTrue(aiUsed[0] > 60);
	AssertTrue(aiUsed[1] > 60);
}


//////////////////////////////////////////////////////////////////////////
//
// With no mixer a sound takes the time it would have, and so do a pause
// and a fade.  A mixer with no output on the host is the same.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerSilent(void)
{
	Ptr<CSoundPlayer>		pPlayer;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CPlayingSound>		pPlaying;
	CTestPlayer				cTest;

	pShot = MakeTestDefinition("Shot", 4096, 4800);
	pPlayer = OTMalloc<CSoundPlayer>(Ptr<CSoundMixer>());
	pPlaying = pPlayer->Start(pShot);
	pPlayer->Update(0.09);
	AssertTrue(pPlaying->IsPlaying());
	pPlaying->SetPaused(true);
	pPlayer->Update(1.0);
	AssertTrue(pPlaying->IsPlaying());
	pPlaying->SetPaused(false);
	pPlayer->Update(0.004);
	AssertTrue(pPlaying->IsPlaying());
	pPlayer->Update(0.02);
	AssertTrue(pPlaying->IsFinished());
	AssertSize(0, pPlayer->NumPlaying());

	pPlaying = pPlayer->Start(pShot);
	pPlayer->Update(0.01);
	pPlaying->FadeOut(50);
	pPlayer->Update(0.04);
	AssertFalse(pPlaying->IsFinished());
	pPlayer->Update(0.011);
	AssertTrue(pPlaying->IsFinished());

	cTest.Init(false);
	AssertFalse(cTest.mpMixer->IsOpen());
	pPlaying = cTest.mpPlayer->Start(pShot);
	cTest.Tick(90);
	AssertTrue(pPlaying->IsPlaying());
	cTest.Tick(20);
	AssertTrue(pPlaying->IsFinished());
	AssertSize(0, cTest.mpMixer->NumVoices());

	pPlaying = NULL;
	pPlayer = NULL;
	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As in a game: the mixer mixes on its own thread while sounds are
// played, moved, faded and stopped and the songs change on this one.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerThread(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CSoundDefinition>	pEngineSound;
	Ptr<CPlayingSound>		pEngine;
	SFloat32Vec3			sPosition;
	int						i;

	cTest.Init();
	pShot = MakeTestDefinition("Shot", TEST_PLAYER_LEVEL, TEST_PLAYER_RATE / 20);
	pShot->GetSettings()->fRange = 100.0;
	pShot->GetSettings()->fNear = 10.0;
	pEngineSound = MakeTestDefinition("Engine", TEST_PLAYER_LEVEL, TEST_PLAYER_RATE / 10);
	pEngineSound->GetSettings()->bLoop = true;
	pEngineSound->GetSettings()->fRange = 100.0;
	pEngineSound->GetSettings()->fNear = 10.0;

	sPosition.Init(0.0f, 0.0f, 0.0f);
	pEngine = cTest.mpPlayer->StartAt(pEngineSound, &sPosition);
	AssertTrue(cTest.mpMixer->Start());
	for (i = 0; i < 100; i++)
	{
		sPosition.x = (float32)(i * 2 - 50);
		pEngine->SetPosition(&sPosition);
		pEngine->SetPitch(1.0 + i / 100.0);
		cTest.mpPlayer->PlayAt(pShot, &sPosition);
		if (i == 30)
		{
			cTest.mpPlayer->FadeGroup(SK_Effects, 0.5, 0.05);
		}
		cTest.mpPlayer->GetMaster()->SetPaused((i >= 50) && (i < 60));
		cTest.mpPlayer->Update(0.005);
		ThreadSleep(2);
	}
	pEngine->Stop();
	for (i = 0; (i < 1000) && (!pEngine->IsFinished() || (cTest.mpPlayer->NumPlaying() > 0)); i++)
	{
		cTest.mpPlayer->Update(0.005);
		ThreadSleep(2);
	}
	cTest.mpMixer->Stop();
	AssertSize(0, cTest.mpPlayer->NumPlaying());
	AssertTrue(pEngine->IsFinished());
	AssertTrue(cTest.mpcOutput->NumWrittenFrames() > 0);

	pEngine = NULL;
	pEngineSound = NULL;
	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayer(void)
{
	BeginTests();
	ObjectsInit();

	TestSoundPlayerMerges();
	TestSoundPlayerCopyVolumes();
	TestSoundPlayerStart();
	TestSoundPlayerLimit(SGW_Oldest);
	TestSoundPlayerLimit(SGW_Quietest);
	TestSoundPlayerLimit(SGW_New);
	TestSoundPlayerPriority();
	TestSoundPlayerGroups();
	TestSoundPlayerVaries();
	TestSoundPlayerSilent();
	TestSoundPlayerThread();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

