#include <math.h>
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Float64Vec3.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/MeshModifierStack.h"
#include "SupportLib/MeshUVMeasures.h"
#include "SupportLib/MeshWeldCorners.h"
#include "TestLib/Assert.h"


#define TEST_MESH_EDGE_COLLAPSE_GREY	0
#define TEST_MESH_EDGE_COLLAPSE_DARK	1


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshEdgeCollapseNewMesh(void)
{
	Ptr<CMesh>	pMesh;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->mcColours.mbInUse = true;
	pMesh->mcColours.mcColours.Add(0xFF808080);
	pMesh->mcColours.mcColours.Add(0xFF404040);
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseAddFace(CMesh* pcMesh, int iCorner1, int iCorner2, int iCorner3, int iColour)
{
	CMFRet	r;
	int		i;

	r = pcMesh->AddFace(iCorner1, iCorner2, iCorner3);
	for (i = 0; i < NUM_FACE_CORNERS; i++)
	{
		pcMesh->mcColours.mcFaces.Get(r.miFirstFace)->aiCornerColours[i] = iColour;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flat grid facing up at z, of iCells x iCells squares fCell wide, of one
// colour or of iColour2 from iColourColumn along.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseAddGrid(CMesh* pcMesh, int iCells, float32 fCell, float32 fZ, int iColour, int iColour2, int iColourColumn)
{
	int	iFirst;
	int	x;
	int	y;
	int	iRow;
	int	iFaceColour;

	iFirst = pcMesh->NumCorners();
	iRow = iCells + 1;
	for (y = 0; y <= iCells; y++)
	{
		for (x = 0; x <= iCells; x++)
		{
			pcMesh->AddCorner((float32)x * fCell, (float32)y * fCell, fZ);
		}
	}
	for (y = 0; y < iCells; y++)
	{
		for (x = 0; x < iCells; x++)
		{
			iFaceColour = (x >= iColourColumn) ? iColour2 : iColour;
			TestMeshEdgeCollapseAddFace(pcMesh, iFirst + y * iRow + x, iFirst + y * iRow + x + 1, iFirst + y * iRow + x + iRow + 1, iFaceColour);
			TestMeshEdgeCollapseAddFace(pcMesh, iFirst + y * iRow + x, iFirst + y * iRow + x + iRow + 1, iFirst + y * iRow + x + iRow, iFaceColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshEdgeCollapseOutput(CMeshModifierStack* pcStack, Ptr<CMesh> pSource, float32 fMaxError, float32 fMaxWeightChange = 0.0f, float32 fUVWeight = 0.0f, float32 fNormalWeight = 0.0f)
{
	pcStack->Init(pSource);
	pcStack->AddModifier<CMeshEdgeCollapse>(fMaxError, fMaxWeightChange, fUVWeight, fNormalWeight);
	return pcStack->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseFaceArea(CMesh* pcMesh, int iFace)
{
	SFloat32Vec3*	psA;
	SFloat32Vec3*	psB;
	SFloat32Vec3*	psC;
	int*			piCorners;
	float64			fX;
	float64			fY;
	float64			fZ;

	piCorners = pcMesh->GetFaceCorners(iFace);
	psA = pcMesh->GetPosition(piCorners[0]);
	psB = pcMesh->GetPosition(piCorners[1]);
	psC = pcMesh->GetPosition(piCorners[2]);
	fX = ((float64)psB->y - psA->y) * ((float64)psC->z - psA->z) - ((float64)psB->z - psA->z) * ((float64)psC->y - psA->y);
	fY = ((float64)psB->z - psA->z) * ((float64)psC->x - psA->x) - ((float64)psB->x - psA->x) * ((float64)psC->z - psA->z);
	fZ = ((float64)psB->x - psA->x) * ((float64)psC->y - psA->y) - ((float64)psB->y - psA->y) * ((float64)psC->x - psA->x);
	return sqrt(fX * fX + fY * fY + fZ * fZ) * 0.5;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseArea(CMesh* pcMesh)
{
	float64	fArea;
	int		i;

	fArea = 0.0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		fArea += TestMeshEdgeCollapseFaceArea(pcMesh, i);
	}
	return fArea;
}


//////////////////////////////////////////////////////////////////////////
//
// The volume inside a closed mesh whose faces face outwards.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseVolume(CMesh* pcMesh)
{
	SFloat32Vec3*	psA;
	SFloat32Vec3*	psB;
	SFloat32Vec3*	psC;
	int*			piCorners;
	float64			fVolume;
	int				i;

	fVolume = 0.0;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		psA = pcMesh->GetPosition(piCorners[0]);
		psB = pcMesh->GetPosition(piCorners[1]);
		psC = pcMesh->GetPosition(piCorners[2]);
		fVolume += (float64)psA->x * ((float64)psB->y * psC->z - (float64)psB->z * psC->y);
		fVolume += (float64)psA->y * ((float64)psB->z * psC->x - (float64)psB->x * psC->z);
		fVolume += (float64)psA->z * ((float64)psB->x * psC->y - (float64)psB->y * psC->x);
	}
	return fVolume / 6.0;
}


//////////////////////////////////////////////////////////////////////////
//
// The distance from a point to a triangle.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseDistance(SFloat64Vec3* psP, SFloat64Vec3* psA, SFloat64Vec3* psB, SFloat64Vec3* psC)
{
	SFloat64Vec3	sAB;
	SFloat64Vec3	sAC;
	SFloat64Vec3	sAP;
	SFloat64Vec3	sClosest;
	SFloat64Vec3	sDifference;
	float64			fD1;
	float64			fD2;
	float64			fD3;
	float64			fD4;
	float64			fD5;
	float64			fD6;
	float64			fVA;
	float64			fVB;
	float64			fVC;
	float64			fV;
	float64			fW;
	float64			fDenominator;

	Float64Vec3Subtract(&sAB, psB, psA);
	Float64Vec3Subtract(&sAC, psC, psA);
	Float64Vec3Subtract(&sAP, psP, psA);
	fD1 = Float64Vec3Dot(&sAB, &sAP);
	fD2 = Float64Vec3Dot(&sAC, &sAP);
	Float64Vec3Subtract(&sAP, psP, psB);
	fD3 = Float64Vec3Dot(&sAB, &sAP);
	fD4 = Float64Vec3Dot(&sAC, &sAP);
	Float64Vec3Subtract(&sAP, psP, psC);
	fD5 = Float64Vec3Dot(&sAB, &sAP);
	fD6 = Float64Vec3Dot(&sAC, &sAP);

	fVC = fD1 * fD4 - fD3 * fD2;
	fVB = fD5 * fD2 - fD1 * fD6;
	fVA = fD3 * fD6 - fD5 * fD4;

	if ((fD1 <= 0.0) && (fD2 <= 0.0))
	{
		sClosest = *psA;
	}
	else if ((fD3 >= 0.0) && (fD4 <= fD3))
	{
		sClosest = *psB;
	}
	else if ((fD6 >= 0.0) && (fD5 <= fD6))
	{
		sClosest = *psC;
	}
	else if ((fVC <= 0.0) && (fD1 >= 0.0) && (fD3 <= 0.0))
	{
		fV = fD1 / (fD1 - fD3);
		sClosest.Init(psA->x + sAB.x * fV, psA->y + sAB.y * fV, psA->z + sAB.z * fV);
	}
	else if ((fVB <= 0.0) && (fD2 >= 0.0) && (fD6 <= 0.0))
	{
		fW = fD2 / (fD2 - fD6);
		sClosest.Init(psA->x + sAC.x * fW, psA->y + sAC.y * fW, psA->z + sAC.z * fW);
	}
	else if ((fVA <= 0.0) && ((fD4 - fD3) >= 0.0) && ((fD5 - fD6) >= 0.0))
	{
		fW = (fD4 - fD3) / ((fD4 - fD3) + (fD5 - fD6));
		sClosest.Init(psB->x + (psC->x - psB->x) * fW, psB->y + (psC->y - psB->y) * fW, psB->z + (psC->z - psB->z) * fW);
	}
	else
	{
		fDenominator = 1.0 / (fVA + fVB + fVC);
		fV = fVB * fDenominator;
		fW = fVC * fDenominator;
		sClosest.Init(psA->x + sAB.x * fV + sAC.x * fW, psA->y + sAB.y * fV + sAC.y * fW, psA->z + sAB.z * fV + sAC.z * fW);
	}
	Float64Vec3Subtract(&sDifference, psP, &sClosest);
	return sqrt(Float64Vec3Dot(&sDifference, &sDifference));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseCorner(CMesh* pcMesh, int iCorner, SFloat64Vec3* ps)
{
	SFloat32Vec3*	psPosition;

	psPosition = pcMesh->GetPosition(iCorner);
	ps->Init(psPosition->x, psPosition->y, psPosition->z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseMin(float64 fA, float64 fB, float64 fC)
{
	fA = (fB < fA) ? fB : fA;
	return (fC < fA) ? fC : fA;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseMax(float64 fA, float64 fB, float64 fC)
{
	fA = (fB > fA) ? fB : fA;
	return (fC > fA) ? fC : fA;
}


//The box around a mesh's face, made once for every point measured against it.  Its corners stay in the mesh, so a
//mesh of hundreds of faces still fits in a W65C816 array (under 64KB).
struct STestMeshEdgeCollapseFace
{
	SFloat64Vec3	sMin;
	SFloat64Vec3	sMax;
	int				aiCorners[NUM_FACE_CORNERS];
};


typedef CArrayTemplate<STestMeshEdgeCollapseFace>	CArrayTestMeshEdgeCollapseFace;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseFaces(CMesh* pcMesh, CArrayTestMeshEdgeCollapseFace* pasFaces)
{
	STestMeshEdgeCollapseFace*	psFace;
	SFloat64Vec3				sA;
	SFloat64Vec3				sB;
	SFloat64Vec3				sC;
	int*						piCorners;
	int							i;
	int							j;

	pasFaces->Init();
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		piCorners = pcMesh->GetFaceCorners(i);
		psFace = pasFaces->Add();
		for (j = 0; j < NUM_FACE_CORNERS; j++)
		{
			psFace->aiCorners[j] = piCorners[j];
		}
		TestMeshEdgeCollapseCorner(pcMesh, piCorners[0], &sA);
		TestMeshEdgeCollapseCorner(pcMesh, piCorners[1], &sB);
		TestMeshEdgeCollapseCorner(pcMesh, piCorners[2], &sC);
		psFace->sMin.Init(TestMeshEdgeCollapseMin(sA.x, sB.x, sC.x), TestMeshEdgeCollapseMin(sA.y, sB.y, sC.y), TestMeshEdgeCollapseMin(sA.z, sB.z, sC.z));
		psFace->sMax.Init(TestMeshEdgeCollapseMax(sA.x, sB.x, sC.x), TestMeshEdgeCollapseMax(sA.y, sB.y, sC.y), TestMeshEdgeCollapseMax(sA.z, sB.z, sC.z));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseDistanceToFace(SFloat64Vec3* psPoint, CMesh* pcMesh, STestMeshEdgeCollapseFace* psFace)
{
	SFloat64Vec3	sA;
	SFloat64Vec3	sB;
	SFloat64Vec3	sC;

	TestMeshEdgeCollapseCorner(pcMesh, psFace->aiCorners[0], &sA);
	TestMeshEdgeCollapseCorner(pcMesh, psFace->aiCorners[1], &sB);
	TestMeshEdgeCollapseCorner(pcMesh, psFace->aiCorners[2], &sC);
	return TestMeshEdgeCollapseDistance(psPoint, &sA, &sB, &sC);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a point is from the nearest of pcMesh's faces, or a distance no
// more than fEnough once a face is that near (the point then can't be the
// furthest).  *puiNearest is the face tried first, the last point's
// nearest, which is usually near this one too, and is given this point's.
// A face further away on one axis than the nearest so far is passed over, as
// working out its distance is slow in soft float.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseDistanceToMesh(SFloat64Vec3* psPoint, CMesh* pcMesh, CArrayTestMeshEdgeCollapseFace* pasFaces, float64 fEnough, size* puiNearest)
{
	STestMeshEdgeCollapseFace*	psFace;
	float64						fBest;
	float64						fDistance;
	size						ui;

	if (pasFaces->NumElements() == 0)
	{
		return 1e30;
	}
	fBest = TestMeshEdgeCollapseDistanceToFace(psPoint, pcMesh, pasFaces->Get(*puiNearest));
	for (ui = 0; (ui < pasFaces->NumElements()) && (fBest > fEnough); ui++)
	{
		psFace = pasFaces->Get(ui);
		if ((ui == *puiNearest) ||
			(psFace->sMin.x - psPoint->x >= fBest) || (psPoint->x - psFace->sMax.x >= fBest) ||
			(psFace->sMin.y - psPoint->y >= fBest) || (psPoint->y - psFace->sMax.y >= fBest) ||
			(psFace->sMin.z - psPoint->z >= fBest) || (psPoint->z - psFace->sMax.z >= fBest))
		{
			continue;
		}
		fDistance = TestMeshEdgeCollapseDistanceToFace(psPoint, pcMesh, psFace);
		if (fDistance < fBest)
		{
			fBest = fDistance;
			*puiNearest = ui;
		}
	}
	return fBest;
}


//////////////////////////////////////////////////////////////////////////
//
// How far any corner or the middle of any face of one mesh is from the other.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseFurthest(CMesh* pcFrom, CMesh* pcTo)
{
	CArrayTestMeshEdgeCollapseFace	asTo;
	SFloat64Vec3					sA;
	SFloat64Vec3					sB;
	SFloat64Vec3					sC;
	SFloat64Vec3					sMiddle;
	int*							piCorners;
	float64							fFurthest;
	float64							fDistance;
	int								i;
	size							uiNearest;

	TestMeshEdgeCollapseFaces(pcTo, &asTo);
	fFurthest = 0.0;
	uiNearest = 0;
	for (i = 0; i < pcFrom->NumFaces(); i++)
	{
		piCorners = pcFrom->GetFaceCorners(i);
		TestMeshEdgeCollapseCorner(pcFrom, piCorners[0], &sA);
		TestMeshEdgeCollapseCorner(pcFrom, piCorners[1], &sB);
		TestMeshEdgeCollapseCorner(pcFrom, piCorners[2], &sC);
		sMiddle.Init((sA.x + sB.x + sC.x) / 3.0, (sA.y + sB.y + sC.y) / 3.0, (sA.z + sB.z + sC.z) / 3.0);

		fDistance = TestMeshEdgeCollapseDistanceToMesh(&sA, pcTo, &asTo, fFurthest, &uiNearest);
		fFurthest = (fDistance > fFurthest) ? fDistance : fFurthest;
		fDistance = TestMeshEdgeCollapseDistanceToMesh(&sMiddle, pcTo, &asTo, fFurthest, &uiNearest);
		fFurthest = (fDistance > fFurthest) ? fDistance : fFurthest;
	}
	asTo.Kill();
	return fFurthest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestMeshEdgeCollapseHasCorner(CMesh* pcMesh, float32 x, float32 y, float32 z, float32 fTolerance)
{
	SFloat32Vec3*	psPosition;
	int				i;

	for (i = 0; i < pcMesh->NumCorners(); i++)
	{
		psPosition = pcMesh->GetPosition(i);
		if ((fabsf(psPosition->x - x) <= fTolerance) && (fabsf(psPosition->y - y) <= fTolerance) && (fabsf(psPosition->z - z) <= fTolerance))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A flat grid has only its outline to keep.  It keeps that and covers what it
// did, and nothing changes in the source.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseFlat(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	int					i;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 12, 10, 5, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 12);

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertInt(169, pSource->NumCorners());
	AssertInt(288, pSource->NumFaces());
	AssertFalse(pSource->GetConnectivity()->IsGenerated());
	AssertFloat(10, pSource->GetPosition(1)->x, 3);

	AssertTrue(pOutput->NumFaces() <= 30);  //How close it gets depends on rounding, so it isn't the same on every CPU.
	AssertFalse(pOutput->GetConnectivity()->IsGenerated());
	AssertTrue(fabs(TestMeshEdgeCollapseArea(&pOutput) - 14400.0) <= 0.1 * 480.0);  //It can move that far around its outline.
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 0, 0, 5, 0.1f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 120, 0, 5, 0.1f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 120, 120, 5, 0.1f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 0, 120, 5, 0.1f));
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		AssertFloat(5, pOutput->GetPosition(i)->z, 3);
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One side of a box 10 wide, of 5 x 5 squares with corners of its own.  U and
// V are its two directions, which cross to point out of the box, and it starts
// at O.  All are in tens.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseAddSide(CMesh* pcMesh, int iUX, int iUY, int iUZ, int iVX, int iVY, int iVZ, int iOX, int iOY, int iOZ)
{
	int	iFirst;
	int	x;
	int	y;

	iFirst = pcMesh->NumCorners();
	for (y = 0; y <= 5; y++)
	{
		for (x = 0; x <= 5; x++)
		{
			pcMesh->AddCorner((float32)(iUX * x * 2 + iVX * y * 2 + iOX * 10), (float32)(iUY * x * 2 + iVY * y * 2 + iOY * 10), (float32)(iUZ * x * 2 + iVZ * y * 2 + iOZ * 10));
		}
	}
	for (y = 0; y < 5; y++)
	{
		for (x = 0; x < 5; x++)
		{
			TestMeshEdgeCollapseAddFace(pcMesh, iFirst + y * 6 + x, iFirst + y * 6 + x + 1, iFirst + y * 6 + x + 7, TEST_MESH_EDGE_COLLAPSE_GREY);
			TestMeshEdgeCollapseAddFace(pcMesh, iFirst + y * 6 + x, iFirst + y * 6 + x + 7, iFirst + y * 6 + x + 6, TEST_MESH_EDGE_COLLAPSE_GREY);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box exported as separate sides: welded, it comes down to about a box, with
// sharp corners and the same volume.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseBox(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	float64				fVolume;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddSide(&pSource, 0, 1, 0, 1, 0, 0, 0, 0, 0);
	TestMeshEdgeCollapseAddSide(&pSource, 1, 0, 0, 0, 1, 0, 0, 0, 1);
	TestMeshEdgeCollapseAddSide(&pSource, 0, 0, 1, 0, 1, 0, 0, 0, 0);
	TestMeshEdgeCollapseAddSide(&pSource, 0, 1, 0, 0, 0, 1, 1, 0, 0);
	TestMeshEdgeCollapseAddSide(&pSource, 1, 0, 0, 0, 0, 1, 0, 0, 0);
	TestMeshEdgeCollapseAddSide(&pSource, 0, 0, 1, 1, 0, 0, 0, 1, 0);

	cStack.Init(pSource);
	cStack.AddModifier<CMeshWeldCorners>();
	cStack.AddModifier<CMeshEdgeCollapse>(0.01f, 0.0f, 0.0f, 0.0f);
	pOutput = cStack.GetOutput();

	AssertInt(300, pSource->NumFaces());
	AssertTrue(pOutput->NumFaces() >= 12);
	AssertTrue(pOutput->NumFaces() <= 60);
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 0, 0, 0, 0.01f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 10, 0, 0, 0.01f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 0, 10, 0, 0.01f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 0, 0, 10, 0.01f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 10, 10, 10, 0.01f));

	fVolume = TestMeshEdgeCollapseVolume(&pOutput);
	AssertTrue(fVolume > 999.0);
	AssertTrue(fVolume < 1001.0);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 0.01);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pOutput, &pSource) <= 0.01);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tube made of far more faces than its curve needs loses most of them and
// stays within about the error of the tube it was.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseCurve(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	int					iAround;
	int					iAlong;
	int					i;
	int					j;
	int					iNext;
	float32				fAngle;
	SFloat32Vec3*		psPosition;
	float32				fRadius;

	pSource = TestMeshEdgeCollapseNewMesh();
	iAround = 48;
	iAlong = 6;
	for (j = 0; j <= iAlong; j++)
	{
		for (i = 0; i < iAround; i++)
		{
			fAngle = (float32)i * 6.28318530718f / (float32)iAround;
			pSource->AddCorner(10.0f * cosf(fAngle), 10.0f * sinf(fAngle), (float32)j * 4.0f);
		}
	}
	for (j = 0; j < iAlong; j++)
	{
		for (i = 0; i < iAround; i++)
		{
			iNext = (i + 1) % iAround;
			TestMeshEdgeCollapseAddFace(&pSource, j * iAround + i, j * iAround + iNext, (j + 1) * iAround + iNext, TEST_MESH_EDGE_COLLAPSE_GREY);
			TestMeshEdgeCollapseAddFace(&pSource, j * iAround + i, (j + 1) * iAround + iNext, (j + 1) * iAround + i, TEST_MESH_EDGE_COLLAPSE_GREY);
		}
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 2);
	AssertTrue(pOutput->NumFaces() > 12);
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		psPosition = pOutput->GetPosition(i);
		fRadius = sqrtf(psPosition->x * psPosition->x + psPosition->y * psPosition->y);
		AssertTrue(fabsf(fRadius - 10.0f) <= 0.1f);
		AssertTrue((psPosition->z >= -0.1f) && (psPosition->z <= (float32)iAlong * 4.0f + 0.1f));
	}
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 0.2);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pOutput, &pSource) <= 0.2);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tiny spike has almost no area of a large plate's, but it's still there, as
// a corner's error doesn't depend on how big its faces are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsSmallFeature(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	int					iCentre;
	int					iApex;
	int					iRow;
	int					iFirstOfSquare;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);

	//The two faces of the grid's middle square become four, around a corner raised over it.
	iRow = 11;
	iCentre = 5 * iRow + 5;
	iApex = pSource->NumCorners();
	pSource->AddCorner(55.0f, 55.0f, 1.0f);
	iFirstOfSquare = (5 * 10 + 5) * 2;
	pSource->GetFaceCorners(iFirstOfSquare)[2] = iApex;
	pSource->GetFaceCorners(iFirstOfSquare + 1)[1] = iApex;
	TestMeshEdgeCollapseAddFace(&pSource, iCentre + 1, iCentre + iRow + 1, iApex, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, iCentre + iRow + 1, iCentre + iRow, iApex, TEST_MESH_EDGE_COLLAPSE_GREY);

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 55, 55, 1, 0.1f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 0, 0, 0, 0.1f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 100, 100, 0, 0.1f));
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two layers a hair apart, as a board's copper and solder mask are, don't touch
// so they stay that hair apart, however much error is allowed.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsLayers(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat32Vec3*		psPosition;
	int					i;
	int					iLow;
	int					iHigh;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0.05f, TEST_MESH_EDGE_COLLAPSE_DARK, TEST_MESH_EDGE_COLLAPSE_DARK, 10);

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 1.0f);

	AssertTrue(pOutput->NumFaces() < 16);
	iLow = 0;
	iHigh = 0;
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		psPosition = pOutput->GetPosition(i);
		if (fabsf(psPosition->z) <= 0.0001f)
		{
			iLow++;
		}
		else if (fabsf(psPosition->z - 0.05f) <= 0.0001f)
		{
			iHigh++;
		}
	}
	AssertInt(pOutput->NumCorners(), iLow + iHigh);
	AssertTrue(iLow >= 3);
	AssertTrue(iHigh >= 3);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Faces of two colours on the same corners keep the line between the colours.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsColourEdge(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	float64				afArea[2];
	int					i;
	int					iColour;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_DARK, 3);

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	afArea[0] = 0.0;
	afArea[1] = 0.0;
	for (i = 0; i < pOutput->NumFaces(); i++)
	{
		iColour = pOutput->mcColours.mcFaces.Get(i)->aiCornerColours[0];
		afArea[iColour] += TestMeshEdgeCollapseFaceArea(&pOutput, i);
	}
	AssertTrue(fabs(afArea[TEST_MESH_EDGE_COLLAPSE_GREY] - 30.0 * 100.0) < 40.0);
	AssertTrue(fabs(afArea[TEST_MESH_EDGE_COLLAPSE_DARK] - 70.0 * 100.0) < 40.0);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A closed part can't collapse to nothing however much error is allowed, and an
// edge on three faces doesn't upset it.  Corners too far apart to join come
// back as the mesh itself.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseStops(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;

	pSource = TestMeshEdgeCollapseNewMesh();
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(10, 0, 0);
	pSource->AddCorner(0, 10, 0);
	pSource->AddCorner(0, 0, 10);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 2, 1, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 1, 3, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 3, 2, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 1, 2, 3, TEST_MESH_EDGE_COLLAPSE_GREY);
	AssertTrue(TestMeshEdgeCollapseOutput(&cStack, pSource, 1000.0f) == pSource);
	cStack.Kill();

	pSource = TestMeshEdgeCollapseNewMesh();
	pSource->AddCorner(0, 0, 0);
	pSource->AddCorner(10, 0, 0);
	pSource->AddCorner(5, 10, 0);
	pSource->AddCorner(5, -10, 0);
	pSource->AddCorner(5, 0, 10);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 1, 2, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 1, 0, 3, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 1, 4, TEST_MESH_EDGE_COLLAPSE_GREY);
	AssertTrue(TestMeshEdgeCollapseOutput(&cStack, pSource, 0.01f) == pSource);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The faces that stay keep their names and the normals of their corners, which
