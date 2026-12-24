#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/MeshTile.h"
#include "ProceduralLib/SolidBricks.h"
#include "ProceduralLib/SolidCavity.h"
#include "ProceduralLib/SolidCells.h"
#include "ProceduralLib/SolidFlat.h"
#include "ProceduralLib/SolidGradient.h"
#include "ProceduralLib/SolidMask.h"
#include "ProceduralLib/SolidNoise.h"
#include "ProceduralLib/SolidRepeated.h"
#include "ProceduralLib/SolidSlope.h"
#include "ProceduralLib/SolidTile.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


#define TEST_TILE_POINTS	24


//////////////////////////////////////////////////////////////////////////
//
// A point somewhere within a unit of the origin, never on a lattice's
// planes.
//
//////////////////////////////////////////////////////////////////////////
static void TestTilePoint(SFloat32Vec3* psPoint, int i)
{
	psPoint->Init(((float32)((i * 7) % 24) * 0.0831f) - 0.9713f, ((float32)((i * 5) % 24) * 0.0797f) - 0.9219f, ((float32)((i * 11) % 24) * 0.0813f) - 0.9437f);
}


static void SampleTile(CSolidTexture* pcTexture, float32 x, float32 y, float32 z, SSolidSample* psSample)
{
	SFloat32Vec3	sPoint;
	SFloat32Vec3	sNormal;

	sPoint.Init(x, y, z);
	sNormal.Init(0.0f, 0.0f, 1.0f);
	pcTexture->Sample(&sPoint, &sNormal, 0.0f, psSample);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a texture's value is, at most, from its value a period on along
// an axis.
//
//////////////////////////////////////////////////////////////////////////
static float32 RepeatError(CSolidTexture* pcTexture, int iAxis, float32 fPeriod)
{
	SSolidSample	sHere;
	SSolidSample	sThere;
	SFloat32Vec3	sPoint;
	float32			fError;
	int				i;

	fError = 0.0f;
	for (i = 0; i < TEST_TILE_POINTS; i++)
	{
		TestTilePoint(&sPoint, i);
		SampleTile(pcTexture, sPoint.x, sPoint.y, sPoint.z, &sHere);
		SampleTile(pcTexture, sPoint.x + ((iAxis == 0) ? fPeriod : 0.0f), sPoint.y + ((iAxis == 1) ? fPeriod : 0.0f), sPoint.z + ((iAxis == 2) ? fPeriod : 0.0f), &sThere);
		fError = fmaxf(fError, fabsf(sHere.Value() - sThere.Value()));
	}
	return fError;
}


static ESolidRepeats TileRepeats(CSolidTexture* pcTexture, float32 fX, float32 fY, float32 fZ, int32* paiWraps)
{
	SSolidPeriod	sPeriod;
	SSolidPeriod	sOwn;

	sPeriod.Init(fX, fY, fZ);
	return pcTexture->Repeats(&sPeriod, &sOwn, paiWraps);
}


//////////////////////////////////////////////////////////////////////////
//
// A noise repeats after a whole number of its own units, by wrapping its
// lattice, whichever way its axes are along the world's.  One turned
// between them doesn't, nor one whose lumps don't go into the period, or
// are larger than it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSolidNoiseRepeats(void)
{
	Ptr<CSolidNoise>	pNoise;
	Ptr<CSolidCells>	pCells;
	Ptr<CSolidTexture>	pRepeated;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sXAxis;
	SFloat32Vec3		sYAxis;
	int32				aiWraps[3];

	pNoise = OPMalloc<CSolidNoise>(FN_Sum, 4, 5);
	pNoise->mfScale = 0.25f;
	AssertInt(SRS_Wrapped, TileRepeats(&pNoise, 1.5f, 1.0f, 0.0f, aiWraps));
	AssertInt(6, aiWraps[0]);
	AssertInt(4, aiWraps[1]);
	AssertInt(0, aiWraps[2]);
	pRepeated = OPMalloc<CSolidRepeated>(pNoise, aiWraps);
	AssertTrue(RepeatError(&pNoise, 0, 1.5f) > 0.05f);
	AssertTrue(RepeatError(&pRepeated, 0, 1.5f) < 1e-3f);
	AssertTrue(RepeatError(&pRepeated, 1, 1.0f) < 1e-3f);
	AssertTrue(RepeatError(&pRepeated, 2, 1.0f) > 0.05f);

	AssertInt(SRS_Never, TileRepeats(&pNoise, 1.1f, 1.0f, 0.0f, aiWraps));
	AssertInt(SRS_Never, TileRepeats(&pNoise, 0.0001f, 1.0f, 0.0f, aiWraps));

	sOrigin.Init(0.3f, 0.1f, -0.2f);
	sXAxis.Init(0.0f, -1.0f, 0.0f);
	sYAxis.Init(1.0f, 0.0f, 0.0f);
	pNoise->Place(&sOrigin, &sXAxis, &sYAxis, 0.25f);
	AssertInt(SRS_Wrapped, TileRepeats(&pNoise, 1.5f, 1.0f, 0.0f, aiWraps));
	AssertInt(4, aiWraps[0]);
	AssertInt(6, aiWraps[1]);
	pRepeated = OPMalloc<CSolidRepeated>(pNoise, aiWraps);
	AssertTrue(RepeatError(&pRepeated, 0, 1.5f) < 1e-3f);

	sXAxis.Init(1.0f, 0.5f, 0.0f);
	sYAxis.Init(-0.5f, 1.0f, 0.0f);
	pNoise->Place(&sOrigin, &sXAxis, &sYAxis, 0.25f);
	AssertInt(SRS_Never, TileRepeats(&pNoise, 1.5f, 1.0f, 0.0f, aiWraps));

	pCells = OPMalloc<CSolidCells>(SC_Edge, 9);
	pCells->mfScale = 0.5f;
	AssertInt(SRS_Wrapped, TileRepeats(&pCells, 1.0f, 0.0f, 1.5f, aiWraps));
	pRepeated = OPMalloc<CSolidRepeated>(pCells, aiWraps);
	AssertTrue(RepeatError(&pRepeated, 0, 1.0f) < 1e-3f);
	AssertTrue(RepeatError(&pRepeated, 2, 1.5f) < 1e-3f);
	AssertTrue(RepeatError(&pCells, 0, 1.0f) > 0.05f);
}


//////////////////////////////////////////////////////////////////////////
//
// Bricks repeat after whole ones, and as many rows as move them along by
// whole ones: two, of a wall's.  Each brick's own number does too.
//
//////////////////////////////////////////////////////////////////////////
static void TestSolidBricksRepeat(void)
{
	Ptr<CSolidBricks>	pBricks;
	Ptr<CSolidTexture>	pRepeated;
	SFloat32Vec3		sSize;
	int32				aiWraps[3];

	sSize.Init(0.3f, 0.1f, 0.15f);
	pBricks = OPMalloc<CSolidBricks>(SB_Brick, &sSize, 0.016f, 0.5f, 3);
	AssertInt(SRS_Wrapped, TileRepeats(&pBricks, 0.6f, 0.6f, 0.0f, aiWraps));
	AssertInt(2, aiWraps[0]);
	AssertInt(6, aiWraps[1]);
	pRepeated = OPMalloc<CSolidRepeated>(pBricks, aiWraps);
	AssertTrue(RepeatError(&pRepeated, 0, 0.6f) < 1e-3f);
	AssertTrue(RepeatError(&pRepeated, 1, 0.6f) < 1e-3f);
	AssertTrue(RepeatError(&pBricks, 1, 0.6f) > 0.05f);
	AssertInt(SRS_Wrapped, TileRepeats(&pBricks, 0.9f, 0.0f, 0.6f, aiWraps));
	pRepeated = OPMalloc<CSolidRepeated>(pBricks, aiWraps);
	AssertTrue(RepeatError(&pRepeated, 2, 0.6f) < 1e-3f);

	AssertInt(SRS_Never, TileRepeats(&pBricks, 0.6f, 0.3f, 0.0f, aiWraps));  //Three rows.
	AssertInt(SRS_Never, TileRepeats(&pBricks, 0.5f, 0.6f, 0.0f, aiWraps));

	pBricks = OPMalloc<CSolidBricks>(SB_Inside, &sSize, 0.016f, 0.5f, 3);
	AssertInt(SRS_Wrapped, TileRepeats(&pBricks, 0.6f, 0.6f, 0.0f, aiWraps));
	AssertTrue(RepeatError(&pBricks, 1, 0.6f) < 1e-3f);
}


//////////////////////////////////////////////////////////////////////////
//
// What repeats as it is, and what never does.
//
//////////////////////////////////////////////////////////////////////////
static void TestSolidsRepeat(void)
{
	Ptr<CSolidTexture>	pFlat;
	Ptr<CSolidTexture>	pTexture;
	Ptr<CSolidGradient>	pGradient;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sXAxis;
	SFloat32Vec3		sYAxis;
	int32				aiWraps[3];

	sOrigin.Init(0.0f, 0.0f, 0.0f);
	sXAxis.Init(1.0f, 0.5f, 0.0f);
	sYAxis.Init(-0.5f, 1.0f, 0.0f);
	pFlat = OPMalloc<CSolidFlat>(Set32BitColour((uint8)255, (uint8)102, (uint8)51));
	pFlat->Place(&sOrigin, &sXAxis, &sYAxis, 0.7f);
	AssertInt(SRS_AsItIs, TileRepeats(&pFlat, 1.1f, 1.0f, 0.0f, aiWraps));
	pTexture = OPMalloc<CSolidSlope>();
	AssertInt(SRS_AsItIs, TileRepeats(&pTexture, 1.1f, 1.0f, 0.0f, aiWraps));
	pTexture = OPMalloc<CSolidCavity>(Ptr<CShape>(), 0.1f);
	AssertInt(SRS_AsItIs, TileRepeats(&pTexture, 1.1f, 1.0f, 0.0f, aiWraps));
	pTexture = OPMalloc<CSolidCavity>(OPMalloc<CSphere>(&sOrigin, 1.0f), 0.1f);
	AssertInt(SRS_Never, TileRepeats(&pTexture, 1.1f, 1.0f, 0.0f, aiWraps));
	pTexture = OPMalloc<CSolidMask>(pFlat, pFlat, pFlat);
	AssertInt(SRS_AsItIs, TileRepeats(&pTexture, 1.1f, 1.0f, 0.0f, aiWraps));

	pTexture = OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)255, (uint8)255, (uint8)255), Set32BitColour((uint8)0, (uint8)0, (uint8)0));
	AssertInt(SRS_AsItIs, TileRepeats(&pTexture, 1.0f, 0.5f, 0.0f, aiWraps));
	AssertInt(SRS_Never, TileRepeats(&pTexture, 0.75f, 0.5f, 0.0f, aiWraps));

	pGradient = OPMalloc<CSolidGradient>(SG_Plane, SR_Saw);
	AssertInt(SRS_AsItIs, TileRepeats(&pGradient, 2.0f, 1.3f, 0.0f, aiWraps));
	AssertInt(SRS_Never, TileRepeats(&pGradient, 1.3f, 2.0f, 0.0f, aiWraps));
	pGradient->meRepeat = SR_Once;
	AssertInt(SRS_Never, TileRepeats(&pGradient, 2.0f, 1.0f, 0.0f, aiWraps));
	AssertInt(SRS_AsItIs, TileRepeats(&pGradient, 0.0f, 1.0f, 1.0f, aiWraps));
	pGradient->meFrom = SG_Axis;
	AssertInt(SRS_Never, TileRepeats(&pGradient, 1.0f, 1.0f, 0.0f, aiWraps));
	AssertInt(SRS_AsItIs, TileRepeats(&pGradient, 0.0f, 1.0f, 0.0f, aiWraps));
	pGradient->meFrom = SG_Point;
	AssertInt(SRS_Never, TileRepeats(&pGradient, 1.0f, 1.0f, 0.0f, aiWraps));
}


