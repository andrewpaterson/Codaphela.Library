#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MODReader.h"
#include "SupportLib/ModPlayer.h"
#include "SupportLib/XMReader.h"
#include "SupportLib/XMPlayer.h"
#include "SupportLib/WAVWriter.h"


//RenderSong [--rate <Hz>] [--nearest] [--no-ramp] [--gain <gain>] <song.mod or song.xm> <out.wav>
//
//Renders a ProTracker module (CModPlayer) or a FastTracker 2 extended module (CXMPlayer, a song whose name ends .xm)
//once through to a 16 bit stereo WAVE file, at 44100 Hz unless --rate says, with linear interpolation unless
//--nearest.  --no-ramp and --gain are the XM player's: no volume ramping, and the level of a channel at full volume
//panned to one side (0.5 unless given).  SupportLib's Input/XM/CompareXM.py compares the XM player with libopenmpt
//through it.
#define RENDER_SONG_USAGE	"RenderSong [--rate <Hz>] [--nearest] [--no-ramp] [--gain <gain>] <song.mod or song.xm> <out.wav>\n"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsXM(char* szFilename)
{
	size	uiLength;

	uiLength = strlen(szFilename);
	return (uiLength >= 3) && (StringInsensitiveCompare(&szFilename[uiLength - 3], ".xm") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool Render(char* szSong, char* szOutput, uint32 uiRate, EModInterpolation eInterpolation, bool bRamp, float64 fGain)
{
	Ptr<CSound>		pSound;
	Ptr<CXMSong>	pXM;
	Ptr<CModSong>	pMOD;
	CXMPlayer		cXMPlayer;
	CModPlayer		cModPlayer;
	char*			szTitle;
	bool			bResult;

	if (IsXM(szSong))
	{
		pXM = LoadXM(LT_Persistent, szSong);
		if (pXM.IsNull())
		{
			return false;
		}
		szTitle = pXM->GetTitle();
		cXMPlayer.Init(pXM, uiRate, eInterpolation);
		cXMPlayer.SetVolumeRamping(bRamp);
		if (fGain > 0.0)
		{
			cXMPlayer.SetGain(fGain);
		}
		pSound = cXMPlayer.RenderSong(LT_Persistent, PT_int16);
		cXMPlayer.Kill();
	}
	else
	{
		pMOD = LoadMOD(LT_Persistent, szSong);
		if (pMOD.IsNull())
		{
			return false;
		}
		szTitle = pMOD->GetTitle();
		cModPlayer.Init(pMOD, uiRate, eInterpolation);
		pSound = cModPlayer.RenderSong(LT_Persistent, PT_int16);
		cModPlayer.Kill();
	}

	if (pSound.IsNull())
	{
		printf("%s: there isn't the memory to render it\n", szSong);
		return false;
	}
	bResult = SaveWAV(pSound, szOutput);
	if (bResult)
	{
		printf("%s: \"%s\", %.3f seconds\n", szOutput, szTitle, (float64)pSound->GetNumFrames() / (float64)uiRate);
	}
	else
	{
		printf("%s: can't be written\n", szOutput);
	}
	pSound = NULL;
	pXM = NULL;
	pMOD = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	int					i;
	int					iRate;
	float64				fGain;
	bool				bRamp;
	EModInterpolation	eInterpolation;
	bool				bResult;

	iRate = 44100;
	fGain = 0.0;
	bRamp = true;
	eInterpolation = MI_Linear;
	for (i = 1; i < argc - 2; i++)
	{
		if ((StringCompare(argv[i], "--rate") == 0) && (i + 1 < argc - 2))
		{
			iRate = atoi(argv[++i]);
		}
		else if ((StringCompare(argv[i], "--gain") == 0) && (i + 1 < argc - 2))
		{
			fGain = atof(argv[++i]);
		}
		else if (StringCompare(argv[i], "--nearest") == 0)
		{
			eInterpolation = MI_Nearest;
		}
		else if (StringCompare(argv[i], "--no-ramp") == 0)
		{
			bRamp = false;
		}
		else
		{
			break;
		}
	}
	if ((argc - i != 2) || (iRate < 1000) || (iRate > 192000))
	{
		printf(RENDER_SONG_USAGE);
		return 1;
	}

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	bResult = Render(argv[i], argv[i + 1], (uint32)iRate, eInterpolation, bRamp, fGain);

	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	LeakDetection();
	gcLogger.Kill();
	return bResult ? 0 : 1;
}

