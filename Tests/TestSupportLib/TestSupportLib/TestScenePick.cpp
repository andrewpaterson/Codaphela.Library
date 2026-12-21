#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Mallocator.h"
#include "BaseLib/StdRandom.h"
#include "StandardLib/Objects.h"
#include "SupportLib/AnimationPlayer.h"
#include "SupportLib/ScenePick.h"
#include "TestLib/Assert.h"


#define TEST_SCENE_PICK_GOOBER	"Input" _FS_ "Scene" _FS_ "Goober.DRG"


//////////////////////////////////////////////////////////////////////////
//
// A square two wide, its front up z.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestScenePickSquare(void)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(-1, -1, 0);
	pEditor->AddCorner(1, -1, 0);
	pEditor->AddCorner(1, 1, 0);
	pEditor->AddCorner(-1, 1, 0);
	pEditor->AddFace(0, 1, 2);
	pEditor->AddFace(0, 2, 3);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance of pEditor placed by one connection of its own.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CInstance> TestScenePickPlace(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor, SFloat4x4* psMatrix)
{
	Ptr<CInstance>		pInstance;
	Ptr<CInstanceMesh>	pInstanceMesh;
	Ptr<CConnection>	pConnection;

	pInstance = OPMalloc<CInstance>();
	pConnection = OPMalloc<CConnection>();
	pConnection->msLocalMatrix = *psMatrix;
	pInstance->mapConnections.Add(pConnection);
	pInstanceMesh = pInstance->AddMesh(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pScene->mapInstances.Add(pInstance);
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestScenePickRay(Ptr<CScenePick> pPick, float32 fZ, float32 fDirectionZ, float32 fFar, SScenePickHit* psHit)
{
	SFloat32Ray		sRay;
	SFloat32Vec3	sOrigin;
	SFloat32Vec3	sDirection;

	sOrigin.Init(0.2f, 0.3f, fZ);
	sDirection.Init(0, 0, fDirectionZ);
	sRay.Init(&sOrigin, &sDirection);
	return pPick->Pick(&sRay, fFar, psHit);
}


//////////////////////////////////////////////////////////////////////////
//
// Squares placed down z: the nearest shown one is picked, from its front
// only; a mirrored one's front is still up z, as the renderers turn its
// faces; one scaled to a hundredth is still picked; and none past the far
// end.
//
//////////////////////////////////////////////////////////////////////////
void TestScenePickRigid(void)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	pSquare;
	Ptr<CInstance>		pLow;
	Ptr<CInstance>		pHigh;
	Ptr<CInstance>		pSmall;
	Ptr<CScenePick>		pPick;
	SFloat4x4			sMatrix;
	SScenePickHit		sHit;

	pScene = OPMalloc<CScene>();
	pSquare = TestScenePickSquare();
	Float4x4Translation(&sMatrix, 0, 0, -5);
	pLow = TestScenePickPlace(pScene, pSquare, &sMatrix);
	Float4x4Translation(&sMatrix, 0, 0, -2);
	pHigh = TestScenePickPlace(pScene, pSquare, &sMatrix);
	pScene->UpdateConnections();
	pPick = OTMalloc<CScenePick>(pScene);

	AssertTrue(TestScenePickRay(pPick, 5, -1, 100, &sHit));
	AssertTrue(sHit.pcInstance == &pHigh);
	AssertTrue(sHit.pcInstanceMesh == &pHigh->mapMeshes.Get(0));
	AssertFloat(7.0f, sHit.sHit.fDistance, 4);
	AssertFloat(0.2f, sHit.sPoint.x, 4);
	AssertFloat(0.3f, sHit.sPoint.y, 4);
	AssertFloat(-2.0f, sHit.sPoint.z, 4);
	AssertTrue((sHit.iFace == 0) || (sHit.iFace == 1));
	AssertFalse(TestScenePickRay(pPick, 5, -1, 6.9f, &sHit));
	AssertFalse(TestScenePickRay(pPick, -20, 1, 100, &sHit));

	pHigh->Hide();
	AssertTrue(TestScenePickRay(pPick, 5, -1, 100, &sHit));
	AssertTrue(sHit.pcInstance == &pLow);
	AssertFloat(10.0f, sHit.sHit.fDistance, 4);
	pHigh->Show();

	sMatrix.Identity();
	sMatrix.x.x = -1.0f;
	sMatrix.pos.Init(0, 0, -2, 1);
	pHigh->mapConnections.Get(0)->msLocalMatrix = sMatrix;
	pScene->UpdateConnections();
	AssertTrue(TestScenePickRay(pPick, 5, -1, 100, &sHit));
	AssertTrue(sHit.pcInstance == &pHigh);
	AssertFloat(7.0f, sHit.sHit.fDistance, 4);
	AssertFloat(-2.0f, sHit.sPoint.z, 4);
	AssertFalse(TestScenePickRay(pPick, -20, 1, 100, &sHit));

	pHigh->Hide();
	pLow->Hide();
	sMatrix.Identity();
	sMatrix.x.x = 0.01f;
	sMatrix.y.y = 0.01f;
	sMatrix.z.z = 0.01f;
	sMatrix.pos.Init(0.2f, 0.3f, 1, 1);
	pSmall = TestScenePickPlace(pScene, pSquare, &sMatrix);
	pScene->UpdateConnections();
	AssertTrue(TestScenePickRay(pPick, 5, -1, 100, &sHit));
	AssertTrue(sHit.pcInstance == &pSmall);
	AssertFloat(4.0f, sHit.sHit.fDistance, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// The face the ray meets first of every posed face, as the pick should
// find it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestScenePickEveryFace(SFloat32Ray* psRay, CMesh* pcMesh, SFloat32Vec3* pasPositions, SFloat32RayHit* psHit, int* piFace)
{
	SFloat32RayHit	sHit;
	int*			piCorners;
	int				iFace;
	float32			fBest;
	bool			bFound;

	bFound = false;
	fBest = 1000.0f;
	for (iFace = 0; iFace < pcMesh->NumFaces(); iFace++)
	{
		piCorners = pcMesh->GetFaceCorners(iFace);
		if (psRay->MeetTriangle(&pasPositions[piCorners[0]], &pasPositions[piCorners[1]], &pasPositions[piCorners[2]], fBest, false, &sHit) && (!bFound || (sHit.fDistance < fBest)))
		{
			fBest = sHit.fDistance;
			*psHit = sHit;
			*piFace = iFace;
			bFound = true;
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float32 TestScenePickNumber(CRandom* pcRandom, float32 fMin, float32 fMax)
{
	return fMin + ((fMax - fMin) * (float32)pcRandom->Next(0, 1000000) / 1000000.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// Goober walking: at ten frames of the walk the pick finds what testing
// every posed face does, for rays from all round at points in the posed
// mesh's box, and rays that miss its box find nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestScenePickGoober(void)
{
	Ptr<CScene>					pScene;
	Ptr<CInstance>				pInstance;
	Ptr<CInstanceMesh>			pInstanceMesh;
	Ptr<CSceneAnimation>		pAnimation;
	Ptr<CConnectionAnimation>	pTrack;
	Ptr<CAnimationPlayer>		pPlayer;
	Ptr<CScenePick>				pPick;
	Ptr<CMesh>					pOutput;
	CArrayFloat32Vec3			asPositions;
	CRandom						cRandom;
	SFloat32Bounds				sBounds;
	SFloat32Vec3				sCentre;
	SFloat32Vec3				sSize;
	SFloat32Vec3				sOrigin;
	SFloat32Vec3				sTarget;
	SFloat32Vec3				sDirection;
	SFloat32Ray					sRay;
	SScenePickHit				sPicked;
	SFloat32RayHit				sEvery;
	size						i;
	int							j;
	int							iFace;
	int							iWrong;
	int							iHits;
	int							iRays;
	int							iMissed;
	bool						bPicked;
	bool						bEvery;

	pScene = OPMalloc<CScene>();
	AssertTrue(pScene->ReadFile(TEST_SCENE_PICK_GOOBER));
	pInstance = pScene->mapInstances.Get(0);
	pInstanceMesh = pInstance->mapMeshes.Get(0);
	pAnimation = pScene->mapAnimations.Get(0);
	pTrack = pAnimation->mapTracks.Get(0);
	pPlayer = OPMalloc<CAnimationPlayer>(pAnimation, pInstance, true);
	pPick = OTMalloc<CScenePick>(pScene);

	asPositions.Init();
	cRandom.Init(51);
	iWrong = 0;
	iHits = 0;
	iRays = 0;
	iMissed = 0;
	for (i = 0; i < pTrack->NumKeys(); i += 8)
	{
		pPlayer->SetTime(pTrack->GetKey(i)->fTime);
		pPlayer->Apply();
		pScene->UpdateConnections();
		AssertTrue(pInstanceMesh->Pose(&asPositions));
		pOutput = pInstanceMesh->mpEditor->GetOutput();
		sBounds.Init(asPositions.GetData(), sizeof(SFloat32Vec3), asPositions.NumElements());
		sBounds.GetCenter(&sCentre);
		sBounds.GetSize(&sSize);

		for (j = 0; j < 200; j++)
		{
			sDirection.Init(TestScenePickNumber(&cRandom, -1, 1), TestScenePickNumber(&cRandom, -1, 1), TestScenePickNumber(&cRandom, -1, 1));
			if (sDirection.Magnitude() < 0.1)
			{
				continue;
			}
			sDirection.Normalize();
			sOrigin = sCentre + (sDirection * (float32)sSize.Magnitude());
			sTarget.Init(TestScenePickNumber(&cRandom, sBounds.sMinimum.x, sBounds.sMaximum.x), TestScenePickNumber(&cRandom, sBounds.sMinimum.y, sBounds.sMaximum.y), TestScenePickNumber(&cRandom, sBounds.sMinimum.z, sBounds.sMaximum.z));
			sDirection = sTarget - sOrigin;
			sRay.Init(&sOrigin, &sDirection);

			iRays++;
			bPicked = pPick->Pick(&sRay, 1000.0f, &sPicked);
			bEvery = TestScenePickEveryFace(&sRay, &pOutput, asPositions.GetData(), &sEvery, &iFace);
			if (bPicked != bEvery)
			{
				iWrong++;
			}
			else if (bPicked)
			{
				iHits++;
				if ((sPicked.sHit.fDistance != sEvery.fDistance) || (sPicked.pcInstanceMesh != &pInstanceMesh))
				{
					iWrong++;
				}
			}

			sDirection = sOrigin - sCentre;
			sRay.Init(&sOrigin, &sDirection);
			if (pPick->Pick(&sRay, 1000.0f, &sPicked))
			{
				iMissed++;
			}
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iHits * 4 > iRays);
	AssertInt(0, iMissed);

	cRandom.Kill();
	asPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestScenePick(void)
{
#ifndef NO_65X
	lsize	uiMaxDebugAllocatorSize;
#endif

	BeginTests();

	DataIOInit();
	ObjectsInit();

	TestScenePickRigid();
#ifndef NO_65X	//Over the 4G instructions a 65 suite gives it, even at a fiftieth of the rays: Goober is posed and his faces tested one by one in simulated floats.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(32 MB);  //Goober's images are bigger than the debug allocator's limit.
	TestScenePickGoober();
	InitAllocatorDebug(uiMaxDebugAllocatorSize);
#endif

	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}
