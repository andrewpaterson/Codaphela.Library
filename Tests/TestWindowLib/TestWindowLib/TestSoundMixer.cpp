#include <stdlib.h>
#include <string.h>
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "BaseLib/CountingAllocator.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Sound.h"
#include "SupportLib/SoundCel.h"
#include "WindowLib/Window.h"
#include "WindowLib/NativeSoundFactory.h"
#include "WindowLib/SoundMixer.h"
#include "WindowLib/SoundCelVoice.h"
#include "WindowLib/SoundStreamVoice.h"
#include "WindowLib/ModuleVoice.h"
#include "SupportLib/MODReader.h"
#include "SupportLib/XMReader.h"
#include "WinRefLib/WinRefSoundFactory.h"
#include "WinRefLib/WinRefSoundMixer.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "TestLib/Assert.h"
#include "TickTestRefWindow.h"
#include "DataTestRefWindow.h"
#include "WaitTestRefWindow.h"


//A stream that gives the frames it is handed, mpuiFrames at a time, as unsigned 8 bit left and right pairs.
class CTestSoundStreamVoice : public CSoundStreamVoice
{
CONSTRUCTABLE(CTestSoundStreamVoice);
DESTRUCTABLE(CTestSoundStreamVoice);
public:
	lsize	muiPending;
	uint8	muiLeft;
	uint8	muiRight;

	void Init(uint32 uiSampleRate, lsize uiBufferFrames)
	{
		PreInit();
		CSoundStreamVoice::Init(uiSampleRate, uiBufferFrames, PT_uint8, true);
		muiPending = 0;
		muiLeft = 128;
		muiRight = 128;
		PostInit();
	}

	void Class(void) override
	{
		CSoundStreamVoice::Class();
		U_LSize(muiPending);
		U_UInt8(muiLeft);
		U_UInt8(muiRight);
	}

