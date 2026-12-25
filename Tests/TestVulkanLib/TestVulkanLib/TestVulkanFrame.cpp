#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogToMemory.h"
#include "BaseLib/Mallocator.h"
#include "BaseLib/NumberControl.h"
#include "StandardLib/Objects.h"
#include "SupportLib/AnimationPlayer.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Image.h"
#include "SupportLib/Instance.h"
#include "SupportLib/Light.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "SupportLib/SceneParticles.h"
#include "SupportLib/Skeleton.h"
#include "RenderLib/ParticleQuads.h"
#include "RenderLib/RenderLines.h"
#include "RenderLib/RenderScene.h"
#include "RasterLib/RasterTarget.h"
#include "RasterRenderLib/RasterFrame.h"
#include "RasterRenderLib/RasterRenderFactory.h"
#include "SupportLib/MaterialImage.h"
#include "VulkanLib/VulkanFrame.h"
#include "VulkanLib/VulkanTexture.h"
#include "VulkanLib/VulkanRenderFactory.h"
#include "TestLib/Assert.h"


#define TEST_VULKAN_WIDTH		200
#define TEST_VULKAN_HEIGHT		150
#define TEST_VULKAN_BACKGROUND	0xFF102030
#define TEST_VULKAN_SCALE		1000
#define TEST_VULKAN_GOOBER		".." _FS_ ".." _FS_ "TestSupportLib" _FS_ "TestSupportLib" _FS_ "Input" _FS_ "Scene" _FS_ "Goober.DRG"


//How alike the two renderers' frames are.
struct STestVulkanLikeness
{
	int		iCovered;		//Pixels either drew on.
	int		iDisagree;		//Of those, pixels only one drew on.
	float64	fMeanDifference;	//The mean of the largest difference of a channel, where both drew.
};


//////////////////////////////////////////////////////////////////////////
//
// A quad wound anticlockwise from outside the box whose middle is
// psMiddle, whatever order its corners are given in around it.
//
//////////////////////////////////////////////////////////////////////////
static void AddTestVulkanQuad(CMeshEditor* pcEditor, SFloat32Vec3* asCorners, int a, int b, int c, int d, SFloat32Vec3* psMiddle)
{
	SFloat32Vec3	sAB;
	SFloat32Vec3	sAC;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sOut;
	int				iSwap;

	sAB.Init(asCorners[b].x - asCorners[a].x, asCorners[b].y - asCorners[a].y, asCorners[b].z - asCorners[a].z);
	sAC.Init(asCorners[c].x - asCorners[a].x, asCorners[c].y - asCorners[a].y, asCorners[c].z - asCorners[a].z);
	sNormal.Init(sAB.y * sAC.z - sAB.z * sAC.y, sAB.z * sAC.x - sAB.x * sAC.z, sAB.x * sAC.y - sAB.y * sAC.x);
	sOut.Init((asCorners[a].x + asCorners[c].x) * 0.5f - psMiddle->x, (asCorners[a].y + asCorners[c].y) * 0.5f - psMiddle->y, (asCorners[a].z + asCorners[c].z) * 0.5f - psMiddle->z);
	if (sNormal.x * sOut.x + sNormal.y * sOut.y + sNormal.z * sOut.z < 0.0f)
	{
		iSwap = b;
		b = d;
		d = iSwap;
	}
	pcEditor->AddFace(a, b, c);
	pcEditor->AddFace(a, c, d);
}


//////////////////////////////////////////////////////////////////////////
//
// A box of one material, with a flat normal on each face.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestVulkanBox(float32 fSize, float32 fAlpha, float32 fRed, float32 fGreen, float32 fBlue)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMaterial>		pMaterial;
	CMesh*				pcMesh;
	SFloat32Vec3		asCorners[8];
	SFloat32Vec3		sMiddle;
	int					i;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcNormals.mbInUse = true;
	pcMesh->mcMaterials.mbInUse = true;
	pMaterial = OPMalloc<CMaterial>();
	pMaterial->msProperties.mcDiffuseColour.Init(fAlpha, fRed, fGreen, fBlue);
	pcMesh->mcMaterials.mapMaterials.Add(pMaterial);

	for (i = 0; i < 8; i++)
	{
		asCorners[i].Init((i & 1) ? fSize * 0.5f : -fSize * 0.5f, (i & 2) ? fSize * 0.5f : -fSize * 0.5f, (i & 4) ? fSize * 0.5f : -fSize * 0.5f);
		pEditor->AddCorner(asCorners[i].x, asCorners[i].y, asCorners[i].z);
	}
	sMiddle.Init(0.0f, 0.0f, 0.0f);
	AddTestVulkanQuad(&pEditor, asCorners, 0, 1, 3, 2, &sMiddle);
	AddTestVulkanQuad(&pEditor, asCorners, 4, 5, 7, 6, &sMiddle);
	AddTestVulkanQuad(&pEditor, asCorners, 0, 1, 5, 4, &sMiddle);
	AddTestVulkanQuad(&pEditor, asCorners, 2, 3, 7, 6, &sMiddle);
	AddTestVulkanQuad(&pEditor, asCorners, 0, 2, 6, 4, &sMiddle);
	AddTestVulkanQuad(&pEditor, asCorners, 1, 3, 7, 5, &sMiddle);
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		pcMesh->mcMaterials.mcFaces.SetValue((size)i, 0);
	}
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddTestVulkanInstance(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor, SFloat4x4* psWorld)
{
	Ptr<CInstance>		pInstance;
	Ptr<CConnection>	pConnection;

	pConnection = OPMalloc<CConnection>();
	pConnection->msLocalMatrix = *psWorld;
	pConnection->msWorldMatrix = *psWorld;
	pInstance = OPMalloc<CInstance>();
	pInstance->mapConnections.Add(pConnection);
	pInstance->AddMesh(pEditor)->mapConnections.Add(pConnection);
	pScene->mapInstances.Add(pInstance);
}


//////////////////////////////////////////////////////////////////////////
//
// A white light.  Any but an ambient one has a connection, at the origin,
// for whoever asks to put where it is.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CLight> AddTestVulkanLight(Ptr<CScene> pScene, ELightType eType, float32 fIntensity)
{
	Ptr<CLight>	pLight;

	pLight = OPMalloc<CLight>();
	pLight->meType = eType;
	pLight->mfIntensity = fIntensity;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	if (eType != LT_Ambient)
	{
		pLight->mpConnection = OPMalloc<CConnection>();
	}
	pScene->mapLights.Add(pLight);
	return pLight;
}


//////////////////////////////////////////////////////////////////////////
//
// A camera looking down -z, which sees as far to each side as it's away.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CCamera> AddTestVulkanCamera(Ptr<CScene> pScene, float32 fX, float32 fY, float32 fZ)
{
	Ptr<CCamera>	pCamera;

	pCamera = OPMalloc<CCamera>();
	pCamera->mfFOV = 3.14159265f / 2.0f;
	pCamera->mfNear = 0.1f;
	pCamera->mfFar = 10.0f;
	pCamera->mpConnection = OPMalloc<CConnection>();
	Float4x4Translation(&pCamera->mpConnection->msWorldMatrix, fX, fY, fZ);
	pScene->mapCameras.Add(pCamera);
	return pCamera;
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of row y aren't the background, and the first.
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanInRow(uint32* puiPixels, int y, int* piFirst)
{
	int	x;
	int	iFound;

	iFound = 0;
	for (x = TEST_VULKAN_WIDTH - 1; x >= 0; x--)
	{
		if (puiPixels[y * TEST_VULKAN_WIDTH + x] != TEST_VULKAN_BACKGROUND)
		{
			*piFirst = x;
			iFound++;
		}
	}
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A red box turned about y, a green one turned about x and y, a half
// transparent blue one in front, and a camera a little above them looking
// along -z, the scene's first.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CScene> TestVulkanScene(void)
{
	Ptr<CScene>		pScene;
	Ptr<CCamera>	pCamera;
	SFloat4x4		sTurn;
	SFloat4x4		sTilt;
	SFloat4x4		sWorld;

	pScene = OPMalloc<CScene>();
	Float4x4RotationY(&sWorld, 0.5f);
	AddTestVulkanInstance(pScene, TestVulkanBox(2.0f, 1.0f, 0.9f, 0.2f, 0.2f), &sWorld);

	Float4x4RotationY(&sTurn, 0.8f);
	Float4x4RotationX(&sTilt, 0.6f);
	Float4x4Multiply(&sWorld, &sTurn, &sTilt);
	sWorld.pos.Init(2.5f, 0.3f, -1.0f, 1.0f);
	AddTestVulkanInstance(pScene, TestVulkanBox(1.2f, 1.0f, 0.2f, 0.8f, 0.3f), &sWorld);

	Float4x4RotationY(&sWorld, -0.3f);
	sWorld.pos.Init(-1.2f, -0.2f, 1.5f, 1.0f);
	AddTestVulkanInstance(pScene, TestVulkanBox(1.0f, 0.5f, 0.2f, 0.3f, 1.0f), &sWorld);

	pCamera = OPMalloc<CCamera>();
	pCamera->mfFOV = 0.9f;
	pCamera->mfNear = 0.1f;
	pCamera->mfFar = 100.0f;
	pCamera->mpConnection = OPMalloc<CConnection>();
	Float4x4RotationX(&sWorld, -0.15f);
	sWorld.pos.Init(0.0f, 1.2f, 7.0f, 1.0f);
	pCamera->mpConnection->msLocalMatrix = sWorld;
	pCamera->mpConnection->msWorldMatrix = sWorld;
	pScene->mapCameras.Add(pCamera);
	return pScene;
}


//////////////////////////////////////////////////////////////////////////
//
// Ambient, a light far away above and to the right, and a point light in
// front that falls off: white, or coloured (red, green and blue).
//
//////////////////////////////////////////////////////////////////////////
static void AddTestVulkanLights(Ptr<CScene> pScene, bool bColoured)
{
	Ptr<CLight>	pLight;
	SFloat4x4	sTurn;
	SFloat4x4	sTilt;

	pLight = OPMalloc<CLight>();
	pLight->meType = LT_Ambient;
	pLight->mfIntensity = 0.2f;
	pLight->msColour.Init(1.0f, 1.0f, bColoured ? 0.3f : 1.0f, bColoured ? 0.3f : 1.0f);
	pScene->mapLights.Add(pLight);

	pLight = OPMalloc<CLight>();
	pLight->meType = LT_Directional;
	pLight->mfIntensity = 0.6f;
	pLight->msColour.Init(1.0f, bColoured ? 0.3f : 1.0f, 1.0f, bColoured ? 0.4f : 1.0f);
	pLight->mpConnection = OPMalloc<CConnection>();
	Float4x4RotationY(&sTurn, 0.7f);
	Float4x4RotationX(&sTilt, -0.8f);
	Float4x4Multiply(&pLight->mpConnection->msWorldMatrix, &sTilt, &sTurn);
	pScene->mapLights.Add(pLight);

	pLight = OPMalloc<CLight>();
	pLight->meType = LT_Omni;
	pLight->mfIntensity = 0.8f;
	pLight->msColour.Init(1.0f, bColoured ? 0.2f : 1.0f, bColoured ? 0.4f : 1.0f, 1.0f);
	pLight->meDecay = LDT_Linear;
	pLight->mfDecayStart = 2.0f;
	pLight->mfRange = 12.0f;
	pLight->mpConnection = OPMalloc<CConnection>();
	Float4x4Translation(&pLight->mpConnection->msWorldMatrix, -2.0f, 2.0f, 3.0f);
	pScene->mapLights.Add(pLight);
}


//////////////////////////////////////////////////////////////////////////
//
// A little ambient and a spot above and in front of the middle, shining at
// it, its cone 0.3 radians inside and 0.6 out.
//
//////////////////////////////////////////////////////////////////////////
static void AddTestVulkanSpot(Ptr<CScene> pScene)
{
	Ptr<CLight>	pLight;
	SFloat4x4*	psWorld;

	AddTestVulkanLight(pScene, LT_Ambient, 0.1f);

	pLight = OPMalloc<CLight>();
	pLight->meType = LT_Spot;
	pLight->mfIntensity = 1.0f;
	pLight->msColour.Init(1.0f, 1.0f, 0.9f, 0.8f);
	pLight->mfConeInner = 0.3f;
	pLight->mfConeOuter = 0.6f;
	pLight->mpConnection = OPMalloc<CConnection>();
	psWorld = &pLight->mpConnection->msWorldMatrix;
	psWorld->Identity();
	psWorld->y.Init(0.0f, 0.70710678f, -0.70710678f, 0.0f);
	psWorld->z.Init(0.0f, 0.70710678f, 0.70710678f, 0.0f);
	psWorld->pos.Init(0.0f, 3.0f, 3.0f, 1.0f);
	pScene->mapLights.Add(pLight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanChannelDifference(uint32 uiA, uint32 uiB)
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
static void TestVulkanCompare(uint32* puiRaster, uint32* puiVulkan, STestVulkanLikeness* psLikeness)
{
	int		i;
	int		iBoth;
	bool	bRaster;
	bool	bVulkan;
	float64	fTotal;

	psLikeness->iCovered = 0;
	psLikeness->iDisagree = 0;
	iBoth = 0;
	fTotal = 0.0;
	for (i = 0; i < TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT; i++)
	{
		bRaster = (puiRaster[i] & 0xFFFFFF) != (TEST_VULKAN_BACKGROUND & 0xFFFFFF);
		bVulkan = (puiVulkan[i] & 0xFFFFFF) != (TEST_VULKAN_BACKGROUND & 0xFFFFFF);
		if (bRaster || bVulkan)
		{
			psLikeness->iCovered++;
		}
		if (bRaster != bVulkan)
		{
			psLikeness->iDisagree++;
		}
		else if (bRaster)
		{
			iBoth++;
			fTotal += TestVulkanChannelDifference(puiRaster[i], puiVulkan[i]);
		}
	}
	psLikeness->fMeanDifference = (iBoth > 0) ? fTotal / iBoth : 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
// The scene drawn iWidth by iHeight by the raster renderer and by Vulkan,
// which draws uiInstances, both with bumps lit as eBumps says, and shaded as
// psShading does if it isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
//noinspection LongParameterList: what's drawn, how, how large and where to; most tests leave how out.
static void TestVulkanDrawBoth(Ptr<CScene> pScene, Ptr<CCamera> pCamera, CVulkanRenderFactory* pcVulkanFactory, size uiInstances, int32 iWidth, int32 iHeight, uint32* puiRaster, uint32* puiVulkan, ERenderBumps eBumps = REB_FarLights, SRenderShading* psShading = NULL)
{
	CRasterRenderFactory	cRasterFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CRasterFrame>		pRasterFrame;
	Ptr<CVulkanFrame>		pVulkanFrame;
	Ptr<CRenderer>			pRasterRenderer;
	Ptr<CRenderer>			pVulkanRenderer;

	cRasterFactory.Init(TEST_VULKAN_SCALE);
	cRasteriser.Init();
	cTarget.Init(puiRaster, iWidth, iHeight, iWidth);
	cTarget.Clear(TEST_VULKAN_BACKGROUND);
	pRasterRenderer = cRasterFactory.CreateRenderer();
	pRasterRenderer->SetBumps(eBumps);
	pRasterFrame = OTMalloc<CRasterFrame>(OTMalloc<CRenderScene>(pScene, &cRasterFactory, pRasterRenderer), pCamera);
	if (psShading)
	{
		pRasterFrame->SetShading(psShading);
	}
	pRasterFrame->Draw(&cRasteriser, &cTarget);

	pVulkanRenderer = pcVulkanFactory->CreateRenderer();
	pVulkanRenderer->SetBumps(eBumps);
	pVulkanFrame = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcVulkanFactory, pVulkanRenderer), pCamera);
	if (psShading)
	{
		pVulkanFrame->SetShading(psShading);
	}
	AssertTrue(pVulkanFrame->Draw(puiVulkan, iWidth, iHeight, TEST_VULKAN_BACKGROUND));
	AssertSize(uiInstances, pVulkanFrame->NumInstances());

	pVulkanFrame = NULL;
	pRasterFrame = NULL;
	pVulkanRenderer = NULL;
	pRasterRenderer = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cRasterFactory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How alike the scene is drawn by the raster renderer and by Vulkan, which
// draws uiInstances.
//
//////////////////////////////////////////////////////////////////////////
static void TestVulkanLikeness(Ptr<CScene> pScene, Ptr<CCamera> pCamera, CVulkanRenderFactory* pcVulkanFactory, size uiInstances, STestVulkanLikeness* psLikeness)
{
	uint32*	puiRaster;
	uint32*	puiVulkan;

	puiRaster = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	puiVulkan = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	TestVulkanDrawBoth(pScene, pCamera, pcVulkanFactory, uiInstances, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, puiRaster, puiVulkan);
	TestVulkanCompare(puiRaster, puiVulkan, psLikeness);
	free(puiVulkan);
	free(puiRaster);
}


//////////////////////////////////////////////////////////////////////////
//
// They round differently at the edges of triangles and the rasteriser
// shades in integers, so they're alike, not the same: nearly every pixel
// drawn by one is drawn by the other, in nearly the same colour.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanLikeRaster(Ptr<CScene> pScene, Ptr<CCamera> pCamera, CVulkanRenderFactory* pcVulkanFactory, size uiInstances)
{
	STestVulkanLikeness	sLikeness;

	TestVulkanLikeness(pScene, pCamera, pcVulkanFactory, uiInstances, &sLikeness);
	AssertTrue(sLikeness.iCovered > TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT / 10);
	AssertTrue(sLikeness.iDisagree * 50 < sLikeness.iCovered);
	AssertTrue(sLikeness.fMeanDifference < 4.0);
}


//////////////////////////////////////////////////////////////////////////
//
// Lit by the scene's lights, and by the light the rasteriser has always
// had when it has none.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameLikeRaster(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>		pScene;
	Ptr<CCamera>	pCamera;

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 3);
	AddTestVulkanLights(pScene, false);
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 3);

	//Coloured: a red ambient, a green light far away and a blue point light, each channel shaded on its own.
	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AddTestVulkanLights(pScene, true);
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 3);

	//A spot's cone.
	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AddTestVulkanSpot(pScene);
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 3);
}


