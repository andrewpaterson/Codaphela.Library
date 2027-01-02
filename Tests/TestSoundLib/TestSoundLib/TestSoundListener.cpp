#include "SoundLib/SoundDefinition.h"
#include "SoundLib/SoundListener.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SHeardSound HearAt(CSoundListener* pcListener, SSoundSettings* psSettings, float32 x, float32 y, float32 z)
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sVelocity;
	SHeardSound		sHeard;

	sPosition.Init(x, y, z);
	sVelocity.Init(0.0f, 0.0f, 0.0f);
	pcListener->Hear(&sPosition, &sVelocity, psSettings, &sHeard);
	return sHeard;
}


//////////////////////////////////////////////////////////////////////////
//
// All of it near, falling as the distance, and nothing at the range, with
// no step anywhere.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundListenerDistance(void)
{
	CSoundListener	cListener;
	SSoundSettings	sSettings;
	float64			fLast;
	float64			fGain;
	float64			fLargest;
	bool			bFalls;
	int				i;

	cListener.Init();
	sSettings.Init();
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 1000000.0f, 0.0f, 0.0f).fDistance, 6);

	sSettings.fRange = 100.0;
	sSettings.fNear = 10.0;
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 0.0f, 0.0f, 0.0f).fDistance, 6);
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 0.0f, 10.0f, 0.0f).fDistance, 6);
	AssertDouble((0.5 - 0.1) / 0.9, HearAt(&cListener, &sSettings, 0.0f, 0.0f, -20.0f).fDistance, 6);
	AssertTrue(HearAt(&cListener, &sSettings, 100.0f, 0.0f, 0.0f).fDistance == 0.0);
	AssertTrue(HearAt(&cListener, &sSettings, 0.0f, 500.0f, 0.0f).fDistance == 0.0);

	fLast = 1.0;
	fLargest = 0.0;
	bFalls = true;
	for (i = 0; i <= 1100; i++)
	{
		fGain = HearAt(&cListener, &sSettings, (float32)i / 10.0f, 0.0f, 0.0f).fDistance;
		bFalls = bFalls && (fGain <= fLast);
		fLargest = (fLast - fGain > fLargest) ? fLast - fGain : fLargest;
		fLast = fGain;
	}
	AssertTrue(bFalls);
	AssertTrue(fLargest < 0.012);
}


//////////////////////////////////////////////////////////////////////////
//
// The pan is how much of the way to a sound is across the listener, and is
// drawn in to the middle when it's near.  In a flat game it's how far
// across the screen it is.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundListenerPan(void)
{
	CSoundListener	cListener;
	SSoundSettings	sSettings;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sRight;

	cListener.Init();
	sSettings.Init();
	sSettings.fRange = 100.0;
	sSettings.fNear = 10.0;
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 50.0f, 0.0f, 0.0f).fPan, 6);
	AssertDouble(-1.0, HearAt(&cListener, &sSettings, -50.0f, 0.0f, 0.0f).fPan, 6);
	AssertDouble(0.0, HearAt(&cListener, &sSettings, 0.0f, 0.0f, 50.0f).fPan, 6);
	AssertDouble(0.0, HearAt(&cListener, &sSettings, 0.0f, 0.0f, -50.0f).fPan, 6);
	AssertDouble(0.6, HearAt(&cListener, &sSettings, 30.0f, 0.0f, 40.0f).fPan, 6);
	AssertDouble(0.5, HearAt(&cListener, &sSettings, 5.0f, 0.0f, 0.0f).fPan, 6);
	AssertDouble(0.0, HearAt(&cListener, &sSettings, 0.0f, 0.0f, 0.0f).fPan, 6);

	sPosition.Init(100.0f, 0.0f, 0.0f);
	sRight.Init(0.0f, 0.0f, 3.0f);
	cListener.Set(&sPosition, &sRight);
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 100.0f, 0.0f, 50.0f).fPan, 6);
	AssertDouble(0.0, HearAt(&cListener, &sSettings, 50.0f, 0.0f, 0.0f).fPan, 6);

	cListener.SetFlat(320.0f, 240.0f, 320.0f);
	sSettings.fRange = 0.0;
	AssertDouble(-1.0, HearAt(&cListener, &sSettings, 0.0f, 100.0f, 0.0f).fPan, 6);
	AssertDouble(-0.5, HearAt(&cListener, &sSettings, 160.0f, 400.0f, 0.0f).fPan, 6);
	AssertDouble(0.0, HearAt(&cListener, &sSettings, 320.0f, 0.0f, 0.0f).fPan, 6);
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 900.0f, 0.0f, 0.0f).fPan, 6);
	AssertDouble(1.0, HearAt(&cListener, &sSettings, 900.0f, 0.0f, 0.0f).fDistance, 6);
}


//////////////////////////////////////////////////////////////////////////
//
// None unless a speed of sound is set.  Towards each other it's higher.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundListenerDoppler(void)
{
	CSoundListener	cListener;
	SSoundSettings	sSettings;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sVelocity;
	SHeardSound		sHeard;

	cListener.Init();
	sSettings.Init();
	sPosition.Init(50.0f, 0.0f, 0.0f);
	sVelocity.Init(-34.0f, 0.0f, 0.0f);
	cListener.Hear(&sPosition, &sVelocity, &sSettings, &sHeard);
	AssertDouble(1.0, sHeard.fPitch, 6);

	cListener.SetSpeedOfSound(340.0f);
	cListener.Hear(&sPosition, &sVelocity, &sSettings, &sHeard);
	AssertDouble(1.0 / 0.9, sHeard.fPitch, 5);
	sVelocity.Init(34.0f, 0.0f, 0.0f);
	cListener.Hear(&sPosition, &sVelocity, &sSettings, &sHeard);
	AssertDouble(1.0 / 1.1, sHeard.fPitch, 5);
	cListener.SetVelocity(&sVelocity);
	cListener.Hear(&sPosition, &sVelocity, &sSettings, &sHeard);
	AssertDouble(1.0, sHeard.fPitch, 6);
	sVelocity.Init(-1000.0f, 0.0f, 0.0f);
	cListener.Hear(&sPosition, &sVelocity, &sSettings, &sHeard);
	AssertDouble(2.0, sHeard.fPitch, 6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundListener(void)
{
	BeginTests();

	TestSoundListenerDistance();
	TestSoundListenerPan();
	TestSoundListenerDoppler();

	TestStatistics();
}

