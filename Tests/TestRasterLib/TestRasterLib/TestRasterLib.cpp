// TestRasterLib.cpp : Defines the entry point for the console application.
//

#include "BaseLib/LeakDetector.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/Unknowns.h"
#include "TestLib/Assert.h"
#include "TestLib/AssertStatistics.h"


void TestRasterMesh(void);
void TestCookedMesh(void);
void TestRasterPosed(void);
void TestRasterCamera(void);
void TestRasteriser(void);
void TestRasterTexture(void);
void TestRasterVirtual(void);
void TestRasterFrameVirtual(void);
void TestRasterMipmap(void);
void TestRasterLights(void);
void TestRenderScene(void);
void TestRenderLines(void);
void TestRasterFrame(void);
void TestRasterFrameGoober(void);
void TestTransientTools(void);


int __cdecl main(void)
{
	int iResult;

	BreakOnAllocation(0);
	InitTotalStatistics();

	TypesInit();
	TypeConverterInit();
	MemoryInit();

	TestRasterMesh();
	TestCookedMesh();
	TestRasterPosed();
	TestRasterCamera();
	TestRasteriser();
	TestRasterTexture();
	TestRasterMipmap();
	TestRasterVirtual();
	TestRasterFrameVirtual();
	TestRasterLights();
	TestRenderScene();
	TestRenderLines();
	TestRasterFrame();
	TestRasterFrameGoober();
	TestTransientTools();

	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

