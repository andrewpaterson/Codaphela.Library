#ifndef __TEST_PLAYER_H__
#define __TEST_PLAYER_H__
#include "StandardLib/Objects.h"
#include "SoundLib/SoundPlayer.h"
#include "WinRefLib/WinRefSoundFactory.h"
#include "WinRefLib/WinRefSoundMixer.h"


#define TEST_PLAYER_RATE	48000
#define TEST_PLAYER_LEVEL	4096


//A player over the reference output.  Each Tick is a game's frame: the player's Update, then as much mixed.
class CTestPlayer
{
public:
	Ptr<CWinRefSoundFactory>	mpFactory;
	Ptr<CSoundMixer>			mpMixer;
	Ptr<CSoundPlayer>			mpPlayer;
	CWinRefSoundMixer*			mpcOutput;
	lsize						muiFirst;		//The last tick's first frame.
	lsize						muiFrames;		//And how many it had.

	void	Init(bool bOpens = true);
	void	Kill(void);
	void	Tick(int iMilliseconds);
	int		Left(lsize uiFrame);
	int		Right(lsize uiFrame);
	int		Peak(void);
	int		LargestStep(void);
};


Ptr<CSound>				MakeTestSound(int16 iLevel, lsize uiFrames);
Ptr<CSoundDefinition>	MakeTestDefinition(const char* szName, int16 iLevel, lsize uiFrames);


#endif // __TEST_PLAYER_H__