//////////////////////////////////////////////////////////////////////////
//
// A set of particles in a row across the front of the scene, of colours
// that differ, with pMaterial (NULL for none, a white disc).
//
//////////////////////////////////////////////////////////////////////////
static void AddTestVulkanParticles(Ptr<CScene> pScene, float32 fY, Ptr<CMaterial> pMaterial)
{
	Ptr<CSceneParticles>	pParticles;
	int						i;

	pParticles = OPMalloc<CSceneParticles>();
	for (i = 0; i < 9; i++)
	{
		*pParticles->mafPositions.Add() = -2.0f + 0.5f * i;
		*pParticles->mafPositions.Add() = fY;
		*pParticles->mafPositions.Add() = 1.0f;
		*pParticles->mafColours.Add() = (i & 1) ? 1.0f : 0.2f;
		*pParticles->mafColours.Add() = (i & 2) ? 1.0f : 0.3f;
		*pParticles->mafColours.Add() = (i & 4) ? 1.0f : 0.4f;
		*pParticles->mafRadii.Add() = 0.15f;
	}
	pParticles->mpMaterial = pMaterial;
	pScene->mapParticles.Add(pParticles);
}


//A strip of four cells, each four texels square: red, green, blue and white.
static const uint8	gaauiTestStripCells[4][3] = { { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 }, { 255, 255, 255 } };


//////////////////////////////////////////////////////////////////////////
//
// A material whose diffuse image is the strip, blended by its alpha (all
// one).
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMaterial> TestVulkanStripMaterial(void)
{
	Ptr<CMaterial>	pMaterial;
	Ptr<CImage>		pImage;
	uint8*			puiTexel;
	int				x;
	int				y;

	pImage = OPMalloc<CImage>((uint32)16, (uint32)4, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	puiTexel = (uint8*)pImage->GetData();
	for (y = 0; y < 4; y++)
	{
		for (x = 0; x < 16; x++)
		{
			puiTexel[0] = gaauiTestStripCells[x / 4][0];
			puiTexel[1] = gaauiTestStripCells[x / 4][1];
			puiTexel[2] = gaauiTestStripCells[x / 4][2];
			puiTexel[3] = 255;
			puiTexel += 4;
		}
	}
	pMaterial = OPMalloc<CMaterial>();
	pMaterial->mszName.Append("Strip");
	pMaterial->msProperties.mcDiffuseColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pMaterial->msProperties.meOpacity = MO_Translucent;
	pMaterial->GetImage(MI_Diffuse)->mpImage = pImage;
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
// Particle uiParticle shows cell iCell of the strip.
//
//////////////////////////////////////////////////////////////////////////
static void TestVulkanSetCell(Ptr<CSceneParticles> pParticles, lsize uiParticle, int iCell)
{
	while (pParticles->mafCells.NumElements() < (uiParticle + 1) * 4)
	{
		*pParticles->mafCells.Add() = 0.0f;
	}
	*pParticles->mafCells.Get(uiParticle * 4) = 0.25f * iCell;
	*pParticles->mafCells.Get(uiParticle * 4 + 1) = 0.0f;
	*pParticles->mafCells.Get(uiParticle * 4 + 2) = 0.25f * (iCell + 1);
	*pParticles->mafCells.Get(uiParticle * 4 + 3) = 1.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// Particles drawn as the rasteriser draws them: discs blended by their
// alpha and glows added, in front of the scene, and cells of a strip.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameParticles(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>		pScene;
	Ptr<CCamera>	pCamera;
	int				i;

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AddTestVulkanLights(pScene, false);
	AddTestVulkanParticles(pScene, 0.5f, NULL);
	AddTestVulkanParticles(pScene, -0.5f, MakeParticleMaterial(LT_Persistent, true));
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 5);

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AddTestVulkanLights(pScene, false);
	AddTestVulkanParticles(pScene, 0.0f, TestVulkanStripMaterial());
	for (i = 0; i < 9; i++)
	{
		TestVulkanSetCell(pScene->mapParticles.Get(0), (lsize)i, i % 4);
	}
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// pKept drawn again, and a new frame of the same scene: the same bytes.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanKeptLikeNew(Ptr<CScene> pScene, Ptr<CCamera> pCamera, CVulkanRenderFactory* pcFactory, Ptr<CVulkanFrame> pKept, uint32* puiKept, uint32* puiNew)
{
	Ptr<CVulkanFrame>	pNew;

	AssertTrue(pKept->Draw(puiKept, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_BACKGROUND));
	pNew = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);
	AssertTrue(pNew->Draw(puiNew, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_BACKGROUND));
	AssertMemory(puiNew, puiKept, TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
}


//////////////////////////////////////////////////////////////////////////
//
// A frame drawn again and again keeps its particles' meshes and moves their
// corners as the camera turns and moves, the far ones made bigger to stay a
// pixel and a half across: each frame is the same bytes a new frame draws.
// Particles that age, their colours, intensities and cells changed in
// place, are drawn as they are now.  A set given more particles, or another
// material, is made again.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameParticlesKept(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>				pScene;
	Ptr<CCamera>			pCamera;
	Ptr<CVulkanFrame>		pKept;
	Ptr<CSceneParticles>	pParticles;
	SFloat4x4				sTurn;
	SFloat4x4				sTilt;
	SFloat4x4				sWorld;
	uint32*					puiKept;
	uint32*					puiNew;
	int						i;

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AddTestVulkanLights(pScene, false);
	AddTestVulkanParticles(pScene, 0.5f, NULL);
	AddTestVulkanParticles(pScene, -0.5f, MakeParticleMaterial(LT_Persistent, true));
	puiKept = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	puiNew = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	pKept = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);

	for (i = 0; i < 4; i++)
	{
		Float4x4RotationY(&sTurn, 0.15f * i);
		Float4x4RotationX(&sTilt, -0.15f + 0.1f * i);
		Float4x4Multiply(&sWorld, &sTilt, &sTurn);
		sWorld.pos.Init(0.4f * i, 1.2f, 7.0f + 4.0f * i, 1.0f);
		pCamera->mpConnection->msLocalMatrix = sWorld;
		pCamera->mpConnection->msWorldMatrix = sWorld;
		AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);
	}

	pParticles = pScene->mapParticles.Get(1);
	pParticles->mpMaterial = TestVulkanStripMaterial();
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);
	for (i = 0; i < 9; i++)
	{
		*pParticles->mafColours.Get(i * 3) = 1.0f - 0.1f * i;
		*pParticles->mafIntensities.Add() = 0.5f + 0.05f * i;
		TestVulkanSetCell(pParticles, (lsize)i, (i + 1) % 4);
	}
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);
	for (i = 0; i < 9; i++)
	{
		TestVulkanSetCell(pParticles, (lsize)i, (i + 2) % 4);
	}
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);

	pParticles = pScene->mapParticles.Get(0);
	*pParticles->mafPositions.Add() = 0.0f;
	*pParticles->mafPositions.Add() = 1.0f;
	*pParticles->mafPositions.Add() = 1.0f;
	*pParticles->mafColours.Add() = 1.0f;
	*pParticles->mafColours.Add() = 0.5f;
	*pParticles->mafColours.Add() = 0.0f;
	*pParticles->mafRadii.Add() = 0.3f;
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);

	pScene->mapParticles.Get(1)->mpMaterial = MakeParticleMaterial(LT_Persistent, false);
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);

	free(puiNew);
	free(puiKept);
}


