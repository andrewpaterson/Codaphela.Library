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


//////////////////////////////////////////////////////////////////////////
//
// Where size is 16 bits (BASELIB_SIZE16) the tests whose meshes and
// textures don't fit in arrays of 64KB are left out.  They are RasterLib's
// and RasterRenderLib's, which no program for the W65C816 has; it has
// RenderLib, whose tests are all run.
//
//////////////////////////////////////////////////////////////////////////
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
#ifndef SIZE_16
	TestRasteriser();
	TestRasterTexture();
	TestRasterMipmap();
	TestRasterVirtual();
	TestRasterFrameVirtual();
#endif // SIZE_16
	TestRasterLights();
	TestRenderScene();
	TestRenderLines();
#ifndef SIZE_16
	TestRasterFrame();
	TestRasterFrameGoober();
#endif // SIZE_16
	TestTransientTools();

	MemoryKill();
	TypeConverterKill();
	TypesKill();

	iResult = TestTotalStatistics();
	LeakDetection();
	return iResult;
}

