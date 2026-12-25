#include <math.h>
#include <stdlib.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Instance.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "RasterLib/RasterTarget.h"
#include "RasterRenderLib/RasterFrame.h"
#include "RasterRenderLib/RasterRenderFactory.h"
#include "RenderLib/CookedMesh.h"
#include "RenderLib/RenderLines.h"
#include "RenderLib/RenderScene.h"
#include "TestLib/Assert.h"


#define TEST_LINES_SIZE			64
#define TEST_LINES_SCALE		10000
#define TEST_LINES_BACKGROUND	0xFF101010
#define TEST_LINES_RED			0xFFFF0000	//As a target's pixels are, 0xAARRGGBB.
#define TEST_LINES_GREEN		0xFF00FF00


//////////////////////////////////////////////////////////////////////////
//
// A camera seeing a quarter turn across, at x, y, z and turned fTurn about
// y: a unit is 32 pixels across the 64 of the picture at a depth of one.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CCamera> TestLinesCamera(float32 x, float32 y, float32 z, float32 fTurn)
{
	Ptr<CCamera>	pCamera;
	SFloat4x4		sWorld;

	Float4x4RotationY(&sWorld, fTurn);
	sWorld.pos.Init(x, y, z, 1.0f);
	pCamera = OPMalloc<CCamera>();
	pCamera->mfFOV = 3.14159265f / 2.0f;
	pCamera->mfNear = 0.1f;
	pCamera->mfFar = 100.0f;
	pCamera->mpConnection = OPMalloc<CConnection>();
	pCamera->mpConnection->msWorldMatrix = sWorld;
	pCamera->mpConnection->msLocalMatrix = sWorld;
	return pCamera;
}


//////////////////////////////////////////////////////////////////////////
//
// A line's ribbon has two corners at each end as many pixels apart as the
// line is wide, at right angles to it on the screen, and is wound as the
// eye sees a front face.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestLinesRibbon(SRenderLinesView* psView, SRenderLine* psLine, float32 fWidth)
{
	SFloat32Vec3	asCorners[4];
	SFloat32Vec3	sCorner;
	float32			afX[4];
	float32			afY[4];
	float32			fArea;
	int				i;
	int				iNext;

	AssertTrue(psView->Corners(asCorners, psLine));
	fArea = 0.0f;
	for (i = 0; i < 4; i++)
	{
		psView->ToView(&sCorner, &asCorners[i]);
		psView->Screen(&afX[i], &afY[i], &sCorner);
	}
	for (i = 0; i < 4; i++)
	{
		iNext = (i + 1) % 4;
		fArea += afX[iNext] * afY[i] - afX[i] * afY[iNext];  //Anticlockwise with y down.
	}
	AssertTrue(fArea > 0.0f);
	AssertFloat(fWidth, sqrtf((afX[3] - afX[0]) * (afX[3] - afX[0]) + (afY[3] - afY[0]) * (afY[3] - afY[0])), 3);
	AssertFloat(fWidth, sqrtf((afX[2] - afX[1]) * (afX[2] - afX[1]) + (afY[2] - afY[1]) * (afY[2] - afY[1])), 3);
	AssertFloat(0.0f, (afX[3] - afX[0]) * (afX[1] - afX[0]) + (afY[3] - afY[0]) * (afY[1] - afY[0]), 2);
}


