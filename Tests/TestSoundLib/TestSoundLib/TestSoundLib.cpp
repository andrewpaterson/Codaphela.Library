#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestSoundBank(void);
void TestSoundPlayer(void);
void TestMusicPlayer(void);
void TestSoundListener(void);
void TestSoundPositions(void);


int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	TestSoundBank();
	TestSoundPlayer();
	TestMusicPlayer();
	TestSoundListener();
	TestSoundPositions();

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

