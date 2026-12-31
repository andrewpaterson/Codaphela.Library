#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/Surroundings.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


#define TEST_SURROUNDINGS_WALL	0.6f	//How far from the trunk the wall's near side is.


static Ptr<CMesh> TestSurroundingsWall(void) { return MakeBoxMesh(TEST_SURROUNDINGS_WALL, -1.0f, -8.0f, TEST_SURROUNDINGS_WALL + 0.4f, 12.0f, 8.0f); }


//pMesh as it is, moved.  It's kept until the tests end, as the surroundings only point at it.
static void TestSurroundingsAdd(Ptr<CSurroundings> pSurroundings, Ptr<CMesh> pMesh, float32 x = 0.0f, float32 y = 0.0f, float32 z = 0.0f)
{
	SFloat4x4	sPlace;

	ORoot()->Add(pMesh);
	Float4x4Identity(&sPlace);
	sPlace.pos.x = x;
	sPlace.pos.y = y;
	sPlace.pos.z = z;
	pSurroundings->Add(&pMesh, &sPlace);
}


static void TestSurroundingsGrow(CGrowth* pcGrowth, SGrowth* psGrowth, CSurroundings* pcSurroundings, int32 iYears)
{
	SFloat32Vec3	sPosition;

	sPosition.Zero();
	pcGrowth->Init(psGrowth);
	pcGrowth->SetSurroundings(pcSurroundings);
	pcGrowth->Plant(&sPosition);
	AssertTrue(pcGrowth->Grow(iYears));
}


//How many of its lengths go through a face.
static int32 TestSurroundingsThrough(CGrowth* pcGrowth, CSurroundings* pcSurroundings)
{
	SGrowthPoint*	psPoint;
	SFloat32Vec3	sNormal;
	int32			iThrough;
	lsize			u;

	iThrough = 0;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		psPoint = pcGrowth->GetPoint(u);
		if ((psPoint->iParent != -1) && (pcGrowth->GetPoint(psPoint->iParent)->iParent != -1) &&
			pcSurroundings->Meets(&pcGrowth->GetPoint(psPoint->iParent)->sPosition, &psPoint->sPosition, true, &sNormal))
		{
			iThrough++;
		}
	}
	return iThrough;
}


//How many of its points are past x, on the side fSide is of 0.
static int32 TestSurroundingsPast(CGrowth* pcGrowth, float32 x, float32 fSide)
{
	int32	iPast;
	lsize	u;

	iPast = 0;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		iPast += (pcGrowth->GetPoint(u)->sPosition.x * fSide > x) ? 1 : 0;
	}
	return iPast;
}


