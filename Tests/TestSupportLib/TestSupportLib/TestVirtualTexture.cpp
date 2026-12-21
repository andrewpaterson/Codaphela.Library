#include <stdlib.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/CodabaseFactory.h"
#include "BaseLib/SequenceFactory.h"
#include "BaseLib/SystemAllocator.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/MeshSphereEditor.h"
#include "SupportLib/MeshFlatFaces.h"
#include "SupportLib/Material.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/MeshBake.h"
#include "SupportLib/VirtualTexture.h"
#include "TestLib/Assert.h"


#define TEST_VIRTUAL_DIRECTORY	"Output" _FS_ "VirtualTexture"


//////////////////////////////////////////////////////////////////////////
//
// A box 2 by 1 by 0.5 at fTexels a unit, unwrapped.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestVirtualBox(float32 fTexels)
{
	Ptr<CMeshEditor>	pEditor;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 2, 2, 2);
	pEditor->AddModifier<CMeshFlatFaces>();
	pEditor->AddModifier<CMeshUnwrap>(fTexels);
	return pEditor->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMesh> TestVirtualSphere(float32 fTexels)
{
	Ptr<CMeshEditor>	pEditor;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sCentre;

	sZ.Init(0, 0, 1);
	sCentre.Init(0, 0, 0);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshSphereEditor>(&sZ, &sCentre, 0.75f, 12, 8);
	pEditor->AddModifier<CMeshUnwrap>(fTexels);
	return pEditor->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
// The largest difference of a channel between two texels.
//
//////////////////////////////////////////////////////////////////////////
static int TestVirtualDifference(uint32 uiA, uint32 uiB)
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
// Each mesh's layout is in whole pages inside the virtual texture, a
// power of two pages a side, and no two overlap; its UVs move into its
// place.  Its levels go down to one page.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualTextureLayout(void)
{
	Ptr<CVirtualTexture>	pTexture;
	SVirtualPlace			asPlaces[3];
	SFloat32Vec2			sUV;
	SFloat32Vec2			sVirtual;
	int						i;
	int						j;

	pTexture = OPMalloc<CVirtualTexture>();
	pTexture->Add(TestVirtualBox(64.0f), OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)255, (uint8)255, (uint8)255)));
	pTexture->Add(TestVirtualSphere(32.0f), OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)255, (uint8)255, (uint8)255)));
	pTexture->Add(TestVirtualBox(128.0f), OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)255, (uint8)255, (uint8)255)));
	AssertTrue(pTexture->Layout());

	AssertTrue(pTexture->miPages > 0);
	AssertInt(0, pTexture->miPages & (pTexture->miPages - 1));
	AssertInt(1, pTexture->NumPages(pTexture->miLevels - 1));
	AssertInt(pTexture->miPages, (int32)1 << (pTexture->miLevels - 1));
	for (i = 0; i < 3; i++)
	{
		pTexture->GetPlace(i, &asPlaces[i]);
		AssertInt(0, asPlaces[i].iX % VIRTUAL_PAGE_USED);
		AssertInt(0, asPlaces[i].iY % VIRTUAL_PAGE_USED);
		AssertTrue(asPlaces[i].iWidth > 0);
		AssertTrue(asPlaces[i].iX + asPlaces[i].iWidth <= pTexture->GetSize());
		AssertTrue(asPlaces[i].iY + asPlaces[i].iHeight <= pTexture->GetSize());
		for (j = 0; j < i; j++)
		{
			AssertTrue((asPlaces[i].iX >= asPlaces[j].iX + asPlaces[j].iWidth) || (asPlaces[j].iX >= asPlaces[i].iX + asPlaces[i].iWidth) ||
					   (asPlaces[i].iY >= asPlaces[j].iY + asPlaces[j].iHeight) || (asPlaces[j].iY >= asPlaces[i].iY + asPlaces[i].iHeight));
		}
	}

	sUV.Init(0.5f, 0.25f);
	pTexture->GetUV(2, &sVirtual, &sUV);
	AssertFloat(((float32)asPlaces[2].iX + 0.5f * (float32)asPlaces[2].iWidth) / (float32)pTexture->GetSize(), sVirtual.x, 5);
	AssertFloat(((float32)asPlaces[2].iY + 0.25f * (float32)asPlaces[2].iHeight) / (float32)pTexture->GetSize(), sVirtual.y, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// One mesh at the virtual texture's corner: every page of level 0, baked
// alone, is the same as the same texels of the whole layout's bake, colours
// and normals, where a face covers them (within a step of rounding, as a
// UV's place sums differently).  Each page's border is its neighbours'
// texels, and a page past the mesh is white.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualTexturePageAsBake(void)
{
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CMesh>				pMesh;
	Ptr<CSolidChecker>		pChecker;
	CMeshBakeRegion			cWhole;
	SMeshBakePlace			sPlace;
	SMeshBakeSettings		sSettings;
	SVirtualPlace			sMesh;
	CArrayLargeUint32		auiTints;
	uint32*					puiColours;
	uint32*					puiNormals;
	uint32*					puiRight;
	uint32*					puiWhole;
	uint32*					puiWholeNormals;
	int32					iPageX;
	int32					iPageY;
	int						x;
	int						y;
	int						iWholeX;
	int						iWholeY;
	int						iWorst;
	int						iCovered;
	bool					bWhite;

	pMesh = TestVirtualBox(64.0f);
	pChecker = OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)20, (uint8)40, (uint8)60), Set32BitColour((uint8)220, (uint8)200, (uint8)180));
	pTexture = OPMalloc<CVirtualTexture>();
	pTexture->Add(pMesh, pChecker);
	AssertTrue(pTexture->Layout());
	pTexture->GetPlace(0, &sMesh);
	AssertInt(0, sMesh.iX);
	AssertInt(0, sMesh.iY);

	cWhole.Init(sMesh.iWidth, sMesh.iHeight);
	sSettings.Init();
	sPlace.Init((float32)sMesh.iWidth, (float32)sMesh.iHeight, 0.0f, 0.0f);
	auiTints.Init();
	MeshBakeTints(&auiTints, &pMesh);
	cWhole.Bake(&pMesh, 0, &pChecker, auiTints.GetData(), &sSettings, &sPlace, true);
	auiTints.Kill();
	puiWhole = (uint32*)malloc((size_t)sMesh.iWidth * (size_t)sMesh.iHeight * sizeof(uint32));
	puiWholeNormals = (uint32*)malloc((size_t)sMesh.iWidth * (size_t)sMesh.iHeight * sizeof(uint32));
	cWhole.GetTexels(0, 0, sMesh.iWidth, sMesh.iHeight, puiWhole, puiWholeNormals);

	puiColours = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	puiNormals = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	puiRight = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	iWorst = 0;
	iCovered = 0;
	for (iPageY = 0; iPageY < sMesh.iHeight / VIRTUAL_PAGE_USED; iPageY++)
	{
		for (iPageX = 0; iPageX < sMesh.iWidth / VIRTUAL_PAGE_USED; iPageX++)
		{
			pTexture->BakePage(0, iPageX, iPageY, puiColours, puiNormals);
			for (y = 0; y < VIRTUAL_PAGE_TEXELS; y++)
			{
				for (x = 0; x < VIRTUAL_PAGE_TEXELS; x++)
				{
					iWholeX = (iPageX * VIRTUAL_PAGE_USED) + x - VIRTUAL_PAGE_BORDER;
					iWholeY = (iPageY * VIRTUAL_PAGE_USED) + y - VIRTUAL_PAGE_BORDER;
					if ((iWholeX < 0) || (iWholeY < 0) || (iWholeX >= sMesh.iWidth) || (iWholeY >= sMesh.iHeight) || !cWhole.IsCovered(iWholeX, iWholeY))
					{
						continue;
					}
					iCovered++;
					iWorst = (TestVirtualDifference(puiColours[(y * VIRTUAL_PAGE_TEXELS) + x], puiWhole[(iWholeY * sMesh.iWidth) + iWholeX]) > iWorst) ? TestVirtualDifference(puiColours[(y * VIRTUAL_PAGE_TEXELS) + x], puiWhole[(iWholeY * sMesh.iWidth) + iWholeX]) : iWorst;
					iWorst = (TestVirtualDifference(puiNormals[(y * VIRTUAL_PAGE_TEXELS) + x], puiWholeNormals[(iWholeY * sMesh.iWidth) + iWholeX]) > iWorst) ? TestVirtualDifference(puiNormals[(y * VIRTUAL_PAGE_TEXELS) + x], puiWholeNormals[(iWholeY * sMesh.iWidth) + iWholeX]) : iWorst;
				}
			}
		}
	}
	AssertTrue(iCovered > sMesh.iWidth * sMesh.iHeight / 4);
	AssertTrue(iWorst <= 1);

	//The border: page (0, 0)'s right edge is page (1, 0)'s first used texels.
	pTexture->BakePage(0, 0, 0, puiColours, NULL);
	pTexture->BakePage(0, 1, 0, puiRight, NULL);
	iWorst = 0;
	for (y = 0; y < VIRTUAL_PAGE_TEXELS; y++)
	{
		for (x = 0; x < (2 * VIRTUAL_PAGE_BORDER); x++)
		{
			iWorst = (TestVirtualDifference(puiColours[(y * VIRTUAL_PAGE_TEXELS) + VIRTUAL_PAGE_USED + x], puiRight[(y * VIRTUAL_PAGE_TEXELS) + x]) > iWorst) ? TestVirtualDifference(puiColours[(y * VIRTUAL_PAGE_TEXELS) + VIRTUAL_PAGE_USED + x], puiRight[(y * VIRTUAL_PAGE_TEXELS) + x]) : iWorst;
		}
	}
	AssertTrue(iWorst <= 1);

	//Past the mesh, nothing: white.
	if (pTexture->miPages * VIRTUAL_PAGE_USED > sMesh.iWidth + VIRTUAL_PAGE_USED)
	{
		pTexture->BakePage(0, pTexture->miPages - 1, pTexture->miPages - 1, puiColours, NULL);
		bWhite = true;
		for (x = 0; x < VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS; x++)
		{
			bWhite = bWhite && (puiColours[x] == 0xFFFFFFFF);
		}
		AssertTrue(bWhite);
	}

	free(puiRight);
	free(puiNormals);
	free(puiColours);
	free(puiWholeNormals);
	free(puiWhole);
	cWhole.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A page as an object: its BC7 blocks decode to within BC7's error of the
