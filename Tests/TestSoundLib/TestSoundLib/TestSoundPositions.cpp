#include "StandardLib/Objects.h"
#include "SoundLib/SoundPlayer.h"
#include "TestLib/Assert.h"
#include "TestPlayer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 At(float32 x, float32 y, float32 z)
{
	SFloat32Vec3	s;

	s.Init(x, y, z);
	return s;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSoundDefinition> MakePlacedDefinition(const char* szName, bool bLoop)
{
	Ptr<CSoundDefinition>	pDefinition;

	pDefinition = MakeTestDefinition(szName, TEST_PLAYER_LEVEL, 48000);
	pDefinition->GetSettings()->bLoop = bLoop;
	pDefinition->GetSettings()->fRange = 100.0;
	pDefinition->GetSettings()->fNear = 10.0;
	return pDefinition;
}


//////////////////////////////////////////////////////////////////////////
//
// From one side to the other at one distance the power is the same all the
// way, and nothing jumps.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPositionsSweep(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShip;
	Ptr<CPlayingSound>		pPlaying;
	SFloat32Vec3			sPosition;
	float64					fLeft;
	float64					fRight;
	float64					fPower;
	float64					fLeast;
	float64					fMost;
	int						iStep;
	int						i;

	cTest.Init();
	pShip = MakePlacedDefinition("Ship", true);
	pShip->GetSettings()->fRange = 0.0;
	cTest.mpPlayer->GetListener()->SetFlat(0.0f, 0.0f, 100.0f);
	sPosition = At(-100.0f, 0.0f, 0.0f);
	pPlaying = cTest.mpPlayer->StartAt(pShip, &sPosition);
	cTest.Tick(16);
	AssertInt(5793, cTest.Left(0));
	AssertInt(0, cTest.Right(0));

	fLeast = 10.0;
	fMost = 0.0;
	iStep = 0;
	for (i = 1; i <= 60; i++)
	{
		sPosition = At(-100.0f + (float32)i * 200.0f / 60.0f, 20.0f, 0.0f);
		pPlaying->SetPosition(&sPosition);
		cTest.Tick(16);
		iStep = (cTest.LargestStep() > iStep) ? cTest.LargestStep() : iStep;
		fLeft = (float64)cTest.Left(384) / TEST_PLAYER_LEVEL;
		fRight = (float64)cTest.Right(384) / TEST_PLAYER_LEVEL;
		fPower = fLeft * fLeft + fRight * fRight;
		fLeast = (fPower < fLeast) ? fPower : fLeast;
		fMost = (fPower > fMost) ? fPower : fMost;
	}
	AssertTrue(fLeast > 1.99);
	AssertTrue(fMost < 2.01);
	AssertTrue(iStep <= 1);
	cTest.Tick(16);
	AssertInt(0, cTest.Left(0));
	AssertInt(5793, cTest.Right(0));

	pPlaying = NULL;
	pShip = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A sound played once isn't started out of range.  One that loops is, goes
// on unheard, and is heard from where it has got to when it comes near.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPositionsRange(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CSoundDefinition>	pEngine;
	Ptr<CPlayingSound>		pPlaying;
	SFloat32Vec3			sFar;
	SFloat32Vec3			sNear;

	cTest.Init();
	pShot = MakePlacedDefinition("Shot", false);
	pEngine = MakePlacedDefinition("Engine", true);
	sFar = At(0.0f, 0.0f, 200.0f);
	sNear = At(0.0f, 0.0f, 5.0f);

	cTest.mpPlayer->PlayAt(pShot, &sFar);
	AssertTrue(cTest.mpPlayer->StartAt(pShot, &sFar).IsNull());
	AssertSize(0, cTest.mpMixer->NumVoices());

	pPlaying = cTest.mpPlayer->StartAt(pEngine, &sFar);
	AssertTrue(pPlaying.IsNotNull());
	AssertTrue(pPlaying->IsPlaying());
	AssertFalse(pPlaying->IsHeard());
	AssertSize(0, cTest.mpPlayer->NumPlaying());
	cTest.Tick(100);
	AssertInt(0, cTest.Peak());
	AssertDouble(4800.0, pPlaying->GetVoice()->GetPosition(), 3);

	pPlaying->SetPosition(&sNear);
	cTest.Tick(20);
	AssertTrue(pPlaying->IsHeard());
	AssertSize(1, cTest.mpPlayer->NumPlaying());
	AssertTrue(cTest.LargestStep() <= 10);
	cTest.Tick(20);
	AssertInt(4096, cTest.Left(0));
	AssertDouble(6720.0, pPlaying->GetVoice()->GetPosition(), 3);
	pPlaying->SetPosition(&sFar);
	cTest.Tick(20);
	cTest.Tick(20);
	AssertInt(0, cTest.Peak());
	AssertSize(0, cTest.mpPlayer->NumPlaying());

	//One that's fired off and is then out of range isn't counted either, and ends.
	pPlaying->Stop();
	pPlaying = cTest.mpPlayer->StartAt(pShot, &sNear);
	pPlaying->SetPosition(&sFar);
	cTest.Tick(900);
	AssertFalse(pPlaying->IsHeard());
	AssertFalse(pPlaying->IsFinished());
	cTest.Tick(110);
	AssertTrue(pPlaying->IsFinished());
	AssertSize(0, cTest.mpMixer->NumVoices());

	pPlaying = NULL;
	pShot = NULL;
	pEngine = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Of more engines than their limit the nearest are heard, and which those
// are changes as they move, but not back and forth between two alike.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPositionsNearest(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pEngine;
	Ptr<CSoundDefinition>	pShot;
	Ptr<CPlayingSound>		apPlaying[3];
	SFloat32Vec3			sPosition;
	int						i;

	cTest.Init();
	pEngine = MakePlacedDefinition("Engine", true);
	pEngine->GetSettings()->uiLimit = 2;
	pEngine->GetSettings()->eGivesWay = SGW_Quietest;
	for (i = 0; i < 3; i++)
	{
		sPosition = At(0.0f, 0.0f, 60.0f - (float32)i * 20.0f);
		apPlaying[i] = cTest.mpPlayer->StartAt(pEngine, &sPosition);
	}
	AssertFalse(apPlaying[0]->IsHeard());
	AssertTrue(apPlaying[0]->IsWaiting());
	AssertTrue(apPlaying[1]->IsHeard());
	AssertTrue(apPlaying[2]->IsHeard());

	sPosition = At(0.0f, 0.0f, 38.0f);
	apPlaying[0]->SetPosition(&sPosition);
	cTest.Tick(16);
	AssertFalse(apPlaying[0]->IsHeard());
	sPosition = At(0.0f, 0.0f, 25.0f);
	apPlaying[0]->SetPosition(&sPosition);
	cTest.Tick(16);
	AssertTrue(apPlaying[0]->IsHeard());
	AssertFalse(apPlaying[1]->IsHeard());
	AssertFalse(apPlaying[1]->IsFinished());
	apPlaying[2]->Stop();
	cTest.Tick(16);
	AssertTrue(apPlaying[1]->IsHeard());

	//One of a higher priority takes an engine's place, which has it back after.
	pShot = MakePlacedDefinition("Shot", false);
	pShot->GetSettings()->iPriority = 1;
	cTest.mpPlayer->SetLimit(2);
	sPosition = At(0.0f, 0.0f, 90.0f);
	cTest.mpPlayer->PlayAt(pShot, &sPosition);
	AssertFalse(apPlaying[1]->IsHeard());
	AssertTrue(apPlaying[0]->IsHeard());
	cTest.Tick(900);
	AssertFalse(apPlaying[1]->IsHeard());
	cTest.Tick(110);
	cTest.Tick(16);
	AssertTrue(apPlaying[1]->IsHeard());

	for (i = 0; i < 3; i++)
	{
		apPlaying[i] = NULL;
	}
	pShot = NULL;
	pEngine = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two at once are one sound only if they're close together.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPositionsMerge(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pShot;
	SFloat32Vec3			sPosition;

	cTest.Init();
	pShot = MakePlacedDefinition("Shot", false);
	sPosition = At(20.0f, 0.0f, 0.0f);
	cTest.mpPlayer->PlayAt(pShot, &sPosition);
	sPosition = At(29.0f, 0.0f, 0.0f);
	cTest.mpPlayer->PlayAt(pShot, &sPosition);
	AssertSize(1, cTest.mpPlayer->NumPlaying());
	sPosition = At(31.0f, 0.0f, 0.0f);
	cTest.mpPlayer->PlayAt(pShot, &sPosition);
	AssertSize(2, cTest.mpPlayer->NumPlaying());
	cTest.mpPlayer->Play(pShot);
	AssertSize(3, cTest.mpPlayer->NumPlaying());
	cTest.mpPlayer->Play(pShot);
	AssertSize(3, cTest.mpPlayer->NumPlaying());

	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A stereo recording is heard from where it is, both sides of it.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPositionsStereo(void)
{
	CTestPlayer				cTest;
	Ptr<CSound>				pSound;
	Ptr<CSoundDefinition>	pShot;
	SFloat32Vec3			sPosition;
	int16*					pi;
	int						i;

	cTest.Init();
	pSound = OTMalloc<CSound>(TEST_PLAYER_RATE, (lsize)4800, PT_int16, SOUND_LEFT, SOUND_RIGHT, CHANNEL_STOP);
	pi = (int16*)pSound->GetData();
	for (i = 0; i < 4800; i++)
	{
		pi[i * 2] = 2000;
		pi[i * 2 + 1] = 4000;
	}
	pShot = OTMalloc<CSoundDefinition>("Shot", pSound);
	pShot->GetSettings()->fVolumeVariation = 0.0;
	sPosition = At(-50.0f, 0.0f, 0.0f);
	cTest.mpPlayer->PlayAt(pShot, &sPosition);
	cTest.Tick(16);
	AssertInt(4243, cTest.Left(0));
	AssertInt(0, cTest.Right(0));

	pSound = NULL;
	pShot = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPositions(void)
{
	BeginTests();
	ObjectsInit();

	TestSoundPositionsSweep();
	TestSoundPositionsRange();
	TestSoundPositionsNearest();
	TestSoundPositionsMerge();
	TestSoundPositionsStereo();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

