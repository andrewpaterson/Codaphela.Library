#include <stdlib.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NumberControl.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Instance.h"
#include "SupportLib/Light.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshPlaneEditor.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/Scene.h"
#include "SupportLib/VirtualTexture.h"
#include "RasterLib/RasterTarget.h"
#include "RenderLib/RenderScene.h"
#include "RasterRenderLib/RasterFrame.h"
#include "RasterRenderLib/RasterRenderFactory.h"
#include "TestLib/Assert.h"


#define TEST_VIRTUAL_FRAME_SIZE			240
#define TEST_VIRTUAL_FRAME_BACKGROUND	0xFF101010
#define TEST_VIRTUAL_FRAME_DIRECTORY	"Output" _FS_ "RasterFrameVirtual"


//////////////////////////////////////////////////////////////////////////
//
// A plane 2 by 2 facing the camera, unwrapped at 256 texels a unit (four
// pages and more each way), in an instance of its own; with bBake, baked
// into ordinary images as CMeshBake bakes them.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestVirtualFramePlane(Ptr<CScene> pScene, Ptr<CSolidTexture> pTexture, bool bBake)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CInstance>		pInstance;
	Ptr<CInstanceMesh>	pInstanceMesh;
	Ptr<CConnection>	pConnection;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 2, 0);
	sStart.Init(-1, -1, 0.125f);
	pEditor = OMalloc<CMeshEditor>(OMalloc<CMesh>());
	pEditor->AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 4, 4);
	pEditor->AddModifier<CMeshUnwrap>(256.0f);
	if (bBake)
	{
		pEditor->AddModifier<CMeshBake>(pTexture);
	}

	pConnection = OMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix.Identity();
	pInstanceMesh = OMalloc<CInstanceMesh>(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pInstance = OMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->mapMeshes.Add(pInstanceMesh);
	pScene->mapInstances.Add(pInstance);
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// A camera 1.5 in front, seeing 90 degrees across, and all the light
// there is, so a pixel is its texel.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CScene> TestVirtualFrameScene(Ptr<CSolidTexture> pTexture, bool bVirtual)
{
	Ptr<CScene>				pScene;
	Ptr<CCamera>			pCamera;
	Ptr<CLight>				pLight;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CVirtualTexture>	pVirtual;

	pScene = OMalloc<CScene>();
	pCamera = OMalloc<CCamera>();
	pCamera->meCameraType = CAT_Perspective;
	pCamera->mfFOV = 3.14159265f / 2.0f;
	pCamera->mfNear = 0.1f;
	pCamera->mfFar = 10.0f;
	pCamera->mpConnection = OMalloc<CConnection>();
	Float4x4Translation(&pCamera->mpConnection->msWorldMatrix, 0.0f, 0.0f, 1.5f);
	pCamera->mpConnection->msLocalMatrix = pCamera->mpConnection->msWorldMatrix;
	pScene->mapCameras.Add(pCamera);

	pLight = OMalloc<CLight>();
	pLight->meType = LT_Ambient;
	pLight->mfIntensity = 1.0f;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pScene->mapLights.Add(pLight);

	pEditor = TestVirtualFramePlane(pScene, pTexture, !bVirtual);
	if (bVirtual)
	{
		pVirtual = ONMalloc<CVirtualTexture>("TestFrame/Virtual");
		pVirtual->Add(pEditor, pTexture);
		AssertTrue(pVirtual->Layout());
		pScene->mpVirtualTexture = pVirtual;
	}
	return pScene;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestVirtualFrameDifference(uint32 uiA, uint32 uiB)
{
	int	iWorst;
	int	iDifference;
	int	iShift;

	iWorst = 0;
	for (iShift = 0; iShift < 24; iShift += 8)
	{
		iDifference = abs((int)((uiA >> iShift) & 0xFF) - (int)((uiB >> iShift) & 0xFF));
		iWorst = (iDifference > iWorst) ? iDifference : iWorst;
	}
	return iWorst;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestVirtualFrameCovered(uint32* puiPixels)
{
	int	i;
	int	iCovered;

	iCovered = 0;
	for (i = 0; i < TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE; i++)
	{
		if (puiPixels[i] != TEST_VIRTUAL_FRAME_BACKGROUND)
		{
			iCovered++;
		}
	}
	return iCovered;
}


//////////////////////////////////////////////////////////////////////////
//
// The plane drawn from its virtual texture.  The first frame has only the
// last level's page, and draws every pixel from it: nothing is missing.
// Frame by frame the pages wanted come, until none more are; then it's
// as the same plane baked into ordinary images draws it, within BC7's
// error and the levels' rounding.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterFrameVirtualAsImages(void)
{
	CRasterRenderFactory	cFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pFrame;
	Ptr<CRenderer>			pRenderer;
	Ptr<CSolidChecker>		pChecker;
	Ptr<CScene>				pScene;
	uint32*					puiVirtual;
	uint32*					puiImages;
	size					uiLoaded;
	int						iFrame;
	int						iFirstCovered;
	int						i;
	int64					iTotal;
	int						iBoth;

	puiVirtual = (uint32*)malloc(TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32));
	puiImages = (uint32*)malloc(TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32));
	pChecker = OMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)30, (uint8)60, (uint8)90), Set32BitColour((uint8)230, (uint8)200, (uint8)150));

	cFactory.Init(1000);
	cRasteriser.Init();
	cTarget.Init(puiVirtual, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	pRenderer = cFactory.CreateRenderer();
	pRenderer->SetBumps(REB_None);
	pScene = TestVirtualFrameScene(&pChecker, true);
	pFrame = OMalloc<CRasterFrame>(OMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));

	cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertTrue((pFrame->NumPagesLoaded() >= 2) && (pFrame->NumPagesLoaded() <= 1 + RASTER_FRAME_PAGES_A_FRAME));
	iFirstCovered = TestVirtualFrameCovered(puiVirtual);
	AssertTrue(iFirstCovered > TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE / 4);

	for (iFrame = 0; iFrame < 30; iFrame++)
	{
		uiLoaded = pFrame->NumPagesLoaded();
		cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
		pFrame->Draw(&cRasteriser, &cTarget);
		if (pFrame->NumPagesLoaded() == uiLoaded)
		{
			break;
		}
	}
	AssertTrue(iFrame < 30);
	AssertInt(iFirstCovered, TestVirtualFrameCovered(puiVirtual));
	AssertTrue(pFrame->GetVirtual()->muiNumPages > 4);
	pFrame = NULL;
	cTarget.Kill();

	cTarget.Init(puiImages, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
	pScene = TestVirtualFrameScene(&pChecker, false);
	pFrame = OMalloc<CRasterFrame>(OMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
	pFrame->Draw(&cRasteriser, &cTarget);
	pFrame = NULL;
	cTarget.Kill();

	iTotal = 0;
	iBoth = 0;
	for (i = 0; i < TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE; i++)
	{
		AssertTrue((puiVirtual[i] == TEST_VIRTUAL_FRAME_BACKGROUND) == (puiImages[i] == TEST_VIRTUAL_FRAME_BACKGROUND));
		if (puiVirtual[i] != TEST_VIRTUAL_FRAME_BACKGROUND)
		{
			iTotal += TestVirtualFrameDifference(puiVirtual[i], puiImages[i]);
			iBoth++;
		}
	}
	AssertTrue(iBoth > 0);
	AssertTrue(iTotal < (int64)iBoth * 8);

	pRenderer = NULL;
	pScene = NULL;
	cRasteriser.Kill();
	cFactory.Kill();
	free(puiImages);
	free(puiVirtual);
}


//////////////////////////////////////////////////////////////////////////
//
// A camera moving across the plane with a cache of four pages: the cache
// never holds more, pages are let go and loaded again, and with a database
// a page wanted again is read from it, not baked again.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterFrameVirtualMoving(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CRasterRenderFactory	cFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pFrame;
	Ptr<CScene>				pScene;
	Ptr<CSolidChecker>		pChecker;
	Ptr<CConnection>		pEye;
	Ptr<CRenderer>			pRenderer;
	uint32*					puiPixels;
	int						iStep;
	int						iFrame;
	char					szDirectory[] = TEST_VIRTUAL_FRAME_DIRECTORY;

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.TouchDir(szDirectory));
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.AddConstructor<CVirtualPage>();

	puiPixels = (uint32*)malloc(TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32));
	pChecker = OMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)30, (uint8)60, (uint8)90), Set32BitColour((uint8)230, (uint8)200, (uint8)150));
	pScene = TestVirtualFrameScene(&pChecker, true);
	pScene->mpVirtualTexture->mbStore = true;
	ORoot()->Add(pScene);

	cFactory.Init(1000);
	cRasteriser.Init();
	cTarget.Init(puiPixels, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	pRenderer = cFactory.CreateRenderer();
	pRenderer->SetBumps(REB_None);
	pFrame = OMalloc<CRasterFrame>(OMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
	pFrame->SetVirtualCache(2, 2);
	pEye = pScene->mapCameras.Get(0)->mpConnection;

	//Close in (the rasteriser draws nothing nearer than RASTER_NEAR_DISTANCE, 1.024 units at this scale), across and back,
	//twice.
	for (iStep = 0; iStep < 16; iStep++)
	{
		Float4x4Translation(&pEye->msLocalMatrix, (float32)((iStep % 8) - 4) * 0.25f, 0.0f, 1.2f);
		pEye->msWorldMatrix = pEye->msLocalMatrix;
		for (iFrame = 0; iFrame < 3; iFrame++)
		{
			cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
			pFrame->Draw(&cRasteriser, &cTarget);
			AssertTrue(pFrame->GetVirtual()->muiNumPages <= 4);
		}
	}
	AssertTrue(pFrame->NumPagesLoaded() > 8);
	AssertTrue(pScene->mpVirtualTexture->miPagesBaked < (int32)pFrame->NumPagesLoaded());

	pFrame = NULL;
	pEye = NULL;
	pRenderer = NULL;
	ORoot()->Remove(pScene);
	pScene = NULL;
	pChecker = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cFactory.Kill();
	free(puiPixels);

	ObjectsFlush();
	ObjectsKill();
	pcDatabase->Close();
	SafeKill(pcDatabase);
	SafeKill(pcSequence);
	cFileUtil.RemoveDir(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterFrameVirtual(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();
	TestRasterFrameVirtualAsImages();
	ObjectsKill(false);

	TestRasterFrameVirtualMoving();

	NumberKill();
	DataIOKill();

	TestStatistics();
}