// texels baked, colours and normals.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualTexturePageEncoded(void)
{
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CVirtualPage>		pPage;
	CBC7Encoder				cEncoder;
	uint32*					puiBaked;
	uint32*					puiBakedNormals;
	uint32*					puiDecoded;
	uint32*					puiDecodedNormals;
	int						i;
	int64					iTotal;
	int						iWorst;

	pTexture = OPMalloc<CVirtualTexture>();
	pTexture->Add(TestVirtualBox(64.0f), OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)20, (uint8)40, (uint8)60), Set32BitColour((uint8)220, (uint8)200, (uint8)180)));
	AssertTrue(pTexture->Layout());
	cEncoder.Init();

	puiBaked = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	puiBakedNormals = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	puiDecoded = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	puiDecodedNormals = (uint32*)malloc(VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * sizeof(uint32));
	pTexture->BakePage(0, 0, 0, puiBaked, puiBakedNormals);
	pPage = pTexture->GetPage(0, 0, 0, &cEncoder);
	AssertInt(1, pTexture->miPagesBaked);
	AssertInt(0, pPage->miLevel);
	AssertSize(VIRTUAL_PAGE_BLOCKS * 16, pPage->macColour.NumElements());
	pPage->GetTexels(puiDecoded, puiDecodedNormals);

	iTotal = 0;
	iWorst = 0;
	for (i = 0; i < VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS; i++)
	{
		iTotal += TestVirtualDifference(puiBaked[i], puiDecoded[i]) + TestVirtualDifference(puiBakedNormals[i], puiDecodedNormals[i]);
		iWorst = (TestVirtualDifference(puiBaked[i], puiDecoded[i]) > iWorst) ? TestVirtualDifference(puiBaked[i], puiDecoded[i]) : iWorst;
		iWorst = (TestVirtualDifference(puiBakedNormals[i], puiDecodedNormals[i]) > iWorst) ? TestVirtualDifference(puiBakedNormals[i], puiDecodedNormals[i]) : iWorst;
	}
	AssertTrue(iTotal < (int64)VIRTUAL_PAGE_TEXELS * VIRTUAL_PAGE_TEXELS * 2 * 4);
	AssertTrue(iWorst <= 48);

	free(puiDecodedNormals);
	free(puiDecoded);
	free(puiBakedNormals);
	free(puiBaked);
	pPage = NULL;
	cEncoder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With a database, a named texture's page is stored when first baked;
