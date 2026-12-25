#include <math.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LogToMemory.h"
#include "BaseLib/Mallocator.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/Scene.h"
#include "SupportLib/SolidChecker.h"
#include "InputLib/Input.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "VulkanWindowLib/VulkanRefWindowFactory.h"
#include "SceneViewLib/SceneGuides.h"
#include "SceneViewLib/SceneView.h"
#include "TestLib/Assert.h"


#define TEST_SCENE_VIEW_WIDTH	160
#define TEST_SCENE_VIEW_HEIGHT	120
#define TEST_SCENE_VIEW_GOOBER	".." _FS_ ".." _FS_ "TestSupportLib" _FS_ "TestSupportLib" _FS_ "Input" _FS_ "Scene" _FS_ "Goober.DRG"


//Stops the window after a few ticks, by when it's been drawn.
class CTestSceneViewTick : public CWindowTick
{
CONSTRUCTABLE(CTestSceneViewTick);
DESTRUCTABLE(CTestSceneViewTick);
protected:
	int32	miTicks;

public:
	void Init(void)
	{
		PreInit();
		CWindowTick::Init();
		miTicks = 0;
		PostInit();
	}

	void Class(void) override
	{
		CWindowTick::Class();
		U_Int32(miTicks);
	}

	void Tick(Ptr<CWindow> pWindow, int64 iUpdateTimeInMillieconds, int64 iTotalTimeInMillieconds) override
	{
		miTicks++;
		if (miTicks == 3)
		{
			pWindow->Stop();
		}
	}
};


//Counts the view's clicks.
struct STestSceneViewClicks
{
	int32		iClicks;
	SInt32Vec2	sWhere;

	void Clicked(CSceneView* pcView)
	{
		iClicks++;
		sWhere = pcView->GetClick();
	}
};


//What the view's left and right button events say: a letter for each, and the left button as it was last told of.
struct STestSceneViewButtons
{
	CChars			szTold;
	SSceneViewLeft	sLeft;

	void Left(CSceneView* pcView)
	{
		const char	acPhases[] = "PMRCH";

		sLeft = *pcView->GetLeft();
		szTold.Append(acPhases[sLeft.ePhase]);
	}

	void Right(void)
	{
		szTold.Append('r');
	}

	void Expect(const char* szExpected)
	{
		AssertString(szExpected, szTold.Text());
		szTold.Clear();
	}
};


//Counts the frames about to be drawn.
struct STestSceneViewDrawing
{
	int32	iFrames;

	void Drawing(void) { iFrames++; }
};


//////////////////////////////////////////////////////////////////////////
//
// A scene of one box, two units a side about the point 3, 0, 0, with a
// checker baked onto it (a mesh with no material isn't drawn), and no
// camera.  TestViewedScene's too.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScene> TestSceneViewBox(void)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CInstance>		pInstance;
	Ptr<CInstanceMesh>	pInstanceMesh;
	Ptr<CConnection>	pConnection;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 2, 0);
	sZ.Init(0, 0, 2);
	sStart.Init(2, -1, -1);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pEditor->AddModifier<CMeshUnwrap>(8.0f);
	pEditor->AddModifier<CMeshBake>(OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)230, (uint8)220, (uint8)200), Set32BitColour((uint8)60, (uint8)90, (uint8)150)));

	pConnection = OPMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix.Identity();
	pInstanceMesh = OPMalloc<CInstanceMesh>(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pInstance = OPMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->mapMeshes.Add(pInstanceMesh);

	pScene = OPMalloc<CScene>();
	pScene->mapInstances.Add(pInstance);
	return pScene;
}


//////////////////////////////////////////////////////////////////////////
//
// The B, G, R of the image's pixel, which the view drew.
//
//////////////////////////////////////////////////////////////////////////
static uint32 TestSceneViewPixel(Ptr<CImage> pImage, int32 x, int32 y)
{
	uint32	uiPixel;

	memcpy(&uiPixel, (uint8*)pImage->GetData() + ((size)y * pImage->GetWidth() + (size)x) * 4, 4);
	return uiPixel & 0x00FFFFFF;
}


//////////////////////////////////////////////////////////////////////////
//
// An event at x, y.
//
//////////////////////////////////////////////////////////////////////////
static SComponentInputEvent TestSceneViewEvent(int32 x, int32 y, int32 iDown)
{
	SComponentInputEvent	sEvent;

	memset(&sEvent, 0, sizeof(sEvent));
	sEvent.x = x;
	sEvent.y = y;
	sEvent.iDown = iDown;
	return sEvent;
}


//////////////////////////////////////////////////////////////////////////
//
// A set of one point, five pixels wide, at the middle of the box or a
// little to the side of it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CRenderLines> TestSceneViewPoint(bool bOnTop, float32 fAside, int32 iHandle)
{
	Ptr<CRenderLines>	pLines;
	SFloat32Vec3		sWhere;

	sWhere.Init(3.0f + fAside, 0, 0);
	pLines = OTMalloc<CRenderLines>(bOnTop);
	pLines->AddPoint(&sWhere, Set32BitColour((uint8)0, (uint8)255, (uint8)0), 5.0f, iHandle);
	return pLines;
}


