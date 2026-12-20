/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **
Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "ImageResampler.h"
#include "MeshEdgeCollapse.h"
#include "SceneShrink.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int ShrinkMeshShare(int iTriangles, int iFaces, int iTotal)
{
	int	iShare;

	if (iTotal <= 0)
	{
		return iFaces;
	}
	iShare = (int)(((int64)iTriangles * iFaces) / iTotal);
	return (iShare < 1) ? 1 : iShare;
}


//////////////////////////////////////////////////////////////////////////
//
// How many faces pMesh has once collapsed at fError.
//
//////////////////////////////////////////////////////////////////////////
static int ShrinkMeshFaces(Ptr<CMesh> pMesh, float32 fError, float32 fWeights)
{
	Ptr<CMeshEdgeCollapse>	pCollapse;
	Ptr<CMesh>				pReduced;
	int						iFaces;

	pCollapse = OTMalloc<CMeshEdgeCollapse>(fError, fWeights, SCENE_SHRINK_UV_WEIGHT, SCENE_SHRINK_NORMAL_WEIGHT);  //Only counts the faces it would leave.
	pReduced = pCollapse->Modify(LT_Transient, pMesh);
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
static float32 ShrinkMeshSize(Ptr<CMesh> pMesh)
{
	SFloat32Vec3*	psPosition;
	SFloat32Vec3	sMin;
	SFloat32Vec3	sMax;
	int				i;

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
	return fmaxf(fmaxf(sMax.x - sMin.x, sMax.y - sMin.y), sMax.z - sMin.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShrinkMeshToFaces(Ptr<CMeshEditor> pEditor, int iTarget, float32 fWeights, SMeshShrink* psResult)
{
	Ptr<CMesh>	pMesh;
	float32		fLow;
	float32		fHigh;
	float32		fMiddle;
	int			iFaces;
	int			iHighFaces;
	int			i;
	bool		bReached;

	pEditor->Collapse();
	pMesh = pEditor->mpMesh;
	psResult->iFacesBefore = pMesh->NumFaces();
	psResult->iFacesAfter = psResult->iFacesBefore;
	psResult->fError = 0.0f;
	psResult->fSize = ShrinkMeshSize(pMesh);
	if (psResult->iFacesBefore <= iTarget)
	{
		return true;
	}
	if (psResult->fSize <= 0.0f)
	{
		return false;
	}

	//Doubled until it reaches the count, then the bracket halved.
	fLow = 0.0f;
	fHigh = psResult->fSize * SCENE_SHRINK_FIRST_ERROR;
	iHighFaces = ShrinkMeshFaces(pMesh, fHigh, fWeights);
	while ((iHighFaces > iTarget) && (fHigh < psResult->fSize))
	{
		fLow = fHigh;
		fHigh *= 2.0f;
		iHighFaces = ShrinkMeshFaces(pMesh, fHigh, fWeights);
	}
	bReached = iHighFaces <= iTarget;
	if (bReached)
	{
		for (i = 0; i < SCENE_SHRINK_HALVINGS; i++)
		{
			fMiddle = (fLow + fHigh) * 0.5f;
			iFaces = ShrinkMeshFaces(pMesh, fMiddle, fWeights);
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

	psResult->iFacesAfter = iHighFaces;
	psResult->fError = fHigh;
	pEditor->AddModifier<CMeshEdgeCollapse>(fHigh, fWeights, SCENE_SHRINK_UV_WEIGHT, SCENE_SHRINK_NORMAL_WEIGHT);
	pEditor->Collapse();
	pMesh = NULL;
	return bReached;
}


//////////////////////////////////////////////////////////////////////////
//
// pImage resampled by a box to iWidth by iHeight.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CImage> ShrinkImageResample(ELifetime eLifetime, Ptr<CImage> pImage, int iWidth, int iHeight)
{
	CImageResampler	cResampler;
	Ptr<CImage>		pResult;

	cResampler.Init(IR_Box, iWidth, iHeight);
	pResult = cResampler.Modify(eLifetime, pImage);
	cResampler.Kill();
	return pResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ShrinkMaterialImage(ELifetime eLifetime, CMaterialImage* pcImage, int iSize)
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

	pcImage->mpImage = ShrinkImageResample(eLifetime, pcImage->mpImage, iWidth, iHeight);
	bLevels = pcImage->mapLevels.NumElements() > 0;
	pcImage->mapLevels.RemoveAll();
	if (bLevels)
	{
		pLevel = pcImage->mpImage;
		while ((iWidth > 1) || (iHeight > 1))
		{
			iWidth = (iWidth + 1) / 2;
			iHeight = (iHeight + 1) / 2;
			pLevel = ShrinkImageResample(eLifetime, pLevel, iWidth, iHeight);
			pcImage->mapLevels.Add(pLevel);
		}
	}
	return true;
}
