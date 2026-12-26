#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Scene.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "SceneViewLib/SceneView.h"
#include "TestSceneViewBox.h"
#include "TestLib/Assert.h"


#define TEST_VIEWED_WIDTH	240
#define TEST_VIEWED_HEIGHT	180
#define TEST_VIEWED_VIEWS	4




//The window isn't run: its views are drawn by hand.
class CTestViewedTick : public CWindowTick
{
CONSTRUCTABLE(CTestViewedTick);
DESTRUCTABLE(CTestViewedTick);
public:
	void Init(void)
	{
		PreInit();
		CWindowTick::Init();
		PostInit();
	}

	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override
	{
	}
};


static const ETurntableKind	gaeTestViewedKinds[TEST_VIEWED_VIEWS] = { TTK_Top, TTK_Front, TTK_Left, TTK_Perspective };


//////////////////////////////////////////////////////////////////////////
//
// A window of four views of different sizes, two by two, one of each of
// 3D Studio Max's four kinds: all of one viewed scene, or each its own.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CWindow> TestViewedWindow(Ptr<CSceneView>* papViews, Ptr<CGridContainer>& pGrid, bool bShared)
{
	Ptr<CNativeWindowFactory>	pFactory;
	Ptr<CNativeWindow>			pNull;
	Ptr<CWindow>				pWindow;
	Ptr<CWindowTheme>			pTheme;
	Ptr<CViewedScene>			pViewed;
	int							i;

	pFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_VIEWED_WIDTH, TEST_VIEWED_HEIGHT, (char*)NULL);
	pWindow = OTMalloc<CWindow>("Viewed Scene", &pFactory, OTMalloc<CTestViewedTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
	ORoot()->Add(pWindow);
	pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
	pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
	pGrid = OTMalloc<CGridContainer>(pWindow);
	pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
	for (i = 0; i < TEST_VIEWED_VIEWS; i++)
	{
		papViews[i] = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max, pViewed);
		pGrid->AddComponent(papViews[i], i % 2, i / 2, 1, 1, (i % 2) + 1, (i / 2) * 2 + 1);
		if (bShared)
		{
			pViewed = papViews[0]->GetDraw()->GetViewed();
		}
		if (!bShared || (i == 1))
		{
			papViews[i]->GetDraw()->SetScene(TestSceneViewBox(), "Box");  //With two views there are, and two still to come.
		}
	}
	pWindow->SetContainer(pGrid);
	pWindow->Layout();
	for (i = 0; i < TEST_VIEWED_VIEWS; i++)
	{
		papViews[i]->GetDraw()->SetKind(gaeTestViewedKinds[i]);
	}
	return pWindow;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TestViewedDraw(Ptr<CSceneView>* papViews, int iViews)
{
	int	i;

	for (i = 0; i < iViews; i++)
	{
		AssertTrue(papViews[i]->GetDraw()->Draw(papViews[i]));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of the two pictures aren't the same, all of them if
// they're of different sizes; piDrawn is how many of the first's aren't its
// corner's.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestViewedDiffer(Ptr<CImage> pFirst, Ptr<CImage> pSecond, int32* piDrawn)
{
	uint32*	puiFirst;
	uint32*	puiSecond;
	int32	iDiffer;
	size	uiPixels;
	size	i;

	uiPixels = (size)pFirst->GetWidth() * pFirst->GetHeight();
	*piDrawn = 0;
	if ((pFirst->GetWidth() != pSecond->GetWidth()) || (pFirst->GetHeight() != pSecond->GetHeight()))
	{
		return (int32)uiPixels;
	}
	puiFirst = (uint32*)pFirst->GetData();
	puiSecond = (uint32*)pSecond->GetData();
	iDiffer = 0;
	for (i = 0; i < uiPixels; i++)
	{
		iDiffer += (((puiFirst[i] ^ puiSecond[i]) & 0x00FFFFFF) != 0) ? 1 : 0;
		*piDrawn += (((puiFirst[i] ^ puiFirst[0]) & 0x00FFFFFF) != 0) ? 1 : 0;
	}
	return iDiffer;
}


//////////////////////////////////////////////////////////////////////////
//
// Four views of one scene draw what four views of their own do, from one
// mesh of the box: with Vulkan, if there's a device, and by the
// rasteriser.  With Vulkan the views, of four sizes, have the one target,
// made no more once they've all been drawn.
//
//////////////////////////////////////////////////////////////////////////
static void TestViewedSceneShared(void)
{
	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CWindow>			pAlone;
		Ptr<CGridContainer>		pGrid;
		Ptr<CGridContainer>		pAloneGrid;
		Ptr<CSceneView>			apViews[TEST_VIEWED_VIEWS];
		Ptr<CSceneView>			apAlone[TEST_VIEWED_VIEWS];
		Ptr<CViewedScene>		pViewed;
		Ptr<CRenderScene>		pRenderScene;
		Ptr<CVulkanRenderer>	pRenderer;
		SInt32Vec2				sSize;
		SInt32Vec2				sFirst;
		size					uiTargets;
		int32					iDrawn;
		int						iTurn;
		int						iTurns;
		int						i;

		pWindow = TestViewedWindow(apViews, pGrid, true);
		pAlone = TestViewedWindow(apAlone, pAloneGrid, false);
		pViewed = apViews[0]->GetDraw()->GetViewed();
		AssertSize(TEST_VIEWED_VIEWS, pViewed->NumViews());
		AssertSize(1, apAlone[0]->GetDraw()->GetViewed()->NumViews());
		sFirst = apViews[0]->GetActualSize();
		sSize = apViews[3]->GetActualSize();
		AssertTrue((sFirst.x < sSize.x) && (sFirst.y < sSize.y));

		iTurns = pViewed->IsVulkan() ? 2 : 1;
		for (iTurn = 0; iTurn < iTurns; iTurn++)
		{
			AssertTrue(pViewed->IsVulkan() == (iTurn < iTurns - 1));
			TestViewedDraw(apViews, TEST_VIEWED_VIEWS);
			TestViewedDraw(apAlone, TEST_VIEWED_VIEWS);
			pRenderScene = pViewed->GetRenderScene();
			AssertSize(1, pRenderScene->NumMeshes());
			AssertTrue(pRenderScene != apAlone[0]->GetDraw()->GetViewed()->GetRenderScene());
			for (i = 0; i < TEST_VIEWED_VIEWS; i++)
			{
				AssertInt(0, TestViewedDiffer(apViews[i]->GetDraw()->GetImage(), apAlone[i]->GetDraw()->GetImage(), &iDrawn));
				AssertTrue(iDrawn > 100);
			}
			if (pViewed->IsVulkan())
			{
				pRenderer = pRenderScene->GetRenderer();
				uiTargets = pRenderer->NumTargetsMade();
				TestViewedDraw(apViews, TEST_VIEWED_VIEWS);
				TestViewedDraw(apViews, TEST_VIEWED_VIEWS);
				AssertSize(uiTargets, pRenderer->NumTargetsMade());
				pRenderer = NULL;
			}
			pRenderScene = NULL;
			pViewed->SwitchRenderer();
			for (i = 0; i < TEST_VIEWED_VIEWS; i++)
			{
				apAlone[i]->GetDraw()->SwitchRenderer();
			}
		}
		ORoot()->Remove(pWindow);
		ORoot()->Remove(pAlone);
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// The scene changed is another picture in every view, drawn from the mesh
// there was as the box only moved; its bounds are found once.  A view
// closed leaves the others drawing.
//
//////////////////////////////////////////////////////////////////////////
static void TestViewedSceneChanged(void)
{
	ObjectsInit();
	{
		Ptr<CWindow>		pWindow;
		Ptr<CGridContainer>	pGrid;
		Ptr<CSceneView>		apViews[TEST_VIEWED_VIEWS];
		Ptr<CViewedScene>	pViewed;
		Ptr<CInstance>		pBox;
		Ptr<CRenderMesh>	pMesh;
		Ptr<CImage>			apBefore[TEST_VIEWED_VIEWS];
		int32				iDrawn;
		int					i;

		pWindow = TestViewedWindow(apViews, pGrid, true);
		pViewed = apViews[0]->GetDraw()->GetViewed();
		TestViewedDraw(apViews, TEST_VIEWED_VIEWS);
		pBox = pViewed->GetScene()->mapInstances.Get(0);
		pMesh = pViewed->GetRenderScene()->GetMesh(pBox->mapMeshes.Get(0)->mpEditor);
		AssertTrue(pMesh.IsNotNull());
		for (i = 0; i < TEST_VIEWED_VIEWS; i++)
		{
			apBefore[i] = OTMalloc<CImage>();
			apBefore[i]->Copy(apViews[i]->GetDraw()->GetImage());
		}

		pBox->mapConnections.Get(0)->msLocalMatrix.pos.x += 0.4f;
		pBox->mapConnections.Get(0)->msLocalMatrix.pos.y += 0.3f;
		pBox->mapConnections.Get(0)->msLocalMatrix.pos.z += 0.2f;
		pViewed->SceneChanged(NULL);
		TestViewedDraw(apViews, TEST_VIEWED_VIEWS);
		AssertTrue(pMesh == pViewed->GetRenderScene()->GetMesh(pBox->mapMeshes.Get(0)->mpEditor));
		for (i = 0; i < TEST_VIEWED_VIEWS; i++)
		{
			AssertTrue(TestViewedDiffer(apViews[i]->GetDraw()->GetImage(), apBefore[i], &iDrawn) > 50);
		}
		AssertFloat(3.4f, pViewed->GetCentre().x, 4);
		AssertFloat(0.3f, pViewed->GetCentre().y, 4);

		//The box is picked in one view and is the scene's picked.
		AssertTrue(apViews[1]->GetDraw()->PickAt(apViews[1]->GetActualSize().x / 2, apViews[1]->GetActualSize().y / 2).IsNotNull());
		AssertTrue(pViewed->GetPicked() == pBox->mapMeshes.Get(0));

		//The first view, whose scene it was, is closed.
		pGrid->RemoveComponent(apViews[0]);
		apViews[0] = NULL;
		pWindow->ReleaseUnplaced();  //As it does at the end of each pass.
		AssertSize(TEST_VIEWED_VIEWS - 1, pViewed->NumViews());
		for (i = 1; i < TEST_VIEWED_VIEWS; i++)
		{
			apBefore[i] = OTMalloc<CImage>();  //Copy is an Init: not of an image that has pixels.
			apBefore[i]->Copy(apViews[i]->GetDraw()->GetImage());
		}
		pBox->mapConnections.Get(0)->msLocalMatrix.pos.x -= 0.6f;
		pBox->mapConnections.Get(0)->msLocalMatrix.pos.y -= 0.6f;
		pBox->mapConnections.Get(0)->msLocalMatrix.pos.z -= 0.6f;
		pViewed->SceneChanged("Moved");
		TestViewedDraw(apViews + 1, TEST_VIEWED_VIEWS - 1);
		for (i = 1; i < TEST_VIEWED_VIEWS; i++)
		{
			AssertTrue(TestViewedDiffer(apViews[i]->GetDraw()->GetImage(), apBefore[i], &iDrawn) > 50);
		}
		AssertString("Moved", pViewed->GetSceneName());
		ORoot()->Remove(pWindow);
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Views drawn one after another show one pose, and the first of them drawn
// again moves the animations on.
//
//////////////////////////////////////////////////////////////////////////
static void TestViewedScenePose(void)
{
	ObjectsInit();
	{
		Ptr<CWindow>		pWindow;
		Ptr<CGridContainer>	pGrid;
		Ptr<CSceneView>		apViews[TEST_VIEWED_VIEWS];
		Ptr<CViewedScene>	pViewed;
		uint32				uiPose;

		pWindow = TestViewedWindow(apViews, pGrid, true);
		pViewed = apViews[0]->GetDraw()->GetViewed();
		uiPose = pViewed->GetPose();
		TestViewedDraw(apViews, TEST_VIEWED_VIEWS);
		AssertInt((int32)(uiPose + 1), (int32)pViewed->GetPose());
		TestViewedDraw(apViews, 1);
		AssertInt((int32)(uiPose + 2), (int32)pViewed->GetPose());
		TestViewedDraw(apViews + 1, TEST_VIEWED_VIEWS - 1);
		AssertInt((int32)(uiPose + 2), (int32)pViewed->GetPose());

		//A view not drawn for a while shows the pose there is.
		TestViewedDraw(apViews, 1);
		TestViewedDraw(apViews, 1);
		AssertInt((int32)(uiPose + 4), (int32)pViewed->GetPose());
		TestViewedDraw(apViews + 3, 1);
		AssertInt((int32)(uiPose + 4), (int32)pViewed->GetPose());
		ORoot()->Remove(pWindow);
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestViewedScene(void)
{
	BeginTests();

	TestViewedSceneShared();
	TestViewedSceneChanged();
	TestViewedScenePose();

	TestStatistics();
}

