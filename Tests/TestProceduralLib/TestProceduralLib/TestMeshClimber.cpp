#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/ClimberKinds.h"
#include "ProceduralLib/MeshClimber.h"
#include "ProceduralLib/MeshRock.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


#define TEST_CLIMBER_WALL	-0.2f	//The wall's near side, z.  The climber is at the origin, before its middle.
#define TEST_CLIMBER_WIDE	1.2f	//How far the wall goes to each side,
#define TEST_CLIMBER_HIGH	1.8f	//and up.
#define TEST_CLIMBER_THICK	0.3f


//What a climber is put by.
enum ETestClimberOn
{
	TCO_Wall,  //A box's side.
	TCO_Top,  //A box's top, which it's on.
	TCO_Rock,
	TCO_Nothing,

	TCO_NumOn,
};


//What there is of a climber.
struct STestClimber
{
	int32	iHeld;  //Points that hold something, but those planted.
	int32	iFree;
	int32	iLevel;  //Those that hold something upright,
	int32	iGround;  //and something level.
	int32	iSides;  //Those that hold a wall's end, round its corner.
	int32	iAstray;  //Those that hold something they aren't on, or are in it or under the ground, or whose stem goes through something.
	float32	fLowest;
	float32	fHighest;
	float64	fSum;  //Of all of them, which two climbers that differ don't have the same.
};


//////////////////////////////////////////////////////////////////////////
//
// What a climber is by.  The mesh is kept until the tests end, as the
// surroundings only point at it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSurroundings> TestMeshClimberOn(ETestClimberOn eOn, float32 fWall = TEST_CLIMBER_WALL)
{
	Ptr<CSurroundings>	pSurroundings;
	Ptr<CMesh>			pMesh;
	SFloat4x4			sPlace;

	pSurroundings = OTMalloc<CSurroundings>();
	Float4x4Identity(&sPlace);
	switch (eOn)
	{
	case TCO_Wall:
		pMesh = MakeBoxMesh(-TEST_CLIMBER_WIDE, -0.2f, fWall - TEST_CLIMBER_THICK, TEST_CLIMBER_WIDE, TEST_CLIMBER_HIGH, fWall);
		break;
	case TCO_Top:
		pMesh = MakeBoxMesh(-TEST_CLIMBER_WIDE, -TEST_CLIMBER_HIGH, -0.4f, TEST_CLIMBER_WIDE, 0.0f, 0.1f);
		break;
	case TCO_Rock:
		pMesh = MakeGeneratedMesh(OPMalloc<CMeshRock>());
		sPlace.pos.y = -0.55f;
		sPlace.pos.z = -1.2f;
		break;
	default:
		return pSurroundings;
	}
	ORoot()->Add(pMesh);
	pSurroundings->Add(&pMesh, &sPlace);
	return pSurroundings;
}


static Ptr<CMeshClimber> TestMeshClimberMake(int32 iKind, int32 iAge, Ptr<CSurroundings> pSurroundings)
{
	Ptr<CMeshClimber>	pClimber;

	pClimber = OPMalloc<CMeshClimber>();
	pClimber->UsePreset(iKind);
	pClimber->SetParameterValue(MCS_Age, iAge);
	pClimber->SetSurroundings(pSurroundings);
	return pClimber;
}


