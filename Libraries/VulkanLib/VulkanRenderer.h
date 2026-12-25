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
#ifndef __VULKAN_RENDERER_H__
#define __VULKAN_RENDERER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "BaseLib/IndexedGeneral.h"
#include "StandardLib/ArrayWeakObject.h"
#include "RenderLib/Renderer.h"
#include "StandardLib/Pointer.h"
#include "VulkanDevice.h"
#include "VulkanStaging.h"
#include "VulkanSubmitter.h"
#include "VulkanTarget.h"


class CMaterialImage;
class CVulkanTexture;
class CVulkanVirtual;


#define VULKAN_COLOUR_FORMAT			VK_FORMAT_B8G8R8A8_UNORM  //A pixel is a uint32 0xAARRGGBB, as CRasterTarget's are.
#define VULKAN_DEPTH_FORMAT				VK_FORMAT_D32_SFLOAT
#define VULKAN_MAX_DIRECTIONAL_LIGHTS	8  //As the shaders have.
#define VULKAN_MAX_POINT_LIGHTS			64
#define VULKAN_MAX_TEXTURES				1024
#define VULKAN_MAX_SKINS				1024
#define VULKAN_PALETTE_BYTES			(4 * 1024 * 1024)  //Each frame's skinned instances' matrices, 64 bytes each.
#define VULKAN_MAX_FRAME_SETS			16  //Sets of the frame's uniforms: one for each virtual texture a frame in flight draws from.
#define VULKAN_RENDERER_STAGING_BYTES	(1024 * 1024)  //A chunk of what frames copy onto the device.


//An image the shaders sample, and the descriptor set that gives it them.
struct SVulkanTexture
{
	SVulkanImage	sImage;
	VkDescriptorSet	hSet;
};


//What the shaders are given for a frame, laid out as they have it (std140).  See Shaders/Mesh.vert.
struct SVulkanFrameData
{
	float32	afViewProjection[16];
	float32	afAmbient[4];								//The ambient amount of red, green and blue.
	float32	afLights[4];								//What's added to an edge's clip z (UseEdges), and how many lights far away and points there are.
	float32	aafDirectional[VULKAN_MAX_DIRECTIONAL_LIGHTS][8];	//Towards each, then its amount of red, green and blue.
	float32	aafPoint[VULKAN_MAX_POINT_LIGHTS][16];		//Where each is and its brightest amount; where it starts to fall off, its reach, decay and a spot's inner cosine; its amount of red, green and blue and a spot's outer cosine; a spot's axis and 1 if it's a spot.
};


//A set of the frame's uniforms (set 0): the virtual texture's images and buffers it was written with, and the mark of the last
//frame drawn with it.  It's written again only once that's done.
struct SVulkanFrameSet
{
	VkDescriptorSet	hSet;
	SVulkanMark		sMark;
	VkImageView		ahViews[2];
	VkBuffer		ahBuffers[2];
};


typedef CArrayTemplate<SVulkanFrameSet>	CArrayVulkanFrameSets;


//How a pipeline draws over what's behind: solid, writing its depth; blended by alpha; or added to it.  The last two don't write
//their depth.
enum EVulkanBlend
{
	VB_Opaque,
	VB_Alpha,
	VB_Additive,
};


//What the shaders are given for each draw, as push constants.  A skinned mesh's draw has a 1 in aafNormal[0][3], and its world and
//normal matrices aren't used: its palette puts it in the world.  An unlit one's (particles', or an unlit material's submesh) has a 1 in aafNormal[1][3].  A
//bumped submesh's (CVulkanRenderMesh) has 1 (REB_FarLights) or 2 (REB_AllLights) in aafNormal[2][3]: its pixels are lit by
//its bump's normals, -1 or -2 if they're in tangent space (SVulkanSubmesh::bTangentBump).  A submesh drawn from the virtual texture has a 1 in afWorld[3], the world matrix's x.w, which an affine
//matrix has 0 in, so it needs no room of its own (the push constants are 128 bytes, the least a device must have): the
//vertex shader puts the 0 back before it uses the matrix.  A two sided submesh has a 1 in afWorld[7], the same way.
struct SVulkanDraw
{
	float32	afWorld[16];
	float32	aafNormal[3][4];
	float32	afColour[4];
};


