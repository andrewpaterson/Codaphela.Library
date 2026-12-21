#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/FileBasic.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/Atomic.h"
#include "BaseLib/NativeThread.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshBoxEditor.h"
#include "SupportLib/Material.h"
#include "SupportLib/SolidChecker.h"
#include "SupportLib/MeshUnwrap.h"
#include "SupportLib/MeshBake.h"
#include "TestLib/Assert.h"


//How many texels to a unit the box the modifier's tests bake is unwrapped at.  On the 65C64 and the W65C816 a
//sixteenth of the texels: it is the same code, which the simulators run with floats made of integers, and at 32 the
//W65C816 took 31 thousand million cycles over this file, more than the instructions a test is given.
#ifdef __LIBC65__
#define TEST_MESH_BAKE_TEXELS_PER_UNIT	8.0f
#else
#define TEST_MESH_BAKE_TEXELS_PER_UNIT	32.0f
#endif // __LIBC65__


//////////////////////////////////////////////////////////////////////////
//
// A baked image's texel as an ARGB32, opaque.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 TestBakeTexel(CImage* pcImage, int x, int y)
{
	uint8*	puiData;
	size	uiTexel;

	puiData = (uint8*)pcImage->GetData();
	uiTexel = ((size)y * pcImage->GetWidth()) + (size)x;
	return Set32BitColour(puiData[uiTexel * 3], puiData[(uiTexel * 3) + 1], puiData[(uiTexel * 3) + 2]);
}


//////////////////////////////////////////////////////////////////////////
//
// The cube at the origin's positive corner is the first colour, its
// neighbours along each axis the second.  Averaged over many cubes it's
// half each; over a texel straddling a face between two cubes evenly, half
// each too.  Placed, it's moved, scaled and turned.  (Mix is in its own
// space; Colour in the world's.)
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeChecker(void)
{
	Ptr<CSolidChecker>	pChecker;
	SFloat32Vec3		sPoint;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;

	pChecker = OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)200, (uint8)100, (uint8)50));
	sPoint.Init(0.25f, 0.25f, 0.25f);
	AssertFloat(0.0f, pChecker->Mix(&sPoint, 0.0f), 5);
	sPoint.Init(0.75f, 0.25f, 0.25f);
	AssertFloat(1.0f, pChecker->Mix(&sPoint, 0.0f), 5);
	sPoint.Init(0.75f, 0.75f, 0.25f);
	AssertFloat(0.0f, pChecker->Mix(&sPoint, 0.0f), 5);
	sPoint.Init(-0.25f, 0.25f, 0.25f);
	AssertFloat(1.0f, pChecker->Mix(&sPoint, 0.0f), 5);
	sPoint.Init(0.37f, 0.11f, 0.29f);
	AssertFloat(0.5f, pChecker->Mix(&sPoint, 20.0f), 2);
	sPoint.Init(0.5f, 0.25f, 0.25f);
	AssertFloat(0.5f, pChecker->Mix(&sPoint, 0.2f), 5);
	sPoint.Init(0.75f, 0.25f, 0.25f);
	AssertInt(Set32BitColour((uint8)200, (uint8)100, (uint8)50), pChecker->Colour(&sPoint, &sPoint, 0.0001f));

	//Placed twice the size from 0.1 each way, its cubes are a unit, starting there.
	sOrigin.Init(0.1f, 0.1f, 0.1f);
	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	pChecker->Place(&sOrigin, &sX, &sY, 2.0f);
	sPoint.Init(0.6f, 0.6f, 0.6f);
	AssertInt(Set32BitColour((uint8)0, (uint8)0, (uint8)0), pChecker->Colour(&sPoint, &sPoint, 0.0001f));
	sPoint.Init(1.35f, 0.6f, 0.6f);
	AssertInt(Set32BitColour((uint8)200, (uint8)100, (uint8)50), pChecker->Colour(&sPoint, &sPoint, 0.0001f));

	//Turned a quarter about z (its x along the world's y), the cube at (0.25, 0.75, 0.25) is the first colour, not the second.
	sOrigin.Init(0, 0, 0);
	sX.Init(0, 1, 0);
	sY.Init(-1, 0, 0);
	pChecker->Place(&sOrigin, &sX, &sY, 1.0f);
	sPoint.Init(0.25f, 0.75f, 0.25f);
	AssertInt(Set32BitColour((uint8)0, (uint8)0, (uint8)0), pChecker->Colour(&sPoint, &sPoint, 0.0001f));
	AssertFloat(1.0f, pChecker->masAxes[2].z, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// A sample starts opaque black with no height, shine, gloss or glow; its
// colour as an ARGB32 is clamped and rounded.  A texture's sample is its
// own at the point in its own space: the checker's is its colour as
// floats, a width across two cubes half of each, and nothing else.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeSample(void)
{
	Ptr<CSolidChecker>	pChecker;
	SSolidSample		sSample;
	SFloat32Vec3		sPoint;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;

	sSample.Init();
	AssertFloat(0.0f, sSample.sColour.x, 5);
	AssertFloat(0.0f, sSample.sColour.y, 5);
	AssertFloat(0.0f, sSample.sColour.z, 5);
	AssertFloat(1.0f, sSample.sColour.w, 5);
	AssertFloat(0.0f, sSample.fHeight, 5);
	AssertFloat(0.0f, sSample.fShine, 5);
	AssertFloat(0.0f, sSample.fGloss, 5);
	AssertFloat(0.0f, sSample.fGlow, 5);
	AssertInt(Set32BitColour((uint8)0, (uint8)0, (uint8)0, (uint8)255), sSample.Colour());

	sSample.Init(Set32BitColour((uint8)255, (uint8)51, (uint8)0, (uint8)102));
	AssertFloat(1.0f, sSample.sColour.x, 5);
	AssertFloat(0.2f, sSample.sColour.y, 5);
	AssertFloat(0.0f, sSample.sColour.z, 5);
	AssertFloat(0.4f, sSample.sColour.w, 5);
	AssertInt(Set32BitColour((uint8)255, (uint8)51, (uint8)0, (uint8)102), sSample.Colour());

	sSample.sColour.x = 1.5f;
	sSample.sColour.y = -0.2f;
	sSample.sColour.z = 0.5f;
	sSample.sColour.w = 0.999f;
	AssertInt(Set32BitColour((uint8)255, (uint8)0, (uint8)128, (uint8)255), sSample.Colour());

	pChecker = OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)255, (uint8)102, (uint8)51));
	sSample.fHeight = 3.0f;
	sSample.fShine = 3.0f;
	sSample.fGloss = 3.0f;
	sSample.fGlow = 3.0f;
	sPoint.Init(0.75f, 0.25f, 0.25f);
	pChecker->Sample(&sPoint, &sPoint, 0.0001f, &sSample);
	AssertFloat(1.0f, sSample.sColour.x, 5);
	AssertFloat(0.4f, sSample.sColour.y, 5);
	AssertFloat(0.2f, sSample.sColour.z, 5);
	AssertFloat(1.0f, sSample.sColour.w, 5);
	AssertFloat(0.0f, sSample.fHeight, 5);
	AssertFloat(0.0f, sSample.fShine, 5);
	AssertFloat(0.0f, sSample.fGloss, 5);
	AssertFloat(0.0f, sSample.fGlow, 5);

	sPoint.Init(0.5f, 0.25f, 0.25f);
	pChecker->Sample(&sPoint, &sPoint, 0.2f, &sSample);
	AssertFloat(0.5f, sSample.sColour.x, 4);
	AssertFloat(0.2f, sSample.sColour.y, 4);
	AssertFloat(0.1f, sSample.sColour.z, 4);
	AssertFloat(1.0f, sSample.sColour.w, 5);

	//Placed twice the size from 0.1 each way, the world's (1.35, 0.6, 0.6) is its own (0.625, 0.25, 0.25): the second colour.
	sOrigin.Init(0.1f, 0.1f, 0.1f);
	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	pChecker->Place(&sOrigin, &sX, &sY, 2.0f);
	sPoint.Init(1.35f, 0.6f, 0.6f);
	pChecker->Sample(&sPoint, &sPoint, 0.0001f, &sSample);
	AssertFloat(1.0f, sSample.sColour.x, 5);
	AssertFloat(0.4f, sSample.sColour.y, 5);
	AssertFloat(0.2f, sSample.sColour.z, 5);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit square at z = 0.25, two faces, whose UVs are the middle half of
