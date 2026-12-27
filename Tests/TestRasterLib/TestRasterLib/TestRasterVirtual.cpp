#include <stdlib.h>
#include <string.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "RasterLib/Rasteriser.h"
#include "RasterLib/RasterVirtual.h"
#include "TestLib/Assert.h"
#include "TestLib/FailingAllocator.h"


#define TEST_VIRTUAL_RED	0xFFFF0000
#define TEST_VIRTUAL_GREEN	0xFF00FF00
#define TEST_VIRTUAL_BLUE	0xFF0000FF
#define TEST_VIRTUAL_GREY	0xFF808080


//Jobs run last first, when asked to wait, to show that nothing depends on the order they run in.
class CTestVirtualJobs : public CJobs
{
public:
	JobFunction	mafJobs[1024];
	void*		mapvData[1024];
	int			miNumJobs;

	void	Init(void) { miNumJobs = 0; }
	void	Run(JobFunction fJob, void* pvData) override { mafJobs[miNumJobs] = fJob; mapvData[miNumJobs] = pvData; miNumJobs++; }
	void	Wait(void) override
	{
		while (miNumJobs > 0)
		{
			miNumJobs--;
			mafJobs[miNumJobs](mapvData[miNumJobs]);
		}
	}
	int		NumThreads(void) override { return 8; }
};


