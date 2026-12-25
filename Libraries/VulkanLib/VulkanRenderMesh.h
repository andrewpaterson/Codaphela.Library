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
#ifndef __VULKAN_RENDER_MESH_H__
#define __VULKAN_RENDER_MESH_H__
#include "BaseLib/ArrayTemplate.h"
#include "RenderLib/CookedMesh.h"
#include "RenderLib/RenderMesh.h"
#include "StandardLib/Array.h"
#include "VulkanRenderer.h"
#include "VulkanTexture.h"


//Some of a mesh's triangles, drawn in one colour (0xAARRGGBB) times their vertices' and their texture's, and transparent or not.
struct SVulkanSubmesh
{
	uint32			uiFirstIndex;
	uint32			uiNumIndices;
	uint32			uiColour;
	VkDescriptorSet	hTexture;
	VkDescriptorSet	hBump;  //VK_NULL_HANDLE for none.
	bool			bTransparent;
	bool			bAdditive;
	bool			bUnlit;  //Its material's mbUnlit: drawn as particles are, whatever the lights.
	bool			bTwoSided;  //Its material's mbTwoSided: drawn from behind too.
	bool			bTangentBump;  //Its bump's normals are in tangent space (SCookedSubmesh::bTangentBump), not the mesh's.
};


typedef CArrayTemplate<SVulkanSubmesh>	CArrayVulkanSubmesh;


//A mesh as the Vulkan renderer draws it, made from a cooked mesh: buffers of its positions, normals, colours, UVs, tangents and
//indices, and its submeshes.  A mesh with no vertex colours has white ones, and its submeshes' colours are its materials'.  One with vertex
//colours draws them, its submeshes white.  A submesh is textured with its material's diffuse image, and white with none.  A
//submesh whose material has a bump image is lit per pixel by it, a skinned one's turned by its vertices' bones, as the renderer's
//bumps (CRenderer::SetBumps) say: its normals are in the mesh's space, as a bake makes them, or in tangent space, along the
//cooked mesh's tangents (CCookedMesh::masTangents), as other programs make them.  A mesh with no tangents has them all 0.  A mesh in its scene's virtual
//texture (CCookedMesh::mbVirtual, with UVs) has no textures of its own: a frame drawing from the virtual texture textures and
//bumps it all over from that (CVulkanFrame), and one that isn't draws it white.  A mesh
//with no UVs has them all 0.  A skinned mesh has its skin in storage buffers too, with the set that gives them to the shaders, and
//is drawn where its instance's palette poses it (see CVulkanFrame).  Its buffers are destroyed when it's freed, as nothing is in flight between frames (see
//CVulkanRenderer).
//
//One made of a cooked mesh with its edges found (CCookedMesh::FindEdges) has them too, two of its vertices each: BindEdges is Bind for
//drawing them, as lines (CVulkanRenderer::UseEdges).
//
//A mesh that's moved each frame, as particles are, is made once: KeepCorners keeps the cooked mesh's corner of each vertex
//(CCookedMesh::maiCorners), and MoveCorners writes the vertices' positions from the mesh's corners, put somewhere else, and its
//middle from their bounds.  RecolourCorners writes its vertices' colours and UVs from its mesh's corners' (particles that age);
//its normals and triangles stay as they were made.  Both copy into their buffers in the frame being recorded, so the frames
//before still being drawn keep theirs.
typedef CArray<CVulkanTexture>	CArrayVulkanTexture;


class CVulkanRenderMesh : public CRenderMesh
{
CONSTRUCTABLE(CVulkanRenderMesh);
DESTRUCTABLE(CVulkanRenderMesh);
protected:
	SVulkanBuffer		msPositions;
	SVulkanBuffer		msNormals;
	SVulkanBuffer		msColours;
	SVulkanBuffer		msUVs;
	SVulkanBuffer		msTangents;
	SVulkanBuffer		msIndices;
	SVulkanBuffer		msEdges;
	uint32				muiNumEdgeIndices;
	SVulkanBuffer		msSkinVertices;
	SVulkanBuffer		msSkinWeights;
	VkDescriptorSet		mhSkin;
	uint32				muiNumMatrices;
	CArrayVulkanSubmesh	masSubmeshes;
	CArrayVulkanTexture	mapTextures;  //Those its submeshes are drawn with, which it holds.
	CArrayCookedInt		maiCorners;  //Its cooked mesh's corner of each vertex, if KeepCorners kept them.
	size				muiNumCorners;  //Its mesh's corners, if they were kept.
	SFloat32Vec3		msMiddle;  //Of its bounds, where it's put.
	bool				mbVirtual;
	bool				mbMade;

public:
	void			Init(Ptr<CVulkanRenderer> pRenderer, CCookedMesh* pcCooked);
	void			Class(void) override;
	void			Free(void) override;

	bool			IsDrawable(void) const;
	bool			IsSkinned(void) const;
	bool			IsVirtual(void) const;
	uint32			NumMatrices(void) const;
	VkDescriptorSet	GetSkin(void) const;
	void			Bind(void);
	void			BindEdges(void);
	uint32			NumEdgeIndices(void) const;
	size			NumSubmeshes(void) const;
	SVulkanSubmesh*	GetSubmesh(size uiIndex);
	SFloat32Vec3*	GetMiddle(void);

	void			KeepCorners(CCookedMesh* pcCooked, size uiNumCorners);
	size			NumCorners(void) const;
	bool			MoveCorners(SFloat32Vec3* asCorners, size uiNumCorners);
	bool			RecolourCorners(ARGB32* auiColours, SFloat32Vec2* asUVs, size uiNumCorners);

protected:
	bool			Make(CVulkanRenderer* pcRenderer, CCookedMesh* pcCooked);
	bool			MakeSkin(CVulkanRenderer* pcRenderer, CCookedMesh* pcCooked);
	bool			MakeEdges(CVulkanRenderer* pcRenderer, CCookedMesh* pcCooked);
	void			BindWith(VkBuffer hIndices);
};


#endif // __VULKAN_RENDER_MESH_H__

