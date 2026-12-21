#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/Instance.h"
#include "SupportLib/Material.h"
#include "SupportLib/MaterialImage.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/Scene.h"
#include "SupportLib/SceneShrink.h"


//DRGShrink [--size <pixels>] [--triangles <count>] [--weights <change>] [--time <scale>] <in.DRG> <out.DRG>
//
//Reads a DRG scene file (CScene::ReadFile), makes it smaller and writes it (CScene::WriteFile).  Each image of its
//meshes' materials that is more than --size pixels across or down is resampled by a box filter (IR_Box, the average of
//the area each pixel covers) to --size on its longer side, and its mip levels, if it had any, made again from it, each
//half the one before.  Each mesh is reduced by edge collapse (CMeshEdgeCollapse, which keeps UVs, skin weights,
//materials and corner normals) to no more than its share of --triangles, the scene's meshes' faces together: the
//collapse's error is searched for, as it takes an error and not a count.  --weights is how much a corner's skin weights
//may change where a join is made (1 if it isn't given): the smaller it is, the more a joint keeps the corners that make
//it bend, and the more the shape must give instead (Goober at a quarter of its faces: 0.25 can't get there, 0.5 bends
//its face out of shape, 1 and 2 keep it).  A size or count of 0, or one not given, leaves the images or the meshes as
//they are.  The shrinking is SupportLib's (SceneShrink.h).  --time multiplies every animation's keys' times
//(CSceneAnimation::ScaleTime): 2.5 plays them 2.5 times slower; 1, or not given, leaves them as they are.
#define DRG_SHRINK_USAGE			"DRGShrink [--size <pixels>] [--triangles <count>] [--weights <change>] [--time <scale>] <in.DRG> <out.DRG>\n"
#define DRG_SHRINK_WEIGHTS			1.0f
#define DRG_SHRINK_TIME				1.0f


