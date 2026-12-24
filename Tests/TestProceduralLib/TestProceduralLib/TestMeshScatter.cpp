#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Float32Vec3.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Numbers.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshRock.h"
#include "ProceduralLib/MeshScatter.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


#define TEST_SCATTER_FIELD	10.0f	//Half the side of the ground most of these scatter on.


//White where x is over 0, and a quarter as bright elsewhere, or black there.
class CTestScatterHalf : public CSolidTexture
{
CONSTRUCTABLE(CTestScatterHalf);
public:
	float32		mfElsewhere;

	void	Init(float32 fElsewhere);
	void	Class(void) override;
	void	TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override;
};


void CTestScatterHalf::Init(float32 fElsewhere)
{
	PreInit();
	CSolidTexture::Init();
	mfElsewhere = fElsewhere;
	PostInit();
}


void CTestScatterHalf::Class(void)
{
	Transient();
	CSolidTexture::Class();
	M_Class();
	U_Float32(mfElsewhere);
}


void CTestScatterHalf::TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	psSample->InitValue((psPosition->x > 0.0f) ? 1.0f : mfElsewhere);
}


//A box whose top is the ground.
static Ptr<CMesh> TestMeshScatterField(void) { return MakeBoxMesh(-TEST_SCATTER_FIELD, -1.0f, -TEST_SCATTER_FIELD, TEST_SCATTER_FIELD, 0.0f, TEST_SCATTER_FIELD); }


static bool TestMeshScatterMake(Ptr<CMeshScatter> pScatter, Ptr<CMesh> pSurface, CSolidTexture* pcTexture, CArrayScatterPlaces* pasPlaces)
{
	SFloat4x4	sPlace;

	sPlace.Identity();
	pasPlaces->ReInit();
	return pScatter->Scatter(&pSurface, &sPlace, pcTexture, pasPlaces);
}


//The least distance between any two.
static float32 TestMeshScatterNearest(CArrayScatterPlaces* pasPlaces)
{
	SFloat4x4*	psFirst;
	SFloat4x4*	psSecond;
	float32		fNearest;
	float32		fAway;
	int			i;
	int			j;

	fNearest = 1e30f;
	for (i = 0; i < pasPlaces->NumElements(); i++)
	{
		psFirst = &pasPlaces->Get(i)->sPlace;
		for (j = 0; j < i; j++)
		{
			psSecond = &pasPlaces->Get(j)->sPlace;
			fAway = (psFirst->pos.x - psSecond->pos.x) * (psFirst->pos.x - psSecond->pos.x) + (psFirst->pos.y - psSecond->pos.y) * (psFirst->pos.y - psSecond->pos.y) +
				(psFirst->pos.z - psSecond->pos.z) * (psFirst->pos.z - psSecond->pos.z);
			fNearest = (fAway < fNearest) ? fAway : fNearest;
		}
	}
	return sqrtf(fNearest);
}


//How uneven they are over the ground: how many are in each of 64 squares, their variance over their mean.  About 1 for points
//thrown with no care.
static float32 TestMeshScatterUneven(CArrayScatterPlaces* pasPlaces)
{
	int32		aiSquares[64];
	SFloat4x4*	psPlace;
	float32		fMean;
	float32		fVariance;
	int32		iX;
	int32		iZ;
	int			i;

	memset(aiSquares, 0, sizeof(aiSquares));
	for (i = 0; i < pasPlaces->NumElements(); i++)
	{
		psPlace = &pasPlaces->Get(i)->sPlace;
		iX = (int32)((psPlace->pos.x + TEST_SCATTER_FIELD) / TEST_SCATTER_FIELD * 3.999f);
		iZ = (int32)((psPlace->pos.z + TEST_SCATTER_FIELD) / TEST_SCATTER_FIELD * 3.999f);
		aiSquares[iZ * 8 + iX]++;
	}
	fMean = pasPlaces->NumElements() / 64.0f;
	fVariance = 0.0f;
	for (i = 0; i < 64; i++)
	{
		fVariance += (aiSquares[i] - fMean) * (aiSquares[i] - fMean) / 64.0f;
	}
	return fVariance / fMean;
}