// are numbered after the flat normals of the faces that stayed.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SMeshNormalFace*	psNormalFace;
	SFloat32Vec3*		psNormal;
	int					i;
	int					k;
	int					iNormal;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_DARK, TEST_MESH_EDGE_COLLAPSE_DARK, 10);
	iNormal = (int)pSource->mcNormals.mcNormals.NumElements();
	pSource->AddNormal(0, 0.6f, 0.8f);
	for (i = 0; i < pSource->NumFaces(); i++)
	{
		pSource->SetFaceName(i, 7);
		psNormalFace = pSource->mcNormals.mcFaces.Get(i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psNormalFace->aiCornerNormals[k] = iNormal;
		}
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces());
	AssertInt(pOutput->NumFaces() + 1, (int)pOutput->mcNormals.mcNormals.NumElements());
	for (i = 0; i < pOutput->NumFaces(); i++)
	{
		AssertInt(7, pOutput->GetFaceName(i));
		AssertInt(TEST_MESH_EDGE_COLLAPSE_DARK, pOutput->mcColours.mcFaces.Get(i)->aiCornerColours[0]);
		psNormalFace = pOutput->mcNormals.mcFaces.Get(i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pOutput->NumFaces(), psNormalFace->aiCornerNormals[k]);
		}
		psNormal = pOutput->mcNormals.mcNormals.Get(pOutput->NumFaces());
		AssertFloat(0.6f, psNormal->y, 3);
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each time starts from the source and comes to exactly the same mesh.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseAgain(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pFirst;
	Ptr<CMesh>			pSecond;
	SFloat32Vec3*		psFirst;
	SFloat32Vec3*		psSecond;
	int					i;
	int					k;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 8, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_DARK, 3);

	pFirst = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);
	cStack.Touch();
	pSecond = cStack.GetOutput();

	AssertFalse(pFirst == pSecond);
	AssertInt(pFirst->NumCorners(), pSecond->NumCorners());
	AssertInt(pFirst->NumFaces(), pSecond->NumFaces());
	for (i = 0; i < pFirst->NumCorners(); i++)
	{
		psFirst = pFirst->GetPosition(i);
		psSecond = pSecond->GetPosition(i);
		AssertTrue((psFirst->x == psSecond->x) && (psFirst->y == psSecond->y) && (psFirst->z == psSecond->z));
	}
	for (i = 0; i < pFirst->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pFirst->GetFaceCorners(i)[k], pSecond->GetFaceCorners(i)[k]);
		}
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tube along x, iLength rings of iSides corners fRadius from the axis,
// fLength long, open at both ends, skinned to two matrices.  With bStep each
// corner is all matrix 0 before halfway and all matrix 1 from it; otherwise
// matrix 1's weight is how far along it is.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshEdgeCollapseSkinnedTube(int iLength, int iSides, float32 fRadius, float32 fLength, bool bStep)
{
	Ptr<CMesh>		pMesh;
	CMeshSkinVert*	pcVert;
	SSkinWeight*	psWeight;
	float32			fAlong;
	float32			fAngle;
	int				i;
	int				j;
	int				iNext;

	pMesh = TestMeshEdgeCollapseNewMesh();
	pMesh->mcSkin.mbInUse = true;
	for (i = 0; i <= iLength; i++)
	{
		fAlong = (float32)i / (float32)iLength;
		for (j = 0; j < iSides; j++)
		{
			fAngle = (float32)j * 2.0f * N_PI / (float32)iSides;
			pMesh->AddCorner(fAlong * fLength, fRadius * cosf(fAngle), fRadius * sinf(fAngle));
			pcVert = pMesh->mcSkin.mcSkinVerts.Get(pMesh->NumCorners() - 1);
			if (bStep)
			{
				psWeight = pcVert->mcWeights.Add();
				psWeight->fWeight = 1.0f;
				psWeight->iMatrix = (i * 2 < iLength) ? 0 : 1;
			}
			else
			{
				psWeight = pcVert->mcWeights.Add();
				psWeight->fWeight = 1.0f - fAlong;
				psWeight->iMatrix = 0;
				psWeight = pcVert->mcWeights.Add();
				psWeight->fWeight = fAlong;
				psWeight->iMatrix = 1;
				pcVert->SortSkinWeights();
			}
		}
	}
	for (i = 0; i < iLength; i++)
	{
		for (j = 0; j < iSides; j++)
		{
			iNext = (j + 1) % iSides;
			TestMeshEdgeCollapseAddFace(&pMesh, i * iSides + j, (i + 1) * iSides + j, (i + 1) * iSides + iNext, TEST_MESH_EDGE_COLLAPSE_GREY);
			TestMeshEdgeCollapseAddFace(&pMesh, i * iSides + j, (i + 1) * iSides + iNext, i * iSides + iNext, TEST_MESH_EDGE_COLLAPSE_GREY);
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// A corner's weight on a matrix, 0 if it has none.
//
//////////////////////////////////////////////////////////////////////////
static float32 TestMeshEdgeCollapseWeight(CMeshSkinVert* pcVert, int iMatrix)
{
	size	i;

	for (i = 0; i < pcVert->mcWeights.NumElements(); i++)
	{
		if (pcVert->mcWeights.Get(i)->iMatrix == iMatrix)
		{
			return pcVert->mcWeights.Get(i)->fWeight;
		}
	}
	return 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Weights add up to one, largest first, and none is 0.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseAssertWeights(CMeshSkinVert* pcVert)
{
	float32	fTotal;
	size	i;

	fTotal = 0.0f;
	for (i = 0; i < pcVert->mcWeights.NumElements(); i++)
	{
		AssertTrue(pcVert->mcWeights.Get(i)->fWeight > 0.0f);
		if (i > 0)
		{
			AssertTrue(pcVert->mcWeights.Get(i - 1)->fWeight >= pcVert->mcWeights.Get(i)->fWeight);
		}
		fTotal += pcVert->mcWeights.Get(i)->fWeight;
	}
	AssertFloat(1.0f, fTotal, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Along a tube whose weights change evenly along it, corners join, and those
// at new places get weights mixed as they were there: still even along it.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseMixesWeights(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshSkinVert*		pcVert;
	float32				fAlong;
	int					i;

	pSource = TestMeshEdgeCollapseSkinnedTube(20, 8, 10.0f, 100.0f, false);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.5f, 2.0f);

	AssertTrue(pOutput->mcSkin.InUse());
	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 2);
	AssertLSize(pOutput->NumCorners(), pOutput->mcSkin.mcSkinVerts.NumElements());
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		pcVert = pOutput->mcSkin.mcSkinVerts.Get(i);
		TestMeshEdgeCollapseAssertWeights(pcVert);
		fAlong = pOutput->GetPosition(i)->x / 100.0f;
		AssertFloat(fAlong, TestMeshEdgeCollapseWeight(pcVert, 1), 2);
		AssertFloat(1.0f - fAlong, TestMeshEdgeCollapseWeight(pcVert, 0), 2);
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tube whose weights change at once halfway keeps the rings either side of
// the change where they are: they can't join each other, and nor can either
// move, as the weights where it was would then be mixed.  Each corner is all
// of one matrix, that of its side.  Allowed that much change, they join.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsJoint(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshSkinVert*		pcVert;
	SSkinWeight*		psWeight;
	float32				fAngle;
	int					iNumKept;
	int					i;
	int					j;

	pSource = TestMeshEdgeCollapseSkinnedTube(20, 8, 10.0f, 100.0f, true);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.5f, 0.5f);
	AssertTrue(pOutput->NumFaces() < pSource->NumFaces());
	iNumKept = pOutput->NumFaces();
	for (j = 0; j < 8; j++)
	{
		fAngle = (float32)j * 2.0f * N_PI / 8.0f;
		AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 45.0f, 10.0f * cosf(fAngle), 10.0f * sinf(fAngle), 0.001f));
		AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 50.0f, 10.0f * cosf(fAngle), 10.0f * sinf(fAngle), 0.001f));
	}
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		pcVert = pOutput->mcSkin.mcSkinVerts.Get(i);
		AssertSize(1, pcVert->mcWeights.NumElements());
		psWeight = pcVert->mcWeights.Get(0);
		AssertFloat(1.0f, psWeight->fWeight, 4);
		if (psWeight->iMatrix == 0)
		{
			AssertTrue(pOutput->GetPosition(i)->x <= 45.001f);
		}
		else
		{
			AssertTrue(pOutput->GetPosition(i)->x >= 49.999f);
		}
	}
	cStack.Kill();

	pSource = TestMeshEdgeCollapseSkinnedTube(20, 8, 10.0f, 100.0f, true);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.5f, 2.0f);
	AssertTrue(pOutput->NumFaces() < iNumKept);
	for (i = 0; i < pOutput->NumCorners(); i++)
	{
		TestMeshEdgeCollapseAssertWeights(pOutput->mcSkin.mcSkinVerts.Get(i));
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Faces of two materials on the same corners keep the line between them, and
// each its material.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsMaterialEdge(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	Ptr<CMaterial>		pFirst;
	Ptr<CMaterial>		pSecond;
	float64				afArea[2];
	int					i;
	int					iSlot;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	pFirst = OPMalloc<CMaterial>();
	pSecond = OPMalloc<CMaterial>();
	pSource->mcMaterials.mbInUse = true;
	pSource->mcMaterials.mapMaterials.Add(pFirst);
	pSource->mcMaterials.mapMaterials.Add(pSecond);
	for (i = 0; i < pSource->NumFaces(); i++)
	{
		//Two faces a square, ten squares a row.
		pSource->mcMaterials.mcFaces.SetValue(i, ((i / 2) % 10 >= 3) ? 1 : 0);
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	AssertSize(2, pOutput->mcMaterials.mapMaterials.NumElements());
	AssertTrue(pOutput->mcMaterials.mapMaterials.Get(1) == pSecond);
	afArea[0] = 0.0;
	afArea[1] = 0.0;
	for (i = 0; i < pOutput->NumFaces(); i++)
	{
		iSlot = pOutput->mcMaterials.mcFaces.GetValue(i);
		afArea[iSlot] += TestMeshEdgeCollapseFaceArea(&pOutput, i);
	}
	AssertTrue(fabs(afArea[0] - 30.0 * 100.0) < 40.0);
	AssertTrue(fabs(afArea[1] - 70.0 * 100.0) < 40.0);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Gives every face of a flat mesh a UV in layer uiLayer at each corner, its
// own: its position over a hundred, plus fOffset for a face right of fSplit.
// With bRightTextured false a face right of fSplit has none.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseSetUVs(CMesh* pcMesh, size uiLayer, float32 fSplit, float32 fOffset, bool bRightTextured)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;
	SFloat32Vec3*	psPosition;
	int*			piCorners;
	float32			fCentre;
	bool			bRight;
	int				iFace;
	int				k;

	pcMesh->mcUVs.mbInUse = true;
	while (pcMesh->mcUVs.mcLayers.NumElements() <= uiLayer)
	{
		pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	}
	pcLayer = pcMesh->mcUVs.mcLayers.Get(uiLayer);
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		fCentre = (pcMesh->GetPosition(piCorners[0])->x + pcMesh->GetPosition(piCorners[1])->x + pcMesh->GetPosition(piCorners[2])->x) / 3.0f;
		bRight = (fCentre > fSplit);
		if (bRight && !bRightTextured)
		{
			continue;
		}
		psUVFace = pcLayer->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pcMesh->GetPosition(piCorners[k]);
			psUVFace->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pcMesh->AddUV(psPosition->x * 0.01f + (bRight ? fOffset : 0.0f), psPosition->y * 0.01f, uiLayer);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether no face of a flat mesh has corners both sides of fSplit, and every
// face corner's UV in layer uiLayer is its position over a hundred, plus
// fOffset for a face right of fSplit.  Faces right of fSplit have none when
// bRightTextured is false.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseAssertUVs(CMesh* pcMesh, size uiLayer, float32 fSplit, float32 fOffset, bool bRightTextured)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;
	SFloat32Vec3*	psPosition;
	SFloat32Vec2*	psUV;
	int*			piCorners;
	float32			fCentre;
	bool			bRight;
	bool			bLeftCorner;
	bool			bRightCorner;
	int				iFace;
	int				k;

	pcLayer = pcMesh->mcUVs.mcLayers.Get(uiLayer);
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		fCentre = (pcMesh->GetPosition(piCorners[0])->x + pcMesh->GetPosition(piCorners[1])->x + pcMesh->GetPosition(piCorners[2])->x) / 3.0f;
		bRight = (fCentre > fSplit);
		bLeftCorner = false;
		bRightCorner = false;
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pcMesh->GetPosition(piCorners[k]);
			bLeftCorner |= (psPosition->x < fSplit - 0.001f);
			bRightCorner |= (psPosition->x > fSplit + 0.001f);
		}
		AssertFalse(bLeftCorner && bRightCorner);

		psUVFace = pcLayer->mcFaces.Get(iFace);
		if (bRight && !bRightTextured)
		{
			AssertInt(-1, psUVFace->aiUVs[0]);
			continue;
		}
		AssertTrue(psUVFace->aiUVs[0] >= 0);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pcMesh->GetPosition(piCorners[k]);
			psUV = pcLayer->mcUVs.Get(psUVFace->aiUVs[k]);
			AssertFloat(psPosition->x * 0.01f + (bRight ? fOffset : 0.0f), psUV->x, 4);
			AssertFloat(psPosition->y * 0.01f, psUV->y, 4);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flat grid whose UVs are its positions scaled.  The mapping is the same
// everywhere, so however its corners move, each keeps the UV of where it is.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsUVs(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	TestMeshEdgeCollapseSetUVs(&pSource, 0, 1000.0f, 0.0f, true);

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	AssertTrue(pOutput->mcUVs.InUse());
	AssertSize(1, pOutput->mcUVs.mcLayers.NumElements());
	TestMeshEdgeCollapseAssertUVs(&pOutput, 0, 1000.0f, 0.0f, true);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 0.1);
	TestMeshEdgeCollapseAssertUVs(&pSource, 0, 1000.0f, 0.0f, true);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same grid in two charts, cut down the middle, the right one's UVs
