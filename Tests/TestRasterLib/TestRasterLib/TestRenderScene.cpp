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
	pRenderScene = OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer());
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
	pRenderScene = OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer());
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
	pRenderScene = OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer());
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
	pRenderScene = OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer());
	AssertTrue(pRenderScene->GetFactory() == &cFactory);

	//Two triangles, cooked here as another thread would cook them.
	pOther = TestRenderSceneEditor();
	pOther->AddCorner(0, 0, 1);
	pOther->AddFace(0, 1, 3);
	pCooked = OTMalloc<CCookedMesh>();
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
	pMade = cFactory.CreateMesh(pRenderScene->GetRenderer(), &pCooked);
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
// An instance of pEditor whose own material is pOwn, NULL for none.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CInstanceMesh> TestRenderSceneAddOwn(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor, Ptr<CMaterial> pOwn)
{
	Ptr<CInstanceMesh>	pInstanceMesh;

	TestRenderSceneAddInstance(pScene, pEditor);
	pInstanceMesh = pScene->mapInstances.Get(pScene->mapInstances.NumElements() - 1)->mapMeshes.Get(0);
	if (pOwn.IsNotNull())
	{
		pInstanceMesh->mapMaterials.Add(pOwn);
	}
	return pInstanceMesh;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMaterial> TestRenderSceneMaterial(float32 fAlpha, float32 fRed, float32 fGreen)
{
	Ptr<CMaterial>	pMaterial;

	pMaterial = OPMalloc<CMaterial>();
	pMaterial->msProperties.mcDiffuseColour.Init(fAlpha, fRed, fGreen, 0.0f);
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// Every face of pEditor's mesh is of pMaterial.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderScenePaint(Ptr<CMeshEditor> pEditor, Ptr<CMaterial> pMaterial)
{
	CMesh*	pcMesh;
	int		i;

	pcMesh = &pEditor->mpMesh;
	pcMesh->mcMaterials.mapMaterials.Add(pMaterial);
	pcMesh->mcMaterials.mcFaces.ReInit();
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		pcMesh->mcMaterials.mcFaces.Add(0);
	}
	pcMesh->mcMaterials.mbInUse = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The opaque and transparent triangles pInstanceMesh is drawn with, and
// the first's colour.
//
//////////////////////////////////////////////////////////////////////////
static void AssertRenderSceneDrawn(Ptr<CRenderScene> pRenderScene, Ptr<CInstanceMesh> pInstanceMesh, size uiOpaque, size uiTransparent, uint32 uiColour)
{
	Ptr<CRasterRenderMesh>	pMesh;
	Ptr<CRasterMesh>		pRaster;

	pMesh = pRenderScene->GetInstanceMesh(&pInstanceMesh);
	AssertTrue(pMesh.IsNotNull());
	if (pMesh.IsNotNull())
	{
		pRaster = pMesh->GetRasterMesh();
		AssertSize(uiOpaque, pRaster->masOpaque.NumElements());
		AssertSize(uiTransparent, pRaster->masTransparent.NumElements());
		AssertInt((int)uiColour, (int)((uiOpaque > 0) ? pRaster->masOpaque.Get(0)->uiColour : pRaster->masTransparent.Get(0)->uiColour));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Instances of one editor with materials of their own have another render
// mesh for each different list, shared by those alike; one listing its
// mesh's own materials, or none, has the editor's.  A mesh no instance
// draws with goes.  One cooked elsewhere is dressed for each it can be,
// and the output cooked again for one it can't, a transparent one.
//
//////////////////////////////////////////////////////////////////////////
void TestRenderSceneOwnMaterials(void)
{
	CRasterRenderFactory	cFactory;
	Ptr<CScene>				pScene;
	Ptr<CRenderScene>		pRenderScene;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMeshEditor>		pOther;
	Ptr<CMaterial>			pRed;
	Ptr<CMaterial>			pGreen;
	Ptr<CMaterial>			pGlass;
	Ptr<CInstanceMesh>		pPlain;
	Ptr<CInstanceMesh>		pListed;
	Ptr<CInstanceMesh>		pFirst;
	Ptr<CInstanceMesh>		pSecond;
	Ptr<CInstanceMesh>		pThird;
	Ptr<CCookedMesh>		pCooked;
	Ptr<CRenderMesh>		pMesh;

	cFactory.Init(100);
	pScene = OPMalloc<CScene>();
	pRed = TestRenderSceneMaterial(1.0f, 1.0f, 0.0f);
	pGreen = TestRenderSceneMaterial(1.0f, 0.0f, 1.0f);
	pGlass = TestRenderSceneMaterial(0.5f, 0.0f, 1.0f);
	pEditor = TestRenderSceneEditor();
	TestRenderScenePaint(pEditor, pRed);

	pPlain = TestRenderSceneAddOwn(pScene, pEditor, NULL);
	pListed = TestRenderSceneAddOwn(pScene, pEditor, pRed);
	pFirst = TestRenderSceneAddOwn(pScene, pEditor, pGreen);
	pSecond = TestRenderSceneAddOwn(pScene, pEditor, pGreen);
	pThird = TestRenderSceneAddOwn(pScene, pEditor, pGlass);

	pRenderScene = OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer());
	pRenderScene->Update();
	AssertSize(1, pRenderScene->NumMeshes());
	AssertSize(2, pRenderScene->NumLooks());
	AssertRenderSceneDrawn(pRenderScene, pPlain, 1, 0, 0xFFFF0000);
	AssertRenderSceneDrawn(pRenderScene, pFirst, 1, 0, 0xFF00FF00);
	AssertRenderSceneDrawn(pRenderScene, pThird, 0, 1, 0x8000FF00);
	AssertTrue(pRenderScene->GetInstanceMesh(&pListed) == pRenderScene->GetMesh(pEditor));
	AssertTrue(pRenderScene->GetInstanceMesh(&pPlain) == pRenderScene->GetMesh(pEditor));
	AssertTrue(pRenderScene->GetInstanceMesh(&pFirst) == pRenderScene->GetInstanceMesh(&pSecond));

	//Nothing changed: nothing made again.
	pMesh = pRenderScene->GetInstanceMesh(&pFirst);
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetInstanceMesh(&pFirst) == pMesh);

	//Kept through a change of the editor's, each look too.
	pEditor->mcModifiers.Touch();
	pRenderScene->KeepMesh(pEditor);
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetInstanceMesh(&pFirst) == pMesh);

	//Another mesh, of two triangles, cooked elsewhere, is what each look is made of but the glass one's.
	pOther = TestRenderSceneEditor();
	pOther->AddCorner(0, 0, 1);
	pOther->AddFace(0, 1, 3);
	TestRenderScenePaint(pOther, pRed);
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pOther->GetOutput());
	pEditor->mcModifiers.Touch();
	pRenderScene->SetCooked(pEditor, pCooked);
	pRenderScene->Update();
	AssertRenderSceneDrawn(pRenderScene, pPlain, 2, 0, 0xFFFF0000);
	AssertRenderSceneDrawn(pRenderScene, pFirst, 2, 0, 0xFF00FF00);
	AssertRenderSceneDrawn(pRenderScene, pThird, 0, 1, 0x8000FF00);

	//Every instance has materials of its own: the editor's mesh goes, and the look no instance has.
	pPlain->mapMaterials.Add(pGreen);
	pListed->mapMaterials.RemoveAll();
	pListed->mapMaterials.Add(pGreen);
	pThird->mapMaterials.RemoveAll();
	pThird->mapMaterials.Add(pGreen);
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetMesh(pEditor).IsNull());
	AssertSize(1, pRenderScene->NumLooks());
	AssertRenderSceneDrawn(pRenderScene, pThird, 2, 0, 0xFF00FF00);

	//And comes back, of the editor's output now.
	pPlain->mapMaterials.RemoveAll();
	pRenderScene->Update();
	AssertRenderSceneDrawn(pRenderScene, pPlain, 1, 0, 0xFFFF0000);

	//noinspection DuplicatedCode: each test lets go of the objects it holds, by name.
	pMesh = NULL;
	pCooked = NULL;
	pPlain = NULL;
	pListed = NULL;
	pFirst = NULL;
	pSecond = NULL;
	pThird = NULL;
	pRenderScene = NULL;
	pScene = NULL;
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Render meshes have no edges until they're wanted.  Then one without is
// made again, once, and one made of a cooked mesh whose edges had been
// found isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestRenderSceneWantEdges(void)
{
	CRasterRenderFactory	cFactory;
	Ptr<CScene>				pScene;
	Ptr<CRenderScene>		pRenderScene;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CMeshEditor>		pFound;
	Ptr<CCookedMesh>		pCooked;
	Ptr<CRasterRenderMesh>	pMesh;
	Ptr<CRasterRenderMesh>	pFoundMesh;

	cFactory.Init(100);
	pScene = OPMalloc<CScene>();
	pEditor = TestRenderSceneEditor();
	pFound = TestRenderSceneEditor();
	TestRenderSceneAddInstance(pScene, pEditor);
	TestRenderSceneAddInstance(pScene, pFound);
	pRenderScene = OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer());
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pFound->GetOutput());
	pCooked->FindEdges();
	pRenderScene->SetCooked(pFound, pCooked);

	pRenderScene->Update();
	pMesh = pRenderScene->GetMesh(pEditor);
	pFoundMesh = pRenderScene->GetMesh(pFound);
	AssertFalse(pMesh->HasEdges());
	AssertSize(0, pMesh->GetRasterMesh()->NumEdges());
	AssertTrue(pFoundMesh->HasEdges());
	AssertSize(3, pFoundMesh->GetRasterMesh()->NumEdges());

	pRenderScene->WantEdges();
	pRenderScene->Update();
	AssertFalse(pRenderScene->GetMesh(pEditor) == pMesh);
	AssertTrue(pRenderScene->GetMesh(pFound) == pFoundMesh);
	pMesh = pRenderScene->GetMesh(pEditor);
	AssertTrue(pMesh->HasEdges());
	AssertSize(3, pMesh->GetRasterMesh()->NumEdges());
	pRenderScene->WantEdges();
	pRenderScene->Update();
	AssertTrue(pRenderScene->GetMesh(pEditor) == pMesh);

	pFoundMesh = NULL;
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
	TestRenderSceneOwnMaterials();
	TestRenderSceneWantEdges();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}