//////////////////////////////////////////////////////////////////////////
//
// uiNumLines lines about the origin, one after another round a circle.
//
//////////////////////////////////////////////////////////////////////////
static void AddTestVulkanLines(Ptr<CRenderLines> pLines, size uiNumLines, float32 fRadius, ARGB32 uiColour, float32 fWidth)
{
	SFloat32Vec3	sStart;
	SFloat32Vec3	sEnd;
	float32			fTurn;
	size			i;

	for (i = 0; i < uiNumLines; i++)
	{
		fTurn = 6.2831853f * (float32)i / (float32)uiNumLines;
		sStart.Init(0.0f, 0.0f, 0.0f);
		sEnd.Init(fRadius * cosf(fTurn), fRadius * sinf(fTurn), 0.5f * sinf(fTurn * 3.0f));
		pLines->AddLine(&sStart, &sEnd, uiColour, fWidth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels are uiColour.
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanCount(uint32* puiPixels, uint32 uiColour)
{
	int	i;
	int	iFound;

	iFound = 0;
	for (i = 0; i < TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT; i++)
	{
		iFound += ((puiPixels[i] & 0xFFFFFF) == uiColour) ? 1 : 0;
	}
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Lines are drawn as the rasteriser draws them: as many pixels, but for
// those at their edges, of the lines' own colours.  Those that aren't on
// top are hidden by the boxes they go into, and those that are aren't.  A
// frame keeps their meshes: with more lines than it has room for, and with
// fewer, from somewhere else and with a set hidden, it draws the same
// bytes a new frame does.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameLines(CVulkanRenderFactory* pcFactory)
{
	CRasterRenderFactory	cRasterFactory;
	CRasteriser				cRasteriser;
	CRasterTarget			cTarget;
	Ptr<CScene>				pScene;
	Ptr<CCamera>			pCamera;
	Ptr<CRasterFrame>		pRaster;
	Ptr<CVulkanFrame>		pKept;
	Ptr<CVulkanFrame>		pNew;
	Ptr<CArrayRenderLines>	pLines;
	Ptr<CRenderLines>		pHidden;
	Ptr<CRenderLines>		pTop;
	uint32*					puiRaster;
	uint32*					puiKept;
	uint32*					puiNew;
	int						iRed;
	int						iGreen;
	int						i;

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	pLines = OTMalloc<CArrayRenderLines>();
	pTop = OTMalloc<CRenderLines>(true);
	pHidden = OTMalloc<CRenderLines>(false);
	pLines->Add(pTop);
	pLines->Add(pHidden);
	AddTestVulkanLines(pHidden, 5, 3.0f, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 2.0f);
	AddTestVulkanLines(pTop, 3, 0.8f, Set32BitColour((uint8)0, (uint8)255, (uint8)0), 3.0f);

	puiRaster = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	puiKept = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	puiNew = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	pKept = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);
	pKept->SetLines(pLines);
	AssertTrue(pKept->Draw(puiKept, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_BACKGROUND));

	cRasterFactory.Init(TEST_VULKAN_SCALE);
	cRasteriser.Init();
	cTarget.Init(puiRaster, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_WIDTH);
	cTarget.Clear(TEST_VULKAN_BACKGROUND);
	pRaster = OTMalloc<CRasterFrame>(OTMalloc<CRenderScene>(pScene, &cRasterFactory, cRasterFactory.CreateRenderer()), pCamera);
	pRaster->SetLines(pLines);
	pRaster->Draw(&cRasteriser, &cTarget);

	iRed = TestVulkanCount(puiKept, 0xFF0000);
	iGreen = TestVulkanCount(puiKept, 0x00FF00);
	AssertTrue(iRed > 100);
	AssertTrue(iGreen > 100);
	AssertTrue(abs(iRed - TestVulkanCount(puiRaster, 0xFF0000)) * 20 < iRed);
	AssertTrue(abs(iGreen - TestVulkanCount(puiRaster, 0x00FF00)) * 20 < iGreen);

	//The red box is two units a side and the green lines are all within it.
	pTop->SetShown(false);
	pHidden->Clear();
	AddTestVulkanLines(pHidden, 3, 0.8f, Set32BitColour((uint8)255, (uint8)0, (uint8)0), 3.0f);
	AssertTrue(pKept->Draw(puiKept, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_BACKGROUND));
	AssertInt(0, TestVulkanCount(puiKept, 0xFF0000));
	AssertInt(0, TestVulkanCount(puiKept, 0x00FF00));
	pTop->SetShown(true);

	for (i = 0; i < 4; i++)
	{
		pHidden->Clear();
		AddTestVulkanLines(pHidden, (i == 2) ? 3 : (size)(30 + i * 100), 3.0f, Set32BitColour((uint8)255, (uint8)(i * 50), (uint8)0), 1.0f);
		pTop->SetShown(i != 1);
		pCamera->mpConnection->msWorldMatrix.pos.x = 0.3f * i;
		pCamera->mpConnection->msLocalMatrix = pCamera->mpConnection->msWorldMatrix;
		AssertTrue(pKept->Draw(puiKept, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_BACKGROUND));
		pNew = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);
		pNew->SetLines(pLines);
		AssertTrue(pNew->Draw(puiNew, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, TEST_VULKAN_BACKGROUND));
		AssertMemory(puiNew, puiKept, TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	}

	pNew = NULL;
	pKept = NULL;
	pRaster = NULL;
	cTarget.Kill();
	cRasteriser.Kill();
	cRasterFactory.Kill();
	free(puiNew);
	free(puiKept);
	free(puiRaster);
}


//////////////////////////////////////////////////////////////////////////
//
// A hidden instance isn't drawn, by Vulkan as by the rasteriser, and a
// frame kept while it's hidden draws it again, as a new frame does, once
// it's shown.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameHidden(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CVulkanFrame>	pKept;
	uint32*				puiKept;
	uint32*				puiNew;

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	AddTestVulkanLights(pScene, false);
	pScene->mapInstances.Get(0)->Hide();
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 2);

	puiKept = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	puiNew = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	pKept = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);
	AssertSize(2, pKept->NumInstances());
	pScene->mapInstances.Get(0)->Show();
	AssertTestVulkanKeptLikeNew(pScene, pCamera, pcFactory, pKept, puiKept, puiNew);
	AssertSize(3, pKept->NumInstances());
	free(puiNew);
	free(puiKept);
}


//////////////////////////////////////////////////////////////////////////
//
// A box bound where the skeleton's bones are when they're at the origin:
// its bottom corners all the root's, and its top corners half the root's
// and half the tip's.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestVulkanSkinnedBox(Ptr<CSkeleton> pSkeleton)
{
	Ptr<CMeshEditor>	pEditor;
	CMeshSkin*			pcSkin;
	SSkinWeight*		psWeight;
	SFloat4x4			sIdentity;
	int					i;

	pEditor = TestVulkanBox(1.5f, 1.0f, 0.8f, 0.6f, 0.2f);
	pcSkin = &pEditor->mpMesh->mcSkin;
	pcSkin->mbInUse = true;
	for (i = 0; i < 8; i++)
	{
		pcSkin->AddCorner();
		psWeight = pcSkin->mcSkinVerts.Get(i)->mcWeights.Add();
		psWeight->iMatrix = 0;
		psWeight->fWeight = (i & 2) ? 0.5f : 1.0f;
		if (i & 2)
		{
			psWeight = pcSkin->mcSkinVerts.Get(i)->mcWeights.Add();
			psWeight->iMatrix = 1;
			psWeight->fWeight = 0.5f;
		}
	}
	sIdentity.Identity();
	pcSkin->mcInverseSkinMatricies.Add(&sIdentity);
	pcSkin->mcInverseSkinMatricies.Add(&sIdentity);
	pcSkin->mapBones.Add(pSkeleton->GetBone(0));
	pcSkin->mapBones.Add(pSkeleton->GetBone(1));
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance of the skeleton with the skinned box, its root at fX and
// turned about y, and its tip turned about z, bending the top of the box.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CInstance> AddTestVulkanSkinned(Ptr<CScene> pScene, Ptr<CSkeleton> pSkeleton, Ptr<CMeshEditor> pEditor, float32 fX, float32 fTurn)
{
	Ptr<CInstance>		pInstance;
	Ptr<CConnection>	pRoot;
	Ptr<CConnection>	pTip;

	pInstance = OPMalloc<CInstance>();
	pInstance->MakeBones(pSkeleton, NULL);
	pInstance->AddMesh(pEditor);
	pScene->mapInstances.Add(pInstance);
	pRoot = pInstance->mapConnections.Get(0);
	pTip = pInstance->mapConnections.Get(1);
	Float4x4RotationY(&pRoot->msLocalMatrix, fTurn);
	pRoot->msLocalMatrix.pos.Init(fX, 0.0f, 0.0f, 1.0f);
	Float4x4RotationZ(&pTip->msLocalMatrix, 0.6f);
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// Two instances of a skinned box, the second's palette after the first's,
// posed in the vertex shader as the rasteriser poses them.  A tip that
// mirrors is an error logged once, the instance isn't drawn while it does,
// and it's drawn again when it doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameSkinned(CVulkanRenderFactory* pcFactory)
{
	CLogToMemory		cLog;
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CInstance>		pInstance;
	Ptr<CConnection>	pTip;
	Ptr<CVulkanFrame>	pFrame;
	SFloat4x4			sMatrix;
	char				szLog[4096];
	char*				sz;
	uint32				auiPixels[16];

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	pScene->mapInstances.RemoveAll();
	pSkeleton = OPMalloc<CSkeleton>();
	sMatrix.Identity();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Tip", NULL, &sMatrix);
	pEditor = TestVulkanSkinnedBox(pSkeleton);
	AddTestVulkanSkinned(pScene, pSkeleton, pEditor, -1.3f, 0.4f);
	pInstance = AddTestVulkanSkinned(pScene, pSkeleton, pEditor, 1.3f, -0.7f);
	pScene->UpdateConnections();
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 2);
	AddTestVulkanLights(pScene, false);
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 2);

	pFrame = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);
	pTip = pInstance->mapConnections.Get(1);
	pTip->msLocalMatrix.Identity();
	pTip->msLocalMatrix.x.x = -1.0f;
	pScene->UpdateConnections();
	cLog.Start(true);
	AssertTrue(pFrame->Draw(auiPixels, 4, 4, TEST_VULKAN_BACKGROUND));
	AssertSize(1, pFrame->NumInstances());
	AssertTrue(pFrame->Draw(auiPixels, 4, 4, TEST_VULKAN_BACKGROUND));
	AssertSize(1, pFrame->NumInstances());
	cLog.Stop(szLog, 4096);
	sz = strstr(szLog, "which mirrors it");
	AssertNotNull(sz);
	AssertNull(strstr(sz + 1, "which mirrors it"));
	AssertNotNull(strstr(szLog, "[Tip]"));
	pTip->msLocalMatrix.Identity();
	pScene->UpdateConnections();
	AssertTrue(pFrame->Draw(auiPixels, 4, 4, TEST_VULKAN_BACKGROUND));
	AssertSize(2, pFrame->NumInstances());
}


//////////////////////////////////////////////////////////////////////////
//
// A camera on +z looking at the middle of where the instance mesh is posed,
// far enough away to see it all.
//
//////////////////////////////////////////////////////////////////////////
static void TestVulkanFrameOn(Ptr<CCamera> pCamera, CInstanceMesh* pcInstanceMesh)
{
	CArrayFloat32Vec3	asPositions;
	SFloat32Vec3		sMin;
	SFloat32Vec3		sMax;
	SFloat32Vec3*		psPosition;
	float32				fSize;
	size				i;

	asPositions.Init();
	AssertTrue(pcInstanceMesh->Pose(&asPositions));
	sMin = *asPositions.Get(0);
	sMax = sMin;
	for (i = 1; i < asPositions.NumElements(); i++)
	{
		psPosition = asPositions.Get(i);
		sMin.Init(fminf(sMin.x, psPosition->x), fminf(sMin.y, psPosition->y), fminf(sMin.z, psPosition->z));
		sMax.Init(fmaxf(sMax.x, psPosition->x), fmaxf(sMax.y, psPosition->y), fmaxf(sMax.z, psPosition->z));
	}
	asPositions.Kill();

	fSize = fmaxf(fmaxf(sMax.x - sMin.x, sMax.y - sMin.y), sMax.z - sMin.z);
	pCamera->mfNear = fSize * 0.01f;
	pCamera->mfFar = fSize * 10.0f;
	Float4x4Translation(&pCamera->mpConnection->msWorldMatrix, (sMin.x + sMax.x) * 0.5f, (sMin.y + sMax.y) * 0.5f, sMax.z + fSize * 1.2f);
}