// moved.  The seam stays where it was: no face crosses it, and each side
// keeps its own mapping.  Two UV layers cut in different places keep both
// seams, and the border between textured faces and those with none stays.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsUVSeams(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	TestMeshEdgeCollapseSetUVs(&pSource, 0, 50.0f, 2.0f, true);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);
	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	TestMeshEdgeCollapseAssertUVs(&pOutput, 0, 50.0f, 2.0f, true);
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 50.0f, 0.0f, 0.0f, 0.0f));
	AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, 50.0f, 100.0f, 0.0f, 0.0f));
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 0.1);
	cStack.Kill();

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	TestMeshEdgeCollapseSetUVs(&pSource, 0, 30.0f, 2.0f, true);
	TestMeshEdgeCollapseSetUVs(&pSource, 1, 70.0f, 3.0f, true);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);
	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 2);
	AssertSize(2, pOutput->mcUVs.mcLayers.NumElements());
	TestMeshEdgeCollapseAssertUVs(&pOutput, 0, 30.0f, 2.0f, true);
	TestMeshEdgeCollapseAssertUVs(&pOutput, 1, 70.0f, 3.0f, true);
	cStack.Kill();

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	TestMeshEdgeCollapseSetUVs(&pSource, 0, 50.0f, 0.0f, false);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);
	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	TestMeshEdgeCollapseAssertUVs(&pOutput, 0, 50.0f, 0.0f, false);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two face corners have the same UV in layer 0, by value.