// an image: u is a quarter and half its x, v a quarter and half its y.
//
//////////////////////////////////////////////////////////////////////////
static void TestBakeSquare(CMesh* pcMesh)
{
	CMeshUVLayer*	pcLayer;
	SMeshUVFace*	psUVFace;

	pcMesh->Init();
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->AddCorner(0, 0, 0.25f);
	pcMesh->AddCorner(1, 0, 0.25f);
	pcMesh->AddCorner(1, 1, 0.25f);
	pcMesh->AddCorner(0, 1, 0.25f);
	pcMesh->AddUV(0.25f, 0.25f);
	pcMesh->AddUV(0.75f, 0.25f);
	pcMesh->AddUV(0.75f, 0.75f);
	pcMesh->AddUV(0.25f, 0.75f);
	pcMesh->AddFace(0, 1, 2);
	pcMesh->AddFace(0, 2, 3);
	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	psUVFace = pcLayer->mcFaces.Get(0);
	psUVFace->aiUVs[0] = 0;
	psUVFace->aiUVs[1] = 1;
	psUVFace->aiUVs[2] = 2;
	psUVFace = pcLayer->mcFaces.Get(1);
	psUVFace->aiUVs[0] = 0;
	psUVFace->aiUVs[1] = 2;
	psUVFace->aiUVs[2] = 3;
}


//////////////////////////////////////////////////////////////////////////
//
// The square in a 16 by 16 image is texels 4 to 11 each way: a texel there
// is the checker at its
// centre's point on the square (x = (u - 0.25) * 2), averaged over its
// width (an eighth of the square), and every texel round it is its
// nearest covered texel's.  Tinted, a face's texels are its tint times
// the texture.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeSquare(void)
{
	Ptr<CSolidChecker>	pChecker;
	Ptr<CImage>			pImage;
	CMesh				cMesh;
	SFloat32Vec3		sPoint;
	SFloat32Vec3		sNormal;
	ARGB32				auiTints[2];
	int					x;
	int					y;
	bool				bSame;

	TestBakeSquare(&cMesh);

	pChecker = OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)10, (uint8)20, (uint8)30), Set32BitColour((uint8)240, (uint8)200, (uint8)160));
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pChecker, 16, 16);
	AssertNotNull(&pImage);
	AssertInt(16, (int)pImage->GetWidth());
	AssertInt(16, (int)pImage->GetHeight());

	sNormal.Init(0, 0, 1);
	bSame = true;
	for (y = 4; y < 12; y++)
	{
		for (x = 4; x < 12; x++)
		{
			sPoint.Init((((x + 0.5f) / 16.0f) - 0.25f) * 2.0f, (((y + 0.5f) / 16.0f) - 0.25f) * 2.0f, 0.25f);
			bSame &= (TestBakeTexel(&pImage, x, y) == pChecker->Colour(&sPoint, &sNormal, 0.125f));
		}
	}
	AssertTrue(bSame);
	AssertInt(Set32BitColour((uint8)10, (uint8)20, (uint8)30), TestBakeTexel(&pImage, 5, 5));
	AssertInt(Set32BitColour((uint8)240, (uint8)200, (uint8)160), TestBakeTexel(&pImage, 9, 5));

	AssertInt(TestBakeTexel(&pImage, 4, 8), TestBakeTexel(&pImage, 0, 8));
	AssertInt(TestBakeTexel(&pImage, 11, 6), TestBakeTexel(&pImage, 15, 6));
	AssertInt(TestBakeTexel(&pImage, 4, 4), TestBakeTexel(&pImage, 0, 0));
	AssertInt(TestBakeTexel(&pImage, 11, 11), TestBakeTexel(&pImage, 15, 15));

	//So coarse a checker's cubes are much smaller than a texel: every texel is near the colours' average.
	pChecker = OPMalloc<CSolidChecker>(0.01f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)200, (uint8)200, (uint8)200));
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pChecker, 4, 4);
	AssertInt(100, Get8BitRedColour(TestBakeTexel(&pImage, 1, 1)));
	AssertInt(100, Get8BitRedColour(TestBakeTexel(&pImage, 2, 2)));

	AssertNull(&BakeMeshTexture(LT_Persistent, &cMesh, 1, &pChecker, 4, 4));

	//Tinted, the first face (below the diagonal) red, the second white: the first's texels keep only their red.
	pChecker = OPMalloc<CSolidChecker>(0.5f, Set32BitColour((uint8)10, (uint8)20, (uint8)30), Set32BitColour((uint8)240, (uint8)200, (uint8)160));
	auiTints[0] = Set32BitColour((uint8)255, (uint8)0, (uint8)0);
	auiTints[1] = Set32BitColour((uint8)255, (uint8)255, (uint8)255);
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pChecker, 16, 16, auiTints);
	AssertInt(Set32BitColour((uint8)240, (uint8)0, (uint8)0), TestBakeTexel(&pImage, 9, 5));
	AssertInt(Set32BitColour((uint8)240, (uint8)200, (uint8)160), TestBakeTexel(&pImage, 5, 9));
	cMesh.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A texture that doesn't average itself over a texel: black before
