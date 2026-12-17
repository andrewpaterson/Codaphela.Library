// TestSceneViewLib.cpp : Defines the entry point for the console application.
//
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestEmulatorRunner(void);
void TestEmulatorScreenDraw(void);
void TestSNESKeys(void);


int __cdecl main(void)
{
	CFileUtil	cFileUtil;
	int			iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	cFileUtil.MakeDir("Output");

	TestEmulatorRunner();
	TestEmulatorScreenDraw();
	TestSNESKeys();

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}