//
//////////////////////////////////////////////////////////////////////////
static bool TestMeshEdgeCollapseSameUV(CMesh* pcMesh, int iFace1, int iCorner1, int iFace2, int iCorner2)
{
	CMeshUVLayer*	pcLayer;
	SFloat32Vec2*	psUV1;
	SFloat32Vec2*	psUV2;

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	psUV1 = pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace1)->aiUVs[iCorner1]);
	psUV2 = pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace2)->aiUVs[iCorner2]);
	return (psUV1->x == psUV2->x) && (psUV1->y == psUV2->y);
}


//////////////////////////////////////////////////////////////////////////
//
// A flat grid of one chart with a cut from its left edge to its middle along
// y 50: above the cut, the UVs are moved up, by less nearer its end, and by
// none at it.  The last edge of the cut is a seam only at its outer end, so the
// corner at the cut's end can't join the corner before it, or the faces above
// would take those below's UV there.  Where an edge of the output has different
// UVs either side of it at one end, that end is a corner of the cut and the
// edge is along it.  The cut's end, where the UVs are the same, can move along
// it.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsFadingSeam(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVFace;
	SFloat32Vec3*		psPosition;
	SFloat32Vec3*		psA;
	SFloat32Vec3*		psB;
	int*				piCorners1;
	int*				piCorners2;
	float32				fCentre;
	float32				fLift;
	int					iFace1;
	int					iFace2;
	int					iNumSeams;
	int					i;
	int					j;
	int					k;
	int					l;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	pcLayer = pSource->mcUVs.mcLayers.Get(0);
	for (iFace1 = 0; iFace1 < pSource->NumFaces(); iFace1++)
	{
		piCorners1 = pSource->GetFaceCorners(iFace1);
		fCentre = (pSource->GetPosition(piCorners1[0])->y + pSource->GetPosition(piCorners1[1])->y + pSource->GetPosition(piCorners1[2])->y) / 3.0f;
		psUVFace = pcLayer->mcFaces.Get(iFace1);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pSource->GetPosition(piCorners1[k]);
			fLift = ((fCentre > 50.0f) && (psPosition->x < 50.0f)) ? (50.0f - psPosition->x) * 0.002f : 0.0f;
			psUVFace->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pSource->AddUV(psPosition->x * 0.01f, psPosition->y * 0.01f + fLift, 0);
		}
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 2);
	iNumSeams = 0;
	for (iFace1 = 0; iFace1 < pOutput->NumFaces(); iFace1++)
	{
		piCorners1 = pOutput->GetFaceCorners(iFace1);
		for (iFace2 = iFace1 + 1; iFace2 < pOutput->NumFaces(); iFace2++)
		{
			piCorners2 = pOutput->GetFaceCorners(iFace2);
			for (i = 0; i < NUM_FACE_CORNERS; i++)
			{
				for (j = 0; j < NUM_FACE_CORNERS; j++)
				{
					//The edge from i to i + 1 in the first face is from j + 1 to j in the second.
					if ((piCorners1[i] != piCorners2[(j + 1) % NUM_FACE_CORNERS]) || (piCorners1[(i + 1) % NUM_FACE_CORNERS] != piCorners2[j]))
					{
						continue;
					}
					k = (j + 1) % NUM_FACE_CORNERS;
					l = (i + 1) % NUM_FACE_CORNERS;
					psA = pOutput->GetPosition(piCorners1[i]);
					psB = pOutput->GetPosition(piCorners1[l]);
					if (!TestMeshEdgeCollapseSameUV(&pOutput, iFace1, i, iFace2, k))
					{
						iNumSeams++;
						AssertFloat(50.0f, psA->y, 4);
						AssertTrue(psA->x < 50.0f);
						AssertTrue(fabsf(psB->y - 50.0f) <= 0.1f);
					}
					if (!TestMeshEdgeCollapseSameUV(&pOutput, iFace1, l, iFace2, j))
					{
						iNumSeams++;
						AssertFloat(50.0f, psB->y, 4);
						AssertTrue(psB->x < 50.0f);
						AssertTrue(fabsf(psA->y - 50.0f) <= 0.1f);
					}
				}
			}
		}
	}
	AssertTrue(iNumSeams > 0);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A corner at x, y, z: the one there if there is one, else a new one.