//////////////////////////////////////////////////////////////////////////
//
// A view of a box in a window with no screen, drawn by the rasteriser:
// the box is framed in the middle with the background round it, the
// middle of the view is the box's middle, the wheel goes closer, Home
// goes back, and a press and release where it was pressed is a click
// when something is told of clicks.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewDrawnAndDriven(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SceneView";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CGridContainer>		pGrid;
		Ptr<CSceneView>			pView;
		Ptr<CSceneCanvasDraw>	pDraw;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CImage>				pImage;
		CPointer				pNull;
		STestSceneViewClicks	sClicks;
		SComponentInputEvent	sEvent;
		SFloat32Vec3			sPoint;
		SFloat32Vec3			sCorner;
		SFloat32Vec3			sCloser;
		SScenePickHit			sHit;
		Ptr<CMeshEditor>		pEditor;
		Ptr<CRenderLines>		pUnder;
		Ptr<CRenderLines>		pTop;
		SRenderLinesHit			sLine;
		float32					fRadius;
		uint32					uiBackground;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_LeftTurns);
		pDraw = pView->GetDraw();
		AssertTrue(pDraw->GetImage().IsNull());
		AssertFalse(pDraw->ScreenToPlane(0, 0, &sPoint));  //Not drawn yet: it has no size.

		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pUnder = TestSceneViewPoint(false, 0.0f, 1);
		pTop = TestSceneViewPoint(true, 0.1f, 2);
		pDraw->AddLines(pUnder);
		pDraw->AddLines(pTop);
		AssertFalse(pDraw->HitLines(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, 3.0f, &sLine));
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->Show();

		//The point on top is drawn over the box it's inside.  It's hit before the other, though that's nearer the pixel, until
		//it's taken out; nothing is hit far from both.
		pImage = pDraw->GetImage();
		AssertInt(0x00FF00, TestSceneViewPixel(pImage, TEST_SCENE_VIEW_WIDTH / 2 + 3, TEST_SCENE_VIEW_HEIGHT / 2));
		AssertTrue(pDraw->HitLines(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, 6.0f, &sLine));
		AssertInt(2, sLine.iHandle);
		AssertPointer(&pTop, sLine.pcLines);
		AssertFalse(pDraw->HitLines(5, 5, 6.0f, &sLine));
		pDraw->RemoveLines(pTop);
		AssertTrue(pDraw->HitLines(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, 6.0f, &sLine));
		AssertInt(1, sLine.iHandle);
		pUnder->SetShown(false);
		pDraw->LinesChanged();
		AssertFalse(pDraw->HitLines(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, 6.0f, &sLine));
		pUnder = NULL;
		pTop = NULL;

		AssertTrue(pImage.IsNotNull());
		AssertInt(TEST_SCENE_VIEW_WIDTH, (int32)pImage->GetWidth());
		AssertInt(TEST_SCENE_VIEW_HEIGHT, (int32)pImage->GetHeight());
		uiBackground = TestSceneViewPixel(pImage, 0, 0);
		AssertInt(uiBackground, TestSceneViewPixel(pImage, TEST_SCENE_VIEW_WIDTH - 1, TEST_SCENE_VIEW_HEIGHT - 1));
		AssertTrue(TestSceneViewPixel(pImage, TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2) != uiBackground);

		AssertTrue(pDraw->ScreenToPlane(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, &sPoint));
		AssertFloat3(SFloat32Vec3(3, 0, 0), &sPoint, 1);

		//The box is picked in the middle, and nothing in the corner.
		AssertTrue(&pDraw->PickAt(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2) == &pDraw->GetScene()->mapInstances.Get(0)->mapMeshes.Get(0));
		AssertTrue(pDraw->PickAt(0, 0).IsNull());

		//The face and the point too, of a mesh made elsewhere once it's given.
		AssertTrue(pDraw->PickAt(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, &sHit).IsNotNull());
		pEditor = pDraw->GetScene()->mapInstances.Get(0)->mapMeshes.Get(0)->mpEditor;
		AssertTrue((sHit.iFace >= 0) && (sHit.iFace < pEditor->GetOutput()->NumFaces()));
		sPoint = sHit.sPoint;
		fRadius = pDraw->GetRadius();
		pDraw->GetViewed()->SetMade(pEditor, OTMalloc<CScenePickMade>(pEditor->GetOutput()));
		pDraw->SceneChanged(NULL);
		AssertTrue(pDraw->PickAt(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, &sHit).IsNotNull());
		AssertFloat3(sPoint, &sHit.sPoint, 5);
		AssertFloat(fRadius, pDraw->GetRadius(), 5);
		pDraw->GetViewed()->SetMade(pEditor, NULL);
		pEditor = NULL;

		//Closer, the corner of the view is nearer the middle; Home puts it back.
		AssertTrue(pDraw->ScreenToPlane(0, 0, &sCorner));
		sEvent = TestSceneViewEvent(80, 60, -1);
		pView->WheelAction(&sEvent);
		AssertTrue(pDraw->ScreenToPlane(0, 0, &sCloser));
		AssertFloat((3.0f - sCorner.x) / SCENE_VIEW_ZOOM_FACTOR, 3.0f - sCloser.x, 3);
		pView->HomeAction(&sEvent);
		AssertTrue(pDraw->ScreenToPlane(0, 0, &sCloser));
		AssertFloat3(sCorner, &sCloser, 4);

		//Nothing is told of clicks, so a press isn't one.
		sClicks.iClicks = 0;
		sClicks.sWhere.Init(-1, -1);
		sEvent = TestSceneViewEvent(10, 20, 0);
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(0, sClicks.iClicks);

		pView->GetClickEvent()->Add(&sClicks, &STestSceneViewClicks::Clicked);
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(1, sClicks.iClicks);
		AssertInt(10, sClicks.sWhere.x);
		AssertInt(20, sClicks.sWhere.y);

		//Moved a little it's still a click; moved further it's a drag.
		pView->PressAction(&sEvent);
		sEvent = TestSceneViewEvent(10 + SCENE_VIEW_CLICK_PIXELS, 20, 0);
		pView->MovementAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(2, sClicks.iClicks);

		sEvent = TestSceneViewEvent(30, 40, 0);
		pView->PressAction(&sEvent);
		sEvent = TestSceneViewEvent(31 + SCENE_VIEW_CLICK_PIXELS, 40, 0);
		pView->MovementAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(2, sClicks.iClicks);
		pView->GetClickEvent()->Remove(&sClicks);

		pImage = NULL;
		pDraw = NULL;
		pView = NULL;
		pGrid = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// The view's command named szName, from its window's set.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CCommand> TestSceneViewCommand(Ptr<CSceneView> pView, const char* szName)
{
	return pView->GetWindow()->GetCommands()->Find(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The view's command named szName is run, as its keys run it.
//
//////////////////////////////////////////////////////////////////////////
static bool TestSceneViewRun(Ptr<CSceneView> pView, const char* szName)
{
	return TestSceneViewCommand(pView, szName)->Press();
}


//////////////////////////////////////////////////////////////////////////
//
// A view of the box with 3D Studio Max's buttons (SVB_Max): the wheel
// zooms about the pointer and rolls close together are one change to
// undo; Shift+Z and Shift+Y undo and redo; the middle button's drag pans,
// with Alt turns (with Shift kept to the way it first moved), with
// Control+Alt zooms; the left button's drag doesn't move the view; Z fits
// the box to the view the way it looks; Home goes back and can be undone.
// The keys are commands' (UseWindowCommands), run here by name; with no
// component input they aren't bound.  A view's commands are added once,
// and taken out as it goes.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewMax(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SceneViewMax";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CGridContainer>		pGrid;
		Ptr<CSceneView>			pView;
		Ptr<CSceneCanvasDraw>	pDraw;
		Ptr<CWindowTheme>		pTheme;
		CPointer				pNull;
		SFloat32Vec3			sPoint;
		SFloat32Vec3			sAfter;
		STurntable				sStart;
		STurntable				sWheeled;
		STurntable				sView;
		STurntable				sFitted;
		STurntable				sNow;
		SFloat32Vec3			sCentre;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View Max", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		AssertTrue(pView->UseWindowCommands());
		AssertFalse(pView->AddCommands(pWindow->GetCommands()));
		AssertSize(29, pWindow->GetCommands()->NumCommands());
		pWindow->Show();
		sStart = pDraw->GetView();
		AssertSize(0, pDraw->NumViewUndos());
		AssertString(SCENE_VIEW_CONTEXT, pView->GetKeyContext());

		//The wheel: what's under the pointer stays under it.
		AssertTrue(pDraw->ScreenToPlane(20, 30, &sPoint));
		pView->WheelAt(20, 30, true, 1000);
		AssertTrue(pDraw->ScreenToPlane(20, 30, &sAfter));
		AssertFloat3(sPoint, &sAfter, 3);
		AssertFloat(sStart.fDistance / SCENE_VIEW_ZOOM_FACTOR, pDraw->GetView().fDistance, 4);
		AssertSize(1, pDraw->NumViewUndos());
		pView->WheelAt(20, 30, true, 1000 + SCENE_VIEW_WHEEL_RUN);
		AssertSize(1, pDraw->NumViewUndos());
		sWheeled = pDraw->GetView();
		pView->WheelAt(20, 30, false, 1001 + 2 * SCENE_VIEW_WHEEL_RUN);
		AssertSize(2, pDraw->NumViewUndos());

		//Undone and redone.
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));
		AssertSize(1, pDraw->NumViewUndos());
		AssertFloat(sWheeled.fDistance, pDraw->GetView().fDistance, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sWheeled.sTarget, &sNow.sTarget, 4);
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));
		AssertSize(0, pDraw->NumViewUndos());
		AssertFloat(sStart.fDistance, pDraw->GetView().fDistance, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sStart.sTarget, &sNow.sTarget, 4);
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));  //Nothing more to undo.
		AssertSize(0, pDraw->NumViewUndos());
		AssertTrue(TestSceneViewRun(pView, "View.Redo"));
		AssertSize(1, pDraw->NumViewUndos());
		AssertFloat(sWheeled.fDistance, pDraw->GetView().fDistance, 4);

		//Put where a file kept it: a change kept for undoing, as any other.
		sView = sStart;
		sView.fYaw += 0.5f;
		pDraw->SetView(&sView);
		AssertSize(2, pDraw->NumViewUndos());
		AssertFloat(sStart.fYaw + 0.5f, pDraw->GetView().fYaw, 4);
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));
		AssertFloat(sWheeled.fDistance, pDraw->GetView().fDistance, 4);
		AssertFloat(sWheeled.fYaw, pDraw->GetView().fYaw, 4);
		AssertSize(1, pDraw->NumViewUndos());

		//The middle button pans: one drag, one change.
		sView = pDraw->GetView();
		pView->DragHeld(10, 0, false, true, false, false, false, false);
		pView->DragHeld(10, 5, false, true, false, false, false, false);
		AssertSize(2, pDraw->NumViewUndos());
		AssertTrue(pDraw->GetView().sTarget.x < sView.sTarget.x);
		AssertFloat(sView.fYaw, pDraw->GetView().fYaw, 4);
		AssertFloat(sView.fDistance, pDraw->GetView().fDistance, 4);
		pView->DragHeld(3, 0, false, false, false, false, false, false);  //Let go.

		//With Alt it turns; with Shift too, only the way it first moved.
		sView = pDraw->GetView();
		pView->DragHeld(6, 2, false, true, false, true, false, true);
		pView->DragHeld(1, 9, false, true, false, true, false, true);
		AssertSize(3, pDraw->NumViewUndos());
		AssertFloat(sView.fYaw - 7 * TURNTABLE_ORBIT_RADIANS, pDraw->GetView().fYaw, 4);
		AssertFloat(sView.fPitch, pDraw->GetView().fPitch, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sView.sTarget, &sNow.sTarget, 4);
		pView->DragHeld(0, 0, false, false, false, false, false, false);
		sView = pDraw->GetView();
		pView->DragHeld(1, 9, false, true, false, true, false, true);
		AssertSize(4, pDraw->NumViewUndos());
		AssertFloat(sView.fYaw, pDraw->GetView().fYaw, 4);
		AssertFloat(sView.fPitch + 9 * TURNTABLE_ORBIT_RADIANS, pDraw->GetView().fPitch, 4);
		pView->DragHeld(0, 0, false, false, false, false, false, false);

		//With Control+Alt it zooms, up closer.
		sView = pDraw->GetView();
		pView->DragHeld(0, -10, false, true, false, false, true, true);
		AssertSize(5, pDraw->NumViewUndos());
		AssertFloat(sView.fDistance / powf(SCENE_VIEW_DRAG_ZOOM, 10.0f), pDraw->GetView().fDistance, 4);
		pView->DragHeld(0, 0, false, false, false, false, false, false);

		//The left button's drag is for what's being worked on.
		sView = pDraw->GetView();
		pView->DragHeld(20, 20, true, false, false, false, false, false);
		AssertSize(5, pDraw->NumViewUndos());
		AssertFloat(sView.fYaw, pDraw->GetView().fYaw, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sView.sTarget, &sNow.sTarget, 4);

		//Z fits the box the way the view looks.
		AssertTrue(TestSceneViewRun(pView, "View.ZoomExtents"));
		AssertSize(6, pDraw->NumViewUndos());
		sFitted = pDraw->GetView();
		sCentre.Init(3, 0, 0);
		AssertFloat3(sCentre, &sFitted.sTarget, 3);
		AssertFloat(sStart.fDistance, sFitted.fDistance, 3);
		AssertFloat(sView.fYaw, sFitted.fYaw, 4);
		AssertFloat(sView.fPitch, sFitted.fPitch, 4);
		pDraw->SceneChanged("Box again");  //Its bounds are found again, the same.
		AssertTrue(TestSceneViewRun(pView, "View.ZoomExtents"));
		AssertSize(7, pDraw->NumViewUndos());
		sNow = pDraw->GetView();
		AssertFloat3(sFitted.sTarget, &sNow.sTarget, 4);
		AssertFloat(sFitted.fDistance, sNow.fDistance, 4);

		//Home goes back to the start, and is undone.
		AssertTrue(TestSceneViewRun(pView, "View.Home"));
		AssertSize(8, pDraw->NumViewUndos());
		AssertFloat(sStart.fYaw, pDraw->GetView().fYaw, 4);
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));
		AssertFloat(sFitted.fYaw, pDraw->GetView().fYaw, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sFitted.sTarget, &sNow.sTarget, 4);

		//Taken out of the set as the view goes: the window holds what its grid let go of until its pass ends (it is
		//built attached), so the pass is ended here.
		pDraw = NULL;
		pGrid->RemoveComponent(pView);
		pView = NULL;
		pWindow->ReleaseUnplaced();
		ObjectsFlush();
		AssertSize(0, pWindow->GetCommands()->NumCommands());
		pGrid = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the view's eye is.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 TestSceneViewEye(Ptr<CSceneCanvasDraw> pDraw)
{
	STurntable		sView;
	SFloat4x4		sWorld;
	SFloat32Vec3	sEye;

	sView = pDraw->GetView();
	sView.World(&sWorld);
	sEye.Init(sWorld.pos.x, sWorld.pos.y, sWorld.pos.z);
	return sEye;
}