// x = mfEdge and white from it, whatever the width.
//
//////////////////////////////////////////////////////////////////////////
class CTestSolidStep : public CSolidTexture
{
CONSTRUCTABLE(CTestSolidStep);
DESTRUCTABLE(CTestSolidStep);
public:
	float32	mfEdge;

	void Init(float32 fEdge)
	{
		PreInit();
		CSolidTexture::Init();
		mfEdge = fEdge;
		PostInit();
	}

	void Class(void) override
	{
		CSolidTexture::Class();
		U_Float32(mfEdge);
	}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		psSample->InitValue((psPosition->x < mfEdge) ? 0.0f : 1.0f);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The square in a 4 by 4 image is texels 1 and 2 each way, each half the
// square wide: texel 2 is x from 0.5 to 1, and a step at 0.65 crosses it.
// One sample, at its centre (0.75), is past the step: white.  Two each
// way are at 0.625 and 0.875: half white.  Four are at 0.5625, 0.6875,
// 0.8125 and 0.9375: three quarters white, near the 0.7 that is the
// truth.  A texel the step doesn't cross is the same however many.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeSamples(void)
{
	Ptr<CTestSolidStep>	pStep;
	Ptr<CImage>			pImage;
	CMesh				cMesh;
	SMeshBakeSettings	sSettings;

	TestBakeSquare(&cMesh);
	pStep = OPMalloc<CTestSolidStep>(0.65f);

	sSettings.Init();
	AssertInt(1, sSettings.iSamples);
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pStep, 4, 4, NULL, &sSettings);
	AssertInt(0, Get8BitRedColour(TestBakeTexel(&pImage, 1, 1)));
	AssertInt(255, Get8BitRedColour(TestBakeTexel(&pImage, 2, 1)));
	AssertInt(TestBakeTexel(&BakeMeshTexture(LT_Persistent, &cMesh, 0, &pStep, 4, 4), 2, 2), TestBakeTexel(&pImage, 2, 2));

	sSettings.iSamples = 2;
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pStep, 4, 4, NULL, &sSettings);
	AssertInt(0, Get8BitRedColour(TestBakeTexel(&pImage, 1, 1)));
	AssertInt(128, Get8BitRedColour(TestBakeTexel(&pImage, 2, 1)));
	AssertInt(128, Get8BitRedColour(TestBakeTexel(&pImage, 2, 2)));

	sSettings.iSamples = 4;
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pStep, 4, 4, NULL, &sSettings);
	AssertInt(0, Get8BitRedColour(TestBakeTexel(&pImage, 1, 2)));
	AssertInt(191, Get8BitRedColour(TestBakeTexel(&pImage, 2, 1)));
	AssertInt(191, Get8BitGreenColour(TestBakeTexel(&pImage, 2, 2)));
	AssertInt(191, Get8BitRedColour(TestBakeTexel(&pImage, 3, 3)));  //Its nearest covered texel's.
	cMesh.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box unwrapped and baked: one white material on every face, its
