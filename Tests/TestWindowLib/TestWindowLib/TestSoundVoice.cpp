#include <math.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Sound.h"
#include "WindowLib/SoundCelVoice.h"
#include "WindowLib/SoundGlide.h"
#include "WindowLib/SoundLimiter.h"
#include "WindowLib/SoundMixer.h"
#include "WinRefLib/WinRefSoundFactory.h"
#include "WinRefLib/WinRefSoundMixer.h"
#include "TestLib/Assert.h"


#define TEST_SOUND_VOICE_RATE		48000
#define TEST_SOUND_VOICE_GLIDE		240		//SOUND_VOICE_GLIDE_MS at that rate.
#define TEST_SOUND_VOICE_LEVEL		8192
#define TEST_SOUND_VOICE_FRAMES		100


//A mixer over the reference output, and what it has written since the last block.
class CTestVoiceMixer
{
public:
	Ptr<CSoundMixer>	mpMixer;
	CWinRefSoundMixer*	mpcOutput;
	lsize				muiFirst;		//The last block's first frame.

	void	Init(Ptr<CWinRefSoundFactory> pSoundFactory);
	void	Kill(void);
	void	Mix(lsize uiFrames);
	int		Left(lsize uiFrame);
	int		Right(lsize uiFrame);
	int		LargestStep(lsize uiFrames);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestVoiceMixer::Init(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	mpMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)TEST_SOUND_VOICE_RATE);
	mpcOutput = (CWinRefSoundMixer*)mpMixer->GetNativeMixer();
	muiFirst = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestVoiceMixer::Kill(void)
{
	ORoot()->Remove(mpMixer);
	mpMixer = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestVoiceMixer::Mix(lsize uiFrames)
{
	muiFirst = mpcOutput->NumWrittenFrames();
	mpMixer->Mix(uiFrames);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CTestVoiceMixer::Left(lsize uiFrame) { return mpcOutput->GetLeft(muiFirst + uiFrame); }
int CTestVoiceMixer::Right(lsize uiFrame) { return mpcOutput->GetRight(muiFirst + uiFrame); }


//////////////////////////////////////////////////////////////////////////
//
// The most either side moves from one frame to the next over the block, and
// into it from the block before.
//
//////////////////////////////////////////////////////////////////////////
int CTestVoiceMixer::LargestStep(lsize uiFrames)
{
	lsize	i;
	int		iStep;
	int		iLargest;

	iLargest = 0;
	for (i = (muiFirst > 0) ? 0 : 1; i < uiFrames; i++)
	{
		iStep = abs(Left(i) - Left(i - 1));
		iLargest = (iStep > iLargest) ? iStep : iLargest;
		iStep = abs(Right(i) - Right(i - 1));
		iLargest = (iStep > iLargest) ? iStep : iLargest;
	}
	return iLargest;
}


//////////////////////////////////////////////////////////////////////////
//
// A sound at one level on each side, so what's heard is the gain.  Mono if
// the right is the left.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSoundCelVoice> MakeLevelVoice(int16 iLeft, int16 iRight, bool bLoop)
{
	Ptr<CSound>	pSound;
	int16*		pi;
	lsize		i;
	size		uiChannels;

	if (iLeft == iRight)
	{
		pSound = OTMalloc<CSound>(TEST_SOUND_VOICE_RATE, (lsize)TEST_SOUND_VOICE_FRAMES, PT_int16, SOUND_MONO, CHANNEL_STOP);
	}
	else
	{
		pSound = OTMalloc<CSound>(TEST_SOUND_VOICE_RATE, (lsize)TEST_SOUND_VOICE_FRAMES, PT_int16, SOUND_LEFT, SOUND_RIGHT, CHANNEL_STOP);
	}
	uiChannels = pSound->NumChannels();
	pi = (int16*)pSound->GetData();
	for (i = 0; i < TEST_SOUND_VOICE_FRAMES; i++)
	{
		pi[i * uiChannels] = iLeft;
		pi[i * uiChannels + uiChannels - 1] = iRight;
	}
	return OTMalloc<CSoundCelVoice>(pSound, bLoop ? (lsize)0 : (lsize)SOUND_CEL_NO_LOOP);
}


//////////////////////////////////////////////////////////////////////////
//
// A sound whose frames count up, so what's heard says where in it it is.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSoundCelVoice> MakeCountingVoice(lsize uiFrames)
{
	Ptr<CSound>	pSound;
	int16*		pi;
	lsize		i;

	pSound = OTMalloc<CSound>(TEST_SOUND_VOICE_RATE, uiFrames, PT_int16, SOUND_MONO, CHANNEL_STOP);
	pi = (int16*)pSound->GetData();
	for (i = 0; i < uiFrames; i++)
	{
		pi[i] = (int16)i;
	}
	return OTMalloc<CSoundCelVoice>(pSound, (lsize)SOUND_CEL_NO_LOOP);
}


//////////////////////////////////////////////////////////////////////////
//
// A glide gets exactly to its target, over as many frames as it's given
// however they're split, and a target it already has doesn't start it again.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundGlide(void)
{
	CSoundGlide		cGlide;
	float64			afSamples[8];
	float64			afMix[8];
	int				i;

	for (i = 0; i < 8; i++)
	{
		afSamples[i] = 1.0;
		afMix[i] = 10.0;
	}

	cGlide.Init(1.0);
	cGlide.Multiply(afSamples, 8);
	AssertDouble(1.0, afSamples[7], 6);
	AssertDouble(1.0, cGlide.GetValue(), 6);

	cGlide.SetTarget(0.0, 4);
	AssertLSize(4, cGlide.NumFrames());
	cGlide.Multiply(afSamples, 2);
	AssertDouble(1.0, afSamples[0], 6);
	AssertDouble(0.75, afSamples[1], 6);
	AssertDouble(0.5, cGlide.GetValue(), 6);

	cGlide.SetTarget(0.0, 100);
	AssertLSize(2, cGlide.NumFrames());
	cGlide.Multiply(&afSamples[2], 6);
	AssertDouble(0.5, afSamples[2], 6);
	AssertDouble(0.25, afSamples[3], 6);
	AssertTrue(afSamples[4] == 0.0);
	AssertTrue(afSamples[7] == 0.0);
	AssertTrue(cGlide.GetValue() == 0.0);

	afSamples[0] = 2.0;
	afSamples[1] = 2.0;
	afSamples[2] = 2.0;
	cGlide.SetTarget(1.0, 2);
	cGlide.Add(afMix, afSamples, 3);
	AssertDouble(10.0, afMix[0], 6);
	AssertDouble(11.0, afMix[1], 6);
	AssertDouble(12.0, afMix[2], 6);

	cGlide.SetTarget(0.25, 0);
	AssertTrue(cGlide.GetValue() == 0.25);
	AssertLSize(0, cGlide.NumFrames());
}


//////////////////////////////////////////////////////////////////////////
//
// A limiter turns both sides down together at the frame that's too loud,
// holds, and comes back up to change nothing again.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundLimiter(void)
{
	CSoundLimiter	cLimiter;
	float64			afLeft[100];
	float64			afRight[100];
	int				i;
	int				iBlock;
	float64			fLast;
	bool			bRising;

	cLimiter.Init();
	for (i = 0; i < 100; i++)
	{
		afLeft[i] = (i % 2 == 0) ? 1.0 : -1.0;
		afRight[i] = 0.1;
	}
	cLimiter.Limit(afLeft, afRight, 100, 1000);
	AssertTrue(afLeft[0] == 1.0);
	AssertTrue(afLeft[99] == -1.0);
	AssertTrue(afRight[99] == 0.1);
	AssertTrue(cLimiter.GetGain() == 1.0);

	//At 1,000 frames a second it holds for 10 and comes up by 1/250 each.
	for (i = 0; i < 100; i++)
	{
		afLeft[i] = 0.5;
		afRight[i] = -0.25;
	}
	afRight[10] = -2.0;
	cLimiter.Limit(afLeft, afRight, 100, 1000);
	AssertTrue(afLeft[9] == 0.5);
	AssertDouble(-1.0, afRight[10], 6);
	AssertDouble(0.25, afLeft[10], 6);
	AssertDouble(0.25, afLeft[20], 6);
	AssertDouble(-0.125, afRight[20], 6);
	AssertDouble(0.5 * 0.504, afLeft[21], 6);

	fLast = afLeft[99];
	bRising = true;
	for (iBlock = 0; iBlock < 3; iBlock++)
	{
		for (i = 0; i < 100; i++)
		{
			afLeft[i] = 0.5;
			afRight[i] = -0.25;
		}
		cLimiter.Limit(afLeft, afRight, 100, 1000);
		bRising = bRising && (afLeft[0] >= fLast);
		fLast = afLeft[99];
	}
	AssertTrue(bRising);
	AssertTrue(fLast == 0.5);
	AssertTrue(cLimiter.GetGain() == 1.0);
}


//////////////////////////////////////////////////////////////////////////
//
// Two voices that together pass full scale are turned down together, not
// cut off: the one heard after it is as loud as it was against the other.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoiceLimited(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pLeft;
	Ptr<CSoundCelVoice>		pBoth;

	cMixer.Init(pSoundFactory);
	pBoth = MakeLevelVoice(24576, 24576, true);
	pLeft = MakeLevelVoice(24576, 0, true);
	cMixer.mpMixer->AddVoice(pBoth);
	cMixer.mpMixer->AddVoice(pLeft);
	cMixer.Mix(100);
	AssertInt(32767, cMixer.Left(0));
	AssertInt(16384, cMixer.Right(0));
	AssertInt(16384, cMixer.Right(99));

	pLeft = NULL;
	pBoth = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A voice starts at its volume; a change glides there over the block, or
// over SOUND_VOICE_GLIDE_MS if that's longer, and its three gains multiply.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoiceVolume(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pVoice;

	cMixer.Init(pSoundFactory);
	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	pVoice->SetVolume(0.5);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(480);
	AssertInt(4096, cMixer.Left(0));
	AssertInt(4096, cMixer.Right(479));

	pVoice->SetVolume(1.0);
	cMixer.Mix(480);
	AssertInt(4096, cMixer.Left(0));
	AssertInt(6144, cMixer.Left(240));
	AssertTrue(cMixer.LargestStep(480) <= 10);
	cMixer.Mix(10);
	AssertInt(8192, cMixer.Left(0));

	//A short block doesn't make it quicker than 5ms.
	pVoice->SetVolume(0.0);
	cMixer.Mix(TEST_SOUND_VOICE_GLIDE / 2);
	AssertInt(8192, cMixer.Left(0));
	cMixer.Mix(TEST_SOUND_VOICE_GLIDE / 2);
	AssertInt(4096, cMixer.Left(0));
	AssertTrue(cMixer.LargestStep(TEST_SOUND_VOICE_GLIDE / 2) <= 36);
	cMixer.Mix(10);
	AssertInt(0, cMixer.Left(0));
	AssertFalse(pVoice->IsFinished());

	pVoice->SetVolume(1.0);
	pVoice->SetDistance(0.5);
	pVoice->SetFade(0.25);
	cMixer.Mix(480);
	cMixer.Mix(10);
	AssertInt(1024, cMixer.Left(0));
	AssertDouble(1.0, pVoice->GetVolume(), 6);
	AssertDouble(0.5, pVoice->GetDistance(), 6);
	AssertDouble(0.25, pVoice->GetFade(), 6);

	//The mixer's own volume glides too.
	cMixer.mpMixer->SetVolume(0.5);
	cMixer.Mix(480);
	AssertInt(1024, cMixer.Left(0));
	AssertTrue(cMixer.LargestStep(480) <= 3);
	cMixer.Mix(10);
	AssertInt(512, cMixer.Right(0));

	pVoice = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mono sound's power is the same all the way across, twice its level
// squared, and it gets there without a jump.  A stereo sound's pan is a
// balance, unless it's made mono.  The blocks are short as what's written
// has to stay under the 64KB an array can be on the W65C816.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoicePan(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pVoice;
	float64					fLeft;
	float64					fRight;
	float64					fPower;
	float64					fLeast;
	float64					fMost;
	int						iStep;
	int						i;

	cMixer.Init(pSoundFactory);
	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	pVoice->SetPan(-1.0);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(480);
	AssertInt(11585, cMixer.Left(0));
	AssertInt(0, cMixer.Right(0));

	fLeast = 10.0;
	fMost = 0.0;
	iStep = 0;
	for (i = 1; i <= 40; i++)
	{
		pVoice->SetPan((float64)i / 20.0 - 1.0);
		cMixer.Mix(240);
		iStep = (cMixer.LargestStep(240) > iStep) ? cMixer.LargestStep(240) : iStep;
		fLeft = (float64)cMixer.Left(120) / TEST_SOUND_VOICE_LEVEL;
		fRight = (float64)cMixer.Right(120) / TEST_SOUND_VOICE_LEVEL;
		fPower = fLeft * fLeft + fRight * fRight;
		fLeast = (fPower < fLeast) ? fPower : fLeast;
		fMost = (fPower > fMost) ? fPower : fMost;
	}
	AssertTrue(fLeast > 1.99);
	AssertTrue(fMost < 2.01);
	AssertTrue(iStep <= 2);
	cMixer.Mix(10);
	AssertInt(0, cMixer.Left(0));
	AssertInt(11585, cMixer.Right(0));

	pVoice->SetPan(0.0);
	cMixer.Mix(480);
	cMixer.Mix(10);
	AssertInt(8192, cMixer.Left(0));
	AssertInt(8192, cMixer.Right(0));
	pVoice->SetPan(-3.0);
	AssertDouble(-1.0, pVoice->GetPan(), 6);
	cMixer.mpMixer->RemoveAllVoices();

	pVoice = MakeLevelVoice(4000, 2000, true);
	pVoice->SetPan(0.5);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(480);
	AssertInt(2000, cMixer.Left(0));
	AssertInt(2000, cMixer.Right(0));
	pVoice->SetPan(-1.0);
	cMixer.Mix(480);
	cMixer.Mix(10);
	AssertInt(4000, cMixer.Left(0));
	AssertInt(0, cMixer.Right(0));
	cMixer.mpMixer->RemoveAllVoices();

	pVoice = MakeLevelVoice(4000, 2000, true);
	pVoice->SetMono(true);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(10);
	AssertInt(3000, cMixer.Left(0));
	AssertInt(3000, cMixer.Right(0));

	pVoice = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// At twice the pitch every other frame is heard and it's over in half the
// time; changed, it goes on from where it was.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoicePitch(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pVoice;

	cMixer.Init(pSoundFactory);
	pVoice = MakeCountingVoice(1000);
	pVoice->SetPitch(2.0);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(100);
	AssertInt(0, cMixer.Left(0));
	AssertInt(2, cMixer.Left(1));
	AssertInt(198, cMixer.Left(99));
	pVoice->SetPitch(0.5);
	cMixer.Mix(200);
	AssertInt(200, cMixer.Left(0));
	AssertInt(201, cMixer.Left(2));
	AssertInt(299, cMixer.Left(198));
	pVoice->SetPitch(2.0);
	cMixer.Mix(349);
	AssertFalse(pVoice->IsFinished());
	cMixer.Mix(10);
	AssertInt(998, cMixer.Left(0));
	AssertInt(0, cMixer.Left(1));
	AssertTrue(pVoice->IsFinished());
	pVoice->SetPitch(0.0);
	AssertDouble(SOUND_VOICE_MIN_PITCH, pVoice->GetPitch(), 6);

	pVoice = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Paused, a voice goes quiet over SOUND_VOICE_GLIDE_MS and stays where it
// got to; going on, it comes back up from there.  One that's paused before
// it's heard starts from its start, at its volume.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoicePause(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pVoice;

	cMixer.Init(pSoundFactory);
	pVoice = MakeCountingVoice(5000);
	pVoice->SetPaused(true);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(100);
	AssertInt(0, cMixer.Left(99));
	AssertDouble(0.0, pVoice->GetPosition(), 6);
	pVoice->SetPaused(false);
	cMixer.Mix(1000);
	AssertInt(999, cMixer.Left(999));

	pVoice->SetPaused(true);
	cMixer.Mix(100);
	AssertInt(1000, cMixer.Left(0));
	AssertDouble(1100.0, pVoice->GetPosition(), 6);
	cMixer.Mix(480);
	AssertInt(0, cMixer.Left(TEST_SOUND_VOICE_GLIDE - 100));
	AssertDouble(1000.0 + TEST_SOUND_VOICE_GLIDE, pVoice->GetPosition(), 6);
	cMixer.Mix(480);
	AssertInt(0, cMixer.Left(0));
	AssertDouble(1000.0 + TEST_SOUND_VOICE_GLIDE, pVoice->GetPosition(), 6);
	AssertSize(1, cMixer.mpMixer->NumVoices());

	pVoice->SetPaused(false);
	cMixer.Mix(480);
	AssertInt(0, cMixer.Left(0));
	AssertTrue(cMixer.LargestStep(480) <= 6);
	cMixer.Mix(10);
	AssertInt(1000 + TEST_SOUND_VOICE_GLIDE + 480, cMixer.Left(0));

	pVoice = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A fade out goes straight down over the time it's given, whatever the
// blocks are, and then the voice has finished.  One that hasn't been heard,
// or is paused, finishes at once.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoiceFadeOut(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pVoice;

	cMixer.Init(pSoundFactory);
	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(100);
	pVoice->FadeOut(10);
	AssertTrue(pVoice->IsFadingOut());
	cMixer.Mix(300);
	AssertInt(8192, cMixer.Left(0));
	AssertInt(4096, cMixer.Left(240));
	AssertFalse(pVoice->IsFinished());
	pVoice->FadeOut(1000);  //It's already on its way.
	cMixer.Mix(300);
	AssertInt(3072, cMixer.Left(0));
	AssertInt(0, cMixer.Left(180));
	AssertTrue(cMixer.LargestStep(300) <= 18);
	AssertTrue(pVoice->IsFinished());
	AssertSize(0, cMixer.mpMixer->NumVoices());

	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	cMixer.mpMixer->AddVoice(pVoice);
	pVoice->FadeOut(10);
	cMixer.Mix(10);
	AssertInt(0, cMixer.Left(0));
	AssertTrue(pVoice->IsFinished());

	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(10);
	pVoice->SetPaused(true);
	cMixer.Mix(480);
	pVoice->FadeOut(1000);
	cMixer.Mix(10);
	AssertInt(0, cMixer.Left(0));
	AssertTrue(pVoice->IsFinished());

	pVoice = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A group's gain multiplies its voices' own and glides; paused, its voices
// hold where they are and the others go on.  A voice that starts in a
// group that's turned down starts at its gain.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoiceGroup(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundGroup>		pMaster;
	Ptr<CSoundGroup>		pEffects;
	Ptr<CSoundCelVoice>		pVoice;
	Ptr<CSoundCelVoice>		pCounting;
	Ptr<CSoundCelVoice>		pOther;

	cMixer.Init(pSoundFactory);
	pEffects = OTMalloc<CSoundGroup>("Effects");
	AssertString("Effects", pEffects->GetName());
	pEffects->SetVolume(0.5);
	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	pVoice->SetVolume(0.5);
	pVoice->SetGroup(pEffects);
	AssertTrue(pVoice->GetGroup() == pEffects);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(480);
	AssertInt(2048, cMixer.Left(0));
	AssertInt(2048, cMixer.Left(479));

	pEffects->SetVolume(1.0);
	pEffects->SetFade(0.25);
	cMixer.Mix(480);
	AssertInt(2048, cMixer.Left(0));
	AssertTrue(cMixer.LargestStep(480) <= 3);
	cMixer.Mix(10);
	AssertInt(1024, cMixer.Left(0));
	pEffects->SetFade(1.0);

	pCounting = MakeCountingVoice(5000);
	pCounting->SetGroup(pEffects);
	pOther = MakeCountingVoice(5000);
	cMixer.mpMixer->AddVoice(pCounting);
	cMixer.mpMixer->AddVoice(pOther);
	cMixer.Mix(480);
	pEffects->SetPaused(true);
	AssertFalse(pCounting->IsPaused());
	cMixer.Mix(480);
	cMixer.Mix(480);
	AssertDouble(480.0 + TEST_SOUND_VOICE_GLIDE, pCounting->GetPosition(), 6);
	AssertDouble(1440.0, pOther->GetPosition(), 6);
	AssertInt(960, cMixer.Left(0));
	pEffects->SetPaused(false);
	cMixer.Mix(480);
	AssertDouble(960.0 + TEST_SOUND_VOICE_GLIDE, pCounting->GetPosition(), 6);
	cMixer.mpMixer->RemoveAllVoices();

	//A group in another has what's done to that as well.
	pMaster = OTMalloc<CSoundGroup>("Master");
	pEffects = OTMalloc<CSoundGroup>("Effects", pMaster);
	AssertTrue(pEffects->GetParent() == pMaster);
	pMaster->SetVolume(0.5);
	pEffects->SetVolume(0.5);
	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	pVoice->SetGroup(pEffects);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(480);
	AssertInt(2048, cMixer.Left(0));
	pMaster->SetPaused(true);
	AssertFalse(pEffects->IsPaused());
	cMixer.Mix(480);
	cMixer.Mix(10);
	AssertInt(0, cMixer.Left(0));

	pMaster = NULL;
	pEffects = NULL;
	pVoice = NULL;
	pCounting = NULL;
	pOther = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A voice with no gain goes on without being mixed: it's where it should
// be when it's heard again, round its loop, and ends when it would.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoiceSilent(Ptr<CWinRefSoundFactory> pSoundFactory)
{
	CTestVoiceMixer			cMixer;
	Ptr<CSoundCelVoice>		pVoice;
	Ptr<CSoundCelVoice>		pLoop;

	cMixer.Init(pSoundFactory);
	pVoice = MakeCountingVoice(5000);
	pVoice->SetDistance(0.0);
	pLoop = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, true);
	pLoop->SetVolume(0.0);
	pLoop->SetPitch(0.5);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.mpMixer->AddVoice(pLoop);
	cMixer.Mix(1000);
	AssertInt(0, cMixer.Left(999));
	AssertDouble(1000.0, pVoice->GetPosition(), 6);
	AssertDouble(0.0, pLoop->GetPosition(), 6);
	cMixer.Mix(50);
	AssertDouble(25.0, pLoop->GetPosition(), 6);

	pVoice->SetDistance(1.0);
	cMixer.Mix(480);
	AssertInt(0, cMixer.Left(0));
	cMixer.Mix(10);
	AssertInt(1530, cMixer.Left(0));
	pVoice->SetDistance(0.0);
	cMixer.Mix(480);
	cMixer.Mix(2970);
	AssertFalse(pVoice->IsFinished());
	cMixer.Mix(20);
	AssertTrue(pVoice->IsFinished());
	pLoop->FadeOut(1000);
	cMixer.Mix(10);
	AssertTrue(pLoop->IsFinished());

	pVoice = NULL;
	pLoop = NULL;
	cMixer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With no output on the host voices still play, unheard, and finish.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoiceNoOutput(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	CTestVoiceMixer				cMixer;
	Ptr<CSoundCelVoice>			pVoice;

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator, false);
	cMixer.Init(pSoundFactory);
	AssertFalse(cMixer.mpMixer->IsOpen());
	pVoice = MakeLevelVoice(TEST_SOUND_VOICE_LEVEL, TEST_SOUND_VOICE_LEVEL, false);
	cMixer.mpMixer->AddVoice(pVoice);
	cMixer.Mix(TEST_SOUND_VOICE_FRAMES - 10);
	AssertDouble(TEST_SOUND_VOICE_FRAMES - 10, pVoice->GetPosition(), 6);
	AssertFalse(pVoice->IsFinished());
	cMixer.Mix(20);
	AssertTrue(pVoice->IsFinished());
	AssertSize(0, cMixer.mpMixer->NumVoices());
	AssertLong(TEST_SOUND_VOICE_FRAMES + 10, cMixer.mpMixer->NumFramesMixed());
	AssertLSize(0, cMixer.mpcOutput->NumWrittenFrames());

	pVoice = NULL;
	cMixer.Kill();
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundVoice(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;

	BeginTests();
	ObjectsInit();

	TestSoundGlide();
	TestSoundLimiter();
	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	TestSoundVoiceVolume(pSoundFactory);
	TestSoundVoicePan(pSoundFactory);
	TestSoundVoicePitch(pSoundFactory);
	TestSoundVoicePause(pSoundFactory);
	TestSoundVoiceFadeOut(pSoundFactory);
	TestSoundVoiceGroup(pSoundFactory);
	TestSoundVoiceLimited(pSoundFactory);
	TestSoundVoiceSilent(pSoundFactory);
	pSoundFactory = NULL;
	TestSoundVoiceNoOutput();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