	lsize Fill(CSound* pcBuffer) override
	{
		lsize	uiFrames;
		uint8*	pui;
		lsize	i;

		uiFrames = muiPending < pcBuffer->GetNumFrames() ? muiPending : pcBuffer->GetNumFrames();
		pui = (uint8*)pcBuffer->GetData();
		for (i = 0; i < uiFrames; i++)
		{
			pui[i * 2] = muiLeft;
			pui[i * 2 + 1] = muiRight;
		}
		muiPending -= uiFrames;
		return uiFrames;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSound> MakeTestMonoSound(uint32 uiSampleRate, lsize uiFrames, int16* paiSamples)
{
	Ptr<CSound>	pSound;
	lsize		i;
	int16*		pai;

	pSound = OPMalloc<CSound>(uiSampleRate, uiFrames, PT_int16, SOUND_MONO, CHANNEL_STOP);
	pai = (int16*)pSound->GetData();
	for (i = 0; i < uiFrames; i++)
	{
		pai[i] = paiSamples[i];
	}
	return pSound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerSilence(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	CWinRefSoundMixer*			pcNative;
	lsize						i;
	bool						bSilent;

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)48000);
		pcNative = (CWinRefSoundMixer*)pMixer->GetNativeMixer();
		AssertTrue(pMixer->IsOpen());
		AssertInt(48000, pcNative->GetSampleRate());

		//The lead is 100ms: with nothing queued that's 4800 frames.
		pMixer->Mix();
		AssertLSize(4800, pcNative->NumWrittenFrames());
		bSilent = true;
		for (i = 0; i < 4800; i++)
		{
			bSilent &= (pcNative->GetLeft(i) == 0) && (pcNative->GetRight(i) == 0);
		}
		AssertTrue(bSilent);

		//With 4000 still queued only 800 more are needed.
		pcNative->SetQueuedFrames(4000);
		pMixer->Mix();
		AssertLSize(5600, pcNative->NumWrittenFrames());

		//Enough queued: nothing is mixed.
		pcNative->SetQueuedFrames(4800);
		pMixer->Mix();
		AssertLSize(5600, pcNative->NumWrittenFrames());
		AssertLong(5600, pMixer->NumFramesMixed());

		ORoot()->Remove(pMixer);
		pMixer = NULL;
	}
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerCelVoice(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	CWinRefSoundMixer*			pcNative;
	Ptr<CSoundCelVoice>			pVoice;
	int16						aiSamples[1000];
	lsize						i;
	bool						bSame;

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		for (i = 0; i < 1000; i++)
		{
			aiSamples[i] = 16384;
		}
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)48000);
		pcNative = (CWinRefSoundMixer*)pMixer->GetNativeMixer();

		pVoice = OTMalloc<CSoundCelVoice>(MakeTestMonoSound(48000, 1000, aiSamples), (lsize)SOUND_CEL_NO_LOOP);
		pMixer->AddVoice(pVoice);
		AssertSize(1, pMixer->NumVoices());

		//A mono sound plays on both sides.
		pMixer->Mix(600);
		bSame = true;
		for (i = 0; i < 600; i++)
		{
			bSame &= (pcNative->GetLeft(i) == 16384) && (pcNative->GetRight(i) == 16384);
		}
		AssertTrue(bSame);
		AssertSize(1, pMixer->NumVoices());
		AssertFalse(pVoice->IsFinished());

		//It ends 400 frames into the next mix and is taken out.
		pMixer->Mix(600);
		AssertShort(16384, pcNative->GetLeft(999));
		AssertShort(0, pcNative->GetLeft(1000));
		AssertShort(0, pcNative->GetRight(1199));
		AssertTrue(pVoice->IsFinished());
		AssertSize(0, pMixer->NumVoices());

		//Half volume.
		pVoice = OTMalloc<CSoundCelVoice>(MakeTestMonoSound(48000, 1000, aiSamples), (lsize)SOUND_CEL_NO_LOOP);
		pVoice->SetVolume(0.5);
		pMixer->AddVoice(pVoice);
		pMixer->Mix(10);
		AssertShort(8192, pcNative->GetLeft(1200));
		AssertTrue(pMixer->RemoveVoice(&pVoice));
		AssertSize(0, pMixer->NumVoices());

		pVoice = NULL;
		ORoot()->Remove(pMixer);
		pMixer = NULL;
	}
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerLoopAndResample(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	CWinRefSoundMixer*			pcNative;
	Ptr<CSoundCelVoice>			pVoice;
	int16						aiSamples[4] = { 0, 1000, 2000, 3000 };
	int16						aiLooped[10] = { 0, 1000, 2000, 3000, 2000, 3000, 2000, 3000, 2000, 3000 };
	int16						aiResampled[8] = { 0, 500, 1000, 1500, 2000, 2500, 3000, 1500 };
	lsize						i;

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)48000);
		pcNative = (CWinRefSoundMixer*)pMixer->GetNativeMixer();

		//Going back to frame 2 each time it gets to the end; split over two mixes.
		pVoice = OTMalloc<CSoundCelVoice>(MakeTestMonoSound(48000, 4, aiSamples), (lsize)2);
		pMixer->AddVoice(pVoice);
		pMixer->Mix(3);
		pMixer->Mix(7);
		for (i = 0; i < 10; i++)
		{
			AssertShort(aiLooped[i], pcNative->GetLeft(i));
		}
		AssertFalse(pVoice->IsFinished());
		pMixer->RemoveAllVoices();

		//At half the mixer's rate each frame is followed by one halfway to the next.  The last goes halfway to the
		//silence after the sound.
		pVoice = OTMalloc<CSoundCelVoice>(MakeTestMonoSound(24000, 4, aiSamples), (lsize)SOUND_CEL_NO_LOOP);
		pMixer->AddVoice(pVoice);
		pMixer->Mix(8);
		for (i = 0; i < 8; i++)
		{
			AssertShort(aiResampled[i], pcNative->GetLeft(10 + i));
		}
		AssertTrue(pVoice->IsFinished());
		AssertSize(0, pMixer->NumVoices());

		pVoice = NULL;
		ORoot()->Remove(pMixer);
		pMixer = NULL;
	}
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerStreamVoice(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	CWinRefSoundMixer*			pcNative;
	Ptr<CTestSoundStreamVoice>	pVoice;

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)48000);
		pcNative = (CWinRefSoundMixer*)pMixer->GetNativeMixer();
		pVoice = OTMalloc<CTestSoundStreamVoice>((uint32)48000, (lsize)256);
		pVoice->SetLatency(10, 20);  //480 and 960 frames.
		pVoice->muiLeft = 192;  //0.5
		pVoice->muiRight = 64;  //-0.5
		pMixer->AddVoice(&pVoice);

		//Not far enough ahead to start: silence, and the frames wait.
		pVoice->muiPending = 400;
		pMixer->Mix(100);
		AssertShort(0, pcNative->GetLeft(0));
		AssertLSize(400, pVoice->NumWaitingFrames());
		AssertLong(0, pVoice->NumFramesPlayed());

		//Far enough ahead: it plays.
		pVoice->muiPending = 200;
		pMixer->Mix(100);
		AssertShort(16384, pcNative->GetLeft(100));
		AssertShort(-16384, pcNative->GetRight(100));
		AssertShort(16384, pcNative->GetLeft(199));
		AssertLong(100, pVoice->NumFramesPlayed());
		AssertLSize(500, pVoice->NumWaitingFrames());

		//Runs out: the last waiting frame is kept to play from, and it starts again once far enough ahead.
		pMixer->Mix(600);
		AssertLong(1, pVoice->NumUnderruns());
		AssertLong(599, pVoice->NumFramesPlayed());
		AssertLSize(1, pVoice->NumWaitingFrames());
		AssertShort(16384, pcNative->GetLeft(200 + 498));
		AssertShort(0, pcNative->GetLeft(200 + 499));

		//Too far ahead: dropped back to the latency.
		pVoice->muiPending = 1000;
		pMixer->Mix(10);
		AssertLong(521, pVoice->NumDroppedFrames());
		AssertLSize(470, pVoice->NumWaitingFrames());
		AssertShort(16384, pcNative->GetLeft(800));
		AssertSize(1, pMixer->NumVoices());

		pVoice = NULL;
		ORoot()->Remove(pMixer);
		pMixer = NULL;
	}
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the first uiFrames frames the mixer wrote differ from the
// player's own render.
//
//////////////////////////////////////////////////////////////////////////
static lsize NumModuleFramesDifferent(CWinRefSoundMixer* pcNative, int16* paiExpected, lsize uiFrames)
{
	lsize	i;
	lsize	uiDifferent;

	uiDifferent = 0;
	for (i = 0; i < uiFrames; i++)
	{
		if ((pcNative->GetLeft(i) != paiExpected[i * 2]) || (pcNative->GetRight(i) != paiExpected[i * 2 + 1]))
		{
			uiDifferent++;
		}
	}
	return uiDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// A module voice plays what its player renders, frame for frame at the
// mixer's rate: played once it finishes (its last frame, which a stream
// keeps to play from, isn't heard) and is taken out of the mixer; looping
// it goes on, as the player does.  Input/Sound's modules are copies of
// TestSupportLib's Input/MOD/Basic.mod and Input/XM/Basic.xm.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerModuleVoice(bool bXM)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	CWinRefSoundMixer*			pcNative;
	Ptr<CModuleVoice>			pVoice;
	Ptr<CModSong>				pModSong;
	Ptr<CXMSong>				pXMSong;
	CModPlayer					cModPlayer;
	CXMPlayer					cXMPlayer;
	Ptr<CSound>					pExpected;
	lsize						uiSongFrames;
	lsize						uiMixes;
	int16*						paiLooped;
	lsize						uiLoopedFrames;
	char						szMod[] = "Input" _FS_ "Sound" _FS_ "Basic.mod";
	char						szXM[] = "Input" _FS_ "Sound" _FS_ "Basic.xm";

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		if (bXM)
		{
			pXMSong = LoadXM(LT_Transient, szXM);
			AssertTrue(pXMSong.IsNotNull());
			cXMPlayer.Init(pXMSong, 44100);
			pExpected = cXMPlayer.RenderSong(LT_Transient, PT_int16);
			cXMPlayer.Kill();
		}
		else
		{
			pModSong = LoadMOD(LT_Transient, szMod);
			AssertTrue(pModSong.IsNotNull());
			cModPlayer.Init(pModSong, 44100);
			pExpected = cModPlayer.RenderSong(LT_Transient, PT_int16);
			cModPlayer.Kill();
		}
		uiSongFrames = pExpected->GetNumFrames();
		AssertTrue(uiSongFrames > 44100 / 2);

		//Played once.
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)44100);
		pcNative = (CWinRefSoundMixer*)pMixer->GetNativeMixer();
		pVoice = bXM ? OTMalloc<CModuleVoice>(pXMSong, (uint32)44100, false) : OTMalloc<CModuleVoice>(pModSong, (uint32)44100, false);
		AssertTrue(pVoice->IsXM() == bXM);
		pMixer->AddVoice(&pVoice);
		for (uiMixes = 0; (pMixer->NumVoices() > 0) && (uiMixes < 1000); uiMixes++)
		{
			pMixer->Mix(1000);
		}
		AssertSize(0, pMixer->NumVoices());
		AssertTrue(pVoice->IsFinished());
		AssertTrue(pVoice->IsSongFinished());
		AssertLong(uiSongFrames - 1, pVoice->NumFramesPlayed());
		AssertLong(1, pVoice->NumUnderruns());  //Running out at the song's end.
		AssertLong(0, pVoice->NumDroppedFrames());
		AssertLSize(0, NumModuleFramesDifferent(pcNative, (int16*)pExpected->GetData(), uiSongFrames - 1));
		AssertShort(0, pcNative->GetLeft(uiSongFrames - 1));
		AssertShort(0, pcNative->GetRight(uiSongFrames - 1));
		pVoice = NULL;
		ORoot()->Remove(pMixer);
		pMixer = NULL;

		//Looping, for two and a half times the song.
		uiLoopedFrames = (uiSongFrames * 5) / 2;
		paiLooped = (int16*)malloc(uiLoopedFrames * 2 * sizeof(int16));
		if (bXM)
		{
			cXMPlayer.Init(pXMSong, 44100);
			cXMPlayer.SetLooping(true);
			AssertLSize(uiLoopedFrames, cXMPlayer.Render(paiLooped, uiLoopedFrames));
			cXMPlayer.Kill();
		}
		else
		{
			cModPlayer.Init(pModSong, 44100);
			cModPlayer.SetLooping(true);
			AssertLSize(uiLoopedFrames, cModPlayer.Render(paiLooped, uiLoopedFrames));
			cModPlayer.Kill();
		}
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)44100);
		pcNative = (CWinRefSoundMixer*)pMixer->GetNativeMixer();
		pVoice = bXM ? OTMalloc<CModuleVoice>(pXMSong, (uint32)44100, true) : OTMalloc<CModuleVoice>(pModSong, (uint32)44100, true);
		pMixer->AddVoice(&pVoice);
		for (uiMixes = 0; uiMixes < uiLoopedFrames / 1000; uiMixes++)
		{
			pMixer->Mix(1000);
		}
		AssertSize(1, pMixer->NumVoices());
		AssertFalse(pVoice->IsSongFinished());
		AssertLong(0, pVoice->NumUnderruns());
		AssertLSize(0, NumModuleFramesDifferent(pcNative, paiLooped, (uiLoopedFrames / 1000) * 1000));
		free(paiLooped);

		//Stopped, it is taken out.
		pVoice->Stop();
		pMixer->Mix(1000);
		AssertSize(0, pMixer->NumVoices());

		pVoice = NULL;
		ORoot()->Remove(pMixer);
		pMixer = NULL;
		pExpected = NULL;
		pModSong = NULL;
		pXMSong = NULL;
	}
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// At twice the pitch a song's stream stays far enough ahead, so it never
// runs dry.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerModulePitch(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	Ptr<CModuleVoice>			pVoice;
	size						i;
	char						szMod[] = "Input" _FS_ "Sound" _FS_ "Basic.mod";

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)44100);
	pVoice = OTMalloc<CModuleVoice>(LoadMOD(LT_Transient, szMod), (uint32)44100, true);
	pVoice->SetPitch(2.0);
	pMixer->AddVoice(&pVoice);
	for (i = 0; i < 20; i++)
	{
		pMixer->Mix(4410);
	}
	AssertLong(0, pVoice->NumUnderruns());
	AssertLong(0, pVoice->NumDroppedFrames());
	AssertLong(20 * 4410 * 2, pVoice->NumFramesPlayed());

	pVoice = NULL;
	ORoot()->Remove(pMixer);
	pMixer = NULL;
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// On a host with no sound device the mixer's thread goes by the clock: a
// tenth of a second's sound has finished some time after that and not
// before.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerNoOutput(void)
{
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	Ptr<CSoundMixer>			pMixer;
	Ptr<CSoundCelVoice>			pVoice;
	int64						iStart;
	int64						iTime;

	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator, false);
	pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)48000);
	AssertFalse(pMixer->IsOpen());
	pVoice = OTMalloc<CSoundCelVoice>(OTMalloc<CSound>(48000, (lsize)4800, PT_int16, SOUND_MONO, CHANNEL_STOP), (lsize)SOUND_CEL_NO_LOOP);
	pMixer->AddVoice(pVoice);
	iStart = GetDebugTickCount();
	AssertTrue(pMixer->Start());
	iTime = 0;
	while (!pVoice->IsFinished() && (iTime < 5000))
	{
		ThreadSleep(5);
		iTime = GetDebugTickCount() - iStart;
	}
	pMixer->Stop();
	AssertTrue(pVoice->IsFinished());
	AssertTrue(iTime >= 99);

	pVoice = NULL;
	ORoot()->Remove(pMixer);
	pMixer = NULL;
	pSoundFactory = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// How many frames the mixer has written to the test's host, which its