//////////////////////////////////////////////////////////////////////////
//
// Each image of pcMesh's materials no more than iSize across or down.  An
// image two materials share is no larger once it has been shrunk, so it
// is shrunk once.
//
//////////////////////////////////////////////////////////////////////////
static void DRGShrinkImages(CMesh* pcMesh, int iSize)
{
	CMaterialImage*	pcImage;
	Ptr<CMaterial>	pMaterial;
	size			m;
	size			e;
	int				iWidth;
	int				iHeight;

	for (m = 0; m < pcMesh->mcMaterials.mapMaterials.NumElements(); m++)
	{
		pMaterial = pcMesh->mcMaterials.mapMaterials.Get(m);
		if (pMaterial.IsNull())
		{
			continue;
		}
		for (e = 0; e < MI_NumImages; e++)
		{
			pcImage = pMaterial->GetImage((EMaterialImage)e);
			if (pcImage && pcImage->mpImage.IsNotNull())
			{
				iWidth = (int)pcImage->mpImage->GetWidth();
				iHeight = (int)pcImage->mpImage->GetHeight();
				if (ShrinkMaterialImage(LT_Persistent, pcImage, iSize))
				{
					printf("  %s: %dx%d to %dx%d\n", pcImage->mszImageName.Text(), iWidth, iHeight, (int)pcImage->mpImage->GetWidth(), (int)pcImage->mpImage->GetHeight());
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The scene made smaller: each of its mesh editors once, however many
// instances use it.  The first pass counts the faces, the second shrinks.
//
//////////////////////////////////////////////////////////////////////////
static bool DRGShrinkScene(Ptr<CScene> pScene, int iSize, int iTriangles, float32 fWeights)
{
	CArrayTemplatePtr<CMeshEditor>	apcSeen;
	CArrayInt						aiFaces;
	Ptr<CInstance>					pInstance;
	Ptr<CInstanceMesh>				pInstanceMesh;
	Ptr<CMeshEditor>				pEditor;
	size							i;
	size							k;
	size							uiEditor;
	int								iPass;
	int								iTotal;
	SMeshShrink						sShrink;
	bool							bResult;

	apcSeen.Init();
	aiFaces.Init();
	iTotal = 0;
	bResult = true;
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (i = 0; i < pScene->mapInstances.NumElements(); i++)
		{
			pInstance = pScene->mapInstances.Get(i);
			for (k = 0; k < pInstance->mapMeshes.NumElements(); k++)
			{
				pInstanceMesh = pInstance->mapMeshes.Get(k);
				pEditor = pInstanceMesh->mpEditor;
				if (pEditor.IsNull())
				{
					continue;
				}
				uiEditor = apcSeen.Find(&pEditor);
				if (iPass == 0)
				{
					if (uiEditor == ARRAY_ELEMENT_NOT_FOUND)
					{
						apcSeen.Add(&pEditor);
						aiFaces.Add(pEditor->GetOutput()->NumFaces());
						iTotal += pEditor->GetOutput()->NumFaces();
					}
				}
				else if (aiFaces.GetValue(uiEditor) >= 0)
				{
					if (iTriangles > 0)
					{
						bResult &= ShrinkMeshToFaces(pEditor, ShrinkMeshShare(iTriangles, aiFaces.GetValue(uiEditor), iTotal), fWeights, &sShrink);
						if (sShrink.iFacesAfter != sShrink.iFacesBefore)
						{
							printf("  %s: %d faces to %d (edge collapse at %g, the mesh %g across)\n", pEditor->mszName.Text(), sShrink.iFacesBefore, sShrink.iFacesAfter, (double)sShrink.fError, (double)sShrink.fSize);
						}
					}
					if (iSize > 0)
					{
						DRGShrinkImages(&pEditor->GetOutput(), iSize);
					}
					aiFaces.SetValue(uiEditor, -1);
				}
			}
		}
		if (iPass == 0)
		{
			printf("%d meshes, %d faces\n", (int)apcSeen.NumElements(), iTotal);
		}
	}
	pEditor = NULL;
	pInstanceMesh = NULL;
	pInstance = NULL;
	aiFaces.Kill();
	apcSeen.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool Shrink(char* szInput, char* szOutput, int iSize, int iTriangles, float32 fWeights, float32 fTime)
{
	Ptr<CScene>	pScene;
	bool		bResult;
	size		i;

	pScene = OPMalloc<CScene>();
	ORoot()->Add(pScene);
	bResult = pScene->ReadFile(szInput);
	if (!bResult)
	{
		printf("%s: can't be read\n", szInput);
	}
	else
	{
		printf("%s:\n", szInput);
		if (!DRGShrinkScene(pScene, iSize, iTriangles, fWeights))
		{
			printf("A mesh can't be reduced to its share of %d faces: it is reduced as far as it goes.\n", iTriangles);
		}
		if (fTime != 1.0f)
		{
			for (i = 0; i < pScene->mapAnimations.NumElements(); i++)
			{
				printf("  %s: %g seconds to ", pScene->mapAnimations.Get(i)->mszName.Text(), (double)pScene->mapAnimations.Get(i)->GetDuration());
				pScene->mapAnimations.Get(i)->ScaleTime(fTime);
				printf("%g\n", (double)pScene->mapAnimations.Get(i)->GetDuration());
			}
		}
		bResult = pScene->WriteFile(szOutput);
		if (!bResult)
		{
			printf("%s: can't be written\n", szOutput);
		}
	}
	ORoot()->Remove(pScene);
	pScene = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	int		i;
	int		iSize;
	int		iTriangles;
	float32	fWeights;
	float32	fTime;
	bool	bResult;

	iSize = 0;
	iTriangles = 0;
	fWeights = DRG_SHRINK_WEIGHTS;
	fTime = DRG_SHRINK_TIME;
	for (i = 1; i < argc - 1; i += 2)
	{
		if (StringCompare(argv[i], "--size") == 0)
		{
			iSize = atoi(argv[i + 1]);
		}
		else if (StringCompare(argv[i], "--triangles") == 0)
		{
			iTriangles = atoi(argv[i + 1]);
		}
		else if (StringCompare(argv[i], "--weights") == 0)
		{
			fWeights = (float32)atof(argv[i + 1]);
		}
		else if (StringCompare(argv[i], "--time") == 0)
		{
			fTime = (float32)atof(argv[i + 1]);
		}
		else
		{
			break;
		}
	}
	if ((argc - i != 2) || (iSize < 0) || (iTriangles < 0) || (fWeights < 0.0f) || (fTime <= 0.0f))
	{
		printf(DRG_SHRINK_USAGE);
		return 1;
	}

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
	ImageChannelDescriptorInit();

	bResult = Shrink(argv[i], argv[i + 1], iSize, iTriangles, fWeights, fTime);

	ImageChannelDescriptorKill();
	ObjectsFlush();
	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	LeakDetection();
	gcLogger.Kill();
	return bResult ? 0 : 1;
}
