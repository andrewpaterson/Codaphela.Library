#include <math.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/StdRandom.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshFaceTree.h"
#include "SupportLib/Scene.h"
#include "TestLib/Assert.h"


#define TEST_MESH_FACE_TREE_GOOBER	"Input" _FS_ "Scene" _FS_ "Goober.DRG"


//What a run of rays found, against every face tested.
struct STestMeshFaceTreeRun
{
	int		iRays;
	int		iHits;
	int		iWrong;
	size	uiNodes;
	size	uiFaces;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float32 TestMeshFaceTreeNumber(CRandom* pcRandom, float32 fMin, float32 fMax)
{
	return fMin + ((fMax - fMin) * (float32)pcRandom->Next(0, 1000000) / 1000000.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// The face the ray meets first by testing every face, as the tree should
// find it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestMeshFaceTreeEveryFace(SFloat32Ray* psRay, CMesh* pcMesh, SFloat32Vec3* pasPositions, float32 fFar, bool bBackFaces, bool bMirrored, SMeshFaceTreeHit* psHit)
{
	SFloat32RayHit	sHit;
	int*			piCorners;
	int				iFace;
	float32			fBest;
	float32			fSwap;
	bool			bFound;
	bool			bMet;

	bFound = false;
	fBest = fFar;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		if (bMirrored)
		{
			bMet = psRay->MeetTriangle(&pasPositions[piCorners[0]], &pasPositions[piCorners[2]], &pasPositions[piCorners[1]], fBest, bBackFaces, &sHit);
			fSwap = sHit.fU;
			sHit.fU = sHit.fV;
			sHit.fV = fSwap;
		}
		else
		{
			bMet = psRay->MeetTriangle(&pasPositions[piCorners[0]], &pasPositions[piCorners[1]], &pasPositions[piCorners[2]], fBest, bBackFaces, &sHit);
		}
		if (bMet && (!bFound || (sHit.fDistance < fBest)))
		{
			fBest = sHit.fDistance;
			psHit->sHit = sHit;
			psHit->iFace = iFace;
			bFound = true;
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// iRays rays from all round the tree's box, each at a point in it: the
// tree must find what testing every face does, the same distance and the
// same face unless another is met as near.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeshFaceTreeRays(STestMeshFaceTreeRun* psRun, CMeshFaceTree* pcTree, CMesh* pcMesh, SFloat32Vec3* pasPositions, int iRays, bool bBackFaces, bool bMirrored, uint32 uiSeed)
{
	CRandom				cRandom;
	SFloat32Bounds		sBounds;
	SFloat32Vec3		sCentre;
	SFloat32Vec3		sSize;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sTarget;
	SFloat32Vec3		sDirection;
	SFloat32Ray			sRay;
	SMeshFaceTreeHit	sTree;
	SMeshFaceTreeHit	sEvery;
	SMeshFaceTreeCounts	sCounts;
	float32				fRadius;
	bool				bTree;
	bool				bEvery;
	int					i;

	psRun->iRays = 0;
	psRun->iHits = 0;
	psRun->iWrong = 0;
	psRun->uiNodes = 0;
	psRun->uiFaces = 0;

	cRandom.Init(uiSeed);
	pcTree->GetBounds(&sBounds);
	sBounds.GetCenter(&sCentre);
	sBounds.GetSize(&sSize);
	fRadius = (float32)sSize.Magnitude();
	for (i = 0; i < iRays; i++)
	{
		sDirection.Init(TestMeshFaceTreeNumber(&cRandom, -1, 1), TestMeshFaceTreeNumber(&cRandom, -1, 1), TestMeshFaceTreeNumber(&cRandom, -1, 1));
		if (sDirection.Magnitude() < 0.1)
		{
			continue;
		}
		sDirection.Normalize();
		sOrigin = sCentre + (sDirection * fRadius);
		sTarget.Init(TestMeshFaceTreeNumber(&cRandom, sBounds.sMinimum.x, sBounds.sMaximum.x), TestMeshFaceTreeNumber(&cRandom, sBounds.sMinimum.y, sBounds.sMaximum.y), TestMeshFaceTreeNumber(&cRandom, sBounds.sMinimum.z, sBounds.sMaximum.z));
		sDirection = sTarget - sOrigin;
		sRay.Init(&sOrigin, &sDirection);

		sCounts.uiNodes = 0;
		sCounts.uiFaces = 0;
		bTree = pcTree->Pick(&sRay, pcMesh, pasPositions, 10.0f, bBackFaces, bMirrored, &sTree, &sCounts);
		bEvery = TestMeshFaceTreeEveryFace(&sRay, pcMesh, pasPositions, 10.0f, bBackFaces, bMirrored, &sEvery);
		psRun->iRays++;
		psRun->uiNodes += sCounts.uiNodes;
		psRun->uiFaces += sCounts.uiFaces;
		if (bTree != bEvery)
		{
			psRun->iWrong++;
		}
		else if (bTree)
		{
			psRun->iHits++;
			if (sTree.sHit.fDistance != sEvery.sHit.fDistance)
			{
				psRun->iWrong++;
			}
			else if ((sTree.iFace == sEvery.iFace) && ((sTree.sHit.fU != sEvery.sHit.fU) || (sTree.sHit.fV != sEvery.sHit.fV)))
			{
				psRun->iWrong++;
			}
		}
	}
	cRandom.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A disc cut into 720 slivers from its centre, as a CAD export cuts a
// round pad, and 300 long thin strips across it at every angle, as a
// board's tracks are: faces whose spheres would be as wide as they are
// long.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestMeshFaceTreeSlivers(void)
{
	CRandom		cRandom;
	Ptr<CMesh>	pMesh;
	float32		fAngle;
	float32		fX;
	float32		fY;
	float32		fCos;
	float32		fSin;
	float32		fLength;
	float32		fZ;
	int			i;
	int			iCorner;

	pMesh = OMalloc<CMesh>();
	pMesh->AddCorner(0, 0, 0);
	for (i = 0; i < 720; i++)
	{
		fAngle = (float32)i * 3.14159265f / 360.0f;
		pMesh->AddCorner(50.0f * cosf(fAngle), 50.0f * sinf(fAngle), 0);
	}
	for (i = 0; i < 720; i++)
	{
		pMesh->AddFace(0, 1 + i, 1 + ((i + 1) % 720));
	}

	cRandom.Init(5);
	for (i = 0; i < 300; i++)
	{
		fAngle = TestMeshFaceTreeNumber(&cRandom, 0, 6.2831853f);
		fCos = cosf(fAngle);
		fSin = sinf(fAngle);
		fX = TestMeshFaceTreeNumber(&cRandom, -60, 60);
		fY = TestMeshFaceTreeNumber(&cRandom, -60, 60);
		fLength = TestMeshFaceTreeNumber(&cRandom, 20, 100);
		fZ = 0.1f + (0.01f * (float32)i);
		iCorner = pMesh->NumCorners();
		pMesh->AddCorner(fX, fY, fZ);
		pMesh->AddCorner(fX + (fCos * fLength), fY + (fSin * fLength), fZ);
		pMesh->AddCorner(fX + (fCos * fLength) - (fSin * 0.05f), fY + (fSin * fLength) + (fCos * 0.05f), fZ);
		pMesh->AddCorner(fX - (fSin * 0.05f), fY + (fCos * 0.05f), fZ);
		pMesh->AddFace(iCorner, iCorner + 1, iCorner + 2);
		pMesh->AddFace(iCorner, iCorner + 2, iCorner + 3);
	}
	cRandom.Kill();
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Goober's 6134 faces as bound: the tree finds what testing every face
// does, from the front, from both sides and mirrored, looking at a small
// part of the faces.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTreeGoober(void)
{
	Ptr<CScene>				pScene;
	CMesh*					pcMesh;
	CMeshFaceTree			cTree;
	STestMeshFaceTreeRun	sRun;

	pScene = OMalloc<CScene>();
	AssertTrue(pScene->ReadFile(TEST_MESH_FACE_TREE_GOOBER));
	pcMesh = &pScene->mapInstances.Get(0)->mapMeshes.Get(0)->mpEditor->mpMesh;
	AssertInt(6134, pcMesh->NumFaces());

	cTree.Init();
	cTree.Build(pcMesh, NULL);
	AssertFalse(cTree.IsEmpty());
	AssertTrue(cTree.NumNodes() < (size)(2 * pcMesh->NumFaces()));

	TestMeshFaceTreeRays(&sRun, &cTree, pcMesh, pcMesh->GetPosition(0), 3000, false, false, 11);
	AssertInt(0, sRun.iWrong);
	AssertTrue(sRun.iHits > 500);
	AssertTrue(sRun.uiFaces < (size)sRun.iRays * 6);  //2.85 faces a ray, 16 nodes, 64-bit Release 2026-12-18.

	TestMeshFaceTreeRays(&sRun, &cTree, pcMesh, pcMesh->GetPosition(0), 1000, true, false, 12);
	AssertInt(0, sRun.iWrong);
	TestMeshFaceTreeRays(&sRun, &cTree, pcMesh, pcMesh->GetPosition(0), 1000, false, true, 13);
	AssertInt(0, sRun.iWrong);
	AssertTrue(sRun.iHits > 100);
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Slivers: still found right, and a ray tests far fewer faces than there
// are.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTreeSliverMesh(void)
{
	Ptr<CMesh>				pMesh;
	CMeshFaceTree			cTree;
	STestMeshFaceTreeRun	sRun;

	pMesh = TestMeshFaceTreeSlivers();
	AssertInt(1320, pMesh->NumFaces());
	cTree.Init();
	cTree.Build(&pMesh, NULL);
	TestMeshFaceTreeRays(&sRun, &cTree, &pMesh, pMesh->GetPosition(0), 3000, true, false, 21);
	AssertInt(0, sRun.iWrong);
	AssertTrue(sRun.iHits > 200);
	AssertTrue(sRun.uiFaces < (size)sRun.iRays * 30);  //15.6 faces a ray, 28 nodes: the disc's 720 slivers meet at its centre.
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No faces, one face, and many faces in one place (their centres the
// same, so no split along any axis parts them).
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTreeSmall(void)
{
	Ptr<CMesh>				pMesh;
	CMeshFaceTree			cTree;
	SFloat32Ray				sRay;
	SFloat32Vec3			sOrigin;
	SFloat32Vec3			sDirection;
	SMeshFaceTreeHit		sHit;
	STestMeshFaceTreeRun	sRun;
	int						i;

	pMesh = OMalloc<CMesh>();
	cTree.Init();
	cTree.Build(&pMesh, NULL);
	AssertTrue(cTree.IsEmpty());
	sOrigin.Init(0.2f, 0.2f, 5);
	sDirection.Init(0, 0, -1);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(cTree.Pick(&sRay, &pMesh, NULL, 100, false, false, &sHit, NULL));

	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(1, 0, 0);
	pMesh->AddCorner(0, 1, 0);
	pMesh->AddFace(0, 1, 2);
	cTree.Build(&pMesh, NULL);
	AssertSize(1, cTree.NumNodes());
	AssertTrue(cTree.Pick(&sRay, &pMesh, NULL, 100, false, false, &sHit, NULL));
	AssertInt(0, sHit.iFace);
	AssertFloat(5.0f, sHit.sHit.fDistance, 4);
	AssertFalse(cTree.Pick(&sRay, &pMesh, NULL, 4.9f, false, false, &sHit, NULL));
	AssertFalse(cTree.Pick(&sRay, &pMesh, NULL, 100, false, true, &sHit, NULL));
	AssertTrue(cTree.Pick(&sRay, &pMesh, NULL, 100, true, true, &sHit, NULL));
	AssertFloat(0.2f, sHit.sHit.fU, 4);
	AssertFloat(0.2f, sHit.sHit.fV, 4);

	for (i = 0; i < 40; i++)
	{
		pMesh->AddFace(0, 1, 2);
	}
	cTree.Build(&pMesh, NULL);
	AssertTrue(cTree.NumNodes() > 1);
	TestMeshFaceTreeRays(&sRun, &cTree, &pMesh, pMesh->GetPosition(0), 200, true, false, 31);
	AssertInt(0, sRun.iWrong);
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTree(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshFaceTreeSmall();
	TestMeshFaceTreeSliverMesh();
	TestMeshFaceTreeGoober();

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
