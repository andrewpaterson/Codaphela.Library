#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "BaseLib/Logger.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/LeakDetector.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/ImageResampler.h"
#include "SupportLib/Instance.h"
#include "SupportLib/Material.h"
#include "SupportLib/MaterialImage.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/MeshEditor.h"
#include "SupportLib/MeshEdgeCollapse.h"
#include "SupportLib/Scene.h"


//DRGShrink [--size <pixels>] [--triangles <count>] [--weights <change>] <in.DRG> <out.DRG>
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
//they are.
#define DRG_SHRINK_USAGE			"DRGShrink [--size <pixels>] [--triangles <count>] [--weights <change>] <in.DRG> <out.DRG>\n"
#define DRG_SHRINK_UV_WEIGHT		0.3f	//MeshEdgeCollapse.h's values to start from.
#define DRG_SHRINK_NORMAL_WEIGHT	1.0f
#define DRG_SHRINK_WEIGHTS			1.0f
#define DRG_SHRINK_FIRST_ERROR		1e-5f	//Of the mesh's size: where the search for an error starts,
#define DRG_SHRINK_HALVINGS			20		//and how many times the bracket is halved once found.


//////////////////////////////////////////////////////////////////////////
//
// pImage resampled by a box to iWidth by iHeight.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CImage> DRGShrinkResample(Ptr<CImage> pImage, int iWidth, int iHeight)
{
	CImageResampler	cResampler;
	Ptr<CImage>		pResult;

	cResampler.Init(IR_Box, iWidth, iHeight);
	pResult = cResampler.Modify(pImage);
	cResampler.Kill();
	return pResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A material's image made no more than iSize across or down, and its
// levels made again.  True if it was changed.
//
//////////////////////////////////////////////////////////////////////////
static bool DRGShrinkImage(CMaterialImage* pcImage, int iSize)
{
	Ptr<CImage>	pLevel;
	int			iWidth;
	int			iHeight;
	bool		bLevels;

	iWidth = (int)pcImage->mpImage->GetWidth();
	iHeight = (int)pcImage->mpImage->GetHeight();
	if ((iWidth <= iSize) && (iHeight <= iSize))
	{
		return false;
	}
	if (iWidth >= iHeight)
	{
		iHeight = (int)(((int64)iHeight * iSize + iWidth / 2) / iWidth);
		iWidth = iSize;
	}
	else
	{
		iWidth = (int)(((int64)iWidth * iSize + iHeight / 2) / iHeight);
		iHeight = iSize;
	}
	iWidth = (iWidth < 1) ? 1 : iWidth;
	iHeight = (iHeight < 1) ? 1 : iHeight;

	printf("  %s: %dx%d to %dx%d\n", pcImage->mszImageName.Text(), (int)pcImage->mpImage->GetWidth(), (int)pcImage->mpImage->GetHeight(), iWidth, iHeight);
	pcImage->mpImage = DRGShrinkResample(pcImage->mpImage, iWidth, iHeight);
	bLevels = pcImage->mapLevels.NumElements() > 0;
	pcImage->mapLevels.RemoveAll();
	if (bLevels)
	{
		pLevel = pcImage->mpImage;
		while ((iWidth > 1) || (iHeight > 1))
		{
			iWidth = (iWidth + 1) / 2;
			iHeight = (iHeight + 1) / 2;
			pLevel = DRGShrinkResample(pLevel, iWidth, iHeight);
			pcImage->mapLevels.Add(pLevel);
		}
	}
	return true;
}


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
				DRGShrinkImage(pcImage, iSize);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many faces pMesh has once collapsed at fError.
//
//////////////////////////////////////////////////////////////////////////
static int DRGShrinkFaces(Ptr<CMesh> pMesh, float32 fError, float32 fWeights)
{
	Ptr<CMeshEdgeCollapse>	pCollapse;
	Ptr<CMesh>				pReduced;
	int						iFaces;

	pCollapse = OMalloc<CMeshEdgeCollapse>(fError, fWeights, DRG_SHRINK_UV_WEIGHT, DRG_SHRINK_NORMAL_WEIGHT);
	pReduced = pCollapse->Modify(pMesh);
	iFaces = pReduced->NumFaces();
	pReduced = NULL;
	pCollapse = NULL;
	return iFaces;
}


//////////////////////////////////////////////////////////////////////////
//
// The largest side of the box around pMesh's corners.
//
//////////////////////////////////////////////////////////////////////////
static float32 DRGShrinkMeshSize(Ptr<CMesh> pMesh)
{
	SFloat32Vec3*	psPosition;
	SFloat32Vec3	sMin;
	SFloat32Vec3	sMax;
	int				i;
	float32			fSize;

	if (pMesh->NumCorners() == 0)
	{
		return 0.0f;
	}
	sMin = *pMesh->GetPosition(0);
	sMax = sMin;
	for (i = 1; i < pMesh->NumCorners(); i++)
	{
		psPosition = pMesh->GetPosition(i);
		sMin.Init(fminf(sMin.x, psPosition->x), fminf(sMin.y, psPosition->y), fminf(sMin.z, psPosition->z));
		sMax.Init(fmaxf(sMax.x, psPosition->x), fmaxf(sMax.y, psPosition->y), fmaxf(sMax.z, psPosition->z));
	}
	fSize = fmaxf(fmaxf(sMax.x - sMin.x, sMax.y - sMin.y), sMax.z - sMin.z);
	return fSize;
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's mesh reduced to no more than iTarget faces: the smallest
// error found that gets there, the editor's modifiers collapsed into its
// mesh first.  False if no error up to the mesh's size gets there (the
// mesh is reduced as far as it will go).
//
//////////////////////////////////////////////////////////////////////////
static bool DRGShrinkMesh(Ptr<CMeshEditor> pEditor, int iTarget, float32 fWeights)
{
	Ptr<CMesh>	pMesh;
	float32		fSize;
	float32		fLow;
	float32		fHigh;
	float32		fMiddle;
	int			iFaces;
	int			iHighFaces;
	int			i;
	bool		bReached;

	pEditor->Collapse();
	pMesh = pEditor->mpMesh;
	iFaces = pMesh->NumFaces();
	if (iFaces <= iTarget)
	{
		return true;
	}
	fSize = DRGShrinkMeshSize(pMesh);
	if (fSize <= 0.0f)
	{
		return false;
	}

	//Doubled until it reaches the count, then the bracket halved.
	fLow = 0.0f;
	fHigh = fSize * DRG_SHRINK_FIRST_ERROR;
	iHighFaces = DRGShrinkFaces(pMesh, fHigh, fWeights);
	while ((iHighFaces > iTarget) && (fHigh < fSize))
	{
		fLow = fHigh;
		fHigh *= 2.0f;
		iHighFaces = DRGShrinkFaces(pMesh, fHigh, fWeights);
	}
	bReached = iHighFaces <= iTarget;
	if (bReached)
	{
		for (i = 0; i < DRG_SHRINK_HALVINGS; i++)
		{
			fMiddle = (fLow + fHigh) * 0.5f;
			iFaces = DRGShrinkFaces(pMesh, fMiddle, fWeights);
			if (iFaces <= iTarget)
			{
				fHigh = fMiddle;
				iHighFaces = iFaces;
			}
			else
			{
				fLow = fMiddle;
			}
		}
	}

	printf("  %s: %d faces to %d (edge collapse at %g, the mesh %g across)\n", pEditor->mszName.Text(), pMesh->NumFaces(), iHighFaces, (double)fHigh, (double)fSize);
	pEditor->AddModifier<CMeshEdgeCollapse>(fHigh, fWeights, DRG_SHRINK_UV_WEIGHT, DRG_SHRINK_NORMAL_WEIGHT);
	pEditor->Collapse();
	pMesh = NULL;
	return bReached;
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
	int								iTarget;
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
						iTarget = (int)(((int64)iTriangles * aiFaces.GetValue(uiEditor)) / iTotal);
						bResult &= DRGShrinkMesh(pEditor, iTarget, fWeights);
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
static bool Shrink(char* szInput, char* szOutput, int iSize, int iTriangles, float32 fWeights)
{
	Ptr<CScene>	pScene;
	bool		bResult;

	pScene = OMalloc<CScene>();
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
	bool	bResult;

	iSize = 0;
	iTriangles = 0;
	fWeights = DRG_SHRINK_WEIGHTS;
	for (i = 1; i < argc - 1; i += 2)
	{
		if (strcmp(argv[i], "--size") == 0)
		{
			iSize = atoi(argv[i + 1]);
		}
		else if (strcmp(argv[i], "--triangles") == 0)
		{
			iTriangles = atoi(argv[i + 1]);
		}
		else if (strcmp(argv[i], "--weights") == 0)
		{
			fWeights = (float32)atof(argv[i + 1]);
		}
		else
		{
			break;
		}
	}
	if ((argc - i != 2) || (iSize < 0) || (iTriangles < 0) || (fWeights < 0.0f))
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

	bResult = Shrink(argv[i], argv[i + 1], iSize, iTriangles, fWeights);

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
