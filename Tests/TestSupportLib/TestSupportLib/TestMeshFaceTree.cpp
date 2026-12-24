#include <math.h>
#include "BaseLib/Float32Triangle.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Mallocator.h"
#include "BaseLib/StdRandom.h"
#include "StandardLib/Objects.h"
#include "SupportLib/AnimationPlayer.h"
#include "SupportLib/MeshFaceTree.h"
#include "SupportLib/Scene.h"
#include "TestLib/Assert.h"


#define TEST_MESH_FACE_TREE_GOOBER	"Input" _FS_ "Scene" _FS_ "Goober.DRG"
#ifdef NO_65X
#define TEST_MESH_FACE_TREE_SHARE		50	//The 65s simulate floats: a fiftieth of the rays keeps the slivers under the 4G instructions a 65 suite gives a test.
#else
#define TEST_MESH_FACE_TREE_SHARE		1
#endif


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
//
//////////////////////////////////////////////////////////////////////////
static SMeshFaceTreeQuery* TestMeshFaceTreeQuery(SMeshFaceTreeQuery* psQuery, SFloat32Ray* psRay, float32 fFar, bool bBackFaces)
{
	psQuery->psRay = psRay;
	psQuery->fFar = fFar;
	psQuery->bBackFaces = bBackFaces;
	psQuery->paiTwoSided = NULL;
	return psQuery;
}