//////////////////////////////////////////////////////////////////////////
//
// Walking through the box's view, as 3D Studio Max's Walkthrough, by its
// commands: those of walking can't run until the up arrow's starts it;
// then W, D, Space and C (whose keys the right button is one of) step, Q
// and E roll, Z, ] and [
// change the step, the left button's drag looks about from the eye,
// Shift+Space looks level and unrolled, a press isn't a click; Esc ends
// it, and the walk is undone as one change.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewWalk(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SceneViewWalk";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CGridContainer>		pGrid;
		Ptr<CSceneView>			pView;
		Ptr<CSceneCanvasDraw>	pDraw;
		Ptr<CWindowTheme>		pTheme;
		CPointer				pNull;
		STestSceneViewClicks	sClicks;
		SComponentInputEvent	sEvent;
		STurntable				sStart;
		STurntable				sView;
		STurntable				sNow;
		SFloat32Vec3			sEye;
		SFloat32Vec3			sAfter;
		float32					fStep;
		Ptr<CCommand>			pForward;
		Ptr<CCommand>			pRight;
		Ptr<CCommand>			pRise;
		Ptr<CCommand>			pFall;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View Walk", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		AssertTrue(pView->UseWindowCommands());
		pWindow->Show();
		sStart = pDraw->GetView();
		fStep = pDraw->GetRadius() * SCENE_VIEW_WALK_STEP;
		AssertFloat(fStep, pView->GetWalkStep(), 4);

		//Not walking, the walking commands can't run.
		AssertFalse(TestSceneViewRun(pView, "Walk.Forward"));
		AssertFalse(TestSceneViewRun(pView, "Walk.End"));
		AssertFalse(TestSceneViewRun(pView, "Walk.Rise"));
		AssertFalse(pView->IsWalking());

		//The up arrow starts it, kept as one change, and its keys are read in the walking context.
		AssertTrue(TestSceneViewRun(pView, "Walk.Start"));
		AssertTrue(pView->IsWalking());
		AssertString(SCENE_VIEW_WALKING_CONTEXT, pView->GetKeyContext());
		AssertFalse(TestSceneViewRun(pView, "Walk.Start"));
		AssertSize(1, pDraw->NumViewUndos());
		sNow = pDraw->GetView();
		AssertFloat3(sStart.sTarget, &sNow.sTarget, 4);

		//W steps forward (along -z, the start looking that way), and goes on while it's held.
		pForward = TestSceneViewCommand(pView, "Walk.Forward");
		AssertTrue(pForward->IsHeld());
		AssertTrue(pForward->Press());
		sNow = pDraw->GetView();
		AssertFloat3(SFloat32Vec3(sStart.sTarget.x, sStart.sTarget.y, sStart.sTarget.z - fStep), &sNow.sTarget, 4);
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 2 * fStep, sNow.sTarget.z, 4);
		AssertTrue(pForward->Release());
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 2 * fStep, sNow.sTarget.z, 4);
		AssertSize(1, pDraw->NumViewUndos());

		//A controller's stick pushed half way walks half as far a step; pushed all the way, the next is whole.
		AssertTrue(pForward->Press(0.5f));
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 2.5f * fStep, sNow.sTarget.z, 4);
		AssertTrue(pForward->Press(1.0f));
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 3.5f * fStep, sNow.sTarget.z, 4);
		AssertTrue(pForward->Release());
		pView->WalkStep();
		sView = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 3.5f * fStep, sView.sTarget.z, 4);

		//Z is slower; ] and [ double and halve the step, Alt+[ puts it back.
		AssertTrue(TestSceneViewRun(pView, "Walk.Slower"));
		AssertFloat(fStep / SCENE_VIEW_WALK_SLOWER, pView->GetWalkStep(), 4);
		AssertSize(1, pDraw->NumViewUndos());  //Not Zoom Extents while walking.
		AssertTrue(TestSceneViewRun(pView, "Walk.Slower"));
		AssertFloat(fStep, pView->GetWalkStep(), 4);
		AssertTrue(TestSceneViewRun(pView, "Walk.LongerStep"));
		AssertTrue(TestSceneViewRun(pView, "Walk.LongerStep"));
		AssertFloat(fStep * 4, pView->GetWalkStep(), 4);
		AssertTrue(TestSceneViewRun(pView, "Walk.ShorterStep"));
		AssertFloat(fStep * 2, pView->GetWalkStep(), 4);
		AssertTrue(TestSceneViewRun(pView, "Walk.ResetStep"));
		AssertFloat(fStep, pView->GetWalkStep(), 4);

		//D steps right (+x), Space (and Shift+up, the same command) rises, C (and the right button) falls.  A key
		//pressed while a step is posted (which no tick runs here) steps with it.
		sView = pDraw->GetView();
		pRight = TestSceneViewCommand(pView, "Walk.Right");
		pRise = TestSceneViewCommand(pView, "Walk.Rise");
		pFall = TestSceneViewCommand(pView, "Walk.Fall");
		pRight->Press();
		pRight->Release();
		pRise->Press();
		pView->WalkStep();
		pRise->Release();
		pRise->Press();
		pView->WalkStep();
		pRise->Release();
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat3(SFloat32Vec3(sView.sTarget.x + fStep, sView.sTarget.y + 2 * fStep, sView.sTarget.z), &sNow.sTarget, 4);
		AssertString("Button 2", pFall->GetDefaultKeys(2));  //The right button, in the walking context only.
		AssertString(SCENE_VIEW_WALKING_CONTEXT, pFall->GetDefaultKeysContext(2));
		pFall->Press();
		pView->WalkStep();
		pFall->Release();
		pFall->Press();
		pView->WalkStep();
		pFall->Release();
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sView.sTarget.y - fStep, sNow.sTarget.y, 4);

		//Q rolls left and E right, by SCENE_VIEW_WALK_ROLL a step.
		TestSceneViewCommand(pView, "Walk.RollLeft")->Press();
		pView->WalkStep();
		TestSceneViewCommand(pView, "Walk.RollLeft")->Release();
		pView->WalkStep();
		AssertFloat(2 * SCENE_VIEW_WALK_ROLL, pDraw->GetView().fRoll, 4);
		TestSceneViewCommand(pView, "Walk.RollRight")->Press();
		TestSceneViewCommand(pView, "Walk.RollRight")->Release();
		pView->WalkStep();
		AssertFloat(SCENE_VIEW_WALK_ROLL, pDraw->GetView().fRoll, 4);

		//The left button's drag looks about from the eye; Shift+Space looks level and unrolled.
		sEye = TestSceneViewEye(pDraw);
		sView = pDraw->GetView();
		pView->DragHeld(10, 5, true, false, false, false, false, false);
		sNow = pDraw->GetView();
		AssertFloat(sView.fYaw - 10 * TURNTABLE_ORBIT_RADIANS, sNow.fYaw, 4);
		AssertFloat(sView.fPitch + 5 * TURNTABLE_ORBIT_RADIANS, sNow.fPitch, 4);
		sAfter = TestSceneViewEye(pDraw);
		AssertFloat3(sEye, &sAfter, 4);
		AssertTrue(TestSceneViewRun(pView, "Walk.Level"));
		AssertFloat(0.0f, pDraw->GetView().fPitch, 4);
		AssertFloat(0.0f, pDraw->GetView().fRoll, 4);
		sAfter = TestSceneViewEye(pDraw);
		AssertFloat3(sEye, &sAfter, 4);

		//The look speed scales looking about; one not more than 0 is ignored.
		AssertFloat(1.0f, pView->GetLookSpeed(), 4);
		pView->SetLookSpeed(0.5f);
		pView->SetLookSpeed(0.0f);
		AssertFloat(0.5f, pView->GetLookSpeed(), 4);
		sView = pDraw->GetView();
		pView->DragHeld(10, 6, true, false, false, false, false, false);
		sNow = pDraw->GetView();
		AssertFloat(sView.fYaw - 5 * TURNTABLE_ORBIT_RADIANS, sNow.fYaw, 4);
		AssertFloat(sView.fPitch + 3 * TURNTABLE_ORBIT_RADIANS, sNow.fPitch, 4);
		pView->SetLookSpeed(1.0f);

		//Walking, a press of the left button isn't a click.
		sClicks.iClicks = 0;
		pView->GetClickEvent()->Add(&sClicks, &STestSceneViewClicks::Clicked);
		sEvent = TestSceneViewEvent(10, 20, 0);
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(0, sClicks.iClicks);

		//Esc ends it; the walk is undone as one change.
		AssertTrue(TestSceneViewRun(pView, "Walk.End"));
		AssertFalse(pView->IsWalking());
		AssertString(SCENE_VIEW_CONTEXT, pView->GetKeyContext());
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(1, sClicks.iClicks);
		pView->GetClickEvent()->Remove(&sClicks);
		AssertFalse(pForward->Press());
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));
		AssertSize(0, pDraw->NumViewUndos());
		sNow = pDraw->GetView();
		AssertFloat3(sStart.sTarget, &sNow.sTarget, 4);
		AssertFloat(sStart.fYaw, sNow.fYaw, 4);
		AssertFloat(sStart.fPitch, sNow.fPitch, 4);

		pForward = NULL;
		pRight = NULL;
		pRise = NULL;
		pFall = NULL;
		pDraw = NULL;
		pView = NULL;
		pGrid = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//A keyboard with the keys the view's tests press, and a mouse.