//
//////////////////////////////////////////////////////////////////////////
static int TestMeshEdgeCollapseCornerAt(CMesh* pcMesh, float32 x, float32 y, float32 z)
{
	SFloat32Vec3*	psPosition;
	int				i;

	for (i = 0; i < pcMesh->NumCorners(); i++)
	{
		psPosition = pcMesh->GetPosition(i);
		if ((psPosition->x == x) && (psPosition->y == y) && (psPosition->z == z))
		{
			return i;
		}
	}
	pcMesh->AddCorner(x, y, z);
	return pcMesh->NumCorners() - 1;
}


//Each side of the box: its two directions, which cross to point out of it, and where it starts, in tens.
static const int gaiTestMeshEdgeCollapseSides[6][9] =
{
	{ 0, 1, 0, 1, 0, 0, 0, 0, 0 },
	{ 1, 0, 0, 0, 1, 0, 0, 0, 1 },
	{ 0, 0, 1, 0, 1, 0, 0, 0, 0 },
	{ 0, 1, 0, 0, 0, 1, 1, 0, 0 },
	{ 1, 0, 0, 0, 0, 1, 0, 0, 0 },
	{ 0, 0, 1, 1, 0, 0, 0, 1, 0 },
};


//////////////////////////////////////////////////////////////////////////
//
// Which side of the box a face is on, from its normal.
//
//////////////////////////////////////////////////////////////////////////
static int TestMeshEdgeCollapseSideOf(CMesh* pcMesh, int iFace)
{
	SFloat64Vec3	asCorners[NUM_FACE_CORNERS];
	SFloat64Vec3	sB;
	SFloat64Vec3	sC;
	SFloat64Vec3	sNormal;
	const int*		piSide;
	int				iSide;
	int				k;

	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		TestMeshEdgeCollapseCorner(pcMesh, pcMesh->GetFaceCorners(iFace)[k], &asCorners[k]);
	}
	Float64Vec3Subtract(&sB, &asCorners[1], &asCorners[0]);
	Float64Vec3Subtract(&sC, &asCorners[2], &asCorners[0]);
	Float64Vec3Cross(&sNormal, &sB, &sC);
	for (iSide = 0; iSide < 6; iSide++)
	{
		piSide = gaiTestMeshEdgeCollapseSides[iSide];
		//The side's normal is U x V; its plane is where it starts.
		if ((sNormal.x * (piSide[1] * piSide[5] - piSide[2] * piSide[4]) + sNormal.y * (piSide[2] * piSide[3] - piSide[0] * piSide[5]) + sNormal.z * (piSide[0] * piSide[4] - piSide[1] * piSide[3])) > 0.0)
		{
			if (fabs((asCorners[0].x - piSide[6] * 10.0) * (piSide[1] * piSide[5] - piSide[2] * piSide[4]) + (asCorners[0].y - piSide[7] * 10.0) * (piSide[2] * piSide[3] - piSide[0] * piSide[5]) + (asCorners[0].z - piSide[8] * 10.0) * (piSide[0] * piSide[4] - piSide[1] * piSide[3])) < 0.001)
			{
				return iSide;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A box of six charts, one a side, each its side's position in its two
// directions over a hundred, moved along by its number.  Its eight corners are
// where three charts meet, so they stay; its sides simplify, and every corner
// of a face keeps its side's mapping.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsUVCharts(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVFace;
	SFloat32Vec3*		psPosition;
	SFloat32Vec2*		psUV;
	const int*			piSide;
	int					aiCorners[4];
	int					iSide;
	int					iFace;
	int					x;
	int					y;
	int					k;

	pSource = TestMeshEdgeCollapseNewMesh();
	for (iSide = 0; iSide < 6; iSide++)
	{
		piSide = gaiTestMeshEdgeCollapseSides[iSide];
		for (y = 0; y < 5; y++)
		{
			for (x = 0; x < 5; x++)
			{
				for (k = 0; k < 4; k++)
				{
					aiCorners[k] = TestMeshEdgeCollapseCornerAt(&pSource,
						(float32)(piSide[0] * (x + k % 2) * 2 + piSide[3] * (y + k / 2) * 2 + piSide[6] * 10),
						(float32)(piSide[1] * (x + k % 2) * 2 + piSide[4] * (y + k / 2) * 2 + piSide[7] * 10),
						(float32)(piSide[2] * (x + k % 2) * 2 + piSide[5] * (y + k / 2) * 2 + piSide[8] * 10));
				}
				TestMeshEdgeCollapseAddFace(&pSource, aiCorners[0], aiCorners[1], aiCorners[3], TEST_MESH_EDGE_COLLAPSE_GREY);
				TestMeshEdgeCollapseAddFace(&pSource, aiCorners[0], aiCorners[3], aiCorners[2], TEST_MESH_EDGE_COLLAPSE_GREY);
			}
		}
	}
	AssertInt(152, pSource->NumCorners());

	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	pcLayer = pSource->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < pSource->NumFaces(); iFace++)
	{
		piSide = gaiTestMeshEdgeCollapseSides[iFace / 50];
		psUVFace = pcLayer->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pSource->GetPosition(pSource->GetFaceCorners(iFace)[k]);
			psUVFace->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pSource->AddUV((psPosition->x * (float32)piSide[0] + psPosition->y * (float32)piSide[1] + psPosition->z * (float32)piSide[2]) * 0.01f + (float32)(iFace / 50),
						   (psPosition->x * (float32)piSide[3] + psPosition->y * (float32)piSide[4] + psPosition->z * (float32)piSide[5]) * 0.01f, 0);
		}
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.01f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 2);
	for (x = 0; x < 8; x++)
	{
		AssertTrue(TestMeshEdgeCollapseHasCorner(&pOutput, (float32)(x % 2) * 10.0f, (float32)((x / 2) % 2) * 10.0f, (float32)(x / 4) * 10.0f, 0.0f));
	}
	pcLayer = pOutput->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < pOutput->NumFaces(); iFace++)
	{
		iSide = TestMeshEdgeCollapseSideOf(&pOutput, iFace);
		AssertTrue(iSide >= 0);
		if (iSide < 0)
		{
			continue;
		}
		piSide = gaiTestMeshEdgeCollapseSides[iSide];
		psUVFace = pcLayer->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pOutput->GetPosition(pOutput->GetFaceCorners(iFace)[k]);
			psUV = pcLayer->mcUVs.Get(psUVFace->aiUVs[k]);
			AssertFloat((psPosition->x * (float32)piSide[0] + psPosition->y * (float32)piSide[1] + psPosition->z * (float32)piSide[2]) * 0.01f + (float32)iSide, psUV->x, 4);
			AssertFloat((psPosition->x * (float32)piSide[3] + psPosition->y * (float32)piSide[4] + psPosition->z * (float32)piSide[5]) * 0.01f, psUV->y, 4);
		}
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Twice the signed area of a face's UV triangle in layer 0.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseUVArea(CMesh* pcMesh, int iFace)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;
	SFloat32Vec2*	psA;
	SFloat32Vec2*	psB;
	SFloat32Vec2*	psC;

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	psUVFace = pcLayer->mcFaces.Get(iFace);
	psA = pcLayer->mcUVs.Get(psUVFace->aiUVs[0]);
	psB = pcLayer->mcUVs.Get(psUVFace->aiUVs[1]);
	psC = pcLayer->mcUVs.Get(psUVFace->aiUVs[2]);
	return ((float64)psB->x - psA->x) * ((float64)psC->y - psA->y) - ((float64)psC->x - psA->x) * ((float64)psB->y - psA->y);
}