//////////////////////////////////////////////////////////////////////////
//
// Goober, read from its converted file, walks, and at each of several times
// Vulkan poses it where the rasteriser does: nearly every pixel drawn by
// one is drawn by the other.  Both draw Goober's texture, in nearly the
// same colours: Vulkan filters its texels and the rasteriser doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameGoober(CVulkanRenderFactory* pcFactory)
{
	CFileUtil				cFileUtil;
	Ptr<CScene>				pScene;
	Ptr<CInstance>			pInstance;
	Ptr<CCamera>			pCamera;
	Ptr<CAnimationPlayer>	pPlayer;
	STestVulkanLikeness		sLikeness;
	float64					fDuration;
	int						iTime;

	if (!cFileUtil.Exists(TEST_VULKAN_GOOBER))
	{
		return;
	}

	pScene = OPMalloc<CScene>();
	AssertTrue(pScene->ReadFile(TEST_VULKAN_GOOBER));
	pInstance = pScene->mapInstances.Get(0);

	//Its stars glow.
	AssertSize(1, pScene->mapParticles.NumElements());
	pScene->mapParticles.Get(0)->mpMaterial = MakeParticleMaterial(LT_Persistent, true);
	pPlayer = OPMalloc<CAnimationPlayer>(pScene->mapAnimations.Get(0), pInstance, true);
	fDuration = pScene->mapAnimations.Get(0)->GetDuration();
	pCamera = OPMalloc<CCamera>();
	pCamera->mfFOV = 0.9f;
	pCamera->mpConnection = OPMalloc<CConnection>();

	for (iTime = 0; iTime < 8; iTime += 3)
	{
		pPlayer->SetTime((float32)(fDuration * iTime / 8.0));
		pPlayer->Apply();
		pScene->UpdateConnections();
		TestVulkanFrameOn(pCamera, &pInstance->mapMeshes.Get(0));
		TestVulkanLikeness(pScene, pCamera, pcFactory, 2, &sLikeness);
		AssertTrue(sLikeness.iCovered > TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT / 20);
		AssertTrue(sLikeness.iDisagree * 50 < sLikeness.iCovered);
		AssertTrue(sLikeness.fMeanDifference < 8.0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A square two across facing +z, textured by a 2x2 image: red and green
// over blue and white, top row first, its UVs 0 at the top left.  Its
// material is white, so the texels are its colours.  With bTurned it faces
// -z, and is otherwise the same.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestVulkanTexturedSquare(bool bTurned = false)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMaterial>		pMaterial;
	Ptr<CImage>			pImage;
	CMesh*				pcMesh;
	CMeshUVLayer*		pcLayer;
	uint8				auiTexels[12] = { 255, 0, 0,  0, 255, 0,  0, 0, 255,  255, 255, 255 };
	int					i;
	int					k;
	int					aaiFaces[2][2][3] = { { { 3, 2, 1 }, { 3, 1, 0 } }, { { 3, 1, 2 }, { 3, 0, 1 } } };
	int					(*aiFaces)[3];

	aiFaces = aaiFaces[bTurned ? 1 : 0];
	pImage = OPMalloc<CImage>(2, 2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	memcpy(pImage->GetData(), auiTexels, sizeof(auiTexels));
	pMaterial = OPMalloc<CMaterial>();
	pMaterial->msProperties.mcDiffuseColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pMaterial->GetImage(MI_Diffuse)->mpImage = pImage;

	pEditor = OPMalloc<CMeshEditor>(OPMalloc<CMesh>());
	pcMesh = &pEditor->mpMesh;
	pcMesh->mcNormals.mbInUse = true;
	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(pMaterial);
	pEditor->AddCorner(-1.0f, 1.0f, 0.0f);
	pEditor->AddCorner(1.0f, 1.0f, 0.0f);
	pEditor->AddCorner(1.0f, -1.0f, 0.0f);
	pEditor->AddCorner(-1.0f, -1.0f, 0.0f);
	pEditor->AddFace(aiFaces[0][0], aiFaces[0][1], aiFaces[0][2]);
	pEditor->AddFace(aiFaces[1][0], aiFaces[1][1], aiFaces[1][2]);

	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);
	pcLayer->mcUVs.Add()->Init(0.0f, 0.0f);
	pcLayer->mcUVs.Add()->Init(1.0f, 0.0f);
	pcLayer->mcUVs.Add()->Init(1.0f, 1.0f);
	pcLayer->mcUVs.Add()->Init(0.0f, 1.0f);
	for (i = 0; i < 2; i++)
	{
		pcMesh->mcMaterials.mcFaces.SetValue((size)i, 0);
		for (k = 0; k < 3; k++)
		{
			pcLayer->mcFaces.Get(i)->aiUVs[k] = aiFaces[i][k];
		}
	}
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanColour(uint32 uiExpected, uint32 uiActual)
{
	AssertTrue(TestVulkanChannelDifference(uiExpected, uiActual) <= 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Two units in front of a camera that sees 90 degrees across, the square is
// half the frame across, and in a frame 68 pixels across pixels 25 and 42
// are the middles of the texels, so lit by ambient alone they're the
// texels' colours.  The top of the image is at the top.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameTexture(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CVulkanFrame>	pFrame;
	SFloat4x4			sWorld;
	uint32				auiPixels[68 * 68];

	pScene = OPMalloc<CScene>();
	sWorld.Identity();
	AddTestVulkanInstance(pScene, TestVulkanTexturedSquare(), &sWorld);

	AddTestVulkanLight(pScene, LT_Ambient, 1.0f);

	pCamera = AddTestVulkanCamera(pScene, 0.0f, 0.0f, 2.0f);

	pFrame = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), pCamera);
	AssertTrue(pFrame->Draw(auiPixels, 68, 68, TEST_VULKAN_BACKGROUND));
	AssertTestVulkanColour(0xFFFF0000, auiPixels[25 * 68 + 25]);
	AssertTestVulkanColour(0xFF00FF00, auiPixels[25 * 68 + 42]);
	AssertTestVulkanColour(0xFF0000FF, auiPixels[42 * 68 + 25]);
	AssertTestVulkanColour(0xFFFFFFFF, auiPixels[42 * 68 + 42]);
	AssertTestVulkanColour(TEST_VULKAN_BACKGROUND, auiPixels[2 * 68 + 2]);
}


//////////////////////////////////////////////////////////////////////////
//
// A square two across facing +z, textured white, and bumped by a 2x1 image
// whose left texel's normal leans to -x and right one's to +x: (-0.6, 0,
// 0.8) and (0.6, 0, 0.8), as a bake writes them.  Those are in eSpace: in
// tangent space they're along U and the normal, and as U runs along +x
// they're the same normals as in the mesh's space.  With bMirrorUVs U runs
// along -x, so the image's left texel is on the square's right.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestVulkanBumpedSquare(EBumpSpace eSpace = BS_Mesh, bool bMirrorUVs = false)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CImage>			pWhite;
	Ptr<CImage>			pBump;
	Ptr<CMaterial>		pMaterial;
	CMeshUVLayer*		pcLayer;
	uint8				auiWhite[3] = { 255, 255, 255 };
	uint8				auiNormals[6] = { 51, 128, 230,  204, 128, 230 };
	int					i;

	pEditor = TestVulkanTexturedSquare();
	pMaterial = pEditor->mpMesh->mcMaterials.mapMaterials.Get(0);
	pWhite = OPMalloc<CImage>(1, 1, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	memcpy(pWhite->GetData(), auiWhite, sizeof(auiWhite));
	pMaterial->GetImage(MI_Diffuse)->mpImage = pWhite;
	pBump = OPMalloc<CImage>(2, 1, PT_uint8, IMAGE_NORMAL_X, IMAGE_NORMAL_Y, IMAGE_NORMAL_Z, CHANNEL_STOP);
	memcpy(pBump->GetData(), auiNormals, sizeof(auiNormals));
	pMaterial->GetImage(MI_Bump)->mpImage = pBump;
	pMaterial->msProperties.meBumpSpace = eSpace;
	if (bMirrorUVs)
	{
		pcLayer = pEditor->mpMesh->mcUVs.mcLayers.Get(0);
		for (i = 0; i < 4; i++)
		{
			pcLayer->mcUVs.Get((size)i)->x = 1.0f - pcLayer->mcUVs.Get((size)i)->x;
		}
	}
	return pEditor;
}


//////////////////////////////////////////////////////////////////////////
//
// A bumped square lit by a little ambient and a light far away towards
// (x, 0, 1), as TestVulkanFrameTexture's camera sees it: in both renderers
// the half whose normals lean towards the light is bright and the other
// dark, where without its bumps it would be the same all over.  Its bump
// is in eSpace, its UVs mirrored if bMirrorUVs (see
// TestVulkanBumpedSquare), and with bMirrorWorld it's put in the world
// mirrored in x, which shows its normals as they are in the mirror: its
// right half is still the one leaning to +x.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanBumps(CVulkanRenderFactory* pcFactory, float32 fX, bool bBumped, bool bDiffuse = true, EBumpSpace eSpace = BS_Mesh, bool bMirrorUVs = false, bool bMirrorWorld = false)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CLight>			pLight;
	Ptr<CMeshEditor>	pEditor;
	SFloat4x4			sWorld;
	uint32				auiRaster[68 * 68];
	uint32				auiVulkan[68 * 68];
	int					aiLeft[2];
	int					aiRight[2];
	uint32*				apuiPixels[2];
	int					i;
	bool				bRightLeans;

	pScene = OPMalloc<CScene>();
	sWorld.Identity();
	if (bMirrorWorld)
	{
		sWorld.x.x = -1.0f;
	}
	pEditor = TestVulkanBumpedSquare(eSpace, bMirrorUVs);
	if (!bBumped)
	{
		pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Bump)->mpImage = NULL;
	}
	if (!bDiffuse)
	{
		pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Diffuse)->mpImage = NULL;
	}
	AddTestVulkanInstance(pScene, pEditor, &sWorld);

	AddTestVulkanLight(pScene, LT_Ambient, 0.2f);

	//A directional light shines down its -z, so its z is towards it.
	pLight = AddTestVulkanLight(pScene, LT_Directional, 0.8f);
	Float4x4RotationY(&pLight->mpConnection->msWorldMatrix, (fX > 0.0f) ? 0.78539816f : -0.78539816f);

	pCamera = AddTestVulkanCamera(pScene, 0.0f, 0.0f, 2.0f);

	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, 68, 68, auiRaster, auiVulkan);
	apuiPixels[0] = auiRaster;
	apuiPixels[1] = auiVulkan;
	//In the mesh's space mirrored UVs put the texel leaning to -x on the right; in tangent space they turn it too.
	bRightLeans = !(bMirrorUVs && (eSpace == BS_Mesh));
	for (i = 0; i < 2; i++)
	{
		aiLeft[i] = (int)(apuiPixels[i][34 * 68 + 25] & 0xFF);
		aiRight[i] = (int)(apuiPixels[i][34 * 68 + 42] & 0xFF);
		if (!bBumped)
		{
			//0.2 + 0.8 * 0.707.
			AssertTrue(abs(aiLeft[i] - 195) <= 3);
			AssertTrue(abs(aiRight[i] - 195) <= 3);
		}
		else if ((fX > 0.0f) == bRightLeans)
		{
			//0.2 + 0.8 * 0.99 is all of it, 0.2 + 0.8 * 0.141 is 80.
			AssertTrue(aiRight[i] >= 250);
			AssertTrue(abs(aiLeft[i] - 80) <= 4);
		}
		else
		{
			AssertTrue(aiLeft[i] >= 250);
			AssertTrue(abs(aiRight[i] - 80) <= 4);
		}
	}
	AssertTrue(abs(aiLeft[0] - aiLeft[1]) <= 3);
	AssertTrue(abs(aiRight[0] - aiRight[1]) <= 3);
}