//What everything a Vulkan device draws for a scene shares: the pipelines, the frame's uniforms, and the target it draws into,
//which is offscreen and read back when a frame ends.  It draws on a CVulkanDevice, given (shared with a window's canvases) or
//its own, which has version 1.3, which dynamic rendering and a dynamic front face and cull mode need, and is ready (IsReady) if the device is:
//a program can go on without one.
//
//A frame is recorded (BeginRecording) into a target's command buffer (SVulkanTarget, a window's canvas on the same device), which
//sends it later with what else the window drew, without waiting (Vulkan.txt Q18); or into its own submitter's, to be read back.
//Then BeginFrame, the meshes' draws and EndFrame, which copies an area of the frame into the target, or waits for the GPU and
//gives the pixels; then EndRecording.  So frames drawn into targets are in flight: what the CPU writes for a frame (its
//uniforms, palettes, particles' corners, the virtual texture's page table and pages) is staged (CVulkanStaging) and copied onto
//the device in the frame's commands before it's drawn, so the frames before it still being drawn keep theirs; and what a frame
//still being drawn may use (a mesh's buffers, a texture, the images drawn into) is destroyed once its mark is done
//(CVulkanDevice::DestroyBufferAfter).  A copy outside a frame (BeginTransfer) is submitted and waited for.  Every buffer is in
//memory the CPU sees and the GPU reads, which is simple and fast enough for now.
//
//A scene's virtual texture (CVulkanVirtual) is given the shaders by UseVirtual before a frame begins: its page cache's two
//images, sampled smoothly and never repeating, its page table and the bitmap of the pages wanted, which the frame's uniforms'
//set has too (written again only once no frame in flight uses it, SVulkanFrameSet).  With none, that set has the white texture
//and a page table of no pages, which nothing reads.  The fragment
//shader marks the pages it wants (atomicOr into a storage buffer), so a device is chosen only if its fragment shaders can
//write storage buffers (fragmentStoresAndAtomics, which desktop devices all have); HasBC7 is whether it samples BC7 images,
//which pages are kept as.
//
//A skinned mesh has its skin in storage buffers (AllocateSkin), and each frame its instances' palettes are added to the frame's
//(AddPalette), which a draw finds by its offset (UseSkin).  A rigid mesh's draw uses a skin with nothing in it.
//
//GetTexture gives the texture of a material image (CVulkanTexture), made the first time it's asked for, as many meshes share an
//image.  The meshes drawn with it hold it and the renderer only finds it (weakly), so it's freed with the last of them.  It has
//every mip level (CTextureLevels: the image's own where it has them, halved where it hasn't), sampled trilinearly.  An image it
//can't make one of, or no image, is drawn white.  At most VULKAN_MAX_TEXTURES are held at once.
class CVulkanRenderer : public CRenderer
{
CONSTRUCTABLE(CVulkanRenderer);
DESTRUCTABLE(CVulkanRenderer);
friend class CVulkanTexture;
friend class CVulkanVirtual;
protected:
	Ptr<CVulkanDevice>					mpDevice;
	CVulkanFunctions					mcVulkan;			//The process's instance's functions (copied, not its library) and its device's.
	VkInstance							mhInstance;			//gcVulkanInstance's.
	VkPhysicalDevice					mhPhysicalDevice;
	VkPhysicalDeviceMemoryProperties	msMemory;
	VkDevice							mhDevice;
	VkQueue								mhQueue;
	uint32								muiQueueFamily;
	CVulkanSubmitter					mcSubmitter;		//Its own: frames read back, and copies outside a frame.
	CVulkanStaging						mcStaging;
	VkCommandBuffer						mhCommands;			//Recorded into while mbRecording: the submitter's, or a target's.
	SVulkanMark							msRecording;		//Of the submit what's recorded goes in.
	SVulkanMark							msLastMark;			//Of the last frame recorded into a target's commands.
	bool								mbRecording;
	bool								mbOwnCommands;		//mhCommands is the submitter's.
	bool								mbCopying;			//Buffers copied into, not yet made seen by what reads them (EndCopies).
	VkDescriptorSetLayout				mhSetLayout;
	VkDescriptorPool					mhDescriptorPool;
	CArrayVulkanFrameSets				masFrameSets;
	size								muiFrameSet;		//The one the frame binds.
	CVulkanVirtual*						mpcVirtual;			//The frame's, or NULL.
	VkDescriptorSetLayout				mhTextureLayout;
	VkDescriptorPool					mhTexturePool;
	VkSampler							mhSampler;
	SVulkanTexture						msWhite;
	VkSampler							mhVirtualSampler;
	SVulkanBuffer						msNoVirtual;		//The page table and wanted bitmap with no virtual texture.
	bool								mbBC7;				//BC7 images can be sampled, smoothly.
	CArrayWeakObject					maTextures;  //CVulkanTextures, found by their images; the meshes drawn with them hold them.
	VkDescriptorSetLayout				mhSkinLayout;
	VkDescriptorPool					mhSkinPool;
	SVulkanBuffer						msPalette;
	uint32								muiPaletteUsed;
	uint32								muiPaletteAlignment;
	SVulkanBuffer						msNoSkin;
	VkDescriptorSet						mhNoSkin;
	VkPipelineLayout					mhPipelineLayout;
	VkPipeline							mhOpaquePipeline;
	VkPipeline							mhTransparentPipeline;
	VkPipeline							mhAdditivePipeline;
	VkPipeline							mhEdgePipeline;		//Lines: a mesh's edges.
	SVulkanBuffer						msFrameData;
	SVulkanImage						msColour;
	SVulkanImage						msDepth;
	SVulkanBuffer						msReadback;
	int32								miWidth;			//The target's,
	int32								miHeight;
	int32								miFrameWidth;		//and the frame's, in its top left corner.
	int32								miFrameHeight;
	size								muiTargetsMade;		//Since Init.
	CChars								mszDeviceName;
	bool								mbReady;

public:
	void					Init(void);
	void					Init(Ptr<CVulkanDevice> pDevice);
	void					Class(void) override;
	void					Free(void) override;