// thread writes under its lock.
//
//////////////////////////////////////////////////////////////////////////
static lsize NumTestFramesWritten(CSoundMixer* pcMixer)
{
	lsize	uiFrames;

	pcMixer->Lock();
	uiFrames = ((CWinRefSoundMixer*)pcMixer->GetNativeMixer())->NumWrittenFrames();
	pcMixer->Unlock();
	return uiFrames;
}


//////////////////////////////////////////////////////////////////////////
//
// While a window is shown its mixer keeps the host a lead ahead on a
// thread of its own: the first lead is mixed as it starts and, as the
// test's output never plays, a whole lead each time the thread wakes.  It
// stops with the window.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerWindow(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	Ptr<CWinRefSoundFactory>	pSoundFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SoundMixerWindow";

	//The reference window writes each frame it paints here.
	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, 64, 32, szDirectory);
	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		Ptr<CWindow>				pWindow;
		Ptr<CTickTestRefWindow>		pTick;
		SDataTestRefWindow			cData;
		CPointer					pNull;
		lsize						uiWritten;

		pTick = OTMalloc<CTickTestRefWindow>(&cData, 2);
		pWindow = OTMallocHeldByRoot<CWindow>("Sound Window", &pNativeFactory, &pSoundFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		AssertTrue(pWindow->GetSoundMixer().IsNotNull());
		AssertInt(SOUND_MIXER_DEFAULT_SAMPLE_RATE, pWindow->GetSoundMixer()->GetSampleRate());
		AssertFalse(pWindow->GetSoundMixer()->IsRunning());

		pWindow->Show();
		AssertInt(2, cData.iTick);
		AssertFalse(pWindow->GetSoundMixer()->IsRunning());
		uiWritten = NumTestFramesWritten(&pWindow->GetSoundMixer());
		AssertTrue(uiWritten >= 4800);
		AssertLSize(0, uiWritten % 4800);

		//Stopped, it mixes no more.
		ThreadSleep(SOUND_MIXER_DEFAULT_LEAD_MS);
		AssertLSize(uiWritten, NumTestFramesWritten(&pWindow->GetSoundMixer()));

		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;

		//A window without a sound factory has no mixer.
		pTick = OTMalloc<CTickTestRefWindow>(&cData, 1);
		pWindow = OTMallocHeldByRoot<CWindow>("Quiet Window", &pNativeFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		AssertTrue(pWindow->GetSoundMixer().IsNull());
		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pSoundFactory = NULL;
	pNativeFactory = NULL;
	cFileUtil.RemoveDir(szDirectory);
}


//What the window's thread saw of the mixer while it was waiting for events.
struct STestSoundWaiting
{
	lsize	uiBefore;
	lsize	uiAfter;
};


//////////////////////////////////////////////////////////////////////////
//
// The window's thread sits in its wait for most of a second's lead, as a
// busy or blocked thread would, and stops the window.
//
//////////////////////////////////////////////////////////////////////////
static bool WaitSoundWindow(Ptr<CWindow> pWindow, size uiWait, int64 iMilliseconds, void* pvContext)
{
	STestSoundWaiting*	psWaiting;

	psWaiting = (STestSoundWaiting*)pvContext;
	psWaiting->uiBefore = NumTestFramesWritten(&pWindow->GetSoundMixer());
	ThreadSleep(SOUND_MIXER_DEFAULT_LEAD_MS * 3);
	psWaiting->uiAfter = NumTestFramesWritten(&pWindow->GetSoundMixer());
	pWindow->Stop();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A window waiting for events doesn't wake to mix its sound, even while a
// voice is playing: its mixer's thread mixes while it waits.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerWindowWaits(void)
{
	Ptr<CWaitTestRefWindowFactory>	pNativeFactory;
	Ptr<CWinRefSoundFactory>		pSoundFactory;
	CFileUtil						cFileUtil;
	char							szDirectory[] = "Output" _FS_ "SoundMixerWindowWaits";
	int16							aiSamples[1000];
	lsize							i;
	STestSoundWaiting				sWaiting;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.MakeDir(szDirectory);
	sWaiting.uiBefore = 0;
	sWaiting.uiAfter = 0;
	pNativeFactory = OTMalloc<CWaitTestRefWindowFactory>(&gcMemoryAllocator, 64, 32, szDirectory, WaitSoundWindow, &sWaiting);
	pSoundFactory = OTMalloc<CWinRefSoundFactory>(&gcMemoryAllocator);
	{
		Ptr<CWindow>				pWindow;
		Ptr<CCountingTick>			pTick;
		CPointer					pNull;
		CWaitTestRefWindow*			pcNativeWindow;

		for (i = 0; i < 1000; i++)
		{
			aiSamples[i] = 1000;
		}
		pTick = OTMalloc<CCountingTick>(0, 0, -1);
		pWindow = OTMallocHeldByRoot<CWindow>("Sound Window", &pNativeFactory, &pSoundFactory, pTick, pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);

		//A looping voice never finishes.
		pWindow->GetSoundMixer()->AddVoice(OTMalloc<CSoundCelVoice>(MakeTestMonoSound(48000, 1000, aiSamples), (lsize)0));
		AssertTrue(pWindow->Show());
		pcNativeWindow = (CWaitTestRefWindow*)pWindow->GetNativeWindow();
		AssertSize(1, pcNativeWindow->NumWaits());
		AssertLong(-1, pcNativeWindow->GetWait(0));
		AssertTrue(sWaiting.uiBefore >= 4800);
		AssertTrue(sWaiting.uiAfter > sWaiting.uiBefore);

		ORoot()->Remove(pWindow);
		pWindow = NULL;
		pTick = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pSoundFactory = NULL;
	pNativeFactory = NULL;
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Records, when it's freed, how much of what it made (native mixers,
// allocated from its counting mallocator) is still allocated.
//
//////////////////////////////////////////////////////////////////////////
struct SSoundFactoryFreed
{
	bool	bFreed;
	lsize	uiLeft;
};


class CFreeCheckedSoundFactory : public CWinRefSoundFactory
{
CONSTRUCTABLE(CFreeCheckedSoundFactory);
protected:
	CCountingAllocator*		mpcCounting;
	SSoundFactoryFreed*		mpsFreed;

public:
	void Init(CCountingAllocator* pcCounting, SSoundFactoryFreed* psFreed)
	{
		PreInit();
		CWinRefSoundFactory::Init(pcCounting);
		mpcCounting = pcCounting;
		mpsFreed = psFreed;
		PostInit();
	}

	void Class(void) override
	{
		CWinRefSoundFactory::Class();
		U_Pointer(mpcCounting);
		U_Pointer(mpsFreed);
	}

	void Free(void) override
	{
		mpsFreed->bFreed = true;
		mpsFreed->uiLeft = mpcCounting->AllocatedUserSize();
		CWinRefSoundFactory::Free();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The app lets go of its sound factory while a mixer it made is still
// rooted.  The mixer holds the factory, so ObjectsKill frees the mixer
// first and the factory after it, when no native mixer is left.
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixerFactoryOutlivesMixers(void)
{
	CCountingAllocator	cCounting;
	SSoundFactoryFreed	sFreed;

	cCounting.Init(&gcMemoryAllocator);
	sFreed.bFreed = false;
	sFreed.uiLeft = 0;

	ObjectsInit();
	{
		Ptr<CFreeCheckedSoundFactory>	pSoundFactory;
		Ptr<CSoundMixer>				pMixer;

		pSoundFactory = OTMalloc<CFreeCheckedSoundFactory>(&cCounting, &sFreed);
		pMixer = OTMallocHeldByRoot<CSoundMixer>(&pSoundFactory, (uint32)48000);
		AssertTrue(cCounting.AllocatedUserSize() > 0);

		pSoundFactory = NULL;
		pMixer = NULL;
		AssertFalse(sFreed.bFreed);
	}
	ObjectsFlush();
	ObjectsKill();

	AssertTrue(sFreed.bFreed);
	AssertLSize(0, sFreed.uiLeft);
	AssertLSize(0, cCounting.AllocatedUserSize());
	cCounting.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSoundMixer(void)
{
	BeginTests();

	TestSoundMixerFactoryOutlivesMixers();

	ObjectsInit();

	TestSoundMixerSilence();
	TestSoundMixerCelVoice();
	TestSoundMixerLoopAndResample();
	TestSoundMixerStreamVoice();
	TestSoundMixerModuleVoice(false);
	TestSoundMixerModuleVoice(true);
	TestSoundMixerModulePitch();
	TestSoundMixerNoOutput();
	TestSoundMixerWindow();
	TestSoundMixerWindowWaits();

	ObjectsFlush();
	ObjectsKill();
	TestStatistics();
}