//////////////////////////////////////////////////////////////////////////
//
// The light in the open, under a roof, beside a wall and with the sun
// behind it; what a line meets; and the nearest place.
//
//////////////////////////////////////////////////////////////////////////
void TestSurroundingsLight(void)
{
	Ptr<CSurroundings>	pSurroundings;
	SSurroundingsSun	sSun;
	SSurroundingsLight	sLight;
	SFloat32Vec3		sPosition;
	SFloat32Vec3		sTo;
	SFloat32Vec3		sNormal;
	float32				fDistance;
	float32				fOpen;

	sSun.sTowards.Init(1.0f, 1.0f, 0.0f);
	sSun.sTowards.Normalize();
	sSun.fShare = 0.4f;
	sPosition.Init(0.0f, 1.0f, 0.0f);

	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, OPMalloc<CMesh>());
	AssertSize(0, pSurroundings->NumMeshes());
	AssertFloat(0.0f, pSurroundings->GetLowest(), 5);
	pSurroundings->GetLight(&sPosition, 0.1f, &sSun, &sLight);
	AssertFloat(1.0f, sLight.fOpen, 5);

	TestSurroundingsAdd(pSurroundings, MakeBoxMesh(-1000.0f, 3.0f, -1000.0f, 1000.0f, 3.1f, 1000.0f));
	AssertSize(1, pSurroundings->NumMeshes());
	pSurroundings->GetLight(&sPosition, 0.1f, &sSun, &sLight);
	AssertFloat(0.0f, sLight.fOpen, 5);
	AssertFloat(0.0f, sLight.sPull.x, 3);
	AssertFloat(0.0f, sLight.sPull.y, 3);
	sTo.Init(0.0f, 5.0f, 0.0f);
	AssertTrue(pSurroundings->Meets(&sPosition, &sTo, true, &sNormal, &fDistance));
	AssertFloat(2.0f, fDistance, 4);
	AssertFloat(3.0f, pSurroundings->GetLowest(), 4);
	sPosition.y = 5.0f;
	pSurroundings->GetLight(&sPosition, 0.1f, &sSun, &sLight);
	AssertFloat(1.0f, sLight.fOpen, 5);

	//Beside an endless wall half the sky is gone, and the sun with it if it's behind.
	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, MakeBoxMesh(0.5f, -1000.0f, -1000.0f, 0.6f, 1000.0f, 1000.0f));
	sPosition.Init(0.0f, 1.0f, 0.0f);
	pSurroundings->GetLight(&sPosition, 0.1f, &sSun, &sLight);
	AssertTrue((sLight.fOpen > 0.2f) && (sLight.fOpen < 0.4f));
	AssertTrue(sLight.sPull.x < -0.35f);
	AssertTrue(fabsf(sLight.sPull.z) < 0.1f);
	fOpen = sLight.fOpen;
	sSun.sTowards.x *= -1.0f;
	pSurroundings->GetLight(&sPosition, 0.1f, &sSun, &sLight);
	AssertFloat(fOpen + 0.4f, sLight.fOpen, 4);

	sTo.Init(1.0f, 1.0f, 0.0f);
	AssertTrue(pSurroundings->Meets(&sPosition, &sTo, true, &sNormal));
	AssertFloat(-1.0f, sNormal.x, 4);
	sTo.x = 0.45f;
	AssertFalse(pSurroundings->Meets(&sPosition, &sTo, true, &sNormal));
	AssertTrue(pSurroundings->Nearest(&sTo, 0.1f, &sNormal));
	AssertFloat(0.5f, sNormal.x, 4);
	AssertFloat(1.0f, sNormal.y, 4);
	AssertFalse(pSurroundings->Nearest(&sTo, 0.04f, &sNormal));

	//Coming out from inside it's only met by its faces' backs.
	sPosition.x = 0.55f;
	AssertFalse(pSurroundings->Meets(&sPosition, &sTo, false, &sNormal));
	AssertTrue(pSurroundings->Meets(&sPosition, &sTo, true, &sNormal));
	AssertFloat(1.0f, sNormal.x, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// A wall beside it leaves less on that side, and none in the wall or
// beyond it but over its end.  A mesh far off leaves it as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestSurroundingsWallBeside(void)
{
	Ptr<CSurroundings>	pSurroundings;
	SGrowth				sGrowth;
	CGrowth				cOpen;
	CGrowth				cWalled;
	CGrowth				cAgain;
	int32				iDifferent;
	int32				iTowards;
	int32				iAway;
	lsize				u;

	sGrowth.Init();
	TestSurroundingsGrow(&cOpen, &sGrowth, NULL, 18);
	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, TestSurroundingsWall());
	TestSurroundingsGrow(&cWalled, &sGrowth, &pSurroundings, 18);
	TestSurroundingsGrow(&cAgain, &sGrowth, &pSurroundings, 18);

	AssertInt(0, TestSurroundingsThrough(&cWalled, &pSurroundings));
	AssertTrue(TestSurroundingsThrough(&cOpen, &pSurroundings) > 10);
	iTowards = TestSurroundingsPast(&cWalled, 0.3f, 1.0f);
	iAway = TestSurroundingsPast(&cWalled, 0.3f, -1.0f);
	AssertTrue(iTowards * 3 < iAway);
	AssertTrue(iAway > 200);
	AssertInt(0, TestSurroundingsPast(&cWalled, TEST_SURROUNDINGS_WALL, 1.0f));

	AssertInt((int)cWalled.NumPoints(), (int)cAgain.NumPoints());
	iDifferent = 0;
	for (u = 0; u < cWalled.NumPoints(); u++)
	{
		iDifferent += (cWalled.GetPoint(u)->sPosition.x == cAgain.GetPoint(u)->sPosition.x) ? 0 : 1;
	}
	AssertInt(0, iDifferent);
	cAgain.Kill();

	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, TestSurroundingsWall(), 0.0f, -100.0f);
	TestSurroundingsGrow(&cAgain, &sGrowth, &pSurroundings, 18);
	AssertInt((int)cOpen.NumPoints(), (int)cAgain.NumPoints());
	cAgain.Kill();
	cWalled.Kill();
	cOpen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Standing on the ground, a little under it or on a slope, it grows as it
