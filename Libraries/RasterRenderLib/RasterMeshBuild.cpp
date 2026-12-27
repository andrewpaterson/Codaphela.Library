/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterRenderLib

Codaphela RasterRenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterRenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterRenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "BaseLib/FixedPoint.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/Material.h"
#include "RenderLib/CookedMesh.h"
#include "RenderLib/TextureLevels.h"
#include "RasterLib/RasterMesh.h"
#include "RasterRenderer.h"
#include "RasterMeshBuild.h"


//////////////////////////////////////////////////////////////////////////
//
// A raster vertex's weights, from its cooked vertex's.  Each is its share
// of RASTER_SKIN_ONE, rounded, and what the rounding leaves over goes to the
// largest, so they add up to exactly that.  They're most first, and one
// that rounds to nothing is left out.
//
//////////////////////////////////////////////////////////////////////////
static void AddRasterSkinVertex(CRasterMesh* pcRaster, CCookedMesh* pcCooked, size uiVertex)
{
	SCookedSkinVertex*	psFrom;
	SCookedSkinWeight*	psFromWeight;
	SRasterSkinVertex*	psSkin;
	SRasterSkinWeight*	psWeights;
	SRasterSkinWeight	sSwap;
	int32				iTotal;
	int32				iWeight;
	size				uiFirst;
	size				uiCount;
	size				uiLargest;
	size				i;
	size				j;

	psFrom = pcCooked->masSkinVertices.Get(uiVertex);
	uiFirst = pcRaster->masSkinWeights.NumElements();
	iTotal = 0;
	for (i = 0; i < psFrom->uiCount; i++)
	{
		psFromWeight = pcCooked->masSkinWeights.Get(psFrom->uiFirst + i);
		iWeight = (int32)floor(psFromWeight->fWeight * RASTER_SKIN_ONE + 0.5);
		if (iWeight > 0)
		{
			psWeights = pcRaster->masSkinWeights.Add();
			psWeights->uiMatrix = (uint16)psFromWeight->uiMatrix;
			psWeights->uiWeight = (uint16)iWeight;
			iTotal += iWeight;
		}
	}

	uiCount = pcRaster->masSkinWeights.NumElements() - uiFirst;
	if (uiCount > 0)
	{
		psWeights = pcRaster->masSkinWeights.Get(uiFirst);
		uiLargest = 0;
		for (i = 1; i < uiCount; i++)
		{
			uiLargest = (psWeights[i].uiWeight > psWeights[uiLargest].uiWeight) ? i : uiLargest;
		}
		psWeights[uiLargest].uiWeight = (uint16)(psWeights[uiLargest].uiWeight + RASTER_SKIN_ONE - iTotal);
		for (i = 1; i < uiCount; i++)
		{
			for (j = i; (j > 0) && (psWeights[j].uiWeight > psWeights[j - 1].uiWeight); j--)
			{
				sSwap = psWeights[j];
				psWeights[j] = psWeights[j - 1];
				psWeights[j - 1] = sSwap;
			}
		}
	}

	psSkin = pcRaster->masSkinVertices.Add();
	psSkin->uiFirst = (uint32)uiFirst;
	psSkin->uiCount = (uint32)uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The texture a submesh is drawn with, the renderer's if there is one, as
// an index in the mesh's textures.  RASTER_NO_TEXTURE for none.
//
//////////////////////////////////////////////////////////////////////////
static int32 FindRasterTexture(CRasterMesh* pcRaster, CCookedMesh* pcCooked, size uiSubmesh, CRasterRenderer* pcRenderer, EMaterialImage eImage)
{
	Ptr<CMaterial>		pMaterial;
	Ptr<CRasterTexture>	pTexture;
	CMaterialImage*		pcImage;

	pMaterial = pcCooked->mapMaterials.Get(uiSubmesh);
	if (pMaterial.IsNull())
	{
		return RASTER_NO_TEXTURE;
	}
	pcImage = pMaterial->GetImage(eImage);
	pTexture = (pcRenderer != NULL) ? pcRenderer->GetTexture(pcImage) : MakeRasterTexture(pcImage);
	if (pTexture.IsNull())
	{
		return RASTER_NO_TEXTURE;
	}
	return pcRaster->AddTexture(pTexture);
}


//////////////////////////////////////////////////////////////////////////
//
// The space a submesh's material's bump image's normals are in
// (RASTER_BUMP_MESH or RASTER_BUMP_TANGENT), or -1 if it isn't drawn: an
// unlit submesh's isn't, nor one in tangent space on a mesh with no
// tangents.
//
//////////////////////////////////////////////////////////////////////////
static int32 RasterMeshBumpSpace(CCookedMesh* pcCooked, size uiSubmesh)
{
	Ptr<CMaterial>	pMaterial;
	SCookedSubmesh*	psSubmesh;

	psSubmesh = pcCooked->masSubmeshes.Get(uiSubmesh);
	pMaterial = pcCooked->mapMaterials.Get(uiSubmesh);
	if (psSubmesh->bUnlit || pMaterial.IsNull())
	{
		return -1;
	}
	if (pMaterial->msProperties.meBumpSpace == BS_Mesh)
	{
		return RASTER_BUMP_MESH;
	}
	return psSubmesh->bTangentBump ? RASTER_BUMP_TANGENT : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// An unlit submesh's copy of cooked vertex uiVertex, made the first time
// it's asked for after the raster vertices made from the cooked ones (so
// at or after the mesh's muiFirstUnlit).  paiCopyOf is each cooked
// vertex's copy, -1 for none yet, and paiCookedOf each copy's cooked
// vertex.
//
//////////////////////////////////////////////////////////////////////////
static int32 CopyRasterUnlitVertex(CRasterMesh* pcRaster, CCookedMesh* pcCooked, CArrayCookedInt* paiCopyOf, CArrayCookedInt* paiCookedOf, uint32 uiVertex)
{
	SRasterVertex	sVertex;
	int32			iCopy;

	iCopy = paiCopyOf->GetValue(uiVertex);
	if (iCopy < 0)
	{
		iCopy = (int32)pcRaster->masVertices.NumElements();
		sVertex = *pcRaster->masVertices.Get(uiVertex);
		pcRaster->masVertices.Add(&sVertex);
		if (pcCooked->IsSkinned())
		{
			AddRasterSkinVertex(pcRaster, pcCooked, uiVertex);
		}
		paiCopyOf->SetValue(uiVertex, iCopy);
		paiCookedOf->Add((int32)uiVertex);
	}
	return iCopy;
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle's colour is its first corner's if the mesh has vertex colours,
// and its submesh's if not.  It's additive if its submesh is, and otherwise
// transparent if its colour is or its submesh is.  Each goes in its list's
// run of iTexture and iBump, whose normals are in iBumpSpace.  With paiCopyOf its corners are the unlit copies of the
// cooked vertices (CopyRasterUnlitVertex).
//
//////////////////////////////////////////////////////////////////////////
static void AddRasterTriangles(CRasterMesh* pcRaster, CCookedMesh* pcCooked, SCookedSubmesh* psSubmesh, int32 iTexture, int32 iBump, int32 iBumpSpace, CArrayCookedInt* paiCopyOf, CArrayCookedInt* paiCookedOf)
{
	SRasterTriangle*		psTriangle;
	uint32*					puiIndices;
	uint32					uiColour;
	uint32					i;
	int						k;
	CArrayRasterTriangle*	pasTriangles;
	CArrayRasterTextureRun*	pasRuns;

	puiIndices = pcCooked->mauiIndices.GetData() + psSubmesh->uiFirstIndex;
	for (i = 0; i < psSubmesh->uiNumIndices; i += 3)
	{
		uiColour = pcCooked->HasColours() ? pcCooked->mauiColours.GetValue(puiIndices[i]) : psSubmesh->uiColour;
		if (psSubmesh->bAdditive)
		{
			pasTriangles = &pcRaster->masAdditive;
			pasRuns = &pcRaster->masAdditiveRuns;
		}
		else if (psSubmesh->bTransparent || ((uiColour >> 24) != 0xFF))
		{
			pasTriangles = &pcRaster->masTransparent;
			pasRuns = &pcRaster->masTransparentRuns;
		}
		else
		{
			pasTriangles = &pcRaster->masOpaque;
			pasRuns = &pcRaster->masOpaqueRuns;
		}
		psTriangle = pasTriangles->Add();
		for (k = 0; k < 3; k++)
		{
			psTriangle->aiVertex[k] = paiCopyOf ? CopyRasterUnlitVertex(pcRaster, pcCooked, paiCopyOf, paiCookedOf, puiIndices[i + k]) : (int32)puiIndices[i + k];
		}
		psTriangle->uiColour = uiColour;
		pcRaster->AddRun(pasRuns, (uint32)(pasTriangles->NumElements() - 1), iTexture, iBump, iBumpSpace, psSubmesh->bTwoSided);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cooked mesh's UVs, then the unlit copies' (their cooked vertices'
// in paiCookedOf), or all 0 if it has none.
//
//////////////////////////////////////////////////////////////////////////
static void AddRasterUVs(CRasterMesh* pcRaster, CCookedMesh* pcCooked, CArrayCookedInt* paiCookedOf)
{
	SFloat32Vec2*	psUV;
	SInt32Vec2*		psRasterUV;
	size			i;
	size			uiCooked;

	for (i = 0; i < pcCooked->NumVertices() + paiCookedOf->NumElements(); i++)
	{
		psRasterUV = pcRaster->masUVs.Add();
		if (pcCooked->HasUVs())
		{
			uiCooked = (i < pcCooked->NumVertices()) ? i : (size)paiCookedOf->GetValue(i - pcCooked->NumVertices());
			psUV = pcCooked->masUVs.Get(uiCooked);
			psRasterUV->Init(FloatToIntScaled(psUV->x, RASTER_UV_ONE), FloatToIntScaled(psUV->y, RASTER_UV_ONE));
		}
		else
		{
			psRasterUV->Init(0, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cooked mesh's vertices' tangent spaces, then the unlit copies' (see
// AddRasterUVs): its tangent, and down its image, w times the normal crossed
// with it (CCookedMesh::masTangents).
//
//////////////////////////////////////////////////////////////////////////
static void AddRasterTangents(CRasterMesh* pcRaster, CCookedMesh* pcCooked, CArrayCookedInt* paiCookedOf)
{
	SFloat32Vec4*	psCooked;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sTangent;
	SFloat32Vec3	sDown;
	SRasterTangent*	psTangent;
	size			i;
	size			uiCooked;
	float32			fLength;

	for (i = 0; i < pcCooked->NumVertices() + paiCookedOf->NumElements(); i++)
	{
		uiCooked = (i < pcCooked->NumVertices()) ? i : (size)paiCookedOf->GetValue(i - pcCooked->NumVertices());
		psCooked = pcCooked->masTangents.Get(uiCooked);
		sNormal = *pcCooked->masNormals.Get(uiCooked);
		sTangent.Init(psCooked->x, psCooked->y, psCooked->z);
		Float32Vec3Cross(&sDown, &sNormal, &sTangent);
		fLength = sDown.Magnitude();
		if (fLength > 0.0f)
		{
			Float32Vec3Scale(&sDown, &sDown, psCooked->w / fLength);
		}
		psTangent = pcRaster->masTangents.Add();
		psTangent->sTangent.Init(SRasterUnit::FromFloat(sTangent.x), SRasterUnit::FromFloat(sTangent.y), SRasterUnit::FromFloat(sTangent.z));
		psTangent->sDown.Init(SRasterUnit::FromFloat(sDown.x), SRasterUnit::FromFloat(sDown.y), SRasterUnit::FromFloat(sDown.z));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cooked mesh's vertices, moved by -psCentre and with iScale units to
// each of the mesh's, and its triangles.  A submesh with a bump image and
// no diffuse image is textured white, so its bump lights it.  A bump in
// tangent space brings the cooked mesh's tangents.  An unlit
// submesh's triangles (its material's mbUnlit) have no bump, and their
// vertices are from the mesh's muiFirstUnlit on: all of them if every
// submesh is unlit, and otherwise copies of the vertices they'd share with
// the lit ones, put after them.
//
//////////////////////////////////////////////////////////////////////////
static void BuildRasterMeshFrom(CRasterMesh* pcRaster, CCookedMesh* pcCooked, SFloat32Vec3* psCentre, int32 iScale, CRasterRenderer* pcRenderer)
{
	SFloat32Vec3*	psPosition;
	SFloat32Vec3*	psNormal;
	SRasterVertex*	psVertex;
	SCookedSubmesh*	psSubmesh;
	CArrayCookedInt	aiCopyOf;
	CArrayCookedInt	aiCookedOf;
	size			i;
	size			uiUnlit;
	int32			iTexture;
	int32			iBump;
	int32			iBumpSpace;
	bool			bCopies;
	bool			bTangents;

	for (i = 0; i < pcCooked->NumVertices(); i++)
	{
		psPosition = pcCooked->masPositions.Get(i);
		psNormal = pcCooked->masNormals.Get(i);
		psVertex = pcRaster->masVertices.Add();
		memset(psVertex, 0, sizeof(SRasterVertex));  //Its padding is saved with it, so WriteFile writes the same bytes each time.
		psVertex->sPosition.Init(FloatToIntScaled(psPosition->x - psCentre->x, iScale), FloatToIntScaled(psPosition->y - psCentre->y, iScale), FloatToIntScaled(psPosition->z - psCentre->z, iScale));
		psVertex->sNormal.Init(SRasterUnit::FromFloat(psNormal->x), SRasterUnit::FromFloat(psNormal->y), SRasterUnit::FromFloat(psNormal->z));
		if (pcCooked->IsSkinned())
		{
			AddRasterSkinVertex(pcRaster, pcCooked, i);
		}
	}
	pcRaster->muiNumMatrices = pcCooked->IsSkinned() ? pcCooked->muiNumMatrices : 0;
	for (i = 0; i < pcCooked->mauiEdges.NumElements(); i++)
	{
		pcRaster->mauiEdges.Add(pcCooked->mauiEdges.GetValue(i));  //A vertex is the cooked mesh's.
	}

	uiUnlit = 0;
	for (i = 0; i < pcCooked->masSubmeshes.NumElements(); i++)
	{
		uiUnlit += pcCooked->masSubmeshes.Get(i)->bUnlit ? 1 : 0;
	}
	bCopies = (uiUnlit > 0) && (uiUnlit < pcCooked->masSubmeshes.NumElements());
	pcRaster->muiFirstUnlit = (uiUnlit == 0) ? RASTER_ALL_LIT : (bCopies ? (uint32)pcRaster->masVertices.NumElements() : 0);
	aiCopyOf.Init();
	aiCookedOf.Init();
	if (bCopies)
	{
		aiCopyOf.Resize(pcCooked->NumVertices());
		aiCopyOf.SetArrayValues(-1);
	}

	bTangents = false;
	for (i = 0; i < pcCooked->masSubmeshes.NumElements(); i++)
	{
		psSubmesh = pcCooked->masSubmeshes.Get(i);
		iTexture = FindRasterTexture(pcRaster, pcCooked, i, pcRenderer, MI_Diffuse);
		iBumpSpace = RasterMeshBumpSpace(pcCooked, i);
		iBump = (iBumpSpace < 0) ? RASTER_NO_TEXTURE : FindRasterTexture(pcRaster, pcCooked, i, pcRenderer, MI_Bump);
		if (iBump == RASTER_NO_TEXTURE)
		{
			iBumpSpace = RASTER_BUMP_MESH;
		}
		bTangents |= iBumpSpace == RASTER_BUMP_TANGENT;
		if ((iBump != RASTER_NO_TEXTURE) && (iTexture == RASTER_NO_TEXTURE))
		{
			//Bumped with no diffuse image: textured white, so its pixels are lit by its bump.
			iTexture = pcRaster->AddTexture(OTMalloc<CRasterTexture>(1, 1, (uint64)0));
		}
		if (bCopies && psSubmesh->bUnlit)
		{
			AddRasterTriangles(pcRaster, pcCooked, psSubmesh, iTexture, iBump, iBumpSpace, &aiCopyOf, &aiCookedOf);
		}
		else
		{
			AddRasterTriangles(pcRaster, pcCooked, psSubmesh, iTexture, iBump, iBumpSpace, NULL, NULL);
		}
	}

	//A mesh with no textures has no UVs, unless the virtual texture textures it, and runs only to say what's two sided.
	if ((pcRaster->mapTextures.NumElements() == 0) && !pcRaster->IsTwoSided())
	{
		pcRaster->masOpaqueRuns.ReInit();
		pcRaster->masTransparentRuns.ReInit();
		pcRaster->masAdditiveRuns.ReInit();
	}
	pcRaster->mbVirtual = pcCooked->mbVirtual && pcCooked->HasUVs();
	if ((pcRaster->mapTextures.NumElements() > 0) || pcRaster->mbVirtual)
	{
		AddRasterUVs(pcRaster, pcCooked, &aiCookedOf);
		if (bTangents)
		{
			AddRasterTangents(pcRaster, pcCooked, &aiCookedOf);
		}
	}
	aiCookedOf.Kill();
	aiCopyOf.Kill();

	pcRaster->RemoveDegenerate();
	pcRaster->UpdateBounds();
}


//////////////////////////////////////////////////////////////////////////
//
// Centred on the origin, and scaled so that its largest half width is
// RASTER_MESH_HALF_EXTENT.
//
//////////////////////////////////////////////////////////////////////////
void BuildRasterMesh(CRasterMesh* pcRaster, CCookedMesh* pcCooked)
{
	SFloat32Vec3	sCentre;
	float32			fHalfExtent;
	int32			iScale;

	pcRaster->Clear();
	if (pcCooked->NumTriangles() == 0)
	{
		return;
	}
	sCentre.Init((pcCooked->msMin.x + pcCooked->msMax.x) * 0.5f, (pcCooked->msMin.y + pcCooked->msMax.y) * 0.5f, (pcCooked->msMin.z + pcCooked->msMax.z) * 0.5f);
	fHalfExtent = (pcCooked->msMax.x - pcCooked->msMin.x) * 0.5f;
	if ((pcCooked->msMax.y - pcCooked->msMin.y) * 0.5f > fHalfExtent)
	{
		fHalfExtent = (pcCooked->msMax.y - pcCooked->msMin.y) * 0.5f;
	}
	if ((pcCooked->msMax.z - pcCooked->msMin.z) * 0.5f > fHalfExtent)
	{
		fHalfExtent = (pcCooked->msMax.z - pcCooked->msMin.z) * 0.5f;
	}
	iScale = (fHalfExtent > 0.0f) ? (int32)floor((float64)RASTER_MESH_HALF_EXTENT / (float64)fHalfExtent) : 1;
	BuildRasterMeshFrom(pcRaster, pcCooked, &sCentre, iScale, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Where it is, with iScale units to each of the mesh's.
//
//////////////////////////////////////////////////////////////////////////
void BuildRasterMesh(CRasterMesh* pcRaster, CCookedMesh* pcCooked, int32 iScale)
{
	BuildRasterMesh(pcRaster, pcCooked, iScale, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Where it is, with iScale units to each of the mesh's, textured by
// pcRenderer's textures.
//
//////////////////////////////////////////////////////////////////////////
void BuildRasterMesh(CRasterMesh* pcRaster, CCookedMesh* pcCooked, int32 iScale, CRasterRenderer* pcRenderer)
{
	SFloat32Vec3	sCentre;

	pcRaster->Clear();
	if (pcCooked->NumTriangles() > 0)
	{
		sCentre.Zero();
		BuildRasterMeshFrom(pcRaster, pcCooked, &sCentre, iScale, pcRenderer);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void BuildRasterMesh(CRasterMesh* pcRaster, CMesh* pcMesh)
{
	Ptr<CCookedMesh>	pCooked;

	pCooked = OTMalloc<CCookedMesh>();  //Only built from.
	pCooked->Cook(pcMesh);
	BuildRasterMesh(pcRaster, &pCooked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void BuildRasterMesh(CRasterMesh* pcRaster, CMesh* pcMesh, int32 iScale)
{
	Ptr<CCookedMesh>	pCooked;

	pCooked = OTMalloc<CCookedMesh>();  //Only built from.
	pCooked->Cook(pcMesh);
	BuildRasterMesh(pcRaster, &pCooked, iScale);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for no image, one that can't be a texture and one there isn't the
// memory for.  If there's only the memory for some of its smaller levels, it
// has those.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRasterTexture> MakeRasterTexture(CMaterialImage* pcImage)
{
	Ptr<CRasterTexture>	pTexture;
	CTextureLevels		cLevels;
	uint32*				puiTexels;
	int32				iLevel;

	if (cLevels.Init(pcImage))
	{
		pTexture = OTMalloc<CRasterTexture>(cLevels.GetWidth(0), cLevels.GetHeight(0), (uint64)pcImage->mpImage->GetIndex());
		puiTexels = pTexture->GetTexels(0);
		for (iLevel = 0; (puiTexels != NULL) && (iLevel < cLevels.NumLevels()); iLevel++)
		{
			if (iLevel > 0)
			{
				puiTexels = pTexture->AddLevel(cLevels.GetWidth(iLevel), cLevels.GetHeight(iLevel));
			}
			if (puiTexels != NULL)
			{
				memcpy(puiTexels, cLevels.GetTexels(iLevel), (size)cLevels.GetWidth(iLevel) * (size)cLevels.GetHeight(iLevel) * sizeof(uint32));
			}
		}
		if (pTexture->NumLevels() == 0)
		{
			pTexture = NULL;
		}
	}
	cLevels.Kill();
	return pTexture;
}

