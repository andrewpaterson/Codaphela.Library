/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VulkanLib

Codaphela VulkanLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VulkanLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VulkanLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "VulkanRenderMesh.h"


#define VULKAN_WHITE	0xFFFFFFFF


//////////////////////////////////////////////////////////////////////////
//
// A mesh the renderer couldn't make buffers for isn't drawn.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderMesh::Init(Ptr<CVulkanRenderer> pRenderer, CCookedMesh* pcCooked)
{
	PreInit();

	CRenderMesh::Init(pRenderer, pcCooked->HasEdges());
	memset(&msPositions, 0, sizeof(SVulkanBuffer));
	memset(&msNormals, 0, sizeof(SVulkanBuffer));
	memset(&msColours, 0, sizeof(SVulkanBuffer));
	memset(&msUVs, 0, sizeof(SVulkanBuffer));
	memset(&msTangents, 0, sizeof(SVulkanBuffer));
	memset(&msIndices, 0, sizeof(SVulkanBuffer));
	memset(&msEdges, 0, sizeof(SVulkanBuffer));
	muiNumEdgeIndices = 0;
	memset(&msSkinVertices, 0, sizeof(SVulkanBuffer));
	memset(&msSkinWeights, 0, sizeof(SVulkanBuffer));
	mhSkin = VK_NULL_HANDLE;
	muiNumMatrices = 0;
	masSubmeshes.Init();
	mapTextures.Init();
	maiCorners.Init();
	muiNumCorners = 0;
	mbVirtual =pcCooked->mbVirtual && pcCooked->HasUVs();
	msMiddle.Init((pcCooked->msMin.x + pcCooked->msMax.x) * 0.5f, (pcCooked->msMin.y + pcCooked->msMax.y) * 0.5f, (pcCooked->msMin.z + pcCooked->msMax.z) * 0.5f);
	mbMade = pRenderer->IsReady() && (pcCooked->NumTriangles() > 0) && Make(&pRenderer, pcCooked);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderMesh::Class(void)
{
	CRenderMesh::Class();
	U_Data(SVulkanBuffer, msPositions);
	U_Data(SVulkanBuffer, msNormals);
	U_Data(SVulkanBuffer, msColours);
	U_Data(SVulkanBuffer, msUVs);
	U_Data(SVulkanBuffer, msTangents);
	U_Data(SVulkanBuffer, msIndices);
	U_Data(SVulkanBuffer, msEdges);
	U_UInt32(muiNumEdgeIndices);
	U_Data(SVulkanBuffer, msSkinVertices);
	U_Data(SVulkanBuffer, msSkinWeights);
	U_Pointer(mhSkin);
	U_UInt32(muiNumMatrices);
	U_Unknown(CArrayVulkanSubmesh, masSubmeshes);
	M_Embedded(mapTextures);
	U_Unknown(CArrayCookedInt, maiCorners);
	U_Size(muiNumCorners);
	U_Bool(mbVirtual);
	U_Bool(mbMade);
}


//////////////////////////////////////////////////////////////////////////
//
// Its renderer is freed after it (CRenderMesh), so it's there to destroy
// the buffers with.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderMesh::Free(void)
{
	Ptr<CVulkanRenderer>	pRenderer;

	pRenderer = mpRenderer;
	if (pRenderer.IsNotNull())
	{
		pRenderer->FreeSkin(mhSkin);
		pRenderer->DestroyBuffer(&msSkinWeights);
		pRenderer->DestroyBuffer(&msSkinVertices);
		pRenderer->DestroyBuffer(&msEdges);
		pRenderer->DestroyBuffer(&msIndices);
		pRenderer->DestroyBuffer(&msTangents);
		pRenderer->DestroyBuffer(&msUVs);
		pRenderer->DestroyBuffer(&msColours);
		pRenderer->DestroyBuffer(&msNormals);
		pRenderer->DestroyBuffer(&msPositions);
	}
	maiCorners.Kill();
	masSubmeshes.Kill();
	CRenderMesh::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderMesh::Make(CVulkanRenderer* pcRenderer, CCookedMesh* pcCooked)
{
	SVulkanSubmesh*		psSubmesh;
	SCookedSubmesh*		psCooked;
	Ptr<CMaterial>		pMaterial;
	Ptr<CVulkanTexture>	pTexture;
	Ptr<CVulkanTexture>	pBump;
	uint32*				puiColours;
	size				uiNumVertices;
	size				i;

	uiNumVertices = pcCooked->NumVertices();
	if (!pcRenderer->CreateBuffer(&msPositions, uiNumVertices * sizeof(SFloat32Vec3), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
		!pcRenderer->CreateBuffer(&msNormals, uiNumVertices * sizeof(SFloat32Vec3), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) ||
		!pcRenderer->CreateBuffer(&msColours, uiNumVertices * sizeof(uint32), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
		!pcRenderer->CreateBuffer(&msUVs, uiNumVertices * sizeof(SFloat32Vec2), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
		!pcRenderer->CreateBuffer(&msTangents, uiNumVertices * sizeof(SFloat32Vec4), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) ||
		!pcRenderer->CreateBuffer(&msIndices, pcCooked->mauiIndices.NumElements() * sizeof(uint32), VK_BUFFER_USAGE_INDEX_BUFFER_BIT))
	{
		return false;
	}

	memcpy(msPositions.pvMapped, pcCooked->masPositions.GetData(), uiNumVertices * sizeof(SFloat32Vec3));
	memcpy(msNormals.pvMapped, pcCooked->masNormals.GetData(), uiNumVertices * sizeof(SFloat32Vec3));
	memcpy(msIndices.pvMapped, pcCooked->mauiIndices.GetData(), pcCooked->mauiIndices.NumElements() * sizeof(uint32));
	if (pcCooked->HasUVs())
	{
		memcpy(msUVs.pvMapped, pcCooked->masUVs.GetData(), uiNumVertices * sizeof(SFloat32Vec2));
	}
	else
	{
		memset(msUVs.pvMapped, 0, uiNumVertices * sizeof(SFloat32Vec2));
	}
	if (pcCooked->HasTangents())
	{
		memcpy(msTangents.pvMapped, pcCooked->masTangents.GetData(), uiNumVertices * sizeof(SFloat32Vec4));
	}
	else
	{
		memset(msTangents.pvMapped, 0, uiNumVertices * sizeof(SFloat32Vec4));
	}
	puiColours = (uint32*)msColours.pvMapped;
	for (i = 0; i < uiNumVertices; i++)
	{
		puiColours[i] = pcCooked->HasColours() ? pcCooked->mauiColours.GetValue(i) : VULKAN_WHITE;
	}

	for (i = 0; i < pcCooked->masSubmeshes.NumElements(); i++)
	{
		psCooked = pcCooked->masSubmeshes.Get(i);
		psSubmesh = masSubmeshes.Add();
		psSubmesh->uiFirstIndex = psCooked->uiFirstIndex;
		psSubmesh->uiNumIndices = psCooked->uiNumIndices;
		psSubmesh->uiColour = pcCooked->HasColours() ? VULKAN_WHITE : psCooked->uiColour;
		psSubmesh->bTransparent = psCooked->bTransparent;
		psSubmesh->bAdditive = psCooked->bAdditive;
		psSubmesh->bUnlit = psCooked->bUnlit;
		psSubmesh->bTangentBump = psCooked->bTangentBump;
		psSubmesh->bTwoSided = psCooked->bTwoSided;
		pMaterial = pcCooked->mapMaterials.Get(i);
		if (mbVirtual)
		{
			pMaterial = NULL;
		}
		pTexture = pcRenderer->GetTexture(pMaterial.IsNull() ? NULL : pMaterial->GetImage(MI_Diffuse));
		psSubmesh->hBump = VK_NULL_HANDLE;
		if (pTexture.IsNotNull())
		{
			mapTextures.Add(pTexture);
			psSubmesh->hTexture = pTexture->GetSet();
		}
		else
		{
			psSubmesh->hTexture = pcRenderer->GetWhite();
		}
		pBump = pcRenderer->GetTexture(pMaterial.IsNull() ? NULL : pMaterial->GetImage(MI_Bump));
		if (pBump.IsNotNull())
		{
			mapTextures.Add(pBump);
			psSubmesh->hBump = pBump->GetSet();
		}
	}
	return MakeEdges(pcRenderer, pcCooked) && (!pcCooked->IsSkinned() || MakeSkin(pcRenderer, pcCooked));
}


//////////////////////////////////////////////////////////////////////////
//
// A cooked mesh whose edges weren't found has none.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderMesh::MakeEdges(CVulkanRenderer* pcRenderer, CCookedMesh* pcCooked)
{
	size	uiBytes;

	uiBytes = pcCooked->mauiEdges.NumElements() * sizeof(uint32);
	if (uiBytes == 0)
	{
		return true;
	}
	if (!pcRenderer->CreateBuffer(&msEdges, uiBytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT))
	{
		return false;
	}
	memcpy(msEdges.pvMapped, pcCooked->mauiEdges.GetData(), uiBytes);
	muiNumEdgeIndices = (uint32)pcCooked->mauiEdges.NumElements();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each vertex's first weight and how many, and each weight's matrix and
// amount, as SCookedSkinVertex and SCookedSkinWeight are and the shader
// reads them.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderMesh::MakeSkin(CVulkanRenderer* pcRenderer, CCookedMesh* pcCooked)
{
	size	uiVerticesSize;
	size	uiWeightsSize;

	uiVerticesSize = pcCooked->masSkinVertices.NumElements() * sizeof(SCookedSkinVertex);
	uiWeightsSize = pcCooked->masSkinWeights.NumElements() * sizeof(SCookedSkinWeight);
	if (!pcRenderer->CreateBuffer(&msSkinVertices, uiVerticesSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) ||
		!pcRenderer->CreateBuffer(&msSkinWeights, uiWeightsSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT))
	{
		return false;
	}
	memcpy(msSkinVertices.pvMapped, pcCooked->masSkinVertices.GetData(), uiVerticesSize);
	if (uiWeightsSize > 0)
	{
		memcpy(msSkinWeights.pvMapped, pcCooked->masSkinWeights.GetData(), uiWeightsSize);
	}
	mhSkin = pcRenderer->AllocateSkin(&msSkinVertices, &msSkinWeights);
	muiNumMatrices = pcCooked->muiNumMatrices;
	return mhSkin != VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// Its buffers, for the frame's draws: of its triangles, or of its edges.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderMesh::Bind(void) { BindWith(msIndices.hBuffer); }
void CVulkanRenderMesh::BindEdges(void) { BindWith(msEdges.hBuffer); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderMesh::BindWith(VkBuffer hIndices)
{
	Ptr<CVulkanRenderer>	pRenderer;
	VkBuffer				ahBuffers[5];
	VkDeviceSize			auiOffsets[5];

	pRenderer = mpRenderer;
	ahBuffers[0] = msPositions.hBuffer;
	ahBuffers[1] = msNormals.hBuffer;
	ahBuffers[2] = msColours.hBuffer;
	ahBuffers[3] = msUVs.hBuffer;
	ahBuffers[4] = msTangents.hBuffer;
	memset(auiOffsets, 0, sizeof(auiOffsets));
	pRenderer->GetFunctions()->vkCmdBindVertexBuffers(pRenderer->GetCommands(), 0, 5, ahBuffers, auiOffsets);
	pRenderer->GetFunctions()->vkCmdBindIndexBuffer(pRenderer->GetCommands(), hIndices, 0, VK_INDEX_TYPE_UINT32);
}


//////////////////////////////////////////////////////////////////////////
//
// pcCooked is the mesh it was made from, cooked from a mesh of
// uiNumCorners corners.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderMesh::KeepCorners(CCookedMesh* pcCooked, size uiNumCorners)
{
	maiCorners.ReInit();
	maiCorners.Copy(&pcCooked->maiCorners);
	muiNumCorners = uiNumCorners;
}


//////////////////////////////////////////////////////////////////////////
//
// asCorners are its mesh's corners where they are now, uiNumCorners of
// them, as many as it was cooked from: copied into its positions in the
// frame the renderer is recording, so the frames before still being drawn
// keep theirs.  False, moving nothing, if it isn't drawn, didn't keep its
// corners, has a different number, or no frame is recorded.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderMesh::MoveCorners(SFloat32Vec3* asCorners, size uiNumCorners)
{
	Ptr<CVulkanRenderer>	pRenderer;
	SFloat32Vec3*			psPositions;
	SFloat32Vec3*			psCorner;
	SFloat32Vec3			sMin;
	SFloat32Vec3			sMax;
	size					uiNumVertices;
	size					i;

	uiNumVertices = maiCorners.NumElements();
	if (!mbMade || (uiNumVertices == 0) || (uiNumCorners != muiNumCorners))
	{
		return false;
	}

	pRenderer = mpRenderer;
	psPositions = (SFloat32Vec3*)pRenderer->StageCopy(&msPositions, 0, uiNumVertices * sizeof(SFloat32Vec3));
	if (psPositions == NULL)
	{
		return false;
	}
	sMin = asCorners[maiCorners.GetValue(0)];
	sMax = sMin;
	for (i = 0; i < uiNumVertices; i++)
	{
		psCorner = &asCorners[maiCorners.GetValue(i)];
		psPositions[i] = *psCorner;
		Float32Vec3Minimize(&sMin, &sMin, psCorner);
		Float32Vec3Maximize(&sMax, &sMax, psCorner);
	}
	msMiddle.Init((sMin.x + sMax.x) * 0.5f, (sMin.y + sMax.y) * 0.5f, (sMin.z + sMax.z) * 0.5f);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// auiColours and asUVs are its mesh's corners' colours and UVs now,
// uiNumCorners of each (either NULL to leave them): copied into its
// vertices in the frame the renderer is recording, as MoveCorners copies
// positions.  False, changing nothing, if MoveCorners would be.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderMesh::RecolourCorners(ARGB32* auiColours, SFloat32Vec2* asUVs, size uiNumCorners)
{
	Ptr<CVulkanRenderer>	pRenderer;
	uint32*					puiColours;
	SFloat32Vec2*			psUVs;
	size					uiNumVertices;
	size					i;

	uiNumVertices = maiCorners.NumElements();
	if (!mbMade || (uiNumVertices == 0) || (uiNumCorners != muiNumCorners))
	{
		return false;
	}

	pRenderer = mpRenderer;
	if (auiColours != NULL)
	{
		puiColours = (uint32*)pRenderer->StageCopy(&msColours, 0, uiNumVertices * sizeof(uint32));
		if (puiColours == NULL)
		{
			return false;
		}
		for (i = 0; i < uiNumVertices; i++)
		{
			puiColours[i] = CookedVertexColour(auiColours[maiCorners.GetValue(i)]);
		}
	}
	if (asUVs != NULL)
	{
		psUVs = (SFloat32Vec2*)pRenderer->StageCopy(&msUVs, 0, uiNumVertices * sizeof(SFloat32Vec2));
		if (psUVs == NULL)
		{
			return false;
		}
		for (i = 0; i < uiNumVertices; i++)
		{
			psUVs[i] = asUVs[maiCorners.GetValue(i)];
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderMesh::IsDrawable(void) const { return mbMade; }
size CVulkanRenderMesh::NumCorners(void) const { return muiNumCorners; }
bool CVulkanRenderMesh::IsSkinned(void) const { return mhSkin != VK_NULL_HANDLE; }
bool CVulkanRenderMesh::IsVirtual(void) const { return mbVirtual; }
uint32 CVulkanRenderMesh::NumMatrices(void) const { return muiNumMatrices; }
uint32 CVulkanRenderMesh::NumEdgeIndices(void) const { return muiNumEdgeIndices; }
VkDescriptorSet CVulkanRenderMesh::GetSkin(void) const { return mhSkin; }
size CVulkanRenderMesh::NumSubmeshes(void) const { return masSubmeshes.NumElements(); }
SVulkanSubmesh* CVulkanRenderMesh::GetSubmesh(size uiIndex) { return masSubmeshes.Get(uiIndex); }
SFloat32Vec3* CVulkanRenderMesh::GetMiddle(void) { return &msMiddle; }