// let go of, it's read back, not baked again; a mesh changed throws its
// pages away, so the next is baked.
//
//////////////////////////////////////////////////////////////////////////
void TestVirtualTextureStored(void)
{
	CFileUtil				cFileUtil;
	CCodabase*				pcDatabase;
	CSequence*				pcSequence;
	CBC7Encoder				cEncoder;
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CVirtualPage>		pPage;
	char					szDirectory[] = TEST_VIRTUAL_DIRECTORY;

	cFileUtil.RemoveDir(szDirectory);
	AssertTrue(cFileUtil.TouchDir(szDirectory));
	pcSequence = CSequenceFactory::Create(szDirectory, DS_No);
	pcDatabase = CCodabaseFactory::Create(szDirectory, IWT_No, DS_No);
	pcDatabase->Open();
	ObjectsInit(pcDatabase, pcSequence);
	gcObjects.AddConstructor<CVirtualPage>();
	cEncoder.Init();

	pTexture = OPNMalloc<CVirtualTexture>("Scene/Virtual");
	pTexture->Add(TestVirtualBox(64.0f), OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)20, (uint8)40, (uint8)60), Set32BitColour((uint8)220, (uint8)200, (uint8)180)));
	AssertTrue(pTexture->Layout());
	pTexture->mbStore = true;
	ORoot()->Add(pTexture);

	pPage = pTexture->GetPage(1, 0, 0, &cEncoder);
	AssertInt(1, pTexture->miPagesBaked);
	AssertTrue(pPage->IsStored());
	pPage = NULL;
	pPage = pTexture->GetPage(1, 0, 0, &cEncoder);
	AssertInt(1, pTexture->miPagesBaked);
	AssertInt(1, pPage->miLevel);
	AssertSize(VIRTUAL_PAGE_BLOCKS * 16, pPage->macNormal.NumElements());
	pPage = NULL;

	pTexture->Changed(0);
	pPage = pTexture->GetPage(1, 0, 0, &cEncoder);
	AssertInt(2, pTexture->miPagesBaked);
	pPage = NULL;

	ORoot()->Remove(pTexture);
	pTexture = NULL;
	cEncoder.Kill();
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
void TestVirtualTexture(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestVirtualTextureLayout();
	ObjectsFlush();
	TestVirtualTexturePageAsBake();
	ObjectsFlush();
	TestVirtualTexturePageEncoded();
	ObjectsDiscard();
	ObjectsKill();

	TestVirtualTextureStored();
	DataIOKill();

	TestStatistics();
}

