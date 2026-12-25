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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/MaterialImage.h"
#include "RenderLib/TextureLevels.h"
#include "VulkanShaders.h"
#include "VulkanRenderer.h"
#include "VulkanTexture.h"
#include "VulkanVirtual.h"


#define VULKAN_TEXTURE_FORMAT		VK_FORMAT_B8G8R8A8_UNORM  //A texel is a uint32 0xAARRGGBB, as GetImageTexels makes them.


//////////////////////////////////////////////////////////////////////////
//
// Makes everything it can, and is ready if it all was.  Whatever it made is
// destroyed when it's freed, as Free looks at what isn't null.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Init(void)
{
	Init(OTMalloc<CVulkanDevice>());
}


//////////////////////////////////////////////////////////////////////////
//
// On pDevice, which a window's canvases may share.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Init(Ptr<CVulkanDevice> pDevice)
{
	PreInit();

	CRenderer::Init(REB_AllLights);
	mcVulkan.Init();
	mhInstance = VK_NULL_HANDLE;
	mhPhysicalDevice = VK_NULL_HANDLE;
	memset(&msMemory, 0, sizeof(msMemory));
	mhDevice = VK_NULL_HANDLE;
	mhQueue = VK_NULL_HANDLE;
	muiQueueFamily = 0;
	mcSubmitter.Init(NULL);
	mhCommands = VK_NULL_HANDLE;
	ClearVulkanMark(&msRecording);
	ClearVulkanMark(&msLastMark);
	mbRecording = false;
	mbOwnCommands = false;
	mbCopying = false;
	mhSetLayout = VK_NULL_HANDLE;
	mhDescriptorPool = VK_NULL_HANDLE;
	masFrameSets.Init();
	muiFrameSet = 0;
	mpcVirtual = NULL;
	mhTextureLayout = VK_NULL_HANDLE;
	mhTexturePool = VK_NULL_HANDLE;
	mhSampler = VK_NULL_HANDLE;
	memset(&msWhite, 0, sizeof(msWhite));
	mhVirtualSampler = VK_NULL_HANDLE;
	ClearVulkanBuffer(&msNoVirtual);
	mbBC7 = false;
	maTextures.Init();
	mhSkinLayout = VK_NULL_HANDLE;
	mhSkinPool = VK_NULL_HANDLE;
	ClearVulkanBuffer(&msPalette);
	muiPaletteUsed = 0;
	muiPaletteAlignment = 256;
	ClearVulkanBuffer(&msNoSkin);
	mhNoSkin = VK_NULL_HANDLE;
	mhPipelineLayout = VK_NULL_HANDLE;
	mhOpaquePipeline = VK_NULL_HANDLE;
	mhTransparentPipeline = VK_NULL_HANDLE;
	mhAdditivePipeline = VK_NULL_HANDLE;
	mhEdgePipeline = VK_NULL_HANDLE;
	ClearVulkanBuffer(&msFrameData);
	ClearVulkanImage(&msColour);
	ClearVulkanImage(&msDepth);
	ClearVulkanBuffer(&msReadback);
	miWidth = 0;
	miHeight = 0;
	miFrameWidth = 0;
	miFrameHeight = 0;
	muiTargetsMade = 0;
	mszDeviceName.Init();

	mpDevice = pDevice;
	mcStaging.Init(&mpDevice, VULKAN_RENDERER_STAGING_BYTES);
	mbReady = false;
	if (mpDevice->IsReady())
	{
		mcVulkan.CopyFunctions(mpDevice->GetFunctions());
		mhInstance = mpDevice->GetInstance();
		mhPhysicalDevice = mpDevice->GetPhysicalDevice();
		msMemory = *mpDevice->GetMemory();
		mhDevice = mpDevice->GetDevice();
		mhQueue = mpDevice->GetQueue();
		muiQueueFamily = mpDevice->GetQueueFamily();
		muiPaletteAlignment = mpDevice->GetStorageAlignment();
		mbBC7 = mpDevice->HasBC7();
		mszDeviceName.Append(mpDevice->GetDeviceName());
		mbReady = mcVulkan.LoadDevice(mhDevice);
	}
	mbReady = mbReady && mcSubmitter.Init(&mpDevice) && CreateDescriptors() && CreateTextureDescriptors() && CreateVirtualDescriptors() && CreateSkinDescriptors() && CreatePipelines();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Class(void)
{
	CRenderer::Class();
	Nes(M_Pointer(mpDevice));  //The device is freed after the renderer, which destroys what it made on it.
	U_Data(CVulkanFunctions, mcVulkan);
	U_Pointer(mhInstance);
	U_Pointer(mhPhysicalDevice);
	U_Pointer(mhDevice);
	U_String(mszDeviceName);
	U_Bool(mbReady);
	M_Embedded(maTextures);
	U_Unknown(CVulkanSubmitter, mcSubmitter);
	U_Unknown(CVulkanStaging, mcStaging);
	U_Unknown(CArrayVulkanFrameSets, masFrameSets);
	U_Pointer(mpcVirtual);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for what it submitted and the last frame it drew into a target,
// then destroys what it made: what waited for their marks has gone.  The
// device is destroyed after it, by whatever else holds it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Free(void)
{
	if (mbRecording && !mbOwnCommands)
	{
		gcLogger.Error2(__METHOD__, " Freed while a frame is recorded into a target.", NULL);
	}
	mbRecording = false;
	mhCommands = VK_NULL_HANDLE;
	mcSubmitter.Kill();

	//Its textures hold it (Nes), so they've been freed before it.  Its descriptor pools go after its last frame, with the sets
	//waiting to be given back to them: at once, unless that frame was never sent.
	if (mhDevice)
	{
		if (!mpDevice->IsSubmitted(&msLastMark))
		{
			gcLogger.Error2(__METHOD__, " Freed before the window it drew into sent the frame: the device may draw what's destroyed.", NULL);
		}
		else
		{
			mpDevice->Wait(&msLastMark);
		}
		mpDevice->Collect();
		DestroyTarget();
		DestroyBuffer(&msFrameData);
		DestroyTexture(&msWhite);
		DestroyBuffer(&msNoVirtual);
		if (mhVirtualSampler)		mcVulkan.vkDestroySampler(mhDevice, mhVirtualSampler, NULL);
		DestroyBuffer(&msPalette);
		DestroyBuffer(&msNoSkin);
		mcStaging.Kill();
		mpDevice->DestroyPoolAfter(mhSkinPool, &msLastMark);
		if (mhSkinLayout)			mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhSkinLayout, NULL);
		if (mhSampler)				mcVulkan.vkDestroySampler(mhDevice, mhSampler, NULL);
		mpDevice->DestroyPoolAfter(mhTexturePool, &msLastMark);
		if (mhTextureLayout)		mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhTextureLayout, NULL);
		if (mhOpaquePipeline)		mcVulkan.vkDestroyPipeline(mhDevice, mhOpaquePipeline, NULL);
		if (mhTransparentPipeline)	mcVulkan.vkDestroyPipeline(mhDevice, mhTransparentPipeline, NULL);
		if (mhAdditivePipeline)		mcVulkan.vkDestroyPipeline(mhDevice, mhAdditivePipeline, NULL);
		if (mhEdgePipeline)			mcVulkan.vkDestroyPipeline(mhDevice, mhEdgePipeline, NULL);
		if (mhPipelineLayout)		mcVulkan.vkDestroyPipelineLayout(mhDevice, mhPipelineLayout, NULL);
		mpDevice->DestroyPoolAfter(mhDescriptorPool, &msLastMark);
		if (mhSetLayout)			mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhSetLayout, NULL);
	}
	else
	{
		mcStaging.Kill();
	}
	masFrameSets.Kill();
	mszDeviceName.Kill();
	mcVulkan.Kill();
	CRenderer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The layout of the frame's uniforms, with the virtual texture's cache
