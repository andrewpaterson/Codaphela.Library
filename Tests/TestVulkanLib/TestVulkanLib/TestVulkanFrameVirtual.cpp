#include <stdlib.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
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
#include "RenderLib/RenderScene.h"
#include "RasterLib/RasterTarget.h"
#include "RasterRenderLib/RasterFrame.h"
#include "RasterRenderLib/RasterRenderFactory.h"
#include "VulkanLib/VulkanFrame.h"
#include "VulkanLib/VulkanRenderFactory.h"
#include "TestLib/Assert.h"


#define TEST_VULKAN_VIRTUAL_SIZE		240
#define TEST_VULKAN_VIRTUAL_BACKGROUND	0xFF101010
#define TEST_VULKAN_VIRTUAL_SCALE		1000
#define TEST_VULKAN_VIRTUAL_FRAMES		30
#define TEST_VULKAN_VIRTUAL_PAGES_A_FRAME	2  //So the pages come over several frames.
#define TEST_VULKAN_VIRTUAL_DIRECTORY	"Output" _FS_ "VulkanFrameVirtual"


//////////////////////////////////////////////////////////////////////////
//
// The plane of TestRasterFrameVirtual: 2 by 2 facing the camera,
// unwrapped at 256 texels a unit (four pages and more each way), in its
// own instance and the scene's virtual texture.  A camera 1.5 in front,
// seeing 90 degrees across, past the rasteriser's near limit (1.024 at
// scale 1000).  With bLit a light far away over the camera's shoulder and
// a little ambient, else all the light there is, so a pixel is its texel.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CScene> TestVulkanVirtualScene(Ptr<CSolidTexture> pTexture, bool bLit)
{
	Ptr<CScene>				pScene;
	Ptr<CCamera>			pCamera;
	Ptr<CLight>				pLight;
	Ptr<CMeshEditor>		pEditor;
	Ptr<CInstance>			pInstance;
	Ptr<CInstanceMesh>		pInstanceMesh;
	Ptr<CConnection>		pConnection;
	Ptr<CVirtualTexture>	pVirtual;
	SFloat32Vec3			sX;
	SFloat32Vec3			sY;
	SFloat32Vec3			sStart;
	SFloat4x4				sTurn;

	pScene = OPMalloc<CScene>();
	pCamera = OPMalloc<CCamera>();
	pCamera->meCameraType = CAT_Perspective;
	pCamera->mfFOV = 3.14159265f / 2.0f;
	pCamera->mfNear = 0.1f;
	pCamera->mfFar = 10.0f;
	pCamera->mpConnection = OPMalloc<CConnection>();
	Float4x4Translation(&pCamera->mpConnection->msWorldMatrix, 0.0f, 0.0f, 1.5f);
	pCamera->mpConnection->msLocalMatrix = pCamera->mpConnection->msWorldMatrix;
	pScene->mapCameras.Add(pCamera);

	pLight = OPMalloc<CLight>();
	pLight->meType = LT_Ambient;
	pLight->mfIntensity = bLit ? 0.25f : 1.0f;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pScene->mapLights.Add(pLight);
	if (bLit)
	{
		pLight = OPMalloc<CLight>();
		pLight->meType = LT_Directional;
		pLight->mfIntensity = 0.75f;
		pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
		pLight->mpConnection = OPMalloc<CConnection>();
		Float4x4RotationX(&sTurn, -0.5f);
		pLight->mpConnection->msWorldMatrix = sTurn;
		pLight->mpConnection->msLocalMatrix = sTurn;
		pScene->mapLights.Add(pLight);
	}

	sX.Init(2, 0, 0);
	sY.Init(0, 2, 0);
	sStart.Init(-1, -1, 0.125f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 4, 4);
	pEditor->AddModifier<CMeshUnwrap>(256.0f);
	pConnection = OPMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix.Identity();
	pInstanceMesh = OPMalloc<CInstanceMesh>(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pInstance = OPMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->mapMeshes.Add(pInstanceMesh);
	pScene->mapInstances.Add(pInstance);

	pVirtual = OPNMalloc<CVirtualTexture>("TestVulkanFrame/Virtual");
	pVirtual->Add(pEditor, pTexture);
	AssertTrue(pVirtual->Layout());
	pScene->mpVirtualTexture = pVirtual;
	return pScene;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidChecker> TestVulkanVirtualChecker(void)
{
	return OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)30, (uint8)60, (uint8)90), Set32BitColour((uint8)230, (uint8)200, (uint8)150));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanVirtualDifference(uint32 uiA, uint32 uiB)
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
static bool TestVulkanVirtualDrawn(uint32 uiPixel)
{
	return (uiPixel & 0xFFFFFF) != (TEST_VULKAN_VIRTUAL_BACKGROUND & 0xFFFFFF);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanVirtualCovered(uint32* puiPixels)
{
	int	i;
	int	iCovered;

	iCovered = 0;
	for (i = 0; i < TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE; i++)
	{
		if (TestVulkanVirtualDrawn(puiPixels[i]))
		{
			iCovered++;
		}
	}
	return iCovered;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the two caches hold the same pages, of every level.
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanVirtualPagesDiffer(CRasterVirtual* pcRaster, CVulkanVirtual* pcVulkan)
{
	int32	iLevel;
	int32	iX;
	int32	iY;
	int		iDiffer;

	AssertInt(pcRaster->miPages, pcVulkan->GetPages());
	AssertInt(pcRaster->miLevels, pcVulkan->NumLevels());
	iDiffer = 0;
	for (iLevel = 0; iLevel < pcRaster->miLevels; iLevel++)
	{
		for (iY = 0; iY < pcRaster->NumPages(iLevel); iY++)
		{
			for (iX = 0; iX < pcRaster->NumPages(iLevel); iX++)
			{
				if (pcRaster->HasPage(iLevel, iX, iY) != pcVulkan->HasPage(iLevel, iX, iY))
				{
					iDiffer++;
				}
			}
		}
	}
	return iDiffer;
}


//////////////////////////////////////////////////////////////////////////
//
// The plane drawn from its virtual texture by the rasteriser and by
// Vulkan, two pages loaded a frame, frame after frame until no more come.
// The first frame has only the last level's page and draws every pixel
// the last does: nothing is missing.  After every frame both caches hold
// the same pages, the shader's feedback having found what the
// rasteriser's did, in the same order; and the last frames are alike, as the
// rasteriser's and Vulkan's frames of ordinary textures are (the
// rasteriser blending texels as Vulkan does: its nearest texel makes a
// mean difference of about 6 at the checker's edges).  The pixels
// of Vulkan's last frame go in puiVulkan.
//
//////////////////////////////////////////////////////////////////////////
static void TestVulkanFrameVirtualLikeRaster(CVulkanRenderFactory* pcFactory, bool bDecoded, bool bLit, uint32* puiVulkan)
{
	CRasterRenderFactory	cRasterFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pRasterFrame;
	Ptr<CVulkanFrame>		pVulkanFrame;
	Ptr<CRenderer>			pRasterRenderer;
	Ptr<CRenderer>			pVulkanRenderer;
	Ptr<CSolidChecker>		pChecker;
	Ptr<CScene>				pScene;
	ERenderBumps			eBumps;
	uint32*					puiRaster;
	size					uiLoaded;
	int						iFrame;
	int						iFirstCovered;
	int						i;
	float64					fTotal;
	int						iBoth;
	int						iDisagree;

	puiRaster = (uint32*)malloc(TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE * sizeof(uint32));
	pChecker = TestVulkanVirtualChecker();
	pScene = TestVulkanVirtualScene(&pChecker, bLit);
	eBumps = bLit ? REB_FarLights : REB_None;

	cRasterFactory.Init(TEST_VULKAN_VIRTUAL_SCALE);
	cRasteriser.Init();
	cRasteriser.SetFilter(RF_Bilinear);
	cTarget.Init(puiRaster, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE);
	pRasterRenderer = cRasterFactory.CreateRenderer(LT_Persistent);
	pRasterRenderer->SetBumps(eBumps);
	pRasterFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cRasterFactory, pRasterRenderer), pScene->mapCameras.Get(0));
	pRasterFrame->SetVirtualCache(RASTER_FRAME_VIRTUAL_SLOTS, TEST_VULKAN_VIRTUAL_PAGES_A_FRAME);

	pVulkanRenderer = pcFactory->CreateRenderer(LT_Persistent);
	pVulkanRenderer->SetBumps(eBumps);
	pVulkanFrame = OPMalloc<CVulkanFrame>(OPMalloc<CRenderScene>(pScene, pcFactory, pVulkanRenderer), pScene->mapCameras.Get(0));
	pVulkanFrame->SetVirtualCache(VULKAN_FRAME_VIRTUAL_SLOTS, TEST_VULKAN_VIRTUAL_PAGES_A_FRAME, bDecoded);

	iFirstCovered = 0;
	for (iFrame = 0; iFrame < TEST_VULKAN_VIRTUAL_FRAMES; iFrame++)
	{
		uiLoaded = pVulkanFrame->NumPagesLoaded();
		cTarget.Clear(TEST_VULKAN_VIRTUAL_BACKGROUND);
		pRasterFrame->Draw(&cRasteriser, &cTarget);
		AssertTrue(pVulkanFrame->Draw(puiVulkan, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_BACKGROUND));
		AssertSize(pRasterFrame->NumPagesLoaded(), pVulkanFrame->NumPagesLoaded());
		AssertInt(0, TestVulkanVirtualPagesDiffer(pRasterFrame->GetVirtual(), &pVulkanFrame->GetVirtual()));
		if (iFrame == 0)
		{
			AssertBool(!bDecoded && ((CVulkanRenderer*)&pVulkanRenderer)->HasBC7(), pVulkanFrame->GetVirtual()->IsBC7());
			AssertSize(1 + TEST_VULKAN_VIRTUAL_PAGES_A_FRAME, pVulkanFrame->NumPagesLoaded());
			iFirstCovered = TestVulkanVirtualCovered(puiVulkan);
			AssertTrue(iFirstCovered > TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE / 4);
		}
		else if (pVulkanFrame->NumPagesLoaded() == uiLoaded)
		{
			break;
		}
	}
	AssertTrue((iFrame > 1) && (iFrame < TEST_VULKAN_VIRTUAL_FRAMES));
	AssertInt(iFirstCovered, TestVulkanVirtualCovered(puiVulkan));
	AssertTrue(pVulkanFrame->GetVirtual()->NumPagesCached() > 4);

	fTotal = 0.0;
	iBoth = 0;
	iDisagree = 0;
	for (i = 0; i < TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE; i++)
	{
		if (TestVulkanVirtualDrawn(puiRaster[i]) != TestVulkanVirtualDrawn(puiVulkan[i]))
		{
			iDisagree++;
		}
		else if (TestVulkanVirtualDrawn(puiRaster[i]))
		{
			fTotal += TestVulkanVirtualDifference(puiRaster[i], puiVulkan[i]);
			iBoth++;
		}
	}
	AssertTrue(iBoth > TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE / 4);
	AssertTrue(iDisagree * 50 < iBoth);
	AssertTrue(fTotal / iBoth < 4.0);

	pVulkanFrame = NULL;
	pRasterFrame = NULL;
	pVulkanRenderer = NULL;
	pRasterRenderer = NULL;
	pScene = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cRasterFactory.Kill();
	free(puiRaster);
}


