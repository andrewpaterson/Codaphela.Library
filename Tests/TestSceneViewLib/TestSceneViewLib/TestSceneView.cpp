#include <math.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalMemory.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/Scene.h"
#include "SupportLib/SolidChecker.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowTick.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "SceneViewLib/SceneView.h"
#include "TestLib/Assert.h"


#define TEST_SCENE_VIEW_WIDTH	160
#define TEST_SCENE_VIEW_HEIGHT	120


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


//////////////////////////////////////////////////////////////////////////
//
// A scene of one box, two units a side about the point 3, 0, 0, with a
// checker baked onto it (a mesh with no material isn't drawn), and no
// camera.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CScene> TestSceneViewBox(void)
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
	pEditor = OMalloc<CMeshEditor>(OMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pEditor->AddModifier<CMeshUnwrap>(8.0f);
	pEditor->AddModifier<CMeshBake>(OMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)230, (uint8)220, (uint8)200), Set32BitColour((uint8)60, (uint8)90, (uint8)150)));

	pConnection = OMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix.Identity();
	pInstanceMesh = OMalloc<CInstanceMesh>(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pInstance = OMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->mapMeshes.Add(pInstanceMesh);

	pScene = OMalloc<CScene>();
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
		uint32					uiBackground;

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OMalloc<CWindow>("Scene View", &pNativeFactory, OMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_LeftTurns);
		pDraw = pView->GetDraw();
		AssertTrue(pDraw->GetImage().IsNull());
		AssertFalse(pDraw->ScreenToPlane(0, 0, &sPoint));  //Not drawn yet: it has no size.

		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pGrid = OMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->Show();

		pImage = pDraw->GetImage();
		AssertTrue(pImage.IsNotNull());
		AssertInt(TEST_SCENE_VIEW_WIDTH, (int32)pImage->GetWidth());
		AssertInt(TEST_SCENE_VIEW_HEIGHT, (int32)pImage->GetHeight());
		uiBackground = TestSceneViewPixel(pImage, 0, 0);
		AssertInt(uiBackground, TestSceneViewPixel(pImage, TEST_SCENE_VIEW_WIDTH - 1, TEST_SCENE_VIEW_HEIGHT - 1));
		AssertTrue(TestSceneViewPixel(pImage, TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2) != uiBackground);

		AssertTrue(pDraw->ScreenToPlane(TEST_SCENE_VIEW_WIDTH / 2, TEST_SCENE_VIEW_HEIGHT / 2, &sPoint));
		AssertFloat3(SFloat32Vec3(3, 0, 0), &sPoint, 1);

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
// A key event, with Shift, Control and Alt as given.
//
//////////////////////////////////////////////////////////////////////////
static SComponentInputEvent TestSceneViewKey(bool bShift, bool bControl, bool bAlt)
{
	SComponentInputEvent	sEvent;

	sEvent = TestSceneViewEvent(0, 0, 0);
	sEvent.bShift = bShift;
	sEvent.bControl = bControl;
	sEvent.bAlt = bAlt;
	return sEvent;
}


//////////////////////////////////////////////////////////////////////////
//
// A view of the box with 3D Studio Max's buttons (SVB_Max): the wheel
// zooms about the pointer and rolls close together are one change to
// undo; Shift+Z and Shift+Y undo and redo; the middle button's drag pans,
// with Alt turns (with Shift kept to the way it first moved), with
// Control+Alt zooms; the left button's drag doesn't move the view; Z fits
// the box to the view the way it looks; Home goes back and can be undone.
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
		SComponentInputEvent	sEvent;
		SFloat32Vec3			sPoint;
		SFloat32Vec3			sAfter;
		STurntable				sStart;
		STurntable				sWheeled;
		STurntable				sView;
		STurntable				sFitted;
		STurntable				sNow;
		SFloat32Vec3			sCentre;

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OMalloc<CWindow>("Scene View Max", &pNativeFactory, OMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pGrid = OMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->Show();
		sStart = pDraw->GetView();
		AssertSize(0, pDraw->NumViewUndos());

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
		sEvent = TestSceneViewKey(true, false, false);
		pView->ZAction(&sEvent);
		AssertSize(1, pDraw->NumViewUndos());
		AssertFloat(sWheeled.fDistance, pDraw->GetView().fDistance, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sWheeled.sTarget, &sNow.sTarget, 4);
		pView->ZAction(&sEvent);
		AssertSize(0, pDraw->NumViewUndos());
		AssertFloat(sStart.fDistance, pDraw->GetView().fDistance, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sStart.sTarget, &sNow.sTarget, 4);
		pView->ZAction(&sEvent);  //Nothing more to undo.
		AssertSize(0, pDraw->NumViewUndos());
		sEvent = TestSceneViewKey(true, false, false);
		pView->YAction(&sEvent);
		AssertSize(1, pDraw->NumViewUndos());
		AssertFloat(sWheeled.fDistance, pDraw->GetView().fDistance, 4);
		sEvent = TestSceneViewKey(false, false, false);
		pView->YAction(&sEvent);  //Y alone is someone else's.
		AssertTrue(sEvent.bPass);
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

		//Z fits the box the way the view looks; Control+Z is someone else's.
		sEvent = TestSceneViewKey(false, true, false);
		pView->ZAction(&sEvent);
		AssertTrue(sEvent.bPass);
		AssertSize(5, pDraw->NumViewUndos());
		sEvent = TestSceneViewKey(false, false, false);
		pView->ZAction(&sEvent);
		AssertSize(6, pDraw->NumViewUndos());
		sFitted = pDraw->GetView();
		sCentre.Init(3, 0, 0);
		AssertFloat3(sCentre, &sFitted.sTarget, 3);
		AssertFloat(sStart.fDistance, sFitted.fDistance, 3);
		AssertFloat(sView.fYaw, sFitted.fYaw, 4);
		AssertFloat(sView.fPitch, sFitted.fPitch, 4);
		pDraw->SceneChanged("Box again");  //Its bounds are found again, the same.
		pView->ZAction(&sEvent);
		AssertSize(7, pDraw->NumViewUndos());
		sNow = pDraw->GetView();
		AssertFloat3(sFitted.sTarget, &sNow.sTarget, 4);
		AssertFloat(sFitted.fDistance, sNow.fDistance, 4);

		//Home goes back to the start, and is undone.
		pView->HomeAction(&sEvent);
		AssertSize(8, pDraw->NumViewUndos());
		AssertFloat(sStart.fYaw, pDraw->GetView().fYaw, 4);
		sEvent = TestSceneViewKey(true, false, false);
		pView->ZAction(&sEvent);
		AssertFloat(sFitted.fYaw, pDraw->GetView().fYaw, 4);
		sNow = pDraw->GetView();
		AssertFloat3(sFitted.sTarget, &sNow.sTarget, 4);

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
// A key or chord event named szName, with Shift, Control and Alt as given.
//
//////////////////////////////////////////////////////////////////////////
static SComponentInputEvent TestSceneViewNamed(const char* szName, bool bShift, bool bControl, bool bAlt)
{
	SComponentInputEvent	sEvent;

	sEvent = TestSceneViewKey(bShift, bControl, bAlt);
	sEvent.szName = szName;
	return sEvent;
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
// Walking through the box's view, as 3D Studio Max's Walkthrough: the
// keys are someone else's until the up arrow starts it; then W, D, Space,
// Shift+up, the right button and C step, Q and E roll, Z, ] and [ change
// the step, the left button's drag looks about from the eye, Shift+Space
// looks level and unrolled, a press isn't a click; Esc ends it, and the
// walk is undone as one change.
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

		pNativeFactory = OMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, TEST_SCENE_VIEW_WIDTH, TEST_SCENE_VIEW_HEIGHT, szDirectory);
		pWindow = OMalloc<CWindow>("Scene View Walk", &pNativeFactory, OMalloc<CTestSceneViewTick>(), pNull, CFT_RGB, CCO_RGB, CRGB_24bit, ARGB_None);
		ORoot()->Add(pWindow);

		pTheme = OMalloc<CWindowTheme>(Ptr<CFont>());
		pTheme->SetColour(TC_Editor, Set32BitColour((uint8)40, (uint8)44, (uint8)52));
		pView = OMalloc<CSceneView>(pWindow, pTheme, (CLabel*)NULL, SVB_Max);
		pDraw = pView->GetDraw();
		pDraw->UseVulkan(false);
		pDraw->SetScene(TestSceneViewBox(), "Box");
		pGrid = OMalloc<CGridContainer>(pWindow);
		pGrid->SetAlignment(CSH_Stretch, CSV_Stretch);
		pGrid->AddComponent(pView, 0, 0, 1, 1, 1, 1);
		pWindow->SetContainer(pGrid);
		pWindow->Show();
		sStart = pDraw->GetView();
		fStep = pDraw->GetRadius() * SCENE_VIEW_WALK_STEP;
		AssertFloat(fStep, pView->GetWalkStep(), 4);

		//Not walking, the keys are someone else's.
		sEvent = TestSceneViewNamed("W", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		AssertTrue(sEvent.bPass);
		sEvent = TestSceneViewNamed("Escape", false, false, false);
		pView->EndWalkAction(&sEvent);
		AssertTrue(sEvent.bPass);
		sEvent = TestSceneViewNamed("Space", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		AssertTrue(sEvent.bPass);
		AssertFalse(pView->IsWalking());

		//The up arrow starts it, kept as one change.
		sEvent = TestSceneViewNamed("Cursor Up", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		AssertTrue(pView->IsWalking());
		AssertSize(1, pDraw->NumViewUndos());
		sNow = pDraw->GetView();
		AssertFloat3(sStart.sTarget, &sNow.sTarget, 4);
		sEvent = TestSceneViewNamed("Cursor Up", false, false, false);
		pView->WalkKeyUpAction(&sEvent);

		//W steps forward (along -z, the start looking that way), and goes on while it's held.
		sEvent = TestSceneViewNamed("W", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		sNow = pDraw->GetView();
		AssertFloat3(SFloat32Vec3(sStart.sTarget.x, sStart.sTarget.y, sStart.sTarget.z - fStep), &sNow.sTarget, 4);
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 2 * fStep, sNow.sTarget.z, 4);
		sEvent = TestSceneViewNamed("W", false, false, false);
		pView->WalkKeyUpAction(&sEvent);
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sStart.sTarget.z - 2 * fStep, sNow.sTarget.z, 4);
		AssertSize(1, pDraw->NumViewUndos());

		//Z is slower; ] and [ double and halve the step, Alt+[ puts it back.
		sEvent = TestSceneViewNamed("Z", false, false, false);
		pView->ZAction(&sEvent);
		AssertFloat(fStep / SCENE_VIEW_WALK_SLOWER, pView->GetWalkStep(), 4);
		AssertSize(1, pDraw->NumViewUndos());  //Not Zoom Extents while walking.
		pView->ZAction(&sEvent);
		AssertFloat(fStep, pView->GetWalkStep(), 4);
		sEvent = TestSceneViewNamed("]", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		pView->WalkKeyDownAction(&sEvent);
		AssertFloat(fStep * 4, pView->GetWalkStep(), 4);
		sEvent = TestSceneViewNamed("[", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		AssertFloat(fStep * 2, pView->GetWalkStep(), 4);
		sEvent = TestSceneViewNamed("[", false, false, true);
		pView->WalkKeyDownAction(&sEvent);
		AssertFloat(fStep, pView->GetWalkStep(), 4);

		//D steps right (+x), Space and Shift+up rise, the right button and C fall.  A key pressed while a step is
		//posted (which no tick runs here) steps with it.
		sView = pDraw->GetView();
		sEvent = TestSceneViewNamed("D", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		pView->WalkKeyUpAction(&sEvent);
		sEvent = TestSceneViewNamed("Space", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		pView->WalkStep();
		pView->WalkKeyUpAction(&sEvent);
		sEvent = TestSceneViewNamed("Shift+Cursor Up", true, false, false);
		pView->WalkChordAction(&sEvent);
		pView->WalkStep();
		sEvent = TestSceneViewNamed("Cursor Up", true, false, false);
		pView->WalkKeyUpAction(&sEvent);
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat3(SFloat32Vec3(sView.sTarget.x + fStep, sView.sTarget.y + 2 * fStep, sView.sTarget.z), &sNow.sTarget, 4);
		sEvent = TestSceneViewNamed("Button 2", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		AssertTrue(pView->IsWalking());  //The right button doesn't end it.
		pView->WalkStep();
		pView->WalkKeyUpAction(&sEvent);
		sEvent = TestSceneViewNamed("C", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		pView->WalkStep();
		pView->WalkKeyUpAction(&sEvent);
		pView->WalkStep();
		sNow = pDraw->GetView();
		AssertFloat(sView.sTarget.y - fStep, sNow.sTarget.y, 4);

		//Q rolls left and E right, by SCENE_VIEW_WALK_ROLL a step.
		sEvent = TestSceneViewNamed("Q", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		pView->WalkStep();
		pView->WalkKeyUpAction(&sEvent);
		pView->WalkStep();
		AssertFloat(2 * SCENE_VIEW_WALK_ROLL, pDraw->GetView().fRoll, 4);
		sEvent = TestSceneViewNamed("E", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		pView->WalkKeyUpAction(&sEvent);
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
		sEvent = TestSceneViewNamed("Shift+Space", true, false, false);
		pView->WalkChordAction(&sEvent);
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
		sEvent = TestSceneViewNamed("Escape", false, false, false);
		pView->EndWalkAction(&sEvent);
		AssertFalse(pView->IsWalking());
		pView->PressAction(&sEvent);
		pView->ReleaseAction(&sEvent);
		AssertInt(1, sClicks.iClicks);
		pView->GetClickEvent()->Remove(&sClicks);
		sEvent = TestSceneViewNamed("W", false, false, false);
		pView->WalkKeyDownAction(&sEvent);
		AssertTrue(sEvent.bPass);
		sEvent = TestSceneViewKey(true, false, false);
		pView->ZAction(&sEvent);
		AssertSize(0, pDraw->NumViewUndos());
		sNow = pDraw->GetView();
		AssertFloat3(sStart.sTarget, &sNow.sTarget, 4);
		AssertFloat(sStart.fYaw, sNow.fYaw, 4);
		AssertFloat(sStart.fPitch, sNow.fPitch, 4);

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
//
//////////////////////////////////////////////////////////////////////////
void TestSceneView(void)
{
	BeginTests();

	TestSceneViewDrawnAndDriven();
	TestSceneViewMax();
	TestSceneViewWalk();

	TestStatistics();
}