// does in the air, and nothing of it goes into the ground.  Under a low
// roof it stays under it.
//
//////////////////////////////////////////////////////////////////////////
void TestSurroundingsGround(void)
{
	Ptr<CSurroundings>	pSurroundings;
	SGrowth				sGrowth;
	CGrowth				cGrowth;
	int32				iOpen;
	int32				iLow;
	int32				iHigh;
	int32				i;
	lsize				u;

	sGrowth.Init();
	sGrowth.fRise = -0.3f;  //Its branches hang.
	TestSurroundingsGrow(&cGrowth, &sGrowth, NULL, 16);
	iOpen = (int32)cGrowth.NumPoints();
	cGrowth.Kill();
	for (i = 0; i < 2; i++)
	{
		pSurroundings = OTMalloc<CSurroundings>();
		TestSurroundingsAdd(pSurroundings, MakeBoxMesh(-20.0f, -1.0f, -20.0f, 20.0f, 0.0f, 20.0f), 0.0f, i * 0.05f);
		TestSurroundingsGrow(&cGrowth, &sGrowth, &pSurroundings, 16);
		AssertInt(0, TestSurroundingsThrough(&cGrowth, &pSurroundings));
		AssertTrue((int32)cGrowth.NumPoints() * 2 > iOpen);
		iLow = 0;
		for (u = 1; u < cGrowth.NumPoints(); u++)
		{
			iLow += (cGrowth.GetPoint(u)->sPosition.y < i * 0.05f) ? 1 : 0;
		}
		AssertInt(0, iLow);
		cGrowth.Kill();
	}

	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, MakeBoxMesh(-1.5f, 1.5f, -1.5f, 1.5f, 1.6f, 1.5f));
	sGrowth.Init();
	TestSurroundingsGrow(&cGrowth, &sGrowth, &pSurroundings, 16);
	AssertInt(0, TestSurroundingsThrough(&cGrowth, &pSurroundings));
	iHigh = 0;
	for (u = 0; u < cGrowth.NumPoints(); u++)
	{
		iHigh += ((cGrowth.GetPoint(u)->sPosition.y > 1.5f) && (fabsf(cGrowth.GetPoint(u)->sPosition.x) < 1.5f) && (fabsf(cGrowth.GetPoint(u)->sPosition.z) < 1.5f)) ? 1 : 0;
	}
	AssertTrue(iHigh * 4 < (int32)cGrowth.NumPoints());  //It may come round the edge and back over the top.
	cGrowth.Kill();
}


//How many of pTree's points are of each of its trees, and how far apart the two nearest stand.
static int32 TestSurroundingsStand(Ptr<CMeshTree> pTree, int32* paiPoints, float32* pfNearest)
{
	CGrowth*		pcGrowth;
	SFloat32Vec3	sBetween;
	int32			aiTree[200];
	int32			iTrees;
	int32			iPoint;
	int32			i;
	lsize			u;

	AssertTrue(pTree->Grow());
	pcGrowth = pTree->GetGrowth();
	iTrees = 0;
	*pfNearest = 1000.0f;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		if (pcGrowth->GetPoint(u)->iParent == -1)
		{
			for (i = 0; i < iTrees; i++)
			{
				sBetween = pcGrowth->GetPoint(i)->sPosition - pcGrowth->GetPoint(u)->sPosition;
				*pfNearest = ((float32)sBetween.Magnitude() < *pfNearest) ? (float32)sBetween.Magnitude() : *pfNearest;
			}
			paiPoints[iTrees] = 0;
			aiTree[iTrees] = iTrees;
			iTrees++;
		}
		for (iPoint = (int32)u; pcGrowth->GetPoint(iPoint)->iParent != -1; iPoint = pcGrowth->GetPoint(iPoint)->iParent) {}
		paiPoints[aiTree[iPoint]]++;
	}
	return iTrees;
}