//////////////////////////////////////////////////////////////////////////
//
// Pages copied in as BC7 blocks, sampled by the GPU, draw what the same
// pages decoded here (CVirtualPage::GetTexels) do: BC7 decodes exactly,
// so the two decoders agree.  Unlit, and lit with the normals.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameVirtualBC7(CVulkanRenderFactory* pcFactory, bool bLit)
{
	uint32*	puiBC7;
	uint32*	puiDecoded;
	int		i;
	int		iWorst;

	puiBC7 = (uint32*)malloc(TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE * sizeof(uint32));
	puiDecoded = (uint32*)malloc(TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE * sizeof(uint32));
	TestVulkanFrameVirtualLikeRaster(pcFactory, false, bLit, puiBC7);
	TestVulkanFrameVirtualLikeRaster(pcFactory, true, bLit, puiDecoded);
	iWorst = 0;
	for (i = 0; i < TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE; i++)
	{
		AssertBool(TestVulkanVirtualDrawn(puiBC7[i]), TestVulkanVirtualDrawn(puiDecoded[i]));
		if (TestVulkanVirtualDifference(puiBC7[i], puiDecoded[i]) > iWorst)
		{
			iWorst = TestVulkanVirtualDifference(puiBC7[i], puiDecoded[i]);
		}
	}
	AssertTrue(iWorst <= 1);
	free(puiDecoded);
	free(puiBC7);
}


