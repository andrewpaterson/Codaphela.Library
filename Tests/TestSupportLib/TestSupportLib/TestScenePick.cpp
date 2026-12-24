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
// Passes over pvData's instance's mesh, or every one for NULL.
//
//////////////////////////////////////////////////////////////////////////
static bool TestScenePickPassOver(CInstanceMesh* pcInstanceMesh, void* pvData)
{
	return (pvData == NULL) || (&((CInstance*)pvData)->mapMeshes.Get(0) == pcInstanceMesh);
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


//The square with a face 5 above it.
static Ptr<CMeshEditor> TestScenePickRaised(void)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = TestScenePickSquare();
	pEditor->AddCorner(0, 0, 5);
	pEditor->AddCorner(1, 0, 5);
	pEditor->AddCorner(0, 1, 5);
	pEditor->AddFace(4, 5, 6);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// The back of a face is picked if its material is two sided: the mesh's own,
// or one its instance has in that one's place, and a face of another
// material isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestScenePickTwoSided(void)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	pSquare;
	Ptr<CInstance>		pInstance;
	Ptr<CMaterial>		pOneSided;
	Ptr<CMaterial>		pTwoSided;
	Ptr<CScenePick>		pPick;
	CMeshMaterials*		pcMaterials;
	SFloat4x4			sMatrix;
	SScenePickHit		sHit;

	pScene = OPMalloc<CScene>();
	pSquare = TestScenePickSquare();
	pOneSided = OPMalloc<CMaterial>();
	pTwoSided = OPMalloc<CMaterial>();
	pTwoSided->msProperties.mbTwoSided = true;
	pcMaterials = &pSquare->mpMesh->mcMaterials;
	pcMaterials->mbInUse = true;
	pcMaterials->mapMaterials.Add(pOneSided);
	pcMaterials->mapMaterials.Add(pTwoSided);
	pcMaterials->mcFaces.Resize(2);
	pcMaterials->mcFaces.SetValue(0, 0);  //The half under y = x.
	pcMaterials->mcFaces.SetValue(1, 1);
	sMatrix.Identity();
	pInstance = TestScenePickPlace(pScene, pSquare, &sMatrix);
	pScene->UpdateConnections();
	pPick = OTMalloc<CScenePick>(pScene);

	//The ray is at (0.2, 0.3), in the second face.
	AssertTrue(TestScenePickRay(pPick, 5, -1, 100, &sHit));
	AssertInt(1, sHit.iFace);
	AssertTrue(TestScenePickRay(pPick, -5, 1, 100, &sHit));
	AssertInt(1, sHit.iFace);
	AssertFloat(5.0f, sHit.sHit.fDistance, 4);
	pcMaterials->mcFaces.SetValue(1, 0);
	AssertFalse(TestScenePickRay(pPick, -5, 1, 100, &sHit));

	pInstance->mapMeshes.Get(0)->mapMaterials.Add(pTwoSided);
	AssertTrue(TestScenePickRay(pPick, -5, 1, 100, &sHit));
	pcMaterials->mcFaces.SetValue(1, 1);
	pInstance->mapMeshes.Get(0)->mapMaterials.RemoveAll();
	pInstance->mapMeshes.Get(0)->mapMaterials.Add(Ptr<CMaterial>());
	pInstance->mapMeshes.Get(0)->mapMaterials.Add(pOneSided);
	AssertFalse(TestScenePickRay(pPick, -5, 1, 100, &sHit));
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
	SFloat32Ray			sRay;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sDirection;
	SFloat4x4			sMatrix;
	SFloat4x4			sTurn;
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

	//Passed over, the nearer one is picked through, and nothing is met with both passed over.
	sOrigin.Init(0.2f, 0.3f, 5.0f);
	sDirection.Init(0, 0, -1.0f);
	sRay.Init(&sOrigin, &sDirection);
	AssertTrue(pPick->Pick(&sRay, 100.0f, &sHit, TestScenePickPassOver, &pHigh));
	AssertTrue(sHit.pcInstance == &pLow);
	AssertTrue(pPick->Pick(&sRay, 100.0f, &sHit, TestScenePickPassOver, &pLow));
	AssertTrue(sHit.pcInstance == &pHigh);
	AssertFalse(pPick->Pick(&sRay, 100.0f, &sHit, TestScenePickPassOver, NULL));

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

	//One turned about each axis, twice the size, is met where the ray meets its plane, whose middle is where it's placed.
	pSmall->Hide();
	Float4x4RotationX(&sMatrix, 0.4f);
	Float4x4RotationY(&sTurn, 0.3f);
	Float4x4Multiply(&sMatrix, &sMatrix, &sTurn);
	Float4x4RotationZ(&sTurn, 0.7f);
	Float4x4Multiply(&sMatrix, &sMatrix, &sTurn);
	sMatrix.x *= 2.0f;
	sMatrix.y *= 2.0f;
	sMatrix.z *= 2.0f;
	sMatrix.pos.Init(0.3f, 0.1f, -2, 1);
	pLow = TestScenePickPlace(pScene, pSquare, &sMatrix);
	pScene->UpdateConnections();
	AssertTrue(TestScenePickRay(pPick, 5, -1, 100, &sHit));
	AssertTrue(sHit.pcInstance == &pLow);
	AssertFloat(0.2f, sHit.sPoint.x, 4);
	AssertFloat(0.3f, sHit.sPoint.y, 4);
	AssertFloat(-2.0f - ((0.2f - 0.3f) * sMatrix.z.x + (0.3f - 0.1f) * sMatrix.z.y) / sMatrix.z.z, sHit.sPoint.z, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// An editor given a mesh made elsewhere is picked by it and asked for
// nothing, though it has changed since: two instances of the one share
// it, one mirrored and scaled, and the bounds are where they are in the
// world.  Given NULL, it's asked again.
//
//////////////////////////////////////////////////////////////////////////
void TestScenePickSetMade(void)
{
	Ptr<CScene>			pScene;
	Ptr<CScenePick>		pPick;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshEditor>	pLarge;
	Ptr<CInstance>		pNear;
	Ptr<CInstance>		pFar;
	SScenePickHit		sHit;
	SFloat32Bounds		sBounds;
	SFloat4x4			sMatrix;

	pScene = OPMalloc<CScene>();
	pEditor = TestScenePickSquare();
	sMatrix.Init();
	sMatrix.pos.Init(0, 0, 2.0f, 1.0f);
	pNear = TestScenePickPlace(pScene, pEditor, &sMatrix);
	sMatrix.Init();
	sMatrix.x.x = -2.0f;
	sMatrix.pos.Init(0, 0, -3.0f, 1.0f);
	pFar = TestScenePickPlace(pScene, pEditor, &sMatrix);
	pScene->UpdateConnections();

	pLarge = TestScenePickRaised();

	pPick = OTMalloc<CScenePick>(pScene);
	pPick->SetMade(pEditor, OTMalloc<CScenePickMade>(pLarge->GetOutput()));
	pEditor->mcModifiers.Touch();

	AssertTrue(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertPointer(&pNear, sHit.pcInstance);
	AssertInt(2, sHit.iFace);
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, 7.0f), &sHit.sPoint, 5);

	//Past the near one's raised face, its square; the mirrored one's x is turned round, so the ray misses its raised face.
	AssertTrue(TestScenePickRay(pPick, 6, -1, 100, &sHit));
	AssertPointer(&pNear, sHit.pcInstance);
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, 2.0f), &sHit.sPoint, 5);
	pNear->Hide();
	AssertTrue(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertPointer(&pFar, sHit.pcInstance);
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, -3.0f), &sHit.sPoint, 5);
	pNear->Show();

	sBounds.Init();
	AssertTrue(pPick->AddBounds(&pNear->mapMeshes.Get(0), &sBounds));
	AssertFloat3(SFloat32Vec3(-1, -1, 2), &sBounds.sMinimum, 5);
	AssertFloat3(SFloat32Vec3(1, 1, 7), &sBounds.sMaximum, 5);
	AssertTrue(pPick->AddBounds(&pFar->mapMeshes.Get(0), &sBounds));
	AssertFloat3(SFloat32Vec3(-2, -1, -3), &sBounds.sMinimum, 5);
	AssertFloat3(SFloat32Vec3(2, 1, 7), &sBounds.sMaximum, 5);

	//Another in its place, of no faces: nothing is there to pick.
	pPick->SetMade(pEditor, OTMalloc<CScenePickMade>(OPMalloc<CMesh>()));
	AssertFalse(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertFalse(pPick->AddBounds(&pNear->mapMeshes.Get(0), &sBounds));

	//None: the editor's own output.
	pPick->SetMade(pEditor, NULL);
	AssertTrue(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertPointer(&pNear, sHit.pcInstance);
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, 2.0f), &sHit.sPoint, 5);
	sBounds.Init();
	AssertTrue(pPick->AddBounds(&pNear->mapMeshes.Get(0), &sBounds));
	AssertFloat3(SFloat32Vec3(-1, -1, 2), &sBounds.sMinimum, 5);
	AssertFloat3(SFloat32Vec3(1, 1, 2), &sBounds.sMaximum, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// One mesh made elsewhere, given for two editors: each is picked by it, and
// one that lets it go, or is given another, leaves the other its own.
//
//////////////////////////////////////////////////////////////////////////
void TestScenePickSetMadeShared(void)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	apEditors[2];
	Ptr<CInstance>		apInstances[2];
	Ptr<CMeshEditor>	pLarge;
	Ptr<CScenePick>		pPick;
	Ptr<CScenePickMade>	pMade;
	SScenePickHit		sHit;
	SFloat4x4			sMatrix;
	int32				i;

	pScene = OPMalloc<CScene>();
	for (i = 0; i < 2; i++)
	{
		apEditors[i] = TestScenePickSquare();
		sMatrix.Init();
		sMatrix.pos.Init(0, 0, (i == 0) ? 2.0f : -8.0f, 1.0f);
		apInstances[i] = TestScenePickPlace(pScene, apEditors[i], &sMatrix);
	}
	pScene->UpdateConnections();
	pLarge = TestScenePickRaised();

	pPick = OTMalloc<CScenePick>(pScene);
	pMade = OTMalloc<CScenePickMade>(pLarge->GetOutput());
	pPick->SetMade(apEditors[0], pMade);
	pPick->SetMade(apEditors[1], pMade);
	pMade = NULL;
	AssertTrue(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertPointer(&apInstances[0], sHit.pcInstance);
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, 7.0f), &sHit.sPoint, 5);
	AssertTrue(TestScenePickRay(pPick, 1, -1, 100, &sHit));
	AssertPointer(&apInstances[1], sHit.pcInstance);
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, -3.0f), &sHit.sPoint, 5);

	pPick->SetMade(apEditors[1], NULL);
	AssertTrue(TestScenePickRay(pPick, 1, -1, 100, &sHit));
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, -8.0f), &sHit.sPoint, 5);
	AssertTrue(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertFloat3(SFloat32Vec3(0.2f, 0.3f, 7.0f), &sHit.sPoint, 5);
	pPick->SetMade(apEditors[0], OTMalloc<CScenePickMade>(OPMalloc<CMesh>()));
	AssertTrue(TestScenePickRay(pPick, 10, -1, 100, &sHit));
	AssertPointer(&apInstances[1], sHit.pcInstance);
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
	TestScenePickTwoSided();
	TestScenePickSetMade();
	TestScenePickSetMadeShared();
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