// images, page table and wanted bitmap, and a pool of sets of them
// (ChooseFrameSet makes them), and the frame data's buffer, which each
// frame's is copied into.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateDescriptors(void)
{
	VkDescriptorSetLayoutBinding	asBindings[5];
	VkDescriptorSetLayoutCreateInfo	sLayout;
	VkDescriptorPoolSize			asPoolSizes[3];
	VkDescriptorPoolCreateInfo		sPool;
	uint32							i;

	memset(asBindings, 0, sizeof(asBindings));
	for (i = 0; i < 5; i++)
	{
		asBindings[i].binding = i;
		asBindings[i].descriptorCount = 1;
		asBindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	}
	asBindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	asBindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
	asBindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	asBindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	asBindings[3].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	asBindings[4].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	memset(&sLayout, 0, sizeof(sLayout));
	sLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	sLayout.bindingCount = 5;
	sLayout.pBindings = asBindings;
	if (mcVulkan.vkCreateDescriptorSetLayout(mhDevice, &sLayout, NULL, &mhSetLayout) < 0)
	{
		return false;
	}

	asPoolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	asPoolSizes[0].descriptorCount = VULKAN_MAX_FRAME_SETS;
	asPoolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	asPoolSizes[1].descriptorCount = 2 * VULKAN_MAX_FRAME_SETS;
	asPoolSizes[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	asPoolSizes[2].descriptorCount = 2 * VULKAN_MAX_FRAME_SETS;
	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	sPool.maxSets = VULKAN_MAX_FRAME_SETS;
	sPool.poolSizeCount = 3;
	sPool.pPoolSizes = asPoolSizes;
	if (mcVulkan.vkCreateDescriptorPool(mhDevice, &sPool, NULL, &mhDescriptorPool) < 0)
	{
		return false;
	}
	return CreateBuffer(&msFrameData, sizeof(SVulkanFrameData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
}


//////////////////////////////////////////////////////////////////////////
//
// A set for each texture, of the one image the fragment shader samples,
// with a sampler they all share: smooth between texels, and repeating.
// Then the white texture.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateTextureDescriptors(void)
{
	VkDescriptorSetLayoutBinding	sBinding;
	VkDescriptorSetLayoutCreateInfo	sLayout;
	VkDescriptorPoolSize			sPoolSize;
	VkDescriptorPoolCreateInfo		sPool;
	VkSamplerCreateInfo				sSampler;
	uint32							uiWhite;
	int32							iOne;

	memset(&sBinding, 0, sizeof(sBinding));
	sBinding.binding = 0;
	sBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sBinding.descriptorCount = 1;
	sBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	memset(&sLayout, 0, sizeof(sLayout));
	sLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	sLayout.bindingCount = 1;
	sLayout.pBindings = &sBinding;
	if (mcVulkan.vkCreateDescriptorSetLayout(mhDevice, &sLayout, NULL, &mhTextureLayout) < 0)
	{
		return false;
	}

	sPoolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sPoolSize.descriptorCount = VULKAN_MAX_TEXTURES + 1;
	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	sPool.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;  //A texture gives its set back when it's freed.
	sPool.maxSets = VULKAN_MAX_TEXTURES + 1;
	sPool.poolSizeCount = 1;
	sPool.pPoolSizes = &sPoolSize;
	if (mcVulkan.vkCreateDescriptorPool(mhDevice, &sPool, NULL, &mhTexturePool) < 0)
	{
		return false;
	}

	memset(&sSampler, 0, sizeof(sSampler));
	sSampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	sSampler.magFilter = VK_FILTER_LINEAR;
	sSampler.minFilter = VK_FILTER_LINEAR;
	sSampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
	sSampler.maxLod = VK_LOD_CLAMP_NONE;
	sSampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	sSampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	sSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
	if (mcVulkan.vkCreateSampler(mhDevice, &sSampler, NULL, &mhSampler) < 0)
	{
		return false;
	}

	uiWhite = 0xFFFFFFFF;
	iOne = 1;
	return CreateTexture(&msWhite, 1, &iOne, &iOne, &uiWhite);
}


//////////////////////////////////////////////////////////////////////////
//
// The sampler of the virtual texture's cache images: smooth between texels
// (a page's border holds those past its edge), one level and never
// repeating.  Then the page table and wanted bitmap the frame's set has
// with no virtual texture: a header of no pages.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateVirtualDescriptors(void)
{
	VkSamplerCreateInfo	sSampler;

	memset(&sSampler, 0, sizeof(sSampler));
	sSampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
	sSampler.magFilter = VK_FILTER_LINEAR;
	sSampler.minFilter = VK_FILTER_LINEAR;
	sSampler.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
	sSampler.maxLod = 0.0f;
	sSampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	sSampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	sSampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
	if ((mcVulkan.vkCreateSampler(mhDevice, &sSampler, NULL, &mhVirtualSampler) < 0) ||
		!CreateBuffer(&msNoVirtual, sizeof(SVulkanVirtualHeader) + sizeof(int32), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT))
	{
		return false;
	}
	memset(msNoVirtual.pvMapped, 0, sizeof(SVulkanVirtualHeader) + sizeof(int32));
	UseVirtual(NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The virtual texture the frame about to begin draws from, NULL (or one
// not made) for none: the frame's set is one written with its cache
// images, page table and wanted bitmap.  Not while a frame is being drawn.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseVirtual(CVulkanVirtual* pcVirtual)
{
	VkImageView		ahViews[2];
	VkBuffer		ahBuffers[2];
	bool			bVirtual;

	bVirtual = (pcVirtual != NULL) && pcVirtual->IsMade();
	mpcVirtual = bVirtual ? pcVirtual : NULL;
	ahViews[0] = bVirtual ? pcVirtual->GetColours()->hView : msWhite.sImage.hView;
	ahViews[1] = bVirtual ? pcVirtual->GetNormals()->hView : msWhite.sImage.hView;
	ahBuffers[0] = bVirtual ? pcVirtual->GetTable()->hBuffer : msNoVirtual.hBuffer;
	ahBuffers[1] = bVirtual ? pcVirtual->GetWanted()->hBuffer : msNoVirtual.hBuffer;
	if (!ChooseFrameSet(ahViews, ahBuffers))
	{
		muiFrameSet = masFrameSets.NumElements();
		gcLogger.Error2(__METHOD__, " Every set of the frame's uniforms is in use: the frame isn't drawn.", NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The frame's set: one written with these views and buffers, none of
// them destroyed since (ForgetFrameSets; frames in flight can share it, as
// it doesn't change), else one no frame in flight uses written again,
// else a new one.  False if there are
// VULKAN_MAX_FRAME_SETS, all in use.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::ChooseFrameSet(VkImageView* ahViews, VkBuffer* ahBuffers)
{
	SVulkanFrameSet*			psSet;
	VkDescriptorSetAllocateInfo	sAllocate;
	VkDescriptorImageInfo		asImages[2];
	VkDescriptorBufferInfo		asBuffers[3];
	VkWriteDescriptorSet		asWrites[5];
	size						i;

	psSet = NULL;
	for (i = 0; i < masFrameSets.NumElements(); i++)
	{
		psSet = masFrameSets.Get(i);
		if ((psSet->ahBuffers[0] != VK_NULL_HANDLE) && (memcmp(psSet->ahViews, ahViews, sizeof(psSet->ahViews)) == 0) && (memcmp(psSet->ahBuffers, ahBuffers, sizeof(psSet->ahBuffers)) == 0))
		{
			muiFrameSet = i;
			return true;
		}
	}
	for (i = 0; i < masFrameSets.NumElements(); i++)
	{
		psSet = masFrameSets.Get(i);
		if (mpDevice->IsDone(&psSet->sMark))
		{
			break;
		}
	}
	if (i == masFrameSets.NumElements())
	{
		if (i == VULKAN_MAX_FRAME_SETS)
		{
			return false;
		}
		psSet = masFrameSets.Add();
		memset(psSet, 0, sizeof(SVulkanFrameSet));
		memset(&sAllocate, 0, sizeof(sAllocate));
		sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
		sAllocate.descriptorPool = mhDescriptorPool;
		sAllocate.descriptorSetCount = 1;
		sAllocate.pSetLayouts = &mhSetLayout;
		if (mcVulkan.vkAllocateDescriptorSets(mhDevice, &sAllocate, &psSet->hSet) < 0)
		{
			masFrameSets.Pop();
			return false;
		}
	}
	muiFrameSet = i;
	memcpy(psSet->ahViews, ahViews, sizeof(psSet->ahViews));
	memcpy(psSet->ahBuffers, ahBuffers, sizeof(psSet->ahBuffers));
	ClearVulkanMark(&psSet->sMark);

	asBuffers[0].buffer = msFrameData.hBuffer;
	asBuffers[0].offset = 0;
	asBuffers[0].range = sizeof(SVulkanFrameData);
	for (i = 0; i < 2; i++)
	{
		asImages[i].sampler = mhVirtualSampler;
		asImages[i].imageView = ahViews[i];
		asImages[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		asBuffers[i + 1].buffer = ahBuffers[i];
		asBuffers[i + 1].offset = 0;
		asBuffers[i + 1].range = VK_WHOLE_SIZE;
	}
	memset(asWrites, 0, sizeof(asWrites));
	for (i = 0; i < 5; i++)
	{
		asWrites[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		asWrites[i].dstSet = psSet->hSet;
		asWrites[i].dstBinding = (uint32)i;
		asWrites[i].descriptorCount = 1;
		if (i == 0)
		{
			asWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			asWrites[i].pBufferInfo = &asBuffers[0];
		}
		else if (i < 3)
		{
			asWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			asWrites[i].pImageInfo = &asImages[i - 1];
		}
		else
		{
			asWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			asWrites[i].pBufferInfo = &asBuffers[i - 2];
		}
	}
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 5, asWrites, 0, NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Regions of buffers copied into images the shaders sample, the same
// number into each (aasCopies[image][copy], each from ahSources[copy]),
// in the frame's commands, or submitted and waited for outside a frame.
// bFirst for images just made: what's in them is undefined until copied
// into, and with no copies they're only made ready to be sampled.  Not
// while the frame is drawing.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CopyToImages(SVulkanImage** apsImages, uint32 uiNumImages, VkBufferImageCopy** aasCopies, VkBuffer* ahSources, uint32 uiNumCopies, bool bFirst)
{
	VkImageLayout			eFrom;
	VkAccessFlags			uiFromAccess;
	VkPipelineStageFlags	uiFromStage;
	uint32					i;
	uint32					j;
	bool					bOwn;

	bOwn = BeginTransfer();
	if (!mbRecording)
	{
		return false;
	}
	eFrom = bFirst ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	uiFromAccess = bFirst ? 0 : VK_ACCESS_SHADER_READ_BIT;
	uiFromStage = bFirst ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	for (i = 0; i < uiNumImages; i++)
	{
		Barrier(apsImages[i]->hImage, VK_IMAGE_ASPECT_COLOR_BIT, eFrom, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uiFromAccess, VK_ACCESS_TRANSFER_WRITE_BIT, uiFromStage, VK_PIPELINE_STAGE_TRANSFER_BIT);
		for (j = 0; j < uiNumCopies; j++)
		{
			mcVulkan.vkCmdCopyBufferToImage(mhCommands, ahSources[j], apsImages[i]->hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &aasCopies[i][j]);
		}
		Barrier(apsImages[i]->hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
	}
	return EndTransfer(bOwn);
}


//////////////////////////////////////////////////////////////////////////
//
// A set for each skinned mesh, of its skin and the frame's palette, which
// the vertex shader reads.  The palette is found at an offset given with
// each draw.  Then the skin with nothing in it that rigid meshes use.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateSkinDescriptors(void)
{
	VkDescriptorSetLayoutBinding	asBindings[3];
	VkDescriptorSetLayoutCreateInfo	sLayout;
	VkDescriptorPoolSize			asPoolSizes[2];
	VkDescriptorPoolCreateInfo		sPool;
	uint32							i;

	memset(asBindings, 0, sizeof(asBindings));
	for (i = 0; i < 3; i++)
	{
		asBindings[i].binding = i;
		asBindings[i].descriptorType = (i == 2) ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		asBindings[i].descriptorCount = 1;
		asBindings[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
	}
	memset(&sLayout, 0, sizeof(sLayout));
	sLayout.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	sLayout.bindingCount = 3;
	sLayout.pBindings = asBindings;
	if (mcVulkan.vkCreateDescriptorSetLayout(mhDevice, &sLayout, NULL, &mhSkinLayout) < 0)
	{
		return false;
	}

	asPoolSizes[0].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	asPoolSizes[0].descriptorCount = (VULKAN_MAX_SKINS + 1) * 2;
	asPoolSizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
	asPoolSizes[1].descriptorCount = VULKAN_MAX_SKINS + 1;
	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	sPool.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
	sPool.maxSets = VULKAN_MAX_SKINS + 1;
	sPool.poolSizeCount = 2;
	sPool.pPoolSizes = asPoolSizes;
	if ((mcVulkan.vkCreateDescriptorPool(mhDevice, &sPool, NULL, &mhSkinPool) < 0) ||
		!CreateBuffer(&msPalette, VULKAN_PALETTE_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT) ||
		!CreateBuffer(&msNoSkin, sizeof(float32) * 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT))
	{
		return false;
	}
	memset(msNoSkin.pvMapped, 0, sizeof(float32) * 16);
	mhNoSkin = AllocateSkin(&msNoSkin, &msNoSkin);
	return mhNoSkin != VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// The set of a skinned mesh's skin: psVertices has each vertex's first
// weight and count, and psWeights each weight's matrix and amount.  Null
// if no more can be made.  It goes back to the pool with FreeSkin.
//
//////////////////////////////////////////////////////////////////////////
VkDescriptorSet CVulkanRenderer::AllocateSkin(SVulkanBuffer* psVertices, SVulkanBuffer* psWeights)
{
	VkDescriptorSetAllocateInfo	sAllocate;
	VkDescriptorBufferInfo		asBuffers[3];
	VkWriteDescriptorSet		asWrites[3];
	VkDescriptorSet				hSet;
	uint32						i;

	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	sAllocate.descriptorPool = mhSkinPool;
	sAllocate.descriptorSetCount = 1;
	sAllocate.pSetLayouts = &mhSkinLayout;
	hSet = VK_NULL_HANDLE;
	if (mcVulkan.vkAllocateDescriptorSets(mhDevice, &sAllocate, &hSet) < 0)
	{
		return VK_NULL_HANDLE;
	}

	asBuffers[0].buffer = psVertices->hBuffer;
	asBuffers[0].offset = 0;
	asBuffers[0].range = VK_WHOLE_SIZE;
	asBuffers[1].buffer = psWeights->hBuffer;
	asBuffers[1].offset = 0;
	asBuffers[1].range = VK_WHOLE_SIZE;
	asBuffers[2].buffer = msPalette.hBuffer;
	asBuffers[2].offset = 0;
	asBuffers[2].range = VULKAN_PALETTE_BYTES / 4;
	memset(asWrites, 0, sizeof(asWrites));
	for (i = 0; i < 3; i++)
	{
		asWrites[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		asWrites[i].dstSet = hSet;
		asWrites[i].dstBinding = i;
		asWrites[i].descriptorCount = 1;
		asWrites[i].descriptorType = (i == 2) ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		asWrites[i].pBufferInfo = &asBuffers[i];
	}
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 3, asWrites, 0, NULL);
	return hSet;
}


//////////////////////////////////////////////////////////////////////////
//
// Back to the pool once no frame in flight uses it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::FreeSkin(VkDescriptorSet hSkin)
{
	FreeSet(mhSkinPool, hSkin);
}


//////////////////////////////////////////////////////////////////////////
//
// Before a frame's palettes are added.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::ClearPalette(void)
{
	muiPaletteUsed = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Adds an instance's matrices to the frame's palette, and gives the offset
// its draws find them at: copied into the palette's buffer in the frame's
// commands, so only while one is recorded.  False if the palette is full,
// or one instance's is more than a draw can see.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::AddPalette(float32* paf4x4s, uint32 uiNumMatrices, uint32* puiOffset)
{
	uint32	uiSize;
	uint32	uiOffset;
	void*	pvPalette;

	uiSize = uiNumMatrices * sizeof(float32) * 16;
	uiOffset = (muiPaletteUsed + muiPaletteAlignment - 1) / muiPaletteAlignment * muiPaletteAlignment;
	if ((uiSize > VULKAN_PALETTE_BYTES / 4) || (uiOffset + VULKAN_PALETTE_BYTES / 4 > VULKAN_PALETTE_BYTES))
	{
		return false;
	}
	pvPalette = StageCopy(&msPalette, uiOffset, uiSize);
	if (pvPalette == NULL)
	{
		return false;
	}
	memcpy(pvPalette, paf4x4s, uiSize);
	muiPaletteUsed = uiOffset + uiSize;
	*puiOffset = uiOffset;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies the pixels, each level after the last, into an image the
// shaders sample, through staging memory: in the frame's commands, or
// submitted and waited for outside a frame.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::Upload(SVulkanImage* psImage, uint32* puiTexels, int32 iNumLevels, int32* paiWidths, int32* paiHeights)
{
	VkBufferImageCopy	sCopy;
	VkBuffer			hPixels;
	VkDeviceSize		uiStart;
	VkDeviceSize		uiOffset;
	VkDeviceSize		uiBytes;
	void*				pvPixels;
	int32				iLevel;
	bool				bOwn;

	bOwn = BeginTransfer();
	if (!mbRecording)
	{
		return false;
	}
	uiBytes = 0;
	for (iLevel = 0; iLevel < iNumLevels; iLevel++)
	{
		uiBytes += (VkDeviceSize)paiWidths[iLevel] * paiHeights[iLevel] * sizeof(uint32);
	}
	pvPixels = Stage(uiBytes, &hPixels, &uiStart);
	if (pvPixels == NULL)
	{
		EndTransfer(bOwn);
		return false;
	}
	memcpy(pvPixels, puiTexels, (size)uiBytes);

	Barrier(psImage->hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, (uint32)iNumLevels);
	uiOffset = uiStart;
	for (iLevel = 0; iLevel < iNumLevels; iLevel++)
	{
		memset(&sCopy, 0, sizeof(sCopy));
		sCopy.bufferOffset = uiOffset;
		sCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		sCopy.imageSubresource.mipLevel = (uint32)iLevel;
		sCopy.imageSubresource.layerCount = 1;
		sCopy.imageExtent.width = (uint32)paiWidths[iLevel];
		sCopy.imageExtent.height = (uint32)paiHeights[iLevel];
		sCopy.imageExtent.depth = 1;
		mcVulkan.vkCmdCopyBufferToImage(mhCommands, hPixels, psImage->hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &sCopy);
		uiOffset += (VkDeviceSize)paiWidths[iLevel] * paiHeights[iLevel] * sizeof(uint32);
	}
	Barrier(psImage->hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, (uint32)iNumLevels);
	return EndTransfer(bOwn);
}


//////////////////////////////////////////////////////////////////////////
//
// From puiTexels, 0xAARRGGBB with the top row first.
// False, having made nothing, if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateTexture(SVulkanTexture* psTexture, int32 iNumLevels, int32* paiWidths, int32* paiHeights, uint32* puiTexels)
{
	VkDescriptorSetAllocateInfo	sAllocate;
	VkDescriptorImageInfo		sImageInfo;
	VkWriteDescriptorSet		sWrite;
	bool						bResult;

	memset(psTexture, 0, sizeof(SVulkanTexture));
	if (!CreateImage(&psTexture->sImage, paiWidths[0], paiHeights[0], VULKAN_TEXTURE_FORMAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, (uint32)iNumLevels))
	{
		return false;
	}
	bResult = Upload(&psTexture->sImage, puiTexels, iNumLevels, paiWidths, paiHeights);

	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	sAllocate.descriptorPool = mhTexturePool;
	sAllocate.descriptorSetCount = 1;
	sAllocate.pSetLayouts = &mhTextureLayout;
	if (!bResult || (mcVulkan.vkAllocateDescriptorSets(mhDevice, &sAllocate, &psTexture->hSet) < 0))
	{
		DestroyTexture(psTexture);
		return false;
	}

	sImageInfo.sampler = mhSampler;
	sImageInfo.imageView = psTexture->sImage.hView;
	sImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	memset(&sWrite, 0, sizeof(sWrite));
	sWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	sWrite.dstSet = psTexture->hSet;
	sWrite.dstBinding = 0;
	sWrite.descriptorCount = 1;
	sWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sWrite.pImageInfo = &sImageInfo;
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 1, &sWrite, 0, NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its image, and its set back to the pool, once no frame in flight draws
// with it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyTexture(SVulkanTexture* psTexture)
{
	DestroyImage(&psTexture->sImage);
	if (mhTexturePool)
	{
		FreeSet(mhTexturePool, psTexture->hSet);
	}
	psTexture->hSet = VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// White for no image, one that isn't bytes, or one that can't be made.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanTexture> CVulkanRenderer::GetTexture(CMaterialImage* pcImage)
{
	Ptr<CVulkanTexture>	pTexture;
	SVulkanTexture		sTexture;
	CTextureLevels		cLevels;
	OIndex				oiImage;
	size				i;
	bool				bResult;

	if ((pcImage == NULL) || pcImage->mpImage.IsNull() || (pcImage->mpImage->GetWidth() == 0) || (pcImage->mpImage->GetHeight() == 0))
	{
		return pTexture;
	}
	oiImage = pcImage->mpImage->GetIndex();
	maTextures.Compact();
	for (i = 0; i < maTextures.NumElements(); i++)
	{
		pTexture = maTextures.Get(i);
		if (pTexture->GetImageIndex() == oiImage)
		{
			return pTexture;
		}
	}
	pTexture = NULL;
	if (maTextures.NumElements() >= VULKAN_MAX_TEXTURES)
	{
		return pTexture;
	}

	bResult = cLevels.Init(pcImage, true) && CreateTexture(&sTexture, cLevels.NumLevels(), cLevels.maiWidths.GetData(), cLevels.maiHeights.GetData(), cLevels.mauiTexels.GetData());
	cLevels.Kill();
	if (bResult)
	{
		pTexture = OTMalloc<CVulkanTexture>(Ptr<CVulkanRenderer>(this), oiImage, &sTexture);
		maTextures.Add(pTexture);
	}
	return pTexture;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
VkDescriptorSet CVulkanRenderer::GetWhite(void) const
{
	return msWhite.hSet;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVulkanRenderer::NumTextures(void)
{
	maTextures.Compact();
	return maTextures.NumElements();
}


size CVulkanRenderer::NumTargetsMade(void) const { return muiTargetsMade; }


//////////////////////////////////////////////////////////////////////////
//
// The device's (CVulkanDevice).
//
//////////////////////////////////////////////////////////////////////////
VkShaderModule CVulkanRenderer::CreateShader(const uint32* puiCode, size uiSize)
{
	return mpDevice->CreateShader(puiCode, uiSize);
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh's vertices are a position, a normal, a colour, a UV and a
// tangent, each a stream of its own.  Whether back faces are culled, which a
// two sided submesh's aren't, and which way a front face is wound, as a
// mirrored mesh's are wound the other way, are set for each draw.  A
// transparent triangle tests depth and doesn't write it, and blends.
// Alpha isn't written: the target's stays as it was cleared, opaque.
// With bEdges they're lines, and the vertex shader's EDGES is set.
//
//////////////////////////////////////////////////////////////////////////
VkPipeline CVulkanRenderer::CreatePipeline(VkShaderModule hVertex, VkShaderModule hFragment, EVulkanBlend eBlend, bool bEdges)
{
	VkPipelineShaderStageCreateInfo				asStages[2];
	VkVertexInputBindingDescription				asBindings[5];
	VkVertexInputAttributeDescription			asAttributes[5];
	VkPipelineVertexInputStateCreateInfo		sVertexInput;
	VkPipelineInputAssemblyStateCreateInfo		sAssembly;
	VkPipelineViewportStateCreateInfo			sViewport;
	VkPipelineRasterizationStateCreateInfo		sRasterisation;
	VkPipelineMultisampleStateCreateInfo		sMultisample;
	VkPipelineDepthStencilStateCreateInfo		sDepth;
	VkPipelineColorBlendAttachmentState			sBlendAttachment;
	VkPipelineColorBlendStateCreateInfo			sBlend;
	VkDynamicState								aeDynamic[5];
	VkPipelineDynamicStateCreateInfo			sDynamic;
	VkPipelineRenderingCreateInfo				sRendering;
	VkGraphicsPipelineCreateInfo				sCreate;
	VkSpecializationMapEntry					sEdgesEntry;
	VkSpecializationInfo						sEdges;
	VkBool32									uiEdges;
	VkFormat									eColourFormat;
	VkPipeline									hPipeline;
	uint32										i;

	memset(asStages, 0, sizeof(asStages));
	asStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	asStages[0].module = hVertex;
	asStages[0].pName = "main";
	uiEdges = VK_TRUE;
	memset(&sEdgesEntry, 0, sizeof(sEdgesEntry));
	sEdgesEntry.size = sizeof(uiEdges);
	memset(&sEdges, 0, sizeof(sEdges));
	sEdges.mapEntryCount = 1;
	sEdges.pMapEntries = &sEdgesEntry;
	sEdges.dataSize = sizeof(uiEdges);
	sEdges.pData = &uiEdges;
	asStages[0].pSpecializationInfo = bEdges ? &sEdges : NULL;
	asStages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
	asStages[1].module = hFragment;
	asStages[1].pName = "main";

	for (i = 0; i < 5; i++)
	{
		asBindings[i].binding = i;
		asBindings[i].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
		asAttributes[i].location = i;
		asAttributes[i].binding = i;
		asAttributes[i].offset = 0;
	}
	asBindings[0].stride = sizeof(float32) * 3;
	asAttributes[0].format = VK_FORMAT_R32G32B32_SFLOAT;
	asBindings[1].stride = sizeof(float32) * 3;
	asAttributes[1].format = VK_FORMAT_R32G32B32_SFLOAT;
	asBindings[2].stride = sizeof(uint32);
	asAttributes[2].format = VULKAN_COLOUR_FORMAT;
	asBindings[3].stride = sizeof(float32) * 2;
	asAttributes[3].format = VK_FORMAT_R32G32_SFLOAT;
	asBindings[4].stride = sizeof(float32) * 4;
	asAttributes[4].format = VK_FORMAT_R32G32B32A32_SFLOAT;
	memset(&sVertexInput, 0, sizeof(sVertexInput));
	sVertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
	sVertexInput.vertexBindingDescriptionCount = 5;
	sVertexInput.pVertexBindingDescriptions = asBindings;
	sVertexInput.vertexAttributeDescriptionCount = 5;
	sVertexInput.pVertexAttributeDescriptions = asAttributes;

	memset(&sAssembly, 0, sizeof(sAssembly));
	sAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
	sAssembly.topology = bEdges ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	memset(&sViewport, 0, sizeof(sViewport));
	sViewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	sViewport.viewportCount = 1;
	sViewport.scissorCount = 1;

	memset(&sRasterisation, 0, sizeof(sRasterisation));
	sRasterisation.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	sRasterisation.polygonMode = VK_POLYGON_MODE_FILL;
	sRasterisation.cullMode = VK_CULL_MODE_BACK_BIT;  //Set for each draw, as the front face is.
	sRasterisation.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	sRasterisation.lineWidth = 1.0f;
	sRasterisation.depthBiasEnable = bEdges ? VK_FALSE : VK_TRUE;  //By what PushFaces says.

	memset(&sMultisample, 0, sizeof(sMultisample));
	sMultisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
	sMultisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

	memset(&sDepth, 0, sizeof(sDepth));
	sDepth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
	sDepth.depthTestEnable = VK_TRUE;
	sDepth.depthWriteEnable = (eBlend == VB_Opaque) ? VK_TRUE : VK_FALSE;
	sDepth.depthCompareOp = VK_COMPARE_OP_LESS;

	memset(&sBlendAttachment, 0, sizeof(sBlendAttachment));
	sBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;
	if (eBlend == VB_Additive)
	{
		//Added, as CRasteriser adds: the colour whole, whatever its alpha.
		sBlendAttachment.blendEnable = VK_TRUE;
		sBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
		sBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
		sBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
		sBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		sBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		sBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
	}
	else if (eBlend == VB_Alpha)
	{
		sBlendAttachment.blendEnable = VK_TRUE;
		sBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		sBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		sBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
		sBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		sBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		sBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
	}
	memset(&sBlend, 0, sizeof(sBlend));
	sBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
	sBlend.attachmentCount = 1;
	sBlend.pAttachments = &sBlendAttachment;

	aeDynamic[0] = VK_DYNAMIC_STATE_VIEWPORT;
	aeDynamic[1] = VK_DYNAMIC_STATE_SCISSOR;
	aeDynamic[2] = VK_DYNAMIC_STATE_FRONT_FACE;
	aeDynamic[3] = VK_DYNAMIC_STATE_CULL_MODE;
	aeDynamic[4] = VK_DYNAMIC_STATE_DEPTH_BIAS;
	memset(&sDynamic, 0, sizeof(sDynamic));
	sDynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	sDynamic.dynamicStateCount = 5;
	sDynamic.pDynamicStates = aeDynamic;

	eColourFormat = VULKAN_COLOUR_FORMAT;
	memset(&sRendering, 0, sizeof(sRendering));
	sRendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
	sRendering.colorAttachmentCount = 1;
	sRendering.pColorAttachmentFormats = &eColourFormat;
	sRendering.depthAttachmentFormat = VULKAN_DEPTH_FORMAT;

	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
	sCreate.pNext = &sRendering;
	sCreate.stageCount = 2;
	sCreate.pStages = asStages;
	sCreate.pVertexInputState = &sVertexInput;
	sCreate.pInputAssemblyState = &sAssembly;
	sCreate.pViewportState = &sViewport;
	sCreate.pRasterizationState = &sRasterisation;
	sCreate.pMultisampleState = &sMultisample;
	sCreate.pDepthStencilState = &sDepth;
	sCreate.pColorBlendState = &sBlend;
	sCreate.pDynamicState = &sDynamic;
	sCreate.layout = mhPipelineLayout;

	hPipeline = VK_NULL_HANDLE;
	mcVulkan.vkCreateGraphicsPipelines(mhDevice, VK_NULL_HANDLE, 1, &sCreate, NULL, &hPipeline);
	return hPipeline;
}


//////////////////////////////////////////////////////////////////////////
//
// A pipeline for opaque triangles, one for transparent, one for additive
// and one for edges, sharing the shaders, which are only needed while
// they're made.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreatePipelines(void)
{
	VkPushConstantRange			sPushRange;
	VkPipelineLayoutCreateInfo	sLayout;
	VkDescriptorSetLayout		ahSetLayouts[4];
	VkShaderModule				hVertex;
	VkShaderModule				hFragment;

	sPushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
	sPushRange.offset = 0;
	sPushRange.size = sizeof(SVulkanDraw);
	memset(&sLayout, 0, sizeof(sLayout));
	sLayout.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	ahSetLayouts[0] = mhSetLayout;
	ahSetLayouts[1] = mhTextureLayout;
	ahSetLayouts[2] = mhSkinLayout;
	ahSetLayouts[3] = mhTextureLayout;
	sLayout.setLayoutCount = 4;
	sLayout.pSetLayouts = ahSetLayouts;
	sLayout.pushConstantRangeCount = 1;
	sLayout.pPushConstantRanges = &sPushRange;
	if (mcVulkan.vkCreatePipelineLayout(mhDevice, &sLayout, NULL, &mhPipelineLayout) < 0)
	{
		return false;
	}

	hVertex = CreateShader(gauiVulkanMeshVertexShader, sizeof(gauiVulkanMeshVertexShader));
	hFragment = CreateShader(gauiVulkanMeshFragmentShader, sizeof(gauiVulkanMeshFragmentShader));
	if (hVertex && hFragment)
	{
		mhOpaquePipeline = CreatePipeline(hVertex, hFragment, VB_Opaque);
		mhTransparentPipeline = CreatePipeline(hVertex, hFragment, VB_Alpha);
		mhAdditivePipeline = CreatePipeline(hVertex, hFragment, VB_Additive);
		mhEdgePipeline = CreatePipeline(hVertex, hFragment, VB_Opaque, true);
	}
	if (hVertex)
	{
		mcVulkan.vkDestroyShaderModule(mhDevice, hVertex, NULL);
	}
	if (hFragment)
	{
		mcVulkan.vkDestroyShaderModule(mhDevice, hFragment, NULL);
	}
	return (mhOpaquePipeline != VK_NULL_HANDLE) && (mhTransparentPipeline != VK_NULL_HANDLE) && (mhAdditivePipeline != VK_NULL_HANDLE) && (mhEdgePipeline != VK_NULL_HANDLE);
}


//////////////////////////////////////////////////////////////////////////
//
// The device's (CVulkanDevice).
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::AllocateMemory(VkDeviceMemory* phMemory, VkMemoryRequirements* psRequirements, VkMemoryPropertyFlags uiProperties)
{
	return mpDevice->AllocateMemory(phMemory, psRequirements, uiProperties);
}


//////////////////////////////////////////////////////////////////////////
//
// The device's (CVulkanDevice).
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateBuffer(SVulkanBuffer* psBuffer, VkDeviceSize uiSize, VkBufferUsageFlags uiUsage)
{
	return mpDevice->CreateBuffer(psBuffer, uiSize, uiUsage);
}


//////////////////////////////////////////////////////////////////////////
//
// Once no frame in flight uses it (CVulkanDevice::DestroyBufferAfter).
// No frame set is used again for it (ForgetFrameSets).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyBuffer(SVulkanBuffer* psBuffer)
{
	SVulkanMark	sMark;

	ForgetFrameSets(psBuffer->hBuffer, VK_NULL_HANDLE);
	sMark = GetUseMark();
	mpDevice->DestroyBufferAfter(psBuffer, &sMark);
}


//////////////////////////////////////////////////////////////////////////
//
// The device's (CVulkanDevice).
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateImage(SVulkanImage* psImage, int32 iWidth, int32 iHeight, VkFormat eFormat, VkImageUsageFlags uiUsage, VkImageAspectFlags uiAspect, uint32 uiLevels)
{
	return mpDevice->CreateImage(psImage, iWidth, iHeight, eFormat, uiUsage, uiAspect, uiLevels);
}


//////////////////////////////////////////////////////////////////////////
//
// As DestroyBuffer.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyImage(SVulkanImage* psImage)
{
	SVulkanMark	sMark;

	ForgetFrameSets(VK_NULL_HANDLE, psImage->hView);
	sMark = GetUseMark();
	mpDevice->DestroyImageAfter(psImage, &sMark);
}


//////////////////////////////////////////////////////////////////////////
//
// A buffer or image view going: the frame sets naming it are no longer
// found by what they name (ChooseFrameSet), as a buffer or view made
// later may have the same handle; each is written again once its frame
// is done.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::ForgetFrameSets(VkBuffer hBuffer, VkImageView hView)
{
	SVulkanFrameSet*	psSet;
	size				i;
	int					j;
	bool				bNamed;

	for (i = 0; i < masFrameSets.NumElements(); i++)
	{
		psSet = masFrameSets.Get(i);
		bNamed = false;
		for (j = 0; j < 2; j++)
		{
			bNamed |= ((hBuffer != VK_NULL_HANDLE) && (psSet->ahBuffers[j] == hBuffer)) || ((hView != VK_NULL_HANDLE) && (psSet->ahViews[j] == hView));
		}
		if (bNamed)
		{
			memset(psSet->ahViews, 0, sizeof(psSet->ahViews));
			memset(psSet->ahBuffers, 0, sizeof(psSet->ahBuffers));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As DestroyBuffer: a set back to the pool it came from.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::FreeSet(VkDescriptorPool hPool, VkDescriptorSet hSet)
{
	SVulkanMark	sMark;

	sMark = GetUseMark();
	mpDevice->FreeSetAfter(hPool, hSet, &sMark);
}


//////////////////////////////////////////////////////////////////////////
//
// The colour and depth images drawn into, and the buffer the colour is read
// back into: as wide as the widest frame drawn and as high as the highest,
// so that views of several sizes drawn in turn have the one target.  They
// are made again when a frame is larger, and each frame uses a corner.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateTarget(int32 iWidth, int32 iHeight)
{
	iWidth = (iWidth > miWidth) ? iWidth : miWidth;
	iHeight = (iHeight > miHeight) ? iHeight : miHeight;
	DestroyTarget();
	if (!CreateImage(&msColour, iWidth, iHeight, VULKAN_COLOUR_FORMAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT) ||
		!CreateImage(&msDepth, iWidth, iHeight, VULKAN_DEPTH_FORMAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT) ||
		!CreateBuffer(&msReadback, (VkDeviceSize)iWidth * iHeight * sizeof(uint32), VK_BUFFER_USAGE_TRANSFER_DST_BIT))
	{
		DestroyTarget();
		return false;
	}
	miWidth = iWidth;
	miHeight = iHeight;
	muiTargetsMade++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyTarget(void)
{
	DestroyImage(&msColour);
	DestroyImage(&msDepth);
	DestroyBuffer(&msReadback);
	miWidth = 0;
	miHeight = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The device's (CVulkanDevice).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Barrier(VkImage hImage, VkImageAspectFlags uiAspect, VkImageLayout eFrom, VkImageLayout eTo, VkAccessFlags uiFromAccess, VkAccessFlags uiToAccess, VkPipelineStageFlags uiFromStage, VkPipelineStageFlags uiToStage, uint32 uiLevels)
{
	mpDevice->Barrier(mhCommands, hImage, uiAspect, eFrom, eTo, uiFromAccess, uiToAccess, uiFromStage, uiToStage, uiLevels);
}


//////////////////////////////////////////////////////////////////////////
//
// Clears the target to uiBackground, 0xAARRGGBB, starts drawing into it, and
// gives the shaders psFrame, copied into the frame data's buffer.  What was
// copied for the frame is seen by its draws.  While a frame is recorded.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::BeginFrame(int32 iWidth, int32 iHeight, uint32 uiBackground, SVulkanFrameData* psFrame)
{
	void*						pvFrame;
	VkRenderingAttachmentInfo	sColour;
	VkRenderingAttachmentInfo	sDepth;
	VkRenderingInfo				sRendering;
	VkViewport					sViewport;
	VkRect2D					sScissor;

	if (!mbReady || !mbRecording || (iWidth <= 0) || (iHeight <= 0) || (muiFrameSet >= masFrameSets.NumElements()))
	{
		return false;
	}
	if (((iWidth > miWidth) || (iHeight > miHeight)) && !CreateTarget(iWidth, iHeight))
	{
		return false;
	}
	miFrameWidth = iWidth;
	miFrameHeight = iHeight;
	pvFrame = StageCopy(&msFrameData, 0, sizeof(SVulkanFrameData));
	if (pvFrame == NULL)
	{
		return false;
	}
	memcpy(pvFrame, psFrame, sizeof(SVulkanFrameData));
	EndCopies();
	if (!mbOwnCommands)
	{
		//A frame read back is waited for: only a target's frames are in flight.
		masFrameSets.Get(muiFrameSet)->sMark = msRecording;
	}

	//After the frame before, still being drawn, has copied the colour out and finished with the depth.
	Barrier(msColour.hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
	Barrier(msDepth.hImage, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT);

	memset(&sColour, 0, sizeof(sColour));
	sColour.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	sColour.imageView = msColour.hView;
	sColour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
	sColour.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	sColour.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
	sColour.clearValue.color.float32[0] = (float32)((uiBackground >> 16) & 0xFF) / 255.0f;
	sColour.clearValue.color.float32[1] = (float32)((uiBackground >> 8) & 0xFF) / 255.0f;
	sColour.clearValue.color.float32[2] = (float32)(uiBackground & 0xFF) / 255.0f;
	sColour.clearValue.color.float32[3] = 1.0f;
	memset(&sDepth, 0, sizeof(sDepth));
	sDepth.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
	sDepth.imageView = msDepth.hView;
	sDepth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
	sDepth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
	sDepth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
	sDepth.clearValue.depthStencil.depth = 1.0f;

	memset(&sRendering, 0, sizeof(sRendering));
	sRendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
	sRendering.renderArea.extent.width = (uint32)iWidth;
	sRendering.renderArea.extent.height = (uint32)iHeight;
	sRendering.layerCount = 1;
	sRendering.colorAttachmentCount = 1;
	sRendering.pColorAttachments = &sColour;
	sRendering.pDepthAttachment = &sDepth;
	mcVulkan.vkCmdBeginRendering(mhCommands, &sRendering);

	sViewport.x = 0.0f;
	sViewport.y = 0.0f;
	sViewport.width = (float32)iWidth;
	sViewport.height = (float32)iHeight;
	sViewport.minDepth = 0.0f;
	sViewport.maxDepth = 1.0f;
	mcVulkan.vkCmdSetViewport(mhCommands, 0, 1, &sViewport);
	sScissor.offset.x = 0;
	sScissor.offset.y = 0;
	sScissor.extent.width = (uint32)iWidth;
	sScissor.extent.height = (uint32)iHeight;
	mcVulkan.vkCmdSetScissor(mhCommands, 0, 1, &sScissor);
	PushFaces(false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn next is opaque, or transparent.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseOpaque(void)
{
	mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhOpaquePipeline);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &masFrameSets.Get(muiFrameSet)->hSet, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseTransparent(void)
{
	mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhTransparentPipeline);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &masFrameSets.Get(muiFrameSet)->hSet, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseAdditive(void)
{
	mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhAdditivePipeline);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &masFrameSets.Get(muiFrameSet)->hSet, 0, NULL);
}


void CVulkanRenderer::PushFaces(bool bPush) { mcVulkan.vkCmdSetDepthBias(mhCommands, 0.0f, 0.0f, bPush ? 1.0f : 0.0f); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseEdges(void)
{
	mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhEdgePipeline);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &masFrameSets.Get(muiFrameSet)->hSet, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::ClearDepth(void)
{
	VkClearAttachment	sDepth;
	VkClearRect			sRect;

	memset(&sDepth, 0, sizeof(sDepth));
	sDepth.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
	sDepth.clearValue.depthStencil.depth = 1.0f;
	memset(&sRect, 0, sizeof(sRect));
	sRect.rect.extent.width = (uint32)miFrameWidth;
	sRect.rect.extent.height = (uint32)miFrameHeight;
	sRect.layerCount = 1;
	mcVulkan.vkCmdClearAttachments(mhCommands, 1, &sDepth, 1, &sRect);
}


//////////////////////////////////////////////////////////////////////////
//
// What the triangles drawn next are textured with (GetTexture).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseTexture(VkDescriptorSet hTexture)
{
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 1, 1, &hTexture, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What the triangles drawn next are bumped with (GetTexture), or GetWhite
// for none (their draw says whether they're bumped).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseBump(VkDescriptorSet hBump)
{
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 3, 1, &hBump, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// What the skinned mesh drawn next is posed by: its skin, and its
// instance's palette.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseSkin(VkDescriptorSet hSkin, uint32 uiPaletteOffset)
{
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 2, 1, &hSkin, 1, &uiPaletteOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// The rigid mesh drawn next has no skin.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseNoSkin(void)
{
	UseSkin(mhNoSkin, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the bound mesh's triangles.  A triangle that's anticlockwise in
// the scene is anticlockwise as Vulkan sees it, as its winding allows for
// the screen's y being down, and a mirrored one is the other way.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Draw(SVulkanDraw* psDraw, bool bMirrored, bool bTwoSided, uint32 uiFirstIndex, uint32 uiNumIndices)
{
	mcVulkan.vkCmdSetFrontFace(mhCommands, bMirrored ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE);
	mcVulkan.vkCmdSetCullMode(mhCommands, bTwoSided ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT);
	mcVulkan.vkCmdPushConstants(mhCommands, mhPipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SVulkanDraw), psDraw);
	mcVulkan.vkCmdDrawIndexed(mhCommands, uiNumIndices, 1, uiFirstIndex, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The frame's commands, for its meshes to bind their buffers.
//
//////////////////////////////////////////////////////////////////////////
VkCommandBuffer CVulkanRenderer::GetCommands(void) const
{
	return mhCommands;
}


//////////////////////////////////////////////////////////////////////////
//
// Submits the frame, recorded into the renderer's own commands
// (BeginRecording(NULL)), waits for it, and copies its pixels to
// puiPixels, a row of the frame's width after another.  The recording
// ends.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::EndFrame(uint32* puiPixels)
{
	VkBufferImageCopy	sCopy;
	VkMemoryBarrier		sToHost;

	mcVulkan.vkCmdEndRendering(mhCommands);
	if (mpcVirtual)
	{
		mpcVirtual->EndFrame();
	}
	Barrier(msColour.hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

	memset(&sCopy, 0, sizeof(sCopy));
	sCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	sCopy.imageSubresource.layerCount = 1;
	sCopy.imageExtent.width = (uint32)miFrameWidth;
	sCopy.imageExtent.height = (uint32)miFrameHeight;
	sCopy.imageExtent.depth = 1;
	mcVulkan.vkCmdCopyImageToBuffer(mhCommands, msColour.hImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, msReadback.hBuffer, 1, &sCopy);

	memset(&sToHost, 0, sizeof(sToHost));
	sToHost.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
	sToHost.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	sToHost.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
	mcVulkan.vkCmdPipelineBarrier(mhCommands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &sToHost, 0, NULL, 0, NULL);
	if (!mbOwnCommands)
	{
		gcLogger.Error2(__METHOD__, " A frame recorded into a target can't be read back.", NULL);
		return false;
	}
	if (!SubmitOwn())
	{
		return false;
	}
	memcpy(puiPixels, msReadback.pvMapped, (size)miFrameWidth * miFrameHeight * sizeof(uint32));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Ends the frame by copying the area of it at iX, iY the target's size
// (cut to the frame) into the target, which is left where a copy writes
// (psTarget->eLayout says so).  The target is on this renderer's device,
// and the frame is recorded into its commands (BeginRecording), after
// what was drawn on it before: the target submits it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::EndFrame(SVulkanTarget* psTarget, int32 iX, int32 iY)
{
	VkImageCopy		sCopy;
	int32			iWidth;
	int32			iHeight;

	mcVulkan.vkCmdEndRendering(mhCommands);
	if (mpcVirtual)
	{
		mpcVirtual->EndFrame();
	}
	Barrier(msColour.hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
	Barrier(psTarget->hImage, VK_IMAGE_ASPECT_COLOR_BIT, psTarget->eLayout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
	psTarget->eLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;

	iWidth = psTarget->iWidth;
	iHeight = psTarget->iHeight;
	if (iX + iWidth > miFrameWidth)
	{
		iWidth = miFrameWidth - iX;
	}
	if (iY + iHeight > miFrameHeight)
	{
		iHeight = miFrameHeight - iY;
	}
	if ((iX >= 0) && (iY >= 0) && (iWidth > 0) && (iHeight > 0))
	{
		memset(&sCopy, 0, sizeof(sCopy));
		sCopy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		sCopy.srcSubresource.layerCount = 1;
		sCopy.srcOffset.x = iX;
		sCopy.srcOffset.y = iY;
		sCopy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		sCopy.dstSubresource.layerCount = 1;
		sCopy.extent.width = (uint32)iWidth;
		sCopy.extent.height = (uint32)iHeight;
		sCopy.extent.depth = 1;
		mcVulkan.vkCmdCopyImage(mhCommands, msColour.hImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, psTarget->hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &sCopy);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's recorded next goes in psTarget's commands, to be submitted with
// what else was drawn on it, or, with NULL, in the renderer's own, to be
// submitted and waited for (EndFrame(puiPixels) or EndRecording).  A
// renderer's targets are of one window factory's canvases, so on one
// timeline.  False if it can't record.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::BeginRecording(SVulkanTarget* psTarget)
{
	if (mbRecording)
	{
		gcLogger.Error2(__METHOD__, " Already recording.", NULL);
		return false;
	}
	if (psTarget)
	{
		mhCommands = psTarget->hCommands;
		msRecording = psTarget->sMark;
		mbOwnCommands = false;
	}
	else
	{
		mhCommands = mcSubmitter.Begin();
		msRecording = mcSubmitter.GetRecordingMark();
		mbOwnCommands = true;
	}
	if (mhCommands == VK_NULL_HANDLE)
	{
		return false;
	}
	mbRecording = true;
	mbCopying = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Its own commands are submitted and waited for; a target's are left to
// the target to submit.  False if the device couldn't draw.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::EndRecording(void)
{
	if (!mbRecording)
	{
		return true;
	}
	if (mbOwnCommands)
	{
		return SubmitOwn();
	}
	EndCopies();
	msLastMark = msRecording;
	mbRecording = false;
	mhCommands = VK_NULL_HANDLE;
	mpcVirtual = NULL;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Submits its own commands and waits for them.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::SubmitOwn(void)
{
	bool	bResult;

	EndCopies();
	bResult = mcSubmitter.Submit() && mcSubmitter.Wait();
	mbRecording = false;
	mbOwnCommands = false;
	mhCommands = VK_NULL_HANDLE;
	mpcVirtual = NULL;
	mcStaging.Collect();
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " The device couldn't draw the scene.", NULL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// For a copy onto the device: in the frame's commands if one is recorded,
// else in its own (true), which EndTransfer submits and waits for.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::BeginTransfer(void)
{
	if (mbRecording)
	{
		return false;
	}
	return BeginRecording(NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// bOwn as BeginTransfer gave.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::EndTransfer(bool bOwn)
{
	if (bOwn)
	{
		return EndRecording();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The mark of the submit what's recorded goes in.
//
//////////////////////////////////////////////////////////////////////////
SVulkanMark CVulkanRenderer::GetRecordingMark(void) const
{
	return msRecording;
}


//////////////////////////////////////////////////////////////////////////
//
// Once this is done, nothing drawn so far uses what's destroyed: what's
// recorded, or the last frame drawn into a target (its own submits are
// waited for).
//
//////////////////////////////////////////////////////////////////////////
SVulkanMark CVulkanRenderer::GetUseMark(void) const
{
	return mbRecording ? msRecording : msLastMark;
}


//////////////////////////////////////////////////////////////////////////
//
// Room for uiBytes the commands being recorded copy from.
//
//////////////////////////////////////////////////////////////////////////
void* CVulkanRenderer::Stage(VkDeviceSize uiBytes, VkBuffer* phBuffer, VkDeviceSize* puiOffset)
{
	return mcStaging.Stage(uiBytes, &msRecording, phBuffer, puiOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// Where to write uiBytes copied into psDest at uiOffset in the commands
// being recorded, after what read it before and before what reads it next
// (EndCopies).  NULL if nothing's recorded or there's no memory.  Not
// while the frame is drawing.
//
//////////////////////////////////////////////////////////////////////////
void* CVulkanRenderer::StageCopy(SVulkanBuffer* psDest, VkDeviceSize uiOffset, VkDeviceSize uiBytes)
{
	VkBufferCopy	sCopy;
	VkBuffer		hSource;
	VkDeviceSize	uiSource;
	void*			pvSource;

	if (!mbRecording)
	{
		return NULL;
	}
	pvSource = Stage(uiBytes, &hSource, &uiSource);
	if (pvSource == NULL)
	{
		return NULL;
	}
	BeginCopies();
	sCopy.srcOffset = uiSource;
	sCopy.dstOffset = uiOffset;
	sCopy.size = uiBytes;
	mcVulkan.vkCmdCopyBuffer(mhCommands, hSource, psDest->hBuffer, 1, &sCopy);
	return pvSource;
}


//////////////////////////////////////////////////////////////////////////
//
// A copy into a buffer waits for what read it before (the frames before)
// and the copies before it, the last of a batch's copies into the same
// bytes (a page table flushed twice) being the one that's left.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::BeginCopies(void)
{
	VkMemoryBarrier	sBarrier;

	memset(&sBarrier, 0, sizeof(sBarrier));
	sBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
	sBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	sBarrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	if (mbCopying)
	{
		mcVulkan.vkCmdPipelineBarrier(mhCommands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &sBarrier, 0, NULL, 0, NULL);
		return;
	}
	mcVulkan.vkCmdPipelineBarrier(mhCommands, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
								  VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 1, &sBarrier, 0, NULL, 0, NULL);
	mbCopying = true;
}


//////////////////////////////////////////////////////////////////////////
//
// What was copied into buffers is seen by the draws after.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::EndCopies(void)
{
	VkMemoryBarrier	sBarrier;

	if (!mbCopying)
	{
		return;
	}
	memset(&sBarrier, 0, sizeof(sBarrier));
	sBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
	sBarrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
	sBarrier.dstAccessMask = VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_INDEX_READ_BIT | VK_ACCESS_UNIFORM_READ_BIT | VK_ACCESS_SHADER_READ_BIT;
	mcVulkan.vkCmdPipelineBarrier(mhCommands, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
								  0, 1, &sBarrier, 0, NULL, 0, NULL);
	mbCopying = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::IsReady(void) const { return mbReady; }
bool CVulkanRenderer::IsRecording(void) const { return mbRecording; }
const char* CVulkanRenderer::GetDeviceName(void) const { return mszDeviceName.Text(); }
bool CVulkanRenderer::HasBC7(void) const { return mbBC7; }
const CVulkanFunctions* CVulkanRenderer::GetFunctions(void) const { return &mcVulkan; }
VkDevice CVulkanRenderer::GetDevice(void) const { return mhDevice; }
Ptr<CVulkanDevice> CVulkanRenderer::GetVulkanDevice(void) { return mpDevice; }