//////////////////////////////////////////////////////////////////////////
//
// As many as are asked for, on the ground and spread over all of it, and
// none on the box's sides or under it.  Of four things copied there would
// be about as many of each.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterSpread(void)
{
	Ptr<CMeshScatter>	pScatter;
	CArrayScatterPlaces	asPlaces;
	SFloat4x4*			psPlace;
	float32				fX;
	float32				fZ;
	int32				iAstray;
	int32				aiWhich[4];
	int					i;

	asPlaces.Init();
	pScatter = OPMalloc<CMeshScatter>();
	pScatter->SetParameterValue(MSS_Number, 1000);
	AssertTrue(TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces));
	AssertInt(1000, (int)asPlaces.NumElements());
	iAstray = 0;
	fX = 0.0f;
	fZ = 0.0f;
	memset(aiWhich, 0, sizeof(aiWhich));
	for (i = 0; i < asPlaces.NumElements(); i++)
	{
		psPlace = &asPlaces.Get(i)->sPlace;
		iAstray += ((psPlace->pos.y != 0.0f) || (fabsf(psPlace->pos.x) > TEST_SCATTER_FIELD) || (fabsf(psPlace->pos.z) > TEST_SCATTER_FIELD)) ? 1 : 0;
		fX += psPlace->pos.x / 1000.0f;
		fZ += psPlace->pos.z / 1000.0f;
		aiWhich[(int)(asPlaces.Get(i)->fWhich * 4.0f) & 3]++;
		iAstray += ((asPlaces.Get(i)->fWhich < 0.0f) || (asPlaces.Get(i)->fWhich >= 1.0f)) ? 1 : 0;
	}
	for (i = 0; i < 4; i++)
	{
		AssertTrue((aiWhich[i] > 200) && (aiWhich[i] < 300));
	}
	AssertInt(0, iAstray);
	AssertTrue((fabsf(fX) < 0.6f) && (fabsf(fZ) < 0.6f));
	AssertTrue(TestMeshScatterUneven(&asPlaces) < 1.6f);

	pScatter->SetParameterValue(MSS_Number, 0);
	AssertTrue(TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces));
	AssertInt(0, (int)asPlaces.NumElements());
	AssertInt(0, MakeGeneratedMesh(pScatter)->NumFaces());
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// None are nearer than the least distance, and as many are found as nearly
// fill the ground: points thrown until no more fit cover 0.547 of it with
// circles half as wide as they're apart.  Clumped they're more uneven.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterApart(void)
{
	Ptr<CMeshScatter>	pScatter;
	CArrayScatterPlaces	asPlaces;
	float32				fFull;
	float32				fEven;

	asPlaces.Init();
	pScatter = OPMalloc<CMeshScatter>();
	pScatter->SetParameterValue(MSS_Number, 2000);
	pScatter->SetParameterValue(MSS_Apart, 0.8);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces);
	AssertTrue(TestMeshScatterNearest(&asPlaces) >= 0.8f);
	fFull = 0.547f * 4.0f * TEST_SCATTER_FIELD * TEST_SCATTER_FIELD / (N_PI * 0.4f * 0.4f);
	AssertTrue(asPlaces.NumElements() > 0.9f * fFull);
	AssertTrue(asPlaces.NumElements() < 1.1f * fFull);

	pScatter->SetParameterValue(MSS_Number, 150);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces);
	AssertInt(150, (int)asPlaces.NumElements());
	AssertTrue(TestMeshScatterNearest(&asPlaces) >= 0.8f);

	pScatter->SetParameterValue(MSS_Apart, 0);
	pScatter->SetParameterValue(MSS_Number, 1000);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces);
	fEven = TestMeshScatterUneven(&asPlaces);
	pScatter->SetParameterValue(MSS_Clump, 1);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces);
	AssertInt(1000, (int)asPlaces.NumElements());
	AssertTrue(TestMeshScatterUneven(&asPlaces) > 8.0f);
	pScatter->SetParameterValue(MSS_Clump, 0.5);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asPlaces);
	AssertTrue(TestMeshScatterUneven(&asPlaces) > fEven * 1.2f);
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On a rock, none are where it's too steep, too flat, too low or too high.
// Each stands along the surface, which says how steep it is.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterLimits(void)
{
	Ptr<CMeshScatter>	pScatter;
	Ptr<CMeshRock>		pRock;
	Ptr<CMesh>			pMesh;
	CArrayScatterPlaces	asPlaces;
	SFloat4x4*			psPlace;
	float32				fSlope;
	int32				iAstray;
	int32				i;
	int					j;
	static const float32	aafSlopes[3][2] = { { 0.0f, 30.0f }, { 45.0f, 80.0f }, { 100.0f, 180.0f } };

	asPlaces.Init();
	pRock = OPMalloc<CMeshRock>();
	pRock->SetParameterValue(MRS_Radius, 5);
	pMesh = MakeGeneratedMesh(pRock);
	pScatter = OPMalloc<CMeshScatter>();
	pScatter->SetParameterValue(MSS_Number, 300);
	pScatter->SetParameterValue(MSS_Along, 1);
	pScatter->SetParameterValue(MSS_Lean, 0);
	pScatter->SetParameterValue(MSS_SizeVaries, 0);
	for (i = 0; i < 3; i++)
	{
		pScatter->SetParameterValue(MSS_Flattest, aafSlopes[i][0]);
		pScatter->SetParameterValue(MSS_Steepest, aafSlopes[i][1]);
		TestMeshScatterMake(pScatter, pMesh, NULL, &asPlaces);
		AssertInt(300, (int)asPlaces.NumElements());
		iAstray = 0;
		for (j = 0; j < asPlaces.NumElements(); j++)
		{
			fSlope = acosf(fmaxf(-1.0f, fminf(1.0f, asPlaces.Get(j)->sPlace.y.y))) * 180.0f / N_PI;
			iAstray += ((fSlope < aafSlopes[i][0] - 0.1f) || (fSlope > aafSlopes[i][1] + 0.1f)) ? 1 : 0;
		}
		AssertInt(0, iAstray);
	}

	pScatter->SetParameterValue(MSS_Flattest, 0);
	pScatter->SetParameterValue(MSS_Steepest, 180);
	pScatter->SetParameterValue(MSS_Lowest, 1);
	pScatter->SetParameterValue(MSS_Highest, 2);
	TestMeshScatterMake(pScatter, pMesh, NULL, &asPlaces);
	AssertInt(300, (int)asPlaces.NumElements());
	iAstray = 0;
	for (j = 0; j < asPlaces.NumElements(); j++)
	{
		psPlace = &asPlaces.Get(j)->sPlace;
		iAstray += ((psPlace->pos.y < 1.0f) || (psPlace->pos.y > 2.0f)) ? 1 : 0;
	}
	AssertInt(0, iAstray);
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// None are where the texture is black, and a quarter as many where it's a
// quarter as bright.  It's read in the surface's own space, wherever that
// stands.  All black there are none.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterTexture(void)
{
	Ptr<CMeshScatter>	pScatter;
	Ptr<CSolidTexture>	pTexture;
	Ptr<CMesh>			pField;
	CArrayScatterPlaces	asPlaces;
	SFloat4x4			sPlace;
	int32				iDark;
	int32				i;
	int					j;

	asPlaces.Init();
	pField = TestMeshScatterField();
	pScatter = OPMalloc<CMeshScatter>();
	pScatter->SetParameterValue(MSS_Number, 1000);
	for (i = 0; i < 2; i++)
	{
		pTexture = OTMalloc<CTestScatterHalf>((i == 0) ? 0.0f : 0.25f);
		sPlace.Identity();
		sPlace.pos.x = 100.0f;
		asPlaces.ReInit();
		pScatter->Scatter(&pField, &sPlace, &pTexture, &asPlaces);
		AssertInt(1000, (int)asPlaces.NumElements());
		iDark = 0;
		for (j = 0; j < asPlaces.NumElements(); j++)
		{
			iDark += (asPlaces.Get(j)->sPlace.pos.x <= 100.0f) ? 1 : 0;
		}
		if (i == 0)
		{
			AssertInt(0, iDark);
		}
		else
		{
			AssertTrue((iDark > 150) && (iDark < 250));  //A fifth of them.
		}
	}
	asPlaces.ReInit();
	sPlace.pos.x = 0.0f;
	pTexture = OTMalloc<CTestScatterHalf>(0.0f);
	pTexture->msOrigin.Init(TEST_SCATTER_FIELD * 2.0f, 0.0f, 0.0f);  //All the ground is on its dark side.
	AssertTrue(pScatter->Scatter(&pField, &sPlace, &pTexture, &asPlaces));
	AssertInt(0, (int)asPlaces.NumElements());
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same each time, a greater number adds to those there were, another
// seed is another scatter, and one that's stopped says so.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterSame(void)
{
	Ptr<CMeshScatter>	pScatter;
	CArrayScatterPlaces	asFirst;
	CArrayScatterPlaces	asSecond;
	int32				iStop;

	asFirst.Init();
	asSecond.Init();
	pScatter = OPMalloc<CMeshScatter>();
	pScatter->SetParameterValue(MSS_Number, 100);
	pScatter->SetParameterValue(MSS_Apart, 0.5);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asFirst);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asSecond);
	AssertInt(100, (int)asSecond.NumElements());
	AssertInt(0, memcmp(asFirst.GetData(), asSecond.GetData(), 100 * sizeof(SScatterPlace)));

	pScatter->SetParameterValue(MSS_Number, 200);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asSecond);
	AssertInt(200, (int)asSecond.NumElements());
	AssertInt(0, memcmp(asFirst.GetData(), asSecond.GetData(), 100 * sizeof(SScatterPlace)));

	pScatter->SetParameterValue(MSS_Seed, 2);
	TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asSecond);
	AssertFalse(memcmp(asFirst.GetData(), asSecond.GetData(), sizeof(SScatterPlace)) == 0);

	iStop = 1;
	pScatter->SetStop(&iStop);
	AssertFalse(TestMeshScatterMake(pScatter, TestMeshScatterField(), NULL, &asSecond));
	pScatter->SetStop(NULL);
	asSecond.Kill();
	asFirst.Kill();
}