// diffuse image the layout's size (kept on the UV layer), every mip
// level, and the UVs kept.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeModifier(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshUnwrap>	pUnwrap;
	Ptr<CMeshBake>		pBake;
	Ptr<CMesh>			pMesh;
	Ptr<CMaterial>		pMaterial;
	Ptr<CImage>			pImage;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	CMaterialImage*		pcDiffuse;
	CMeshUVLayer		cLoaded;
	CFileBasic			cFile;
	int					iFace;
	int					iWidth;
	int					iHeight;
	size				i;
	bool				bAll;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pUnwrap = pEditor->AddModifier<CMeshUnwrap>(TEST_MESH_BAKE_TEXELS_PER_UNIT);
	pBake = pEditor->AddModifier<CMeshBake>(OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)255, (uint8)255, (uint8)255)));
	pMesh = pEditor->GetOutput();

	AssertTrue(pMesh->mcUVs.InUse());
	AssertInt(pUnwrap->miLayoutWidth, pMesh->mcUVs.mcLayers.Get(0)->miLayoutWidth);
	AssertInt(pUnwrap->miLayoutHeight, pMesh->mcUVs.mcLayers.Get(0)->miLayoutHeight);
	AssertTrue(pMesh->mcMaterials.InUse());
	AssertInt(1, (int)pMesh->mcMaterials.mapMaterials.NumElements());
	bAll = true;
	for (iFace = 0; iFace < pMesh->NumFaces(); iFace++)
	{
		bAll &= (pMesh->mcMaterials.mcFaces.GetValue((lsize)iFace) == 0);
	}
	AssertTrue(bAll);
	pMaterial = pMesh->mcMaterials.mapMaterials.Get(0);
	pImage = pMaterial->GetImage(MI_Diffuse)->mpImage;
	AssertTrue(&pImage == &pBake->mpImage);
	AssertInt(pUnwrap->miLayoutWidth, (int)pImage->GetWidth());
	AssertInt(pUnwrap->miLayoutHeight, (int)pImage->GetHeight());

	//The layer saved and loaded keeps its size.
	cFile.Init(MemoryFile());
	AssertTrue(cFile.Open(EFM_ReadWrite_Create));
	AssertTrue(pMesh->mcUVs.mcLayers.Get(0)->Save(&cFile));
	AssertTrue(cFile.Seek(0));
	AssertTrue(cLoaded.Load(&cFile));
	AssertInt(pUnwrap->miLayoutWidth, cLoaded.miLayoutWidth);
	AssertInt(pUnwrap->miLayoutHeight, cLoaded.miLayoutHeight);
	AssertLSize(pMesh->mcUVs.mcLayers.Get(0)->mcUVs.NumElements(), cLoaded.mcUVs.NumElements());
	cLoaded.Kill();
	cFile.Close();
	cFile.Kill();

	//Every mip level, each half the last (rounded up) to 1 by 1.
	pcDiffuse = pMaterial->GetImage(MI_Diffuse);
	iWidth = pUnwrap->miLayoutWidth;
	iHeight = pUnwrap->miLayoutHeight;
	bAll = true;
	for (i = 0; i < pcDiffuse->mapLevels.NumElements(); i++)
	{
		iWidth = (iWidth + 1) / 2;
		iHeight = (iHeight + 1) / 2;
		pImage = pcDiffuse->mapLevels.Get(i);
		bAll &= ((int)pImage->GetWidth() == iWidth) && ((int)pImage->GetHeight() == iHeight);
	}
	AssertTrue(bAll);
	AssertTrue(pcDiffuse->mapLevels.NumElements() > 0);
	AssertInt(1, iWidth);
	AssertInt(1, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// A bake told to stop bakes no faces and no further levels: what's left
// of the first level is the colour of a texel no face covers.  One whose
// stop is never set is the bake it would be without.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeStopped(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshBake>		pBake;
	Ptr<CMesh>			pMesh;
	Ptr<CImage>			pWhole;
	Ptr<CImage>			pImage;
	CMaterialImage*		pcDiffuse;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	int32				iStop;
	size				uiLevels;
	size				uiBytes;
	size				i;
	bool				bAll;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pEditor->AddModifier<CMeshUnwrap>(TEST_MESH_BAKE_TEXELS_PER_UNIT);
	pBake = pEditor->AddModifier<CMeshBake>(OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)0, (uint8)0, (uint8)0)));
	pMesh = pEditor->GetOutput();
	pWhole = pBake->mpImage;
	uiLevels = pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mapLevels.NumElements();
	uiBytes = (size)pWhole->GetWidth() * (size)pWhole->GetHeight() * 3;
	AssertTrue(uiLevels > 0);

	//Not set: the same bake, every level.
	iStop = 0;
	pBake->SetStop(&iStop);
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	AssertSize(uiLevels, pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mapLevels.NumElements());
	AssertInt(0, memcmp(pWhole->GetData(), pBake->mpImage->GetData(), uiBytes));

	//Set: the first level alone, with nothing of the black texture in it.
	iStop = 1;
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	pcDiffuse = pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse);
	AssertSize(0, pcDiffuse->mapLevels.NumElements());
	pImage = pcDiffuse->mpImage;
	AssertInt((int)pWhole->GetWidth(), (int)pImage->GetWidth());
	bAll = true;
	for (i = 0; i < uiBytes; i++)
	{
		bAll &= (((uint8*)pImage->GetData())[i] == 255);
	}
	AssertTrue(bAll);
	AssertFalse(memcmp(pWhole->GetData(), pImage->GetData(), uiBytes) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A mid grey whose height rises mfSlope for each unit along x, and which
// glows mfGlow.
//
//////////////////////////////////////////////////////////////////////////
class CTestSolidRise : public CSolidTexture
{
CONSTRUCTABLE(CTestSolidRise);
DESTRUCTABLE(CTestSolidRise);
public:
	float32	mfSlope;
	float32	mfGlow;

	void Init(float32 fSlope, float32 fGlow)
	{
		PreInit();
		CSolidTexture::Init();
		mfSlope = fSlope;
		mfGlow = fGlow;
		PostInit();
	}

	void Class(void) override
	{
		CSolidTexture::Class();
		U_Float32(mfSlope);
		U_Float32(mfGlow);
	}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		psSample->InitValue(0.5f);
		psSample->fHeight = mfSlope * psPosition->x;
		psSample->fGlow = mfGlow;
	}
};


//////////////////////////////////////////////////////////////////////////
//
// The red of the texel at (9, 6) of the square baked 16 by 16 with a
// height rising fSlope along x.
//
//////////////////////////////////////////////////////////////////////////
static int TestBakeRelief(CMesh* pcMesh, float32 fSlope, float32 fGlow, float32 fRelief)
{
	SMeshBakeSettings	sSettings;

	sSettings.Init();
	sSettings.fRelief = fRelief;
	sSettings.sLight.Init(-0.6f, 0.0f, 0.8f);
	return Get8BitRedColour(TestBakeTexel(&BakeMeshTexture(LT_Persistent, pcMesh, 0, &OPMalloc<CTestSolidRise>(fSlope, fGlow), 16, 16, NULL, &sSettings), 9, 6));
}


