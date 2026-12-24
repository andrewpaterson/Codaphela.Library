#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/MeshRock.h"
#include "ProceduralLib/ShapeRock.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


static Ptr<CMeshEditor> TestMeshRockEditor(Ptr<CMeshRock> pRock)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->mcModifiers.InsertModifier(0, pRock);
	return pEditor;
}


static Ptr<CMesh> TestMeshRockMake(Ptr<CMeshRock> pRock)
{
	return TestMeshRockEditor(pRock)->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
// Seeds and settings from one end of each to the other: every mesh is
// closed and in one piece, faces out, inside the bounds, stands near its
// pivot and is as long as it's asked to be.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRockWhole(void)
{
	Ptr<CMeshRock>	pRock;
	Ptr<CMesh>		pMesh;
	Ptr<CShape>		pShape;
	SFloat32Bounds	sBounds;
	SFloat32Bounds	sMesh;
	SFloat32Vec3	sSize;
	float32			fLongest;
	float32			fCell;
	int32			i;
	int				iCorner;

	for (i = 0; i < 12; i++)
	{
		pRock = OPMalloc<CMeshRock>();
		pRock->SetParameterValue(MRS_Seed, i);
		pRock->SetParameterValue(MRS_Radius, (i & 1) ? 1.0 : 25.0);
		pRock->SetParameterValue(MRS_Flatness, (i % 4) * 0.3);
		pRock->SetParameterValue(MRS_Cuts, (i % 3) * 20);
		pRock->SetParameterValue(MRS_Sharpness, (i % 5) * 0.25);
		pRock->SetParameterValue(MRS_Roughness, (i % 6) * 0.2);
		pRock->SetParameterValue(MRS_RoughSize, 0.5 + (i % 4) * 0.5);
		pRock->SetParameterValue(MRS_Detail, 24);
		pMesh = TestMeshRockMake(pRock);
		pShape = pRock->MakeShape(LT_Persistent);
		AssertTrue(pMesh->NumFaces() > 100);
		AssertInt(0, CountMeshOpenEdges(&pMesh));
		AssertTrue(abs(MeshEulerCharacteristic(&pMesh) - 2) <= 1);  //Two bumps may meet in a cell, along an edge or at a corner.
		AssertTrue(CountMeshPinchedCorners(&pMesh) <= 1);

		pShape->GetBounds(&sBounds);
		sMesh.Init();
		for (iCorner = 0; iCorner < pMesh->NumCorners(); iCorner++)
		{
			sMesh.Add(pMesh->GetPosition(iCorner));
		}
		fCell = (float32)(2.0 * pRock->GetParameterValue(MRS_Radius) / 24.0);
		AssertTrue((sMesh.sMinimum.x > sBounds.sMinimum.x - fCell) && (sMesh.sMinimum.y > sBounds.sMinimum.y - fCell) && (sMesh.sMinimum.z > sBounds.sMinimum.z - fCell));
		AssertTrue((sMesh.sMaximum.x < sBounds.sMaximum.x + fCell) && (sMesh.sMaximum.y < sBounds.sMaximum.y + fCell) && (sMesh.sMaximum.z < sBounds.sMaximum.z + fCell));
		sMesh.GetSize(&sSize);
		fLongest = (sSize.x > sSize.z) ? sSize.x : sSize.z;
		fLongest = (sSize.y > fLongest) ? sSize.y : fLongest;
		AssertTrue(fLongest > 1.4f * pRock->GetParameterValue(MRS_Radius));
		AssertTrue(fLongest < 2.4f * pRock->GetParameterValue(MRS_Radius));
		AssertTrue(MeshVolume(&pMesh) > 0.0f);
		ObjectsFlush();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same settings and seed are the same bytes, and another seed isn't.
// A rock ten times the size is the same rock.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRockSame(void)
{
	Ptr<CMeshRock>	pRock;
	Ptr<CMesh>		pFirst;
	Ptr<CMesh>		pSecond;
	int				i;
	bool			bSame;

	pRock = OPMalloc<CMeshRock>();
	pRock->SetParameterValue(MRS_Seed, 11);
	pFirst = TestMeshRockMake(pRock);
	pRock = OPMalloc<CMeshRock>();
	pRock->SetParameterValue(MRS_Seed, 11);
	pSecond = TestMeshRockMake(pRock);
	AssertInt(pFirst->NumFaces(), pSecond->NumFaces());
	AssertInt(pFirst->NumCorners(), pSecond->NumCorners());
	bSame = true;
	for (i = 0; i < pFirst->NumCorners(); i++)
	{
		bSame = bSame && (memcmp(pFirst->GetPosition(i), pSecond->GetPosition(i), sizeof(SFloat32Vec3)) == 0);
	}
	AssertTrue(bSame);

	pRock->SetParameterValue(MRS_Seed, 12);
	pSecond = TestMeshRockMake(pRock);
	AssertFalse(fabsf(MeshVolume(&pFirst) - MeshVolume(&pSecond)) < 0.001f);

	pRock->SetParameterValue(MRS_Seed, 11);
	pRock->SetParameterValue(MRS_Radius, 10);
	pSecond = TestMeshRockMake(pRock);
	AssertTrue(abs(pFirst->NumFaces() - pSecond->NumFaces()) < pFirst->NumFaces() / 20);
	AssertFloat(MeshVolume(&pFirst), MeshVolume(&pSecond) / 1000.0f, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// What each setting does: one with no cuts, sharp and smooth, is a block
// that fills most of its bounds, worn rounder has less in it, and flatter
// is lower.  One with cuts is another rock.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRockSettings(void)
{
	Ptr<CMeshRock>	pRock;
	Ptr<CMesh>		pMesh;
	SFloat32Bounds	sBounds;
	SFloat32Vec3	sSize;
	float32			fVolume;
	float32			fHeight;

	pRock = OPMalloc<CMeshRock>();
	pRock->SetParameterValue(MRS_Roughness, 0);
	pRock->SetParameterValue(MRS_Sharpness, 1);
	pRock->SetParameterValue(MRS_Flatness, 0);
	pRock->SetParameterValue(MRS_Cuts, 0);
	pRock->MakeShape(LT_Persistent)->GetBounds(&sBounds);
	sBounds.GetSize(&sSize);
	AssertFloat(0.0f, sBounds.sMinimum.y, 4);
	AssertFloat(-sBounds.sMinimum.x, sBounds.sMaximum.x, 4);
	fHeight = sSize.y;
	pMesh = TestMeshRockMake(pRock);
	fVolume = MeshVolume(&pMesh);
	AssertTrue(fVolume < sSize.x * sSize.y * sSize.z);
	AssertTrue(fVolume > 0.4f * sSize.x * sSize.y * sSize.z);

	pRock->SetParameterValue(MRS_Cuts, 30);
	pMesh = TestMeshRockMake(pRock);
	AssertFalse(fabsf(MeshVolume(&pMesh) - fVolume) < 0.001f);

	pRock->SetParameterValue(MRS_Cuts, 0);
	pRock->SetParameterValue(MRS_Sharpness, 0);
	pMesh = TestMeshRockMake(pRock);
	AssertTrue(MeshVolume(&pMesh) < 0.99f * fVolume);

	pRock->SetParameterValue(MRS_Flatness, 0.6);
	pRock->MakeShape(LT_Persistent)->GetBounds(&sBounds);
	sBounds.GetSize(&sSize);
	AssertTrue(sSize.y < 0.7f * fHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// The gradient is the distance's slope, found by moving a little each
// way, and the distance is never more than the true one: it falls no
// faster than a point nears the surface.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRockGradient(void)
{
	Ptr<CMeshRock>	pRock;
	Ptr<CShape>		pShape;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sMoved;
	SFloat32Vec3	sGradient;
	float32			fSlope;
	float32			fFurthest;
	float32			fSteepest;
	int32			i;
	int32			iAxis;

	pRock = OPMalloc<CMeshRock>();
	pRock->SetParameterValue(MRS_Roughness, 1);
	pRock->SetParameterValue(MRS_Sharpness, 0.3);
	pShape = pRock->MakeShape(LT_Persistent);
	fFurthest = 0.0f;
	fSteepest = 0.0f;
	for (i = 0; i < 300; i++)
	{
		sPosition.Init(GeneratorRandomBetween(-1.0f, 1.0f, 5, 0, i), GeneratorRandomBetween(-0.2f, 1.6f, 5, 1, i), GeneratorRandomBetween(-1.0f, 1.0f, 5, 2, i));
		pShape->Gradient(&sGradient, &sPosition);
		fSteepest = (sGradient.Magnitude() > fSteepest) ? (float32)sGradient.Magnitude() : fSteepest;
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			sMoved = sPosition;
			(&sMoved.x)[iAxis] += 0.002f;
			fSlope = pShape->Distance(&sMoved);
			(&sMoved.x)[iAxis] -= 0.004f;
			fSlope = (fSlope - pShape->Distance(&sMoved)) / 0.004f;
			fFurthest = (fabsf(fSlope - (&sGradient.x)[iAxis]) > fFurthest) ? fabsf(fSlope - (&sGradient.x)[iAxis]) : fFurthest;
		}
	}
	AssertTrue(fFurthest < 0.02f);
	AssertTrue(fSteepest <= 1.001f);
	AssertTrue(fSteepest > 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
// Coarse it has fewer faces, and stopped, none.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRockCoarse(void)
{
	Ptr<CMeshRock>		pRock;
	Ptr<CMeshEditor>	pEditor;
	int32				iStop;
	int					iFaces;

	pRock = OPMalloc<CMeshRock>();
	pEditor = TestMeshRockEditor(pRock);
	iFaces = pEditor->GetOutput()->NumFaces();
	pRock->SetCoarse(true);
	pEditor->mcModifiers.Touch();
	AssertTrue(pEditor->GetOutput()->NumFaces() < iFaces / 3);
	AssertInt(0, CountMeshOpenEdges(&pEditor->GetOutput()));
	pRock->SetCoarse(false);
	iStop = 0;
	pRock->SetStop(&iStop);
	pEditor->mcModifiers.Touch();
	AssertInt(iFaces, pEditor->GetOutput()->NumFaces());
	AtomicStore(&iStop, 1);
	pEditor->mcModifiers.Touch();
	AssertInt(0, pEditor->GetOutput()->NumFaces());
	pRock->SetStop(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Seconds to make a rock and its faces, for each roughness and detail:
// run when ROCK_REPORT is set.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRockReport(void)
{
	Ptr<CMeshRock>	pRock;
	Ptr<CMesh>		pMesh;
	CTimer			cTimer;
	int32			iDetail;
	int32			iRough;
	int32			iCoarse;

	printf("\nDetail  Roughness  Coarse     Faces    Seconds\n");
	for (iDetail = 24; iDetail <= 96; iDetail *= 2)
	{
		for (iRough = 0; iRough <= 2; iRough++)
		{
			for (iCoarse = 1; iCoarse >= 0; iCoarse--)
			{
				pRock = OPMalloc<CMeshRock>();
				pRock->SetParameterValue(MRS_Detail, iDetail);
				pRock->SetParameterValue(MRS_Roughness, iRough * 0.5);
				pRock->SetCoarse(iCoarse == 1);
				cTimer.Init();
				pMesh = TestMeshRockMake(pRock);
				cTimer.Update();
				printf("%6d %10.1f %7d %9d %10.3f\n", iDetail, iRough * 0.5, iCoarse, pMesh->NumFaces(), cTimer.GetUpdateTimeInSeconds());
				ObjectsFlush();
			}
		}
	}
	cTimer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshRock(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshRockWhole();
	ObjectsFlush();
	TestMeshRockSame();
	ObjectsFlush();
	TestMeshRockSettings();
	ObjectsFlush();
	TestMeshRockGradient();
	ObjectsFlush();
	TestMeshRockCoarse();
	if (getenv("ROCK_REPORT") != NULL)
	{
		ObjectsFlush();
		TestMeshRockReport();
	}
	ObjectsKill();
	DataIOKill();

	TestStatistics();
}