	bool					IsReady(void) const;
	const char*				GetDeviceName(void) const;
	const CVulkanFunctions*	GetFunctions(void) const;
	VkDevice				GetDevice(void) const;
	Ptr<CVulkanDevice>		GetVulkanDevice(void);

	bool					CreateBuffer(SVulkanBuffer* psBuffer, VkDeviceSize uiSize, VkBufferUsageFlags uiUsage);
	void					DestroyBuffer(SVulkanBuffer* psBuffer);
	Ptr<CVulkanTexture>		GetTexture(CMaterialImage* pcImage);  //NULL for none: the mesh is drawn with GetWhite.
	VkDescriptorSet			GetWhite(void) const;
	bool					HasBC7(void) const;
	void					UseVirtual(CVulkanVirtual* pcVirtual);  //Before BeginFrame; NULL for none.
	size					NumTextures(void);  //Those some mesh still holds.
	size					NumTargetsMade(void) const;
	VkDescriptorSet			AllocateSkin(SVulkanBuffer* psVertices, SVulkanBuffer* psWeights);
	void					FreeSkin(VkDescriptorSet hSkin);
	void					ClearPalette(void);
	bool					AddPalette(float32* paf4x4s, uint32 uiNumMatrices, uint32* puiOffset);

	bool					BeginRecording(SVulkanTarget* psTarget);  //NULL to read the frame back.
	bool					EndRecording(void);
	bool					IsRecording(void) const;
	SVulkanMark				GetRecordingMark(void) const;
	bool					BeginTransfer(void);
	bool					EndTransfer(bool bOwn);
	void*					StageCopy(SVulkanBuffer* psDest, VkDeviceSize uiOffset, VkDeviceSize uiBytes);