//////////////////////////////////////////////////////////////////////////
//
// The square faces up, and the light is at (-0.6, 0, 0.8): 0.8 of it falls
// on the smooth square.  A height rising 0.75 a unit along x tilts the
// normal to (-0.6, 0, 0.8), square on to the light (1.0 of it), so the
// grey is 1.2 times as bright; falling 0.75 it's tilted to (0.6, 0, 0.8)
// (0.28 of the light), 0.48 times as bright.  A flat height, or no relief,
// leaves the grey alone; half the relief is half the change; a texel that
// glows is changed that much less.  A texture placed twice the size is
// raised twice as far over twice the distance, and looks the same.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeRelief(void)
{
	Ptr<CTestSolidRise>	pRise;
	Ptr<CImage>			pImage;
	CMesh				cMesh;
	SMeshBakeSettings	sSettings;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;

	TestBakeSquare(&cMesh);
	AssertInt(128, TestBakeRelief(&cMesh, 0.0f, 0.0f, 1.0f));
	AssertInt(153, TestBakeRelief(&cMesh, 0.75f, 0.0f, 1.0f));
	AssertInt(61, TestBakeRelief(&cMesh, -0.75f, 0.0f, 1.0f));
	AssertInt(128, TestBakeRelief(&cMesh, 0.75f, 0.0f, 0.0f));
	AssertInt(140, TestBakeRelief(&cMesh, 0.75f, 0.0f, 0.5f));
	AssertInt(128, TestBakeRelief(&cMesh, -0.75f, 1.0f, 1.0f));
	AssertInt(94, TestBakeRelief(&cMesh, -0.75f, 0.5f, 1.0f));

	sSettings.Init();
	AssertFloat(0.0f, sSettings.fRelief, 6);
	sSettings.fRelief = 1.0f;
	sSettings.sLight.Init(-0.6f, 0.0f, 0.8f);
	pRise = OPMalloc<CTestSolidRise>(0.75f, 0.0f);
	sOrigin.Init(0, 0, 0);
	sX.Init(1, 0, 0);
	sY.Init(0, 1, 0);
	pRise->Place(&sOrigin, &sX, &sY, 2.0f);
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pRise, 16, 16, NULL, &sSettings);
	AssertInt(153, Get8BitRedColour(TestBakeTexel(&pImage, 9, 6)));
	AssertInt(153, Get8BitRedColour(TestBakeTexel(&pImage, 5, 10)));

	//Turned a quarter about z, the height rises along the world's y, across the light: the normal is tilted to (0, -0.6, 0.8),
	//neither towards the light nor from it but less up, 0.64 of the light, so the grey is 0.84 times as bright.
	sX.Init(0, 1, 0);
	sY.Init(-1, 0, 0);
	pRise->Place(&sOrigin, &sX, &sY, 1.0f);
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pRise, 16, 16, NULL, &sSettings);
	AssertInt(107, Get8BitRedColour(TestBakeTexel(&pImage, 9, 6)));
	cMesh.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertBakeNormal(int iX, int iY, int iZ, ARGB32 uiTexel)
{
	AssertTrue(abs(iX - (int)Get8BitRedColour(uiTexel)) <= 1);
	AssertTrue(abs(iY - (int)Get8BitGreenColour(uiTexel)) <= 1);
	AssertTrue(abs(iZ - (int)Get8BitBlueColour(uiTexel)) <= 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The normals baked beside the colours: each of x, y and z from -1 at 0 to
// 1 at 255, in the mesh's space.  A flat height's are the square's own, up:
// (128, 128, 255).  Rising 0.75 along x they're (-0.6, 0, 0.8): (51, 128,
// 230); rising along y, (128, 51, 230).  A texel off the square has its
// nearest's.  The colours are as they'd be without the normals.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeNormals(void)
{
	Ptr<CTestSolidRise>	pRise;
	Ptr<CImage>			pImage;
	Ptr<CImage>			pNormals;
	CMesh				cMesh;
	SMeshBakeSettings	sSettings;
	SFloat32Vec3		sOrigin;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;

	TestBakeSquare(&cMesh);
	sSettings.Init();

	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &OPMalloc<CTestSolidRise>(0.0f, 0.0f), 16, 16, NULL, &sSettings, pNormals);
	AssertNotNull(&pNormals);
	AssertInt(16, (int)pNormals->GetWidth());
	AssertInt(16, (int)pNormals->GetHeight());
	AssertBakeNormal(128, 128, 255, TestBakeTexel(&pNormals, 9, 6));
	AssertBakeNormal(128, 128, 255, TestBakeTexel(&pNormals, 0, 0));
	AssertInt(128, Get8BitRedColour(TestBakeTexel(&pImage, 9, 6)));

	pRise = OPMalloc<CTestSolidRise>(0.75f, 0.0f);
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pRise, 16, 16, NULL, &sSettings, pNormals);
	AssertBakeNormal(51, 128, 230, TestBakeTexel(&pNormals, 9, 6));
	AssertBakeNormal(51, 128, 230, TestBakeTexel(&pNormals, 5, 10));
	AssertBakeNormal(51, 128, 230, TestBakeTexel(&pNormals, 15, 15));
	AssertInt(128, Get8BitRedColour(TestBakeTexel(&pImage, 9, 6)));

	sOrigin.Init(0, 0, 0);
	sX.Init(0, 1, 0);
	sY.Init(-1, 0, 0);
	pRise->Place(&sOrigin, &sX, &sY, 1.0f);
	BakeMeshTexture(LT_Persistent, &cMesh, 0, &pRise, 16, 16, NULL, &sSettings, pNormals);
	AssertBakeNormal(128, 51, 230, TestBakeTexel(&pNormals, 9, 6));

	AssertNull(&BakeMeshTexture(LT_Persistent, &cMesh, 1, &pRise, 16, 16, NULL, &sSettings, pNormals));
	cMesh.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A box baked with a texture that doesn't average itself: level 0 is one
// sample a texel, level 1 two each way, level 2 four, and so are the
// levels after, as four is the most.  With the most at one, every level
// is one sample.  (Without relief, which takes two each way at least.)
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeModifierSamples(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshBake>		pBake;
	Ptr<CMesh>			pMesh;
	Ptr<CTestSolidStep>	pStep;
	Ptr<CImage>			pLevel;
	Ptr<CImage>			pExpected;
	CMaterialImage*		pcDiffuse;
	SMeshBakeSettings	sSettings;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;
	size				i;
	int					iMost;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pStep = OPMalloc<CTestSolidStep>(0.3f);
	for (iMost = MESH_BAKE_SAMPLES; iMost >= 1; iMost -= (MESH_BAKE_SAMPLES - 1))
	{
		pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
		pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
		pEditor->AddModifier<CMeshUnwrap>(TEST_MESH_BAKE_TEXELS_PER_UNIT);
		pBake = pEditor->AddModifier<CMeshBake>(pStep);
		AssertInt(MESH_BAKE_SAMPLES, pBake->miSamples);
		pBake->miSamples = iMost;
		pBake->mfRelief = 0.0f;
		pMesh = pEditor->GetOutput();
		pcDiffuse = pMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse);
		AssertTrue(pcDiffuse->mapLevels.NumElements() >= 4);

		sSettings.Init();
		pLevel = pcDiffuse->mpImage;
		for (i = 0; i < 4; i++)
		{
			pExpected = BakeMeshTexture(LT_Persistent, &pMesh, 0, &pStep, (int)pLevel->GetWidth(), (int)pLevel->GetHeight(), NULL, &sSettings);
			AssertInt(0, memcmp(pExpected->GetData(), pLevel->GetData(), pLevel->GetWidth() * pLevel->GetHeight() * 3));
			pLevel = pcDiffuse->mapLevels.Get(i);
			if ((sSettings.iSamples * 2) <= iMost)
			{
				sSettings.iSamples *= 2;
			}
		}
		AssertInt(iMost, sSettings.iSamples);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box baked with a flat height, its normals as colours: the colour
// image (and each level) is the bump image a bake with mbNormals makes,
// byte for byte, there's no bump image, and the material is unlit.  The
// top's texels face +z, (128, 128, 255), and the +x side's (255, 128,
// 128).  With mbNormalColours off again it's the colour.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeModifierNormalColours(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshBake>		pBake;
	Ptr<CMaterial>		pMaterial;
	Ptr<CMaterial>		pBumped;
	CMaterialImage*		pcBumps;
	CMaterialImage*		pcColours;
	Ptr<CImage>			pNormals;
	uint8*				puiTexel;
	bool				bSame;
	bool				bUp;
	bool				bRight;
	size				i;
	size				uiTexels;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pEditor->AddModifier<CMeshUnwrap>(TEST_MESH_BAKE_TEXELS_PER_UNIT);
	pBake = pEditor->AddModifier<CMeshBake>(OPMalloc<CTestSolidRise>(0.0f, 0.0f));
	AssertFalse(pBake->mbNormalColours);

	pBake->mbNormals = true;
	pEditor->mcModifiers.Touch();
	pBumped = pEditor->GetOutput()->mcMaterials.mapMaterials.Get(0);
	AssertFalse(pBumped->msProperties.mbUnlit);
	pcBumps = pBumped->GetImage(MI_Bump);
	pNormals = pBake->mpNormals;

	pBake->mbNormalColours = true;
	pEditor->mcModifiers.Touch();
	pMaterial = pEditor->GetOutput()->mcMaterials.mapMaterials.Get(0);
	AssertTrue(pMaterial->msProperties.mbUnlit);
	AssertNull(&pMaterial->GetImage(MI_Bump)->mpImage);
	AssertNull(&pBake->mpNormals);
	pcColours = pMaterial->GetImage(MI_Diffuse);
	AssertTrue(&pcColours->mpImage == &pBake->mpImage);
	AssertInt((int)pNormals->GetWidth(), (int)pBake->mpImage->GetWidth());
	AssertInt((int)pNormals->GetHeight(), (int)pBake->mpImage->GetHeight());
	uiTexels = (size)pNormals->GetWidth() * (size)pNormals->GetHeight();
	bSame = memcmp(pNormals->GetData(), pBake->mpImage->GetData(), uiTexels * 3) == 0;
	AssertTrue(bSame);
	AssertSize(pcBumps->mapLevels.NumElements(), pcColours->mapLevels.NumElements());
	for (i = 0; i < pcColours->mapLevels.NumElements(); i++)
	{
		bSame = memcmp(pcBumps->mapLevels.Get(i)->GetData(), pcColours->mapLevels.Get(i)->GetData(), (size_t)pcBumps->mapLevels.Get(i)->GetWidth() * (size_t)pcBumps->mapLevels.Get(i)->GetHeight() * 3) == 0;
		AssertTrue(bSame);
	}

	bUp = false;
	bRight = false;
	puiTexel = (uint8*)pBake->mpImage->GetData();
	for (i = 0; i < uiTexels; i++)
	{
		bUp = bUp || ((puiTexel[i * 3] == 128) && (puiTexel[i * 3 + 1] == 128) && (puiTexel[i * 3 + 2] == 255));
		bRight = bRight || ((puiTexel[i * 3] == 255) && (puiTexel[i * 3 + 1] == 128) && (puiTexel[i * 3 + 2] == 128));
	}
	AssertTrue(bUp);
	AssertTrue(bRight);

	pBake->mbNormalColours = false;
	pBake->mbNormals = false;
	pEditor->mcModifiers.Touch();
	pMaterial = pEditor->GetOutput()->mcMaterials.mapMaterials.Get(0);
	AssertFalse(pMaterial->msProperties.mbUnlit);
	AssertInt(0x80, ((uint8*)pBake->mpImage->GetData())[0] & 0xF0);
}


//////////////////////////////////////////////////////////////////////////
//
// A bake starts with full relief from a unit light and no normals.  Asked
// for them, the material's bump image is the normals at the layout's
// size, with as many levels as the colours have, and the colour loses its
// relief.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeModifierNormals(void)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshBake>		pBake;
	Ptr<CMesh>			pMesh;
	Ptr<CMaterial>		pMaterial;
	Ptr<CImage>			pImage;
	bool				bSame;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pEditor->AddModifier<CMeshUnwrap>(TEST_MESH_BAKE_TEXELS_PER_UNIT);
	pBake = pEditor->AddModifier<CMeshBake>(OPMalloc<CTestSolidRise>(0.75f, 0.0f));
	AssertFloat(1.0f, pBake->mfRelief, 6);
	AssertFloat(1.0f, pBake->msLight.Magnitude(), 5);
	AssertFalse(pBake->mbNormals);

	pMaterial = pEditor->GetOutput()->mcMaterials.mapMaterials.Get(0);
	AssertNull(&pMaterial->GetImage(MI_Bump)->mpImage);
	AssertNull(&pBake->mpNormals);

	pBake->mbNormals = true;
	pEditor->mcModifiers.Touch();
	pMesh = pEditor->GetOutput();
	pMaterial = pMesh->mcMaterials.mapMaterials.Get(0);
	AssertNotNull(&pMaterial->GetImage(MI_Bump)->mpImage);
	AssertTrue(&pMaterial->GetImage(MI_Bump)->mpImage == &pBake->mpNormals);
	AssertInt(BS_Mesh, pMaterial->msProperties.meBumpSpace);
	AssertInt((int)pBake->mpImage->GetWidth(), (int)pBake->mpNormals->GetWidth());
	AssertInt((int)pBake->mpImage->GetHeight(), (int)pBake->mpNormals->GetHeight());
	AssertSize(pMaterial->GetImage(MI_Diffuse)->mapLevels.NumElements(), pMaterial->GetImage(MI_Bump)->mapLevels.NumElements());
	AssertTrue(pMaterial->GetImage(MI_Bump)->mapLevels.NumElements() > 0);

	//With normals the colour has no relief, as the renderers light the bumps: it's the colour baked with none.
	pImage = pBake->mpImage;
	pBake->mbNormals = false;
	pBake->mfRelief = 0.0f;
	pEditor->mcModifiers.Touch();
	pEditor->GetOutput();
	AssertInt((int)pImage->GetWidth(), (int)pBake->mpImage->GetWidth());
	AssertInt((int)pImage->GetHeight(), (int)pBake->mpImage->GetHeight());
	bSame = memcmp(pImage->GetData(), pBake->mpImage->GetData(), (size_t)pImage->GetWidth() * (size_t)pImage->GetHeight() * 3) == 0;
	AssertTrue(bSame);
	pBake->mfRelief = 1.0f;
	pEditor->mcModifiers.Touch();
	pEditor->GetOutput();
	bSame = memcmp(pImage->GetData(), pBake->mpImage->GetData(), (size_t)pImage->GetWidth() * (size_t)pImage->GetHeight() * 3) == 0;
	AssertFalse(bSame);
}