//////////////////////////////////////////////////////////////////////////
//
// The bump's normals light each pixel, and turn the way the light does.  A
// material with a bump image and no diffuse image is bumped as if white.
// Tangent space normals are along the tangents: the same as the mesh's
// space's while U runs along +x, and turned with the UVs when they're
// mirrored.  Put in the world mirrored, either space's normals are seen
// mirrored.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameBump(CVulkanRenderFactory* pcFactory)
{
	EBumpSpace	eSpace;

	AssertTestVulkanBumps(pcFactory, 1.0f, true);
	AssertTestVulkanBumps(pcFactory, -1.0f, true);
	AssertTestVulkanBumps(pcFactory, 1.0f, false);
	AssertTestVulkanBumps(pcFactory, 1.0f, true, false);
	AssertTestVulkanBumps(pcFactory, -1.0f, true, false);
	for (eSpace = BS_Tangent; eSpace <= BS_Mesh; eSpace = (EBumpSpace)(eSpace + 1))
	{
		AssertTestVulkanBumps(pcFactory, 1.0f, true, true, eSpace, false, false);
		AssertTestVulkanBumps(pcFactory, -1.0f, true, true, eSpace, false, false);
		AssertTestVulkanBumps(pcFactory, 1.0f, true, true, eSpace, true, false);
		AssertTestVulkanBumps(pcFactory, -1.0f, true, true, eSpace, true, false);
		AssertTestVulkanBumps(pcFactory, 1.0f, true, true, eSpace, false, true);
		AssertTestVulkanBumps(pcFactory, -1.0f, true, true, eSpace, false, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A square bumped all over by a normal leaning along green, (0, 0.6, 0.8),
// lit by a little ambient and a light far away tilted fAngle about x.  In
// tangent space green is down the image (the way V grows), which on the
// square is -y; in the mesh's space it's +y.  So in both renderers the
// square is bright when the light is on the side the normal leans to and
// dark when it's on the other.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanBumpGreen(CVulkanRenderFactory* pcFactory, EBumpSpace eSpace, float32 fAngle)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CLight>			pLight;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CImage>			pBump;
	SFloat4x4			sWorld;
	uint32				auiRaster[68 * 68];
	uint32				auiVulkan[68 * 68];
	uint8				auiTexel[3] = { 128, 204, 230 };
	uint32*				apuiPixels[2];
	int					aiPixel[2];
	int					i;
	bool				bBright;

	pScene = OPMalloc<CScene>();
	sWorld.Identity();
	pEditor = TestVulkanBumpedSquare(eSpace);
	pBump = OPMalloc<CImage>(1, 1, PT_uint8, IMAGE_NORMAL_X, IMAGE_NORMAL_Y, IMAGE_NORMAL_Z, CHANNEL_STOP);
	memcpy(pBump->GetData(), auiTexel, sizeof(auiTexel));
	pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Bump)->mpImage = pBump;
	AddTestVulkanInstance(pScene, pEditor, &sWorld);

	AddTestVulkanLight(pScene, LT_Ambient, 0.2f);
	pLight = AddTestVulkanLight(pScene, LT_Directional, 0.8f);
	Float4x4RotationX(&pLight->mpConnection->msWorldMatrix, fAngle);

	pCamera = AddTestVulkanCamera(pScene, 0.0f, 0.0f, 2.0f);

	//The light's z is towards it.
	bBright = (pLight->mpConnection->msWorldMatrix.z.y < 0.0f) == (eSpace == BS_Tangent);
	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, 68, 68, auiRaster, auiVulkan);
	apuiPixels[0] = auiRaster;
	apuiPixels[1] = auiVulkan;
	for (i = 0; i < 2; i++)
	{
		aiPixel[i] = (int)(apuiPixels[i][34 * 68 + 25] & 0xFF);
		if (bBright)
		{
			//0.2 + 0.8 * 0.99 is all of it, 0.2 + 0.8 * 0.141 is 80.
			AssertTrue(aiPixel[i] >= 250);
		}
		else
		{
			AssertTrue(abs(aiPixel[i] - 80) <= 4);
		}
	}
	AssertTrue(abs(aiPixel[0] - aiPixel[1]) <= 3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameBumpGreen(CVulkanRenderFactory* pcFactory)
{
	AssertTestVulkanBumpGreen(pcFactory, BS_Tangent, 0.78539816f);
	AssertTestVulkanBumpGreen(pcFactory, BS_Tangent, -0.78539816f);
	AssertTestVulkanBumpGreen(pcFactory, BS_Mesh, 0.78539816f);
	AssertTestVulkanBumpGreen(pcFactory, BS_Mesh, -0.78539816f);
}


//////////////////////////////////////////////////////////////////////////
//
// The bumped square laid flat, facing up (+y or -y as the turn makes it)
// from z 0 to 2, seen from 0.5 above it at z 2: its corners at z 2 are
// level with the camera, behind the near plane, so every triangle is cut
// there (CRasteriser::DrawClipped) and the pieces carry the corners' bump
// light and tangent spaces.  Lit by a little ambient and a light far away
// leaning to fSide's x, the half whose normals lean that way is bright and
// the other dark, at z 0.5, in both renderers and in either space alike.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanBumpNear(CVulkanRenderFactory* pcFactory, float32 fSide)
{
	Ptr<CScene>		pScene;
	Ptr<CCamera>	pCamera;
	Ptr<CLight>		pLight;
	SFloat4x4		sWorld;
	SFloat4x4*		psLight;
	uint32			auiRaster[68 * 68];
	uint32			auiVulkan[68 * 68];
	uint32*			apuiPixels[2];
	int				aaiLeft[2][2];
	int				aaiRight[2][2];
	int				i;
	int				j;
	int				iRow;
	float32			fUp;
	EBumpSpace		aeSpaces[2] = { BS_Mesh, BS_Tangent };

	for (j = 0; j < 2; j++)
	{
		pScene = OPMalloc<CScene>();
		Float4x4RotationX(&sWorld, -1.57079633f);
		sWorld.pos.z = 1.0f;
		AssertFloat(1.0f, fabsf(sWorld.y.z), 3);
		fUp = (sWorld.z.y > 0.0f) ? 1.0f : -1.0f;
		AddTestVulkanInstance(pScene, TestVulkanBumpedSquare(aeSpaces[j]), &sWorld);

		AddTestVulkanLight(pScene, LT_Ambient, 0.2f);

		//A directional light shines down its -z, so its z is towards it: half way between the square's normal and x.
		pLight = AddTestVulkanLight(pScene, LT_Directional, 0.8f);
		psLight = &pLight->mpConnection->msWorldMatrix;
		psLight->Identity();
		psLight->z.Init(fSide * 0.70710678f, fUp * 0.70710678f, 0.0f, 0.0f);
		psLight->x.Init(0.0f, 0.0f, 1.0f, 0.0f);
		psLight->y.Init(fUp * 0.70710678f, -fSide * 0.70710678f, 0.0f, 0.0f);

		pCamera = AddTestVulkanCamera(pScene, 0.0f, 0.5f * fUp, 2.0f);

		//(x 0.5, z 0.5) is 0.5 across, 0.5 down and 1.5 in front: a third of the half frame across and down.
		iRow = (fUp > 0.0f) ? 45 : 22;
		TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, 68, 68, auiRaster, auiVulkan);
		apuiPixels[0] = auiRaster;
		apuiPixels[1] = auiVulkan;
		for (i = 0; i < 2; i++)
		{
			aaiLeft[j][i] = (int)(apuiPixels[i][iRow * 68 + 23] & 0xFF);
			aaiRight[j][i] = (int)(apuiPixels[i][iRow * 68 + 45] & 0xFF);
			//0.2 + 0.8 * 0.99 is all of it, 0.2 + 0.8 * 0.141 is 80.  Seen this slantwise Vulkan samples a coarser level
			//of the 2x1 bump, which blends its two normals a little; the rasteriser takes the triangle's level.
			AssertTrue(((fSide > 0.0f) ? aaiRight[j][i] : aaiLeft[j][i]) >= 245);
			AssertTrue(abs(((fSide > 0.0f) ? aaiLeft[j][i] : aaiRight[j][i]) - 80) <= ((i == 0) ? 4 : 12));
		}
		AssertTrue(abs(aaiLeft[j][0] - aaiLeft[j][1]) <= 12);
		AssertTrue(abs(aaiRight[j][0] - aaiRight[j][1]) <= 12);
	}
	for (i = 0; i < 2; i++)
	{
		AssertTrue(abs(aaiLeft[0][i] - aaiLeft[1][i]) <= 3);
		AssertTrue(abs(aaiRight[0][i] - aaiRight[1][i]) <= 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameBumpNear(CVulkanRenderFactory* pcFactory)
{
	AssertTestVulkanBumpNear(pcFactory, 1.0f);
	AssertTestVulkanBumpNear(pcFactory, -1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// The scene lit dimly (0.1 ambient and 0.3 from a light far away straight
// at the square), drawn by both renderers as TestVulkanFrameTexture's
// camera sees it.
//
//////////////////////////////////////////////////////////////////////////
static void TestVulkanDrawDim(CVulkanRenderFactory* pcFactory, Ptr<CScene> pScene, ERenderBumps eBumps, uint32* puiRaster, uint32* puiVulkan)
{
	Ptr<CCamera>	pCamera;
	Ptr<CLight>		pLight;

	AddTestVulkanLight(pScene, LT_Ambient, 0.1f);

	pLight = AddTestVulkanLight(pScene, LT_Directional, 0.3f);
	pLight->mpConnection->msWorldMatrix.Identity();

	pCamera = AddTestVulkanCamera(pScene, 0.0f, 0.0f, 2.0f);

	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, 68, 68, puiRaster, puiVulkan, eBumps);
	pScene->mapLights.RemoveAll();
	pScene->mapCameras.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The bumped square, white, or without its bump if !bBump: two sided, or as
// what its back should be drawn as, a one sided one facing the other way
// whose bump's normals are each the opposite.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CMeshEditor> TestVulkanTwoSidedSquare(EBumpSpace eSpace, bool bBump, bool bBackAlone)
{
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshEditor>	pTurned;
	Ptr<CMaterial>		pMaterial;
	Ptr<CMaterial>		pTurnedMaterial;
	uint8*				puiNormals;
	int					i;

	pEditor = TestVulkanBumpedSquare(eSpace);
	pMaterial = pEditor->mpMesh->mcMaterials.mapMaterials.Get(0);
	if (!bBump)
	{
		pMaterial->GetImage(MI_Bump)->mpImage = NULL;
	}
	if (!bBackAlone)
	{
		pMaterial->msProperties.mbTwoSided = true;
		return pEditor;
	}

	pTurned = TestVulkanTexturedSquare(true);
	pTurnedMaterial = pTurned->mpMesh->mcMaterials.mapMaterials.Get(0);
	pTurnedMaterial->GetImage(MI_Diffuse)->mpImage = pMaterial->GetImage(MI_Diffuse)->mpImage;
	pTurnedMaterial->msProperties.meBumpSpace = eSpace;
	if (bBump)
	{
		//In tangent space the normal it's along is already the opposite.
		puiNormals = (uint8*)pMaterial->GetImage(MI_Bump)->mpImage->GetData();
		for (i = 0; i < 6; i++)
		{
			if ((eSpace == BS_Mesh) || ((i % 3) != 2))
			{
				puiNormals[i] = 255 - puiNormals[i];
			}
		}
		pTurnedMaterial->GetImage(MI_Bump)->mpImage = pMaterial->GetImage(MI_Bump)->mpImage;
	}
	return pTurned;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a frame's pixels are drawn on, and that none differs from the
// other's by more than iMost in a channel.
//
//////////////////////////////////////////////////////////////////////////
static int AssertTestVulkanAlike(uint32* puiExpected, uint32* puiActual, int iMost)
{
	int		i;
	int		iCovered;
	int		iWorst;
	int		iDifference;

	iCovered = 0;
	iWorst = 0;
	for (i = 0; i < 68 * 68; i++)
	{
		iCovered += ((puiExpected[i] & 0xFFFFFF) != (TEST_VULKAN_BACKGROUND & 0xFFFFFF)) ? 1 : 0;
		iDifference = TestVulkanChannelDifference(puiExpected[i], puiActual[i]);
		iWorst = (iDifference > iWorst) ? iDifference : iWorst;
	}
	AssertTrue(iWorst <= iMost);
	return iCovered;
}


//////////////////////////////////////////////////////////////////////////
//
// A two sided square seen from behind is drawn as one facing the camera is,
// in both renderers: by a light far away, or a point light at the vertices
// or at each pixel.  The camera is TestVulkanFrameTexture's, or with bNear
// AssertTestVulkanBumpNear's, below the square laid flat, and with bMirror
// the square is put in the world mirrored in x.  One sided it isn't seen.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanTwoSided(CVulkanRenderFactory* pcFactory, EBumpSpace eSpace, bool bBump, bool bPoint, ERenderBumps eBumps, bool bNear, bool bMirror)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CLight>			pLight;
	Ptr<CMeshEditor>	pEditor;
	SFloat4x4			sWorld;
	SFloat4x4*			psLight;
	uint32				aauiRaster[3][68 * 68];
	uint32				aauiVulkan[3][68 * 68];
	float32				fUp;
	int					i;

	for (i = 0; i < 3; i++)
	{
		pScene = OPMalloc<CScene>();
		pEditor = TestVulkanTwoSidedSquare(eSpace, bBump, i == 1);
		if (i == 2)
		{
			pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->msProperties.mbTwoSided = false;
		}
		fUp = 0.0f;
		if (bNear)
		{
			Float4x4RotationX(&sWorld, -1.57079633f);
			sWorld.pos.z = 1.0f;
			fUp = (sWorld.z.y > 0.0f) ? -1.0f : 1.0f;
		}
		else
		{
			Float4x4RotationY(&sWorld, 3.14159265f);
		}
		if (bMirror)
		{
			sWorld.x.Init(-sWorld.x.x, -sWorld.x.y, -sWorld.x.z, 0.0f);
		}
		AddTestVulkanInstance(pScene, pEditor, &sWorld);

		AddTestVulkanLight(pScene, LT_Ambient, 0.2f);

		//On the camera's side of it and to its right: a directional light's z is towards it.
		pLight = AddTestVulkanLight(pScene, bPoint ? LT_Omni : LT_Directional, 0.7f);
		psLight = &pLight->mpConnection->msWorldMatrix;
		if (bPoint)
		{
			pLight->meDecay = LDT_None;
			pLight->mfRange = 10.0f;
			Float4x4Translation(psLight, 1.5f, fUp, 1.0f);
		}
		else if (bNear)
		{
			psLight->Identity();
			psLight->z.Init(0.70710678f, fUp * 0.70710678f, 0.0f, 0.0f);
			psLight->x.Init(0.0f, 0.0f, 1.0f, 0.0f);
			psLight->y.Init(fUp * 0.70710678f, -0.70710678f, 0.0f, 0.0f);
		}
		else
		{
			Float4x4RotationY(psLight, 0.78539816f);
		}

		pCamera = AddTestVulkanCamera(pScene, 0.0f, 0.5f * fUp, 2.0f);
		TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, 68, 68, aauiRaster[i], aauiVulkan[i], eBumps);
	}

	AssertTrue(AssertTestVulkanAlike(aauiRaster[1], aauiRaster[0], 3) > 900);
	AssertTrue(AssertTestVulkanAlike(aauiVulkan[1], aauiVulkan[0], 3) > 900);
	for (i = 0; i < 68 * 68; i++)
	{
		if (((aauiRaster[2][i] ^ TEST_VULKAN_BACKGROUND) | (aauiVulkan[2][i] ^ TEST_VULKAN_BACKGROUND)) & 0xFFFFFF)
		{
			break;
		}
	}
	AssertInt(68 * 68, i);

	//The renderers alike, away from the edge between two texels.
	if (!bNear)
	{
		AssertTrue(TestVulkanChannelDifference(aauiRaster[0][34 * 68 + 25], aauiVulkan[0][34 * 68 + 25]) <= 6);
		AssertTrue(TestVulkanChannelDifference(aauiRaster[0][34 * 68 + 42], aauiVulkan[0][34 * 68 + 42]) <= 6);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Unbumped and bumped in either space, by each kind of light, in front and
// across the near plane, as it is and mirrored.  From in front a two sided
// square is what a one sided one is, to the byte.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameTwoSided(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	pEditor;
	SFloat4x4			sWorld;
	uint32				aauiRaster[2][68 * 68];
	uint32				aauiVulkan[2][68 * 68];
	int					i;

	for (i = 0; i < 4; i++)
	{
		AssertTestVulkanTwoSided(pcFactory, BS_Mesh, false, false, REB_FarLights, (i & 1) != 0, (i & 2) != 0);
		AssertTestVulkanTwoSided(pcFactory, BS_Mesh, false, true, REB_FarLights, (i & 1) != 0, (i & 2) != 0);
		AssertTestVulkanTwoSided(pcFactory, BS_Mesh, true, false, REB_FarLights, (i & 1) != 0, (i & 2) != 0);
		AssertTestVulkanTwoSided(pcFactory, BS_Mesh, true, true, REB_AllLights, (i & 1) != 0, (i & 2) != 0);
		ObjectsFlush();
		AssertTestVulkanTwoSided(pcFactory, BS_Tangent, true, false, REB_FarLights, (i & 1) != 0, (i & 2) != 0);
		AssertTestVulkanTwoSided(pcFactory, BS_Tangent, true, true, REB_FarLights, (i & 1) != 0, (i & 2) != 0);
		AssertTestVulkanTwoSided(pcFactory, BS_Tangent, true, true, REB_AllLights, (i & 1) != 0, (i & 2) != 0);
		ObjectsFlush();
	}

	sWorld.Identity();
	for (i = 0; i < 2; i++)
	{
		pScene = OPMalloc<CScene>();
		pEditor = TestVulkanBumpedSquare();
		pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->msProperties.mbTwoSided = (i == 1);
		AddTestVulkanInstance(pScene, pEditor, &sWorld);
		TestVulkanDrawDim(pcFactory, pScene, REB_FarLights, aauiRaster[i], aauiVulkan[i]);
	}
	AssertMemory(aauiRaster[0], aauiRaster[1], sizeof(aauiRaster[0]));
	AssertMemory(aauiVulkan[0], aauiVulkan[1], sizeof(aauiVulkan[0]));
}


//////////////////////////////////////////////////////////////////////////
//
// A material marked unlit (mbUnlit) is drawn as particles are, its colour
// its own whatever the lights, in both renderers: the bumped square, white,
// is white all over however its bumps are lit, where lit it's dim.  In a
// mesh with a lit and an unlit material, only the unlit one's triangles
// are: the textured square's lower right (white) unlit, its upper left
// (red) lit dimly, though they share two corners.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameUnlit(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMaterial>		pLit;
	Ptr<CMaterial>		pUnlit;
	SFloat4x4			sWorld;
	uint32				auiRaster[68 * 68];
	uint32				auiVulkan[68 * 68];
	uint32*				apuiPixels[2];
	ERenderBumps		aeBumps[3] = { REB_None, REB_FarLights, REB_AllLights };
	int					i;
	int					j;

	apuiPixels[0] = auiRaster;
	apuiPixels[1] = auiVulkan;
	sWorld.Identity();

	pScene = OPMalloc<CScene>();
	pEditor = TestVulkanBumpedSquare();
	AddTestVulkanInstance(pScene, pEditor, &sWorld);
	TestVulkanDrawDim(pcFactory, pScene, REB_FarLights, auiRaster, auiVulkan);
	for (i = 0; i < 2; i++)
	{
		AssertTrue((apuiPixels[i][34 * 68 + 25] & 0xFF) < 160);
	}

	pEditor->mpMesh->mcMaterials.mapMaterials.Get(0)->msProperties.mbUnlit = true;
	for (j = 0; j < 3; j++)
	{
		TestVulkanDrawDim(pcFactory, pScene, aeBumps[j], auiRaster, auiVulkan);
		for (i = 0; i < 2; i++)
		{
			AssertTestVulkanColour(0xFFFFFFFF, apuiPixels[i][34 * 68 + 25]);
			AssertTestVulkanColour(0xFFFFFFFF, apuiPixels[i][34 * 68 + 42]);
		}
	}

	pScene = OPMalloc<CScene>();
	pEditor = TestVulkanTexturedSquare();
	pLit = pEditor->mpMesh->mcMaterials.mapMaterials.Get(0);
	pUnlit = OPMalloc<CMaterial>();
	pUnlit->msProperties = pLit->msProperties;
	pUnlit->msProperties.mbUnlit = true;
	pUnlit->GetImage(MI_Diffuse)->mpImage = pLit->GetImage(MI_Diffuse)->mpImage;
	pEditor->mpMesh->mcMaterials.mapMaterials.Add(pUnlit);
	pEditor->mpMesh->mcMaterials.mcFaces.SetValue(0, 1);
	AddTestVulkanInstance(pScene, pEditor, &sWorld);
	TestVulkanDrawDim(pcFactory, pScene, REB_FarLights, auiRaster, auiVulkan);
	for (i = 0; i < 2; i++)
	{
		AssertTestVulkanColour(0xFFFFFFFF, apuiPixels[i][42 * 68 + 42]);
		AssertTrue(abs((int)((apuiPixels[i][25 * 68 + 25] >> 16) & 0xFF) - 102) <= 6);
		AssertInt(0, (int)(apuiPixels[i][25 * 68 + 25] & 0xFF));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bumped square in front of a camera as TestVulkanFrameTexture's, with
// a little ambient light: its two texels' pixels, by each renderer.
//
//////////////////////////////////////////////////////////////////////////
static void TestVulkanBumpPixels(CVulkanRenderFactory* pcFactory, Ptr<CScene> pScene, ERenderBumps eBumps, int* aiLeft, int* aiRight, uint32* puiRaster = NULL)
{
	Ptr<CCamera>	pCamera;
	uint32			auiRaster[68 * 68];
	uint32			auiVulkan[68 * 68];

	AddTestVulkanLight(pScene, LT_Ambient, 0.1f);

	pCamera = OPMalloc<CCamera>();
	pCamera->mfFOV = 3.14159265f / 2.0f;
	pCamera->mfNear = 0.1f;
	pCamera->mfFar = 10.0f;
	pCamera->mpConnection = OPMalloc<CConnection>();
	Float4x4Translation(&pCamera->mpConnection->msLocalMatrix, 0.0f, 0.0f, 2.0f);
	pCamera->mpConnection->msWorldMatrix = pCamera->mpConnection->msLocalMatrix;
	pScene->mapCameras.Add(pCamera);
	pScene->UpdateConnections();

	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, 68, 68, auiRaster, auiVulkan, eBumps);
	aiLeft[0] = (int)(auiRaster[34 * 68 + 25] & 0xFF);
	aiRight[0] = (int)(auiRaster[34 * 68 + 42] & 0xFF);
	aiLeft[1] = (int)(auiVulkan[34 * 68 + 25] & 0xFF);
	aiRight[1] = (int)(auiVulkan[34 * 68 + 42] & 0xFF);
	if (puiRaster)
	{
		memcpy(puiRaster, auiRaster, sizeof(auiRaster));
	}
	pScene->mapLights.RemoveAll();
	pScene->mapCameras.RemoveAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A point light in front of the square and to its right, (1.5, 0, 1): the
// right texel's normal leans towards it and the left one's away.  Lit at
// each pixel (REB_AllLights) the right half is nearly all the light and
// the left the ambient alone, in both renderers; lit at the vertices
// (REB_FarLights) the bumps don't show by it, and the renderers agree: with
// no lights far away the rasteriser draws the square as unbumped
// (RasterBumpUnlit), the same bytes as REB_None.  The same in either space.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanBumpPoint(CVulkanRenderFactory* pcFactory, EBumpSpace eSpace)
{
	Ptr<CScene>		pScene;
	Ptr<CLight>		pLight;
	SFloat4x4		sWorld;
	int				aiLeft[2];
	int				aiRight[2];
	int				i;
	uint32			auiFar[68 * 68];
	uint32			auiNone[68 * 68];

	pScene = OPMalloc<CScene>();
	sWorld.Identity();
	AddTestVulkanInstance(pScene, TestVulkanBumpedSquare(eSpace), &sWorld);

	pLight = OPMalloc<CLight>();
	pLight->meType = LT_Omni;
	pLight->mfIntensity = 0.9f;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pLight->meDecay = LDT_None;
	pLight->mfRange = 10.0f;
	pLight->mpConnection = OPMalloc<CConnection>();
	Float4x4Translation(&pLight->mpConnection->msLocalMatrix, 1.5f, 0.0f, 1.0f);
	pLight->mpConnection->msWorldMatrix = pLight->mpConnection->msLocalMatrix;

	pScene->mapLights.Add(pLight);
	TestVulkanBumpPixels(pcFactory, pScene, REB_AllLights, aiLeft, aiRight);
	for (i = 0; i < 2; i++)
	{
		//0.1 and 0.9 times 0.99; 0.1 alone.
		AssertTrue(aiRight[i] >= 245);
		AssertTrue(abs(aiLeft[i] - 26) <= 4);
	}

	pScene->mapLights.Add(pLight);
	TestVulkanBumpPixels(pcFactory, pScene, REB_FarLights, aiLeft, aiRight, auiFar);
	AssertTrue(aiLeft[0] > 100);
	AssertTrue(abs(aiLeft[0] - aiLeft[1]) <= 6);
	AssertTrue(abs(aiRight[0] - aiRight[1]) <= 6);

	pScene->mapLights.Add(pLight);
	TestVulkanBumpPixels(pcFactory, pScene, REB_None, aiLeft, aiRight, auiNone);
	AssertMemory(auiNone, auiFar, sizeof(auiFar));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameBumpPoint(CVulkanRenderFactory* pcFactory)
{
	AssertTestVulkanBumpPoint(pcFactory, BS_Mesh);
	AssertTestVulkanBumpPoint(pcFactory, BS_Tangent);
}


//////////////////////////////////////////////////////////////////////////
//
// With REB_None a bumped mesh is drawn as if it had no bump image, byte for
// byte, in each renderer.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameBumpNone(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CMeshEditor>	pSquare;
	SFloat4x4			sWorld;
	uint32*				apuiPixels[4];
	bool				bSame;
	int					i;
	int					j;

	for (i = 0; i < 4; i++)
	{
		apuiPixels[i] = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	}
	for (j = 0; j < 2; j++)
	{
		pScene = TestVulkanScene();
		pCamera = pScene->mapCameras.Get(0);
		AddTestVulkanLights(pScene, true);
		pSquare = TestVulkanBumpedSquare();
		if (j == 1)
		{
			pSquare->mpMesh->mcMaterials.mapMaterials.Get(0)->GetImage(MI_Bump)->mpImage = NULL;
		}
		Float4x4RotationY(&sWorld, 0.3f);
		sWorld.pos.Init(0.0f, 0.5f, 3.0f, 1.0f);
		AddTestVulkanInstance(pScene, pSquare, &sWorld);
		TestVulkanDrawBoth(pScene, pCamera, pcFactory, 4, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[j * 2], apuiPixels[j * 2 + 1], (j == 0) ? REB_None : REB_FarLights);
	}
	bSame = memcmp(apuiPixels[0], apuiPixels[2], TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32)) == 0;
	AssertTrue(bSame);
	bSame = memcmp(apuiPixels[1], apuiPixels[3], TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32)) == 0;
	AssertTrue(bSame);
	for (i = 0; i < 4; i++)
	{
		free(apuiPixels[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A skinned bumped square, its root bone turned about y, is lit as a rigid
// one turned the same way is, in both renderers, by a light far away to
// one side and, at each pixel, by a point light to the other.  The same in
// either space.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanBumpSkinned(CVulkanRenderFactory* pcFactory, EBumpSpace eSpace)
{
	Ptr<CScene>			apScenes[2];
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CInstance>		pInstance;
	Ptr<CConnection>	pRoot;
	Ptr<CLight>			pLight;
	CMeshSkin*			pcSkin;
	SSkinWeight*		psWeight;
	SFloat4x4			sMatrix;
	int					aaiLeft[2][2];
	int					aaiRight[2][2];
	int					i;
	int					j;
	ERenderBumps		eBumps;

	pSkeleton = OPMalloc<CSkeleton>();
	sMatrix.Identity();
	pSkeleton->AddBone("Root", NULL, &sMatrix);

	for (eBumps = REB_FarLights; eBumps <= REB_AllLights; eBumps = (ERenderBumps)(eBumps + 1))
	{
		for (j = 0; j < 2; j++)
		{
			apScenes[j] = OPMalloc<CScene>();
			pEditor = TestVulkanBumpedSquare(eSpace);
			if (j == 0)
			{
				pcSkin = &pEditor->mpMesh->mcSkin;
				pcSkin->mbInUse = true;
				for (i = 0; i < 4; i++)
				{
					pcSkin->AddCorner();
					psWeight = pcSkin->mcSkinVerts.Get(i)->mcWeights.Add();
					psWeight->iMatrix = 0;
					psWeight->fWeight = 1.0f;
				}
				pcSkin->mcInverseSkinMatricies.Add(&sMatrix);
				pcSkin->mapBones.Add(pSkeleton->GetBone(0));
				pInstance = OPMalloc<CInstance>();
				pInstance->MakeBones(pSkeleton, NULL);
				pInstance->AddMesh(pEditor);
				apScenes[j]->mapInstances.Add(pInstance);
				pRoot = pInstance->mapConnections.Get(0);
				Float4x4RotationY(&pRoot->msLocalMatrix, 0.4f);
			}
			else
			{
				Float4x4RotationY(&sMatrix, 0.4f);
				AddTestVulkanInstance(apScenes[j], pEditor, &sMatrix);
				sMatrix.Identity();
			}

			pLight = OPMalloc<CLight>();
			pLight->meType = LT_Directional;
			pLight->mfIntensity = 0.6f;
			pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
			pLight->mpConnection = OPMalloc<CConnection>();
			Float4x4RotationY(&pLight->mpConnection->msLocalMatrix, -0.6f);
			pLight->mpConnection->msWorldMatrix = pLight->mpConnection->msLocalMatrix;
			apScenes[j]->mapLights.Add(pLight);
			pLight = OPMalloc<CLight>();
			pLight->meType = LT_Omni;
			pLight->mfIntensity = 0.5f;
			pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
			pLight->meDecay = LDT_None;
			pLight->mfRange = 10.0f;
			pLight->mpConnection = OPMalloc<CConnection>();
			Float4x4Translation(&pLight->mpConnection->msLocalMatrix, 1.5f, 0.0f, 1.0f);
			pLight->mpConnection->msWorldMatrix = pLight->mpConnection->msLocalMatrix;
			apScenes[j]->mapLights.Add(pLight);
			TestVulkanBumpPixels(pcFactory, apScenes[j], eBumps, aaiLeft[j], aaiRight[j]);
			apScenes[j]->mapLights.Add(pLight);
		}
		for (i = 0; i < 2; i++)
		{
			AssertTrue(abs(aaiLeft[0][i] - aaiLeft[1][i]) <= 4);
			AssertTrue(abs(aaiRight[0][i] - aaiRight[1][i]) <= 4);
		}

		//Turned, the right pixel is near the 2x1 bump's texels' edge: Vulkan blends the two normals there (it samples
		//trilinearly) and the rasteriser takes the nearest, so the renderers are further apart than lighting alone makes them.
		AssertTrue(abs(aaiLeft[0][0] - aaiLeft[0][1]) <= 6);
		AssertTrue(abs(aaiRight[0][0] - aaiRight[0][1]) <= 12);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameBumpSkinned(CVulkanRenderFactory* pcFactory)
{
	AssertTestVulkanBumpSkinned(pcFactory, BS_Mesh);
	AssertTestVulkanBumpSkinned(pcFactory, BS_Tangent);
}


//////////////////////////////////////////////////////////////////////////
//
// The renderer finds its textures without keeping them: asked twice for
// one image it gives the same texture, and when the last holder goes it's
// freed, its image and descriptor set given back.  So more textures than
// VULKAN_MAX_TEXTURES, made and dropped one after another, are all made.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameTexturesFreed(CVulkanRenderFactory* pcFactory)
{
	Ptr<CVulkanRenderer>	pRenderer;
	Ptr<CMaterialImage>		pImage;
	Ptr<CVulkanTexture>		pFirst;
	Ptr<CVulkanTexture>		pSecond;
	size					uiMade;
	size					i;

	pRenderer = pcFactory->CreateRenderer();
	pImage = OPMalloc<CMaterialImage>();
	pImage->mpImage = OPMalloc<CImage>((uint32)4, (uint32)4, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	pFirst = pRenderer->GetTexture(&pImage);
	pSecond = pRenderer->GetTexture(&pImage);
	AssertTrue(pFirst.IsNotNull());
	AssertTrue(pFirst == pSecond);
	AssertTrue(pFirst->GetSet() != pRenderer->GetWhite());
	AssertSize(1, pRenderer->NumTextures());
	pFirst = NULL;
	pSecond = NULL;
	AssertSize(0, pRenderer->NumTextures());

	uiMade = 0;
	for (i = 0; i < VULKAN_MAX_TEXTURES + 10; i++)
	{
		pImage = OPMalloc<CMaterialImage>();
		pImage->mpImage = OPMalloc<CImage>((uint32)2, (uint32)2, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		pFirst = pRenderer->GetTexture(&pImage);
		uiMade += pFirst.IsNotNull() ? 1 : 0;
		pFirst = NULL;
	}
	AssertSize(VULKAN_MAX_TEXTURES + 10, uiMade);
	AssertSize(0, pRenderer->NumTextures());
}


//////////////////////////////////////////////////////////////////////////
//
// Two instances of one box, the second with a material of its own, are
// drawn as two boxes of those materials are, pixel for pixel, by both
// renderers: another colour, then one half transparent.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameOwnMaterials(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pShared;
	Ptr<CScene>			pApart;
	Ptr<CCamera>		pCamera;
	Ptr<CMeshEditor>	pBox;
	Ptr<CMeshEditor>	pOther;
	Ptr<CInstanceMesh>	pInstanceMesh;
	uint32*				apuiPixels[4];
	SFloat4x4			sWorld;
	size				uiSize;
	int					i;
	int					j;

	uiSize = TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32);
	for (i = 0; i < 4; i++)
	{
		apuiPixels[i] = (uint32*)malloc(uiSize);
	}
	pCamera = TestVulkanScene()->mapCameras.Get(0);
	for (i = 0; i < 2; i++)
	{
		pBox = TestVulkanBox(1.5f, 1.0f, 0.9f, 0.2f, 0.2f);
		pOther = TestVulkanBox(1.5f, (i == 0) ? 1.0f : 0.5f, 0.2f, 0.4f, 0.9f);
		pShared = OPMalloc<CScene>();
		pApart = OPMalloc<CScene>();
		for (j = 0; j < 2; j++)
		{
			Float4x4RotationY(&sWorld, 0.5f);
			sWorld.pos.Init((j == 0) ? -0.6f : 0.6f, 0.0f, (float32)j, 1.0f);
			AddTestVulkanInstance(pShared, pBox, &sWorld);
			AddTestVulkanInstance(pApart, (j == 0) ? pBox : pOther, &sWorld);
		}
		pInstanceMesh = pShared->mapInstances.Get(1)->mapMeshes.Get(0);
		pInstanceMesh->mapMaterials.Add(pOther->mpMesh->mcMaterials.mapMaterials.Get(0));
		TestVulkanDrawBoth(pShared, pCamera, pcFactory, 2, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1]);
		TestVulkanDrawBoth(pApart, pCamera, pcFactory, 2, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[2], apuiPixels[3]);
		AssertMemory(apuiPixels[2], apuiPixels[0], uiSize);
		AssertMemory(apuiPixels[3], apuiPixels[1], uiSize);

		//And not as two of the first's.
		pInstanceMesh->mapMaterials.RemoveAll();
		TestVulkanDrawBoth(pShared, pCamera, pcFactory, 2, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1]);
		AssertFalse(memcmp(apuiPixels[2], apuiPixels[0], uiSize) == 0);
		AssertFalse(memcmp(apuiPixels[3], apuiPixels[1], uiSize) == 0);
	}
	for (i = 0; i < 4; i++)
	{
		free(apuiPixels[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With no camera there's nothing to draw.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameNoCamera(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CVulkanFrame>	pFrame;
	uint32				auiPixels[16];

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	pFrame = OTMalloc<CVulkanFrame>(OTMalloc<CRenderScene>(pScene, pcFactory, pcFactory->CreateRenderer()), Ptr<CCamera>());
	AssertFalse(pFrame->Draw(auiPixels, 4, 4, TEST_VULKAN_BACKGROUND));
}


//////////////////////////////////////////////////////////////////////////
//
// An orthographic camera is drawn alike by both, with a line over the
// scene: a box is as many pixels wide however far off it is, the width of
// the view over how wide the camera sees.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameFlat(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>		pScene;
	Ptr<CCamera>	pCamera;
	SFloat4x4		sWorld;
	uint32*			puiRaster;
	uint32*			puiVulkan;
	int				iFirst;
	int				iRasterFirst;
	int				i;

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	pCamera->meCameraType = CAT_Orthonormal;
	pCamera->mfWidth = 6.0f;
	AssertTestVulkanLikeRaster(pScene, pCamera, pcFactory, 3);

	puiRaster = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	puiVulkan = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	for (i = 0; i < 2; i++)
	{
		pScene = OPMalloc<CScene>();
		pCamera = AddTestVulkanCamera(pScene, 0, 0, 4);
		pCamera->meCameraType = CAT_Orthonormal;
		pCamera->mfWidth = 8.0f;
		Float4x4Translation(&sWorld, 1.0f, 0.0f, (i == 0) ? 2.0f : -4.0f);
		AddTestVulkanInstance(pScene, TestVulkanBox(2.0f, 1.0f, 1.0f, 0.5f, 0.0f), &sWorld);
		TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, puiRaster, puiVulkan);
		iFirst = 0;
		iRasterFirst = 0;
		AssertInt(TEST_VULKAN_WIDTH / 4, TestVulkanInRow(puiVulkan, TEST_VULKAN_HEIGHT / 2, &iFirst));
		AssertInt(TEST_VULKAN_WIDTH / 2, iFirst);
		AssertInt(TEST_VULKAN_WIDTH / 4, TestVulkanInRow(puiRaster, TEST_VULKAN_HEIGHT / 2, &iRasterFirst));
		AssertInt(TEST_VULKAN_WIDTH / 2, iRasterFirst);
	}
	free(puiVulkan);
	free(puiRaster);
}


#define TEST_VULKAN_RED_EDGES	0xFFFF0000


//Red for the instance's mesh that's the data, the usual colour for any other.
static uint32 TestVulkanEdgeColour(CInstanceMesh* pcInstanceMesh, void* pvData)
{
	return (pcInstanceMesh == pvData) ? TEST_VULKAN_RED_EDGES : RENDER_EDGE_COLOUR;
}


//////////////////////////////////////////////////////////////////////////
//
// How many pixels of a colour are in row y.
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanColourInRow(uint32* puiPixels, int y, uint32 uiColour)
{
	int	x;
	int	iFound;

	iFound = 0;
	for (x = 0; x < TEST_VULKAN_WIDTH; x++)
	{
		iFound += ((puiPixels[y * TEST_VULKAN_WIDTH + x] ^ uiColour) & 0xFFFFFF) == 0;
	}
	return iFound;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the pixels of a colour in one picture have none of it within
// a pixel of there in the other.
//
//////////////////////////////////////////////////////////////////////////
static int TestVulkanColourAstray(uint32* puiPixels, uint32* puiOther, uint32 uiColour)
{
	int		x;
	int		y;
	int		i;
	int		iAstray;
	int		iX;
	int		iY;
	bool	bNear;

	iAstray = 0;
	for (y = 1; y < TEST_VULKAN_HEIGHT - 1; y++)
	{
		for (x = 1; x < TEST_VULKAN_WIDTH - 1; x++)
		{
			if (((puiPixels[y * TEST_VULKAN_WIDTH + x] ^ uiColour) & 0xFFFFFF) != 0)
			{
				continue;
			}
			bNear = false;
			for (i = 0; i < 9; i++)
			{
				iX = x - 1 + (i % 3);
				iY = y - 1 + (i / 3);
				bNear = bNear || (((puiOther[iY * TEST_VULKAN_WIDTH + iX] ^ uiColour) & 0xFFFFFF) == 0);
			}
			iAstray += bNear ? 0 : 1;
		}
	}
	return iAstray;
}


//////////////////////////////////////////////////////////////////////////
//
// The two renderers draw as many edge pixels, but for a few where lines
// cross or end, in the same places.
//
//////////////////////////////////////////////////////////////////////////
static void AssertTestVulkanEdgesAlike(uint32* puiRaster, uint32* puiVulkan, uint32 uiColour)
{
	int	iRaster;
	int	iVulkan;

	iRaster = TestVulkanCount(puiRaster, uiColour & 0xFFFFFF);
	iVulkan = TestVulkanCount(puiVulkan, uiColour & 0xFFFFFF);
	AssertTrue(iRaster > 100);
	AssertTrue(abs(iRaster - iVulkan) <= 8 + iRaster / 20);
	AssertTrue(TestVulkanColourAstray(puiRaster, puiVulkan, uiColour) <= 2 + iRaster / 50);
	AssertTrue(TestVulkanColourAstray(puiVulkan, puiRaster, uiColour) <= 2 + iRaster / 50);
}


//////////////////////////////////////////////////////////////////////////
//
// Both renderers draw a box's twelve edges, in perspective and flat.  As a
// wireframe its far edges show and nothing of its faces does; with edged
// faces its near ones are over its faces, one of which is seen nearly from
// the side, whose far edge shows too, and the far ones hidden, by it and
// by a box in front, which hides nothing of a wireframe.  Each mesh's edges
// are the colour asked for, whatever the lights.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameEdges(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>		pScene;
	Ptr<CCamera>	pCamera;
	SRenderShading	sShading;
	SFloat4x4		sWorld;
	uint32*			apuiPixels[2];
	int				iFlat;
	int				iWire;
	int				i;
	int				iFirst;

	apuiPixels[0] = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	apuiPixels[1] = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	for (iFlat = 0; iFlat < 2; iFlat++)
	{
		//Turned about y, so that flat its near and far edges aren't in one place.
		pScene = OPMalloc<CScene>();
		pCamera = AddTestVulkanCamera(pScene, 0, 0, (iFlat == 1) ? 6.0f : 4.0f);
		if (iFlat == 1)
		{
			pCamera->meCameraType = CAT_Orthonormal;
			pCamera->mfWidth = 6.0f;
		}
		AddTestVulkanLight(pScene, LT_Ambient, 0.1f);
		Float4x4RotationY(&sWorld, 0.4f);
		AddTestVulkanInstance(pScene, TestVulkanBox(2.0f, 1.0f, 0.0f, 0.0f, 1.0f), &sWorld);

		for (iWire = 0; iWire < 2; iWire++)
		{
			sShading.Init();
			sShading.eShading = (iWire == 1) ? RSH_Wireframe : RSH_Shaded;
			sShading.bEdges = (iWire == 0);
			TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1], REB_FarLights, &sShading);
			AssertTestVulkanEdgesAlike(apuiPixels[0], apuiPixels[1], RENDER_EDGE_COLOUR);
			for (i = 0; i < 2; i++)
			{
				//The middle row crosses the four upright edges, of which one is hidden.
				AssertInt((iWire == 1) ? 4 : 3, TestVulkanColourInRow(apuiPixels[i], TEST_VULKAN_HEIGHT / 2, RENDER_EDGE_COLOUR));
				if (iWire == 1)
				{
					AssertInt(4, TestVulkanInRow(apuiPixels[i], TEST_VULKAN_HEIGHT / 2, &iFirst));
				}
				else
				{
					AssertTrue(TestVulkanInRow(apuiPixels[i], TEST_VULKAN_HEIGHT / 2, &iFirst) > 60);
				}
			}
		}

		//One in front of all of it, whose edges are red.
		Float4x4Translation(&sWorld, 0.0f, 0.0f, (iFlat == 1) ? 3.0f : 2.2f);
		AddTestVulkanInstance(pScene, TestVulkanBox((iFlat == 1) ? 3.0f : 1.2f, 1.0f, 0.0f, 0.5f, 0.0f), &sWorld);
		sShading.fEdgeColour = TestVulkanEdgeColour;
		sShading.pvEdgeColour = &pScene->mapInstances.Get(1)->mapMeshes.Get(0);
		for (iWire = 0; iWire < 2; iWire++)
		{
			sShading.eShading = (iWire == 1) ? RSH_Wireframe : RSH_Unlit;
			sShading.bEdges = (iWire == 0);
			TestVulkanDrawBoth(pScene, pCamera, pcFactory, 2, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1], REB_FarLights, &sShading);
			for (i = 0; i < 2; i++)
			{
				AssertTrue(TestVulkanCount(apuiPixels[i], TEST_VULKAN_RED_EDGES & 0xFFFFFF) > 100);
				AssertInt((iWire == 1) ? 4 : 0, TestVulkanColourInRow(apuiPixels[i], TEST_VULKAN_HEIGHT / 2, RENDER_EDGE_COLOUR));
				if (iWire == 0)
				{
					AssertInt(0, TestVulkanCount(apuiPixels[i], RENDER_EDGE_COLOUR & 0xFFFFFF));
					AssertTestVulkanColour(0xFF008000, apuiPixels[i][(TEST_VULKAN_HEIGHT / 2) * TEST_VULKAN_WIDTH + TEST_VULKAN_WIDTH / 2]);
				}
			}
			AssertTestVulkanEdgesAlike(apuiPixels[0], apuiPixels[1], TEST_VULKAN_RED_EDGES);
		}
	}
	free(apuiPixels[1]);
	free(apuiPixels[0]);
}


//////////////////////////////////////////////////////////////////////////
//
// Edges that cross the near plane are cut there: a long box the camera is
// in has the four that go away from it drawn, from the sides of the picture
// to the box's far end.  A skinned mesh's edges are where it's posed.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrameEdgesCutAndPosed(CVulkanRenderFactory* pcFactory)
{
	Ptr<CScene>			pScene;
	Ptr<CCamera>		pCamera;
	Ptr<CSkeleton>		pSkeleton;
	Ptr<CMeshEditor>	pEditor;
	SRenderShading		sShading;
	SFloat4x4			sMatrix;
	uint32*				apuiPixels[2];
	int					i;

	apuiPixels[0] = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	apuiPixels[1] = (uint32*)malloc(TEST_VULKAN_WIDTH * TEST_VULKAN_HEIGHT * sizeof(uint32));
	sShading.Init();
	sShading.eShading = RSH_Wireframe;

	pScene = OPMalloc<CScene>();
	pCamera = AddTestVulkanCamera(pScene, 0, 0, 0);
	sMatrix.Identity();
	AddTestVulkanInstance(pScene, TestVulkanBox(4.0f, 1.0f, 1.0f, 1.0f, 1.0f), &sMatrix);
	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1], REB_FarLights, &sShading);
	for (i = 0; i < 2; i++)
	{
		//The far end is as wide as the picture and higher than it, so it's stood nearer the eye's middle by a deeper box.
		AssertTrue(TestVulkanCount(apuiPixels[i], RENDER_EDGE_COLOUR & 0xFFFFFF) <= TEST_VULKAN_HEIGHT * 2 + 8);
	}
	sMatrix.z.z = 4.0f;
	pScene->mapInstances.RemoveAll();
	AddTestVulkanInstance(pScene, TestVulkanBox(2.0f, 1.0f, 1.0f, 1.0f, 1.0f), &sMatrix);
	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 1, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1], REB_FarLights, &sShading);
	AssertTestVulkanEdgesAlike(apuiPixels[0], apuiPixels[1], RENDER_EDGE_COLOUR);
	for (i = 0; i < 2; i++)
	{
		//Its far end is a square of 50 pixels, and in the top row are the two edges that go off it.
		AssertInt(2, TestVulkanColourInRow(apuiPixels[i], 2, RENDER_EDGE_COLOUR));
		AssertInt(2, TestVulkanColourInRow(apuiPixels[i], TEST_VULKAN_HEIGHT / 2, RENDER_EDGE_COLOUR));
		AssertInt(2, TestVulkanColourInRow(apuiPixels[i], TEST_VULKAN_HEIGHT - 3, RENDER_EDGE_COLOUR));
	}

	pScene = TestVulkanScene();
	pCamera = pScene->mapCameras.Get(0);
	pScene->mapInstances.RemoveAll();
	pSkeleton = OPMalloc<CSkeleton>();
	sMatrix.Identity();
	pSkeleton->AddBone("Root", NULL, &sMatrix);
	pSkeleton->AddBone("Tip", NULL, &sMatrix);
	pEditor = TestVulkanSkinnedBox(pSkeleton);
	AddTestVulkanSkinned(pScene, pSkeleton, pEditor, -1.3f, 0.4f);
	AddTestVulkanSkinned(pScene, pSkeleton, pEditor, 1.3f, -0.7f);
	pScene->UpdateConnections();
	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 2, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1], REB_FarLights, &sShading);
	AssertTestVulkanEdgesAlike(apuiPixels[0], apuiPixels[1], RENDER_EDGE_COLOUR);
	sShading.eShading = RSH_Shaded;
	sShading.bEdges = true;
	TestVulkanDrawBoth(pScene, pCamera, pcFactory, 2, TEST_VULKAN_WIDTH, TEST_VULKAN_HEIGHT, apuiPixels[0], apuiPixels[1], REB_FarLights, &sShading);
	AssertTestVulkanEdgesAlike(apuiPixels[0], apuiPixels[1], RENDER_EDGE_COLOUR);
	free(apuiPixels[1]);
	free(apuiPixels[0]);
}


//////////////////////////////////////////////////////////////////////////
//
// What's here needs a device that has Vulkan 1.3.  With none it's said,
// and there's nothing to test.
//
//////////////////////////////////////////////////////////////////////////
void TestVulkanFrame(void)
{
	CVulkanRenderFactory	cFactory;
	Ptr<CVulkanRenderer>	pRenderer;
	lsize					uiMaxDebugAllocatorSize;

	BeginTests();

	//Goober's images are bigger than the debug allocator's limit.
	uiMaxDebugAllocatorSize = guiMaxDebugAllocatorSize;
	InitAllocatorDebug(32 MB);
	DataIOInit();
	NumberInit();
	ObjectsInit();

	cFactory.Init();
	pRenderer = cFactory.CreateRenderer();
	if (!pRenderer->IsReady())
	{
		gcLogger.Info("TestVulkanFrame: there's no device with Vulkan 1.3, so nothing is tested.");
	}
	else
	{
		AssertTrue(strlen(pRenderer->GetDeviceName()) > 0);
		pRenderer = NULL;
		TestVulkanFrameLikeRaster(&cFactory);
		ObjectsFlush();
		TestVulkanFrameFlat(&cFactory);
		ObjectsFlush();
		TestVulkanFrameEdges(&cFactory);
		ObjectsFlush();
		TestVulkanFrameEdgesCutAndPosed(&cFactory);
		ObjectsFlush();
		TestVulkanFrameTexture(&cFactory);
		ObjectsFlush();
		TestVulkanFrameBump(&cFactory);
		ObjectsFlush();
		TestVulkanFrameBumpGreen(&cFactory);
		ObjectsFlush();
		TestVulkanFrameBumpNear(&cFactory);
		ObjectsFlush();
		TestVulkanFrameTwoSided(&cFactory);
		ObjectsFlush();
		TestVulkanFrameBumpPoint(&cFactory);
		ObjectsFlush();
		TestVulkanFrameBumpNone(&cFactory);
		ObjectsFlush();
		TestVulkanFrameBumpSkinned(&cFactory);
		ObjectsFlush();
		TestVulkanFrameUnlit(&cFactory);
		ObjectsFlush();
		TestVulkanFrameTexturesFreed(&cFactory);
		ObjectsFlush();
		TestVulkanFrameSkinned(&cFactory);
		ObjectsFlush();
		TestVulkanFrameGoober(&cFactory);
		ObjectsFlush();
		TestVulkanFrameParticles(&cFactory);
		TestVulkanFrameHidden(&cFactory);
		ObjectsFlush();
		TestVulkanFrameLines(&cFactory);
		ObjectsFlush();
		TestVulkanFrameParticlesKept(&cFactory);
		ObjectsFlush();
		TestVulkanFrameOwnMaterials(&cFactory);
		ObjectsFlush();
		TestVulkanFrameNoCamera(&cFactory);
	}
	pRenderer = NULL;
	cFactory.Kill();

	ObjectsKill(false);
	NumberKill();
	DataIOKill();
	InitAllocatorDebug(uiMaxDebugAllocatorSize);

	TestStatistics();
}