//////////////////////////////////////////////////////////////////////////
//
// A page all one colour, its normals all along z.
//
//////////////////////////////////////////////////////////////////////////
static void TestVirtualAddPage(CRasterVirtual* pcVirtual, int32 iLevel, int32 iX, int32 iY, uint32 uiColour)
{
	uint32	auiColours[RASTER_VIRTUAL_PAGE * RASTER_VIRTUAL_PAGE];
	uint32	auiNormals[RASTER_VIRTUAL_PAGE * RASTER_VIRTUAL_PAGE];
	int		i;

	for (i = 0; i < RASTER_VIRTUAL_PAGE * RASTER_VIRTUAL_PAGE; i++)
	{
		auiColours[i] = uiColour;
		auiNormals[i] = 0xFF8080FF;
	}
	AssertTrue(pcVirtual->AddPage(iLevel, iX, iY, auiColours, auiNormals) >= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A page the cache has no slot for: AddPage refuses it and changes nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestVirtualRefused(CRasterVirtual* pcVirtual, int32 iLevel, int32 iX, int32 iY)
{
	uint32	auiColours[RASTER_VIRTUAL_PAGE * RASTER_VIRTUAL_PAGE];
	size	uiPages;

	memset(auiColours, 0, sizeof(auiColours));
	uiPages = pcVirtual->muiNumPages;
	AssertInt(-1, pcVirtual->AddPage(iLevel, iX, iY, auiColours, NULL));
	AssertSize(uiPages, pcVirtual->muiNumPages);
}


//////////////////////////////////////////////////////////////////////////
//
// The UV of the middle of a page at a level.
//
//////////////////////////////////////////////////////////////////////////
static int64 TestVirtualMiddle(CRasterVirtual* pcVirtual, int32 iLevel, int32 iPage)
{
	return (((int64)iPage * 2 + 1) * RASTER_UV_ONE) / ((int64)pcVirtual->NumPages(iLevel) * 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Four pages a side, so three levels, in a cache of four slots.  A sample
// is from its own level's page if the cache has it, else the nearest
// coarser one's, and notes the page it wanted.  The pages wanted and not
// there come out coarsest first; a page added to a full cache goes where
// the page used least lately was, never the last level's, nor one used
// this frame.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterVirtualCache(void)
{
	CRasterVirtual	cVirtual;
	CArrayInt		aiWanted;
	uint32*			apuiWanted[1];
	uint32*			puiWanted;

	cVirtual.Init(4, 2);
	AssertInt(3, cVirtual.miLevels);
	AssertInt(4 * RASTER_VIRTUAL_USED, cVirtual.GetSize());
	AssertInt(1, cVirtual.NumPages(2));
	puiWanted = (uint32*)calloc(cVirtual.NumWantedWords(), sizeof(uint32));
	apuiWanted[0] = puiWanted;

	AssertTrue(cVirtual.Sample(0, 0, 0, RF_Nearest, false, NULL) == 0xFFFFFFFF);
	TestVirtualAddPage(&cVirtual, 2, 0, 0, TEST_VIRTUAL_RED);
	TestVirtualAddPage(&cVirtual, 1, 1, 0, TEST_VIRTUAL_GREEN);
	TestVirtualAddPage(&cVirtual, 0, 2, 0, TEST_VIRTUAL_BLUE);
	AssertTrue(cVirtual.HasPage(0, 2, 0));
	AssertFalse(cVirtual.HasPage(0, 3, 0));

	AssertInt((int)TEST_VIRTUAL_BLUE, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 2), TestVirtualMiddle(&cVirtual, 0, 0), 0, RF_Nearest, false, puiWanted));
	AssertInt((int)TEST_VIRTUAL_BLUE, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 2), TestVirtualMiddle(&cVirtual, 0, 0), 0, RF_Bilinear, false, puiWanted));
	AssertInt((int)TEST_VIRTUAL_GREEN, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 3), TestVirtualMiddle(&cVirtual, 0, 1), 0, RF_Nearest, false, puiWanted));
	AssertInt((int)TEST_VIRTUAL_RED, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 0), TestVirtualMiddle(&cVirtual, 0, 3), 0, RF_Nearest, false, puiWanted));
	AssertInt((int)TEST_VIRTUAL_RED, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 0), TestVirtualMiddle(&cVirtual, 0, 3), 2 << RASTER_LOD_BITS, RF_Nearest, false, puiWanted));
	AssertInt((int)0xFF8080FF, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 2), TestVirtualMiddle(&cVirtual, 0, 0), 0, RF_Nearest, true, NULL));

	//Wanted: level 0's (2, 0), (3, 1) and (0, 3), and level 2's; only the two level 0 pages it hasn't come out.
	aiWanted.Init();
	cVirtual.WantedPages(&aiWanted, apuiWanted, 1);
	AssertSize(6, aiWanted.NumElements());
	AssertInt(0, aiWanted.GetValue(0));
	AssertInt(3, aiWanted.GetValue(1));
	AssertInt(1, aiWanted.GetValue(2));
	AssertInt(0, aiWanted.GetValue(3));
	AssertInt(0, aiWanted.GetValue(4));
	AssertInt(3, aiWanted.GetValue(5));
	aiWanted.ReInit();
	cVirtual.WantedPages(&aiWanted, apuiWanted, 1);
	AssertSize(0, aiWanted.NumElements());

	//Full: the green page was used least lately, so it goes; the last level's red never does.
	cVirtual.BeginFrame();
	cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 2), TestVirtualMiddle(&cVirtual, 0, 0), 0, RF_Nearest, false, puiWanted);
	cVirtual.WantedPages(&aiWanted, apuiWanted, 1);
	TestVirtualAddPage(&cVirtual, 0, 3, 1, TEST_VIRTUAL_GREY);
	AssertSize(4, cVirtual.muiNumPages);
	cVirtual.BeginFrame();
	TestVirtualAddPage(&cVirtual, 0, 0, 3, TEST_VIRTUAL_GREY);
	AssertFalse(cVirtual.HasPage(1, 1, 0));
	AssertTrue(cVirtual.HasPage(2, 0, 0));
	AssertTrue(cVirtual.HasPage(0, 2, 0));
	AssertTrue(cVirtual.HasPage(0, 3, 1));
	AssertTrue(cVirtual.HasPage(0, 0, 3));

	//Every page but the last level's wanted this frame: none is let go, so a page more is refused (unwrapping.md, decision
	//18), but one there is still taken.  A frame later, wanting only one, the first of the others goes.
	cVirtual.BeginFrame();
	AssertInt((int)TEST_VIRTUAL_BLUE, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 2), TestVirtualMiddle(&cVirtual, 0, 0), 0, RF_Nearest, false, puiWanted));
	AssertInt((int)TEST_VIRTUAL_GREY, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 3), TestVirtualMiddle(&cVirtual, 0, 1), 0, RF_Nearest, false, puiWanted));
	AssertInt((int)TEST_VIRTUAL_GREY, (int)cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 0), TestVirtualMiddle(&cVirtual, 0, 3), 0, RF_Nearest, false, puiWanted));
	aiWanted.ReInit();
	cVirtual.WantedPages(&aiWanted, apuiWanted, 1);
	AssertSize(0, aiWanted.NumElements());
	AssertFalse(cVirtual.CanAdd(0, 1, 1));
	AssertTrue(cVirtual.CanAdd(0, 2, 0));
	TestVirtualRefused(&cVirtual, 0, 1, 1);
	TestVirtualAddPage(&cVirtual, 0, 2, 0, TEST_VIRTUAL_BLUE);
	AssertFalse(cVirtual.HasPage(0, 1, 1));
	AssertSize(4, cVirtual.muiNumPages);
	cVirtual.BeginFrame();
	cVirtual.Sample(TestVirtualMiddle(&cVirtual, 0, 2), TestVirtualMiddle(&cVirtual, 0, 0), 0, RF_Nearest, false, puiWanted);
	aiWanted.ReInit();
	cVirtual.WantedPages(&aiWanted, apuiWanted, 1);
	AssertTrue(cVirtual.CanAdd(0, 1, 1));
	TestVirtualAddPage(&cVirtual, 0, 1, 1, TEST_VIRTUAL_GREY);
	AssertTrue(cVirtual.HasPage(0, 1, 1));
	AssertFalse(cVirtual.HasPage(0, 0, 3));
	AssertTrue(cVirtual.HasPage(0, 3, 1));
	AssertTrue(cVirtual.HasPage(0, 2, 0));
	AssertTrue(cVirtual.HasPage(2, 0, 0));

	aiWanted.Kill();
	free(puiWanted);
	cVirtual.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A square, two triangles, textured by the whole virtual texture.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CRasterMesh> TestVirtualSquare(void)
{
	Ptr<CRasterMesh>	pMesh;
	SRasterVertex*		psVertex;
	SRasterTriangle*	psTriangle;
	int32				iHalf;
	int					i;

	//The whole mesh's extent, as the camera fits it; UVs from the top left.
	iHalf = RASTER_MESH_HALF_EXTENT;
	pMesh = OTMalloc<CRasterMesh>();
	pMesh->mbVirtual = true;
	for (i = 0; i < 4; i++)
	{
		psVertex = pMesh->masVertices.Add();
		psVertex->sPosition.Init((i & 1) ? iHalf : -iHalf, (i & 2) ? -iHalf : iHalf, 0);
		psVertex->sNormal.Init(SRasterUnit::FromRaw(0), SRasterUnit::FromRaw(0), SRasterUnit::FromInt(1));
		pMesh->masUVs.Add()->Init((i & 1) ? RASTER_UV_ONE - 1 : 0, (i & 2) ? RASTER_UV_ONE - 1 : 0);
	}
	psTriangle = pMesh->masOpaque.Add();
	psTriangle->aiVertex[0] = 0;
	psTriangle->aiVertex[1] = 2;
	psTriangle->aiVertex[2] = 1;
	psTriangle->uiColour = 0xFFFFFFFF;
	psTriangle = pMesh->masOpaque.Add();
	psTriangle->aiVertex[0] = 1;
	psTriangle->aiVertex[1] = 2;
	psTriangle->aiVertex[2] = 3;
	psTriangle->uiColour = 0xFFFFFFFF;
	pMesh->UpdateBounds();
	return pMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance where its mesh is.
//
//////////////////////////////////////////////////////////////////////////
static void TestVirtualInstance(SRasterInstance* psInstance)
{
	psInstance->asAxes[0].Init(1 << RASTER_AXIS_BITS, 0, 0);
	psInstance->asAxes[1].Init(0, 1 << RASTER_AXIS_BITS, 0);
	psInstance->asAxes[2].Init(0, 0, 1 << RASTER_AXIS_BITS);
	psInstance->OnlyTurns();
	psInstance->sOffset.Init(0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A square textured by the whole virtual texture, two pages a side: three
// of its four level 0 pages in the cache (red, green and blue) and the
// level 1 page (grey), drawn at about a texel a pixel.  Each quarter of the
// square is its level 0 page's colour, the missing one's the level 1
// page's, and that page is the one wanted.  Drawn with jobs, the same
// bytes and the same pages wanted.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterVirtualDraw(void)
{
	Ptr<CRasterMesh>	pMesh;
	CRasterVirtual		cVirtual;
	CRasterCamera		cCamera;
	CRasteriser			cRasteriser;
	CRasterTarget		cWithout;
	CRasterTarget		cWith;
	CTestVirtualJobs	cJobs;
	SRasterInstance		sInstance;
	CArrayInt			aiWithout;
	CArrayInt			aiWith;
	uint32*				puiWithout;
	uint32*				puiWith;
	int					i;
	int					iLeft;
	int					iRight;
	int					iNear;
	int					iFar;
	bool				bSame;

	cVirtual.Init(2, 4);
	TestVirtualAddPage(&cVirtual, 1, 0, 0, TEST_VIRTUAL_GREY);
	TestVirtualAddPage(&cVirtual, 0, 0, 0, TEST_VIRTUAL_RED);
	TestVirtualAddPage(&cVirtual, 0, 1, 0, TEST_VIRTUAL_GREEN);
	TestVirtualAddPage(&cVirtual, 0, 0, 1, TEST_VIRTUAL_BLUE);

	pMesh = TestVirtualSquare();

	puiWithout = (uint32*)malloc(400 * 400 * sizeof(uint32));
	puiWith = (uint32*)malloc(400 * 400 * sizeof(uint32));
	cWithout.Init(puiWithout, 400, 400, 400);
	cWith.Init(puiWith, 400, 400, 400);
	cRasteriser.Init();
	cRasteriser.SetCullBackFaces(false);
	cRasteriser.GetLights()->Clear();
	cRasteriser.GetLights()->SetAmbient(RASTER_MAX_SHADE);
	cRasteriser.SetBumps(RBU_None);
	cRasteriser.SetVirtual(&cVirtual);
	cCamera.Init();
	cCamera.SetProjection(RP_Orthographic);
	cCamera.Fit(400, 400);

	sInstance.Init(&pMesh);
	TestVirtualInstance(&sInstance);

	cWithout.Clear(0xFF000000);
	cRasteriser.Draw(&sInstance, 1, &cCamera, &cWithout);
	aiWithout.Init();
	cRasteriser.WantedPages(&aiWithout);

	cJobs.Init();
	cRasteriser.SetJobs(&cJobs);
	cWith.Clear(0xFF000000);
	cRasteriser.Draw(&sInstance, 1, &cCamera, &cWith);
	aiWith.Init();
	cRasteriser.WantedPages(&aiWith);
	bSame = memcmp(puiWithout, puiWith, 400 * 400 * sizeof(uint32)) == 0;
	AssertTrue(bSame);
	AssertSize(aiWithout.NumElements(), aiWith.NumElements());

	//Where the square is across the middle row: a quarter of the way in, and three quarters.
	iLeft = -1;
	iRight = -1;
	for (i = 0; i < 400; i++)
	{
		if (puiWithout[(200 * 400) + i] != 0xFF000000)
		{
			iLeft = (iLeft < 0) ? i : iLeft;
			iRight = i;
		}
	}
	AssertTrue(iRight - iLeft > 200);
	iNear = iLeft + ((iRight - iLeft) / 4);
	iFar = iLeft + (((iRight - iLeft) * 3) / 4);
	AssertInt((int)TEST_VIRTUAL_RED, (int)puiWithout[(iNear * 400) + iNear]);
	AssertInt((int)TEST_VIRTUAL_GREEN, (int)puiWithout[(iNear * 400) + iFar]);
	AssertInt((int)TEST_VIRTUAL_BLUE, (int)puiWithout[(iFar * 400) + iNear]);
	AssertInt((int)TEST_VIRTUAL_GREY, (int)puiWithout[(iFar * 400) + iFar]);
	AssertSize(3, aiWithout.NumElements());
	if (aiWithout.NumElements() == 3)
	{
		AssertInt(0, aiWithout.GetValue(0));
		AssertInt(1, aiWithout.GetValue(1));
		AssertInt(1, aiWithout.GetValue(2));
	}

	aiWith.Kill();
	aiWithout.Kill();
	cRasteriser.Kill();
	cWith.Kill();
	cWithout.Kill();
	free(puiWith);
	free(puiWithout);
	cVirtual.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A rasteriser whose arrays can be made to have no memory: those that are
// as long as what's drawn needs.
//
//////////////////////////////////////////////////////////////////////////
class CTestRasteriserNoMemory : public CRasteriser
{
public:
	void	SetAllocator(CMallocator* pcMalloc)
	{
		masScreen.Init(pcMalloc);
		masPointShades.Init(pcMalloc);
		masMoved.Init(pcMalloc);
		masView.Init(pcMalloc);
		mauiPointLights.Init(pcMalloc);
		masInstanceLights.Init(pcMalloc);
		masDrawables.Init(pcMalloc);
		masEdgeDrawables.Init(pcMalloc);
		mauiWanted.Init(pcMalloc);
	}
};


#define TEST_NO_MEMORY_SIZE	64


//////////////////////////////////////////////////////////////////////////
//
// Draws the square, with its edges if it's an instance.
//
//////////////////////////////////////////////////////////////////////////
static bool TestVirtualDrawSquare(CRasteriser* pcRasteriser, CRasterMesh* pcMesh, bool bInstance, CRasterTarget* pcTarget)
{
	CRasterCamera	cCamera;
	SRasterInstance	sInstance;

	cCamera.Init();
	cCamera.SetProjection(RP_Orthographic);
	cCamera.Fit(TEST_NO_MEMORY_SIZE, TEST_NO_MEMORY_SIZE);
	pcTarget->Clear(0xFF102030);
	if (!bInstance)
	{
		return pcRasteriser->Draw(pcMesh, &cCamera, pcTarget);
	}
	sInstance.Init(pcMesh);
	TestVirtualInstance(&sInstance);
	sInstance.bEdges = true;
	sInstance.uiEdgeColour = 0xFF00FFFF;
	return pcRasteriser->Draw(&sInstance, 1, &cCamera, pcTarget);
}


//////////////////////////////////////////////////////////////////////////
//
// Without the memory for any one of its arrays, whichever it is, nothing is
// drawn and Draw says so.  With it again, the same rasteriser draws what one
// that never went without does.  A mesh, an instance, and one drawn by jobs.
//
//////////////////////////////////////////////////////////////////////////
void TestRasterVirtualNoMemory(void)
{
	Ptr<CRasterMesh>		pMesh;
	CRasterVirtual			cVirtual;
	CTestRasteriserNoMemory	cRasteriser;
	CRasteriser				cExpected;
	CTestFailingAllocator	cFailing;
	CTestVirtualJobs		cJobs;
	CRasterTarget			cTarget;
	CRasterTarget			cExpectedTarget;
	uint32*					puiPixels;
	uint32*					puiExpected;
	size					uiChanged;
	size					i;
	int32					iAllowed;
	int32					iArrays;
	int						iWay;
	bool					bDrawn;
	bool					bSame;

	//Pages and slots there can't be the memory for, then some there is.
	AssertFalse(cVirtual.Init(4, 1 << 24));
	AssertTrue(cVirtual.Init(2, 4));
	TestVirtualAddPage(&cVirtual, 1, 0, 0, TEST_VIRTUAL_GREY);

	pMesh = TestVirtualSquare();
	pMesh->mauiEdges.Add(0);
	pMesh->mauiEdges.Add(1);
	puiPixels = (uint32*)malloc(TEST_NO_MEMORY_SIZE * TEST_NO_MEMORY_SIZE * sizeof(uint32));
	puiExpected = (uint32*)malloc(TEST_NO_MEMORY_SIZE * TEST_NO_MEMORY_SIZE * sizeof(uint32));
	cTarget.Init(puiPixels, TEST_NO_MEMORY_SIZE, TEST_NO_MEMORY_SIZE, TEST_NO_MEMORY_SIZE);
	cExpectedTarget.Init(puiExpected, TEST_NO_MEMORY_SIZE, TEST_NO_MEMORY_SIZE, TEST_NO_MEMORY_SIZE);
	cFailing.Init();
	cJobs.Init();

	for (iWay = 0; iWay < 3; iWay++)
	{
		cExpected.Init();
		cExpected.SetVirtual(&cVirtual);
		cExpected.SetJobs((iWay == 2) ? &cJobs : NULL);
		AssertTrue(TestVirtualDrawSquare(&cExpected, &pMesh, iWay > 0, &cExpectedTarget));
		cExpected.Kill();

		//The wanted pages', the screen's four and the lights'; an instance's point lights'; its triangles' and edges' for the jobs.
		iArrays = (iWay == 0) ? 6 : ((iWay == 1) ? 7 : 9);
		bDrawn = false;
		for (iAllowed = 0; !bDrawn && (iAllowed < 20); iAllowed++)
		{
			cRasteriser.Init();
			cRasteriser.SetAllocator(&cFailing);
			cRasteriser.SetVirtual(&cVirtual);
			cRasteriser.SetJobs((iWay == 2) ? &cJobs : NULL);
			cFailing.FailNever();
			cFailing.FailAfter(iAllowed);
			bDrawn = TestVirtualDrawSquare(&cRasteriser, &pMesh, iWay > 0, &cTarget);
			if (!bDrawn)
			{
				uiChanged = 0;
				for (i = 0; i < TEST_NO_MEMORY_SIZE * TEST_NO_MEMORY_SIZE; i++)
				{
					uiChanged += ((puiPixels[i] != 0xFF102030) || (cTarget.mpiDepths[i] != 0)) ? 1 : 0;
				}
				AssertSize(0, uiChanged);
				cFailing.FailNever();
				AssertTrue(TestVirtualDrawSquare(&cRasteriser, &pMesh, iWay > 0, &cTarget));
			}
			bSame = memcmp(puiPixels, puiExpected, TEST_NO_MEMORY_SIZE * TEST_NO_MEMORY_SIZE * sizeof(uint32)) == 0;
			AssertTrue(bSame);
			cRasteriser.Kill();
			AssertInt(0, cFailing.miAllocations);
		}
		AssertInt(iArrays + 1, iAllowed);
	}

	cExpectedTarget.Kill();
	cTarget.Kill();
	free(puiExpected);
	free(puiPixels);
	cVirtual.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRasterVirtual(void)
{
	BeginTests();

	DataIOInit();
	NumberInit();
	ObjectsInit();

	TestRasterVirtualCache();
	TestRasterVirtualDraw();
	TestRasterVirtualNoMemory();

	ObjectsFlush();
	ObjectsKill();
	NumberKill();
	DataIOKill();

	TestStatistics();
}