#ifndef __LIBC65__


#define TEST_BAKE_THREADS	4
#define TEST_BAKE_MAX_JOBS	64


class CTestBakeJobs;
struct STestBakeJob
{
	CTestBakeJobs*	pcJobs;
	JobFunction		fJob;
	void*			pvData;
	CNativeThread	cThread;
};


//////////////////////////////////////////////////////////////////////////
//
// Jobs that each run on a thread of their own, all at once, or with
// mbOneAtATime one after another (each still on its own thread).
//
//////////////////////////////////////////////////////////////////////////
class CTestBakeJobs : public CJobs
{
public:
	STestBakeJob	masJobs[TEST_BAKE_MAX_JOBS];
	int				miJobs;
	int				miHomeThread;
	int32			miRunElsewhere;  //How many jobs have run on a thread that isn't the one that made this.
	bool			mbOneAtATime;

	void Init(bool bOneAtATime)
	{
		miJobs = 0;
		miHomeThread = CurrentThreadId();
		miRunElsewhere = 0;
		mbOneAtATime = bOneAtATime;
	}

	void Run(JobFunction fJob, void* pvData) override;

	void Wait(void) override
	{
		int		i;

		for (i = 0; i < miJobs; i++)
		{
			if (!mbOneAtATime)
			{
				masJobs[i].cThread.Join();
			}
			masJobs[i].cThread.Kill();
		}
		miJobs = 0;
	}