class CTestSceneViewKeyboard
{
public:
	CInput*					mpcInput;  //Held by the root from Init to Kill.
	CProgramDeviceDetail*	mpcKeyboard;
	CProgramDeviceDetail*	mpcMouse;
	CComponentInput*		mpcComponentInput;

	//noinspection DuplicatedCode: each test's devices are its own, with the keys and buttons it presses.
	void Init(void)
	{
		CProgramInput*	pcProgram;
		Ptr<CInput>		pInput;
		size			i;
		const char*		aszKeys[] = { "Left Shift", "Left Control", "Left Alt", "W", "I", "Z", "Y", "[", "]", "Space", "Cursor Up", "Escape" };

		mpcComponentInput = NULL;
		pInput = OTMalloc<CInput>((CNativeInput*)NULL);
		ORoot()->Add(pInput);
		mpcInput = &pInput;
		pcProgram = mpcInput->GetProgramInput();
		pcProgram->AddDetail("Programmatic: Keyboard", "Test Keyboard");
		pcProgram->AddDetail("Programmatic: Mouse", "Test Mouse");
		mpcKeyboard = pcProgram->macPDeviceDetails.Get(0);
		mpcMouse = pcProgram->macPDeviceDetails.Get(1);
		for (i = 0; i < sizeof(aszKeys) / sizeof(aszKeys[0]); i++)
		{
			mpcKeyboard->AddSource((char*)aszKeys[i]);
		}
		mpcMouse->AddSource("Button 1");
		mpcMouse->AddSource("Button 2");
		mpcMouse->AddSource("Button 3");
		mpcInput->AddProgramInput();
	}

	void Kill(void)
	{
		ORoot()->Remove(mpcInput);
		mpcInput = NULL;
	}

	CInputDevice* GetKeyboard(void) { return mpcInput->GetDevices()->GetDevice(mpcKeyboard->miUniqueID); }
	CInputDevice* GetMouse(void) { return mpcInput->GetDevices()->GetDevice(mpcMouse->miUniqueID); }
	void PressButton(const char* szButton) { mpcMouse->AddEvent((char*)szButton, 1.0f); mpcComponentInput->Update(); }
	void ReleaseButton(const char* szButton) { mpcMouse->AddEvent((char*)szButton, 0.0f); mpcComponentInput->Update(); }
	void Press(const char* szKey) { mpcKeyboard->AddEvent((char*)szKey, 1.0f); mpcComponentInput->Update(); }
	void Release(const char* szKey) { mpcKeyboard->AddEvent((char*)szKey, 0.0f); mpcComponentInput->Update(); }
	void Tap(const char* szKey) { Press(szKey); Release(szKey); }
	void With(const char* szModifier, const char* szKey) { Press(szModifier); Tap(szKey); Release(szModifier); }
};


//////////////////////////////////////////////////////////////////////////
//
// The view's commands driven by a keyboard, as a program gives them
// (UseWindowCommands binds them in the view's contexts): the up arrow
// starts walking and then walks forward, W walks while it's held, Z is
// Zoom Extents and, walking, slower; Alt+[ puts the step back; Shift+Z
// undoes while walking too; Esc ends it.  With Control the keys are
// someone else's.  The help says the keys, and a key changed walks in
// place of the old one, which does nothing.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewKeys(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SceneViewKeys";

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);

	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CGridContainer>		pGrid;
		Ptr<CSceneView>			pView;
		Ptr<CSceneCanvasDraw>	pDraw;
		Ptr<CWindowTheme>		pTheme;
		CPointer				pNull;
		SComponentInputEvent	sEvent;
		STestSceneViewButtons	sButtons;
		const char*				aszHeld[] = { "Left Shift", "Left Control", "Left Alt" };
		size					i;
		CTestSceneViewKeyboard	cKeyboard;
		Ptr<CWindowInputSource>	pInputSource;
		CComponentInput			cInput;
		Ptr<CCommandSet>		pCommands;
		STurntable				sStart;
		STurntable				sNow;
		float32					fStep;
		CChars					szHelp;
		CArrayChars				aszKeys;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View Keys", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pGrid = OTMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->Layout();

		cKeyboard.Init();
		pInputSource = OTMalloc<CWindowInputSource>(Ptr<CInput>(cKeyboard.mpcInput));
		cInput.Init(&pInputSource, &pWindow);
		cKeyboard.mpcComponentInput = &cInput;
		AssertTrue(cInput.AddKeyboard(cKeyboard.GetKeyboard()));
		AssertTrue(cInput.AddMouse(cKeyboard.GetMouse()));
		pWindow->SetComponentInput(&cInput);
		AssertTrue(pView->UseWindowCommands());
		pView->FocusView();

		//The default keys, where they're bound.
		pCommands = pWindow->GetCommands();
		AssertString("Walk.Start", pCommands->FindKeys("Cursor Up", SCENE_VIEW_CONTEXT)->GetName());
		AssertString("Walk.Forward", pCommands->FindKeys("Cursor Up", SCENE_VIEW_WALKING_CONTEXT)->GetName());
		AssertString("View.ZoomExtents", pCommands->FindKeys("Z", SCENE_VIEW_CONTEXT)->GetName());
		AssertString("Walk.Slower", pCommands->FindKeys("Z", SCENE_VIEW_WALKING_CONTEXT)->GetName());
		AssertString("Walk.ResetStep", pCommands->FindKeys("Alt+[", SCENE_VIEW_WALKING_CONTEXT)->GetName());
		AssertTrue(pCommands->FindKeys("W", SCENE_VIEW_CONTEXT).IsNull());
		sStart = pDraw->GetView();
		fStep = pDraw->GetRadius() * SCENE_VIEW_WALK_STEP;

		//The left button is told of with whichever keys are held, though those make it a chord, and let go before the key or after it.
		pWindow->PointerMoved(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2);
		sButtons.szTold.Init();
		pView->GetLeftEvent()->Add(&sButtons, &STestSceneViewButtons::Left);
		pView->GetRightEvent()->Add(&sButtons, &STestSceneViewButtons::Right);
		cKeyboard.PressButton("Button 1");
		cKeyboard.ReleaseButton("Button 1");
		sButtons.Expect("PR");
		AssertFalse(sButtons.sLeft.bControl || sButtons.sLeft.bAlt || sButtons.sLeft.bShift || sButtons.sLeft.bDragged);
		for (i = 0; i < 3; i++)
		{
			cKeyboard.Press(aszHeld[i]);
			cKeyboard.PressButton("Button 1");
			sButtons.Expect("P");
			cKeyboard.ReleaseButton("Button 1");
			sButtons.Expect("R");
			AssertBool(i == 0, sButtons.sLeft.bShift);
			AssertBool(i == 1, sButtons.sLeft.bControl);
			AssertBool(i == 2, sButtons.sLeft.bAlt);
			cKeyboard.PressButton("Button 1");
			cKeyboard.Release(aszHeld[i]);
			cKeyboard.ReleaseButton("Button 1");
			sButtons.Expect("PR");
		}

		//The right button cancels it, and is told of only when it had nothing to cancel.
		cKeyboard.PressButton("Button 1");
		cKeyboard.PressButton("Button 2");
		sButtons.Expect("PC");
		cKeyboard.ReleaseButton("Button 2");
		cKeyboard.ReleaseButton("Button 1");
		sButtons.Expect("");
		cKeyboard.PressButton("Button 2");
		cKeyboard.ReleaseButton("Button 2");
		sButtons.Expect("r");

		//The pointer moving with it up is told of only when that's asked for.
		sEvent = TestSceneViewEvent(TEST_SCENE_VIEW_WIDTH / 2 + 10, TEST_SCENE_VIEW_HEIGHT / 2, 0);
		pView->MovementAction(&sEvent);
		sButtons.Expect("");
		pView->SetHoverTold(true);
		sEvent = TestSceneViewEvent(TEST_SCENE_VIEW_WIDTH / 2 + 20, TEST_SCENE_VIEW_HEIGHT / 2, 0);
		pView->MovementAction(&sEvent);
		sButtons.Expect("H");
		AssertInt(20, sButtons.sLeft.sPointer.x - sButtons.sLeft.sPressed.x);
		cKeyboard.PressButton("Button 1");
		sEvent = TestSceneViewEvent(TEST_SCENE_VIEW_WIDTH / 2 + 10, TEST_SCENE_VIEW_HEIGHT / 2, 0);
		pView->MovementAction(&sEvent);
		cKeyboard.ReleaseButton("Button 1");
		sButtons.Expect("PMR");
		pView->SetHoverTold(false);
		sEvent = TestSceneViewEvent(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, 0);
		pView->MovementAction(&sEvent);
		sButtons.Expect("");

		//Starting to walk cancels it, and while walking neither is told of.
		cKeyboard.PressButton("Button 1");
		cKeyboard.Tap("Cursor Up");
		sButtons.Expect("PC");
		cKeyboard.ReleaseButton("Button 1");
		cKeyboard.PressButton("Button 1");
		cKeyboard.ReleaseButton("Button 1");
		cKeyboard.PressButton("Button 2");
		cKeyboard.ReleaseButton("Button 2");
		sButtons.Expect("");
		cKeyboard.Tap("Escape");
		AssertFalse(pView->IsWalking());
		pView->WalkStep();  //The step the walk posted, which finds it over.
		pView->GetLeftEvent()->Remove(&sButtons);
		pView->GetRightEvent()->Remove(&sButtons);
		sButtons.szTold.Kill();
		cKeyboard.With("Left Shift", "Z");
		AssertSize(0, pDraw->NumViewUndos());

		//Z fits; with Control it's someone else's.
		cKeyboard.With("Left Control", "Z");
		AssertSize(0, pDraw->NumViewUndos());
		cKeyboard.Tap("Z");
		AssertSize(1, pDraw->NumViewUndos());

		//W does nothing until the up arrow starts walking; the up arrow then walks forward, as W does while held.
		cKeyboard.Tap("W");
		AssertFalse(pView->IsWalking());
		cKeyboard.Tap("Cursor Up");
		AssertTrue(pView->IsWalking());
		AssertSize(2, pDraw->NumViewUndos());
		sStart = pDraw->GetView();
		cKeyboard.Press("W");
		pView->WalkStep();
		cKeyboard.Release("W");
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 2 * fStep, sNow.sTarget.z, 4);
		cKeyboard.Tap("Cursor Up");
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 3 * fStep, sNow.sTarget.z, 4);

		//Walking, Z is slower, ] longer and Alt+[ back to the start.
		cKeyboard.Tap("Z");
		AssertFloat(fStep / SCENE_VIEW_WALK_SLOWER, pView->GetWalkStep(), 4);
		cKeyboard.Tap("Z");
		cKeyboard.Tap("]");
		AssertFloat(fStep * 2, pView->GetWalkStep(), 4);
		cKeyboard.With("Left Alt", "[");
		AssertFloat(fStep, pView->GetWalkStep(), 4);

		//Shift+Z undoes while walking too: the walk's start is put back.
		cKeyboard.With("Left Shift", "Z");
		AssertSize(1, pDraw->NumViewUndos());
		AssertTrue(pView->IsWalking());

		//The right button falls while it's held, as Walk.Fall's key in the walking context.
		sNow = pDraw->GetView();
		cKeyboard.PressButton("Button 2");
		pView->WalkStep();
		cKeyboard.ReleaseButton("Button 2");
		pView->WalkStep();
		AssertTrue(pDraw->GetView().sTarget.y < sNow.sTarget.y - fStep / 2);
		AssertTrue(pView->IsWalking());

				//W held when the window loses the keys stops.
		cKeyboard.Press("W");
		cInput.ReleaseAll();
		sNow = pDraw->GetView();
		pView->WalkStep();
		AssertFloat(sNow.sTarget.z, pDraw->GetView().sTarget.z, 4);

		//The help and the walking status say the commands' keys.
		szHelp.Init();
		pView->AppendHelp(&szHelp);
		AssertString("Middle drag pans, Alt turns, Control+Alt zooms; wheel zooms.  Z fits, Shift+Z undoes, Shift+Y redoes, Home resets, G shows the grid, Up walks.", szHelp.Text());

		//The renderer's switch has no key until it's given one.
		aszKeys.Init();
		aszKeys.Add("F3");
		pCommands->Find("View.SwitchRenderer")->SetKeys(&aszKeys);
		aszKeys.Kill();
		szHelp.Clear();
		pView->AppendHelp(&szHelp);
		AssertTrue(szHelp.EndsWith("Up walks, F3 switches the renderer."));
		szHelp.Clear();
		pView->AppendWalkingHelp(&szHelp);
		AssertString("W or Up, S or Down, A or Left, D or Right walk; Escape ends; Space or Shift+Up rises, C or Shift+Down or Right Button falls; Q rolls left, E rolls right; drag to look; Z walks slower, ] lengthens the step, [ shortens the step, Alt+[ resets the step, Shift+Space looks level", szHelp.Text());

		//Walk Forward changed to I, as a keymap does: I walks, W does nothing, and the help says I.  A command with no keys isn't said.
		aszKeys.Init();
		aszKeys.Add("I");
		pCommands->Find("Walk.Forward")->SetKeys(&aszKeys);
		aszKeys.Kill();
		pCommands->Find("View.SwitchRenderer")->ClearKeys();
		AssertTrue(pCommands->BindKeys(&cInput));
		pView->KeysChanged();
		sNow = pDraw->GetView();
		cKeyboard.Press("W");
		pView->WalkStep();
		cKeyboard.Release("W");
		AssertFloat(sNow.sTarget.z, pDraw->GetView().sTarget.z, 4);
		cKeyboard.Press("I");
		pView->WalkStep();
		cKeyboard.Release("I");
		AssertTrue(pDraw->GetView().sTarget.z < sNow.sTarget.z - fStep / 2);
		szHelp.Clear();
		pView->AppendWalkingHelp(&szHelp);
		AssertTrue(szHelp.StartsWith("I, S or Down, A or Left"));
		szHelp.Clear();
		pView->AppendHelp(&szHelp);
		AssertTrue(szHelp.EndsWith("Home resets, G shows the grid, Up walks."));
		szHelp.Kill();

		//Esc ends it; W is nothing again.
		cKeyboard.Tap("Escape");
		AssertFalse(pView->IsWalking());

		pWindow->SetComponentInput(NULL);
		pWindow->SetCommands(NULL);
		pCommands = NULL;
		cInput.Kill();
		pInputSource = NULL;
		cKeyboard.Kill();
		pDraw = NULL;
		pView = NULL;
		pGrid = NULL;
		pTheme = NULL;
		ORoot()->Remove(pWindow);
		pWindow = NULL;
	}
	AssertTrue(ORoot()->RemoveAll());
	pNativeFactory = NULL;
	ObjectsFlush();
	ObjectsKill();

	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// A window on pFactory showing the box (or the scene read from
