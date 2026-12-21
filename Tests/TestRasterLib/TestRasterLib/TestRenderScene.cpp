#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "RenderLib/RenderScene.h"
#include "RasterRenderLib/RasterRenderFactory.h"
#include "RasterRenderLib/RasterRenderMesh.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// A triangle with corners at 0 and 1.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestRenderSceneEditor(void)
{
	Ptr<CMeshEditor>	pEditor;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(0, 0, 0);
	pEditor->AddCorner(1, 0, 0);
	pEditor->AddCorner(0, 1, 0);
	pEditor->AddFace(0, 1, 2);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderSceneAddInstance(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor)
{
	Ptr<CInstance>	pInstance;

	pInstance = OPMalloc<CInstance>();
	pInstance->mapMeshes.Add(OPMalloc<CInstanceMesh>(pEditor));
	pScene->mapInstances.Add(pInstance);
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh is made once for an editor however many instances share it, at
// the renderer's scale, and isn't made again while nothing has changed.
// Nothing is made before the first update.
//
//////////////////////////////////////////////////////////////////////////
void TestRenderSceneCreate(void)
{
	CRasterRenderFactory	cFactory;
	Ptr<CScene>				pScene;
	Ptr<CRenderScene>		pRenderScene;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CRasterRenderMesh>	pMesh;

	cFactory.Init(100);
	pScene = OPMalloc<CScene>();
	pEditor = TestRenderSceneEditor();
	TestRenderSceneAddInstance(pScene, pEditor);
	TestRenderSceneAddInstance(pScene, pEditor);
	pRenderScene = OPMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer(LT_Persistent));
	AssertTrue(pRenderScene->GetMesh(pEditor).IsNull());

	pRenderScene->Update();
	AssertSize(1, pRenderScene->NumMeshes());
	pMesh = pRenderScene->GetMesh(pEditor);
	AssertTrue(pMesh.IsNotNull());
	AssertSize(3, pMesh->GetRasterMesh()->masVertices.NumElements());
	AssertSize(1, pMesh->GetRasterMesh()->NumTriangles());
	AssertInt(100, pMesh->GetRasterMesh()->msMax.x);
	AssertInt(100, pMesh->GetRasterMesh()->msMax.y);

	pRenderScene->Update();
	AssertTrue(pRenderScene->GetMesh(pEditor) == pMesh);

	pMesh = NULL;
	pRenderScene = NULL;
	pScene = NULL;
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A change to the editor's structure, shape or modifiers makes a new mesh
// at the next update, and the old one is left as it was.
//
//////////////////////////////////////////////////////////////////////////
void TestRenderSceneReplace(void)
{
	CRasterRenderFactory	cFactory;
	Ptr<CScene>				pScene;
	Ptr<CRenderScene>		pRenderScene;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CRasterRenderMesh>	pOld;
	Ptr<CRasterRenderMesh>	pNew;
	SFloat32Vec3			sPosition;

	cFactory.Init(100);
	pScene = OPMalloc<CScene>();
	pEditor = TestRenderSceneEditor();
	TestRenderSceneAddInstance(pScene, pEditor);
	pRenderScene = OPMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer(LT_Persistent));
	pRenderScene->Update();
	pOld = pRenderScene->GetMesh(pEditor);

	pEditor->AddCorner(0, 0, 1);
	pEditor->AddFace(0, 1, 3);
	AssertTrue(pRenderScene->GetMesh(pEditor) == pOld);
	pRenderScene->Update();
	pNew = pRenderScene->GetMesh(pEditor);
	AssertFalse(pNew == pOld);
	AssertSize(2, pNew->GetRasterMesh()->NumTriangles());
	AssertSize(1, pOld->GetRasterMesh()->NumTriangles());
	AssertTrue(pNew->GetRenderer() == pOld->GetRenderer());

	pOld = pNew;
	sPosition.Init(2, 0, 0);
	pEditor->SetPosition(1, &sPosition);
	pRenderScene->Update();
	pNew = pRenderScene->GetMesh(pEditor);
	AssertFalse(pNew == pOld);
	AssertInt(200, pNew->GetRasterMesh()->msMax.x);
	AssertInt(100, pOld->GetRasterMesh()->msMax.x);

	pOld = pNew;
	pEditor->mcModifiers.Touch();
	pRenderScene->Update();
	pNew = pRenderScene->GetMesh(pEditor);
	AssertFalse(pNew == pOld);
	AssertSize(1, pRenderScene->NumMeshes());

	pOld = NULL;
	pNew = NULL;
	pRenderScene = NULL;
	pScene = NULL;
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh the scene's instances no longer use is let go at the next update.
//
//////////////////////////////////////////////////////////////////////////
void TestRenderSceneUnused(void)
{
	CRasterRenderFactory	cFactory;
	Ptr<CScene>				pScene;
	Ptr<CRenderScene>		pRenderScene;
	Ptr<CMeshEditor>		pKept;
	Ptr<CMeshEditor>		pGone;

	cFactory.Init(100);
	pScene = OPMalloc<CScene>();
	pKept = TestRenderSceneEditor();
	pGone = TestRenderSceneEditor();
	TestRenderSceneAddInstance(pScene, pKept);
	TestRenderSceneAddInstance(pScene, pGone);
	pRenderScene = OPMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer(LT_Persistent));
	pRenderScene->Update();
	AssertSize(2, pRenderScene->NumMeshes());

	pScene->mapInstances.RemoveAt(1);
	pRenderScene->Update();
	AssertSize(1, pRenderScene->NumMeshes());
	AssertTrue(pRenderScene->GetMesh(pKept).IsNotNull());
	AssertTrue(pRenderScene->GetMesh(pGone).IsNull());

	pRenderScene = NULL;
	pScene = NULL;
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An output cooked elsewhere is what the editor's next mesh is made of,
// not its own output (here it's another mesh's, to tell); given for an
// editor that changes before the update, it's passed over.  A render mesh
// made elsewhere is the editor's as it is, until the editor changes.  A
// mesh kept stands for the editor changed, until it changes again.  What
// is given for an editor the scene doesn't use goes at the next update.
//
//////////////////////////////////////////////////////////////////////////
void TestRenderSceneMadeElsewhere(void)
{
	CRasterRenderFactory	cFactory;
	Ptr<CScene>				pScene;
	Ptr<CRenderScene>		pRenderScene;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMeshEditor>		pOther;
	Ptr<CMeshEditor>		pUnused;
	Ptr<CCookedMesh>		pCooked;
	Ptr<CRasterRenderMesh>	pMesh;
	Ptr<CRasterRenderMesh>	pMade;

	cFactory.Init(100);
	pScene = OPMalloc<CScene>();
	pEditor = TestRenderSceneEditor();
	TestRenderSceneAddInstance(pScene, pEditor);
	pRenderScene = OPMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer(LT_Persistent));
	AssertTrue(pRenderScene->GetFactory() == &cFactory);

	//Two triangles, cooked here as another thread would cook them.
	pOther = TestRenderSceneEditor();
	pOther->AddCorner(0, 0, 1);
	pOther->AddFace(0, 1, 3);
	pCooked = OPMalloc<CCookedMesh>();
	pCooked->Cook(&pOther->GetOutput());

	pRenderScene->SetCooked(pEditor, pCooked);
	pRenderScene->Update();
	pMesh = pRenderScene->GetMesh(pEditor);
	AssertSize(2, pMesh->GetRasterMesh()->NumTriangles());
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetMesh(pEditor) == pMesh);

	//The editor changes after it's given: the editor's own three triangles are cooked.
	pRenderScene->SetCooked(pEditor, pCooked);
	pEditor->AddCorner(0, 0, 1);
	pEditor->AddFace(0, 1, 3);
	pEditor->AddFace(1, 2, 3);
	pRenderScene->Update();
	pMesh = pRenderScene->GetMesh(pEditor);
	AssertSize(3, pMesh->GetRasterMesh()->NumTriangles());

	//A render mesh made elsewhere, of the two triangles.
	pMade = cFactory.CreateMesh(LT_Persistent, pRenderScene->GetRenderer(), &pCooked);
	pRenderScene->SetMesh(pEditor, pMade);
	AssertTrue(pRenderScene->GetMesh(pEditor) == pMade);
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetMesh(pEditor) == pMade);
	pEditor->mcModifiers.Touch();
	pRenderScene->Update();
	pMesh = pRenderScene->GetMesh(pEditor);
	AssertFalse(pMesh == pMade);
	AssertSize(3, pMesh->GetRasterMesh()->NumTriangles());

	//Kept, through one change; not the next.
	pEditor->mcModifiers.Touch();
	pRenderScene->KeepMesh(pEditor);
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetMesh(pEditor) == pMesh);
	pEditor->mcModifiers.Touch();
	pRenderScene->Update();
	AssertFalse(pRenderScene->GetMesh(pEditor) == pMesh);

	//For an editor no instance uses.
	pUnused = TestRenderSceneEditor();
	pRenderScene->SetMesh(pUnused, pMade);
	pRenderScene->SetCooked(pOther, pCooked);
	AssertSize(3, pRenderScene->NumMeshes());
	pRenderScene->Update();
	AssertSize(1, pRenderScene->NumMeshes());
	AssertTrue(pRenderScene->GetMesh(pUnused).IsNull());

	pMade = NULL;
	pMesh = NULL;
	pCooked = NULL;
	pRenderScene = NULL;
	pScene = NULL;
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRenderScene(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	TestRenderSceneCreate();
	TestRenderSceneReplace();
	TestRenderSceneUnused();
	TestRenderSceneMadeElsewhere();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}