//The most any of their numbers differ.
static float32 TestMeshScatterFurthest(SFloat4x4* psFirst, SFloat4x4* psSecond)
{
	float32		fFurthest;
	int32		i;

	fFurthest = 0.0f;
	for (i = 0; i < 16; i++)
	{
		fFurthest = fmaxf(fFurthest, fabsf(((float32*)psFirst)[i] - ((float32*)psSecond)[i]));
	}
	return fFurthest;
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing random a copy is only moved.  Otherwise it's turned, leant
// no further than it may be and sized between its limits, the same each
// way, and never mirrored, on a surface that is too.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterStands(void)
{
	Ptr<CMeshScatter>	pScatter;
	Ptr<CMesh>			pField;
	CArrayScatterPlaces	asPlaces;
	SFloat4x4*			psPlace;
	SFloat4x4			sIdentity;
	SFloat4x4			sMirror;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	float32				fSize;
	float32				fLeast;
	float32				fMost;
	float32				fMostLean;
	int32				iAstray;
	int32				aiTurned[4];
	int					i;

	asPlaces.Init();
	pField = TestMeshScatterField();
	pScatter = OPMalloc<CMeshScatter>();
	pScatter->SetParameterValue(MSS_Number, 400);
	pScatter->SetParameterValue(MSS_Lean, 0);
	pScatter->SetParameterValue(MSS_Turn, 0);
	pScatter->SetParameterValue(MSS_SizeVaries, 0);
	TestMeshScatterMake(pScatter, pField, NULL, &asPlaces);
	sIdentity.Identity();
	iAstray = 0;
	for (i = 0; i < asPlaces.NumElements(); i++)
	{
		sIdentity.pos = asPlaces.Get(i)->sPlace.pos;
		iAstray += (TestMeshScatterFurthest(&sIdentity, &asPlaces.Get(i)->sPlace) > 0.00001f) ? 1 : 0;
	}
	AssertInt(0, iAstray);

	pScatter->SetParameterValue(MSS_Lean, 20);
	pScatter->SetParameterValue(MSS_Turn, 360);
	pScatter->SetParameterValue(MSS_Size, 2);
	pScatter->SetParameterValue(MSS_SizeVaries, 0.5);
	sMirror.Identity();
	sMirror.x.x = -1.0f;
	asPlaces.ReInit();
	pScatter->Scatter(&pField, &sMirror, NULL, &asPlaces);
	AssertInt(400, (int)asPlaces.NumElements());
	iAstray = 0;
	fLeast = 100.0f;
	fMost = 0.0f;
	fMostLean = 0.0f;
	memset(aiTurned, 0, sizeof(aiTurned));
	for (i = 0; i < asPlaces.NumElements(); i++)
	{
		psPlace = &asPlaces.Get(i)->sPlace;
		sX.Init(psPlace->x.x, psPlace->x.y, psPlace->x.z);
		sY.Init(psPlace->y.x, psPlace->y.y, psPlace->y.z);
		sZ.Init(psPlace->z.x, psPlace->z.y, psPlace->z.z);
		fSize = (float32)sY.Magnitude();
		iAstray += (fabsf((float32)sX.Magnitude() - fSize) > 0.001f) || (fabsf((float32)sZ.Magnitude() - fSize) > 0.001f) ? 1 : 0;
		iAstray += (fabsf(Float32Vec3Dot(&sX, &sY)) > 0.001f) || (fabsf(Float32Vec3Dot(&sY, &sZ)) > 0.001f) || (fabsf(Float32Vec3Dot(&sZ, &sX)) > 0.001f) ? 1 : 0;
		iAstray += (psPlace->Determinant() < 0.0f) ? 1 : 0;
		fLeast = fminf(fLeast, fSize);
		fMost = fmaxf(fMost, fSize);
		fMostLean = fmaxf(fMostLean, acosf(fminf(1.0f, sY.y / fSize)) * 180.0f / N_PI);
		aiTurned[((sX.x > 0.0f) ? 1 : 0) + ((sX.z > 0.0f) ? 2 : 0)]++;
	}
	AssertInt(0, iAstray);
	AssertTrue((fLeast >= 2.0f / 1.5f - 0.001f) && (fLeast < 1.4f));
	AssertTrue((fMost <= 3.001f) && (fMost > 2.9f));
	AssertTrue((fMostLean <= 20.01f) && (fMostLean > 19.0f));
	for (i = 0; i < 4; i++)
	{
		AssertTrue((aiTurned[i] > 60) && (aiTurned[i] < 140));
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With SCATTER_REPORT set, prints how long it takes for a number of
// copies on a rock of about 13,000 faces.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatterReport(void)
{
	Ptr<CMeshScatter>	pScatter;
	Ptr<CMeshRock>		pRock;
	Ptr<CMesh>			pMesh;
	CArrayScatterPlaces	asPlaces;
	CTimer				cTimer;
	int32				iNumber;
	int32				iApart;

	asPlaces.Init();
	pRock = OPMalloc<CMeshRock>();
	pRock->SetParameterValue(MRS_Radius, 100);
	pRock->SetParameterValue(MRS_Detail, 96);
	pMesh = MakeGeneratedMesh(pRock);
	pScatter = OPMalloc<CMeshScatter>();
	for (iNumber = 100; iNumber <= 10000; iNumber *= 10)
	{
		for (iApart = 0; iApart < 3; iApart++)
		{
			pScatter->SetParameterValue(MSS_Number, iNumber);
			pScatter->SetParameterValue(MSS_Apart, iApart);
			cTimer.Init();
			TestMeshScatterMake(pScatter, pMesh, NULL, &asPlaces);
			cTimer.Update();
			AssertTrue(asPlaces.NumElements() > 0);
			printf("%6d faces  %6d asked for  %d apart  %6d found  %.4f s\n", pMesh->NumFaces(), iNumber, iApart, (int)asPlaces.NumElements(), cTimer.GetUpdateTimeInSeconds());
			cTimer.Kill();
		}
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshScatter(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshScatterSpread();
	TestMeshScatterApart();
	TestMeshScatterLimits();
	TestMeshScatterTexture();
	TestMeshScatterSame();
	TestMeshScatterStands();
	if (getenv("SCATTER_REPORT") != NULL)
	{
		TestMeshScatterReport();
	}
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