// szFilename) drawn by Vulkan, not yet painted, in the colour format the
// programs use (B, G, R, X), and its view's draw.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CWindow> TestSceneViewVulkanWindow(Ptr<CNativeWindowFactory> pFactory, Ptr<CSceneCanvasDraw>& pDraw, const char* szFilename = NULL)
{
	Ptr<CWindow>			pWindow;
	Ptr<CGridContainer>		pGrid;
	Ptr<CSceneView>			pView;
	Ptr<CWindowTheme>		pTheme;
	CPointer				pNull;

	pWindow = OTMalloc<CWindow>("Scene View Vulkan", &pFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	ORoot()->Add(pWindow);

	pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
	pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
	pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_LeftTurns);
	if (szFilename == NULL)
	{
		pView->GetDraw()->SetScene(TestSceneViewBox(), "Box");
	}
	else
	{
		AssertTrue(pView->GetDraw()->ReadScene(szFilename));
	}
	pGrid = OTMalloc<CGridContainer>(pWindow);
	pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
	pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
	pWindow->SetContainer(pGrid);
	pDraw = pView->GetDraw();
	return pWindow;
}


//////////////////////////////////////////////////////////////////////////
//
// The B, G, R of every pixel of two windows' canvases are the same, and
// the first isn't all one colour.
//
//////////////////////////////////////////////////////////////////////////
static void AssertSceneViewSamePixels(Ptr<CImage> pRef, Ptr<CImage> pVulkan)
{
	uint8*	puiRef;
	uint8*	puiVulkan;
	size	uiPixels;
	size	i;
	size	uiWrong;
	size	uiDrawn;

	AssertTrue(pRef.IsNotNull());
	AssertTrue(pVulkan.IsNotNull());
	if (pRef.IsNull() || pVulkan.IsNull())
	{
		return;
	}
	AssertInt(TEST_SCENE_VIEW_WIDTH, (int32)pRef->GetWidth());
	AssertInt(TEST_SCENE_VIEW_HEIGHT, (int32)pRef->GetHeight());
	AssertInt(TEST_SCENE_VIEW_WIDTH, (int32)pVulkan->GetWidth());
	AssertInt(TEST_SCENE_VIEW_HEIGHT, (int32)pVulkan->GetHeight());
	AssertTrue(pRef->IsSameFormat(pVulkan));
	AssertInt(4, (int32)pRef->GetPixelByteStride());

	puiRef = (uint8*)pRef->GetData();
	puiVulkan = (uint8*)pVulkan->GetData();
	uiPixels = (size)TEST_SCENE_VIEW_WIDTH * TEST_SCENE_VIEW_HEIGHT;
	uiWrong = 0;
	uiDrawn = 0;
	for (i = 0; i < uiPixels; i++)
	{
		if (memcmp(&puiRef[i * 4], &puiVulkan[i * 4], 3) != 0)
		{
			uiWrong++;
		}
		if (memcmp(&puiRef[i * 4], &puiRef[0], 3) != 0)
		{
			uiDrawn++;
		}
	}
	AssertSize(0, uiWrong);
	AssertTrue(uiDrawn > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The box drawn by Vulkan in a window whose canvases are Vulkan's is
// drawn into the view's canvas on the device, with no cel read back, by a
// renderer made on the window's device before the first paint, and
// is the same to the bit as in a window with software canvases, where it
// is read back into a cel; painted again too, the canvas then where the
// last paint left it.  Painted and shown five times more with no wait in
// between, frames in flight, each frame is one submit, the scene recorded
// in the painter's commands (Vulkan.txt Q18), and the last is the same.
// Nothing is logged as an error, which in a Debug build includes what the
// validation layer reports.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewOnVulkanCanvas(void)
{
	Ptr<CWinRefWindowFactory>		pRefFactory;
	Ptr<CVulkanRefWindowFactory>	pVulkanFactory;
	Ptr<CWindow>					pRef;
	Ptr<CWindow>					pVulkan;
	Ptr<CSceneCanvasDraw>			pDraw;
	uint64							uiSubmits;
	int								i;

	pRefFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, (char*)NULL);
	pVulkanFactory = OTMalloc<CVulkanRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, (char*)NULL);
	ORoot()->Add(pRefFactory);
	ORoot()->Add(pVulkanFactory);
	if (!pVulkanFactory->IsReady())
	{
		gcLogger.Info2("There's no Vulkan device: the scene drawn into a Vulkan canvas wasn't tested.", NULL);
		ORoot()->Remove(pRefFactory);
		ORoot()->Remove(pVulkanFactory);
		return;
	}

	pRef = TestSceneViewVulkanWindow(pRefFactory, pDraw);
	pRef->Paint();
	AssertTrue(pDraw->GetImage().IsNotNull());
	AssertFalse(&pDraw->GetVulkanDevice() == &pVulkanFactory->GetVulkanDevice());
	pVulkan = TestSceneViewVulkanWindow(pVulkanFactory, pDraw);
	AssertTrue(&pDraw->GetVulkanDevice() == &pVulkanFactory->GetVulkanDevice());
	pVulkan->Paint();
	AssertTrue(pDraw->GetImage().IsNull());
	AssertTrue(&pDraw->GetVulkanDevice() == &pVulkanFactory->GetVulkanDevice());
	pDraw = NULL;
	AssertSceneViewSamePixels(pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	pRef->Invalidate();
	pVulkan->Invalidate();
	pRef->Paint();
	pVulkan->Paint();
	AssertSceneViewSamePixels(pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	uiSubmits = pVulkanFactory->GetPainter()->NumSubmits();
	for (i = 0; i < 5; i++)
	{
		pVulkan->Invalidate();
		pVulkan->PaintNow();
		AssertLong((int64)uiSubmits + i + 1, (int64)pVulkanFactory->GetPainter()->NumSubmits());
	}
	AssertSceneViewSamePixels(pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	ORoot()->Remove(pRef);
	ORoot()->Remove(pVulkan);
	ORoot()->Remove(pRefFactory);
	ORoot()->Remove(pVulkanFactory);
}


//////////////////////////////////////////////////////////////////////////
//
// Goober (skinned, textured, read from its converted file) drawn by
// Vulkan into a window's Vulkan canvas, recorded into the painter's
// commands, is the same to the bit as read back into a software window's;
// and again after five more frames in flight, one submit each.  Paused,
// as its walk follows the clock, so every frame is the same pose.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewGooberOnVulkanCanvas(void)
{
	Ptr<CWinRefWindowFactory>		pRefFactory;
	Ptr<CVulkanRefWindowFactory>	pVulkanFactory;
	Ptr<CWindow>					pRef;
	Ptr<CWindow>					pVulkan;
	Ptr<CSceneCanvasDraw>			pDraw;
	uint64							uiSubmits;
	int								i;

	pRefFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, (char*)NULL);
	pVulkanFactory = OTMalloc<CVulkanRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, (char*)NULL);
	ORoot()->Add(pRefFactory);
	ORoot()->Add(pVulkanFactory);
	if (!pVulkanFactory->IsReady())
	{
		ORoot()->Remove(pRefFactory);
		ORoot()->Remove(pVulkanFactory);
		return;
	}

	pRef = TestSceneViewVulkanWindow(pRefFactory, pDraw, TEST_SCENE_VIEW_GOOBER);
	pDraw->SwitchPlaying();
	pVulkan = TestSceneViewVulkanWindow(pVulkanFactory, pDraw, TEST_SCENE_VIEW_GOOBER);
	pDraw->SwitchPlaying();
	pDraw = NULL;
	pRef->Paint();
	pVulkan->Paint();
	AssertSceneViewSamePixels(pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	uiSubmits = pVulkanFactory->GetPainter()->NumSubmits();
	for (i = 0; i < 5; i++)
	{
		pVulkan->Invalidate();
		pVulkan->PaintNow();
		AssertLong((int64)uiSubmits + i + 1, (int64)pVulkanFactory->GetPainter()->NumSubmits());
	}
	pRef->Invalidate();
	pRef->Paint();
	AssertSceneViewSamePixels(pRef->GetCanvas()->ReadPixels(), pVulkan->GetCanvas()->ReadPixels());

	ORoot()->Remove(pRef);
	ORoot()->Remove(pVulkan);
	ORoot()->Remove(pRefFactory);
	ORoot()->Remove(pVulkanFactory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewVulkan(void)
{
	CLogToMemory	cLog;
	char			szLog[16384];
	CChars			szErrors;
	lsize			uiMaxDebugAllocatorSize;

	//Goober's images are bigger than the debug allocator's limit.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(32 MB);
	ObjectsInit();
	cLog.Start(false);
	TestSceneViewOnVulkanCanvas();
	TestSceneViewGooberOnVulkanCanvas();
	cLog.Stop(szLog, sizeof(szLog));
	AssertTrue(ORoot()->RemoveAll());
	ObjectsFlush();
	ObjectsKill();
	InitAllocatorDebug(uiMaxDebugAllocatorSize);

	szErrors.Init(szLog);
	AssertFalse(szErrors.Contains("ERROR"));
	szErrors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the end of the tripod's line is on the picture psView is of,
// from where its axes meet, and how far in front of the eye.
//
//////////////////////////////////////////////////////////////////////////
static SFloat32Vec3 TestSceneViewTripodEnd(CRenderLines* pcLines, size uiLine, SRenderLinesView* psView)
{
	SFloat32Vec3	sView;
	SFloat32Vec3	sEnd;

	psView->ToView(&sView, &pcLines->GetLine(uiLine)->sEnd);
	psView->Screen(&sEnd.x, &sEnd.y, &sView);
	sEnd.x -= AXIS_TRIPOD_MIDDLE;
	sEnd.y -= (float32)psView->iHeight - AXIS_TRIPOD_MIDDLE;
	sEnd.z = sView.z;
	return sEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The home grid is on the ground, as far each way as it's asked for,
// every tenth line heavier.  The tripod's axes go the ways the eye sees
// them, wherever it is, one that comes towards it nearer it than one that
// goes away, and a small picture has none.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewGuides(void)
{
	ObjectsInit();
	{
		Ptr<CRenderLines>	pGrid;
		Ptr<CRenderLines>	pTripod;
		Ptr<CCamera>		pCamera;
		SGridLook			sLook;
		SRenderLinesView	sView;
		SRenderLine*		psLine;
		STurntable			sTurntable;
		SFloat32Vec3		sFrom;
		SFloat32Vec3		sEnd;
		size				i;
		int32				iPlace;
		int32				iHeavy;
		int32				iWrong;

		sLook.fSpacing = 0.5f;
		sLook.iHeavy = 10;
		sLook.uiLight = 1;
		sLook.uiHeavy = 2;
		pGrid = OTMalloc<CRenderLines>(false);
		MakeHomeGrid(&pGrid, &sLook, 20);
		MakeHomeGrid(&pGrid, &sLook, 20);
		AssertSize(82, pGrid->NumLines());
		iHeavy = 0;
		iWrong = 0;
		for (i = 0; i < pGrid->NumLines(); i++)
		{
			psLine = pGrid->GetLine(i);
			iHeavy += (psLine->uiColour == 2) ? 1 : 0;
			iWrong += ((psLine->sStart.y != 0.0f) || (psLine->sEnd.y != 0.0f) || ((psLine->sEnd - psLine->sStart).Magnitude() != 20.0f)) ? 1 : 0;
		}
		AssertInt(10, iHeavy);
		AssertInt(0, iWrong);
		sFrom.Init(0, 0, 0);
		AssertFloat(14.1421f, pGrid->FarthestFrom(&sFrom), 3);

		pTripod = OTMalloc<CRenderLines>(true);
		pCamera = OTMalloc<CCamera>();
		pCamera->mpConnection = OTMalloc<CConnection>();
		AssertFloat(0.0f, pTripod->FarthestFrom(&sFrom), 3);
		for (iPlace = 0; iPlace < 2; iPlace++)
		{
			//Turned half way to its right, and from above.
			sTurntable.Init();
			sTurntable.sTarget.Init(50.0f * (float32)iPlace, 3.0f, 0.0f);
			sTurntable.fDistance = 10.0f + 90.0f * (float32)iPlace;
			sTurntable.fYaw = 0.7853982f;
			sTurntable.fPitch = 0.5235988f;
			sTurntable.World(&pCamera->mpConnection->msWorldMatrix);
			pCamera->mfFOV = 1.0f;
			pCamera->mfNear = 0.01f;
			pCamera->mfFar = 1000.0f;
			AssertTrue(sView.Init(&pCamera, 640, 480));

			MakeAxisTripod(&pTripod, &sView);
			AssertSize(11, pTripod->NumLines());
			sEnd = TestSceneViewTripodEnd(&pTripod, 0, &sView);
			AssertFloat(sView.sRight.x * AXIS_TRIPOD_ARM, sEnd.x, 1);
			AssertFloat(-sView.sUp.x * AXIS_TRIPOD_ARM, sEnd.y, 1);
			sEnd = TestSceneViewTripodEnd(&pTripod, 1, &sView);
			AssertFloat(0.0f, sEnd.x, 1);
			AssertFloat(-0.866f * AXIS_TRIPOD_ARM, sEnd.y, 1);
			AssertTrue(sEnd.z < 3.1622f);  //Up comes towards an eye that's above.
			sEnd = TestSceneViewTripodEnd(&pTripod, 2, &sView);
			AssertFloat(sView.sRight.z * AXIS_TRIPOD_ARM, sEnd.x, 1);
			AssertFloat(-sView.sUp.z * AXIS_TRIPOD_ARM, sEnd.y, 1);
			AssertTrue((sEnd.z > 3.1623f) == (sView.sForward.z > 0.0f));
		}
		AssertTrue(sView.Init(&pCamera, 640, AXIS_TRIPOD_LEAST - 1));
		MakeAxisTripod(&pTripod, &sView);
		AssertSize(0, pTripod->NumLines());
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a rectangle of the picture aren't as they were kept
// (TestSceneViewKeep).
//
//////////////////////////////////////////////////////////////////////////
static int32 TestSceneViewDiffer(CArrayTemplate<uint32>* pauiBefore, Ptr<CImage> pImage, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom)
{
	int32	iDiffer;
	int32	x;
	int32	y;

	iDiffer = 0;
	for (y = iTop; y < iBottom; y++)
	{
		for (x = iLeft; x < iRight; x++)
		{
			iDiffer += (*pauiBefore->Get((size)(y * pImage->GetWidth() + x)) != TestSceneViewPixel(pImage, x, y)) ? 1 : 0;
		}
	}
	return iDiffer;
}


//////////////////////////////////////////////////////////////////////////
//
// Every pixel of the picture, along its rows.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewKeep(CArrayTemplate<uint32>* pauiPixels, Ptr<CImage> pImage)
{
	int32	x;
	int32	y;

	pauiPixels->Kill();
	pauiPixels->Init();
	for (y = 0; y < (int32)pImage->GetHeight(); y++)
	{
		for (x = 0; x < (int32)pImage->GetWidth(); x++)
		{
			*pauiPixels->Add() = TestSceneViewPixel(pImage, x, y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A view starts with neither.  G shows the grid and hides it, its command
// ticked while it's shown; the box covers what's behind it.  The tripod is
// drawn in its corner and nowhere else.  The far plane reaches the grid
// round a small scene, and no further than the raster renderer's units do.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewGuidesDrawn(void)
{
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SceneViewGuides";
	CArrayTemplate<uint32>		auiWithout;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	auiWithout.Init();

	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CSceneView>			pView;
		Ptr<CSceneCanvasDraw>	pDraw;
		Ptr<CWindowTheme>		pTheme;
		Ptr<CImage>				pImage;
		Ptr<CCommand>			pGrid;
		CPointer				pNull;
		STurntable				sView;
		STestSceneViewButtons	sButtons;
		STestSceneViewDrawing	sDrawing;
		SComponentInputEvent	sEvent;
		Ptr<CRenderLines>		pLines;
		SRenderLinesView		sLinesView;
		SInt32Vec2				sFrom;
		SInt32Vec2				sTo;
		int32					iCorner;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View Guides", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pView->SetAlignment(CSH_Stretch, CSV_Stretch);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pWindow->SetContainer(pView);
		pWindow->Layout();
		AssertTrue(pView->UseWindowCommands());
		pDraw->Orbit(40, 90);

		pDraw->Draw(pView);
		pImage = pDraw->GetImage();
		TestSceneViewKeep(&auiWithout, pImage);
		AssertFalse(pDraw->IsGridShown());
		AssertFalse(pDraw->IsTripodShown());

		pGrid = pWindow->GetCommands()->FindKeys("G", SCENE_VIEW_CONTEXT);
		AssertString("View.Grid", pGrid->GetName());
		AssertFalse(pGrid->IsChecked());
		AssertTrue(TestSceneViewRun(pView, "View.Grid"));
		AssertTrue(pGrid->IsChecked());
		pDraw->Draw(pView);
		AssertTrue(TestSceneViewDiffer(&auiWithout, pImage, 0, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT) > 200);
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, TEST_SCENE_VIEW_WIDTH / 2 - 4, TEST_SCENE_VIEW_HEIGHT / 2 - 12, TEST_SCENE_VIEW_WIDTH / 2 + 4, TEST_SCENE_VIEW_HEIGHT / 2 - 4));
		AssertTrue(TestSceneViewRun(pView, "View.Grid"));
		AssertFalse(pGrid->IsChecked());
		pDraw->Draw(pView);
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, 0, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT));

		pDraw->SetTripodShown(true);
		pDraw->Draw(pView);
		iCorner = (int32)(AXIS_TRIPOD_MIDDLE * 2.0f);
		AssertTrue(TestSceneViewDiffer(&auiWithout, pImage, 0, TEST_SCENE_VIEW_HEIGHT - iCorner, iCorner, TEST_SCENE_VIEW_HEIGHT) > 60);
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, iCorner, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT));
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, 0, 0, iCorner, TEST_SCENE_VIEW_HEIGHT - iCorner));
		pDraw->SetTripodShown(false);

		//The left button moved: a drag once it's further than a click may be, and still one brought back.
		sButtons.szTold.Init();
		pView->GetLeftEvent()->Add(&sButtons, &STestSceneViewButtons::Left);
		sEvent = TestSceneViewEvent(50, 30, 0);
		pView->PressAction(&sEvent);
		AssertTrue(sEvent.bPass);
		sEvent = TestSceneViewEvent(50 + SCENE_VIEW_CLICK_PIXELS, 30, 0);
		pView->MovementAction(&sEvent);
		AssertFalse(sButtons.sLeft.bDragged);
		sEvent = TestSceneViewEvent(90, 70, 0);
		pView->MovementAction(&sEvent);
		AssertTrue(sButtons.sLeft.bDragged);
		AssertInt(50, sButtons.sLeft.sPressed.x);
		AssertInt(30, sButtons.sLeft.sPressed.y);
		AssertInt(90, sButtons.sLeft.sPointer.x);
		AssertInt(70, sButtons.sLeft.sPointer.y);
		sEvent = TestSceneViewEvent(50, 30, 0);
		pView->MovementAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertTrue(sButtons.sLeft.bDragged);
		sButtons.Expect("PMMMR");
		pView->MovementAction(&sEvent);
		sButtons.Expect("");
		pView->GetLeftEvent()->Remove(&sButtons);
		sButtons.szTold.Kill();

		//A rectangle is drawn on its pixels, over the box, and nowhere else.  A function is told of each frame before it's drawn.
		sDrawing.iFrames = 0;
		pDraw->GetDrawingEvent()->Add(&sDrawing, &STestSceneViewDrawing::Drawing);
		pLines = OTMalloc<CRenderLines>(true);
		pDraw->AddLines(pLines);
		AssertTrue(pDraw->GetLinesView(&sLinesView));
		sFrom.Init(100, 80);
		sTo.Init(60, 30);
		MakePictureRectangle(&pLines, &sLinesView, &sFrom, &sTo, Set32BitColour((uint8)255, (uint8)255, (uint8)255));
		AssertSize(4, pLines->NumLines());
		pDraw->LinesChanged();
		pDraw->Draw(pView);
		AssertInt(1, sDrawing.iFrames);
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, 62, 32, 99, 79));
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, 0, 0, 59, TEST_SCENE_VIEW_HEIGHT));
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pImage, 102, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT));
		AssertTrue(TestSceneViewDiffer(&auiWithout, pImage, 59, 29, 102, 82) >= 2 * (40 + 50) - 4);
		pDraw->GetDrawingEvent()->Remove(&sDrawing);
		pLines->Clear();
		pDraw->LinesChanged();

		//Looking along the ground from its edge, the grid's far edge, 40 away, is drawn.
		sView = pDraw->GetView();
		sView.sTarget.Init(0.0f, 0.5f, 19.0f);
		sView.fDistance = 1.0f;
		sView.fYaw = 0.0f;
		sView.fPitch = 0.05f;
		pDraw->SetView(&sView);
		pDraw->Draw(pView);
		TestSceneViewKeep(&auiWithout, pImage);
		pDraw->SetGridShown(true);
		pDraw->Draw(pView);
		AssertTrue(TestSceneViewDiffer(&auiWithout, pImage, 0, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT) > 200);

		pLines = NULL;
		pGrid = NULL;
		pImage = NULL;
		ORoot()->Remove(pWindow);
	}
	ObjectsKill();
	auiWithout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The least rectangle with all of pImage's pixels in it that aren't as its