//////////////////////////////////////////////////////////////////////////
//
// The most a tile's opposite edges differ by, side to side and top to
// bottom.
//
//////////////////////////////////////////////////////////////////////////
static float32 TileSeam(CSolidTexture* pcTile, float32 fSize)
{
	SSolidSample	sOne;
	SSolidSample	sOther;
	float32			fSeam;
	float32			f;
	int				i;

	fSeam = 0.0f;
	for (i = 0; i <= 16; i++)
	{
		f = (((float32)i / 16.0f) - 0.5f) * fSize;
		SampleTile(pcTile, fSize * -0.5f, f, 0.0f, &sOne);
		SampleTile(pcTile, fSize * 0.5f, f, 0.0f, &sOther);
		fSeam = fmaxf(fSeam, fabsf(sOne.Value() - sOther.Value()));
		SampleTile(pcTile, f, fSize * -0.5f, 0.0f, &sOne);
		SampleTile(pcTile, f, fSize * 0.5f, 0.0f, &sOther);
		fSeam = fmaxf(fSeam, fabsf(sOne.Value() - sOther.Value()));
	}
	return fSeam;
}


//////////////////////////////////////////////////////////////////////////
//
// A material that doesn't repeat has a seam with no blend, and none with
// one, which changes nothing but the strips along the right and the top.
// One that does repeat isn't changed there either.
//
//////////////////////////////////////////////////////////////////////////
static void TestSolidTileEdges(void)
{
	Ptr<CSolidNoise>	pNoise;
	Ptr<CSolidTile>		pPlain;
	Ptr<CSolidTile>		pTile;
	Ptr<CSolidTexture>	pRepeated;
	SSolidSample		sPlain;
	SSolidSample		sTile;
	int32				aiWraps[3];

	pNoise = OPMalloc<CSolidNoise>(FN_Sum, 3, 5);
	pNoise->mfScale = 0.3f;
	pPlain = OPMalloc<CSolidTile>(pNoise, STF_Front, 1.0f, 0.05f, 0.0f);
	pTile = OPMalloc<CSolidTile>(pNoise, STF_Front, 1.0f, 0.05f, 0.2f);
	AssertTrue(TileSeam(&pPlain, 1.0f) > 0.05f);
	AssertTrue(TileSeam(&pTile, 1.0f) < 1e-4f);

	SampleTile(&pPlain, 0.29f, -0.4f, 0.0f, &sPlain);
	SampleTile(&pTile, 0.29f, -0.4f, 0.0f, &sTile);
	AssertFloat(sPlain.Value(), sTile.Value(), 6);
	SampleTile(&pPlain, 0.4f, -0.4f, 0.0f, &sPlain);
	SampleTile(&pTile, 0.4f, -0.4f, 0.0f, &sTile);
	AssertTrue(fabsf(sPlain.Value() - sTile.Value()) > 1e-3f);
	SampleTile(&pNoise, 0.4f, -0.4f, 0.05f, &sPlain);
	SampleTile(&pPlain, 0.4f, -0.4f, 0.0f, &sTile);
	AssertFloat(sPlain.Value(), sTile.Value(), 6);

	pNoise->mfScale = 0.25f;
	AssertInt(SRS_Wrapped, TileRepeats(&pNoise, 1.0f, 1.0f, 0.0f, aiWraps));
	pRepeated = OPMalloc<CSolidRepeated>(pNoise, aiWraps);
	pPlain = OPMalloc<CSolidTile>(pRepeated, STF_Front, 1.0f, 0.05f, 0.0f);
	pTile = OPMalloc<CSolidTile>(pRepeated, STF_Front, 1.0f, 0.05f, 0.2f);
	AssertTrue(TileSeam(&pPlain, 1.0f) < 1e-3f);
	SampleTile(&pPlain, 0.4f, 0.45f, 0.0f, &sPlain);
	SampleTile(&pTile, 0.4f, 0.45f, 0.0f, &sTile);
	AssertFloat(sPlain.Value(), sTile.Value(), 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The square is flat, and faces the way it says.  Its material is read on
// it as the image has it, though it's cut another way for each facing.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTileFaces(ESolidTileFacing eFacing, float32 fX, float32 fY, float32 fZ)
{
	Ptr<CMeshTile>		pTile;
	Ptr<CMesh>			pMesh;
	Ptr<CSolidNoise>	pNoise;
	Ptr<CSolidTexture>	pPlaced;
	Ptr<CSolidTexture>	pImage;
	SFloat32Vec3		asWays[3];
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMiddle;
	SFloat32Vec3		sPoint;
	SSolidSample		sPlaced;
	SSolidSample		sImage;
	SSolidPeriod		sPeriod;

	pTile = OPMalloc<CMeshTile>();
	pTile->SetParameterValue(MTL_Size, 2.0);
	pTile->SetParameterValue(MTL_Facing, eFacing);
	pTile->SetParameterValue(MTL_Depth, 0.4);
	pMesh = MakeGeneratedMesh(pTile);
	AssertInt(2, pMesh->NumFaces());
	AssertInt(4, pMesh->NumCorners());
	AssertFloat(4.0f, MeshArea(&pMesh), 4);
	MeshFaceNormal(&pMesh, 1, &sNormal, &sMiddle);
	sNormal.Normalize();
	AssertFloat(fX, sNormal.x, 4);
	AssertFloat(fY, sNormal.y, 4);
	AssertFloat(fZ, sNormal.z, 4);

	pTile->GetPeriod(&sPeriod);
	AssertFloat((fX != 0.0f) ? 0.0f : 2.0f, sPeriod.afLengths[0], 5);
	AssertFloat((fY != 0.0f) ? 0.0f : 2.0f, sPeriod.afLengths[1], 5);
	AssertFloat((fZ != 0.0f) ? 0.0f : 2.0f, sPeriod.afLengths[2], 5);

	pNoise = OPMalloc<CSolidNoise>(FN_Sum, 3, 5);
	pPlaced = pTile->PlaceTexture(LT_Persistent, 0, pNoise);
	pImage = pTile->MakeImageTexture(LT_Persistent, pNoise);
	CSolidTile::GetWays(eFacing, asWays);
	sPoint = asWays[0] * 0.3f + asWays[1] * -0.6f;
	pPlaced->Sample(&sPoint, &asWays[2], 0.0f, &sPlaced);
	SampleTile(&pImage, 0.3f, -0.6f, 0.0f, &sImage);
	AssertFloat(sImage.Value(), sPlaced.Value(), 5);
	sPoint = sPoint + asWays[2] * 0.4f;
	pNoise->Sample(&sPoint, &asWays[2], 0.0f, &sPlaced);
	AssertFloat(sImage.Value(), sPlaced.Value(), 5);
}


//////////////////////////////////////////////////////////////////////////
//
// The image is of the whole tile, its first row the top, and its normals
// are x to the right, y up and z out of it whichever way the tile faces.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshTileImage(void)
{
	Ptr<CMeshTile>		pTile;
	Ptr<CSolidGradient>	pRise;
	Ptr<CSolidTexture>	pImageTexture;
	Ptr<CMesh>			pMesh;
	Ptr<CImage>			pNormals;
	Ptr<CImage>			pImage;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sForward;
	SFloat32Vec3		sUp;
	SMeshBakeSettings	sSettings;
	uint8*				puiPixels;

	pTile = OPMalloc<CMeshTile>();
	pTile->SetParameterValue(MTL_Size, 2.0);
	pTile->SetParameterValue(MTL_Facing, STF_Up);
	pTile->SetParameterValue(MTL_Blend, 0.0);

	//It rises from 0 at the tile's bottom to 1 at its top, which is away from the front.
	pRise = OPMalloc<CSolidGradient>(SG_Plane, SR_Once);
	sOrigin.Init(0.0f, 0.0f, 1.0f);
	sForward.Init(0.0f, 0.0f, -1.0f);
	sUp.Init(0.0f, 1.0f, 0.0f);
	pRise->Place(&sOrigin, &sForward, &sUp, 2.0f);

	pMesh = pTile->MakeImageMesh(LT_Persistent);
	pImageTexture = pTile->MakeImageTexture(LT_Persistent, pRise);
	sSettings.Init();
	pImage = BakeMeshTexture(LT_Persistent, &pMesh, 0, &pImageTexture, 16, 16, NULL, &sSettings, pNormals);
	puiPixels = (uint8*)pImage->GetData();
	AssertInt(247, puiPixels[0]);  //The top row's middle is a 32nd from the top.
	AssertInt(247, puiPixels[15 * 3]);
	AssertInt(8, puiPixels[15 * 16 * 3]);

	puiPixels = (uint8*)pNormals->GetData();
	AssertInt(128, puiPixels[(8 * 16 + 8) * 3]);
	AssertTrue(puiPixels[(8 * 16 + 8) * 3 + 1] < 50);  //It leans down the image, away from what rises up it.
	AssertTrue(puiPixels[(8 * 16 + 8) * 3 + 2] > 200);
}


void TestMeshTile(void)
{
	BeginTests();
	DataIOInit();
	ObjectsInit();

	TestSolidNoiseRepeats();
	TestSolidBricksRepeat();
	TestSolidsRepeat();
	TestSolidTileEdges();
	AssertTileFaces(STF_Up, 0.0f, 1.0f, 0.0f);
	AssertTileFaces(STF_Front, 0.0f, 0.0f, 1.0f);
	AssertTileFaces(STF_Side, 1.0f, 0.0f, 0.0f);
	TestMeshTileImage();

	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	TestStatistics();
}

