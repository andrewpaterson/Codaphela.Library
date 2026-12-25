// TestSceneViewLib.cpp : Defines the entry point for the console application.
//
#include "BaseLib/LeakDetector.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestTurntable(void);
void TestTransformGizmo(void);
void TestSceneView(void);
void TestViewedScene(void);
void TestSceneViews(void);
void TestModifierStackPanel(void);


int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();

	TestTurntable();
	TestTransformGizmo();
	TestSceneView();
	TestViewedScene();
	TestSceneViews();
	TestModifierStackPanel();

	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