// corner is.
//
//////////////////////////////////////////////////////////////////////////
static CInt32Rect TestSceneViewDrawnOn(Ptr<CImage> pImage)
{
	CInt32Rect	cRect;
	uint32		uiBackground;
	int32		x;
	int32		y;

	uiBackground = TestSceneViewPixel(pImage, 0, 0);
	cRect.Init(TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, 0, 0);
	for (y = 0; y < TEST_SCENE_VIEW_HEIGHT; y++)
	{
		for (x = 0; x < TEST_SCENE_VIEW_WIDTH; x++)
		{
			if (TestSceneViewPixel(pImage, x, y) != uiBackground)
			{
				cRect.GrowToContain(x, y);
			}
		}
	}
	return cRect;
}


//////////////////////////////////////////////////////////////////////////
//
// The keys make the view flat: the box is a square of as many pixels as its
// side is units, whichever way the view looks, and is picked at any of
// them.  The grid is the view's own plane's and behind the box.  The view
// doesn't walk; Home keeps the way it looks; and each change is undone.
//
//////////////////////////////////////////////////////////////////////////
void TestSceneViewFlat(void)
{
	static const char*			aszNames[] = { "View.Top", "View.Bottom", "View.Front", "View.Back", "View.Left", "View.Right" };
	static const char*			aszKeys[] = { "T", "B", "F", NULL, "L", NULL };
	Ptr<CWinRefWindowFactory>	pNativeFactory;
	CFileUtil					cFileUtil;
	char						szDirectory[] = "Output" _FS_ "SceneViewFlat";
	CArrayTemplate<uint32>		auiWithout;

	cFileUtil.RemoveDir(szDirectory);
	cFileUtil.TouchDir(szDirectory);
	auiWithout.Init();

	ObjectsInit();
	{
		Ptr<CWindow>			pWindow;
		Ptr<CSceneView>			pView;
		Ptr<CSceneCanvasDraw>	pDraw;
		Ptr<CWindowTheme>		pTheme;
		CPointer				pNull;
		STurntable				sView;
		SFloat32Ray				sRay;
		SScenePickHit			sHit;
		CInt32Rect				cBox;
		int32					iHalf;
		int32					i;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View Flat", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pView->SetAlignment(CSH_Stretch, CSV_Stretch);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pWindow->SetContainer(pView);
		pWindow->Layout();
		AssertTrue(pView->UseWindowCommands());

		//Twelve pixels a unit about the box's middle.
		iHalf = 12;
		sView = pDraw->GetView();
		sView.sTarget.Init(3, 0, 0);
		sView.fDistance = ((float32)TEST_SCENE_VIEW_WIDTH / 12.0f) * 0.5f / tanf(sView.fFOV * 0.5f);
		pDraw->SetView(&sView);
		for (i = 0; i < 6; i++)
		{
			if (aszKeys[i] != NULL)
			{
				AssertString(aszNames[i], pWindow->GetCommands()->FindKeys(aszKeys[i], SCENE_VIEW_CONTEXT)->GetName());
			}
			AssertTrue(TestSceneViewRun(pView, aszNames[i]));
			AssertInt(TTK_Top + i, pDraw->GetView().eKind);
			pDraw->Draw(pView);
			cBox = TestSceneViewDrawnOn(pDraw->GetImage());
			AssertInt(TEST_SCENE_VIEW_WIDTH / 2 - iHalf, cBox.GetLeft());
			AssertInt(TEST_SCENE_VIEW_WIDTH / 2 + iHalf, cBox.GetRight());
			AssertInt(TEST_SCENE_VIEW_HEIGHT / 2 - iHalf, cBox.GetTop());
			AssertInt(TEST_SCENE_VIEW_HEIGHT / 2 + iHalf, cBox.GetBottom());
			AssertTrue(pDraw->PickAt(cBox.GetLeft(), cBox.GetTop(), &sHit).IsNotNull());
			AssertTrue(pDraw->PickAt(cBox.GetLeft() - 1, cBox.GetTop()).IsNull());
			AssertTrue(pDraw->PickAt(cBox.GetRight(), cBox.GetBottom() - 1).IsNull());
		}

		//The ray starts with all of the scene in front of it, however close the view is.
		AssertTrue(TestSceneViewRun(pView, "View.Front"));
		pDraw->Zoom(100.0f);
		pDraw->Draw(pView);
		AssertTrue(pDraw->ScreenRay(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, &sRay));
		AssertTrue(sRay.sOrigin.z > 1.0f);
		AssertFloat3(SFloat32Vec3(0, 0, -1), &sRay.sDirection, 5);
		AssertTrue(pDraw->PickAt(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2).IsNotNull());
		pDraw->Zoom(0.01f);

		//Its grid is behind the box, and nothing else is changed by it.
		pDraw->Draw(pView);
		TestSceneViewKeep(&auiWithout, pDraw->GetImage());
		pDraw->SetGridShown(true);
		pDraw->Draw(pView);
		AssertTrue(TestSceneViewDiffer(&auiWithout, pDraw->GetImage(), 0, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT) > 500);
		AssertInt(0, TestSceneViewDiffer(&auiWithout, pDraw->GetImage(), TEST_SCENE_VIEW_WIDTH / 2 - iHalf, TEST_SCENE_VIEW_HEIGHT / 2 - iHalf, TEST_SCENE_VIEW_WIDTH / 2 + iHalf, TEST_SCENE_VIEW_HEIGHT / 2 + iHalf));
		AssertFloat(1.0f, pDraw->GetGridShown(), 5);
		pDraw->Zoom(0.5f);
		pDraw->Draw(pView);
		AssertFloat(10.0f, pDraw->GetGridShown(), 5);
		pDraw->SetGridSpacing(2.0f);
		pDraw->Draw(pView);
		AssertFloat(2.0f, pDraw->GetGridShown(), 5);
		pDraw->Zoom(2.0f);

		//Orbiting frees it, and the grid is the ground's again; it doesn't walk, but one in perspective does.
		pDraw->Orbit(20, 10);
		AssertInt(TTK_Flat, pDraw->GetView().eKind);
		pDraw->Draw(pView);
		AssertFloat(2.0f, pDraw->GetGridShown(), 5);
		AssertFalse(TestSceneViewCommand(pView, "Walk.Start")->IsEnabled());
		AssertTrue(TestSceneViewRun(pView, "View.Top"));
		AssertTrue(TestSceneViewRun(pView, "View.Home"));
		AssertInt(TTK_Top, pDraw->GetView().eKind);
		AssertFloat(N_PI * 0.5f, pDraw->GetView().fPitch, 5);
		pDraw->Draw(pView);
		AssertTrue(TestSceneViewRun(pView, "View.Perspective"));
		AssertTrue(TestSceneViewCommand(pView, "Walk.Start")->IsEnabled());
		AssertTrue(TestSceneViewRun(pView, "View.Undo"));
		AssertInt(TTK_Top, pDraw->GetView().eKind);
		AssertTrue(TestSceneViewRun(pView, "View.Orthographic"));
		AssertInt(TTK_Flat, pDraw->GetView().eKind);

		ORoot()->Remove(pWindow);
	}
	ObjectsKill();
	auiWithout.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Gives a draw the mesh of an editor made elsewhere, each time it asks.
//
//////////////////////////////////////////////////////////////////////////
struct STestSceneViewMeshes
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CCookedMesh>	pCooked;
	int32				iAsked;

	void Wanted(CViewedScene* pcViewed)
	{
		iAsked++;
		pcViewed->SetCooked(pEditor, pCooked);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// An editor's mesh is given to the view from elsewhere: its own stack has
// no material, and isn't drawn.  The view asks for it before each
// renderer's first frame, switched to and back, and not otherwise, and
// it's drawn each time.
//
//////////////////////////////////////////////////////////////////////////
static void TestSceneViewMeshesWanted(void)
{
	char	szDirectory[] = "Output" _FS_ "SceneViewWanted";

	ObjectsInit();
	{
		Ptr<CWindow>				pWindow;
		Ptr<CNativeWindow>			pNull;
		Ptr<CWindowTheme>			pTheme;
		Ptr<CSceneView>				pView;
		Ptr<CSceneCanvasDraw>		pDraw;
		Ptr<CScene>					pScene;
		Ptr<CMeshEditor>			pMade;
		Ptr<CMesh>					pOutput;
		Ptr<CNativeWindowFactory>	pNativeFactory;
		STestSceneViewMeshes		sMeshes;
		CArrayTemplate<uint32>		auiEmpty;
		int32						i;
		int32						iTurns;

		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OTMalloc<CWindow>("Scene View Meshes", &pNativeFactory, OTMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);
		pTheme = OTMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OTMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pView->SetAlignment(CSH_Stretch, CSV_Stretch);
		pDraw = pView->GetDraw();
		pWindow->SetContainer(pView);
		pWindow->Layout();

		pMade = TestSceneViewBox()->mapInstances.Get(0)->mapMeshes.Get(0)->mpEditor;
		pOutput = pMade->GetOutput();
		pScene = TestSceneViewBox();
		sMeshes.pEditor = pScene->mapInstances.Get(0)->mapMeshes.Get(0)->mpEditor;
		sMeshes.pEditor->mcModifiers.RemoveModifier(2);
		sMeshes.pEditor->mcModifiers.RemoveModifier(1);
		sMeshes.pCooked = OTMalloc<CCookedMesh>();
		sMeshes.pCooked->Cook(&pOutput);
		sMeshes.iAsked = 0;

		//With nobody giving it, there's nothing drawn.
		pDraw->SetScene(pScene, "Box");
		iTurns = pDraw->GetVulkanDevice().IsNotNull() ? 4 : 1;
		pDraw->Draw(pView);
		auiEmpty.Init();
		TestSceneViewKeep(&auiEmpty, pDraw->GetImage());
		pDraw->GetViewed()->GetMeshesWantedEvent()->Add(&sMeshes, &STestSceneViewMeshes::Wanted);
		pDraw->SetScene(TestSceneViewBox(), "Another");
		pDraw->SetScene(pScene, "Box");
		for (i = 0; i < iTurns; i++)
		{
			pDraw->Draw(pView);
			AssertInt(i + 1, sMeshes.iAsked);
			AssertTrue(TestSceneViewDiffer(&auiEmpty, pDraw->GetImage(), 0, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT) > 200);
			pDraw->Draw(pView);
			AssertInt(i + 1, sMeshes.iAsked);
			AssertTrue(TestSceneViewDiffer(&auiEmpty, pDraw->GetImage(), 0, 0, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT) > 200);
			pDraw->SwitchRenderer();
		}

		pDraw->GetViewed()->GetMeshesWantedEvent()->Remove(&sMeshes);
		auiEmpty.Kill();
		sMeshes.pEditor = NULL;
		sMeshes.pCooked = NULL;
		ORoot()->Remove(pWindow);
	}
	ObjectsKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSceneView(void)
{
	BeginTests();

	TestSceneViewDrawnAndDriven();
	TestSceneViewMax();
	TestSceneViewWalk();
	TestSceneViewKeys();
	TestSceneViewGuides();
	TestSceneViewGuidesDrawn();
	TestSceneViewFlat();
	TestSceneViewMeshesWanted();
	TestSceneViewVulkan();

	TestStatistics();
}