	bool					BeginFrame(int32 iWidth, int32 iHeight, uint32 uiBackground, SVulkanFrameData* psFrame);
	VkCommandBuffer			GetCommands(void) const;
	void					UseOpaque(void);
	void					UseTransparent(void);
	void					UseAdditive(void);
	void					PushFaces(bool bPush);  //Each triangle drawn from now on is as if farther by as much as its depth changes across a pixel, so that it doesn't hide its edges however steep it's seen.  A frame begins with none.
	void					UseEdges(void);  //What's drawn next is a mesh's edges (CVulkanRenderMesh::BindEdges), a pixel wide, writing depth, in the draw's colour.
	void					ClearDepth(void);  //In a frame: what's drawn next is over everything drawn so far.
	void					UseTexture(VkDescriptorSet hTexture);
	void					UseBump(VkDescriptorSet hBump);
	void					UseSkin(VkDescriptorSet hSkin, uint32 uiPaletteOffset);
	void					UseNoSkin(void);
	void					Draw(SVulkanDraw* psDraw, bool bMirrored, bool bTwoSided, uint32 uiFirstIndex, uint32 uiNumIndices);
	bool					EndFrame(uint32* puiPixels);
	bool					EndFrame(SVulkanTarget* psTarget, int32 iX, int32 iY);

protected:
	SVulkanMark				GetUseMark(void) const;
	void*					Stage(VkDeviceSize uiBytes, VkBuffer* phBuffer, VkDeviceSize* puiOffset);
	void					BeginCopies(void);
	void					EndCopies(void);
	bool					SubmitOwn(void);
	bool					ChooseFrameSet(VkImageView* ahViews, VkBuffer* ahBuffers);
	void					ForgetFrameSets(VkBuffer hBuffer, VkImageView hView);
	void					FreeSet(VkDescriptorPool hPool, VkDescriptorSet hSet);
	bool					CreateDescriptors(void);
	bool					CreateTextureDescriptors(void);
	bool					CreateSkinDescriptors(void);
	bool					CreateVirtualDescriptors(void);
	bool					CopyToImages(SVulkanImage** apsImages, uint32 uiNumImages, VkBufferImageCopy** aasCopies, VkBuffer* ahSources, uint32 uiNumCopies, bool bFirst);
	bool					CreateTexture(SVulkanTexture* psTexture, int32 iNumLevels, int32* paiWidths, int32* paiHeights, uint32* puiTexels);
	void					DestroyTexture(SVulkanTexture* psTexture);
	bool					Upload(SVulkanImage* psImage, uint32* puiTexels, int32 iNumLevels, int32* paiWidths, int32* paiHeights);
	bool					CreatePipelines(void);
	VkPipeline				CreatePipeline(VkShaderModule hVertex, VkShaderModule hFragment, EVulkanBlend eBlend, bool bEdges = false);
	VkShaderModule			CreateShader(const uint32* puiCode, size uiSize);
	bool					CreateTarget(int32 iWidth, int32 iHeight);
	void					DestroyTarget(void);
	bool					CreateImage(SVulkanImage* psImage, int32 iWidth, int32 iHeight, VkFormat eFormat, VkImageUsageFlags uiUsage, VkImageAspectFlags uiAspect, uint32 uiLevels = 1);
	void					DestroyImage(SVulkanImage* psImage);
	bool					AllocateMemory(VkDeviceMemory* phMemory, VkMemoryRequirements* psRequirements, VkMemoryPropertyFlags uiProperties);
	void					Barrier(VkImage hImage, VkImageAspectFlags uiAspect, VkImageLayout eFrom, VkImageLayout eTo, VkAccessFlags uiFromAccess, VkAccessFlags uiToAccess, VkPipelineStageFlags uiFromStage, VkPipelineStageFlags uiToStage, uint32 uiLevels = 1);
};


#endif // __VULKAN_RENDERER_H__

