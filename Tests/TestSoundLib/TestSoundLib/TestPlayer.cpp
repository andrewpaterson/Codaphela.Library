#include <stdlib.h>
#include "BaseLib/GlobalMemoryAllocator.h"
#include "TestPlayer.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestPlayer::Init(bool bOpens)
{
	mpFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator, bOpens);
	mpMixer = OTMallocHeldByRoot<CSoundMixer>(&mpFactory, (uint32)TEST_PLAYER_RATE);
	mpPlayer = OTMalloc<CSoundPlayer>(mpMixer, (uint32)1234);
	mpcOutput = (CWinRefSoundMixer*)mpMixer->GetNativeMixer();
	muiFirst = 0;
	muiFrames = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestPlayer::Kill(void)
{
	mpPlayer = NULL;
	ORoot()->Remove(mpMixer);
	mpMixer = NULL;
	mpFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestPlayer::Tick(int iMilliseconds)
{
	mpPlayer->Update((float64)iMilliseconds / 1000.0);
	muiFirst = mpcOutput->NumWrittenFrames();
	muiFrames = (lsize)iMilliseconds * (TEST_PLAYER_RATE / 1000);
	mpMixer->Mix(muiFrames);
	mpMixer->RemoveFinishedVoices();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int CTestPlayer::Left(lsize uiFrame) { return mpcOutput->GetLeft(muiFirst + uiFrame); }
int CTestPlayer::Right(lsize uiFrame) { return mpcOutput->GetRight(muiFirst + uiFrame); }


//////////////////////////////////////////////////////////////////////////
//
// The furthest the last tick's frames get from silence.
//
//////////////////////////////////////////////////////////////////////////
int CTestPlayer::Peak(void)
{
	lsize	i;
	int		iPeak;

	iPeak = 0;
	for (i = 0; i < muiFrames; i++)
	{
		iPeak = (abs(Left(i)) > iPeak) ? abs(Left(i)) : iPeak;
		iPeak = (abs(Right(i)) > iPeak) ? abs(Right(i)) : iPeak;
	}
	return iPeak;
}


//////////////////////////////////////////////////////////////////////////
//
// The most either side moves from one of the last tick's frames to the
// next.
//
//////////////////////////////////////////////////////////////////////////
int CTestPlayer::LargestStep(void)
{
	lsize	i;
	int		iStep;

	iStep = 0;
	for (i = 1; i < muiFrames; i++)
	{
		iStep = (abs(Left(i) - Left(i - 1)) > iStep) ? abs(Left(i) - Left(i - 1)) : iStep;
		iStep = (abs(Right(i) - Right(i - 1)) > iStep) ? abs(Right(i) - Right(i - 1)) : iStep;
	}
	return iStep;
}


//////////////////////////////////////////////////////////////////////////
//
// One level throughout, so what's heard is its gain.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSound> MakeTestSound(int16 iLevel, lsize uiFrames)
{
	Ptr<CSound>	pSound;
	int16*		pi;
	lsize		i;

	pSound = OTMalloc<CSound>(TEST_PLAYER_RATE, uiFrames, PT_int16, SOUND_MONO, CHANNEL_STOP);
	pi = (int16*)pSound->GetData();
	for (i = 0; i < uiFrames; i++)
	{
		pi[i] = iLevel;
	}
	return pSound;
}


//////////////////////////////////////////////////////////////////////////
//
// Played the same each time.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSoundDefinition> MakeTestDefinition(const char* szName, int16 iLevel, lsize uiFrames)
{
	Ptr<CSoundDefinition>	pDefinition;

	pDefinition = OTMalloc<CSoundDefinition>(szName, MakeTestSound(iLevel, uiFrames));
	pDefinition->GetSettings()->fVolumeVariation = 0.0;
	pDefinition->GetSettings()->fPitchVariation = 0.0;
	return pDefinition;
}

