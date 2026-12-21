#include <stdlib.h>
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NumberControl.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/Jobs.h"
#include "BaseLib/NativeThread.h"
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
#define TEST_VIRTUAL_FRAME_JOBS			512


//Jobs held until Release runs them, on the caller's thread: a bake that hasn't finished yet, for as long as a test likes.
class CTestVirtualGateJobs : public CJobs
{
public:
	JobFunction	mafJobs[TEST_VIRTUAL_FRAME_JOBS];
	void*		mapvData[TEST_VIRTUAL_FRAME_JOBS];
	int			miNumJobs;

	void	Init(void) { miNumJobs = 0; }
	void	Run(JobFunction fJob, void* pvData) override { mafJobs[miNumJobs] = fJob; mapvData[miNumJobs] = pvData; miNumJobs++; }
	void	Release(void)
	{
		int	i;

		for (i = 0; i < miNumJobs; i++)
		{
			mafJobs[i](mapvData[i]);
		}
		miNumJobs = 0;
	}
	void	Wait(void) override { Release(); }
	int		NumThreads(void) override { return 4; }
};


//Each job on a thread of its own, at once.
class CTestVirtualThreadJobs;
struct STestVirtualThreadJob
{
	JobFunction		fJob;
	void*			pvData;
	CNativeThread	cThread;
};
static void TestVirtualThreadJobRun(void* pvJob)
{
	STestVirtualThreadJob*	psJob;

	psJob = (STestVirtualThreadJob*)pvJob;
	psJob->fJob(psJob->pvData);
}
class CTestVirtualThreadJobs : public CJobs
{
public:
	STestVirtualThreadJob	masJobs[TEST_VIRTUAL_FRAME_JOBS];
	int						miNumJobs;