//////////////////////////////////////////////////////////////////////////
//
// The face the ray meets first by testing every face, as the tree should
// find it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestMeshFaceTreeEveryFace(SFloat32Ray* psRay, CMesh* pcMesh, SFloat32Vec3* pasPositions, float32 fFar, bool bBackFaces, SMeshFaceTreeHit* psHit)
{
	SFloat32RayHit	sHit;
	int*			piCorners;
	int				iFace;
	float32			fBest;
	bool			bFound;

	bFound = false;
	fBest = fFar;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		if (psRay->MeetTriangle(&pasPositions[piCorners[0]], &pasPositions[piCorners[1]], &pasPositions[piCorners[2]], fBest, bBackFaces, &sHit) && (!bFound || (sHit.fDistance < fBest)))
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
static void TestMeshFaceTreeRays(STestMeshFaceTreeRun* psRun, CMeshFaceTree* pcTree, CMesh* pcMesh, SFloat32Vec3* pasPositions, int iRays, bool bBackFaces, uint32 uiSeed)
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
	SMeshFaceTreeQuery	sQuery;
	float32				fRadius;
	bool				bTree;
	bool				bEvery;
	int					i;

	iRays = (iRays + TEST_MESH_FACE_TREE_SHARE - 1) / TEST_MESH_FACE_TREE_SHARE;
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
		bTree = pcTree->Pick(TestMeshFaceTreeQuery(&sQuery, &sRay, 10.0f, bBackFaces), pcMesh, pasPositions, &sTree, &sCounts);
		bEvery = TestMeshFaceTreeEveryFace(&sRay, pcMesh, pasPositions, 10.0f, bBackFaces, &sEvery);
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

	pMesh = OPMalloc<CMesh>();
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
// does, from the front and from both sides, looking at a small
// part of the faces.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTreeGoober(void)
{
	Ptr<CScene>				pScene;
	CMesh*					pcMesh;
	CMeshFaceTree			cTree;
	STestMeshFaceTreeRun	sRun;

	pScene = OPMalloc<CScene>();
	AssertTrue(pScene->ReadFile(TEST_MESH_FACE_TREE_GOOBER));
	pcMesh = &pScene->mapInstances.Get(0)->mapMeshes.Get(0)->mpEditor->mpMesh;
	AssertInt(6134, pcMesh->NumFaces());

	cTree.Init();
	cTree.Build(pcMesh, NULL);
	AssertFalse(cTree.IsEmpty());
	AssertTrue(cTree.NumNodes() < (size)(2 * pcMesh->NumFaces()));

	TestMeshFaceTreeRays(&sRun, &cTree, pcMesh, pcMesh->GetPosition(0), 3000, false, 11);
	AssertInt(0, sRun.iWrong);
	AssertTrue(sRun.iHits * 4 > sRun.iRays);  //1679 of 2998.
	AssertTrue(sRun.uiFaces < (size)sRun.iRays * 6);  //2.85 faces a ray, 16 nodes, 64-bit Release 2026-12-18.

	TestMeshFaceTreeRays(&sRun, &cTree, pcMesh, pcMesh->GetPosition(0), 1000, true, 12);
	AssertInt(0, sRun.iWrong);
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Goober walking: a tree built in the bind pose and only refitted, and one
// refitted or rebuilt, each find what testing every posed face does at
// ten frames of the walk.  The refitted boxes grow, but not past the
// rebuild's limit.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTreeWalk(void)
{
	Ptr<CScene>					pScene;
	Ptr<CInstance>				pInstance;
	Ptr<CInstanceMesh>			pInstanceMesh;
	Ptr<CSceneAnimation>		pAnimation;
	Ptr<CConnectionAnimation>	pTrack;
	Ptr<CAnimationPlayer>		pPlayer;
	CMesh*						pcMesh;
	CMeshFaceTree				cRefitted;
	CMeshFaceTree				cFollowing;
	CArrayFloat32Vec3			asPositions;
	STestMeshFaceTreeRun		sRun;
	size						i;
	int							iWrong;
	int							iHits;
	int							iRays;
	int							iRebuilds;
	float32						fGrown;
	float32						fMostGrown;
	float32						fMoved;

	pScene = OPMalloc<CScene>();
	AssertTrue(pScene->ReadFile(TEST_MESH_FACE_TREE_GOOBER));
	pInstance = pScene->mapInstances.Get(0);
	pInstanceMesh = pInstance->mapMeshes.Get(0);
	pcMesh = &pInstanceMesh->mpEditor->mpMesh;
	pAnimation = pScene->mapAnimations.Get(0);
	pTrack = pAnimation->mapTracks.Get(0);

	cRefitted.Init();
	cFollowing.Init();
	cRefitted.Build(pcMesh, NULL);
	cFollowing.Build(pcMesh, NULL);
	asPositions.Init();
	pPlayer = OPMalloc<CAnimationPlayer>(pAnimation, pInstance, true);
	iWrong = 0;
	iHits = 0;
	iRays = 0;
	iRebuilds = 0;
	fMostGrown = 0.0f;
	fMoved = 0.0f;
	for (i = 0; i < pTrack->NumKeys(); i += 8)
	{
		pPlayer->SetTime(pTrack->GetKey(i)->fTime);
		pPlayer->Apply();
		pScene->UpdateConnections();
		AssertTrue(pInstanceMesh->Pose(&asPositions));
		AssertSize((size)pcMesh->NumCorners(), asPositions.NumElements());
		fMoved = (fMoved > fabsf(asPositions.Get(0)->x - pcMesh->GetPosition(0)->x)) ? fMoved : fabsf(asPositions.Get(0)->x - pcMesh->GetPosition(0)->x);

		fGrown = cRefitted.Refit(pcMesh, asPositions.GetData()) / cRefitted.BuiltArea();
		fMostGrown = (fGrown > fMostGrown) ? fGrown : fMostGrown;
		if (cFollowing.RefitOrRebuild(pcMesh, asPositions.GetData()))
		{
			iRebuilds++;
		}

		TestMeshFaceTreeRays(&sRun, &cRefitted, pcMesh, asPositions.GetData(), 300, false, 40 + (uint32)i);
		iWrong += sRun.iWrong;
		iHits += sRun.iHits;
		iRays += sRun.iRays;
		TestMeshFaceTreeRays(&sRun, &cFollowing, pcMesh, asPositions.GetData(), 300, false, 140 + (uint32)i);
		iWrong += sRun.iWrong;
		iHits += sRun.iHits;
		iRays += sRun.iRays;
	}
	AssertInt(0, iWrong);
	AssertTrue(iHits * 4 > iRays);
	AssertTrue(fMoved > 0.01f);
	AssertTrue(fMostGrown > 1.0f);
	AssertTrue(fMostGrown < MESH_FACE_TREE_REBUILD);
	AssertInt(0, iRebuilds);

	for (i = 0; i < asPositions.NumElements(); i++)
	{
		*asPositions.Get(i) = *asPositions.Get(i) * 3.0f;
	}
	AssertTrue(cFollowing.RefitOrRebuild(pcMesh, asPositions.GetData()));
	AssertFloat(cFollowing.BuiltArea(), cFollowing.SummedArea(), 2);
	AssertFalse(cFollowing.RefitOrRebuild(pcMesh, asPositions.GetData()));
	TestMeshFaceTreeRays(&sRun, &cFollowing, pcMesh, asPositions.GetData(), 300, false, 99);
	AssertInt(0, sRun.iWrong);

	asPositions.Kill();
	cFollowing.Kill();
	cRefitted.Kill();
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
	TestMeshFaceTreeRays(&sRun, &cTree, &pMesh, pMesh->GetPosition(0), 3000, true, 21);
	AssertInt(0, sRun.iWrong);
	AssertTrue(sRun.iHits * 20 > sRun.iRays);  //297 of 2999.
	AssertTrue(sRun.uiFaces < (size)sRun.iRays * 30);  //15.6 faces a ray, 28 nodes: the disc's 720 slivers meet at its centre.
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest place to points in and about the slivers' box is as near as
// testing every face finds, but for rounding, and on the face it says.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTreeNearest(void)
{
	Ptr<CMesh>				pMesh;
	CMeshFaceTree			cTree;
	CRandom					cRandom;
	SFloat32Bounds			sBounds;
	SFloat32Vec3			sCentre;
	SFloat32Vec3			sSize;
	SFloat32Vec3			sPoint;
	SFloat32Vec3			sOn;
	SFloat32Triangle		sTriangle;
	SMeshFaceTreeNearest	sNearest;
	SMeshFaceTreeCounts		sCounts;
	int*					piCorners;
	float32					fBest;
	int						iWrong;
	int						iPoints;
	int						iFace;
	int						i;

	pMesh = TestMeshFaceTreeSlivers();
	cTree.Init();
	AssertFalse(cTree.Nearest(&sPoint, 100.0f, &pMesh, NULL, &sNearest, NULL));
	cTree.Build(&pMesh, NULL);
	cTree.GetBounds(&sBounds);
	sBounds.GetCenter(&sCentre);
	sBounds.GetSize(&sSize);
	cRandom.Init(41);
	iPoints = 1000 / TEST_MESH_FACE_TREE_SHARE;
	iWrong = 0;
	sCounts.uiNodes = 0;
	sCounts.uiFaces = 0;
	for (i = 0; i < iPoints; i++)
	{
		sPoint.Init(TestMeshFaceTreeNumber(&cRandom, -0.7f, 0.7f) * sSize.x, TestMeshFaceTreeNumber(&cRandom, -0.7f, 0.7f) * sSize.y, TestMeshFaceTreeNumber(&cRandom, -0.3f, 0.3f) * sSize.x);  //The disc is flat.
		sPoint += sCentre;
		if (!cTree.Nearest(&sPoint, 1e10f, &pMesh, NULL, &sNearest, &sCounts))
		{
			iWrong++;
			continue;
		}
		fBest = 1e10f;
		for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
		{
			piCorners = pMesh->GetFaceCorners(iFace);
			sTriangle.Init(pMesh->GetPosition(piCorners[0]), pMesh->GetPosition(piCorners[1]), pMesh->GetPosition(piCorners[2]));
			fBest = (sTriangle.Distance(&sPoint) < fBest) ? sTriangle.Distance(&sPoint) : fBest;
		}
		piCorners = pMesh->GetFaceCorners(sNearest.iFace);
		sTriangle.Init(pMesh->GetPosition(piCorners[0]), pMesh->GetPosition(piCorners[1]), pMesh->GetPosition(piCorners[2]));
		sTriangle.ClosestPoint(&sOn, &sPoint);
		iWrong += ((fabsf(sNearest.fDistance - fBest) <= fBest * 1e-5f) && (sOn.x == sNearest.sPoint.x) && (sOn.y == sNearest.sPoint.y) && (sOn.z == sNearest.sPoint.z)) ? 0 : 1;
		iWrong += cTree.Nearest(&sPoint, fBest * 0.99f, &pMesh, NULL, &sNearest, NULL) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertTrue(sCounts.uiFaces < (size)iPoints * 20);  //9.4 faces a point, 21 nodes.
	cRandom.Kill();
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
	SMeshFaceTreeQuery		sQuery;
	STestMeshFaceTreeRun	sRun;
	int						i;

	pMesh = OPMalloc<CMesh>();
	cTree.Init();
	cTree.Build(&pMesh, NULL);
	AssertTrue(cTree.IsEmpty());
	sOrigin.Init(0.2f, 0.2f, 5);
	sDirection.Init(0, 0, -1);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(cTree.Pick(TestMeshFaceTreeQuery(&sQuery, &sRay, 100, false), &pMesh, NULL, &sHit, NULL));

	pMesh->AddCorner(0, 0, 0);
	pMesh->AddCorner(1, 0, 0);
	pMesh->AddCorner(0, 1, 0);
	pMesh->AddFace(0, 1, 2);
	cTree.Build(&pMesh, NULL);
	AssertSize(1, cTree.NumNodes());
	AssertTrue(cTree.Pick(TestMeshFaceTreeQuery(&sQuery, &sRay, 100, false), &pMesh, NULL, &sHit, NULL));
	AssertInt(0, sHit.iFace);
	AssertFloat(5.0f, sHit.sHit.fDistance, 4);
	AssertFloat(0.2f, sHit.sHit.fU, 4);
	AssertFloat(0.2f, sHit.sHit.fV, 4);
	AssertFalse(cTree.Pick(TestMeshFaceTreeQuery(&sQuery, &sRay, 4.9f, false), &pMesh, NULL, &sHit, NULL));
	sOrigin.Init(0.2f, 0.2f, -5);
	sDirection.Init(0, 0, 1);
	sRay.Init(&sOrigin, &sDirection);
	AssertFalse(cTree.Pick(TestMeshFaceTreeQuery(&sQuery, &sRay, 100, false), &pMesh, NULL, &sHit, NULL));
	AssertTrue(cTree.Pick(TestMeshFaceTreeQuery(&sQuery, &sRay, 100, true), &pMesh, NULL, &sHit, NULL));
	AssertFloat(5.0f, sHit.sHit.fDistance, 4);
	AssertFloat(0.2f, sHit.sHit.fU, 4);
	AssertFloat(0.2f, sHit.sHit.fV, 4);

	for (i = 0; i < 40; i++)
	{
		pMesh->AddFace(0, 1, 2);
	}
	cTree.Build(&pMesh, NULL);
	AssertTrue(cTree.NumNodes() > 1);
	TestMeshFaceTreeRays(&sRun, &cTree, &pMesh, pMesh->GetPosition(0), 200, true, 31);
	AssertInt(0, sRun.iWrong);
	cTree.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshFaceTree(void)
{
#ifndef NO_65X
	lsize	uiMaxDebugAllocatorSize;
#endif

	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestMeshFaceTreeSmall();
	TestMeshFaceTreeSliverMesh();
	TestMeshFaceTreeNearest();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it, even at a fiftieth of the rays: Goober's trees are built and his faces tested one by one in simulated floats.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(32 MB);  //Goober's images are bigger than the debug allocator's limit.
	TestMeshFaceTreeGoober();
	TestMeshFaceTreeWalk();
	InitAllocatorDebug(uiMaxDebugAllocatorSize);
#endif

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