//////////////////////////////////////////////////////////////////////////
//
// A climber starts outside what it's by, so if no length of it goes through
// a face all of it is outside.
//
//////////////////////////////////////////////////////////////////////////
static STestClimber TestMeshClimberMeasure(Ptr<CMeshClimber> pClimber, CSurroundings* pcSurroundings)
{
	STestClimber	sMeasure;
	CGrowth*		pcGrowth;
	SGrowthPoint*	psPoint;
	SFloat32Vec3	sOn;
	SFloat32Vec3	sNormal;
	float32			fThick;
	float32			fGround;
	bool			bOn;
	lsize			u;

	memset(&sMeasure, 0, sizeof(sMeasure));
	AssertTrue(pClimber->Grow());
	pcGrowth = pClimber->GetGrowth();
	fThick = pcGrowth->GetGrowth()->fTwig * 2.0f;
	fGround = pcSurroundings->GetLowest();
	fGround = (pcGrowth->GetPoint(0)->sPosition.y < pcGrowth->GetGrowth()->fTwig * 1.01f) && (fGround < -1.0f) ? fGround : 0.0f;
	for (u = 0; u < pcGrowth->NumPoints(); u++)
	{
		psPoint = pcGrowth->GetPoint(u);
		sMeasure.fSum += psPoint->sPosition.x + 3.0f * psPoint->sPosition.y + 7.0f * psPoint->sPosition.z;
		sMeasure.fLowest = (psPoint->sPosition.y < sMeasure.fLowest) ? psPoint->sPosition.y : sMeasure.fLowest;
		sMeasure.fHighest = (psPoint->sPosition.y > sMeasure.fHighest) ? psPoint->sPosition.y : sMeasure.fHighest;
		sMeasure.iAstray += (psPoint->sPosition.y < fGround) ? 1 : 0;
		if (psPoint->iParent == -1)
		{
			continue;
		}
		sMeasure.iAstray += pcSurroundings->Meets(&pcGrowth->GetPoint(psPoint->iParent)->sPosition, &psPoint->sPosition, true, &sNormal) ? 1 : 0;
		if (psPoint->sOff.SquareMagnitude() == 0.0f)
		{
			sMeasure.iFree++;
			continue;
		}
		sMeasure.iHeld++;
		sMeasure.iLevel += (fabsf(psPoint->sOff.y) < 0.3f) ? 1 : 0;
		sMeasure.iGround += (psPoint->sOff.y > 0.9f) ? 1 : 0;
		sMeasure.iSides += (fabsf(psPoint->sOff.x) > 0.9f) ? 1 : 0;
		bOn = (psPoint->sPosition.y - fGround < fThick) || pcSurroundings->Nearest(&psPoint->sPosition, fThick, &sOn);
		sMeasure.iAstray += bOn ? 0 : 1;
	}
	return sMeasure;
}