	void	Init(void) { miNumJobs = 0; }
	void	Run(JobFunction fJob, void* pvData) override
	{
		STestVirtualThreadJob*	psJob;

		psJob = &masJobs[miNumJobs];
		miNumJobs++;
		psJob->fJob = fJob;
		psJob->pvData = pvData;
		psJob->cThread.Init();
		psJob->cThread.Start(TestVirtualThreadJobRun, psJob);
	}
	void	Wait(void) override
	{
		int	i;

		for (i = 0; i < miNumJobs; i++)
		{
			masJobs[i].cThread.Join();
			masJobs[i].cThread.Kill();
		}
		miNumJobs = 0;
	}
	int		NumThreads(void) override { return 4; }
};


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
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshPlaneEditor>(&sX, &sY, &sStart, 4, 4);
	pEditor->AddModifier<CMeshUnwrap>(256.0f);
	if (bBake)
	{
		pEditor->AddModifier<CMeshBake>(pTexture);
	}

	pConnection = OPMalloc<CConnection>();
	pConnection->msWorldMatrix.Identity();
	pConnection->msLocalMatrix.Identity();
	pInstanceMesh = OPMalloc<CInstanceMesh>(pEditor);
	pInstanceMesh->mapConnections.Add(pConnection);
	pInstance = OPMalloc<CInstance>();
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
	pLight->mfIntensity = 1.0f;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pScene->mapLights.Add(pLight);

	pEditor = TestVirtualFramePlane(pScene, pTexture, !bVirtual);
	if (bVirtual)
	{
		pVirtual = OPNMalloc<CVirtualTexture>("TestFrame/Virtual");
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
	pChecker = OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)30, (uint8)60, (uint8)90), Set32BitColour((uint8)230, (uint8)200, (uint8)150));

	cFactory.Init(1000);
	cRasteriser.Init();
	cTarget.Init(puiVirtual, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	pRenderer = cFactory.CreateRenderer(LT_Persistent);
	pRenderer->SetBumps(REB_None);
	pScene = TestVirtualFrameScene(&pChecker, true);
	pFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));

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
	pFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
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
// A camera moving across the plane close in (0.7 units, drawn from level
// 0) with a cache of nine pages: the cache never holds more, pages are let
// go and loaded again, and with a database a page wanted again is read
// from it, not baked again.  Then a cache of four, too small for the view,
// keeps what it has once it's full rather than loading pages over pages
// it's drawing (unwrapping.md, decision 18): a frame after, nothing more is
// loaded, however long the camera stays.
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
	size					uiLoaded;
	char					szDirectory[] = TEST_VIRTUAL_FRAME_DIRECTORY;

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.TouchDir(szDirectory));
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.AddConstructor<CVirtualPage>();

	puiPixels = (uint32*)malloc(TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32));
	pChecker = OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)30, (uint8)60, (uint8)90), Set32BitColour((uint8)230, (uint8)200, (uint8)150));
	pScene = TestVirtualFrameScene(&pChecker, true);
	pScene->mpVirtualTexture->mbStore = true;
	ORoot()->Add(pScene);

	cFactory.Init(1000);
	cRasteriser.Init();
	cTarget.Init(puiPixels, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	pRenderer = cFactory.CreateRenderer(LT_Persistent);
	pRenderer->SetBumps(REB_None);
	pFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
	pFrame->SetVirtualCache(3, 2);
	pEye = pScene->mapCameras.Get(0)->mpConnection;

	//Close in, across and back, twice.
	for (iStep = 0; iStep < 16; iStep++)
	{
		Float4x4Translation(&pEye->msLocalMatrix, (float32)((iStep % 8) - 4) * 0.25f, 0.0f, 0.7f);
		pEye->msWorldMatrix = pEye->msLocalMatrix;
		for (iFrame = 0; iFrame < 3; iFrame++)
		{
			cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
			pFrame->Draw(&cRasteriser, &cTarget);
			AssertTrue(pFrame->GetVirtual()->muiNumPages <= 9);
		}
	}
	AssertTrue(pFrame->NumPagesLoaded() > 9);
	AssertTrue(pScene->mpVirtualTexture->miPagesBaked < (int32)pFrame->NumPagesLoaded());

	//Still, with a cache too small for the view.
	pFrame->SetVirtualCache(2, 2);
	Float4x4Translation(&pEye->msLocalMatrix, 0.0f, 0.0f, 1.2f);
	pEye->msWorldMatrix = pEye->msLocalMatrix;
	uiLoaded = 0;
	for (iFrame = 0; iFrame < 8; iFrame++)
	{
		cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
		pFrame->Draw(&cRasteriser, &cTarget);
		if (iFrame == 2)
		{
			uiLoaded = pFrame->NumPagesLoaded();
		}
	}
	AssertSize(4, pFrame->GetVirtual()->muiNumPages);
	AssertSize(uiLoaded, pFrame->NumPagesLoaded());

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
// The plane drawn frame by frame until no more pages come (and, with jobs,
// none are asked for), *piFrames the frames it took.
//
//////////////////////////////////////////////////////////////////////////
static void TestVirtualFrameUntilDone(Ptr<CScene> pScene, uint32* puiPixels, CTestVirtualGateJobs* pcGate, int* piFrames)
{
	CRasterRenderFactory	cFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pFrame;
	Ptr<CRenderer>			pRenderer;
	size					uiLoaded;
	int						iFrame;
	int						iQuiet;

	cFactory.Init(1000);
	cRasteriser.Init();
	cTarget.Init(puiPixels, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	pRenderer = cFactory.CreateRenderer(LT_Persistent);
	pRenderer->SetBumps(REB_None);
	pFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
	iQuiet = 0;
	for (iFrame = 0; (iFrame < 2000) && (iQuiet < 3); iFrame++)
	{
		uiLoaded = pFrame->NumPagesLoaded();
		cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
		pFrame->Draw(&cRasteriser, &cTarget);
		if (pcGate)
		{
			pcGate->Release();
		}
		else if (pScene->mpVirtualTexture->NumRequests() > 0)
		{
			ThreadSleep(1);
		}
		iQuiet = ((pFrame->NumPagesLoaded() == uiLoaded) && (pScene->mpVirtualTexture->NumRequests() == 0)) ? iQuiet + 1 : 0;
	}
	*piFrames = iFrame;
	pFrame = NULL;
	pRenderer = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Baking in the background.  With jobs held back, a frame asks for the
// pages it wants and doesn't wait: it's drawn from the last level, asking
// for each page once; once the jobs have run, the next frame puts their
// pages in the cache.  Baked by jobs held back or on threads of their own,
// the frame it ends at is the same, byte for byte, as baking at once.  A
// mesh changed while its pages bake stops them and waits for them, and
// they're asked for again.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterFrameVirtualBackground(void)
{
	CRasterRenderFactory	cFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	CTestVirtualGateJobs	cGate;
	CTestVirtualThreadJobs	cThreads;
	Ptr<CRasterFrame>		pFrame;
	Ptr<CRenderer>			pRenderer;
	Ptr<CSolidChecker>		pChecker;
	Ptr<CScene>				pScene;
	Ptr<CMeshEditor>		pEditor;
	uint32*					puiAtOnce;
	uint32*					puiPixels;
	size					uiRequests;
	int						iFrames;
	bool					bSame;

	puiAtOnce = (uint32*)malloc(TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32));
	puiPixels = (uint32*)malloc(TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32));
	pChecker = OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)30, (uint8)60, (uint8)90), Set32BitColour((uint8)230, (uint8)200, (uint8)150));
	TestVirtualFrameUntilDone(TestVirtualFrameScene(&pChecker, true), puiAtOnce, NULL, &iFrames);

	//Held back: asked for, not waited for, put in the cache after.
	cGate.Init();
	pScene = TestVirtualFrameScene(&pChecker, true);
	pScene->mpVirtualTexture->SetJobs(&cGate);
	cFactory.Init(1000);
	cRasteriser.Init();
	cTarget.Init(puiPixels, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE, TEST_VIRTUAL_FRAME_SIZE);
	pRenderer = cFactory.CreateRenderer(LT_Persistent);
	pRenderer->SetBumps(REB_None);
	pFrame = OPMalloc<CRasterFrame>(OPMalloc<CRenderScene>(pScene, &cFactory, pRenderer), pScene->mapCameras.Get(0));
	cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertSize(1, pFrame->NumPagesLoaded());
	uiRequests = pScene->mpVirtualTexture->NumRequests();
	AssertTrue(uiRequests > 0);
	AssertInt((int)uiRequests, cGate.miNumJobs);
	cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertSize(1, pFrame->NumPagesLoaded());
	AssertSize(uiRequests, pScene->mpVirtualTexture->NumRequests());
	cGate.Release();
	cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	AssertSize(1 + uiRequests, pFrame->NumPagesLoaded());

	//Changed while baking: stopped, waited for and asked for again.
	cTarget.Clear(TEST_VIRTUAL_FRAME_BACKGROUND);
	pFrame->Draw(&cRasteriser, &cTarget);
	if (pScene->mpVirtualTexture->NumRequests() > 0)
	{
		pEditor = pScene->mpVirtualTexture->mapEditors.Get(0);
		pEditor->ClearOutput();
		AssertTrue(pScene->mpVirtualTexture->SetMesh(0, pEditor->GetOutput()));
		AssertSize(0, pScene->mpVirtualTexture->NumRequests());
		AssertInt(0, cGate.miNumJobs);
		pEditor = NULL;
	}
	pFrame = NULL;
	pRenderer = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cFactory.Kill();

	TestVirtualFrameUntilDone(pScene, puiPixels, &cGate, &iFrames);
	bSame = memcmp(puiAtOnce, puiPixels, TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32)) == 0;
	AssertTrue(bSame);
	pScene->mpVirtualTexture->SetJobs(NULL);
	pScene = NULL;

	//On threads of their own.
	cThreads.Init();
	pScene = TestVirtualFrameScene(&pChecker, true);
	pScene->mpVirtualTexture->SetJobs(&cThreads);
	TestVirtualFrameUntilDone(pScene, puiPixels, NULL, &iFrames);
	AssertTrue(iFrames < 2000);
	bSame = memcmp(puiAtOnce, puiPixels, TEST_VIRTUAL_FRAME_SIZE * TEST_VIRTUAL_FRAME_SIZE * sizeof(uint32)) == 0;
	AssertTrue(bSame);
	pScene->mpVirtualTexture->SetJobs(NULL);
	cThreads.Wait();
	pScene = NULL;

	pChecker = NULL;
	free(puiPixels);
	free(puiAtOnce);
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
	ObjectsFlush();
	TestRasterFrameVirtualBackground();
	ObjectsKill(false);

	TestRasterFrameVirtualMoving();

	NumberKill();
	DataIOKill();

	TestStatistics();
}

