#include <stdlib.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "RasterLib/Rasteriser.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLightsSquareRoot(void)
{
	AssertInt(0, RasterSquareRoot(0));
	AssertInt(1, RasterSquareRoot(1));
	AssertInt(1, RasterSquareRoot(3));
	AssertInt(2, RasterSquareRoot(4));
	AssertInt(3, RasterSquareRoot(15));
	AssertInt(4, RasterSquareRoot(16));
	AssertInt(1 << 30, RasterSquareRoot((uint64)1 << 60));
	AssertInt((1 << 30) - 1, RasterSquareRoot(((uint64)1 << 60) - 1));
	AssertIntHex((int32)0xFFFFFFFF, (int32)RasterSquareRoot(0xFFFFFFFFFFFFFFFFULL));
}


//////////////////////////////////////////////////////////////////////////
//
// A point light reaches as far as what it adds is at least a shade, and no
// further than its range.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLightsReach(void)
{
	CRasterLights	cLights;
	SInt32Vec3		sPosition;

	cLights.Init();
	cLights.Clear();
	AssertInt(0, cLights.msAmbient.r);
	AssertTrue(cLights.msAmbient.IsGrey());
	AssertSize(0, cLights.masDirectional.NumElements());

	sPosition.Init(0, 0, 0);
	AssertTrue(cLights.AddPoint(&sPosition, 100, RLD_Linear, 10, 0));
	AssertTrue(cLights.AddPoint(&sPosition, 100, RLD_Square, 10, 0));
	AssertTrue(cLights.AddPoint(&sPosition, 100, RLD_None, 10, 500));
	AssertTrue(cLights.AddPoint(&sPosition, 100, RLD_None, 10, 0));
	AssertTrue(cLights.AddPoint(&sPosition, 100, RLD_Linear, 10, 300));
	AssertTrue(cLights.AddPoint(&sPosition, 0, RLD_None, 10, 0));
	AssertInt(1001, cLights.masPoint.Get(0)->iReach);
	AssertInt(110, cLights.masPoint.Get(1)->iReach);
	AssertInt(500, cLights.masPoint.Get(2)->iReach);
	AssertInt(RASTER_MAX_REACH, cLights.masPoint.Get(3)->iReach);
	AssertInt(300, cLights.masPoint.Get(4)->iReach);
	AssertInt(0, cLights.masPoint.Get(5)->iReach);
	AssertTrue(1001ULL * 1001ULL == cLights.masPoint.Get(0)->uiReachSquared);
	cLights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a grey point light adds, which it adds the same of to each channel.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestRasterLightsGreyShade(SRasterPointLight* psLight, SInt64Vec3* psNormal, SInt32Vec3* psPosition)
{
	SRasterShade	sShade;

	sShade.Init(0);
	RasterPointShade(psLight, psNormal, psPosition, &sShade);
	AssertTrue(sShade.IsGrey());
	return sShade.r;
}


//////////////////////////////////////////////////////////////////////////
//
// Facing a point light, within where it starts to fall off, is all of it.
// Past that it falls off as it says, and from its reach on it adds nothing,
// as it does facing away.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLightsPointShade(void)
{
	CRasterLights	cLights;
	SInt32Vec3		sPosition;
	SInt32Vec3		sLight;
	SInt64Vec3		sTowards;
	SInt64Vec3		sAway;

	cLights.Init();
	cLights.Clear();
	sLight.Init(0, 0, 0);
	cLights.AddPoint(&sLight, 100, RLD_Linear, 10, 0);
	cLights.AddPoint(&sLight, 100, RLD_Square, 10, 0);
	sTowards.Init(0, 0, -(1 << SRasterUnit::Bits));
	sAway.Init(0, 0, 1 << SRasterUnit::Bits);

	sPosition.Init(0, 0, 5);
	AssertInt(100, TestRasterLightsGreyShade(cLights.masPoint.Get(0), &sTowards, &sPosition));
	AssertInt(0, TestRasterLightsGreyShade(cLights.masPoint.Get(0), &sAway, &sPosition));
	sPosition.Init(0, 0, 40);
	AssertInt(25, TestRasterLightsGreyShade(cLights.masPoint.Get(0), &sTowards, &sPosition));
	AssertInt(6, TestRasterLightsGreyShade(cLights.masPoint.Get(1), &sTowards, &sPosition));
	sPosition.Init(0, 0, 1000);
	AssertInt(1, TestRasterLightsGreyShade(cLights.masPoint.Get(0), &sTowards, &sPosition));
	sPosition.Init(0, 0, 1001);
	AssertInt(0, TestRasterLightsGreyShade(cLights.masPoint.Get(0), &sTowards, &sPosition));
	sPosition.Init(0, 0, 110);
	AssertInt(0, TestRasterLightsGreyShade(cLights.masPoint.Get(1), &sTowards, &sPosition));
	sPosition.Init(0, 0, -(1 << 30));
	AssertInt(0, TestRasterLightsGreyShade(cLights.masPoint.Get(0), &sTowards, &sPosition));
	cLights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A white square facing the eye, its middle pixel, through the mesh and
// through an instance, which must agree.
//
//////////////////////////////////////////////////////////////////////////
static uint32 TestRasterLightsPixel(CRasteriser* pcRasteriser, int32 iOffsetZ)
{
	Ptr<CRasterMesh>	pRaster;
	SRasterVertex*		psVertex;
	SRasterTriangle*	psTriangle;
	SRasterInstance		sInstance;
	CRasterCamera		cCamera;
	CRasterTarget		cTarget;
	uint32*				puiPixels;
	uint32				uiMesh;
	uint32				uiInstance;
	int					i;

	pRaster = OTMalloc<CRasterMesh>();
	for (i = 0; i < 4; i++)
	{
		psVertex = pRaster->masVertices.Add();
		psVertex->sPosition.Init(((i == 1) || (i == 2)) ? (1 << 18) : -(1 << 18), (i >= 2) ? (1 << 18) : -(1 << 18), iOffsetZ);
		psVertex->sNormal.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromInt(1));
	}
	for (i = 0; i < 2; i++)
	{
		psTriangle = pRaster->masOpaque.Add();
		psTriangle->aiVertex[0] = 0;
		psTriangle->aiVertex[1] = i + 1;
		psTriangle->aiVertex[2] = i + 2;
		psTriangle->uiColour = 0xFFFFFFFF;
	}
	pRaster->UpdateBounds();

	puiPixels = (uint32*)malloc(64 * 64 * sizeof(uint32));
	cTarget.Init(puiPixels, 64, 64, 64);
	cCamera.Init();
	cCamera.Fit(64, 64);

	cTarget.Clear(0xFF000000);
	pcRasteriser->Draw(&pRaster, &cCamera, &cTarget);
	uiMesh = puiPixels[32 * 64 + 32];

	sInstance.Init(&pRaster);
	sInstance.asAxes[0].Init(1 << RASTER_AXIS_BITS, 0, 0);
	sInstance.asAxes[1].Init(0, 1 << RASTER_AXIS_BITS, 0);
	sInstance.asAxes[2].Init(0, 0, 1 << RASTER_AXIS_BITS);
	sInstance.OnlyTurns();
	sInstance.sOffset.Init(0, 0, 0);
	cTarget.Clear(0xFF000000);
	pcRasteriser->Draw(&sInstance, 1, &cCamera, &cTarget);
	uiInstance = puiPixels[32 * 64 + 32];
	AssertIntHex((int32)uiMesh, (int32)uiInstance);

	cTarget.Kill();
	free(puiPixels);
	return uiMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Its red, which is every channel's with grey light.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestRasterLightsShade(CRasteriser* pcRasteriser, int32 iOffsetZ)
{
	uint32	uiPixel;

	uiPixel = TestRasterLightsPixel(pcRasteriser, iOffsetZ);
	AssertInt((int32)(uiPixel & 0xFF), (int32)((uiPixel >> 8) & 0xFF));
	AssertInt((int32)(uiPixel & 0xFF), (int32)((uiPixel >> 16) & 0xFF));
	return (int32)(uiPixel & 0xFF);
}


//////////////////////////////////////////////////////////////////////////
//
// What white is shaded to.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestRasterLightsWhite(int32 iShade)
{
	return (255 * iShade) >> 8;
}


//////////////////////////////////////////////////////////////////////////
//
// The ambient alone, lights far away adding up, and a point light that only
// lights what it reaches.  A point light is worked out at the square's
// corners, which all get the same.  With lights that add up to more than the
// most, the shade is the most.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLightsShading(void)
{
	CRasteriser		cRasteriser;
	CRasterLights*	pcLights;
	SRasterUnitVec3	sTowards;
	SInt32Vec3		sLight;
	SInt32Vec3		sCorner;
	SInt64Vec3		sNormal;
	int32			iCorner;

	cRasteriser.Init();
	pcLights = cRasteriser.GetLights();

	pcLights->Clear();
	pcLights->SetAmbient(64);
	AssertInt(TestRasterLightsWhite(64), TestRasterLightsShade(&cRasteriser, 0));

	sTowards.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromInt(1));
	pcLights->Clear();
	AssertTrue(pcLights->AddDirectional(&sTowards, 64, false));
	AssertTrue(pcLights->AddDirectional(&sTowards, 32, false));
	AssertInt(TestRasterLightsWhite(96), TestRasterLightsShade(&cRasteriser, 0));

	//On the eye's side of the square and reaching all of it, then too far to reach it at all.
	pcLights->Clear();
	pcLights->SetAmbient(16);
	sLight.Init(0, 0, 1 << 16);
	pcLights->AddPoint(&sLight, 128, RLD_None, 0, 1 << 20);
	sCorner.Init(1 << 18, 1 << 18, 0);
	sNormal.Init(0, 0, 1 << SRasterUnit::Bits);
	iCorner = TestRasterLightsGreyShade(pcLights->masPoint.Get(0), &sNormal, &sCorner);
	AssertTrue(iCorner > 0);
	AssertInt(TestRasterLightsWhite(16 + iCorner), TestRasterLightsShade(&cRasteriser, 0));
	AssertInt(TestRasterLightsWhite(16), TestRasterLightsShade(&cRasteriser, -(1 << 21)));

	pcLights->SetAmbient(250);
	AssertInt(TestRasterLightsWhite(256), TestRasterLightsShade(&cRasteriser, 0));

	cRasteriser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Coloured lights shade each channel on their own: a red ambient, a green
// light far away and a blue point light on a white square.  Each channel is
// what that light alone gives a grey square, and they clamp on their own.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLightsColoured(void)
{
	CRasteriser		cRasteriser;
	CRasterLights*	pcLights;
	SRasterUnitVec3	sTowards;
	SRasterShade	sAmount;
	SInt32Vec3		sLight;
	SInt32Vec3		sCorner;
	SInt64Vec3		sNormal;
	uint32			uiPixel;
	int32			iBlue;

	cRasteriser.Init();
	pcLights = cRasteriser.GetLights();

	pcLights->Clear();
	sAmount.Init(64, 0, 0);
	pcLights->SetAmbient(&sAmount);
	sTowards.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromInt(1));
	sAmount.Init(0, 96, 0);
	AssertTrue(pcLights->AddDirectional(&sTowards, &sAmount, false));
	sLight.Init(0, 0, 1 << 16);
	sAmount.Init(0, 0, 128);
	AssertTrue(pcLights->AddPoint(&sLight, &sAmount, RLD_None, 0, 1 << 20));
	AssertFalse(pcLights->IsGrey());
	sCorner.Init(1 << 18, 1 << 18, 0);
	sNormal.Init(0, 0, 1 << SRasterUnit::Bits);
	sAmount.Init(0);
	RasterPointShade(pcLights->masPoint.Get(0), &sNormal, &sCorner, &sAmount);
	iBlue = sAmount.b;
	AssertInt(0, sAmount.r);
	AssertInt(0, sAmount.g);
	AssertTrue(iBlue > 0);

	//The target's pixels are 0xAARRGGBB.
	uiPixel = TestRasterLightsPixel(&cRasteriser, 0);
	AssertInt(TestRasterLightsWhite(64), (int32)((uiPixel >> 16) & 0xFF));
	AssertInt(TestRasterLightsWhite(96), (int32)((uiPixel >> 8) & 0xFF));
	AssertInt(TestRasterLightsWhite(iBlue), (int32)(uiPixel & 0xFF));

	//Too much red clamps red alone.
	sAmount.Init(300, 0, 0);
	pcLights->SetAmbient(&sAmount);
	uiPixel = TestRasterLightsPixel(&cRasteriser, 0);
	AssertInt(TestRasterLightsWhite(256), (int32)((uiPixel >> 16) & 0xFF));
	AssertInt(TestRasterLightsWhite(96), (int32)((uiPixel >> 8) & 0xFF));

	cRasteriser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A spot over the middle of a square, shining down at it.  Straight below
// it is all of it; past its outer angle nothing; between its angles less.
// A spot with no cone is a point light.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLightsSpot(void)
{
	CRasterLights	cLights;
	SRasterShade	sAmount;
	SRasterShade	sShade;
	SRasterUnitVec3	sDown;
	SInt32Vec3		sLight;
	SInt32Vec3		sPosition;
	SInt64Vec3		sUp;
	int32			iBelow;
	int32			iBetween;

	cLights.Init();
	cLights.Clear();
	sLight.Init(0, 0, 1000);
	sAmount.Init(200);
	sDown.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromInt(-1));
	//Inner 0.2 and outer 0.4 radians: tan 0.2 is 0.203 and tan 0.4 is 0.423, so 1000 below the light the cone is 203 to
	//423 across.
	AssertTrue(cLights.AddSpot(&sLight, &sAmount, RLD_None, 0, 0, &sDown, 0.2f, 0.4f));
	sUp.Init(0, 0, 1 << SRasterUnit::Bits);

	sPosition.Init(0, 0, 0);
	sShade.Init(0);
	RasterPointShade(cLights.masPoint.Get(0), &sUp, &sPosition, &sShade);
	iBelow = sShade.r;
	AssertInt(200, iBelow);

	sPosition.Init(300, 0, 0);
	sShade.Init(0);
	RasterPointShade(cLights.masPoint.Get(0), &sUp, &sPosition, &sShade);
	iBetween = sShade.r;
	AssertTrue((iBetween > 0) && (iBetween < 200 * 1000 / 1044));
	AssertTrue(sShade.IsGrey());

	sPosition.Init(500, 0, 0);
	sShade.Init(0);
	RasterPointShade(cLights.masPoint.Get(0), &sUp, &sPosition, &sShade);
	AssertInt(0, sShade.r);

	//Without a cone the same light lights it, falling off only as it faces away.
	AssertTrue(cLights.AddPoint(&sLight, &sAmount, RLD_None, 0, 0));
	sShade.Init(0);
	RasterPointShade(cLights.masPoint.Get(1), &sUp, &sPosition, &sShade);
	AssertTrue(sShade.r > 150);
	cLights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterLights(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	TestRasterLightsSquareRoot();
	TestRasterLightsReach();
	TestRasterLightsPointShade();
	TestRasterLightsShading();
	TestRasterLightsColoured();
	TestRasterLightsSpot();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}