//////////////////////////////////////////////////////////////////////////
//
// A flat grid whose UVs are swirled about its middle, turned most there, so
// that every UV triangle starts the right way round but the mapping changes
// from face to face.  Moving corners to where the shape alone says, some UV
// triangles would turn over; none in the output is.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsUVsFacing(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVFace;
	SFloat32Vec3*		psPosition;
	float64				fX;
	float64				fY;
	float64				fTurn;
	int					iFace;
	int					k;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 8, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 8);
	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	pcLayer = pSource->mcUVs.mcLayers.Get(0);
	for (iFace = 0; iFace < pSource->NumFaces(); iFace++)
	{
		psUVFace = pcLayer->mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pSource->GetPosition(pSource->GetFaceCorners(iFace)[k]);
			fX = psPosition->x - 40.0;
			fY = psPosition->y - 40.0;
			fTurn = 3.0 * exp(-sqrt(fX * fX + fY * fY) * 0.05);
			psUVFace->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
			pSource->AddUV((float32)((cos(fTurn) * fX - sin(fTurn) * fY) * 0.01), (float32)((sin(fTurn) * fX + cos(fTurn) * fY) * 0.01), 0);
		}
	}
	for (iFace = 0; iFace < pSource->NumFaces(); iFace++)
	{
		AssertTrue(TestMeshEdgeCollapseUVArea(&pSource, iFace) > 0.0);
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 1.0f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	for (iFace = 0; iFace < pOutput->NumFaces(); iFace++)
	{
		AssertTrue(TestMeshEdgeCollapseUVArea(&pOutput, iFace) > 0.0);
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A closed cylinder along z, iSides around and iLength long, fRadius about and
// fLength long, its caps fans about their middles.  Its side's corners have
// smooth normals, pointing out from its axis, and its caps' normals point
// along it, so its rims are hard edges.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshEdgeCollapseCylinder(int iSides, int iLength, float32 fRadius, float32 fLength)
{
	Ptr<CMesh>			pMesh;
	SMeshNormalFace*	psNormalFace;
	float32				fAngle;
	int					iFirstNormal;
	int					iBottom;
	int					iTop;
	int					iNumSide;
	int					iNext;
	int					iFace;
	int					i;
	int					j;
	int					k;

	pMesh = TestMeshEdgeCollapseNewMesh();
	for (j = 0; j <= iLength; j++)
	{
		for (i = 0; i < iSides; i++)
		{
			fAngle = (float32)i * 2.0f * N_PI / (float32)iSides;
			pMesh->AddCorner(fRadius * cosf(fAngle), fRadius * sinf(fAngle), fLength * (float32)j / (float32)iLength);
		}
	}
	iBottom = pMesh->NumCorners();
	pMesh->AddCorner(0.0f, 0.0f, 0.0f);
	iTop = pMesh->NumCorners();
	pMesh->AddCorner(0.0f, 0.0f, fLength);

	for (j = 0; j < iLength; j++)
	{
		for (i = 0; i < iSides; i++)
		{
			iNext = (i + 1) % iSides;
			TestMeshEdgeCollapseAddFace(&pMesh, j * iSides + i, j * iSides + iNext, (j + 1) * iSides + iNext, TEST_MESH_EDGE_COLLAPSE_GREY);
			TestMeshEdgeCollapseAddFace(&pMesh, j * iSides + i, (j + 1) * iSides + iNext, (j + 1) * iSides + i, TEST_MESH_EDGE_COLLAPSE_GREY);
		}
	}
	iNumSide = pMesh->NumFaces();
	for (i = 0; i < iSides; i++)
	{
		iNext = (i + 1) % iSides;
		TestMeshEdgeCollapseAddFace(&pMesh, iBottom, iNext, i, TEST_MESH_EDGE_COLLAPSE_GREY);
		TestMeshEdgeCollapseAddFace(&pMesh, iTop, iLength * iSides + i, iLength * iSides + iNext, TEST_MESH_EDGE_COLLAPSE_GREY);
	}

	//One normal each side corner, then down and up.
	iFirstNormal = (int)pMesh->mcNormals.mcNormals.NumElements();
	for (i = 0; i < iSides; i++)
	{
		fAngle = (float32)i * 2.0f * N_PI / (float32)iSides;
		pMesh->AddNormal(cosf(fAngle), sinf(fAngle), 0.0f);
	}
	pMesh->AddNormal(0.0f, 0.0f, -1.0f);
	pMesh->AddNormal(0.0f, 0.0f, 1.0f);
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		psNormalFace = pMesh->mcNormals.mcFaces.Get(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			if (iFace < iNumSide)
			{
				psNormalFace->aiCornerNormals[k] = iFirstNormal + pMesh->GetFaceCorners(iFace)[k] % iSides;
			}
			else
			{
				psNormalFace->aiCornerNormals[k] = iFirstNormal + iSides + (((iFace - iNumSide) % 2 == 0) ? 0 : 1);
			}
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// A face corner's normal: its own, or the face's flat one.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3* TestMeshEdgeCollapseNormal(CMesh* pcMesh, int iFace, int iCorner)
{
	int	iNormal;

	iNormal = pcMesh->mcNormals.mcFaces.Get(iFace)->aiCornerNormals[iCorner];
	return pcMesh->mcNormals.mcNormals.Get((iNormal >= 0) ? iNormal : iFace);
}


//////////////////////////////////////////////////////////////////////////
//
// A cylinder with smooth normals on its side and hard edges at its caps.  The
// rims stay where they are, and every face keeps the normals of what it's part
// of: a cap's point along the axis, and a side corner's is a unit long and
// points about out from the axis where the corner is.  No corner has two
// normals on its side.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsNormals(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat32Vec3*		psNormal;
	SFloat32Vec3*		psPosition;
	SFloat32Vec3*		apsCornerNormals[64];
	SFloat64Vec3		asCorners[NUM_FACE_CORNERS];
	SFloat64Vec3		sB;
	SFloat64Vec3		sC;
	SFloat64Vec3		sFaceNormal;
	float32				fRadius;
	float32				fLength;
	float32				fDot;
	float32				fCap;
	int*				piCorners;
	int					iFace;
	int					k;

	pSource = TestMeshEdgeCollapseCylinder(16, 8, 10.0f, 40.0f);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 2);
	AssertTrue(pOutput->NumCorners() <= 64);
	for (k = 0; k < 64; k++)
	{
		apsCornerNormals[k] = NULL;
	}
	for (iFace = 0; iFace < pOutput->NumFaces(); iFace++)
	{
		piCorners = pOutput->GetFaceCorners(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			TestMeshEdgeCollapseCorner(&pOutput, piCorners[k], &asCorners[k]);
		}
		Float64Vec3Subtract(&sB, &asCorners[1], &asCorners[0]);
		Float64Vec3Subtract(&sC, &asCorners[2], &asCorners[0]);
		Float64Vec3Cross(&sFaceNormal, &sB, &sC);
		fCap = 0.0f;
		if (fabs(sFaceNormal.z) > 0.9 * sqrt(Float64Vec3Dot(&sFaceNormal, &sFaceNormal)))
		{
			fCap = (sFaceNormal.z > 0.0) ? 1.0f : -1.0f;
		}

		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psNormal = TestMeshEdgeCollapseNormal(&pOutput, iFace, k);
			psPosition = pOutput->GetPosition(piCorners[k]);
			if (fCap != 0.0f)
			{
				AssertFloat(fCap, psNormal->z, 4);
				AssertTrue((psPosition->z == 0.0f) || (psPosition->z == 40.0f));
				continue;
			}

			AssertFloat(0.0f, psNormal->z, 4);
			fLength = sqrtf(psNormal->x * psNormal->x + psNormal->y * psNormal->y + psNormal->z * psNormal->z);
			AssertFloat(1.0f, fLength, 4);
			fRadius = sqrtf(psPosition->x * psPosition->x + psPosition->y * psPosition->y);
			fDot = (psNormal->x * psPosition->x + psNormal->y * psPosition->y) / fRadius;
			AssertTrue(fDot > 0.99f);
			if ((piCorners[k] < 64) && (apsCornerNormals[piCorners[k]] == NULL))
			{
				apsCornerNormals[piCorners[k]] = psNormal;
			}
			else if (piCorners[k] < 64)
			{
				AssertTrue((apsCornerNormals[piCorners[k]]->x == psNormal->x) && (apsCornerNormals[piCorners[k]]->y == psNormal->y));
			}
		}
	}
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 0.2);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pOutput, &pSource) <= 0.2);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The dot product of a face corner's normal with its face's normal, not made a
// unit long: below 0 when the corner's normal faces away from the face.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseFacing(CMesh* pcMesh, int iFace, int iCorner)
{
	SFloat64Vec3	asCorners[NUM_FACE_CORNERS];
	SFloat64Vec3	sB;
	SFloat64Vec3	sC;
	SFloat64Vec3	sFaceNormal;
	SFloat32Vec3*	psNormal;
	int*			piCorners;
	int				k;

	piCorners = pcMesh->GetFaceCorners(iFace);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		TestMeshEdgeCollapseCorner(pcMesh, piCorners[k], &asCorners[k]);
	}
	Float64Vec3Subtract(&sB, &asCorners[1], &asCorners[0]);
	Float64Vec3Subtract(&sC, &asCorners[2], &asCorners[0]);
	Float64Vec3Cross(&sFaceNormal, &sB, &sC);
	psNormal = TestMeshEdgeCollapseNormal(pcMesh, iFace, iCorner);
	return sFaceNormal.x * psNormal->x + sFaceNormal.y * psNormal->y + sFaceNormal.z * psNormal->z;
}


//////////////////////////////////////////////////////////////////////////
//
// A grid with a wave along x, 11 degrees steep at most, whose corner normals
// lean further out than the waves do where they are, 85 degrees for the faces
// above a corner and 84 for those below, so that each faces its faces, but
// only just, and each row is a seam: corners join only along it, across the
// waves, where the corner they join is, keeping its normal.  Flattening the
// waves would turn the faces on their slopes so that their corners' normals
// face away from them, lit from behind (Goober's sleeve ends went black so),
// and joins that would aren't made; others are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsNormalsFacing(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SMeshNormalFace*	psNormalFace;
	SFloat32Vec3*		psPosition;
	float64				fSlope;
	float64				fAngle;
	float64				fLean;
	int					iFirstNormal;
	int					iFace;
	int					iAway;
	int					iAbove;
	int*				piCorners;
	int					i;
	int					j;
	int					k;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 8, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 8);
	iFirstNormal = (int)pSource->mcNormals.mcNormals.NumElements();
	for (i = 0; i < pSource->NumCorners(); i++)
	{
		psPosition = pSource->GetPosition(i);
		psPosition->z = (float32)(2.5 * sin(psPosition->x * N_PI / 40.0));
		fSlope = 2.5 * N_PI / 40.0 * cos(psPosition->x * N_PI / 40.0);
		for (j = 0; j < 2; j++)
		{
			fLean = (j == 0) ? 85.0 : 84.0;
			fAngle = atan(-fSlope) + ((fSlope <= 0.0) ? fLean : -fLean) * N_PI / 180.0;
			pSource->AddNormal((float32)sin(fAngle), 0.0f, (float32)cos(fAngle));
		}
	}
	for (iFace = 0; iFace < pSource->NumFaces(); iFace++)
	{
		psNormalFace = pSource->mcNormals.mcFaces.Get(iFace);
		piCorners = pSource->GetFaceCorners(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			iAbove = 0;
			for (j = 0; j < NUM_FACE_CORNERS; j++)
			{
				if (pSource->GetPosition(piCorners[j])->y > pSource->GetPosition(piCorners[k])->y)
				{
					iAbove = 1;
				}
			}
			psNormalFace->aiCornerNormals[k] = iFirstNormal + piCorners[k] * 2 + ((iAbove != 0) ? 0 : 1);
			AssertTrue(TestMeshEdgeCollapseFacing(&pSource, iFace, k) > 0.0);
		}
	}

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 3.0f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() * 3 / 4);  //80 of 128; 62, 67 corners' normals facing away, without the check.
	iAway = 0;
	for (iFace = 0; iFace < pOutput->NumFaces(); iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			if (TestMeshEdgeCollapseFacing(&pOutput, iFace, k) < 0.0)
			{
				iAway++;
			}
		}
	}
	AssertInt(0, iAway);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A flap of two triangles, a part of its own, made both sides as Goober's
