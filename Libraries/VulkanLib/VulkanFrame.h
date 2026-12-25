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
#ifndef __VULKAN_FRAME_H__
#define __VULKAN_FRAME_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float4x4.h"
#include "BaseLib/HashSetTemplate.h"
#include "BaseLib/IndexedGeneral.h"
#include "StandardLib/Array.h"
#include "SupportLib/Camera.h"
#include "SupportLib/Material.h"
#include "SupportLib/SceneParticles.h"
#include "RenderLib/RenderLines.h"
#include "RenderLib/RenderScene.h"
#include "RenderLib/RenderShading.h"
#include "VulkanRenderMesh.h"
#include "VulkanTarget.h"
#include "VulkanVirtual.h"


typedef CArrayTemplatePrimitive<ARGB32>		CArrayParticleColours;
typedef CArrayTemplate<SFloat32Vec2>		CArrayParticleUVs;


//A mesh somewhere: what its draws push, and whether it's mirrored.  A skinned one's skin, and where its palette is in the frame's.
//The frame holds the mesh.
struct SVulkanFrameInstance
{
	CVulkanRenderMesh*	pcMesh;
	SVulkanDraw			sDraw;
	VkDescriptorSet		hSkin;
	uint32				uiPaletteOffset;
	bool				bMirrored;
	bool				bUnlit;  //Particles, and every mesh of an unlit view: every submesh drawn unlit, as an unlit material's is.
	bool				bEdges;  //Its edges are drawn, in uiEdgeColour (0xAARRGGBB),
	bool				bEdgesOnly;  //and its triangles aren't.
	uint32				uiEdgeColour;
};


typedef CArrayTemplate<SVulkanFrameInstance>	CArrayVulkanFrameInstance;
typedef CHashSetTemplate<CVulkanRenderMesh*>	CHashSetVulkanRenderMesh;
typedef CArrayTemplatePrimitive<OIndex>			CArrayVulkanOIndex;


#define VULKAN_FRAME_VIRTUAL_SLOTS		32  //As CRasterFrame's.
#define VULKAN_FRAME_PAGES_A_FRAME		16


//A frame of a scene as the Vulkan renderer draws it, made by Extract from a CRenderScene whose renderer is a CVulkanRenderer,
//after Extract updates the render scene, and drawn offscreen by Draw into pixels (0xAARRGGBB, a row of the width after another),
//or into a target on the renderer's device (CVulkanTarget: a window's canvas), the area of the frame the target holds copied
//into it on the device.
//
//Each rigid mesh of each instance is placed by its connection's world matrix, and its normals are turned by that matrix's inverse
//transpose.  A skinned mesh is posed in the vertex shader by its palette: each matrix its inverse matrix times the world matrix of
//the instance mesh's connection for it.  It isn't drawn if a connection is missing, which binding it logged, or if a matrix
//mirrors, which is an error logged the first time this frame finds it for that instance mesh.
//
//The camera is the scene camera, looking along its connection's -z with y up, its field of view across the target's width, as
//CRasterFrame's is.  With no camera, or a camera that isn't placed, nothing is drawn.
//
//The lights are the scene's, as CRasterFrame has them, in the scene's units: ambient lights add up, a directional light is
//towards its connection's +z, and omni and spot lights are point lights, a spot's cone not being used yet.  A light's amount is
//its strength of the most a shade can be.  A scene with no lights has the light the rasteriser has always had.
//
//A scene with a virtual texture laid out (CScene::mpVirtualTexture, SupportLib's unwrapping.md) is drawn from a page cache
//the frame keeps (CVulkanVirtual, miVirtualSlots pages a side, VULKAN_FRAME_VIRTUAL_SLOTS unless SetVirtualCache says: 4,096
//texels), as CRasterFrame draws it: the cache starts with the last level's page, the fragment shader marks the pages it
//wants as it draws, and after each frame those the cache hasn't are loaded, the coarsest first, at most miPagesAFrame of them
//(GetPage: read from the database if stored, else baked), each let go once its blocks are copied.  The frame waits for them:
//baking in the background is D6's.
//
//Each set of particles is a mesh of squares facing the eye (MakeParticleQuads), made the first time the set is drawn and kept:
//later frames only move its corners (MakeParticleCorners, CVulkanRenderMesh::MoveCorners), as the eye turns, and write their
//colours and UVs (MakeParticleLooks, CVulkanRenderMesh::RecolourCorners), so particles that age are seen as they change.  It's
//made again if the set, its material or its number of particles changes.
//
//The lines it's given (SetLines, NULL for none) are drawn after the scene as ribbons facing the eye (CRenderLines), those on top
//once the depth is cleared.  A set's ribbons are a mesh kept as particles' are, with room for more than it has, so it's only
//made again when it has too many.
//
//SetShading says how it draws its meshes: with no lights, as wireframes, or with their edges (SRenderShading).  Particles and lines
//are drawn the same in each.
class CVulkanFrame : public CObject
{
CONSTRUCTABLE(CVulkanFrame);
DESTRUCTABLE(CVulkanFrame);
protected:
	Ptr<CRenderScene>			mpRenderScene;
	Ptr<CCamera>				mpCamera;
	CArrayVulkanFrameInstance	masInstances;
	CArray<CVulkanRenderMesh>	mapMeshes;
	CHashSetVulkanRenderMesh	mcHeld;				//Those of them that are the scene's, each held once however many instances it has: a Ptr for each of ten thousand took most of a frame.
	SVulkanFrameData			msData;
	CArrayFloat4x4				masPalette;			//The skinned mesh being posed's matrices.
	CArrayVulkanOIndex			maoiMirrorReported;	//The instance meshes a bone mirroring has been logged for.
	Ptr<CMaterial>				mpParticleDisc;		//What particles with no material of their own are drawn with, made when first needed.
	CArray<CVulkanRenderMesh>	mapParticleMeshes;	//Each set of the scene's particles' mesh, in its order, kept between frames (NULL for none).
	CArray<CSceneParticles>		mapParticleSets;	//The set each was made from.
	CArray<CMaterial>			mapParticleMaterials;	//And the material.
	CArrayFloat32Vec3			masParticleCorners;	//A set's corners this frame,
	CArrayParticleColours		mauiParticleColours;	//their colours
	CArrayParticleUVs			masParticleUVs;		//and UVs.
	Ptr<CVulkanVirtual>			mpVirtual;			//The scene's virtual texture's page cache, made when first drawn from.
	bool						mbVirtualDrawn;		//This frame draws from it.
	int32						miVirtualSlots;		//The cache's slots a side (pages).
	int32						miPagesAFrame;		//The most pages loaded after a frame.
	bool						mbVirtualDecoded;	//Pages are copied in decoded even where the device samples BC7.
	size						muiPagesLoaded;		//Since Init.
	CBC7Encoder*				mpcEncoder;			//For pages baked: made when first needed.
	Ptr<CArrayRenderLines>		mpLines;			//What it draws over the scene, whoever draws it's.
	CArray<CVulkanRenderMesh>	mapLineMeshes;		//Each of those's ribbons, kept between frames (NULL for none).
	CArrayVulkanFrameInstance	masTop;				//The ones on top, drawn after everything else.
	SRenderShading				msShading;

public:
	void	Init(Ptr<CRenderScene> pRenderScene, Ptr<CCamera> pCamera);
	void	Class(void) override;
	void	Free(void) override;