//////////////////////////////////////////////////////////////////////////
//
// Every point that holds is within a stem's thickness of what it holds,
// and none is inside: up a wall, over its edges, round its corners, down
// from a top and over a rock, for each kind.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimberHolds(void)
{
	Ptr<CSurroundings>	pSurroundings;
	STestClimber		sMeasure;
	int32				iKind;

	for (iKind = 0; iKind < NumClimberKinds(); iKind++)
	{
		pSurroundings = TestMeshClimberOn(TCO_Wall);
		sMeasure = TestMeshClimberMeasure(TestMeshClimberMake(iKind, 14, pSurroundings), &pSurroundings);
		AssertInt(0, sMeasure.iAstray);
		AssertTrue(sMeasure.iLevel > 100);
		AssertTrue(sMeasure.iSides > 0);
		AssertTrue(sMeasure.fHighest > TEST_CLIMBER_HIGH);

		pSurroundings = TestMeshClimberOn(TCO_Top);
		sMeasure = TestMeshClimberMeasure(TestMeshClimberMake(iKind, 10, pSurroundings), &pSurroundings);
		AssertInt(0, sMeasure.iAstray);
		AssertTrue(sMeasure.iLevel > 10);
		AssertTrue(sMeasure.iGround > 10);
		AssertTrue(sMeasure.fLowest < -0.3f);

		pSurroundings = TestMeshClimberOn(TCO_Rock);
		sMeasure = TestMeshClimberMeasure(TestMeshClimberMake(iKind, 10, pSurroundings), &pSurroundings);
		AssertInt(0, sMeasure.iAstray);
		AssertTrue(sMeasure.iHeld - sMeasure.iGround > 50);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With nothing about it it goes along the ground, on it and not under it.
// One inside something has no light and doesn't grow.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimberGround(void)
{
	Ptr<CMeshClimber>	pClimber;
	Ptr<CSurroundings>	pSurroundings;
	STestClimber		sMeasure;

	pSurroundings = TestMeshClimberOn(TCO_Nothing);
	pClimber = TestMeshClimberMake(0, 8, pSurroundings);
	pClimber->SetParameterValue(MCS_Cling, 1.0);
	sMeasure = TestMeshClimberMeasure(pClimber, &pSurroundings);
	AssertInt(0, sMeasure.iAstray);
	AssertInt(0, sMeasure.iFree);
	AssertTrue(sMeasure.iHeld > 200);
	AssertInt(sMeasure.iHeld, sMeasure.iGround);
	AssertFloat(pClimber->GetGrowth()->GetGrowth()->fTwig, sMeasure.fHighest, 4);

	pSurroundings = TestMeshClimberOn(TCO_Wall, 0.15f);
	pClimber = TestMeshClimberMake(0, 8, pSurroundings);
	AssertTrue(pClimber->Grow());
	AssertInt(4, (int)pClimber->GetGrowth()->NumPoints());
}


//////////////////////////////////////////////////////////////////////////
//
// Each of its own settings does what it says.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimberSettings(void)
{
	Ptr<CMeshClimber>	pClimber;
	Ptr<CSurroundings>	pWall;
	Ptr<CSurroundings>	pTop;
	STestClimber		asMeasure[2];
	int32				i;

	pWall = TestMeshClimberOn(TCO_Wall);
	pTop = TestMeshClimberOn(TCO_Top);

	//None that clings, and all of them.
	for (i = 0; i < 2; i++)
	{
		pClimber = TestMeshClimberMake(0, 8, pWall);
		pClimber->SetParameterValue(MCS_Cling, i);
		asMeasure[i] = TestMeshClimberMeasure(pClimber, &pWall);
		AssertInt(0, asMeasure[i].iAstray);
	}
	AssertInt(0, asMeasure[0].iHeld);
	AssertTrue(asMeasure[0].iFree > 0);
	AssertInt(0, asMeasure[1].iFree);
	AssertTrue(asMeasure[1].iLevel > 100);

	//Down and up.
	for (i = 0; i < 2; i++)
	{
		pClimber = TestMeshClimberMake(0, 8, pTop);
		pClimber->SetParameterValue(MCS_Cling, 1.0);
		pClimber->SetParameterValue(MCS_Climb, (i == 0) ? -0.5 : 0.5);
		asMeasure[i] = TestMeshClimberMeasure(pClimber, &pTop);
		AssertInt(0, asMeasure[i].iAstray);
	}
	AssertTrue(asMeasure[0].fLowest < asMeasure[1].fLowest - 0.1f);

	//In the air, those that hang more are lower.
	for (i = 0; i < 2; i++)
	{
		pClimber = TestMeshClimberMake(0, 8, pTop);
		pClimber->SetParameterValue(MCS_Cling, 0.0);
		pClimber->SetParameterValue(MCS_Hang, i);
		asMeasure[i] = TestMeshClimberMeasure(pClimber, &pTop);
		AssertInt(0, asMeasure[i].iAstray);
	}
	AssertTrue(asMeasure[1].fHighest < asMeasure[0].fHighest);

	//A wall it can reach, and the same wall when it can't.
	pWall = TestMeshClimberOn(TCO_Wall, -0.6f);
	for (i = 0; i < 2; i++)
	{
		pClimber = TestMeshClimberMake(0, 6, pWall);
		pClimber->SetParameterValue(MCS_Reach, i * 10);
		asMeasure[i] = TestMeshClimberMeasure(pClimber, &pWall);
	}
	AssertTrue(asMeasure[1].iLevel > asMeasure[0].iLevel);
}


//////////////////////////////////////////////////////////////////////////
//
// The same settings by the same things are the same plant.  Older, it's
// what it was and more, but for what it shed.  Another seed, and the wall
// somewhere else, are others.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimberSame(void)
{
	Ptr<CMeshClimber>	pClimber;
	Ptr<CMeshClimber>	pOlder;
	Ptr<CSurroundings>	pWall;
	Ptr<CSurroundings>	pMoved;
	STestClimber		sFirst;
	STestClimber		sNow;
	int32				iStop;

	pWall = TestMeshClimberOn(TCO_Wall);
	pMoved = TestMeshClimberOn(TCO_Wall, -0.3f);
	sFirst = TestMeshClimberMeasure(TestMeshClimberMake(0, 8, pWall), &pWall);
	sNow = TestMeshClimberMeasure(TestMeshClimberMake(0, 8, pWall), &pWall);
	AssertTrue(sFirst.fSum == sNow.fSum);
	sNow = TestMeshClimberMeasure(TestMeshClimberMake(0, 8, pMoved), &pMoved);
	AssertFalse(sFirst.fSum == sNow.fSum);
	pClimber = TestMeshClimberMake(0, 8, pWall);
	pClimber->SetParameterValue(MCS_Seed, 2);
	sNow = TestMeshClimberMeasure(pClimber, &pWall);
	AssertFalse(sFirst.fSum == sNow.fSum);

	pClimber = TestMeshClimberMake(0, 4, pWall);
	pOlder = TestMeshClimberMake(0, 8, pWall);
	AssertTrue(pClimber->Grow());
	AssertTrue(pOlder->Grow());
	AssertTrue(pOlder->GetGrowth()->NumPoints() > pClimber->GetGrowth()->NumPoints());
	AssertTrue(memcmp(&pOlder->GetGrowth()->GetPoint(6)->sPosition, &pClimber->GetGrowth()->GetPoint(6)->sPosition, sizeof(SFloat32Vec3)) == 0);

	iStop = 1;
	pClimber = TestMeshClimberMake(0, 8, pWall);
	pClimber->SetStop(&iStop);
	AssertInt(0, MakeGeneratedMesh(pClimber)->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
// A leaf on a wall is on the side away from it, and faces away.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimberLeaves(void)
{
	Ptr<CMeshClimber>	pClimber;
	Ptr<CMesh>			pMesh;
	Ptr<CSurroundings>	pWall;
	SFloat32Vec3		sNormal;
	SFloat32Vec3		sMiddle;
	int32				iLeaves;
	int32				iInWall;
	int					i;

	pWall = TestMeshClimberOn(TCO_Wall);
	pClimber = TestMeshClimberMake(0, 6, pWall);
	pClimber->SetParameterValue(MCS_Cling, 1.0);
	pMesh = MakeGeneratedMesh(pClimber);
	iLeaves = CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Leaves);
	AssertTrue(iLeaves > 1000);
	AssertTrue(CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Twigs) > 300);
	AssertInt(pMesh->NumFaces(), iLeaves + CountMeshSlotFaces(&pMesh, PSL_NumSlots + MGH_Twigs));
	iInWall = 0;
	for (i = 0; i < pMesh->NumFaces(); i++)
	{
		MeshFaceNormal(&pMesh, i, &sNormal, &sMiddle);
		if ((pMesh->mcMaterials.mcFaces.GetValue(i) == PSL_NumSlots + MGH_Leaves) && (fabsf(sMiddle.x) < TEST_CLIMBER_WIDE))
		{
			iInWall += ((sMiddle.z < TEST_CLIMBER_WALL) && (sMiddle.z > TEST_CLIMBER_WALL - TEST_CLIMBER_THICK)) ? 1 : 0;
		}
	}
	AssertTrue(iInWall * 20 < iLeaves);

	pClimber = TestMeshClimberMake(0, 6, pWall);
	pClimber->SetParameterValue(MCS_Cling, 1.0);
	pClimber->SetParameterValue(MCS_LeafFaces, iLeaves / 2);
	AssertTrue(MakeGeneratedMesh(pClimber)->NumFaces() < pMesh->NumFaces());
	pClimber->SetCoarse(true);
	AssertTrue(MakeGeneratedMesh(pClimber)->NumFaces() * 2 < pMesh->NumFaces());
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds are a list to start from, with materials for what they have.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimberKinds(void)
{
	Ptr<CMeshClimber>	pClimber;
	int32				iKind;

	pClimber = OPMalloc<CMeshClimber>();
	AssertString("Kind", pClimber->GetPresetsName());
	AssertInt(3, pClimber->NumPresets());
	AssertString("Ivy", pClimber->GetPresetName(0));
	AssertString("Creeper", pClimber->GetPresetName(1));
	AssertString("Climbing Rose", pClimber->GetPresetName(2));
	AssertNull((void*)GetClimberKind(3));
	AssertTrue(pClimber->UsesSurroundings());
	AssertInt(PSL_NumSlots, pClimber->NumSlots());
	AssertString("Stem", pClimber->GetSlotName(PSL_Stem));
	AssertInt(MGH_NumSheets, pClimber->NumSheets());
	for (iKind = 0; iKind < pClimber->NumPresets(); iKind++)
	{
		pClimber->SetParameterValue(MCS_Age, 5);
		pClimber->SetParameterValue(MCS_Seed, 77);
		pClimber->UsePreset(iKind);
		AssertFloat(5.0f, (float32)pClimber->GetParameterValue(MCS_Age), 3);
		AssertFloat(77.0f, (float32)pClimber->GetParameterValue(MCS_Seed), 3);
		AssertTrue(pClimber->MakePresetMaterial(LT_Persistent, iKind, PSL_Stem).IsNotNull());
		AssertTrue(pClimber->MakePresetMaterial(LT_Persistent, iKind, PSL_Leaf).IsNotNull());
		AssertBool(pClimber->GetParameterValue(MCS_Flowers) > 0, pClimber->MakePresetMaterial(LT_Persistent, iKind, PSL_Petal).IsNotNull());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What each kind is up the wall and over the rock, printed when
// CLIMBER_REPORT is set.
//
//////////////////////////////////////////////////////////////////////////
//noinspection TestWithoutAssert: a report, for a person to read
void TestMeshClimberReport(void)
{
	static const char*	aszOn[TCO_NumOn] = { "wall", "top", "rock", "nothing" };
	Ptr<CMeshClimber>	pClimber;
	Ptr<CSurroundings>	pSurroundings;
	Ptr<CMesh>			pMesh;
	CTimer				cTimer;
	int32				iKind;
	int32				iOn;
	int32				iAge;

	cTimer.Init();
	printf("\n");
	for (iKind = 0; iKind < NumClimberKinds(); iKind++)
	{
		for (iOn = 0; iOn < TCO_NumOn; iOn++)
		{
			for (iAge = 8; iAge <= 16; iAge += 8)
			{
				pSurroundings = TestMeshClimberOn((ETestClimberOn)iOn);
				pClimber = TestMeshClimberMake(iKind, iAge, pSurroundings);
				cTimer.Update();
				pClimber->Grow();
				cTimer.Update();
				printf("%-13s  %-7s  %2d  points %6d  grown %5.2f", GetClimberKind(iKind)->szName, aszOn[iOn], iAge, (int)pClimber->GetGrowth()->NumPoints(), cTimer.GetUpdateTimeInSeconds());
				pMesh = MakeGeneratedMesh(pClimber);
				cTimer.Update();
				printf("  made %5.2f  faces %6d\n", cTimer.GetUpdateTimeInSeconds(), pMesh->NumFaces());
			}
		}
	}
	cTimer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshClimber(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshClimberHolds();
	TestMeshClimberGround();
	TestMeshClimberSettings();
	TestMeshClimberSame();
	TestMeshClimberLeaves();
	TestMeshClimberKinds();
	if (getenv("CLIMBER_REPORT") != NULL)
	{
		TestMeshClimberReport();
	}
	ORoot()->RemoveAll();
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

