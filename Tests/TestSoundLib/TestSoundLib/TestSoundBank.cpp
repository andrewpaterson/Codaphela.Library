#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "StandardLib/Objects.h"
#include "SoundLib/SoundBank.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A sound has the usual settings but for those its tag gives.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundBankRead(void)
{
	Ptr<CSoundBank>			pBank;
	Ptr<CSoundDefinition>	pKnock;
	Ptr<CSoundDefinition>	pEngine;
	SSoundSettings			sUsual;
	SSoundSettings*			psSettings;

	sUsual.Init();
	pBank = OTMalloc<CSoundBank>();
	AssertTrue(pBank->Read("Input" _FS_ "Sounds.xml"));
	AssertSize(2, pBank->NumDefinitions());

	pKnock = pBank->Find("Knock");
	AssertTrue(pKnock.IsNotNull());
	AssertTrue(pBank->GetDefinition(0) == pKnock);
	AssertString("Knock", pKnock->GetName());
	AssertSize(1, pKnock->NumSounds());
	AssertLSize(100, pKnock->GetSound(0)->GetNumFrames());
	psSettings = pKnock->GetSettings();
	AssertDouble(sUsual.fVolume, psSettings->fVolume, 6);
	AssertDouble(sUsual.fVolumeVariation, psSettings->fVolumeVariation, 6);
	AssertDouble(sUsual.fPitchVariation, psSettings->fPitchVariation, 6);
	AssertInt(SK_Effects, psSettings->eKind);
	AssertInt(0, psSettings->iPriority);
	AssertSize(sUsual.uiLimit, psSettings->uiLimit);
	AssertInt(SGW_Oldest, psSettings->eGivesWay);
	AssertInt(30, psSettings->uiGapMs);
	AssertFalse(psSettings->bLoop);
	AssertDouble(1.0, psSettings->fMusic, 6);
	AssertDouble(0.0, psSettings->fRange, 6);

	pEngine = pBank->Find("Engine");
	AssertSize(2, pEngine->NumSounds());
	AssertLSize(200, pEngine->GetSound(1)->GetNumFrames());
	psSettings = pEngine->GetSettings();
	AssertDouble(0.5, psSettings->fVolume, 6);
	AssertDouble(0.0, psSettings->fVolumeVariation, 6);
	AssertDouble(1.5, psSettings->fPitch, 6);
	AssertDouble(0.25, psSettings->fPitchVariation, 6);
	AssertInt(SK_Ambience, psSettings->eKind);
	AssertInt(-2, psSettings->iPriority);
	AssertSize(0, psSettings->uiLimit);
	AssertInt(SGW_Quietest, psSettings->eGivesWay);
	AssertInt(0, psSettings->uiGapMs);
	AssertTrue(psSettings->bLoop);
	AssertDouble(0.25, psSettings->fMusic, 6);
	AssertDouble(200.0, psSettings->fRange, 6);
	AssertDouble(30.0, psSettings->fNear, 6);

	AssertTrue(pBank->Find("Bell").IsNull());
	AssertFalse(pBank->Add(OTMalloc<CSoundDefinition>("Knock")));
	AssertTrue(pBank->Add(OTMalloc<CSoundDefinition>("Bell")));
	AssertTrue(pBank->Find("Bell") == pBank->GetDefinition(2));

	AssertSize(2, pBank->NumSongs());
	AssertTrue(pBank->FindSong("Theme") == pBank->GetSong(0));
	AssertString("Theme", pBank->GetSong(0)->GetName());
	AssertDouble(1.0, pBank->GetSong(0)->GetVolume(), 6);
	AssertTrue(pBank->GetSong(0)->IsLoop());
	AssertTrue(pBank->GetSong(0)->MakeVoice(48000)->IsXM());
	AssertDouble(0.5, pBank->GetSong(1)->GetVolume(), 6);
	AssertFalse(pBank->GetSong(1)->IsLoop());
	AssertFalse(pBank->GetSong(1)->MakeVoice(48000)->IsXM());
	AssertDouble(0.5, pBank->GetSong(1)->MakeVoice(48000)->GetVolume(), 6);
	AssertTrue(pBank->FindSong("Knock").IsNull());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundBankBadFile(const char* szName)
{
	Ptr<CSoundBank>		pBank;
	CChars				szFile;
	CFileUtil			cFileUtil;

	szFile.Init("Input" _FS_ "Bad");
	cFileUtil.AppendToPath(&szFile, szName);
	AssertTrue(cFileUtil.Exists(szFile.Text()));
	pBank = OTMalloc<CSoundBank>();
	AssertFalse(pBank->Read(szFile.Text()));
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of these has one thing wrong with it.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundBankBad(void)
{
	Ptr<CSoundBank>		pBank;

	TestSoundBankBadFile("NoWave.xml");
	TestSoundBankBadFile("NoName.xml");
	TestSoundBankBadFile("MissingWave.xml");
	TestSoundBankBadFile("Attribute.xml");
	TestSoundBankBadFile("Number.xml");
	TestSoundBankBadFile("Range.xml");
	TestSoundBankBadFile("Whole.xml");
	TestSoundBankBadFile("Word.xml");
	TestSoundBankBadFile("Bool.xml");
	TestSoundBankBadFile("Twice.xml");
	TestSoundBankBadFile("Tag.xml");
	TestSoundBankBadFile("Root.xml");
	TestSoundBankBadFile("MissingSong.xml");
	TestSoundBankBadFile("SongKind.xml");
	TestSoundBankBadFile("SongTwice.xml");
	TestSoundBankBadFile("SongAttribute.xml");

	pBank = OTMalloc<CSoundBank>();
	AssertFalse(pBank->Read("Input" _FS_ "Missing.xml"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundBank(void)
{
	BeginTests();
	ObjectsInit();

	TestSoundBankRead();
	TestSoundBankBad();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

