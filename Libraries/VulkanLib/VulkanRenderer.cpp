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


#define VULKAN_MAX_PHYSICAL_DEVICES	16
#define VULKAN_MAX_QUEUE_FAMILIES	16
#define VULKAN_TEXTURE_FORMAT		VK_FORMAT_B8G8R8A8_UNORM  //A texel is a uint32 0xAARRGGBB, as GetImageTexels makes them.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ClearVulkanBuffer(SVulkanBuffer* psBuffer)
{
	memset(psBuffer, 0, sizeof(SVulkanBuffer));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void ClearVulkanImage(SVulkanImage* psImage)
{
	memset(psImage, 0, sizeof(SVulkanImage));
}


//////////////////////////////////////////////////////////////////////////
//
// Makes everything it can, and is ready if it all was.  Whatever it made is
// destroyed when it's freed, as Free looks at what isn't null.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Init(void)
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
	mhCommandPool = VK_NULL_HANDLE;
	mhCommands = VK_NULL_HANDLE;
	mhFence = VK_NULL_HANDLE;
	mhSetLayout = VK_NULL_HANDLE;
	mhDescriptorPool = VK_NULL_HANDLE;
	mhDescriptorSet = VK_NULL_HANDLE;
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
	ClearVulkanBuffer(&msFrameData);
	ClearVulkanImage(&msColour);
	ClearVulkanImage(&msDepth);
	ClearVulkanBuffer(&msReadback);
	miWidth = 0;
	miHeight = 0;
	mszDeviceName.Init();

	mbReady = gcVulkanInstance.Get(&mcVulkan, &mhInstance) && ChooseDevice() && CreateDevice() && CreateCommands() && CreateDescriptors() && CreateTextureDescriptors() && CreateVirtualDescriptors() && CreateSkinDescriptors() && CreatePipelines();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Class(void)
{
	CRenderer::Class();
	U_Data(CVulkanFunctions, mcVulkan);
	U_Pointer(mhInstance);
	U_Pointer(mhPhysicalDevice);
	U_Pointer(mhDevice);
	U_String(mszDeviceName);
	U_Bool(mbReady);
	M_Embedded(maTextures);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for the device, as a frame may never have ended.  The instance is
// the process's, so it stays.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Free(void)
{
	//Its textures hold it (Nes), so they've been freed before it.
	if (mhDevice)
	{
		mcVulkan.vkDeviceWaitIdle(mhDevice);
		DestroyTarget();
		DestroyBuffer(&msFrameData);
		DestroyTexture(&msWhite);
		DestroyBuffer(&msNoVirtual);
		if (mhVirtualSampler)		mcVulkan.vkDestroySampler(mhDevice, mhVirtualSampler, NULL);
		DestroyBuffer(&msPalette);
		DestroyBuffer(&msNoSkin);
		if (mhSkinPool)				mcVulkan.vkDestroyDescriptorPool(mhDevice, mhSkinPool, NULL);
		if (mhSkinLayout)			mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhSkinLayout, NULL);
		if (mhSampler)				mcVulkan.vkDestroySampler(mhDevice, mhSampler, NULL);
		if (mhTexturePool)			mcVulkan.vkDestroyDescriptorPool(mhDevice, mhTexturePool, NULL);
		if (mhTextureLayout)		mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhTextureLayout, NULL);
		if (mhOpaquePipeline)		mcVulkan.vkDestroyPipeline(mhDevice, mhOpaquePipeline, NULL);
		if (mhTransparentPipeline)	mcVulkan.vkDestroyPipeline(mhDevice, mhTransparentPipeline, NULL);
		if (mhAdditivePipeline)		mcVulkan.vkDestroyPipeline(mhDevice, mhAdditivePipeline, NULL);
		if (mhPipelineLayout)		mcVulkan.vkDestroyPipelineLayout(mhDevice, mhPipelineLayout, NULL);
		if (mhDescriptorPool)		mcVulkan.vkDestroyDescriptorPool(mhDevice, mhDescriptorPool, NULL);
		if (mhSetLayout)			mcVulkan.vkDestroyDescriptorSetLayout(mhDevice, mhSetLayout, NULL);
		if (mhFence)				mcVulkan.vkDestroyFence(mhDevice, mhFence, NULL);
		if (mhCommandPool)			mcVulkan.vkDestroyCommandPool(mhDevice, mhCommandPool, NULL);
		mcVulkan.vkDestroyDevice(mhDevice, NULL);
	}
	mszDeviceName.Kill();
	mcVulkan.Kill();
	CRenderer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// A discrete GPU before any other, with version 1.3, a queue that draws and
// fragment shaders that write storage buffers (the virtual texture's
// wanted pages).  Whether it samples BC7.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::ChooseDevice(void)
{
	VkPhysicalDevice			ahDevices[VULKAN_MAX_PHYSICAL_DEVICES];
	VkQueueFamilyProperties		asFamilies[VULKAN_MAX_QUEUE_FAMILIES];
	VkPhysicalDeviceProperties	sProperties;
	VkPhysicalDeviceFeatures	sFeatures;
	VkFormatProperties			sFormat;
	VkFormatFeatureFlags		uiBC7;
	uint32						uiNumDevices;
	uint32						uiNumFamilies;
	uint32						i;
	uint32						j;
	int							iScore;
	int							iBestScore;

	uiNumDevices = VULKAN_MAX_PHYSICAL_DEVICES;
	if (mcVulkan.vkEnumeratePhysicalDevices(mhInstance, &uiNumDevices, ahDevices) < 0)
	{
		return false;
	}

	iBestScore = 0;
	for (i = 0; i < uiNumDevices; i++)
	{
		mcVulkan.vkGetPhysicalDeviceProperties(ahDevices[i], &sProperties);
		mcVulkan.vkGetPhysicalDeviceFeatures(ahDevices[i], &sFeatures);
		if ((sProperties.apiVersion < VK_API_VERSION_1_3) || !sFeatures.fragmentStoresAndAtomics)
		{
			continue;
		}
		uiNumFamilies = VULKAN_MAX_QUEUE_FAMILIES;
		mcVulkan.vkGetPhysicalDeviceQueueFamilyProperties(ahDevices[i], &uiNumFamilies, asFamilies);
		for (j = 0; j < uiNumFamilies; j++)
		{
			if (asFamilies[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)
			{
				break;
			}
		}
		if (j == uiNumFamilies)
		{
			continue;
		}
		iScore = (sProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) ? 3 : ((sProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU) ? 2 : 1);
		if (iScore > iBestScore)
		{
			iBestScore = iScore;
			mhPhysicalDevice = ahDevices[i];
			muiQueueFamily = j;
			mszDeviceName.ReInit();
			mszDeviceName.Append(sProperties.deviceName);
			muiPaletteAlignment = (uint32)sProperties.limits.minStorageBufferOffsetAlignment;
			mcVulkan.vkGetPhysicalDeviceFormatProperties(ahDevices[i], VK_FORMAT_BC7_UNORM_BLOCK, &sFormat);
			uiBC7 = VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT | VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
			mbBC7 = sFeatures.textureCompressionBC && ((sFormat.optimalTilingFeatures & uiBC7) == uiBC7);
		}
	}
	if (mhPhysicalDevice == VK_NULL_HANDLE)
	{
		return false;
	}
	mcVulkan.vkGetPhysicalDeviceMemoryProperties(mhPhysicalDevice, &msMemory);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// With dynamic rendering, which is in 1.3, fragment shaders that write
// storage buffers, and BC7 if it has it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateDevice(void)
{
	VkDeviceQueueCreateInfo				sQueue;
	VkDeviceCreateInfo					sCreate;
	VkPhysicalDeviceVulkan13Features	sFeatures13;
	VkPhysicalDeviceFeatures			sFeatures;
	float32								fPriority;

	fPriority = 1.0f;
	memset(&sQueue, 0, sizeof(sQueue));
	sQueue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	sQueue.queueFamilyIndex = muiQueueFamily;
	sQueue.queueCount = 1;
	sQueue.pQueuePriorities = &fPriority;

	memset(&sFeatures13, 0, sizeof(sFeatures13));
	sFeatures13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
	sFeatures13.dynamicRendering = VK_TRUE;
	memset(&sFeatures, 0, sizeof(sFeatures));
	sFeatures.fragmentStoresAndAtomics = VK_TRUE;
	sFeatures.textureCompressionBC = mbBC7 ? VK_TRUE : VK_FALSE;

	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	sCreate.pNext = &sFeatures13;
	sCreate.queueCreateInfoCount = 1;
	sCreate.pQueueCreateInfos = &sQueue;
	sCreate.pEnabledFeatures = &sFeatures;
	if ((mcVulkan.vkCreateDevice(mhPhysicalDevice, &sCreate, NULL, &mhDevice) < 0) || !mcVulkan.LoadDevice(mhDevice))
	{
		return false;
	}
	mcVulkan.vkGetDeviceQueue(mhDevice, muiQueueFamily, 0, &mhQueue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// One command buffer, used again each frame, and the fence a frame's end
// waits for.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateCommands(void)
{
	VkCommandPoolCreateInfo		sPool;
	VkCommandBufferAllocateInfo	sAllocate;
	VkFenceCreateInfo			sFence;

	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	sPool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	sPool.queueFamilyIndex = muiQueueFamily;
	if (mcVulkan.vkCreateCommandPool(mhDevice, &sPool, NULL, &mhCommandPool) < 0)
	{
		return false;
	}

	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	sAllocate.commandPool = mhCommandPool;
	sAllocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
	sAllocate.commandBufferCount = 1;
	if (mcVulkan.vkAllocateCommandBuffers(mhDevice, &sAllocate, &mhCommands) < 0)
	{
		return false;
	}

	memset(&sFence, 0, sizeof(sFence));
	sFence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
	return mcVulkan.vkCreateFence(mhDevice, &sFence, NULL, &mhFence) >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The frame's uniforms, one set of them as frames don't overlap, with the
// virtual texture's cache images, page table and wanted bitmap.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateDescriptors(void)
{
	VkDescriptorSetLayoutBinding	asBindings[5];
	VkDescriptorSetLayoutCreateInfo	sLayout;
	VkDescriptorPoolSize			asPoolSizes[3];
	VkDescriptorPoolCreateInfo		sPool;
	VkDescriptorSetAllocateInfo		sAllocate;
	VkDescriptorBufferInfo			sBufferInfo;
	VkWriteDescriptorSet			sWrite;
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
	asPoolSizes[0].descriptorCount = 1;
	asPoolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	asPoolSizes[1].descriptorCount = 2;
	asPoolSizes[2].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	asPoolSizes[2].descriptorCount = 2;
	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	sPool.maxSets = 1;
	sPool.poolSizeCount = 3;
	sPool.pPoolSizes = asPoolSizes;
	if (mcVulkan.vkCreateDescriptorPool(mhDevice, &sPool, NULL, &mhDescriptorPool) < 0)
	{
		return false;
	}

	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	sAllocate.descriptorPool = mhDescriptorPool;
	sAllocate.descriptorSetCount = 1;
	sAllocate.pSetLayouts = &mhSetLayout;
	if ((mcVulkan.vkAllocateDescriptorSets(mhDevice, &sAllocate, &mhDescriptorSet) < 0) || !CreateBuffer(&msFrameData, sizeof(SVulkanFrameData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT))
	{
		return false;
	}

	sBufferInfo.buffer = msFrameData.hBuffer;
	sBufferInfo.offset = 0;
	sBufferInfo.range = sizeof(SVulkanFrameData);
	memset(&sWrite, 0, sizeof(sWrite));
	sWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	sWrite.dstSet = mhDescriptorSet;
	sWrite.dstBinding = 0;
	sWrite.descriptorCount = 1;
	sWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
	sWrite.pBufferInfo = &sBufferInfo;
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 1, &sWrite, 0, NULL);
	return true;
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
// not made) for none: its cache images, page table and wanted bitmap into
// the frame's set.  Not while a frame is being drawn, as the set is bound.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseVirtual(CVulkanVirtual* pcVirtual)
{
	VkDescriptorImageInfo	asImages[2];
	VkDescriptorBufferInfo	asBuffers[2];
	VkWriteDescriptorSet	asWrites[4];
	bool					bVirtual;
	uint32					i;

	bVirtual = (pcVirtual != NULL) && pcVirtual->IsMade();
	for (i = 0; i < 2; i++)
	{
		asImages[i].sampler = mhVirtualSampler;
		asImages[i].imageView = bVirtual ? ((i == 0) ? pcVirtual->GetColours()->hView : pcVirtual->GetNormals()->hView) : msWhite.sImage.hView;
		asImages[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
		asBuffers[i].buffer = bVirtual ? ((i == 0) ? pcVirtual->GetTable()->hBuffer : pcVirtual->GetWanted()->hBuffer) : msNoVirtual.hBuffer;
		asBuffers[i].offset = 0;
		asBuffers[i].range = VK_WHOLE_SIZE;
	}
	memset(asWrites, 0, sizeof(asWrites));
	for (i = 0; i < 4; i++)
	{
		asWrites[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
		asWrites[i].dstSet = mhDescriptorSet;
		asWrites[i].dstBinding = i + 1;
		asWrites[i].descriptorCount = 1;
		if (i < 2)
		{
			asWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			asWrites[i].pImageInfo = &asImages[i];
		}
		else
		{
			asWrites[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			asWrites[i].pBufferInfo = &asBuffers[i - 2];
		}
	}
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 4, asWrites, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Regions of a buffer copied into images the shaders sample, the same
// number into each (aasCopies[image][copy]), and waited for.  bFirst for
// images just made: what's in them is undefined until copied into, and
// with no copies they're only made ready to be sampled.  Not while a
// frame is being drawn, as it uses the frame's commands.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CopyToImages(SVulkanImage** apsImages, uint32 uiNumImages, VkBufferImageCopy** aasCopies, uint32 uiNumCopies, SVulkanBuffer* psSource, bool bFirst)
{
	VkCommandBufferBeginInfo	sBegin;
	VkSubmitInfo				sSubmit;
	VkImageLayout				eFrom;
	VkAccessFlags				uiFromAccess;
	VkPipelineStageFlags		uiFromStage;
	uint32						i;
	bool						bResult;

	mcVulkan.vkResetCommandBuffer(mhCommands, 0);
	memset(&sBegin, 0, sizeof(sBegin));
	sBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	sBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	mcVulkan.vkBeginCommandBuffer(mhCommands, &sBegin);

	eFrom = bFirst ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	uiFromAccess = bFirst ? 0 : VK_ACCESS_SHADER_READ_BIT;
	uiFromStage = bFirst ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
	for (i = 0; i < uiNumImages; i++)
	{
		Barrier(apsImages[i]->hImage, VK_IMAGE_ASPECT_COLOR_BIT, eFrom, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uiFromAccess, VK_ACCESS_TRANSFER_WRITE_BIT, uiFromStage, VK_PIPELINE_STAGE_TRANSFER_BIT);
		if (uiNumCopies > 0)
		{
			mcVulkan.vkCmdCopyBufferToImage(mhCommands, psSource->hBuffer, apsImages[i]->hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uiNumCopies, aasCopies[i]);
		}
		Barrier(apsImages[i]->hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
	}
	mcVulkan.vkEndCommandBuffer(mhCommands);

	memset(&sSubmit, 0, sizeof(sSubmit));
	sSubmit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	sSubmit.commandBufferCount = 1;
	sSubmit.pCommandBuffers = &mhCommands;
	bResult = (mcVulkan.vkQueueSubmit(mhQueue, 1, &sSubmit, mhFence) >= 0) && (mcVulkan.vkWaitForFences(mhDevice, 1, &mhFence, VK_TRUE, UINT64_MAX) >= 0);
	mcVulkan.vkResetFences(mhDevice, 1, &mhFence);
	return bResult;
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
		!CreateBuffer(&msPalette, VULKAN_PALETTE_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) ||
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
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::FreeSkin(VkDescriptorSet hSkin)
{
	if (hSkin)
	{
		mcVulkan.vkFreeDescriptorSets(mhDevice, mhSkinPool, 1, &hSkin);
	}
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
// its draws find them at.  False if the palette is full, or one instance's
// is more than a draw can see.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::AddPalette(float32* paf4x4s, uint32 uiNumMatrices, uint32* puiOffset)
{
	uint32	uiSize;
	uint32	uiOffset;

	uiSize = uiNumMatrices * sizeof(float32) * 16;
	uiOffset = (muiPaletteUsed + muiPaletteAlignment - 1) / muiPaletteAlignment * muiPaletteAlignment;
	if ((uiSize > VULKAN_PALETTE_BYTES / 4) || (uiOffset + VULKAN_PALETTE_BYTES / 4 > VULKAN_PALETTE_BYTES))
	{
		return false;
	}
	memcpy((uint8*)msPalette.pvMapped + uiOffset, paf4x4s, uiSize);
	muiPaletteUsed = uiOffset + uiSize;
	*puiOffset = uiOffset;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies the pixels in a buffer into an image the shaders sample, and waits
// for it.  Not while a frame is being drawn, as it uses the frame's
// commands.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::Upload(SVulkanImage* psImage, SVulkanBuffer* psPixels, int32 iNumLevels, int32* paiWidths, int32* paiHeights)
{
	VkCommandBufferBeginInfo	sBegin;
	VkBufferImageCopy			sCopy;
	VkSubmitInfo				sSubmit;
	VkDeviceSize				uiOffset;
	int32						iLevel;
	bool						bResult;

	mcVulkan.vkResetCommandBuffer(mhCommands, 0);
	memset(&sBegin, 0, sizeof(sBegin));
	sBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	sBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	mcVulkan.vkBeginCommandBuffer(mhCommands, &sBegin);

	Barrier(psImage->hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, (uint32)iNumLevels);
	uiOffset = 0;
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
		mcVulkan.vkCmdCopyBufferToImage(mhCommands, psPixels->hBuffer, psImage->hImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &sCopy);
		uiOffset += (VkDeviceSize)paiWidths[iLevel] * paiHeights[iLevel] * sizeof(uint32);
	}
	Barrier(psImage->hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, (uint32)iNumLevels);
	mcVulkan.vkEndCommandBuffer(mhCommands);

	memset(&sSubmit, 0, sizeof(sSubmit));
	sSubmit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	sSubmit.commandBufferCount = 1;
	sSubmit.pCommandBuffers = &mhCommands;
	bResult = (mcVulkan.vkQueueSubmit(mhQueue, 1, &sSubmit, mhFence) >= 0) && (mcVulkan.vkWaitForFences(mhDevice, 1, &mhFence, VK_TRUE, UINT64_MAX) >= 0);
	mcVulkan.vkResetFences(mhDevice, 1, &mhFence);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// From puiTexels, 0xAARRGGBB with the top row first.
// False, having made nothing, if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateTexture(SVulkanTexture* psTexture, int32 iNumLevels, int32* paiWidths, int32* paiHeights, uint32* puiTexels)
{
	SVulkanBuffer				sPixels;
	VkDescriptorSetAllocateInfo	sAllocate;
	VkDescriptorImageInfo		sImageInfo;
	VkWriteDescriptorSet		sWrite;
	VkDeviceSize				uiBytes;
	int32						iLevel;
	bool						bResult;

	memset(psTexture, 0, sizeof(SVulkanTexture));
	if (!CreateImage(&psTexture->sImage, paiWidths[0], paiHeights[0], VULKAN_TEXTURE_FORMAT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, (uint32)iNumLevels))
	{
		return false;
	}
	uiBytes = 0;
	for (iLevel = 0; iLevel < iNumLevels; iLevel++)
	{
		uiBytes += (VkDeviceSize)paiWidths[iLevel] * paiHeights[iLevel] * sizeof(uint32);
	}
	if (!CreateBuffer(&sPixels, uiBytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT))
	{
		DestroyTexture(psTexture);
		return false;
	}
	memcpy(sPixels.pvMapped, puiTexels, (size)uiBytes);
	bResult = Upload(&psTexture->sImage, &sPixels, iNumLevels, paiWidths, paiHeights);
	DestroyBuffer(&sPixels);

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
// Its set goes back with the pool.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyTexture(SVulkanTexture* psTexture)
{
	DestroyImage(&psTexture->sImage);
	if (psTexture->hSet && mhTexturePool)
	{
		mcVulkan.vkFreeDescriptorSets(mhDevice, mhTexturePool, 1, &psTexture->hSet);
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
		pTexture = OMalloc<CVulkanTexture>(Ptr<CVulkanRenderer>(this), oiImage, &sTexture);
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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
VkShaderModule CVulkanRenderer::CreateShader(const uint32* puiCode, size uiSize)
{
	VkShaderModuleCreateInfo	sCreate;
	VkShaderModule				hModule;

	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	sCreate.codeSize = uiSize;
	sCreate.pCode = puiCode;
	hModule = VK_NULL_HANDLE;
	mcVulkan.vkCreateShaderModule(mhDevice, &sCreate, NULL, &hModule);
	return hModule;
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh's vertices are a position, a normal, a colour, a UV and a
// tangent, each a stream of its own.  Back faces are culled, and which way a front face is wound is
// set for each draw, as a mirrored mesh's are wound the other way.  A
// transparent triangle tests depth and doesn't write it, and blends.
// Alpha isn't written: the target's stays as it was cleared, opaque.
//
//////////////////////////////////////////////////////////////////////////
VkPipeline CVulkanRenderer::CreatePipeline(VkShaderModule hVertex, VkShaderModule hFragment, EVulkanBlend eBlend)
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
	VkDynamicState								aeDynamic[3];
	VkPipelineDynamicStateCreateInfo			sDynamic;
	VkPipelineRenderingCreateInfo				sRendering;
	VkGraphicsPipelineCreateInfo				sCreate;
	VkFormat									eColourFormat;
	VkPipeline									hPipeline;
	uint32										i;

	memset(asStages, 0, sizeof(asStages));
	asStages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	asStages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
	asStages[0].module = hVertex;
	asStages[0].pName = "main";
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
	sAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

	memset(&sViewport, 0, sizeof(sViewport));
	sViewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
	sViewport.viewportCount = 1;
	sViewport.scissorCount = 1;

	memset(&sRasterisation, 0, sizeof(sRasterisation));
	sRasterisation.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
	sRasterisation.polygonMode = VK_POLYGON_MODE_FILL;
	sRasterisation.cullMode = VK_CULL_MODE_BACK_BIT;
	sRasterisation.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
	sRasterisation.lineWidth = 1.0f;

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
	memset(&sDynamic, 0, sizeof(sDynamic));
	sDynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
	sDynamic.dynamicStateCount = 3;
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
// A pipeline for opaque triangles, one for transparent and one for
// additive, sharing the shaders, which are only needed while they're made.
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
	}
	if (hVertex)
	{
		mcVulkan.vkDestroyShaderModule(mhDevice, hVertex, NULL);
	}
	if (hFragment)
	{
		mcVulkan.vkDestroyShaderModule(mhDevice, hFragment, NULL);
	}
	return (mhOpaquePipeline != VK_NULL_HANDLE) && (mhTransparentPipeline != VK_NULL_HANDLE) && (mhAdditivePipeline != VK_NULL_HANDLE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::AllocateMemory(VkDeviceMemory* phMemory, VkMemoryRequirements* psRequirements, VkMemoryPropertyFlags uiProperties)
{
	VkMemoryAllocateInfo	sAllocate;
	uint32					i;

	for (i = 0; i < msMemory.memoryTypeCount; i++)
	{
		if ((psRequirements->memoryTypeBits & (1u << i)) && ((msMemory.memoryTypes[i].propertyFlags & uiProperties) == uiProperties))
		{
			memset(&sAllocate, 0, sizeof(sAllocate));
			sAllocate.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
			sAllocate.allocationSize = psRequirements->size;
			sAllocate.memoryTypeIndex = i;
			return mcVulkan.vkAllocateMemory(mhDevice, &sAllocate, NULL, phMemory) >= 0;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// In memory the CPU sees, mapped.  False, having made nothing, if it can't
// be made.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateBuffer(SVulkanBuffer* psBuffer, VkDeviceSize uiSize, VkBufferUsageFlags uiUsage)
{
	VkBufferCreateInfo		sCreate;
	VkMemoryRequirements	sRequirements;
	bool					bAllocated;

	ClearVulkanBuffer(psBuffer);
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	sCreate.size = (uiSize > 0) ? uiSize : 4;
	sCreate.usage = uiUsage;
	sCreate.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	if (mcVulkan.vkCreateBuffer(mhDevice, &sCreate, NULL, &psBuffer->hBuffer) < 0)
	{
		ClearVulkanBuffer(psBuffer);
		return false;
	}
	mcVulkan.vkGetBufferMemoryRequirements(mhDevice, psBuffer->hBuffer, &sRequirements);

	//A buffer that's copied into on the GPU is one that's read here (the frame's pixels): from cached memory if there is any,
	//as reading memory that's only for writing through is many times slower.
	bAllocated = false;
	if (uiUsage & VK_BUFFER_USAGE_TRANSFER_DST_BIT)
	{
		bAllocated = AllocateMemory(&psBuffer->hMemory, &sRequirements, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
	}
	if (!bAllocated)
	{
		bAllocated = AllocateMemory(&psBuffer->hMemory, &sRequirements, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
	}
	if (!bAllocated ||
		(mcVulkan.vkBindBufferMemory(mhDevice, psBuffer->hBuffer, psBuffer->hMemory, 0) < 0) ||
		(mcVulkan.vkMapMemory(mhDevice, psBuffer->hMemory, 0, VK_WHOLE_SIZE, 0, &psBuffer->pvMapped) < 0))
	{
		DestroyBuffer(psBuffer);
		return false;
	}
	psBuffer->uiSize = sCreate.size;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Freeing its memory unmaps it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyBuffer(SVulkanBuffer* psBuffer)
{
	if (psBuffer->hBuffer)
	{
		mcVulkan.vkDestroyBuffer(mhDevice, psBuffer->hBuffer, NULL);
	}
	if (psBuffer->hMemory)
	{
		mcVulkan.vkFreeMemory(mhDevice, psBuffer->hMemory, NULL);
	}
	ClearVulkanBuffer(psBuffer);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateImage(SVulkanImage* psImage, int32 iWidth, int32 iHeight, VkFormat eFormat, VkImageUsageFlags uiUsage, VkImageAspectFlags uiAspect, uint32 uiLevels)
{
	VkImageCreateInfo		sCreate;
	VkImageViewCreateInfo	sView;
	VkMemoryRequirements	sRequirements;

	ClearVulkanImage(psImage);
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
	sCreate.imageType = VK_IMAGE_TYPE_2D;
	sCreate.format = eFormat;
	sCreate.extent.width = (uint32)iWidth;
	sCreate.extent.height = (uint32)iHeight;
	sCreate.extent.depth = 1;
	sCreate.mipLevels = uiLevels;
	sCreate.arrayLayers = 1;
	sCreate.samples = VK_SAMPLE_COUNT_1_BIT;
	sCreate.tiling = VK_IMAGE_TILING_OPTIMAL;
	sCreate.usage = uiUsage;
	sCreate.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	if (mcVulkan.vkCreateImage(mhDevice, &sCreate, NULL, &psImage->hImage) < 0)
	{
		ClearVulkanImage(psImage);
		return false;
	}
	mcVulkan.vkGetImageMemoryRequirements(mhDevice, psImage->hImage, &sRequirements);
	if (!AllocateMemory(&psImage->hMemory, &sRequirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) || (mcVulkan.vkBindImageMemory(mhDevice, psImage->hImage, psImage->hMemory, 0) < 0))
	{
		DestroyImage(psImage);
		return false;
	}

	memset(&sView, 0, sizeof(sView));
	sView.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
	sView.image = psImage->hImage;
	sView.viewType = VK_IMAGE_VIEW_TYPE_2D;
	sView.format = eFormat;
	sView.subresourceRange.aspectMask = uiAspect;
	sView.subresourceRange.levelCount = uiLevels;
	sView.subresourceRange.layerCount = 1;
	if (mcVulkan.vkCreateImageView(mhDevice, &sView, NULL, &psImage->hView) < 0)
	{
		DestroyImage(psImage);
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::DestroyImage(SVulkanImage* psImage)
{
	if (psImage->hView)
	{
		mcVulkan.vkDestroyImageView(mhDevice, psImage->hView, NULL);
	}
	if (psImage->hImage)
	{
		mcVulkan.vkDestroyImage(mhDevice, psImage->hImage, NULL);
	}
	if (psImage->hMemory)
	{
		mcVulkan.vkFreeMemory(mhDevice, psImage->hMemory, NULL);
	}
	ClearVulkanImage(psImage);
}


//////////////////////////////////////////////////////////////////////////
//
// The colour and depth images drawn into, and the buffer the colour is read
// back into.  Made again when a frame is another size.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::CreateTarget(int32 iWidth, int32 iHeight)
{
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
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::Barrier(VkImage hImage, VkImageAspectFlags uiAspect, VkImageLayout eFrom, VkImageLayout eTo, VkAccessFlags uiFromAccess, VkAccessFlags uiToAccess, VkPipelineStageFlags uiFromStage, VkPipelineStageFlags uiToStage, uint32 uiLevels)
{
	VkImageMemoryBarrier	sBarrier;

	memset(&sBarrier, 0, sizeof(sBarrier));
	sBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
	sBarrier.srcAccessMask = uiFromAccess;
	sBarrier.dstAccessMask = uiToAccess;
	sBarrier.oldLayout = eFrom;
	sBarrier.newLayout = eTo;
	sBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	sBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	sBarrier.image = hImage;
	sBarrier.subresourceRange.aspectMask = uiAspect;
	sBarrier.subresourceRange.levelCount = uiLevels;
	sBarrier.subresourceRange.layerCount = 1;
	mcVulkan.vkCmdPipelineBarrier(mhCommands, uiFromStage, uiToStage, 0, 0, NULL, 0, NULL, 1, &sBarrier);
}


//////////////////////////////////////////////////////////////////////////
//
// Clears the target to uiBackground, 0xAARRGGBB, starts drawing into it, and
// gives the shaders psFrame.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::BeginFrame(int32 iWidth, int32 iHeight, uint32 uiBackground, SVulkanFrameData* psFrame)
{
	VkCommandBufferBeginInfo	sBegin;
	VkRenderingAttachmentInfo	sColour;
	VkRenderingAttachmentInfo	sDepth;
	VkRenderingInfo				sRendering;
	VkViewport					sViewport;
	VkRect2D					sScissor;

	if (!mbReady || (iWidth <= 0) || (iHeight <= 0))
	{
		return false;
	}
	if (((iWidth != miWidth) || (iHeight != miHeight)) && !CreateTarget(iWidth, iHeight))
	{
		return false;
	}
	memcpy(msFrameData.pvMapped, psFrame, sizeof(SVulkanFrameData));

	mcVulkan.vkResetCommandBuffer(mhCommands, 0);
	memset(&sBegin, 0, sizeof(sBegin));
	sBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	sBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	mcVulkan.vkBeginCommandBuffer(mhCommands, &sBegin);

	Barrier(msColour.hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
	Barrier(msDepth.hImage, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT);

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
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &mhDescriptorSet, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseTransparent(void)
{
	mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhTransparentPipeline);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &mhDescriptorSet, 0, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRenderer::UseAdditive(void)
{
	mcVulkan.vkCmdBindPipeline(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhAdditivePipeline);
	mcVulkan.vkCmdBindDescriptorSets(mhCommands, VK_PIPELINE_BIND_POINT_GRAPHICS, mhPipelineLayout, 0, 1, &mhDescriptorSet, 0, NULL);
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
void CVulkanRenderer::Draw(SVulkanDraw* psDraw, bool bMirrored, uint32 uiFirstIndex, uint32 uiNumIndices)
{
	mcVulkan.vkCmdSetFrontFace(mhCommands, bMirrored ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE);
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
// Waits for the frame to be drawn, and copies its pixels to puiPixels, a
// row of the frame's width after another.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::EndFrame(uint32* puiPixels)
{
	VkBufferImageCopy	sCopy;
	VkMemoryBarrier		sToHost;
	VkSubmitInfo		sSubmit;
	bool				bResult;

	mcVulkan.vkCmdEndRendering(mhCommands);
	Barrier(msColour.hImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

	memset(&sCopy, 0, sizeof(sCopy));
	sCopy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	sCopy.imageSubresource.layerCount = 1;
	sCopy.imageExtent.width = (uint32)miWidth;
	sCopy.imageExtent.height = (uint32)miHeight;
	sCopy.imageExtent.depth = 1;
	mcVulkan.vkCmdCopyImageToBuffer(mhCommands, msColour.hImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, msReadback.hBuffer, 1, &sCopy);
	memset(&sToHost, 0, sizeof(sToHost));
	sToHost.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
	sToHost.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT | VK_ACCESS_SHADER_WRITE_BIT;  //The pixels, and the virtual texture's pages wanted.
	sToHost.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
	mcVulkan.vkCmdPipelineBarrier(mhCommands, VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &sToHost, 0, NULL, 0, NULL);
	mcVulkan.vkEndCommandBuffer(mhCommands);

	memset(&sSubmit, 0, sizeof(sSubmit));
	sSubmit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	sSubmit.commandBufferCount = 1;
	sSubmit.pCommandBuffers = &mhCommands;
	bResult = (mcVulkan.vkQueueSubmit(mhQueue, 1, &sSubmit, mhFence) >= 0) && (mcVulkan.vkWaitForFences(mhDevice, 1, &mhFence, VK_TRUE, UINT64_MAX) >= 0);
	mcVulkan.vkResetFences(mhDevice, 1, &mhFence);
	if (bResult)
	{
		memcpy(puiPixels, msReadback.pvMapped, (size)miWidth * miHeight * sizeof(uint32));
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRenderer::IsReady(void) const { return mbReady; }
const char* CVulkanRenderer::GetDeviceName(void) const { return mszDeviceName.Text(); }
bool CVulkanRenderer::HasBC7(void) const { return mbBC7; }
const CVulkanFunctions* CVulkanRenderer::GetFunctions(void) const { return &mcVulkan; }
VkDevice CVulkanRenderer::GetDevice(void) const { return mhDevice; }

