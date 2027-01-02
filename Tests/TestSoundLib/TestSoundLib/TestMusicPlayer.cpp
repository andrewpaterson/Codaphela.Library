#include <math.h>
#include "StandardLib/Objects.h"
#include "SoundLib/MusicPlayer.h"
#include "SoundLib/SoundBank.h"
#include "SoundLib/SoundFade.h"
#include "TestLib/Assert.h"
#include "TestPlayer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundFade(void)
{
	CSoundFade	cFade;

	cFade.Init(1.0);
	AssertFalse(cFade.IsFading());
	AssertFalse(cFade.Update(1.0));
	cFade.SetTarget(0.0, 2.0);
	AssertTrue(cFade.Update(0.5));
	AssertDouble(0.75, cFade.GetValue(), 6);
	cFade.SetTarget(1.0, 1.0);
	AssertTrue(cFade.Update(0.5));
	AssertDouble(0.875, cFade.GetValue(), 6);
	AssertTrue(cFade.Update(5.0));
	AssertTrue(cFade.GetValue() == 1.0);
	AssertFalse(cFade.IsFading());
	cFade.SetTarget(0.5, 0.0);
	AssertTrue(cFade.GetValue() == 0.5);
	AssertFalse(cFade.IsFading());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 MusicPower(CMusicPlayer* pcMusic)
{
	float64		fNew;
	float64		fOld;

	fNew = pcMusic->GetVoice()->GetFade();
	fOld = pcMusic->GetFadingVoice()->GetFade();
	return fNew * fNew + fOld * fOld;
}


//////////////////////////////////////////////////////////////////////////
//
// A cross-fade's power is the same all the way, and the old song goes when
// it ends.
//
//////////////////////////////////////////////////////////////////////////
void TestMusicPlayerCrossFade(void)
{
	CTestPlayer			cTest;
	Ptr<CSoundBank>		pBank;
	Ptr<CMusicPlayer>	pMusic;
	float64				fLeast;
	float64				fMost;
	int					i;

	cTest.Init();
	pBank = OTMalloc<CSoundBank>();
	AssertTrue(pBank->Read("Input" _FS_ "Sounds.xml"));
	pMusic = cTest.mpPlayer->GetMusic();
	AssertTrue(pMusic->IsQuiet());

	pMusic->Play(pBank->FindSong("Theme"), 0.0);
	AssertFalse(pMusic->IsQuiet());
	AssertFalse(pMusic->IsFading());
	AssertTrue(pMusic->GetSong() == pBank->FindSong("Theme"));
	AssertDouble(1.0, pMusic->GetVoice()->GetFade(), 6);
	AssertTrue(pMusic->GetVoice()->GetGroup() == cTest.mpPlayer->GetGroup(SK_Music));
	cTest.Tick(200);
	AssertTrue(cTest.Peak() > 1000);

	pMusic->Play(pBank->FindSong("Ending"), 1.0);
	AssertTrue(pMusic->IsFading());
	AssertDouble(0.0, pMusic->GetVoice()->GetFade(), 6);
	AssertDouble(1.0, pMusic->GetFadingVoice()->GetFade(), 6);
	AssertDouble(0.5, pMusic->GetVoice()->GetVolume(), 6);
	fLeast = 10.0;
	fMost = 0.0;
	for (i = 0; i < 9; i++)
	{
		cTest.Tick(100);
		fLeast = fmin(fLeast, MusicPower(&pMusic));
		fMost = fmax(fMost, MusicPower(&pMusic));
		if (i == 4)
		{
			AssertDouble(0.707106, pMusic->GetVoice()->GetFade(), 5);
		}
	}
	AssertDouble(1.0, fLeast, 6);
	AssertDouble(1.0, fMost, 6);
	AssertSize(2, cTest.mpMixer->NumVoices());
	cTest.Tick(110);
	AssertFalse(pMusic->IsFading());
	AssertTrue(pMusic->GetFadingVoice().IsNull());
	AssertDouble(1.0, pMusic->GetVoice()->GetFade(), 6);
	cTest.Tick(100);
	AssertSize(1, cTest.mpMixer->NumVoices());

	pMusic = NULL;
	pBank = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A song asked for during a fade waits for it, and only the last does.
// With no mixer the fades take their time and end.
//
//////////////////////////////////////////////////////////////////////////
void TestMusicPlayerWaits(void)
{
	Ptr<CSoundPlayer>	pPlayer;
	Ptr<CSoundBank>		pBank;
	Ptr<CMusicPlayer>	pMusic;
	int					i;

	pBank = OTMalloc<CSoundBank>();
	AssertTrue(pBank->Read("Input" _FS_ "Sounds.xml"));
	pPlayer = OTMalloc<CSoundPlayer>(Ptr<CSoundMixer>());
	pMusic = pPlayer->GetMusic();

	pMusic->Play(pBank->FindSong("Theme"), 1.0);
	pPlayer->Update(0.5);
	pMusic->Play(pBank->FindSong("Theme"), 1.0);
	pMusic->Play(pBank->FindSong("Ending"), 2.0);
	AssertTrue(pMusic->GetSong() == pBank->FindSong("Theme"));
	AssertTrue(pMusic->GetFadingVoice().IsNull());
	pPlayer->Update(0.6);
	AssertTrue(pMusic->GetSong() == pBank->FindSong("Ending"));
	AssertTrue(pMusic->IsFading());
	AssertTrue(pMusic->GetFadingVoice().IsNotNull());

	pMusic->Stop(1.0);
	pPlayer->Update(1.9);
	AssertTrue(pMusic->GetSong() == pBank->FindSong("Ending"));
	pPlayer->Update(0.2);
	AssertTrue(pMusic->GetSong().IsNull());
	AssertFalse(pMusic->IsQuiet());
	pPlayer->Update(0.9);
	AssertFalse(pMusic->IsQuiet());
	pPlayer->Update(0.2);
	AssertTrue(pMusic->IsQuiet());

	//A song that's played once ends by itself.
	pMusic->Play(pBank->FindSong("Ending"), 0.0);
	AssertFalse(pMusic->IsQuiet());
	for (i = 0; (i < 600) && !pMusic->IsQuiet(); i++)
	{
		pPlayer->Update(0.1);
	}
	AssertTrue(pMusic->IsQuiet());
	AssertTrue(pMusic->GetSong().IsNull());
	AssertTrue(i > 5);
}


//////////////////////////////////////////////////////////////////////////
//
// The music goes down while a sound that lowers it is heard, and back up
// after, apart from its group's own fade and volume.
//
//////////////////////////////////////////////////////////////////////////
void TestMusicPlayerLowered(void)
{
	CTestPlayer				cTest;
	Ptr<CSoundDefinition>	pBlast;
	Ptr<CSoundGroup>		pGroup;
	Ptr<CSoundGroup>		pLowered;

	cTest.Init();
	pBlast = MakeTestDefinition("Blast", 4096, 9600);
	pBlast->GetSettings()->fMusic = 0.25;
	pGroup = cTest.mpPlayer->GetGroup(SK_Music);
	pLowered = pGroup->GetParent();
	AssertTrue(pLowered->GetParent() == cTest.mpPlayer->GetMaster());

	cTest.Tick(20);
	AssertDouble(1.0, pLowered->GetFade(), 6);
	cTest.mpPlayer->Play(pBlast);
	cTest.Tick(50);
	AssertDouble(0.625, pLowered->GetFade(), 6);
	cTest.Tick(60);
	AssertDouble(0.25, pLowered->GetFade(), 6);
	AssertDouble(1.0, pGroup->GetFade(), 6);
	cTest.Tick(100);
	AssertDouble(0.25, pLowered->GetFade(), 6);
	cTest.Tick(250);
	AssertDouble(0.625, pLowered->GetFade(), 6);
	cTest.Tick(260);
	AssertDouble(1.0, pLowered->GetFade(), 6);

	pGroup = NULL;
	pLowered = NULL;
	pBlast = NULL;
	cTest.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundPlayerFades(void)
{
	Ptr<CSoundPlayer>	pPlayer;

	pPlayer = OTMalloc<CSoundPlayer>(Ptr<CSoundMixer>());
	pPlayer->FadeMaster(0.0, 1.0);
	pPlayer->FadeGroup(SK_Ambience, 0.5, 2.0);
	pPlayer->FadeGroup(SK_Interface, 0.5, 0.0);
	AssertDouble(0.5, pPlayer->GetGroup(SK_Interface)->GetFade(), 6);
	pPlayer->Update(0.5);
	AssertDouble(0.5, pPlayer->GetMaster()->GetFade(), 6);
	AssertDouble(0.875, pPlayer->GetGroup(SK_Ambience)->GetFade(), 6);
	AssertDouble(1.0, pPlayer->GetGroup(SK_Effects)->GetFade(), 6);
	pPlayer->Update(2.0);
	AssertDouble(0.0, pPlayer->GetMaster()->GetFade(), 6);
	AssertDouble(0.5, pPlayer->GetGroup(SK_Ambience)->GetFade(), 6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMusicPlayer(void)
{
	BeginTests();
	ObjectsInit();

	TestSoundFade();
	TestMusicPlayerCrossFade();
	TestMusicPlayerWaits();
	TestMusicPlayerLowered();
	TestSoundPlayerFades();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

