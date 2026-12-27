/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/DiskFile.h"
#include "StandardLib/ClassDefines.h"
#include "RasterArray.h"
#include "RasterMesh.h"


#define RASTER_MESH_FILE_MAGIC		0x48534D52  //RMSH.
#define RASTER_MESH_FILE_VERSION	8  //Version 2 added skins, 3 UVs and texture runs, 4 additive triangles, 5 runs' bumps, 6 unlit vertices, 7 tangents, 8 two sided runs.


struct SRasterMeshFileHeader
{
	uint32		uiMagic;
	uint32		uiVersion;
	uint64		uiSource;
	uint32		uiNumVertices;
	uint32		uiNumOpaque;
	uint32		uiNumTransparent;
	uint32		uiNumSkinVertices;
	uint32		uiNumSkinWeights;
	uint32		uiNumMatrices;
	SInt32Vec3	sMin;
	SInt32Vec3	sMax;
	uint32		uiNumUVs;
	uint32		uiNumOpaqueRuns;
	uint32		uiNumTransparentRuns;
	uint32		uiNumAdditive;
	uint32		uiNumAdditiveRuns;
	uint32		uiFirstUnlit;
	uint32		uiNumTangents;
	uint32		uiPad;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterMesh::Init(void)
{
	PreInit();

	masVertices.Init();
	masOpaque.Init();
	masTransparent.Init();
	masAdditive.Init();
	masSkinVertices.Init();
	masSkinWeights.Init();
	muiNumMatrices = 0;
	muiFirstUnlit = RASTER_ALL_LIT;
	mbVirtual = false;
	msMin.Init(0, 0, 0);
	msMax.Init(0, 0, 0);
	masUVs.Init();
	masTangents.Init();
	masOpaqueRuns.Init();
	masTransparentRuns.Init();
	masAdditiveRuns.Init();
	mapTextures.Init();
	mauiEdges.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterMesh::Free(void)
{
	mauiEdges.Kill();
	masTransparentRuns.Kill();
	masAdditiveRuns.Kill();
	masOpaqueRuns.Kill();
	masTangents.Kill();
	masUVs.Kill();
	masSkinWeights.Kill();
	masSkinVertices.Kill();
	masTransparent.Kill();
	masAdditive.Kill();
	masOpaque.Kill();
	masVertices.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its triangles are saved by WriteFile, not with the object.
//
//////////////////////////////////////////////////////////////////////////
void CRasterMesh::Class(void)
{
	Transient();  //Built from a cooked mesh for the raster renderer: never saved.
	U_Unknown(CArrayRasterVertex, masVertices);
	U_Unknown(CArrayRasterTriangle, masOpaque);
	U_Unknown(CArrayRasterTriangle, masTransparent);
	U_Unknown(CArrayRasterTriangle, masAdditive);
	U_Unknown(CArrayRasterSkinVertex, masSkinVertices);
	U_Unknown(CArrayRasterSkinWeight, masSkinWeights);
	U_UInt32(muiNumMatrices);
	U_UInt32(muiFirstUnlit);
	U_Bool(mbVirtual);
	U_3Int32(msMin);
	U_3Int32(msMax);
	U_Unknown(CArrayInt32Vec2, masUVs);
	U_Unknown(CArrayRasterTangent, masTangents);
	U_Unknown(CArrayRasterTextureRun, masOpaqueRuns);
	U_Unknown(CArrayRasterTextureRun, masTransparentRuns);
	U_Unknown(CArrayRasterTextureRun, masAdditiveRuns);
	M_Embedded(mapTextures);
	U_Unknown(CArrayRasterEdge, mauiEdges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterMesh::Clear(void)
{
	masVertices.ReInit();
	masOpaque.ReInit();
	masTransparent.ReInit();
	masAdditive.ReInit();
	masSkinVertices.ReInit();
	masSkinWeights.ReInit();
	muiNumMatrices = 0;
	muiFirstUnlit = RASTER_ALL_LIT;
	mbVirtual = false;
	msMin.Init(0, 0, 0);
	msMax.Init(0, 0, 0);
	masUVs.ReInit();
	masTangents.ReInit();
	masOpaqueRuns.ReInit();
	masTransparentRuns.ReInit();
	masAdditiveRuns.ReInit();
	mapTextures.RemoveAll();
	mauiEdges.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterMesh::UpdateBounds(void)
{
	size	i;

	msMin.Init(0, 0, 0);
	msMax.Init(0, 0, 0);
	if (masVertices.NumElements() == 0)
	{
		return;
	}
	msMin = masVertices.Get(0)->sPosition;
	msMax = msMin;
	for (i = 1; i < masVertices.NumElements(); i++)
	{
		Int32Vec3Minimize(&msMin, &msMin, &masVertices.Get(i)->sPosition);
		Int32Vec3Maximize(&msMax, &msMax, &masVertices.Get(i)->sPosition);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRasterMesh::NumTriangles(void) const
{
	return masOpaque.NumElements() + masTransparent.NumElements() + masAdditive.NumElements();
}


size CRasterMesh::NumEdges(void) const { return mauiEdges.NumElements() / 2; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterMesh::IsSkinned(void) const
{
	return masSkinVertices.NumElements() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterMesh::IsTextured(void) const
{
	return (masOpaqueRuns.NumElements() > 0) || (masTransparentRuns.NumElements() > 0) || (masAdditiveRuns.NumElements() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Its index, which is the one it already has if it was added before.
//
//////////////////////////////////////////////////////////////////////////
int32 CRasterMesh::AddTexture(Ptr<CRasterTexture> pTexture)
{
	size	i;

	for (i = 0; i < mapTextures.NumElements(); i++)
	{
		if (&mapTextures.Get(i) == &pTexture)
		{
			return (int32)i;
		}
	}
	mapTextures.Add(pTexture);
	return (int32)(mapTextures.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Triangle uiTriangle of a list, the one after the last of its runs, is
// textured by iTexture.  It's in the last run if that's the same texture,
// and the rest of what a run says is too.
//
//////////////////////////////////////////////////////////////////////////
void CRasterMesh::AddRun(CArrayRasterTextureRun* pasRuns, uint32 uiTriangle, int32 iTexture, int32 iBump, int32 iBumpSpace, bool bTwoSided)
{
	SRasterTextureRun*	psRun;
	int32				iTwoSided;

	iTwoSided = bTwoSided ? 1 : 0;
	psRun = pasRuns->Tail();
	if ((psRun != NULL) && (psRun->iTexture == iTexture) && (psRun->iBump == iBump) && (psRun->iBumpSpace == iBumpSpace) && (psRun->iTwoSided == iTwoSided) && (psRun->uiFirst + psRun->uiNumTriangles == uiTriangle))
	{
		psRun->uiNumTriangles++;
		return;
	}
	psRun = pasRuns->Add();
	psRun->uiFirst = uiTriangle;
	psRun->uiNumTriangles = 1;
	psRun->iTexture = iTexture;
	psRun->iBump = iBump;
	psRun->iBumpSpace = iBumpSpace;
	psRun->iTwoSided = iTwoSided;
}


static bool RasterHasTwoSided(CArrayRasterTextureRun* pasRuns)
{
	size	i;

	for (i = 0; i < pasRuns->NumElements(); i++)
	{
		if (pasRuns->Get(i)->iTwoSided != 0)
		{
			return true;
		}
	}
	return false;
}


bool CRasterMesh::IsTwoSided(void) { return RasterHasTwoSided(&masOpaqueRuns) || RasterHasTwoSided(&masTransparentRuns) || RasterHasTwoSided(&masAdditiveRuns); }
size CRasterMesh::NumScreenVertices(void) { return masVertices.NumElements() * (IsTwoSided() ? 2 : 1); }


//////////////////////////////////////////////////////////////////////////
//
// Whether any of its triangles are lit per pixel by a bump texture.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterMesh::HasBumps(void)
{
	CArrayRasterTextureRun*	apasRuns[3];
	size					i;
	int						k;

	if (mbVirtual)
	{
		return true;
	}
	apasRuns[0] = &masOpaqueRuns;
	apasRuns[1] = &masTransparentRuns;
	apasRuns[2] = &masAdditiveRuns;
	for (k = 0; k < 3; k++)
	{
		for (i = 0; i < apasRuns[k]->NumElements(); i++)
		{
			if (apasRuns[k]->Get(i)->iBump != RASTER_NO_TEXTURE)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for none, for one it hasn't got, and for one with no texels (there
// wasn't the memory for them).
//
//////////////////////////////////////////////////////////////////////////
CRasterTexture* CRasterMesh::GetTexture(int32 iTexture)
{
	CRasterTexture*	pcTexture;

	if ((iTexture < 0) || ((size)iTexture >= mapTextures.NumElements()))
	{
		return NULL;
	}
	pcTexture = &mapTextures.Get((size)iTexture);
	return (pcTexture->NumLevels() > 0) ? pcTexture : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The triangle's normal, not made a unit, by the right hand rule.
//
//////////////////////////////////////////////////////////////////////////
static void RasterTriangleNormal(CRasterMesh* pcMesh, SRasterTriangle* psTriangle, int64* piX, int64* piY, int64* piZ)
{
	SInt32Vec3*	psA;
	SInt32Vec3*	psB;
	SInt32Vec3*	psC;
	int64		iBX;
	int64		iBY;
	int64		iBZ;
	int64		iCX;
	int64		iCY;
	int64		iCZ;

	psA = &pcMesh->masVertices.Get(psTriangle->aiVertex[0])->sPosition;
	psB = &pcMesh->masVertices.Get(psTriangle->aiVertex[1])->sPosition;
	psC = &pcMesh->masVertices.Get(psTriangle->aiVertex[2])->sPosition;
	iBX = (int64)psB->x - psA->x;
	iBY = (int64)psB->y - psA->y;
	iBZ = (int64)psB->z - psA->z;
	iCX = (int64)psC->x - psA->x;
	iCY = (int64)psC->y - psA->y;
	iCZ = (int64)psC->z - psA->z;
	*piX = iBY * iCZ - iBZ * iCY;
	*piY = iBZ * iCX - iBX * iCZ;
	*piZ = iBX * iCY - iBY * iCX;
}


//////////////////////////////////////////////////////////////////////////
//
// Moves those from uiFirst to uiEnd with some area down to *puiKept.
//
//////////////////////////////////////////////////////////////////////////
static void RasterKeepTriangles(CRasterMesh* pcMesh, SRasterTriangle* psTriangle, size uiFirst, size uiEnd, size* puiKept)
{
	size	i;
	int64	iX;
	int64	iY;
	int64	iZ;

	for (i = uiFirst; i < uiEnd; i++)
	{
		RasterTriangleNormal(pcMesh, &psTriangle[i], &iX, &iY, &iZ);
		if ((iX != 0) || (iY != 0) || (iZ != 0))
		{
			psTriangle[*puiKept] = psTriangle[i];
			(*puiKept)++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Keeps the triangles with some area, and the runs with any of them, which
// still cover the list.  Returns how many triangles went.
//
//////////////////////////////////////////////////////////////////////////
static size RasterRemoveDegenerate(CRasterMesh* pcMesh, CArrayRasterTriangle* pasTriangles, CArrayRasterTextureRun* pasRuns)
{
	SRasterTriangle*	psTriangle;
	SRasterTextureRun*	psRun;
	SRasterTextureRun*	psKeptRun;
	size				uiNumTriangles;
	size				uiNumRuns;
	size				uiKept;
	size				uiRunsKept;
	size				uiFirstKept;
	size				i;

	uiNumTriangles = pasTriangles->NumElements();
	psTriangle = pasTriangles->GetData();
	uiNumRuns = pasRuns->NumElements();
	uiKept = 0;
	uiRunsKept = 0;
	if (uiNumRuns == 0)
	{
		RasterKeepTriangles(pcMesh, psTriangle, 0, uiNumTriangles, &uiKept);
	}
	for (i = 0; i < uiNumRuns; i++)
	{
		psRun = pasRuns->Get(i);
		uiFirstKept = uiKept;
		RasterKeepTriangles(pcMesh, psTriangle, psRun->uiFirst, psRun->uiFirst + psRun->uiNumTriangles, &uiKept);
		if (uiKept > uiFirstKept)
		{
			psKeptRun = pasRuns->Get(uiRunsKept);
			psKeptRun->iTexture = psRun->iTexture;
			psKeptRun->iBump = psRun->iBump;
			psKeptRun->iBumpSpace = psRun->iBumpSpace;
			psKeptRun->iTwoSided = psRun->iTwoSided;
			psKeptRun->uiFirst = (uint32)uiFirstKept;
			psKeptRun->uiNumTriangles = (uint32)(uiKept - uiFirstKept);
			uiRunsKept++;
		}
	}
	if (uiKept < uiNumTriangles)
	{
		pasTriangles->RemoveRange(uiKept, uiNumTriangles);
	}
	if (uiRunsKept < uiNumRuns)
	{
		pasRuns->RemoveRange(uiRunsKept, uiNumRuns);
	}
	return uiNumTriangles - uiKept;
}


//////////////////////////////////////////////////////////////////////////
//
// Returns how many triangles went.
//
//////////////////////////////////////////////////////////////////////////
size CRasterMesh::RemoveDegenerate(void)
{
	size	uiRemoved;

	uiRemoved = RasterRemoveDegenerate(this, &masOpaque, &masOpaqueRuns);
	uiRemoved += RasterRemoveDegenerate(this, &masTransparent, &masTransparentRuns);
	uiRemoved += RasterRemoveDegenerate(this, &masAdditive, &masAdditiveRuns);
	return uiRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CRasterMesh::WriteFile(const char* szFilename, uint64 uiSource)
{
	CDiskFile				cFile;
	SRasterMeshFileHeader	sHeader;
	bool					bResult;

	memset(&sHeader, 0, sizeof(sHeader));
	sHeader.uiMagic = RASTER_MESH_FILE_MAGIC;
	sHeader.uiVersion = RASTER_MESH_FILE_VERSION;
	sHeader.uiSource = uiSource;
	sHeader.uiNumVertices = (uint32)masVertices.NumElements();
	sHeader.uiNumOpaque = (uint32)masOpaque.NumElements();
	sHeader.uiNumTransparent = (uint32)masTransparent.NumElements();
	sHeader.uiNumSkinVertices = (uint32)masSkinVertices.NumElements();
	sHeader.uiNumSkinWeights = (uint32)masSkinWeights.NumElements();
	sHeader.uiNumMatrices = muiNumMatrices;
	sHeader.sMin = msMin;
	sHeader.sMax = msMax;
	sHeader.uiNumUVs = (uint32)masUVs.NumElements();
	sHeader.uiNumOpaqueRuns = (uint32)masOpaqueRuns.NumElements();
	sHeader.uiNumTransparentRuns = (uint32)masTransparentRuns.NumElements();
	sHeader.uiNumAdditive = (uint32)masAdditive.NumElements();
	sHeader.uiNumAdditiveRuns = (uint32)masAdditiveRuns.NumElements();
	sHeader.uiFirstUnlit = muiFirstUnlit;
	sHeader.uiNumTangents = (uint32)masTangents.NumElements();

	cFile.Init(szFilename);
	if (!cFile.Open(EFM_Write_Replace))
	{
		cFile.Kill();
		return false;
	}
	bResult = cFile.Write(&sHeader, sizeof(sHeader), 1) == 1;
	bResult = bResult && ((sHeader.uiNumVertices == 0) || (cFile.Write(masVertices.GetData(), sizeof(SRasterVertex), sHeader.uiNumVertices) == sHeader.uiNumVertices));
	bResult = bResult && ((sHeader.uiNumOpaque == 0) || (cFile.Write(masOpaque.GetData(), sizeof(SRasterTriangle), sHeader.uiNumOpaque) == sHeader.uiNumOpaque));
	bResult = bResult && ((sHeader.uiNumTransparent == 0) || (cFile.Write(masTransparent.GetData(), sizeof(SRasterTriangle), sHeader.uiNumTransparent) == sHeader.uiNumTransparent));
	bResult = bResult && ((sHeader.uiNumSkinVertices == 0) || (cFile.Write(masSkinVertices.GetData(), sizeof(SRasterSkinVertex), sHeader.uiNumSkinVertices) == sHeader.uiNumSkinVertices));
	bResult = bResult && ((sHeader.uiNumSkinWeights == 0) || (cFile.Write(masSkinWeights.GetData(), sizeof(SRasterSkinWeight), sHeader.uiNumSkinWeights) == sHeader.uiNumSkinWeights));
	bResult = bResult && ((sHeader.uiNumUVs == 0) || (cFile.Write(masUVs.GetData(), sizeof(SInt32Vec2), sHeader.uiNumUVs) == sHeader.uiNumUVs));
	bResult = bResult && ((sHeader.uiNumOpaqueRuns == 0) || (cFile.Write(masOpaqueRuns.GetData(), sizeof(SRasterTextureRun), sHeader.uiNumOpaqueRuns) == sHeader.uiNumOpaqueRuns));
	bResult = bResult && ((sHeader.uiNumTransparentRuns == 0) || (cFile.Write(masTransparentRuns.GetData(), sizeof(SRasterTextureRun), sHeader.uiNumTransparentRuns) == sHeader.uiNumTransparentRuns));
	bResult = bResult && ((sHeader.uiNumAdditive == 0) || (cFile.Write(masAdditive.GetData(), sizeof(SRasterTriangle), sHeader.uiNumAdditive) == sHeader.uiNumAdditive));
	bResult = bResult && ((sHeader.uiNumAdditiveRuns == 0) || (cFile.Write(masAdditiveRuns.GetData(), sizeof(SRasterTextureRun), sHeader.uiNumAdditiveRuns) == sHeader.uiNumAdditiveRuns));
	bResult = bResult && ((sHeader.uiNumTangents == 0) || (cFile.Write(masTangents.GetData(), sizeof(SRasterTangent), sHeader.uiNumTangents) == sHeader.uiNumTangents));
	cFile.Close();
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// How long a file with this header is: the header, then every array.
//
//////////////////////////////////////////////////////////////////////////
static uint64 RasterMeshFileLength(SRasterMeshFileHeader* psHeader)
{
	uint64	uiLength;

	uiLength = sizeof(SRasterMeshFileHeader);
	uiLength += (uint64)psHeader->uiNumVertices * sizeof(SRasterVertex);
	uiLength += (uint64)psHeader->uiNumOpaque * sizeof(SRasterTriangle);
	uiLength += (uint64)psHeader->uiNumTransparent * sizeof(SRasterTriangle);
	uiLength += (uint64)psHeader->uiNumSkinVertices * sizeof(SRasterSkinVertex);
	uiLength += (uint64)psHeader->uiNumSkinWeights * sizeof(SRasterSkinWeight);
	uiLength += (uint64)psHeader->uiNumUVs * sizeof(SInt32Vec2);
	uiLength += (uint64)psHeader->uiNumOpaqueRuns * sizeof(SRasterTextureRun);
	uiLength += (uint64)psHeader->uiNumTransparentRuns * sizeof(SRasterTextureRun);
	uiLength += (uint64)psHeader->uiNumAdditive * sizeof(SRasterTriangle);
	uiLength += (uint64)psHeader->uiNumAdditiveRuns * sizeof(SRasterTextureRun);
	uiLength += (uint64)psHeader->uiNumTangents * sizeof(SRasterTangent);
	return uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// False, leaving the mesh as it was, if the file isn't there, isn't this
// version, wasn't built from uiSource or isn't as long as its header says.
// False, leaving the mesh empty, if there isn't the memory for it or it
// can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterMesh::ReadFile(const char* szFilename, uint64 uiSource)
{
	CDiskFile				cFile;
	SRasterMeshFileHeader	sHeader;
	filePos					iLength;
	bool					bResult;

	cFile.Init(szFilename);
	if (!cFile.Open(EFM_Read))
	{
		cFile.Kill();
		return false;
	}
	iLength = cFile.Size();
	bResult = cFile.Read(&sHeader, sizeof(sHeader), 1) == 1;
	bResult = bResult && (sHeader.uiMagic == RASTER_MESH_FILE_MAGIC) && (sHeader.uiVersion == RASTER_MESH_FILE_VERSION) && (sHeader.uiSource == uiSource);
	bResult = bResult && (RasterMeshFileLength(&sHeader) == (uint64)iLength);
	if (bResult)
	{
		Clear();
		bResult = RasterResize(&masVertices, sHeader.uiNumVertices);
		bResult = bResult && RasterResize(&masOpaque, sHeader.uiNumOpaque);
		bResult = bResult && RasterResize(&masTransparent, sHeader.uiNumTransparent);
		bResult = bResult && RasterResize(&masSkinVertices, sHeader.uiNumSkinVertices);
		bResult = bResult && RasterResize(&masSkinWeights, sHeader.uiNumSkinWeights);
		bResult = bResult && RasterResize(&masUVs, sHeader.uiNumUVs);
		bResult = bResult && RasterResize(&masOpaqueRuns, sHeader.uiNumOpaqueRuns);
		bResult = bResult && RasterResize(&masTransparentRuns, sHeader.uiNumTransparentRuns);
		bResult = bResult && RasterResize(&masAdditive, sHeader.uiNumAdditive);
		bResult = bResult && RasterResize(&masAdditiveRuns, sHeader.uiNumAdditiveRuns);
		bResult = bResult && RasterResize(&masTangents, sHeader.uiNumTangents);
		muiNumMatrices = sHeader.uiNumMatrices;
		muiFirstUnlit = sHeader.uiFirstUnlit;
		bResult = bResult && ((sHeader.uiNumVertices == 0) || (cFile.Read(masVertices.GetData(), sizeof(SRasterVertex), sHeader.uiNumVertices) == sHeader.uiNumVertices));
		bResult = bResult && ((sHeader.uiNumOpaque == 0) || (cFile.Read(masOpaque.GetData(), sizeof(SRasterTriangle), sHeader.uiNumOpaque) == sHeader.uiNumOpaque));
		bResult = bResult && ((sHeader.uiNumTransparent == 0) || (cFile.Read(masTransparent.GetData(), sizeof(SRasterTriangle), sHeader.uiNumTransparent) == sHeader.uiNumTransparent));
		bResult = bResult && ((sHeader.uiNumSkinVertices == 0) || (cFile.Read(masSkinVertices.GetData(), sizeof(SRasterSkinVertex), sHeader.uiNumSkinVertices) == sHeader.uiNumSkinVertices));
		bResult = bResult && ((sHeader.uiNumSkinWeights == 0) || (cFile.Read(masSkinWeights.GetData(), sizeof(SRasterSkinWeight), sHeader.uiNumSkinWeights) == sHeader.uiNumSkinWeights));
		bResult = bResult && ((sHeader.uiNumUVs == 0) || (cFile.Read(masUVs.GetData(), sizeof(SInt32Vec2), sHeader.uiNumUVs) == sHeader.uiNumUVs));
		bResult = bResult && ((sHeader.uiNumOpaqueRuns == 0) || (cFile.Read(masOpaqueRuns.GetData(), sizeof(SRasterTextureRun), sHeader.uiNumOpaqueRuns) == sHeader.uiNumOpaqueRuns));
		bResult = bResult && ((sHeader.uiNumTransparentRuns == 0) || (cFile.Read(masTransparentRuns.GetData(), sizeof(SRasterTextureRun), sHeader.uiNumTransparentRuns) == sHeader.uiNumTransparentRuns));
		bResult = bResult && ((sHeader.uiNumAdditive == 0) || (cFile.Read(masAdditive.GetData(), sizeof(SRasterTriangle), sHeader.uiNumAdditive) == sHeader.uiNumAdditive));
		bResult = bResult && ((sHeader.uiNumAdditiveRuns == 0) || (cFile.Read(masAdditiveRuns.GetData(), sizeof(SRasterTextureRun), sHeader.uiNumAdditiveRuns) == sHeader.uiNumAdditiveRuns));
		bResult = bResult && ((sHeader.uiNumTangents == 0) || (cFile.Read(masTangents.GetData(), sizeof(SRasterTangent), sHeader.uiNumTangents) == sHeader.uiNumTangents));
		msMin = sHeader.sMin;
		msMax = sHeader.sMax;
		if (!bResult)
		{
			Clear();
		}
	}
	cFile.Close();
	cFile.Kill();
	return bResult;
}