// sleeves have them (a front and a back of other corners, wound the other
// way), and a lone triangle, all much smaller than the maximum error.  Each
// part keeps a face, facing as it did, rather than collapsing to nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseKeepsFlap(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	SFloat64Vec3		asCorners[NUM_FACE_CORNERS];
	SFloat64Vec3		sB;
	SFloat64Vec3		sC;
	SFloat64Vec3		sNormal;
	int*				piCorners;
	int					iUp;
	int					iDown;
	int					iFace;
	int					i;
	int					k;

	pSource = TestMeshEdgeCollapseNewMesh();
	for (i = 0; i < 2; i++)
	{
		pSource->AddCorner(0.0f, 0.0f, 0.0f);
		pSource->AddCorner(1.0f, 0.0f, 0.0f);
		pSource->AddCorner(1.0f, 1.0f, 0.0f);
		pSource->AddCorner(0.0f, 1.0f, 0.0f);
	}
	TestMeshEdgeCollapseAddFace(&pSource, 0, 1, 2, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 2, 3, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 4, 6, 5, TEST_MESH_EDGE_COLLAPSE_GREY);
	TestMeshEdgeCollapseAddFace(&pSource, 4, 7, 6, TEST_MESH_EDGE_COLLAPSE_GREY);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 10.0f);

	AssertInt(2, pOutput->NumFaces());
	iUp = 0;
	iDown = 0;
	for (iFace = 0; iFace < pOutput->NumFaces(); iFace++)
	{
		piCorners = pOutput->GetFaceCorners(iFace);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			TestMeshEdgeCollapseCorner(&pOutput, piCorners[k], &asCorners[k]);
		}
		Float64Vec3Subtract(&sB, &asCorners[1], &asCorners[0]);
		Float64Vec3Subtract(&sC, &asCorners[2], &asCorners[0]);
		Float64Vec3Cross(&sNormal, &sB, &sC);
		iUp += (sNormal.z > 0.0) ? 1 : 0;
		iDown += (sNormal.z < 0.0) ? 1 : 0;
	}
	AssertInt(1, iUp);
	AssertInt(1, iDown);
	cStack.Kill();

	pSource = TestMeshEdgeCollapseNewMesh();
	pSource->AddCorner(0.0f, 0.0f, 0.0f);
	pSource->AddCorner(1.0f, 0.0f, 0.0f);
	pSource->AddCorner(0.0f, 1.0f, 0.0f);
	TestMeshEdgeCollapseAddFace(&pSource, 0, 1, 2, TEST_MESH_EDGE_COLLAPSE_GREY);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 10.0f);
	AssertInt(1, pOutput->NumFaces());
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A skinned tube with UVs and smooth normals simplifies to the same mesh every
// time: its corners, faces, UVs, normals and weights.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseAgainWithDetails(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pFirst;
	Ptr<CMesh>			pSecond;
	CMeshUVLayer*		pcFirstLayer;
	CMeshUVLayer*		pcSecondLayer;
	SMeshUVFace*		psUVFace;
	SMeshNormalFace*	psNormalFace;
	SFloat32Vec3*		psPosition;
	SFloat32Vec3*		psFirst;
	SFloat32Vec3*		psSecond;
	SFloat32Vec2*		psFirstUV;
	SFloat32Vec2*		psSecondUV;
	CMeshSkinVert*		pcFirstVert;
	CMeshSkinVert*		pcSecondVert;
	float32				fRadius;
	int					iFirstNormal;
	int					i;
	int					k;
	size				u;

	pSource = TestMeshEdgeCollapseSkinnedTube(12, 8, 10.0f, 60.0f, false);
	pSource->mcUVs.mbInUse = true;
	pSource->mcUVs.AddLayer(pSource->GetConnectivity());
	iFirstNormal = (int)pSource->mcNormals.mcNormals.NumElements();
	for (i = 0; i < pSource->NumCorners(); i++)
	{
		psPosition = pSource->GetPosition(i);
		fRadius = sqrtf(psPosition->y * psPosition->y + psPosition->z * psPosition->z);
		pSource->AddNormal(0.0f, psPosition->y / fRadius, psPosition->z / fRadius);
	}
	for (i = 0; i < pSource->NumFaces(); i++)
	{
		psUVFace = pSource->mcUVs.mcLayers.Get(0)->mcFaces.Get(i);
		psNormalFace = pSource->mcNormals.mcFaces.Get(i);
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pSource->GetPosition(pSource->GetFaceCorners(i)[k]);
			psUVFace->aiUVs[k] = (int)pSource->mcUVs.mcLayers.Get(0)->mcUVs.NumElements();
			pSource->AddUV(psPosition->x * 0.01f, psPosition->y * 0.01f, 0);
			psNormalFace->aiCornerNormals[k] = iFirstNormal + pSource->GetFaceCorners(i)[k];
		}
	}

	pFirst = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.5f, 2.0f);
	cStack.Touch();
	pSecond = cStack.GetOutput();

	AssertFalse(pFirst == pSecond);
	AssertTrue(pFirst->NumFaces() < pSource->NumFaces());
	AssertInt(pFirst->NumCorners(), pSecond->NumCorners());
	AssertInt(pFirst->NumFaces(), pSecond->NumFaces());
	for (i = 0; i < pFirst->NumCorners(); i++)
	{
		psFirst = pFirst->GetPosition(i);
		psSecond = pSecond->GetPosition(i);
		AssertTrue((psFirst->x == psSecond->x) && (psFirst->y == psSecond->y) && (psFirst->z == psSecond->z));
		pcFirstVert = pFirst->mcSkin.mcSkinVerts.Get(i);
		pcSecondVert = pSecond->mcSkin.mcSkinVerts.Get(i);
		AssertSize(pcFirstVert->mcWeights.NumElements(), pcSecondVert->mcWeights.NumElements());
		for (u = 0; u < pcFirstVert->mcWeights.NumElements(); u++)
		{
			AssertInt(pcFirstVert->mcWeights.Get(u)->iMatrix, pcSecondVert->mcWeights.Get(u)->iMatrix);
			AssertTrue(pcFirstVert->mcWeights.Get(u)->fWeight == pcSecondVert->mcWeights.Get(u)->fWeight);
		}
	}
	pcFirstLayer = pFirst->mcUVs.mcLayers.Get(0);
	pcSecondLayer = pSecond->mcUVs.mcLayers.Get(0);
	AssertLSize(pcFirstLayer->mcUVs.NumElements(), pcSecondLayer->mcUVs.NumElements());
	AssertLSize(pFirst->mcNormals.mcNormals.NumElements(), pSecond->mcNormals.mcNormals.NumElements());
	for (i = 0; i < pFirst->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pFirst->GetFaceCorners(i)[k], pSecond->GetFaceCorners(i)[k]);
			AssertInt(pcFirstLayer->mcFaces.Get(i)->aiUVs[k], pcSecondLayer->mcFaces.Get(i)->aiUVs[k]);
			psFirstUV = pcFirstLayer->mcUVs.Get(pcFirstLayer->mcFaces.Get(i)->aiUVs[k]);
			psSecondUV = pcSecondLayer->mcUVs.Get(pcSecondLayer->mcFaces.Get(i)->aiUVs[k]);
			AssertTrue((psFirstUV->x == psSecondUV->x) && (psFirstUV->y == psSecondUV->y));
			psFirst = TestMeshEdgeCollapseNormal(&pFirst, i, k);
			psSecond = TestMeshEdgeCollapseNormal(&pSecond, i, k);
			AssertTrue((psFirst->x == psSecond->x) && (psFirst->y == psSecond->y) && (psFirst->z == psSecond->z));
		}
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With no faces, no error allowed, or what a new mesh wouldn't keep, the mesh
// itself comes back.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseNothingToDo(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;

	pSource = TestMeshEdgeCollapseNewMesh();
	AssertTrue(TestMeshEdgeCollapseOutput(&cStack, pSource, 1.0f) == pSource);
	cStack.Kill();

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 2, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 2);
	AssertTrue(TestMeshEdgeCollapseOutput(&cStack, pSource, 0.0f) == pSource);
	cStack.Kill();

}


//////////////////////////////////////////////////////////////////////////
//
// A sphere of fRadius about the origin, iAround corners round each of iAlong
// - 1 rings, and a corner at each pole.  Its UVs are its longitude and
// latitude, U from 0 to 1 round from +x and V from 0 at -z to 1 at +z, with a
// seam where U goes from 1 back to 0; a pole's U is its face's middle.  Each
// corner has its normal, out from the middle.
//
//////////////////////////////////////////////////////////////////////////
static int TestMeshEdgeCollapseSphereCorner(int iAround, int iAlong, int iRing, int iStep)
{
	if (iRing == 0)
	{
		return 0;
	}
	if (iRing == iAlong)
	{
		return 1 + (iAlong - 1) * iAround;
	}
	return 1 + (iRing - 1) * iAround + (iStep % iAround);
}


static void TestMeshEdgeCollapseSphereFace(CMesh* pcMesh, int iAround, int iAlong, int* paiRings, int* paiSteps)
{
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVFace;
	SMeshNormalFace*	psNormalFace;
	SFloat32Vec3*		psPosition;
	int					aiCorners[NUM_FACE_CORNERS];
	float32				fU;
	float32				fLength;
	int					iFace;
	int					k;

	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		aiCorners[k] = TestMeshEdgeCollapseSphereCorner(iAround, iAlong, paiRings[k], paiSteps[k]);
	}
	if ((aiCorners[0] == aiCorners[1]) || (aiCorners[1] == aiCorners[2]) || (aiCorners[2] == aiCorners[0]))
	{
		return;
	}

	iFace = pcMesh->NumFaces();
	pcMesh->AddFace(aiCorners[0], aiCorners[1], aiCorners[2]);
	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	psUVFace = pcLayer->mcFaces.Get(iFace);
	psNormalFace = pcMesh->mcNormals.mcFaces.Get(iFace);
	for (k = 0; k < NUM_FACE_CORNERS; k++)
	{
		fU = (float32)paiSteps[k] / (float32)iAround;
		if ((paiRings[k] == 0) || (paiRings[k] == iAlong))
		{
			fU = (float32)(paiSteps[0] + paiSteps[1] + paiSteps[2] - paiSteps[k]) * 0.5f / (float32)iAround;
		}
		psUVFace->aiUVs[k] = (int)pcLayer->mcUVs.NumElements();
		pcMesh->AddUV(fU, (float32)paiRings[k] / (float32)iAlong, 0);

		psPosition = pcMesh->GetPosition(aiCorners[k]);
		fLength = sqrtf(psPosition->x * psPosition->x + psPosition->y * psPosition->y + psPosition->z * psPosition->z);
		psNormalFace->aiCornerNormals[k] = (int)pcMesh->mcNormals.mcNormals.NumElements();
		pcMesh->AddNormal(psPosition->x / fLength, psPosition->y / fLength, psPosition->z / fLength);
	}
}


static Ptr<CMesh> TestMeshEdgeCollapseSphere(int iAround, int iAlong, float32 fRadius)
{
	Ptr<CMesh>	pMesh;
	float64		fLatitude;
	float64		fLongitude;
	int			aiRings[NUM_FACE_CORNERS];
	int			aiSteps[NUM_FACE_CORNERS];
	int			iRing;
	int			iStep;

	pMesh = OPMalloc<CMesh>();
	pMesh->mcNormals.mbInUse = true;
	pMesh->AddCorner(0.0f, 0.0f, -fRadius);
	for (iRing = 1; iRing < iAlong; iRing++)
	{
		fLatitude = 3.14159265358979 * iRing / iAlong;
		for (iStep = 0; iStep < iAround; iStep++)
		{
			fLongitude = 6.28318530717959 * iStep / iAround;
			pMesh->AddCorner((float32)(fRadius * sin(fLatitude) * cos(fLongitude)), (float32)(fRadius * sin(fLatitude) * sin(fLongitude)), (float32)(-fRadius * cos(fLatitude)));
		}
	}
	pMesh->AddCorner(0.0f, 0.0f, fRadius);

	pMesh->mcUVs.mbInUse = true;
	pMesh->mcUVs.AddLayer(pMesh->GetConnectivity());
	for (iRing = 0; iRing < iAlong; iRing++)
	{
		for (iStep = 0; iStep < iAround; iStep++)
		{
			aiRings[0] = iRing;
			aiSteps[0] = iStep;
			aiRings[1] = iRing;
			aiSteps[1] = iStep + 1;
			aiRings[2] = iRing + 1;
			aiSteps[2] = iStep + 1;
			TestMeshEdgeCollapseSphereFace(&pMesh, iAround, iAlong, aiRings, aiSteps);
			aiSteps[1] = iStep + 1;
			aiRings[1] = iRing + 1;
			aiSteps[2] = iStep;
			TestMeshEdgeCollapseSphereFace(&pMesh, iAround, iAlong, aiRings, aiSteps);
		}
	}
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// How far each of a sphere's face corners' UVs is from its true longitude and
// latitude where it is, the mean and the most, and how far round its normal
// is from its true normal, the mean in degrees.  U is taken the shorter way
// round the seam, and at a pole only V counts.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshEdgeCollapseSphereErrors(CMesh* pcMesh, float64* pfMeanUV, float64* pfMostUV, float64* pfMeanNormal)
{
	CMeshUVLayer*	pcLayer;
	SFloat32Vec3*	psPosition;
	SFloat32Vec3*	psNormal;
	SFloat32Vec2*	psUV;
	float64			fLength;
	float64			fU;
	float64			fV;
	float64			fDU;
	float64			fError;
	float64			fDot;
	float64			fNormalLength;
	int				iNum;
	int				iFace;
	int				k;

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	*pfMeanUV = 0.0;
	*pfMostUV = 0.0;
	*pfMeanNormal = 0.0;
	iNum = 0;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psPosition = pcMesh->GetPosition(pcMesh->GetFaceCorners(iFace)[k]);
			psUV = pcLayer->mcUVs.Get(pcLayer->mcFaces.Get(iFace)->aiUVs[k]);
			fLength = sqrt((float64)psPosition->x * psPosition->x + (float64)psPosition->y * psPosition->y + (float64)psPosition->z * psPosition->z);
			fU = atan2((float64)psPosition->y, (float64)psPosition->x) / 6.28318530717959;
			fU = (fU < 0.0) ? fU + 1.0 : fU;
			fV = acos(-psPosition->z / fLength) / 3.14159265358979;
			fDU = psUV->x - fU;
			fDU = (fDU > 0.5) ? fDU - 1.0 : ((fDU < -0.5) ? fDU + 1.0 : fDU);
			if ((fV < 0.001) || (fV > 0.999))
			{
				fDU = 0.0;
			}
			fError = sqrt(fDU * fDU + (psUV->y - fV) * (psUV->y - fV));
			*pfMeanUV += fError;
			*pfMostUV = (fError > *pfMostUV) ? fError : *pfMostUV;

			psNormal = TestMeshEdgeCollapseNormal(pcMesh, iFace, k);
			fNormalLength = sqrt((float64)psNormal->x * psNormal->x + (float64)psNormal->y * psNormal->y + (float64)psNormal->z * psNormal->z);
			fDot = (psNormal->x * psPosition->x + psNormal->y * psPosition->y + psNormal->z * psPosition->z) / (fLength * fNormalLength);
			fDot = (fDot > 1.0) ? 1.0 : fDot;
			*pfMeanNormal += acos(fDot) * 57.2957795130823;
			iNum++;
		}
	}
	*pfMeanUV /= iNum;
	*pfMeanNormal /= iNum;
}


