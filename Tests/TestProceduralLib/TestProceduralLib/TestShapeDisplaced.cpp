#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Box.h"
#include "SupportLib/HalfSpace.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Sphere.h"
#include "ProceduralLib/MeshShapeEditor.h"
#include "ProceduralLib/ShapeDisplaced.h"
#include "ProceduralLib/SolidFlat.h"
#include "ProceduralLib/SolidMaterials.h"
#include "TestLib/Assert.h"
#include "MeshMeasures.h"


//////////////////////////////////////////////////////////////////////////
//
// A flat texture that is fHeight high everywhere.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> TestShapeDisplacedFlat(float32 fHeight)
{
	SSolidSample	sSample;

	sSample.Init();
	sSample.fHeight = fHeight;
	return OPMalloc<CSolidFlat>(&sSample);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit sphere moved out by a height of a half everywhere, by a fifth of
// it: its surface is at 1.1, its bounds grown by the reach, the furthest
// it moves grown by the margin.  Moved by nothing it's the sphere.  A
// height below 0 moves it in.  A half space isn't measured.
//
//////////////////////////////////////////////////////////////////////////
void TestShapeDisplacedDistance(void)
{
	Ptr<CSphere>			pSphere;
	Ptr<CShapeDisplaced>	pDisplaced;
	SFloat32Vec3			sCentre;
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sNormal;
	SFloat32Bounds			sBounds;
	SFloat32Plane			sPlane;

	sCentre.Init(0, 0, 0);
	pSphere = OPMalloc<CSphere>(&sCentre, 1.0f);
	pDisplaced = OPMalloc<CShapeDisplaced>(pSphere, TestShapeDisplacedFlat(0.5f), 0.2f, 0.0f);
	AssertFalse(pDisplaced->IsExact());
	AssertFloat(0.1f * SHAPE_DISPLACED_MARGIN, pDisplaced->mfReach, 5);

	sPosition.Init(1.1f, 0, 0);
	AssertFloat(0.0f, pDisplaced->Distance(&sPosition), 5);
	sPosition.Init(0, -1.1f, 0);
	AssertFloat(0.0f, pDisplaced->Distance(&sPosition), 5);
	sPosition.Init(0, 0, 0.5f);
	AssertFloat(-0.6f, pDisplaced->Distance(&sPosition), 5);
	AssertTrue(pDisplaced->Contains(&sPosition));
	sPosition.Init(0, 1.05f, 0);
	AssertTrue(pDisplaced->Contains(&sPosition));
	AssertFalse(pSphere->Contains(&sPosition));
	pDisplaced->Gradient(&sNormal, &sPosition);
	sNormal.Normalize();
	AssertFloat(1.0f, sNormal.y, 3);

	pDisplaced->GetBounds(&sBounds);
	AssertFloat(-1.0f - pDisplaced->mfReach, sBounds.sMinimum.x, 5);
	AssertFloat(1.0f + pDisplaced->mfReach, sBounds.sMaximum.z, 5);

	//Moved by nothing.
	pDisplaced->mfAmount = 0.0f;
	pDisplaced->Measure();
	AssertFloat(0.0f, pDisplaced->mfReach, 6);
	sPosition.Init(0.3f, 0.4f, 1.2f);
	AssertFloat(pSphere->Distance(&sPosition), pDisplaced->Distance(&sPosition), 6);
	pDisplaced->GetBounds(&sBounds);
	AssertFloat(-1.0f, sBounds.sMinimum.y, 6);

	//In, below 0.
	pDisplaced = OPMalloc<CShapeDisplaced>(pSphere, TestShapeDisplacedFlat(-0.5f), 0.2f, 0.0f);
	sPosition.Init(0.9f, 0, 0);
	AssertFloat(0.0f, pDisplaced->Distance(&sPosition), 5);
	AssertFloat(0.1f * SHAPE_DISPLACED_MARGIN, pDisplaced->mfReach, 5);

	//Endless bounds.
	sNormal.Init(0, 1, 0);
	sPlane.Init(&sNormal, &sCentre);
	pDisplaced = OPMalloc<CShapeDisplaced>(OPMalloc<CHalfSpace>(&sPlane), TestShapeDisplacedFlat(0.5f), 0.2f, 0.0f);
	AssertFloat(0.0f, pDisplaced->mfReach, 6);
	sPosition.Init(3, 0.1f, -2);
	AssertFloat(0.0f, pDisplaced->Distance(&sPosition), 5);
}


//////////////////////////////////////////////////////////////////////////
//
// Meshed, the displaced sphere's corners are where the height puts them,
// and the mesh is closed.
//
//////////////////////////////////////////////////////////////////////////
void TestShapeDisplacedMesh(void)
{
	Ptr<CShapeDisplaced>	pDisplaced;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMesh>				pMesh;
	SFloat32Vec3			sCentre;
	float32					fRadius;
	float32					fNearest;
	float32					fFurthest;
	int						i;

	sCentre.Init(0, 0, 0);
	pDisplaced = OPMalloc<CShapeDisplaced>(OPMalloc<CSphere>(&sCentre, 1.0f), TestShapeDisplacedFlat(0.5f), 0.2f, 0.05f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(pDisplaced, 0.05f, 0.5f);
	pMesh = pEditor->GetOutput();
	AssertTrue(pMesh->NumFaces() > 500);
	AssertInt(0, CountMeshOpenEdges(&pMesh));

	fNearest = 10.0f;
	fFurthest = 0.0f;
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		fRadius = pMesh->GetPosition(i)->Magnitude();
		fNearest = fminf(fNearest, fRadius);
		fFurthest = fmaxf(fFurthest, fRadius);
	}
	AssertTrue(fNearest > 1.09f);
	AssertTrue(fFurthest < 1.11f);
}


//////////////////////////////////////////////////////////////////////////
//
// A box's top with bricks on it, their height forty times over: the
// bricks stand proud and the mortar is dents.  The top's corners rise
// and fall by most of what the bricks' heights differ by, most are where
// the height under them puts them (the steep sides of a brick's bevel are
// cut across), and the lowest is where the texture's height is low, in
// the mortar.
//
//////////////////////////////////////////////////////////////////////////
void TestShapeDisplacedBricks(void)
{
	Ptr<CSolidTexture>		pBricks;
	Ptr<CShapeDisplaced>	pDisplaced;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMesh>				pMesh;
	SFloat32Box				sBox;
	SFloat32Vec3			sCentre;
	SFloat32Vec3			asAxes[3];
	SFloat32Vec3			sPosition;
	SFloat32Vec3			sUp;
	SFloat32Vec3			sLowest;
	SFloat32Vec3			sOnTop;
	SSolidSample			sSample;
	float32					fLeast;
	float32					fMost;
	float32					fLow;
	float32					fHigh;
	float32					fAmount;
	float32					fWidth;
	int						i;
	int						iTop;
	int						iWhere;
	int						x;
	int						z;

	fWidth = 0.015625f;  //The mesher's smallest cell, which the height is averaged over as Sculpt's is.
	fAmount = 40.0f;  //A height is in world units, and bricks stand a thousandth or so proud, for a bump: this shows them.
	sCentre.Init(0, 0, 0);
	asAxes[0].Init(1, 0, 0);
	asAxes[1].Init(0, 1, 0);
	asAxes[2].Init(0, 0, 1);
	sBox.Init(&sCentre, &asAxes[0], 0.5f, &asAxes[1], 0.5f, &asAxes[2], 0.5f);
	pBricks = MakeSolidBricks(LT_Persistent, 1);

	//The heights along the top.
	sUp.Init(0, 1, 0);
	fLeast = 1e6f;
	fMost = -1e6f;
	for (z = 0; z < 160; z++)
	{
		for (x = 0; x < 160; x++)
		{
			sPosition.Init(-0.4f + 0.005f * x, 0.5f, -0.4f + 0.005f * z);
			sSample.Init();
			pBricks->Sample(&sPosition, &sUp, fWidth, &sSample);
			fLeast = fminf(fLeast, sSample.fHeight);
			fMost = fmaxf(fMost, sSample.fHeight);
		}
	}
	AssertTrue(fMost - fLeast > 0.001f);

	pDisplaced = OPMalloc<CShapeDisplaced>(OPMalloc<CBox>(&sBox), pBricks, fAmount, fWidth);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshShapeEditor>(pDisplaced, fWidth, 0.25f);
	pMesh = pEditor->GetOutput();
	AssertInt(0, CountMeshOpenEdges(&pMesh));

	fLow = 1e6f;
	fHigh = -1e6f;
	sLowest.Init(0, 0, 0);
	iTop = 0;
	iWhere = 0;
	for (i = 0; i < pMesh->NumCorners(); i++)
	{
		sPosition = *pMesh->GetPosition(i);
		if ((sPosition.y > 0.45f) && (fabsf(sPosition.x) < 0.4f) && (fabsf(sPosition.z) < 0.4f))
		{
			if (sPosition.y < fLow)
			{
				fLow = sPosition.y;
				sLowest = sPosition;
			}
			fHigh = fmaxf(fHigh, sPosition.y);

			//Where the height under it puts it.
			iTop++;
			sOnTop = sPosition;
			sOnTop.y = 0.5f;
			sSample.Init();
			pBricks->Sample(&sOnTop, &sUp, fWidth, &sSample);
			if (fabsf(sPosition.y - (0.5f + fAmount * sSample.fHeight)) < 0.01f)
			{
				iWhere++;
			}
		}
	}
	AssertTrue(fHigh - fLow > 0.5f * fAmount * (fMost - fLeast));
	AssertTrue(iWhere > iTop * 85 / 100);
	sLowest.y = 0.5f;
	sSample.Init();
	pBricks->Sample(&sLowest, &sUp, fWidth, &sSample);
	AssertTrue(sSample.fHeight < (fLeast + fMost) * 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestShapeDisplaced(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestShapeDisplacedDistance();
	ObjectsFlush();
	TestShapeDisplacedMesh();
	ObjectsFlush();
	TestShapeDisplacedBricks();
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