//////////////////////////////////////////////////////////////////////////
//
// A camera moving across the plane close in with a cache of nine pages,
// then still with a cache of four, too small for the view, as
// TestRasterFrameVirtualMoving's, drawn by both: Vulkan's cache never holds
// more, pages are let go and loaded again, a page wanted again is read
// from the database, not baked again, the small cache loads nothing more
// once it's full (unwrapping.md, decision 18), and after every frame both
// caches hold the same pages.  At 0.7 units both draw from level 0 (each
// changes from level 1 at 0.7875 units, since RasterLog2 is exact enough;
// before, the rasteriser did at 0.8075).
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameVirtualMoving(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CVulkanRenderFactory	cFactory;
	CRasterRenderFactory	cRasterFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CVulkanFrame>		pFrame;
	Ptr<CRasterFrame>		pRasterFrame;
	Ptr<CScene>				pScene;
	Ptr<CSolidChecker>		pChecker;
	Ptr<CConnection>		pEye;
	Ptr<CRenderer>			pRenderer;
	Ptr<CRenderer>			pRasterRenderer;
	uint32*					puiPixels;
	uint32*					puiRaster;
	int						iStep;
	int						iFrame;
	size					uiLoaded;
	char					szDirectory[] = TEST_VULKAN_VIRTUAL_DIRECTORY;

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.TouchDir(szDirectory));
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.AddConstructor<CVirtualPage>();

	puiPixels = (uint32*)malloc(TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE * sizeof(uint32));
	puiRaster = (uint32*)malloc(TEST_VULKAN_VIRTUAL_SIZE * TEST_VULKAN_VIRTUAL_SIZE * sizeof(uint32));
	pChecker = TestVulkanVirtualChecker();
	pScene = TestVulkanVirtualScene(&pChecker, false);
	pScene->mpVirtualTexture->mbStore = true;
	ORoot()->Add(pScene);

	cFactory.Init();
	pRenderer = cFactory.CreateRenderer(LT_Persistent);
	pRenderer->SetBumps(REB_None);
	pFrame = OPMalloc<CVulkanFrame>(OPMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
	pFrame->SetVirtualCache(3, 2);

	cRasterFactory.Init(TEST_VULKAN_VIRTUAL_SCALE);
	cRasteriser.Init();
	cTarget.Init(puiRaster, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE);
	pRasterRenderer = cRasterFactory.CreateRenderer(LT_Persistent);
	pRasterRenderer->SetBumps(REB_None);
	pRasterFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cRasterFactory, pRasterRenderer), pScene->mapCameras.Get(0));
	pRasterFrame->SetVirtualCache(3, 2);
	pEye = pScene->mapCameras.Get(0)->mpConnection;

	//Close in, across and back, twice.
	for (iStep = 0; iStep < 16; iStep++)
	{
		Float4x4Translation(&pEye->msLocalMatrix, (float32)((iStep % 8) - 4) * 0.25f, 0.0f, 0.7f);
		pEye->msWorldMatrix = pEye->msLocalMatrix;
		for (iFrame = 0; iFrame < 3; iFrame++)
		{
			AssertTrue(pFrame->Draw(puiPixels, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_BACKGROUND));
			AssertTrue(pFrame->GetVirtual()->NumPagesCached() <= 9);
			cTarget.Clear(TEST_VULKAN_VIRTUAL_BACKGROUND);
			pRasterFrame->Draw(&cRasteriser, &cTarget);
			AssertInt(0, TestVulkanVirtualPagesDiffer(pRasterFrame->GetVirtual(), &pFrame->GetVirtual()));
		}
	}
	AssertTrue(pFrame->NumPagesLoaded() > 9);
	AssertSize(pRasterFrame->NumPagesLoaded(), pFrame->NumPagesLoaded());
	AssertTrue(pScene->mpVirtualTexture->miPagesBaked < (int32)pFrame->NumPagesLoaded());

	//Still, with a cache too small for the view.
	pFrame->SetVirtualCache(2, 2);
	pRasterFrame->SetVirtualCache(2, 2);
	Float4x4Translation(&pEye->msLocalMatrix, 0.0f, 0.0f, 1.2f);
	pEye->msWorldMatrix = pEye->msLocalMatrix;
	uiLoaded = 0;
	for (iFrame = 0; iFrame < 8; iFrame++)
	{
		AssertTrue(pFrame->Draw(puiPixels, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_SIZE, TEST_VULKAN_VIRTUAL_BACKGROUND));
		cTarget.Clear(TEST_VULKAN_VIRTUAL_BACKGROUND);
		pRasterFrame->Draw(&cRasteriser, &cTarget);
		AssertInt(0, TestVulkanVirtualPagesDiffer(pRasterFrame->GetVirtual(), &pFrame->GetVirtual()));
		if (iFrame == 2)
		{
			uiLoaded = pFrame->NumPagesLoaded();
		}
	}
	AssertSize(4, pFrame->GetVirtual()->NumPagesCached());
	AssertSize(uiLoaded, pFrame->NumPagesLoaded());
	AssertSize(pRasterFrame->NumPagesLoaded(), pFrame->NumPagesLoaded());

	pRasterFrame = NULL;
	pFrame = NULL;
	pEye = NULL;
	pRasterRenderer = NULL;
	pRenderer = NULL;
	ORoot()->Remove(pScene);
	pScene = NULL;
	pChecker = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cRasterFactory.Kill();
	cFactory.Kill();
	free(puiRaster);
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
// What's here needs a device that has Vulkan 1.3.  With none it's said,
// and there's nothing to test.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameVirtual(void)
{
	CVulkanRenderFactory	cFactory;
	Ptr<CVulkanRenderer>	pRenderer;
	bool					bReady;

	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	cFactory.Init();
	pRenderer = cFactory.CreateRenderer(LT_Persistent);
	bReady = pRenderer->IsReady();
	if (!bReady)
	{
		gcLogger.Info("TestVulkanFrameVirtual: there's no device with Vulkan 1.3, so nothing is tested.");
	}
	else
	{
		gcLogger.Info2("TestVulkanFrameVirtual: ", pRenderer->GetDeviceName(), pRenderer->HasBC7() ? " samples BC7: pages are copied in as their blocks." : " doesn't sample BC7: pages are copied in decoded.", NULL);
		pRenderer = NULL;
		TestVulkanFrameVirtualBC7(&cFactory, false);
		ObjectsFlush();
		TestVulkanFrameVirtualBC7(&cFactory, true);
	}
	pRenderer = NULL;
	cFactory.Kill();
	ObjectsKill(false);

	if (bReady)
	{
		TestVulkanFrameVirtualMoving();
	}

	NumberKill();
	DataIOKill();

	TestStatistics();
}