	bool	Extract(int32 iWidth, int32 iHeight);
	bool	Draw(uint32* puiPixels, int32 iWidth, int32 iHeight, uint32 uiBackground);
	bool	Draw(CVulkanTarget* pcTarget, int32 iWidth, int32 iHeight, int32 iX, int32 iY, uint32 uiBackground);
	void	SetVirtualCache(int32 iSlots, int32 iPagesAFrame, bool bDecoded = false);
	void	SetLines(Ptr<CArrayRenderLines> pLines);
	void	SetShading(SRenderShading* psShading);

	Ptr<CVulkanVirtual>	GetVirtual(void) const;  //NULL until a scene with a virtual texture is drawn.
	size				NumPagesLoaded(void) const;

	size				NumInstances(void) const;
	Ptr<CRenderScene>	GetRenderScene(void) const;

protected:
	bool	BeginDraw(int32 iWidth, int32 iHeight, uint32 uiBackground);
	bool	EndDraw(bool bDrawn);
	void	ExtractInstances(void);
	void	Hold(Ptr<CVulkanRenderMesh>& pRenderMesh);
	void	ExtractParticles(int32 iWidth);
	void	ExtractLines(int32 iWidth, int32 iHeight);
	Ptr<CVulkanRenderMesh>	GetLineMesh(size uiSet, size uiNumRibbons);
	Ptr<CVulkanRenderMesh>	GetParticleMesh(size uiSet, CSceneParticles* pcParticles, Ptr<CMaterial> pMaterial, SFloat32Vec3* psRight, SFloat32Vec3* psUp, SFloat32Vec3* psEye, SFloat32Vec3* psForward, float32 fMinPerDepth);
	bool	ExtractSkinned(CInstance* pcInstance, CInstanceMesh* pcInstanceMesh, CVulkanRenderMesh* pcMesh, SVulkanFrameInstance* psInstance);
	bool	IsMirrorReported(OIndex oiInstanceMesh);
	bool	ExtractCamera(int32 iWidth, int32 iHeight);
	void	ExtractLights(void);
	void	DrawSubmeshes(CArrayVulkanFrameInstance* pasInstances, CVulkanRenderer* pcRenderer, EVulkanBlend eBlend, bool bFarFirst);
	void	SortFarFirst(CArrayInt* paiOrder);
	void	DrawEdges(CVulkanRenderer* pcRenderer);
	bool	PrepareVirtual(void);
	void	LoadPage(CVirtualTexture* pcTexture, int32 iLevel, int32 iX, int32 iY);
	void	LoadWanted(void);
};


#endif // __VULKAN_FRAME_H__