//////////////////////////////////////////////////////////////////////////
//
// A flat grid whose UVs are its positions comes out with its UVs still its
// positions when its attributes choose where corners go: on a flat linear
// mapping they cost nothing anywhere.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseAttributesFlat(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;

	pSource = TestMeshEdgeCollapseNewMesh();
	TestMeshEdgeCollapseAddGrid(&pSource, 10, 10, 0, TEST_MESH_EDGE_COLLAPSE_GREY, TEST_MESH_EDGE_COLLAPSE_GREY, 10);
	TestMeshEdgeCollapseSetUVs(&pSource, 0, 1000.0f, 0.0f, true);

	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 0.1f, 0.0f, 1.0f, 1.0f);

	AssertTrue(pOutput->NumFaces() < pSource->NumFaces() / 4);
	TestMeshEdgeCollapseAssertUVs(&pOutput, 0, 1000.0f, 0.0f, true);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 0.1);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A sphere simplified as far with and without its attributes choosing where
// corners go: with them, to no more faces, its UVs are nearer its true
// longitude and latitude, by about half on average and by more than ten times
// at the worst, and its normals nearer its true normals, and no UV triangle is
// turned over.  Measured against the true mapping, not MeasureMeshUVStretch:
// longitude and latitude are stretched far more by themselves (1.7 times, and
// without bound at the poles) than by what simplifying does.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseAttributesSphere(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pSource;
	Ptr<CMesh>			pOutput;
	float64				fMeanUV;
	float64				fMostUV;
	float64				fMeanNormal;
	float64				fMeanUVWith;
	float64				fMostUVWith;
	float64				fMeanNormalWith;
	int					iFaces;
	int					iFacesWith;

	pSource = TestMeshEdgeCollapseSphere(32, 16, 10.0f);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 1.0f);
	iFaces = pOutput->NumFaces();
	TestMeshEdgeCollapseSphereErrors(&pOutput, &fMeanUV, &fMostUV, &fMeanNormal);
	AssertInt(0, CountMeshUVFacesTurned(&pOutput, 0));
	cStack.Kill();

	pSource = TestMeshEdgeCollapseSphere(32, 16, 10.0f);
	pOutput = TestMeshEdgeCollapseOutput(&cStack, pSource, 1.0f, 0.0f, 0.3f, 1.0f);
	iFacesWith = pOutput->NumFaces();
	TestMeshEdgeCollapseSphereErrors(&pOutput, &fMeanUVWith, &fMostUVWith, &fMeanNormalWith);
	AssertInt(0, CountMeshUVFacesTurned(&pOutput, 0));
	AssertTrue(TestMeshEdgeCollapseFurthest(&pSource, &pOutput) <= 2.0);
	AssertTrue(TestMeshEdgeCollapseFurthest(&pOutput, &pSource) <= 2.0);
	cStack.Kill();

	AssertTrue(iFaces < pSource->NumFaces() / 2);
	AssertTrue(iFacesWith <= iFaces + iFaces / 20);
	AssertTrue(fMeanUVWith < fMeanUV * 0.75);
	AssertTrue(fMostUVWith < fMostUV * 0.25);
	AssertTrue(fMeanNormalWith < fMeanNormal * 0.5);
}


//////////////////////////////////////////////////////////////////////////
//
// The cylinder of KeepsNormals: its normals are no further from its true ones
// with the attributes than without.
//
//////////////////////////////////////////////////////////////////////////
static float64 TestMeshEdgeCollapseCylinderNormalError(CMesh* pcMesh)
{
	SFloat32Vec3*	psNormal;
	SFloat32Vec3*	psPosition;
	float64			fError;
	float64			fRadius;
	float64			fDot;
	int				iNum;
	int				iFace;
	int				k;

	fError = 0.0;
	iNum = 0;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			psNormal = TestMeshEdgeCollapseNormal(pcMesh, iFace, k);
			if (fabsf(psNormal->z) < 0.5f)
			{
				psPosition = pcMesh->GetPosition(pcMesh->GetFaceCorners(iFace)[k]);
				fRadius = sqrt((float64)psPosition->x * psPosition->x + (float64)psPosition->y * psPosition->y);
				fDot = (psNormal->x * psPosition->x + psNormal->y * psPosition->y) / fRadius;
				fDot = (fDot > 1.0) ? 1.0 : fDot;
				fError += acos(fDot);
				iNum++;
			}
		}
	}
	return fError / iNum;
}


void TestMeshEdgeCollapseAttributesNormals(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pOutput;
	float64				fError;
	float64				fErrorWith;
	int					iFaces;

	pOutput = TestMeshEdgeCollapseOutput(&cStack, TestMeshEdgeCollapseCylinder(16, 8, 10.0f, 40.0f), 0.1f);
	fError = TestMeshEdgeCollapseCylinderNormalError(&pOutput);
	iFaces = pOutput->NumFaces();
	cStack.Kill();

	pOutput = TestMeshEdgeCollapseOutput(&cStack, TestMeshEdgeCollapseCylinder(16, 8, 10.0f, 40.0f), 0.1f, 0.0f, 0.3f, 1.0f);
	fErrorWith = TestMeshEdgeCollapseCylinderNormalError(&pOutput);
	AssertTrue(pOutput->NumFaces() <= iFaces);
	AssertTrue(fErrorWith <= fError + 0.0001);
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The same sphere with attributes the same every time.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseAgainWithAttributes(void)
{
	CMeshModifierStack	cStack;
	Ptr<CMesh>			pFirst;
	Ptr<CMesh>			pSecond;
	CMeshUVLayer*		pcFirstLayer;
	CMeshUVLayer*		pcSecondLayer;
	SFloat32Vec3*		psFirst;
	SFloat32Vec3*		psSecond;
	SFloat32Vec2*		psFirstUV;
	SFloat32Vec2*		psSecondUV;
	int					i;
	int					k;

	pFirst = TestMeshEdgeCollapseOutput(&cStack, TestMeshEdgeCollapseSphere(24, 12, 10.0f), 1.0f, 0.0f, 0.3f, 1.0f);
	cStack.Touch();
	pSecond = cStack.GetOutput();

	AssertFalse(pFirst == pSecond);
	AssertInt(pFirst->NumCorners(), pSecond->NumCorners());
	AssertInt(pFirst->NumFaces(), pSecond->NumFaces());
	for (i = 0; i < pFirst->NumCorners(); i++)
	{
		psFirst = pFirst->GetPosition(i);
		psSecond = pSecond->GetPosition(i);
		AssertTrue((psFirst->x == psSecond->x) && (psFirst->y == psSecond->y) && (psFirst->z == psSecond->z));
	}
	pcFirstLayer = pFirst->mcUVs.mcLayers.Get(0);
	pcSecondLayer = pSecond->mcUVs.mcLayers.Get(0);
	AssertLSize(pcFirstLayer->mcUVs.NumElements(), pcSecondLayer->mcUVs.NumElements());
	AssertLSize(pFirst->mcNormals.mcNormals.NumElements(), pSecond->mcNormals.mcNormals.NumElements());
	for (i = 0; i < pFirst->NumFaces(); i++)
	{
		for (k = 0; k < NUM_FACE_CORNERS; k++)
		{
			AssertInt(pFirst->GetFaceCorners(i)[k], pSecond->GetFaceCorners(i)[k]);
			psFirstUV = pcFirstLayer->mcUVs.Get(pcFirstLayer->mcFaces.Get(i)->aiUVs[k]);
			psSecondUV = pcSecondLayer->mcUVs.Get(pcSecondLayer->mcFaces.Get(i)->aiUVs[k]);
			AssertTrue((psFirstUV->x == psSecondUV->x) && (psFirstUV->y == psSecondUV->y));
			psFirst = TestMeshEdgeCollapseNormal(&pFirst, i, k);
			psSecond = TestMeshEdgeCollapseNormal(&pSecond, i, k);
			AssertTrue((psFirst->x == psSecond->x) && (psFirst->y == psSecond->y) && (psFirst->z == psSecond->z));
		}
	}
	cStack.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapse(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshEdgeCollapseFlat();
	TestMeshEdgeCollapseBox();
	TestMeshEdgeCollapseCurve();
	TestMeshEdgeCollapseKeepsSmallFeature();
	TestMeshEdgeCollapseKeepsLayers();
	TestMeshEdgeCollapseKeepsColourEdge();
	TestMeshEdgeCollapseKeepsMaterialEdge();
	TestMeshEdgeCollapseMixesWeights();
	TestMeshEdgeCollapseKeepsJoint();
	TestMeshEdgeCollapseStops();
	TestMeshEdgeCollapseKeepsFlap();
	TestMeshEdgeCollapseKeepsDetails();
	TestMeshEdgeCollapseAgain();
	TestMeshEdgeCollapseNothingToDo();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// UV and normal seams, apart from the others so that each is a program of its
// own in the 65 suites: together they are over the instructions those give one
// on the W65C816.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseDetails(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshEdgeCollapseKeepsUVs();
	TestMeshEdgeCollapseKeepsUVSeams();
	TestMeshEdgeCollapseKeepsFadingSeam();
	TestMeshEdgeCollapseKeepsUVCharts();
	TestMeshEdgeCollapseKeepsUVsFacing();
	TestMeshEdgeCollapseKeepsNormals();
	TestMeshEdgeCollapseKeepsNormalsFacing();
	TestMeshEdgeCollapseAgainWithDetails();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// UVs and normals choosing where corners go (EdgeCollapseAttributesPlan.txt
// step 5), a program of its own in the 65 suites as the others are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseAttributes(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshEdgeCollapseAttributesFlat();
	TestMeshEdgeCollapseAttributesNormals();
	TestMeshEdgeCollapseAgainWithAttributes();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}


//////////////////////////////////////////////////////////////////////////
//
// The sphere has an entry of its own: with the others it doesn't finish
// within the W65C816's 4000 million instructions in the 65 suites.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshEdgeCollapseSphereAttributes(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshEdgeCollapseAttributesSphere();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}