	int NumThreads(void) override
	{
		return TEST_BAKE_THREADS;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestBakeJobRun(void* pvJob)
{
	STestBakeJob*	psJob;

	psJob = (STestBakeJob*)pvJob;
	if (CurrentThreadId() != psJob->pcJobs->miHomeThread)
	{
		AtomicAdd(&psJob->pcJobs->miRunElsewhere, 1);
	}
	psJob->fJob(psJob->pvData);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTestBakeJobs::Run(JobFunction fJob, void* pvData)
{
	STestBakeJob*	psJob;

	psJob = &masJobs[miJobs];
	miJobs++;
	psJob->pcJobs = this;
	psJob->fJob = fJob;
	psJob->pvData = pvData;
	psJob->cThread.Init();
	psJob->cThread.Start(TestBakeJobRun, psJob);
	if (mbOneAtATime)
	{
		psJob->cThread.Join();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A texture that does what one mustn't where it is sampled: it copies a
// Ptr, which counts on its object.
//
//////////////////////////////////////////////////////////////////////////
class CTestSolidHolder : public CSolidTexture
{
CONSTRUCTABLE(CTestSolidHolder);
DESTRUCTABLE(CTestSolidHolder);
public:
	Ptr<CSolidTexture>	mpInput;

	void Init(Ptr<CSolidTexture> pInput)
	{
		PreInit();
		CSolidTexture::Init();
		mpInput = pInput;
		PostInit();
	}

	void Class(void) override
	{
		CSolidTexture::Class();
		M_Pointer(mpInput);
	}

protected:
	void TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample) override
	{
		Ptr<CSolidTexture>	pHeld = mpInput;

		pHeld->Sample(psPosition, psNormal, fWidth, psSample);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// A box, unwrapped at 32 texels a unit, with a checker on it as its only
// modifiers: baked with pcJobs or, with NULL, on this thread.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMaterial> TestBakeBoxMaterial(Ptr<CSolidTexture> pTexture, CJobs* pcJobs)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshBake>		pBake;
	Ptr<CMesh>			pMesh;
	SFloat32Vec3		sX;
	SFloat32Vec3		sY;
	SFloat32Vec3		sZ;
	SFloat32Vec3		sStart;

	sX.Init(2, 0, 0);
	sY.Init(0, 1, 0);
	sZ.Init(0, 0, 0.5f);
	sStart.Init(-1, -0.5f, -0.25f);
	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pEditor->AddModifier<CMeshBoxEditor>(&sX, &sY, &sZ, &sStart, 1, 1, 1);
	pEditor->AddModifier<CMeshUnwrap>(TEST_MESH_BAKE_TEXELS_PER_UNIT);
	pBake = pEditor->AddModifier<CMeshBake>(pTexture);
	pBake->mbNormals = true;
	pBake->SetJobs(pcJobs);
	pMesh = pEditor->GetOutput();
	return pMesh->mcMaterials.mapMaterials.Get(0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool TestBakeSameImage(Ptr<CImage> pFirst, Ptr<CImage> pSecond)
{
	if ((pFirst->GetWidth() != pSecond->GetWidth()) || (pFirst->GetHeight() != pSecond->GetHeight()))
	{
		return false;
	}
	return memcmp(pFirst->GetData(), pSecond->GetData(), (size_t)pFirst->GetWidth() * (size_t)pFirst->GetHeight() * 3) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A bake whose rows are shared among threads is the same, byte for byte,
// as the bake on one: the colour and the normals, at every level.  And
// its threads never count on an object (a Debug build would say).
//
// A texture that copies a Ptr where it is sampled is found out by a Debug
// build.  Its jobs run one at a time, so that what it does wrong harms
// nothing here.
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBakeJobs(void)
{
	Ptr<CSolidChecker>		pChecker;
	Ptr<CTestSolidHolder>	pHolder;
	Ptr<CMaterial>			pAlone;
	Ptr<CMaterial>			pShared;
	Ptr<CImage>				pImage;
	CTestBakeJobs			cJobs;
	CMaterialImage*			pcAlone;
	CMaterialImage*			pcShared;
	SMeshBakeSettings		sSettings;
	CMesh					cMesh;
	size					uiThreadErrors;
	size					i;
	int						iImage;
	bool					bSame;
	SLogConfig				sLogConfig;

	uiThreadErrors = ObjectsNumThreadErrors();
	pChecker = OPMalloc<CSolidChecker>(0.25f, Set32BitColour((uint8)0, (uint8)0, (uint8)0), Set32BitColour((uint8)255, (uint8)255, (uint8)255));
	cJobs.Init(false);
	pAlone = TestBakeBoxMaterial(pChecker, NULL);
	AssertInt(0, cJobs.miRunElsewhere);
	pShared = TestBakeBoxMaterial(pChecker, &cJobs);
	AssertTrue(cJobs.miRunElsewhere > TEST_BAKE_THREADS);

	for (iImage = 0; iImage < 2; iImage++)
	{
		pcAlone = pAlone->GetImage((iImage == 0) ? MI_Diffuse : MI_Bump);
		pcShared = pShared->GetImage((iImage == 0) ? MI_Diffuse : MI_Bump);
		AssertTrue(pcAlone->mpImage->GetHeight() > TEST_BAKE_THREADS);
		AssertTrue(TestBakeSameImage(pcAlone->mpImage, pcShared->mpImage));
		AssertTrue(pcAlone->mapLevels.NumElements() > 4);
		AssertSize(pcAlone->mapLevels.NumElements(), pcShared->mapLevels.NumElements());
		bSame = true;
		for (i = 0; i < pcAlone->mapLevels.NumElements(); i++)
		{
			bSame &= TestBakeSameImage(pcAlone->mapLevels.Get(i), pcShared->mapLevels.Get(i));
		}
		AssertTrue(bSame);
	}
	AssertSize(uiThreadErrors, ObjectsNumThreadErrors());

	TestBakeSquare(&cMesh);
	pHolder = OPMalloc<CTestSolidHolder>(pChecker);
	cJobs.Init(true);
	sSettings.Init();
	sSettings.pcJobs = &cJobs;
	sLogConfig = gcLogger.SetSilent();
	pImage = BakeMeshTexture(LT_Persistent, &cMesh, 0, &pHolder, 4, 4, NULL, &sSettings);
	gcLogger.SetConfig(&sLogConfig);
	AssertTrue(TestBakeSameImage(pImage, BakeMeshTexture(LT_Persistent, &cMesh, 0, &pChecker, 4, 4)));
	AssertInt(4, cJobs.miRunElsewhere);
#ifdef _DEBUG
	AssertTrue(ObjectsNumThreadErrors() > uiThreadErrors);
#else
	AssertSize(uiThreadErrors, ObjectsNumThreadErrors());
#endif // _DEBUG
	cMesh.Kill();
}


#endif // !__LIBC65__


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeshBake(void)
{
	BeginTests();

	DataIOInit();
	ObjectsInit();
	TestMeshBakeChecker();
	TestMeshBakeSample();
	TestMeshBakeSquare();
	TestMeshBakeSamples();
	TestMeshBakeRelief();
	TestMeshBakeNormals();
	ObjectsFlush();
	TestMeshBakeModifier();
	TestMeshBakeStopped();
	TestMeshBakeModifierSamples();
	TestMeshBakeModifierNormals();
	TestMeshBakeModifierNormalColours();
#ifndef __LIBC65__
	TestMeshBakeJobs();
#endif // !__LIBC65__
	ObjectsDiscard();
	ObjectsKill(false);
	DataIOKill();

	TestStatistics();
}