//////////////////////////////////////////////////////////////////////////
//
// A line going away from the eye is as wide in pixels at its far end as at
// its near one, seen from each of two places; one narrower than there's no
// gap in is drawn wider; and one that starts where it ends, or is seen end
// on, is a square.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderLinesWidth(void)
{
	Ptr<CRenderLines>	pLines;
	Ptr<CCamera>		pCamera;
	SRenderLinesView	sView;
	SFloat32Vec3		asCorners[4];
	SFloat32Vec3		sStart;
	SFloat32Vec3		sEnd;

	pLines = OTMalloc<CRenderLines>(false);
	sStart.Init(-0.5f, -0.25f, 8.0f);
	sEnd.Init(2.0f, 1.5f, -20.0f);
	pLines->AddLine(&sStart, &sEnd, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 3.0f);
	pLines->AddLine(&sStart, &sEnd, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 0.25f);
	pLines->AddPoint(&sEnd, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 5.0f);
	AssertSize(3, pLines->NumLines());

	pCamera = TestLinesCamera(0, 0, 10, 0);
	AssertTrue(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	AssertFloat(32.0f, sView.fPixels, 3);
	AssertTestLinesRibbon(&sView, pLines->GetLine(0), 3.0f);
	AssertTestLinesRibbon(&sView, pLines->GetLine(1), RENDER_LINE_NARROWEST);
	AssertTestLinesRibbon(&sView, pLines->GetLine(2), 5.0f);
	AssertTrue(sView.Corners(asCorners, pLines->GetLine(2)));
	AssertFloat(5.0f * 30.0f / 32.0f, asCorners[1].x - asCorners[0].x, 3);  //Five pixels at a depth of 30.
	AssertFloat(sEnd.z, asCorners[0].z, 3);

	pCamera = TestLinesCamera(6, 1, 5, 0.7f);
	AssertTrue(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	AssertTestLinesRibbon(&sView, pLines->GetLine(0), 3.0f);

	//Along the way it looks, a line has no length on the screen.
	pLines->Clear();
	AssertSize(0, pLines->NumLines());
	sStart.Init(0, 0, 0);
	sEnd.Init(0, 0, -5);
	pLines->AddLine(&sStart, &sEnd, 0, 4.0f);
	pCamera = TestLinesCamera(0, 0, 10, 0);
	AssertTrue(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	AssertTestLinesRibbon(&sView, pLines->GetLine(0), 4.0f);

	//No lines for a camera that isn't placed, or is orthographic and doesn't say how wide it sees.
	pCamera->meCameraType = CAT_Orthonormal;
	AssertFalse(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	pCamera->meCameraType = CAT_Perspective;
	pCamera->mpConnection = NULL;
	AssertFalse(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	AssertFalse(sView.Init(NULL, TEST_LINES_SIZE, TEST_LINES_SIZE));
}


//////////////////////////////////////////////////////////////////////////
//
// A line is cut at the near and far planes and a little past the picture's
// sides, and one behind the eye, past the far plane or beside the picture
// has no ribbon.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderLinesClip(void)
{
	Ptr<CCamera>		pCamera;
	SRenderLinesView	sView;
	SRenderLine			sLine;
	SFloat32Vec3		sStart;
	SFloat32Vec3		sEnd;

	pCamera = TestLinesCamera(0, 0, 0, 0);
	AssertTrue(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	sLine.fWidth = 1.0f;

	sLine.sStart.Init(0, 0, 50);
	sLine.sEnd.Init(0, 0, -500);
	AssertTrue(sView.Clip(&sStart, &sEnd, &sLine));
	AssertFloat(0.1f, sStart.z, 3);
	AssertFloat(100.0f, sEnd.z, 2);

	sLine.sStart.Init(-1000, 0, -10);
	sLine.sEnd.Init(1000, 0, -10);
	AssertTrue(sView.Clip(&sStart, &sEnd, &sLine));
	AssertFloat(-11.0f, sStart.x, 2);
	AssertFloat(11.0f, sEnd.x, 2);
	AssertFloat(10.0f, sStart.z, 3);

	//All in view, it's as it was.
	sLine.sStart.Init(1, 2, -10);
	sLine.sEnd.Init(-3, 1, -20);
	AssertTrue(sView.Clip(&sStart, &sEnd, &sLine));
	AssertFloat3(SFloat32Vec3(1, 2, 10), &sStart, 4);
	AssertFloat3(SFloat32Vec3(-3, 1, 20), &sEnd, 4);

	sLine.sStart.Init(0, 0, 1);
	sLine.sEnd.Init(5, 5, 20);
	AssertFalse(sView.Clip(&sStart, &sEnd, &sLine));
	sLine.sStart.Init(0, 0, -101);
	sLine.sEnd.Init(5, 5, -200);
	AssertFalse(sView.Clip(&sStart, &sEnd, &sLine));
	sLine.sStart.Init(20, 0, -10);
	sLine.sEnd.Init(30, 0, -10);
	AssertFalse(sView.Clip(&sStart, &sEnd, &sLine));

	//Its ends are out of view on two sides, and it passes the corner between them.
	sLine.sStart.Init(-30, 10, -10);
	sLine.sEnd.Init(-10, 30, -10);
	AssertFalse(sView.Clip(&sStart, &sEnd, &sLine));
}


//////////////////////////////////////////////////////////////////////////
//
// The line nearest a pixel, no further from its edge than allowed: only
// those with a handle, and the one nearest the eye where two cross.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderLinesHit(void)
{
	Ptr<CRenderLines>	pLines;
	Ptr<CCamera>		pCamera;
	SRenderLinesView	sView;
	SRenderLinesHit		sHit;
	SFloat32Vec3		sStart;
	SFloat32Vec3		sEnd;

	pCamera = TestLinesCamera(0, 0, 0, 0);
	AssertTrue(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	pLines = OTMalloc<CRenderLines>(true);

	//Across the middle of the picture at a depth of 8, and a nearer one up it.
	sStart.Init(-4, 0, -8);
	sEnd.Init(4, 0, -8);
	pLines->AddLine(&sStart, &sEnd, 0, 2.0f, 7);
	sStart.Init(0, -4, -4);
	sEnd.Init(0, 4, -4);
	pLines->AddLine(&sStart, &sEnd, 0, 2.0f, 9);

	//One with no handle isn't hit, though the pixel is on it.
	sStart.Init(-4, 1, -4);
	sEnd.Init(4, 1, -4);
	pLines->AddLine(&sStart, &sEnd, 0, 2.0f);

	AssertTrue(pLines->Hit(&sView, 20, 32, 4.0f, &sHit));
	AssertPointer(&pLines, sHit.pcLines);
	AssertInt(7, sHit.iHandle);
	AssertSize(0, sHit.uiLine);
	AssertFloat(0.0f, sHit.fPixels, 3);
	AssertFloat(8.0f, sHit.fDepth, 3);

	AssertTrue(pLines->Hit(&sView, 32, 32, 4.0f, &sHit));
	AssertInt(9, sHit.iHandle);
	AssertFloat(4.0f, sHit.fDepth, 3);

	//This pixel's middle is 5.5 below the line's, whose edge is one from its middle.
	AssertTrue(pLines->Hit(&sView, 20, 37, 4.5f, &sHit));
	AssertInt(7, sHit.iHandle);
	AssertFloat(4.5f, sHit.fPixels, 3);
	sHit.iHandle = 100;
	AssertFalse(pLines->Hit(&sView, 20, 37, 4.4f, &sHit));
	AssertInt(100, sHit.iHandle);
	AssertFalse(pLines->Hit(&sView, 20, 24, 4.0f, &sHit));

	//Past its end, at x 16, it's how far the end is.
	AssertFalse(pLines->Hit(&sView, 10, 32, 4.0f, &sHit));
	AssertTrue(pLines->Hit(&sView, 13, 32, 4.0f, &sHit));
	AssertInt(7, sHit.iHandle);

	//A line that comes from behind the eye is hit where it's in view.
	pLines->Clear();
	sStart.Init(0, -1, 10);
	sEnd.Init(0, -1, -10);
	pLines->AddLine(&sStart, &sEnd, 0, 1.0f, 3);
	AssertTrue(pLines->Hit(&sView, 32, 60, 2.0f, &sHit));
	AssertTrue((sHit.fDepth > 1.0f) && (sHit.fDepth < 1.25f));
	AssertFalse(pLines->Hit(&sView, 32, 20, 2.0f, &sHit));
}


//////////////////////////////////////////////////////////////////////////
//
// An orthographic camera's: as wide in pixels, and as far apart, at any
// depth.  A line is cut at the sides of a box, hit at its depth there, and
// every line of sight goes the same way.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderLinesFlat(void)
{
	Ptr<CRenderLines>	pLines;
	Ptr<CCamera>		pCamera;
	SRenderLinesView	sView;
	SRenderLinesHit		sHit;
	SFloat32Vec3		asCorners[4];
	SFloat32Vec3		sStart;
	SFloat32Vec3		sEnd;
	float32				fX;
	float32				fY;

	pCamera = TestLinesCamera(0, 0, 10, 0);
	pCamera->meCameraType = CAT_Orthonormal;
	pCamera->mfWidth = 16.0f;
	AssertTrue(sView.Init(&pCamera, TEST_LINES_SIZE, TEST_LINES_SIZE));
	AssertFloat(4.0f, sView.fPixels, 4);
	AssertTrue(sView.bFlat);

	pLines = OTMalloc<CRenderLines>(false);
	sStart.Init(-0.5f, -0.25f, 8.0f);
	sEnd.Init(2.0f, 1.5f, -20.0f);
	pLines->AddLine(&sStart, &sEnd, 0, 3.0f, 1);
	pLines->AddPoint(&sEnd, 0, 5.0f);
	AssertTestLinesRibbon(&sView, pLines->GetLine(0), 3.0f);
	AssertTestLinesRibbon(&sView, pLines->GetLine(1), 5.0f);
	AssertTrue(sView.Corners(asCorners, pLines->GetLine(1)));
	AssertFloat(5.0f / 4.0f, asCorners[1].x - asCorners[0].x, 4);  //Five pixels at any depth.

	sView.ToView(&sStart, &sEnd);
	sView.Screen(&fX, &fY, &sStart);
	AssertFloat(40.0f, fX, 3);
	AssertFloat(26.0f, fY, 3);
	sView.Place(&sStart, 40.0f, 26.0f, 30.0f);
	AssertFloat3(SFloat32Vec3(2.0f, 1.5f, -20.0f), &sStart, 4);

	//Halfway between its ends' depths, halfway along it.
	AssertTrue(pLines->Hit(&sView, 34, 29, 2.0f, &sHit));
	AssertTrue((sHit.fDepth > 13.0f) && (sHit.fDepth < 19.0f));

	//Cut a little past the sides, wherever it is.
	pLines->GetLine(0)->sStart.Init(-1000, 0, 5);
	pLines->GetLine(0)->sEnd.Init(1000, 0, 5);
	AssertTrue(sView.Clip(&sStart, &sEnd, pLines->GetLine(0)));
	AssertFloat(-8.8f, sStart.x, 2);
	AssertFloat(8.8f, sEnd.x, 2);
	AssertFloat(5.0f, sEnd.z, 3);

	sView.Ray(40.0f, 26.0f, &sStart, &sEnd);
	AssertFloat3(SFloat32Vec3(2.0f, 1.5f, 10.0f), &sStart, 4);
	AssertFloat3(SFloat32Vec3(0.0f, 0.0f, -1.0f), &sEnd, 5);
	sStart.Init(100.0f, -7.0f, 3.0f);
	sView.ToEye(&sEnd, &sStart);
	AssertFloat3(SFloat32Vec3(0.0f, 0.0f, 1.0f), &sEnd, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// A square of four units facing the camera about the origin.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CScene> TestLinesScene(void)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CInstance>		pInstance;
	Ptr<CConnection>	pConnection;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddCorner(-2, -2, 0);
	pEditor->AddCorner(2, -2, 0);
	pEditor->AddCorner(2, 2, 0);
	pEditor->AddCorner(-2, 2, 0);
	pEditor->AddFace(0, 1, 2);
	pEditor->AddFace(0, 2, 3);

	pConnection = OPMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix.Identity();
	pInstance = OPMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->AddMesh(pEditor)->mapConnections.Add(pConnection);
	pScene = OPMalloc<CScene>();
	pScene->mapInstances.Add(pInstance);
	return pScene;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the pixels of column x are uiColour.
//
//////////////////////////////////////////////////////////////////////////
static int TestLinesInColumn(uint32* puiPixels, int x, uint32 uiColour)
{
	int	y;
	int	iFound;

	iFound = 0;
	for (y = 0; y < TEST_LINES_SIZE; y++)
	{
		iFound += (puiPixels[y * TEST_LINES_SIZE + x] == uiColour) ? 1 : 0;
	}
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A line behind a mesh is hidden by it and one on top isn't; both are
// their own colour, whatever the light, and as wide as they say.  A set
// that's hidden isn't drawn, nor any once the frame is given none.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderLinesDrawn(void)
{
	CRasterRenderFactory	cFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pFrame;
	Ptr<CArrayRenderLines>	pLines;
	Ptr<CRenderLines>		pBehind;
	Ptr<CRenderLines>		pTop;
	Ptr<CScene>				pScene;
	SFloat32Vec3			sStart;
	SFloat32Vec3			sEnd;
	uint32*					puiPixels;

	cFactory.Init(TEST_LINES_SCALE);
	cRasteriser.Init();
	puiPixels = (uint32*)malloc(TEST_LINES_SIZE * TEST_LINES_SIZE * sizeof(uint32));
	cTarget.Init(puiPixels, TEST_LINES_SIZE, TEST_LINES_SIZE, TEST_LINES_SIZE);
	pScene = TestLinesScene();
	pFrame = OTMalloc<CRasterFrame>(OTMalloc<CRenderScene>(pScene, &cFactory, cFactory.CreateRenderer()), TestLinesCamera(0, 0, 10, 0));

	//Both from side to side behind the square, which is 13 pixels about the middle: one above the middle and one below.
	pBehind = OTMalloc<CRenderLines>(false);
	sStart.Init(-500, 1, -5);
	sEnd.Init(500, 1, -5);
	pBehind->AddLine(&sStart, &sEnd, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 2.0f);
	pTop = OTMalloc<CRenderLines>(true);
	sStart.Init(-500, -1, -5);
	sEnd.Init(500, -1, -5);
	pTop->AddLine(&sStart, &sEnd, Set32BitColour((uint8)0, (uint8)255, (uint8)0), 4.0f);
	pLines = OTMalloc<CArrayRenderLines>();
	pLines->Add(pTop);
	pLines->Add(pBehind);
	pFrame->SetLines(pLines);

	cTarget.Clear(TEST_LINES_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertInt(2, TestLinesInColumn(puiPixels, 2, TEST_LINES_RED));
	AssertInt(2, TestLinesInColumn(puiPixels, 63, TEST_LINES_RED));
	AssertInt(0, TestLinesInColumn(puiPixels, 32, TEST_LINES_RED));
	AssertInt(4, TestLinesInColumn(puiPixels, 2, TEST_LINES_GREEN));
	AssertInt(4, TestLinesInColumn(puiPixels, 32, TEST_LINES_GREEN));
	AssertTrue(puiPixels[32 * TEST_LINES_SIZE + 32] != TEST_LINES_BACKGROUND);

	//In front of the square, one that isn't on top is drawn too.
	pBehind->Clear();
	sStart.Init(-3, 0.5f, 2);
	sEnd.Init(3, 0.5f, 2);
	pBehind->AddLine(&sStart, &sEnd, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 1.0f);
	pTop->SetShown(false);
	cTarget.Clear(TEST_LINES_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertTrue(TestLinesInColumn(puiPixels, 32, TEST_LINES_RED) >= 1);
	AssertInt(0, TestLinesInColumn(puiPixels, 2, TEST_LINES_RED));
	AssertInt(0, TestLinesInColumn(puiPixels, 32, TEST_LINES_GREEN));

	//A set taken out of the list, and the list from the frame.
	pTop->SetShown(true);
	pLines->Remove(pBehind);
	cTarget.Clear(TEST_LINES_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertInt(0, TestLinesInColumn(puiPixels, 32, TEST_LINES_RED));
	AssertInt(4, TestLinesInColumn(puiPixels, 32, TEST_LINES_GREEN));
	pFrame->SetLines(NULL);
	cTarget.Clear(TEST_LINES_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertInt(0, TestLinesInColumn(puiPixels, 32, TEST_LINES_GREEN));

	pFrame = NULL;
	cTarget.Kill();
	free(puiPixels);
	cRasteriser.Kill();
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The narrowest line there is has no gap, at any slope.
//
//////////////////////////////////////////////////////////////////////////
static void TestRenderLinesNoGaps(void)
{
	CRasterRenderFactory	cFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pFrame;
	Ptr<CArrayRenderLines>	pLines;
	Ptr<CRenderLines>		pSet;
	SFloat32Vec3			sStart;
	SFloat32Vec3			sEnd;
	uint32*					puiPixels;
	int						iSlope;
	int						iGaps;
	int						x;

	cFactory.Init(TEST_LINES_SCALE);
	cRasteriser.Init();
	puiPixels = (uint32*)malloc(TEST_LINES_SIZE * TEST_LINES_SIZE * sizeof(uint32));
	cTarget.Init(puiPixels, TEST_LINES_SIZE, TEST_LINES_SIZE, TEST_LINES_SIZE);
	pFrame = OTMalloc<CRasterFrame>(OTMalloc<CRenderScene>(OPMalloc<CScene>(), &cFactory, cFactory.CreateRenderer()), TestLinesCamera(0, 0, 0, 0));
	pSet = OTMalloc<CRenderLines>(false);
	pLines = OTMalloc<CArrayRenderLines>();
	pLines->Add(pSet);
	pFrame->SetLines(pLines);

	iGaps = 0;
	for (iSlope = -40; iSlope <= 40; iSlope++)
	{
		pSet->Clear();
		sStart.Init(-20, 0.225f * iSlope, -10);
		sEnd.Init(20, -0.211f * iSlope, -10);
		pSet->AddLine(&sStart, &sEnd, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 1.0f);
		cTarget.Clear(TEST_LINES_BACKGROUND);
		pFrame->Draw(&cRasteriser, &cTarget);
		for (x = 0; x < TEST_LINES_SIZE; x++)
		{
			iGaps += (TestLinesInColumn(puiPixels, x, TEST_LINES_RED) == 0) ? 1 : 0;
		}
	}
	AssertInt(0, iGaps);

	pFrame = NULL;
	cTarget.Kill();
	free(puiPixels);
	cRasteriser.Kill();
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRenderLines(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	TestRenderLinesWidth();
	TestRenderLinesClip();
	TestRenderLinesHit();
	TestRenderLinesFlat();
	TestRenderLinesDrawn();
	TestRenderLinesNoGaps();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();

	TestStatistics();
}