//////////////////////////////////////////////////////////////////////////
//
// A tree given surroundings grows by them.  Three close together come out
// with less each than three far apart, and none is planted in something.
//
//////////////////////////////////////////////////////////////////////////
void TestSurroundingsTree(void)
{
	Ptr<CMeshTree>		pTree;
	Ptr<CSurroundings>	pSurroundings;
	int32				aiClose[20];
	int32				aiFar[20];
	int32				aiWalled[20];
	float32				fClose;
	float32				fFar;
	int32				i;

	pTree = OPMalloc<CMeshTree>();
	AssertTrue(pTree->UsesSurroundings());
	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, TestSurroundingsWall());
	pTree->SetSurroundings(pSurroundings);
	AssertTrue(pTree->Grow());
	AssertInt(0, TestSurroundingsPast(pTree->GetGrowth(), TEST_SURROUNDINGS_WALL, 1.0f));

	//One that's grown already grows again by what it's given, and again without.
	pTree = OPMalloc<CMeshTree>();
	AssertTrue(pTree->Grow());
	i = TestSurroundingsPast(pTree->GetGrowth(), TEST_SURROUNDINGS_WALL, 1.0f);
	AssertTrue(i > 0);
	pTree->SetSurroundings(pSurroundings);
	AssertTrue(pTree->Grow());
	AssertInt(0, TestSurroundingsPast(pTree->GetGrowth(), TEST_SURROUNDINGS_WALL, 1.0f));
	pTree->SetSurroundings(NULL);
	AssertTrue(pTree->Grow());
	AssertInt(i, TestSurroundingsPast(pTree->GetGrowth(), TEST_SURROUNDINGS_WALL, 1.0f));

	pTree = OPMalloc<CMeshTree>();
	pTree->SetParameterValue(MTS_Trees, 3);
	pTree->SetParameterValue(MTS_Spread, 4);
	AssertInt(3, TestSurroundingsStand(pTree, aiClose, &fClose));
	pTree->SetParameterValue(MTS_Spread, 100);
	AssertInt(3, TestSurroundingsStand(pTree, aiFar, &fFar));
	AssertTrue(fClose < 0.61f);
	AssertTrue(fFar > 5.0f);
	AssertTrue((aiClose[0] + aiClose[1] + aiClose[2]) * 4 < (aiFar[0] + aiFar[1] + aiFar[2]) * 3);

	pTree = OPMalloc<CMeshTree>();
	pTree->SetParameterValue(MTS_Age, 2);
	pTree->SetParameterValue(MTS_Trees, 20);
	pTree->SetParameterValue(MTS_Spread, 10);
	pTree->SetSurroundings(pSurroundings);
	i = TestSurroundingsStand(pTree, aiWalled, &fClose);
	AssertTrue((i > 15) && (i <= 20));
	for (i--; i >= 0; i--)
	{
		AssertTrue((pTree->GetGrowth()->GetPoint(i)->sPosition.x < TEST_SURROUNDINGS_WALL) || (pTree->GetGrowth()->GetPoint(i)->sPosition.x > TEST_SURROUNDINGS_WALL + 0.4f));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Trees in a row are as far apart as they're to be, with the middle where
// the object is.  Each grows out of the row more than along it, and there's
// none planted in a wall.
//
//////////////////////////////////////////////////////////////////////////
void TestSurroundingsRow(void)
{
	Ptr<CMeshTree>		pTree;
	Ptr<CSurroundings>	pSurroundings;
	SGrowthPoint*		psPoint;
	float32				fAlong;
	float32				fAcross;
	float32				fNearest;
	int32				aiLengths[20];
	int32				i;
	lsize				u;

	pTree = OPMalloc<CMeshTree>();
	AssertDouble(0.0, pTree->GetParameterValue(MTS_Row), 6);
	pTree->UsePreset(4);
	pTree->SetParameterValue(MTS_Trees, 5);
	pTree->SetParameterValue(MTS_Row, 6);
	AssertInt(5, TestSurroundingsStand(pTree, aiLengths, &fNearest));
	AssertDouble(6 * 0.09, fNearest, 4);
	for (i = 0; i < 5; i++)
	{
		psPoint = pTree->GetGrowth()->GetPoint(i);
		AssertInt(-1, psPoint->iParent);
		AssertDouble((i - 2) * 6 * 0.09, psPoint->sPosition.x, 4);
		AssertDouble(0.0, psPoint->sPosition.y, 6);
		AssertDouble(0.0, psPoint->sPosition.z, 6);
	}
	fAlong = 0.0f;
	fAcross = 0.0f;
	for (u = 0; u < pTree->GetGrowth()->NumPoints(); u++)
	{
		psPoint = pTree->GetGrowth()->GetPoint(u);
		fAlong = (psPoint->sPosition.x > fAlong) ? psPoint->sPosition.x : fAlong;
		fAcross = (psPoint->sPosition.z > fAcross) ? psPoint->sPosition.z : fAcross;
	}
	AssertTrue(fAlong > 12 * 0.09f + 0.3f);
	AssertTrue(fAcross > 0.3f);
	AssertTrue((aiLengths[1] < aiLengths[0]) && (aiLengths[2] < aiLengths[0]) && (aiLengths[2] < aiLengths[4]) && (aiLengths[3] < aiLengths[4]));

	pTree->SetParameterValue(MTS_Trees, 4);
	AssertInt(4, TestSurroundingsStand(pTree, aiLengths, &fNearest));
	AssertDouble(-1.5 * 6 * 0.09, pTree->GetGrowth()->GetPoint(0)->sPosition.x, 4);
	pTree->SetParameterValue(MTS_Row, 10);
	AssertInt(4, TestSurroundingsStand(pTree, aiLengths, &fNearest));
	AssertDouble(10 * 0.09, fNearest, 4);
	pTree->SetParameterValue(MTS_ClipHigh, 5);
	pTree->SetParameterValue(MTS_ClipWide, 6);
	AssertInt(4, TestSurroundingsStand(pTree, aiLengths, &fNearest));
	for (u = 0; u < pTree->GetGrowth()->NumPoints(); u++)
	{
		psPoint = pTree->GetGrowth()->GetPoint(u);
		AssertTrue((psPoint->sPosition.y < 5.01f * 0.09f) && (fabsf(psPoint->sPosition.z) < 3.01f * 0.09f));
	}

	pTree->UsePreset(3);
	AssertDouble(10.0, pTree->GetParameterValue(MTS_Row), 6);

	pSurroundings = OTMalloc<CSurroundings>();
	TestSurroundingsAdd(pSurroundings, TestSurroundingsWall());
	pTree = OPMalloc<CMeshTree>();
	pTree->SetParameterValue(MTS_Age, 2);
	pTree->SetParameterValue(MTS_Trees, 20);
	pTree->SetParameterValue(MTS_Row, 1);
	pTree->SetSurroundings(pSurroundings);
	i = TestSurroundingsStand(pTree, aiLengths, &fNearest);
	AssertTrue((i > 10) && (i < 20));
	for (i--; i >= 0; i--)
	{
		AssertTrue((pTree->GetGrowth()->GetPoint(i)->sPosition.x < TEST_SURROUNDINGS_WALL) || (pTree->GetGrowth()->GetPoint(i)->sPosition.x > TEST_SURROUNDINGS_WALL + 0.4f));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Seconds to grow one in the open, beside a wall and beside another tree's
// mesh, run when SURROUNDINGS_REPORT is set.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a report of times, for a person to read
void TestSurroundingsReport(void)
{
	Ptr<CMeshTree>		pTree;
	Ptr<CSurroundings>	pSurroundings;
	Ptr<CMesh>			pOther;
	CTimer				cTimer;
	float32				fAdd;
	int32				iAge;
	int32				i;

	pOther = MakeGeneratedMesh(OPMalloc<CMeshTree>());
	printf("\n  Age  Beside    Faces    Points       Add      Grow\n");
	cTimer.Init();
	for (iAge = 10; iAge <= 30; iAge += 10)
	{
		for (i = 0; i < 4; i++)
		{
			pTree = OPMalloc<CMeshTree>();
			pTree->SetParameterValue(MTS_Age, iAge);
			pTree->SetParameterValue(MTS_Trees, (i == 3) ? 5 : 1);
			cTimer.Update();
			pSurroundings = OTMalloc<CSurroundings>();
			if ((i == 1) || (i == 2))
			{
				TestSurroundingsAdd(pSurroundings, (i == 1) ? TestSurroundingsWall() : pOther, (i == 1) ? 0.0f : 2.0f);
			}
			cTimer.Update();
			fAdd = (float32)cTimer.GetUpdateTimeInSeconds();
			pTree->SetSurroundings(pSurroundings);
			pTree->Grow();
			cTimer.Update();
			printf("%5d %7s %8d %9d %9.3f %9.3f\n", iAge, (i == 0) ? "none" : (i == 1) ? "wall" : (i == 2) ? "tree" : "stand", (i == 2) ? pOther->NumFaces() : 12, (int)pTree->GetGrowth()->NumPoints(), fAdd, cTimer.GetUpdateTimeInSeconds());
		}
	}
	cTimer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSurroundings(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestSurroundingsLight();
	ObjectsFlush();
	TestSurroundingsWallBeside();
	ObjectsFlush();
	TestSurroundingsGround();
	ObjectsFlush();
	TestSurroundingsTree();
	TestSurroundingsRow();
	if (getenv("SURROUNDINGS_REPORT") != NULL)
	{
		ObjectsFlush();
		TestSurroundingsReport();
	}
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}
