/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Mesh.h"
#include "CookedMesh.h"


#define COOKED_MESH_VERTICES	9000	//How much of Cook is done once the vertices are made, of WORK_PROGRESS_WHOLE.


//VRML's default material, for a face with no colour and no material.
#define COOKED_DEFAULT_COLOUR	0xFFCCCCCC


//What a face corner is as a vertex: its corner and the indices of what it has.  -1 is none.
struct SCookedCorner
{
	int32	iCorner;
	int32	iNormal;
	int32	iLayer;  //The UV layer iUV is of: the one its face's material's diffuse image reads.
	int32	iUV;
	int32	iColour;
	int32	iHand;  //Which way round its face's UVs are, 1 or -1, if the mesh has tangents, else 0 (see CCookedMesh::masTangents).
};


//Large, as where size is 16 bits it would pass 64KB before the vertices' own arrays do.
typedef CArrayLargeTemplate<SCookedCorner>	CArrayCookedCorner;


//What decides a face's submesh.
struct SCookedFaceKind
{
	int32	iSlot;
	bool	bTransparent;
	bool	bAdditive;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::Init(void)
{
	PreInit();

	masPositions.Init();
	masNormals.Init();
	masUVs.Init();
	masTangents.Init();
	mauiColours.Init();
	maiCorners.Init();
	masSkinVertices.Init();
	masSkinWeights.Init();
	muiNumMatrices = 0;
	mauiIndices.Init();
	masSubmeshes.Init();
	mapMaterials.Init();
	mapMade.Init();
	msMin.Zero();
	msMax.Zero();
	mbVirtual = false;
	mauiEdges.Init();
	mbEdges = false;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::Free(void)
{
	mauiEdges.Kill();
	masSubmeshes.Kill();
	mauiIndices.Kill();
	masSkinWeights.Kill();
	masSkinVertices.Kill();
	maiCorners.Kill();
	mauiColours.Kill();
	masTangents.Kill();
	masUVs.Kill();
	masNormals.Kill();
	masPositions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::Class(void)
{
	Transient();  //Cooked from a mesh when a renderer wants it, and let go: never saved.
	U_Unknown(CArrayCookedVec3, masPositions);
	U_Unknown(CArrayCookedVec3, masNormals);
	U_Unknown(CArrayCookedVec2, masUVs);
	U_Unknown(CArrayCookedVec4, masTangents);
	U_Unknown(CArrayCookedUint, mauiColours);
	U_Unknown(CArrayCookedInt, maiCorners);
	U_Unknown(CArrayCookedSkinVertex, masSkinVertices);
	U_Unknown(CArrayCookedSkinWeight, masSkinWeights);
	U_UInt32(muiNumMatrices);
	U_Unknown(CArrayCookedUint, mauiIndices);
	U_Unknown(CArrayCookedSubmesh, masSubmeshes);
	M_Embedded(mapMaterials);
	M_Embedded(mapMade);
	U_3Float32(msMin);
	U_3Float32(msMax);
	U_Bool(mbVirtual);
	U_Unknown(CArrayCookedUint, mauiEdges);
	U_Bool(mbEdges);
}


//////////////////////////////////////////////////////////////////////////
//
// 0xAARRGGBB, each part rounded to a byte.
//
//////////////////////////////////////////////////////////////////////////
static uint32 CookedColourByte(float32 fPart)
{
	fPart = (fPart < 0.0f) ? 0.0f : ((fPart > 1.0f) ? 1.0f : fPart);
	return (uint32)floor(fPart * 255.0f + 0.5f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 CookedMaterialColour(CMaterial* pcMaterial)
{
	CImageColourARGB*	pcColour;

	if (pcMaterial == NULL)
	{
		return COOKED_DEFAULT_COLOUR;
	}
	pcColour = &pcMaterial->msProperties.mcDiffuseColour;
	return (CookedColourByte(pcColour->mfAlpha) << 24) | (CookedColourByte(pcColour->mfRed) << 16) | (CookedColourByte(pcColour->mfGreen) << 8) | CookedColourByte(pcColour->mfBlue);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CookedVertexColour(ARGB32 uiColour)
{
	return ((uint32)Get8BitAlphaColour(uiColour) << 24) | ((uint32)Get8BitRedColour(uiColour) << 16) | ((uint32)Get8BitGreenColour(uiColour) << 8) | (uint32)Get8BitBlueColour(uiColour);
}


//////////////////////////////////////////////////////////////////////////
//
// The UV layer a face is textured through: the one its material's diffuse
// image reads (CMaterialImage's meUVSource), or the first if the mesh
// hasn't that layer or the face has no material.  A loaded texture that
// tiles is on its own layer, beside the unwrap's.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetCookedFaceLayer(CMesh* pcMesh, CArrayMaterial* papMaterials, int iFace)
{
	CMaterial*	pcMaterial;
	int32		iSlot;
	int32		iLayer;

	if (!pcMesh->mcMaterials.InUse())
	{
		return 0;
	}
	iSlot = pcMesh->mcMaterials.mcFaces.GetValue((size)iFace);
	if ((iSlot < 0) || ((size)iSlot >= papMaterials->NumElements()))
	{
		return 0;
	}
	//GetPlain, here and wherever only the pointer is kept: the array holds the material, and a Ptr made and freed a
	//face or a corner was most of the lookups' cost on the W65C816.
	pcMaterial = papMaterials->GetPlain((size)iSlot);
	if (pcMaterial == NULL)
	{
		return 0;
	}
	iLayer = (int32)pcMaterial->GetImage(MI_Diffuse)->meUVSource;
	return ((iLayer > 0) && ((size)iLayer < pcMesh->mcUVs.mcLayers.NumElements())) ? iLayer : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A face corner's normal, UV and colour, -1 for each it hasn't.  A corner
// with no normal of its own has its face's.
//
//////////////////////////////////////////////////////////////////////////
static void GetCookedCorner(CMesh* pcMesh, CArrayMaterial* papMaterials, int iFace, int k, bool bUVs, SCookedCorner* psCorner)
{
	SMeshNormalFace*	psNormalFace;

	psCorner->iCorner = pcMesh->GetFaceCorners(iFace)[k];
	psCorner->iNormal = -1;
	psCorner->iLayer = 0;
	psCorner->iUV = -1;
	psCorner->iColour = -1;
	psCorner->iHand = 0;
	if (pcMesh->mcNormals.InUse())
	{
		psNormalFace = pcMesh->mcNormals.mcFaces.Get(iFace);
		psCorner->iNormal = psNormalFace->aiCornerNormals[k];
		if (psCorner->iNormal < 0)
		{
			psCorner->iNormal = psNormalFace->iFaceNormal;
		}
	}
	if (bUVs)
	{
		psCorner->iLayer = GetCookedFaceLayer(pcMesh, papMaterials, iFace);
		psCorner->iUV = pcMesh->mcUVs.mcLayers.Get((size)psCorner->iLayer)->mcFaces.Get(iFace)->aiUVs[k];
	}
	if (pcMesh->mcColours.InUse())
	{
		psCorner->iColour = pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[k];
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a material's bump image is in tangent space, and drawn: an
// unlit material's isn't.
//
//////////////////////////////////////////////////////////////////////////
static bool CookedTangentBump(CMaterial* pcMaterial)
{
	if ((pcMaterial == NULL) || pcMaterial->msProperties.mbUnlit || (pcMaterial->msProperties.meBumpSpace != BS_Tangent))
	{
		return false;
	}
	return pcMaterial->GetImage(MI_Bump)->mpImage.IsNotNull();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a mesh's materials has a bump image in tangent space.
//
//////////////////////////////////////////////////////////////////////////
static bool CookedMeshTangentBump(CMesh* pcMesh, CArrayMaterial* papMaterials)
{
	size	i;

	if (!pcMesh->mcMaterials.InUse())
	{
		return false;
	}
	for (i = 0; i < papMaterials->NumElements(); i++)
	{
		if (CookedTangentBump(papMaterials->GetPlain(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The way U grows across a triangle, psTangent, made as long as the
// triangle's area so that a vertex's faces add up weighted by it, and
// which way round its UVs are: 1 if down its image (the way V grows) is
// the normal psNormal crossed with the tangent, -1 if it's the other way.  A
// triangle whose UVs have no area has no tangent, and is 1.
//
//////////////////////////////////////////////////////////////////////////
static int32 CookedTriangleTangent(SFloat32Vec3* psTangent, SFloat32Vec3* psNormal, SFloat32Vec3* psP0, SFloat32Vec3* psP1, SFloat32Vec3* psP2, SFloat32Vec2* psUV0, SFloat32Vec2* psUV1, SFloat32Vec2* psUV2)
{
	SFloat32Vec3	sEdge1;
	SFloat32Vec3	sEdge2;
	SFloat32Vec3	sAlongU;
	SFloat32Vec3	sAlongV;
	SFloat32Vec3	sScaled;
	SFloat32Vec3	sCross;
	SFloat32Vec3	sFace;
	float32			fDU1;
	float32			fDV1;
	float32			fDU2;
	float32			fDV2;
	float32			fArea;
	float32			fLength;

	psTangent->Zero();
	Float32Vec3Subtract(&sEdge1, psP1, psP0);
	Float32Vec3Subtract(&sEdge2, psP2, psP0);
	fDU1 = psUV1->x - psUV0->x;
	fDV1 = psUV1->y - psUV0->y;
	fDU2 = psUV2->x - psUV0->x;
	fDV2 = psUV2->y - psUV0->y;
	fArea = fDU1 * fDV2 - fDU2 * fDV1;
	if (fabs(fArea) < 1e-12f)
	{
		return 1;
	}

	//dP/dU and dP/dV, both over the UVs' area, whose sign doesn't matter to which way round they are.
	Float32Vec3Scale(&sAlongU, &sEdge1, fDV2);
	Float32Vec3Scale(&sScaled, &sEdge2, fDV1);
	Float32Vec3Subtract(&sAlongU, &sAlongU, &sScaled);
	Float32Vec3Scale(&sAlongU, &sAlongU, 1.0f / fArea);
	Float32Vec3Scale(&sAlongV, &sEdge2, fDU1);
	Float32Vec3Scale(&sScaled, &sEdge1, fDU2);
	Float32Vec3Subtract(&sAlongV, &sAlongV, &sScaled);
	Float32Vec3Scale(&sAlongV, &sAlongV, 1.0f / fArea);

	fLength = sAlongU.Magnitude();
	if (fLength > 0.0f)
	{
		Float32Vec3Cross(&sFace, &sEdge1, &sEdge2);
		Float32Vec3Scale(psTangent, &sAlongU, sFace.Magnitude() / fLength);
	}
	Float32Vec3Cross(&sCross, psNormal, &sAlongU);
	return (Float32Vec3Dot(&sCross, &sAlongV) < 0.0f) ? -1 : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Which way round a face's UVs are (see CookedTriangleTangent), by its
// corners' normals, or by its winding if they've none.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetCookedFaceHand(CMesh* pcMesh, SCookedCorner* asCorners)
{
	SFloat32Vec3	asPositions[3];
	SFloat32Vec2	asUVs[3];
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sEdge1;
	SFloat32Vec3	sEdge2;
	SFloat32Vec3	sTangent;
	int				k;

	sNormal.Zero();
	for (k = 0; k < 3; k++)
	{
		if (asCorners[k].iUV < 0)
		{
			return 1;
		}
		asPositions[k] = *pcMesh->GetPosition(asCorners[k].iCorner);
		asUVs[k] = *pcMesh->mcUVs.mcLayers.Get((size)asCorners[k].iLayer)->mcUVs.Get((size)asCorners[k].iUV);
		if (asCorners[k].iNormal >= 0)
		{
			Float32Vec3Add(&sNormal, &sNormal, pcMesh->mcNormals.mcNormals.Get((size)asCorners[k].iNormal));
		}
	}
	if (sNormal.SquareMagnitude() == 0.0f)
	{
		Float32Vec3Subtract(&sEdge1, &asPositions[1], &asPositions[0]);
		Float32Vec3Subtract(&sEdge2, &asPositions[2], &asPositions[0]);
		Float32Vec3Cross(&sNormal, &sEdge1, &sEdge2);
	}
	return CookedTriangleTangent(&sTangent, &sNormal, &asPositions[0], &asPositions[1], &asPositions[2], &asUVs[0], &asUVs[1], &asUVs[2]);
}


//////////////////////////////////////////////////////////////////////////
//
// How a material's faces are blended: its opacity says (MO_Opaque,
// MO_Translucent and MO_Transparent, MO_Additive); MO_Unknown is
// transparent if the diffuse colour's alpha is below one.  No material is
// opaque.
//
//////////////////////////////////////////////////////////////////////////
static void CookedMaterialBlend(CMaterial* pcMaterial, bool* pbTransparent, bool* pbAdditive)
{
	EMaterialOpacity	eOpacity;

	*pbTransparent = false;
	*pbAdditive = false;
	if (pcMaterial == NULL)
	{
		return;
	}
	eOpacity = pcMaterial->msProperties.meOpacity;
	if (eOpacity == MO_Additive)
	{
		*pbAdditive = true;
	}
	else if ((eOpacity == MO_Translucent) || (eOpacity == MO_Transparent))
	{
		*pbTransparent = true;
	}
	else if (eOpacity == MO_Unknown)
	{
		*pbTransparent = (CookedMaterialColour(pcMaterial) >> 24) != 0xFF;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A face's material slot, -1 for none, and whether it's transparent or
// additive: its material's (CookedMaterialBlend), and transparent if its
// first corner's colour is, unless it's additive.
//
//////////////////////////////////////////////////////////////////////////
static void GetCookedFaceKind(CMesh* pcMesh, CArrayMaterial* papMaterials, int iFace, SCookedFaceKind* psKind)
{
	int	iColour;

	psKind->iSlot = -1;
	psKind->bTransparent = false;
	psKind->bAdditive = false;
	if (pcMesh->mcMaterials.InUse())
	{
		psKind->iSlot = pcMesh->mcMaterials.mcFaces.GetValue((size)iFace);
		if ((psKind->iSlot >= 0) && ((size)psKind->iSlot < papMaterials->NumElements()))
		{
			CookedMaterialBlend(papMaterials->GetPlain((size)psKind->iSlot), &psKind->bTransparent, &psKind->bAdditive);
			if (psKind->bAdditive)
			{
				return;
			}
		}
		else
		{
			psKind->iSlot = -1;
		}
	}
	if (pcMesh->mcColours.InUse())
	{
		iColour = pcMesh->mcColours.mcFaces.Get(iFace)->aiCornerColours[0];
		if ((iColour >= 0) && ((CookedVertexColour(pcMesh->mcColours.mcColours.GetValue((size)iColour)) >> 24) != 0xFF))
		{
			psKind->bTransparent = true;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A position's weights, made to add up to one, most first, and none of
// nothing.  False if there isn't room for them.
//
//////////////////////////////////////////////////////////////////////////
static bool AddCookedSkinVertex(CCookedMesh* pcCooked, CMeshSkinVert* pcSkinVert)
{
	SCookedSkinVertex*	psSkin;
	SCookedSkinWeight*	psWeights;
	SCookedSkinWeight	sSwap;
	SSkinWeight*		psFrom;
	float64				fTotal;
	size				uiFirst;
	size				uiCount;
	size				i;
	size				j;

	uiFirst = pcCooked->masSkinWeights.NumElements();
	fTotal = 0.0;
	for (i = 0; i < pcSkinVert->mcWeights.NumElements(); i++)
	{
		psFrom = pcSkinVert->mcWeights.Get(i);
		if (psFrom->fWeight > 0.0f)
		{
			fTotal += psFrom->fWeight;
		}
	}
	for (i = 0; (fTotal > 0.0) && (i < pcSkinVert->mcWeights.NumElements()); i++)
	{
		psFrom = pcSkinVert->mcWeights.Get(i);
		if (psFrom->fWeight > 0.0f)
		{
			psWeights = pcCooked->masSkinWeights.Add();
			if (psWeights == NULL)
			{
				return false;
			}
			psWeights->uiMatrix = (uint32)psFrom->iMatrix;
			psWeights->fWeight = (float32)(psFrom->fWeight / fTotal);
		}
	}

	uiCount = pcCooked->masSkinWeights.NumElements() - uiFirst;
	psWeights = (uiCount > 0) ? pcCooked->masSkinWeights.Get(uiFirst) : NULL;
	for (i = 1; i < uiCount; i++)
	{
		for (j = i; (j > 0) && (psWeights[j].fWeight > psWeights[j - 1].fWeight); j--)
		{
			sSwap = psWeights[j];
			psWeights[j] = psWeights[j - 1];
			psWeights[j - 1] = sSwap;
		}
	}

	psSkin = pcCooked->masSkinVertices.Add();
	if (psSkin == NULL)
	{
		return false;
	}
	psSkin->uiFirst = (uint32)uiFirst;
	psSkin->uiCount = (uint32)uiCount;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A new vertex for a face corner.  False if there isn't room for it.
//
//////////////////////////////////////////////////////////////////////////
static bool AddCookedVertex(CCookedMesh* pcCooked, CMesh* pcMesh, SCookedCorner* psCorner, bool bUVs, bool bSkinned, bool bTangents)
{
	SFloat32Vec3*	psNormal;
	SFloat32Vec2*	psUV;
	SFloat32Vec4*	psTangent;
	uint32			uiColour;

	if (pcCooked->masPositions.Add(pcMesh->GetPosition(psCorner->iCorner)) == NULL)
	{
		return false;
	}
	psNormal = pcCooked->masNormals.Add();
	if (psNormal == NULL)
	{
		return false;
	}
	psNormal->Zero();
	if (psCorner->iNormal >= 0)
	{
		*psNormal = *pcMesh->mcNormals.mcNormals.Get((size)psCorner->iNormal);
	}
	if (bUVs)
	{
		psUV = pcCooked->masUVs.Add();
		if (psUV == NULL)
		{
			return false;
		}
		psUV->Init(0.0f, 0.0f);
		if (psCorner->iUV >= 0)
		{
			*psUV = *pcMesh->mcUVs.mcLayers.Get((size)psCorner->iLayer)->mcUVs.Get((size)psCorner->iUV);
		}
	}
	if (bTangents)
	{
		psTangent = pcCooked->masTangents.Add();
		if (psTangent == NULL)
		{
			return false;
		}
		psTangent->Init(0.0f, 0.0f, 0.0f, (float32)psCorner->iHand);
	}
	if (pcMesh->mcColours.InUse())
	{
		uiColour = (psCorner->iColour >= 0) ? CookedVertexColour(pcMesh->mcColours.mcColours.GetValue((size)psCorner->iColour)) : COOKED_DEFAULT_COLOUR;
		if (!pcCooked->mauiColours.Add(uiColour))
		{
			return false;
		}
	}
	if (bSkinned && !AddCookedSkinVertex(pcCooked, pcMesh->mcSkin.mcSkinVerts.Get((size)psCorner->iCorner)))
	{
		return false;
	}
	return pcCooked->maiCorners.Add(psCorner->iCorner);
}


//////////////////////////////////////////////////////////////////////////
//
// The submesh a face's kind is, made the first time a face of it is found,
// so submeshes are in the order their first faces are.
// ARRAY_ELEMENT_NOT_FOUND if there isn't room for it.
//
//////////////////////////////////////////////////////////////////////////
static size FindCookedSubmesh(CCookedMesh* pcCooked, CArrayMaterial* papMaterials, SCookedFaceKind* psKind, bool bTangents)
{
	SCookedSubmesh*	psSubmesh;
	CMaterial*		pcMaterial;
	size			i;

	for (i = 0; i < pcCooked->masSubmeshes.NumElements(); i++)
	{
		psSubmesh = pcCooked->masSubmeshes.Get(i);
		if ((psSubmesh->iSlot == psKind->iSlot) && (psSubmesh->bTransparent == psKind->bTransparent) && (psSubmesh->bAdditive == psKind->bAdditive))
		{
			return i;
		}
	}
	pcMaterial = (psKind->iSlot >= 0) ? papMaterials->GetPlain((size)psKind->iSlot) : NULL;
	psSubmesh = pcCooked->masSubmeshes.Add();
	if (psSubmesh == NULL)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	psSubmesh->iSlot = psKind->iSlot;
	psSubmesh->uiColour = CookedMaterialColour(pcMaterial);
	psSubmesh->uiFirstIndex = 0;
	psSubmesh->uiNumIndices = 0;
	psSubmesh->bTransparent = psKind->bTransparent;
	psSubmesh->bAdditive = psKind->bAdditive;
	psSubmesh->bUnlit = (pcMaterial != NULL) && pcMaterial->msProperties.mbUnlit;
	psSubmesh->bTwoSided = (pcMaterial != NULL) && pcMaterial->msProperties.mbTwoSided;
	psSubmesh->bTangentBump = bTangents && CookedTangentBump(pcMaterial);
	if (!pcCooked->mapMaterials.Add((psKind->iSlot >= 0) ? papMaterials->Get((size)psKind->iSlot) : Ptr<CMaterial>()))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	return pcCooked->masSubmeshes.NumElements() - 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A vertex for each different corner of each face, and each face's
// submesh.  A corner's vertices are found by going through those made for
// it, as a corner has only a few.  With tangents (if bTangents allows
// them), the faces a vertex is on all have their UVs the same way round.
// False if there isn't room for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCookedMesh::CookVertices(CMesh* pcMesh, CArrayMaterial* papMaterials, bool bTangents, CArrayCookedInt* paiFaceVertices, CArrayCookedInt* paiFaceSubmeshes, CWorkProgress* pcProgress)
{
	SCookedCorner			asCorners[3];
	SCookedCorner*			psCorner;
	SCookedCorner*			psMade;
	SCookedFaceKind			sKind;
	CArrayCookedInt			aiCornerFirst;
	CArrayCookedInt			aiVertexNext;
	CArrayCookedCorner		asMade;
	size					uiSubmesh;
	int						i;
	int						k;
	int32					iVertex;
	bool					bUVs;
	bool					bSkinned;
	bool					bRoom;
	int32					iHand;

	bUVs = pcMesh->mcUVs.InUse() && (pcMesh->mcUVs.mcLayers.NumElements() > 0);
	bSkinned = pcMesh->mcSkin.InUse() && (pcMesh->mcSkin.mcSkinVerts.NumElements() >= (size)pcMesh->NumCorners());
	bTangents = bTangents && bUVs && CookedMeshTangentBump(pcMesh, papMaterials);
	if (bSkinned)
	{
		muiNumMatrices = (uint32)pcMesh->mcSkin.mcInverseSkinMatricies.NumElements();
	}

	aiCornerFirst.Init();
	aiVertexNext.Init();
	asMade.Init();
	aiCornerFirst.Resize(pcMesh->NumCorners());
	aiCornerFirst.SetArrayValues(-1);
	bRoom = (int)aiCornerFirst.NumElements() == pcMesh->NumCorners();
	for (i = 0; bRoom && (i < pcMesh->NumFaces()); i++)
	{
		if ((i & 0xF) == 0)
		{
			pcProgress->Step((size)i, (size)pcMesh->NumFaces());
		}
		GetCookedFaceKind(pcMesh, papMaterials, i, &sKind);
		uiSubmesh = FindCookedSubmesh(this, papMaterials, &sKind, bTangents);
		bRoom = (uiSubmesh != ARRAY_ELEMENT_NOT_FOUND) && paiFaceSubmeshes->Add((int32)uiSubmesh);
		for (k = 0; k < 3; k++)
		{
			GetCookedCorner(pcMesh, papMaterials, i, k, bUVs, &asCorners[k]);
		}
		if (bTangents)
		{
			iHand = GetCookedFaceHand(pcMesh, asCorners);
			for (k = 0; k < 3; k++)
			{
				asCorners[k].iHand = iHand;
			}
		}
		for (k = 0; bRoom && (k < 3); k++)
		{
			psCorner = &asCorners[k];
			for (iVertex = aiCornerFirst.GetValue((size)psCorner->iCorner); iVertex >= 0; iVertex = aiVertexNext.GetValue((size)iVertex))
			{
				psMade = asMade.Get((lsize)iVertex);
				if ((psMade->iNormal == psCorner->iNormal) && (psMade->iLayer == psCorner->iLayer) && (psMade->iUV == psCorner->iUV) && (psMade->iColour == psCorner->iColour) && (psMade->iHand == psCorner->iHand))
				{
					break;
				}
			}
			if (iVertex < 0)
			{
				iVertex = (int32)asMade.NumElements();
				bRoom = (asMade.Add(psCorner) != NULL) && aiVertexNext.Add(aiCornerFirst.GetValue((size)psCorner->iCorner)) &&
					AddCookedVertex(this, pcMesh, psCorner, bUVs, bSkinned, bTangents);
				aiCornerFirst.SetValue((size)psCorner->iCorner, iVertex);
			}
			bRoom = bRoom && paiFaceVertices->Add(iVertex);
		}
	}
	asMade.Kill();
	aiVertexNext.Kill();
	aiCornerFirst.Kill();
	return bRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// Each submesh's triangles, in the order their faces are.  False if there
// isn't room for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCookedMesh::CookIndices(CArrayCookedInt* paiFaceVertices, CArrayCookedInt* paiFaceSubmeshes)
{
	SCookedSubmesh*	psSubmesh;
	size			i;
	size			j;
	int				k;

	for (j = 0; j < masSubmeshes.NumElements(); j++)
	{
		psSubmesh = masSubmeshes.Get(j);
		psSubmesh->uiFirstIndex = (uint32)mauiIndices.NumElements();
		for (i = 0; i < paiFaceSubmeshes->NumElements(); i++)
		{
			if (paiFaceSubmeshes->GetValue(i) == (int32)j)
			{
				for (k = 0; k < 3; k++)
				{
					if (!mauiIndices.Add((uint32)paiFaceVertices->GetValue(i * 3 + k)))
					{
						return false;
					}
				}
			}
		}
		psSubmesh->uiNumIndices = (uint32)mauiIndices.NumElements() - psSubmesh->uiFirstIndex;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each vertex's tangent: its triangles' added up, weighted by their
// areas, made at right angles to its normal and of length one.  A vertex
// none of whose triangles has a tangent, or with no normal, has one at
// right angles to its normal anyway.  Its w is already set.
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::CookTangents(void)
{
	SFloat32Vec4*	psTangent;
	SFloat32Vec3	sTangent;
	SFloat32Vec3	sAlong;
	SFloat32Vec3	sNormal;
	SFloat32Vec3	sAxis;
	uint32*			puiCorners;
	size			i;
	int				k;
	float32			fLength;

	if (masTangents.NumElements() == 0)
	{
		return;
	}
	for (i = 0; i < mauiIndices.NumElements(); i += 3)
	{
		puiCorners = mauiIndices.Get(i);
		sNormal = *masNormals.Get(puiCorners[0]);
		Float32Vec3Add(&sNormal, &sNormal, masNormals.Get(puiCorners[1]));
		Float32Vec3Add(&sNormal, &sNormal, masNormals.Get(puiCorners[2]));
		CookedTriangleTangent(&sTangent, &sNormal, masPositions.Get(puiCorners[0]), masPositions.Get(puiCorners[1]), masPositions.Get(puiCorners[2]), masUVs.Get(puiCorners[0]), masUVs.Get(puiCorners[1]), masUVs.Get(puiCorners[2]));
		for (k = 0; k < 3; k++)
		{
			psTangent = masTangents.Get(puiCorners[k]);
			psTangent->x += sTangent.x;
			psTangent->y += sTangent.y;
			psTangent->z += sTangent.z;
		}
	}

	for (i = 0; i < masTangents.NumElements(); i++)
	{
		psTangent = masTangents.Get(i);
		sNormal = *masNormals.Get(i);
		fLength = sNormal.Magnitude();
		if (fLength > 0.0f)
		{
			Float32Vec3Scale(&sNormal, &sNormal, 1.0f / fLength);
		}
		else
		{
			sNormal.Init(0.0f, 0.0f, 1.0f);
		}
		sTangent.Init(psTangent->x, psTangent->y, psTangent->z);
		for (k = 0; k < 2; k++)
		{
			Float32Vec3Scale(&sAlong, &sNormal, Float32Vec3Dot(&sNormal, &sTangent));
			Float32Vec3Subtract(&sTangent, &sTangent, &sAlong);
			fLength = sTangent.Magnitude();
			if (fLength > 1e-6f)
			{
				break;
			}
			//None, or along the normal: any way at right angles to it.
			if (fabs(sNormal.x) < 0.9f)
			{
				sAxis.Init(1.0f, 0.0f, 0.0f);
			}
			else
			{
				sAxis.Init(0.0f, 1.0f, 0.0f);
			}
			sTangent = sAxis;
		}
		Float32Vec3Scale(&sTangent, &sTangent, 1.0f / fLength);
		psTangent->x = sTangent.x;
		psTangent->y = sTangent.y;
		psTangent->z = sTangent.z;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::CookBounds(void)
{
	size	i;

	msMin.Zero();
	msMax.Zero();
	if (masPositions.NumElements() == 0)
	{
		return;
	}
	msMin = *masPositions.Get(0);
	msMax = msMin;
	for (i = 1; i < masPositions.NumElements(); i++)
	{
		Float32Vec3Minimize(&msMin, &msMin, masPositions.Get(i));
		Float32Vec3Maximize(&msMax, &msMax, masPositions.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// No vertices, triangles or materials.
//
//////////////////////////////////////////////////////////////////////////
void CCookedMesh::Empty(void)
{
	masPositions.ReInit();
	masNormals.ReInit();
	masUVs.ReInit();
	masTangents.ReInit();
	mauiColours.ReInit();
	maiCorners.ReInit();
	masSkinVertices.ReInit();
	masSkinWeights.ReInit();
	mauiIndices.ReInit();
	masSubmeshes.ReInit();
	mapMaterials.RemoveAll();
	mapMade.RemoveAll();
	mauiEdges.ReInit();
	mbEdges = false;
	muiNumMatrices = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces what it had.  With bTangents false it makes no tangents, as if
// no material had a bump image in tangent space.  pcProgress, if not NULL,
// is told how far it has got: making the vertices is nearly all of it.
// papOwn, if not NULL, replaces the mesh's materials, slot for slot, as an
// instance's do (CInstanceMesh::mapMaterials): NULL keeps the mesh's.
// False if there isn't room for the mesh: it is left empty, so whoever
// draws it all the same draws nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CCookedMesh::Cook(CMesh* pcMesh, bool bTangents, CWorkProgress* pcProgress, CArrayMaterial* papOwn)
{
	CArrayMaterial	apReplaced;
	CArrayMaterial*	papMaterials;
	CArrayCookedInt	aiFaceVertices;
	CArrayCookedInt	aiFaceSubmeshes;
	CWorkProgress	cVertices;
	CWorkProgress	cRest;
	size			i;
	bool			bRoom;

	papMaterials = &pcMesh->mcMaterials.mapMaterials;
	apReplaced.Init();
	if (papOwn != NULL)
	{
		for (i = 0; i < papMaterials->NumElements(); i++)
		{
			apReplaced.Add(((i < papOwn->NumElements()) && papOwn->Get(i).IsNotNull()) ? papOwn->Get(i) : papMaterials->Get(i));
		}
		papMaterials = &apReplaced;
	}

	Empty();

	aiFaceVertices.Init();
	aiFaceSubmeshes.Init();
	cVertices.Init(pcProgress, 0, COOKED_MESH_VERTICES);
	bRoom = CookVertices(pcMesh, papMaterials, bTangents, &aiFaceVertices, &aiFaceSubmeshes, &cVertices);
	cRest.Init(pcProgress, COOKED_MESH_VERTICES, WORK_PROGRESS_WHOLE);
	bRoom = bRoom && CookIndices(&aiFaceVertices, &aiFaceSubmeshes);
	if (!bRoom)
	{
		Empty();
	}
	CookTangents();
	CookBounds();
	cRest.Step(1, 1);
	aiFaceSubmeshes.Kill();
	aiFaceVertices.Kill();
	return bRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a mesh cooked with pcMade in a slot is cooked with pcOwn in it
// by changing its submesh alone: they blend alike, neither or both have a
// tangent space bump, and with UVs their images read one layer.
//
//////////////////////////////////////////////////////////////////////////
static bool CookedAlike(CMaterial* pcMade, CMaterial* pcOwn, bool bUVs)
{
	bool	bMadeTransparent;
	bool	bMadeAdditive;
	bool	bOwnTransparent;
	bool	bOwnAdditive;
	int32	iMadeLayer;
	int32	iOwnLayer;

	CookedMaterialBlend(pcMade, &bMadeTransparent, &bMadeAdditive);
	CookedMaterialBlend(pcOwn, &bOwnTransparent, &bOwnAdditive);
	iMadeLayer = (pcMade != NULL) ? (int32)pcMade->GetImage(MI_Diffuse)->meUVSource : 0;
	iOwnLayer = (pcOwn != NULL) ? (int32)pcOwn->GetImage(MI_Diffuse)->meUVSource : 0;
	return (bMadeTransparent == bOwnTransparent) && (bMadeAdditive == bOwnAdditive) &&
		(CookedTangentBump(pcMade) == CookedTangentBump(pcOwn)) && (!bUVs || (iMadeLayer == iOwnLayer));
}


//////////////////////////////////////////////////////////////////////////
//
// Its submeshes have papOwn's materials in place of those it was cooked
// with, slot for slot, as if it had been cooked with them; NULL, or an
// empty list, is those it was cooked with again.  False, with nothing
// changed, if its vertices or submeshes would be others (CookedAlike), or
// it's in a virtual texture: it must be cooked for them.
//
//////////////////////////////////////////////////////////////////////////
bool CCookedMesh::Dress(CArrayMaterial* papOwn)
{
	CArrayMaterial	apWorn;
	Ptr<CMaterial>	pMade;
	Ptr<CMaterial>	pWorn;
	SCookedSubmesh*	psSubmesh;
	size			i;

	if ((papOwn != NULL) && (papOwn->NumElements() == 0))
	{
		papOwn = NULL;
	}
	if ((papOwn == NULL) && (mapMade.NumElements() == 0))
	{
		return true;  //It has never worn any others.
	}
	if (mbVirtual)
	{
		return false;
	}
	if (mapMade.NumElements() == 0)
	{
		for (i = 0; i < mapMaterials.NumElements(); i++)
		{
			mapMade.Add(mapMaterials.Get(i));
		}
	}

	apWorn.Init();
	for (i = 0; i < masSubmeshes.NumElements(); i++)
	{
		psSubmesh = masSubmeshes.Get(i);
		pMade = mapMade.Get(i);
		pWorn = pMade;
		if ((papOwn != NULL) && (psSubmesh->iSlot >= 0) && ((size)psSubmesh->iSlot < papOwn->NumElements()) && papOwn->Get((size)psSubmesh->iSlot).IsNotNull())
		{
			pWorn = papOwn->Get((size)psSubmesh->iSlot);
		}
		if (!CookedAlike(&pMade, &pWorn, HasUVs()))
		{
			apWorn.Kill();
			return false;
		}
		apWorn.Add(pWorn);
	}

	mapMaterials.RemoveAll();
	for (i = 0; i < masSubmeshes.NumElements(); i++)
	{
		psSubmesh = masSubmeshes.Get(i);
		pWorn = apWorn.Get(i);
		psSubmesh->uiColour = CookedMaterialColour(&pWorn);
		psSubmesh->bUnlit = pWorn.IsNotNull() && pWorn->msProperties.mbUnlit;
		psSubmesh->bTwoSided = pWorn.IsNotNull() && pWorn->msProperties.mbTwoSided;
		mapMaterials.Add(pWorn);
	}
	apWorn.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CCookedMesh::NumVertices(void) const { return masPositions.NumElements(); }
size CCookedMesh::NumTriangles(void) const { return mauiIndices.NumElements() / 3; }
bool CCookedMesh::IsSkinned(void) const { return masSkinVertices.NumElements() > 0; }
bool CCookedMesh::HasColours(void) const { return mauiColours.NumElements() > 0; }
bool CCookedMesh::HasUVs(void) const { return masUVs.NumElements() > 0; }
bool CCookedMesh::HasTangents(void) const { return masTangents.NumElements() > 0; }
bool CCookedMesh::HasEdges(void) const { return mbEdges; }
size CCookedMesh::NumEdges(void) const { return mauiEdges.NumElements() / 2; }

