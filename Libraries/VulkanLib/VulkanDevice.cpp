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
#include "BaseLib/StringHelper.h"
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "VulkanDevice.h"


#define VULKAN_MAX_PHYSICAL_DEVICES		16
#define VULKAN_MAX_QUEUE_FAMILIES		16
#define VULKAN_MAX_DEVICE_EXTENSIONS	512
#define VULKAN_SWAPCHAIN_EXTENSION		"VK_KHR_swapchain"


//////////////////////////////////////////////////////////////////////////
//
// Makes everything it can, and is ready if it all was.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::Init(void)
{
	PreInit();

	mcVulkan.Init();
	mhInstance = VK_NULL_HANDLE;
	mhPhysicalDevice = VK_NULL_HANDLE;
	memset(&msMemory, 0, sizeof(msMemory));
	mhDevice = VK_NULL_HANDLE;
	mhQueue = VK_NULL_HANDLE;
	muiQueueFamily = 0;
	muiStorageAlignment = 256;
	mbBC7 = false;
	mbSwapchain = false;
	mszDeviceName.Init();
	masTimelines.Init();
	masLater.Init();

	mbReady = gcVulkanInstance.Get(&mcVulkan, &mhInstance) && ChooseDevice() && CreateDevice();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::Class(void)
{
	Transient();  //A device on the GPU, opened each run: never saved.
	U_Data(CVulkanFunctions, mcVulkan);
	U_Pointer(mhInstance);
	U_Pointer(mhPhysicalDevice);
	U_Pointer(mhDevice);
	U_Pointer(mhQueue);
	U_UInt32(muiQueueFamily);
	U_UInt32(muiStorageAlignment);
	U_Bool(mbBC7);
	U_Bool(mbSwapchain);
	U_String(mszDeviceName);
	U_Bool(mbReady);
	U_Unknown(CArrayVulkanTimelines, masTimelines);
	U_Unknown(CArrayVulkanLater, masLater);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for the device, then destroys what was waiting for a mark and
// the timelines left.  The instance is the process's, so it stays.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::Free(void)
{
	size	i;

	if (mhDevice)
	{
		mcVulkan.vkDeviceWaitIdle(mhDevice);
		for (i = 0; i < masLater.NumElements(); i++)
		{
			DestroyLater(masLater.Get(i));
		}
		for (i = 0; i < masTimelines.NumElements(); i++)
		{
			mcVulkan.vkDestroySemaphore(mhDevice, masTimelines.Get(i)->hTimeline, NULL);
		}
		mcVulkan.vkDestroyDevice(mhDevice, NULL);
	}
	masLater.Kill();
	masTimelines.Kill();
	mszDeviceName.Kill();
	mcVulkan.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A discrete GPU before any other, with version 1.3, a queue that draws and
// fragment shaders that write storage buffers (the virtual texture's
// wanted pages).  Whether it samples BC7.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::ChooseDevice(void)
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
			muiStorageAlignment = (uint32)sProperties.limits.minStorageBufferOffsetAlignment;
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
// With dynamic rendering, which is in 1.3, timeline semaphores, which are
// in 1.2, fragment shaders that write storage buffers, BC7 if it has it,
// and VK_KHR_swapchain if the instance has surfaces and the device has it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::CreateDevice(void)
{
	VkDeviceQueueCreateInfo				sQueue;
	VkDeviceCreateInfo					sCreate;
	VkPhysicalDeviceVulkan13Features	sFeatures13;
	VkPhysicalDeviceVulkan12Features	sFeatures12;
	VkPhysicalDeviceFeatures			sFeatures;
	VkExtensionProperties				asExtensions[VULKAN_MAX_DEVICE_EXTENSIONS];
	uint32								uiNumExtensions;
	uint32								i;
	const char*							szSwapchain;
	float32								fPriority;

	if (gcVulkanInstance.HasSurfaces())
	{
		uiNumExtensions = VULKAN_MAX_DEVICE_EXTENSIONS;
		if (mcVulkan.vkEnumerateDeviceExtensionProperties(mhPhysicalDevice, NULL, &uiNumExtensions, asExtensions) >= 0)
		{
			for (i = 0; i < uiNumExtensions; i++)
			{
				mbSwapchain |= (StringCompare(asExtensions[i].extensionName, VULKAN_SWAPCHAIN_EXTENSION) == 0);
			}
		}
	}

	fPriority = 1.0f;
	memset(&sQueue, 0, sizeof(sQueue));
	sQueue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	sQueue.queueFamilyIndex = muiQueueFamily;
	sQueue.queueCount = 1;
	sQueue.pQueuePriorities = &fPriority;

	memset(&sFeatures13, 0, sizeof(sFeatures13));
	sFeatures13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
	sFeatures13.dynamicRendering = VK_TRUE;
	sFeatures13.shaderDemoteToHelperInvocation = VK_TRUE;  //Every 1.3 device has it: a 1.3 shader's discard is compiled to it.
	memset(&sFeatures12, 0, sizeof(sFeatures12));
	sFeatures12.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
	sFeatures12.timelineSemaphore = VK_TRUE;  //Every 1.2 device has it.
	sFeatures13.pNext = &sFeatures12;
	memset(&sFeatures, 0, sizeof(sFeatures));
	sFeatures.fragmentStoresAndAtomics = VK_TRUE;
	sFeatures.textureCompressionBC = mbBC7 ? VK_TRUE : VK_FALSE;

	szSwapchain = VULKAN_SWAPCHAIN_EXTENSION;
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	sCreate.pNext = &sFeatures13;
	sCreate.queueCreateInfoCount = 1;
	sCreate.pQueueCreateInfos = &sQueue;
	sCreate.pEnabledFeatures = &sFeatures;
	if (mbSwapchain)
	{
		sCreate.enabledExtensionCount = 1;
		sCreate.ppEnabledExtensionNames = &szSwapchain;
	}
	if ((mcVulkan.vkCreateDevice(mhPhysicalDevice, &sCreate, NULL, &mhDevice) < 0) || !mcVulkan.LoadDevice(mhDevice))
	{
		return false;
	}
	mcVulkan.vkGetDeviceQueue(mhDevice, muiQueueFamily, 0, &mhQueue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::AllocateMemory(VkDeviceMemory* phMemory, VkMemoryRequirements* psRequirements, VkMemoryPropertyFlags uiProperties)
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
bool CVulkanDevice::CreateBuffer(SVulkanBuffer* psBuffer, VkDeviceSize uiSize, VkBufferUsageFlags uiUsage)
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
void CVulkanDevice::DestroyBuffer(SVulkanBuffer* psBuffer)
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
// In the GPU's own memory, with a view of all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::CreateImage(SVulkanImage* psImage, int32 iWidth, int32 iHeight, VkFormat eFormat, VkImageUsageFlags uiUsage, VkImageAspectFlags uiAspect, uint32 uiLevels)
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
void CVulkanDevice::DestroyImage(SVulkanImage* psImage)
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
// VK_NULL_HANDLE if it can't be made.
//
//////////////////////////////////////////////////////////////////////////
VkShaderModule CVulkanDevice::CreateShader(const uint32* puiCode, size uiSize)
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
// The layout of a set of one image, with the sampler it's read with, for
// the fragment shader.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::CreateTextureLayout(VkDescriptorSetLayout* phLayout)
{
	VkDescriptorSetLayoutBinding	sBinding;
	VkDescriptorSetLayoutCreateInfo	sCreate;

	memset(&sBinding, 0, sizeof(sBinding));
	sBinding.binding = 0;
	sBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sBinding.descriptorCount = 1;
	sBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	sCreate.bindingCount = 1;
	sCreate.pBindings = &sBinding;
	return mcVulkan.vkCreateDescriptorSetLayout(mhDevice, &sCreate, NULL, phLayout) >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A set from hPool with hLayout, a CreateTextureLayout, of the image hView
// sees, which shaders read.  False, and VK_NULL_HANDLE, if the pool can't
// give one.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::CreateTextureSet(VkDescriptorSet* phSet, VkDescriptorPool hPool, VkDescriptorSetLayout hLayout, VkSampler hSampler, VkImageView hView)
{
	VkDescriptorSetAllocateInfo	sAllocate;
	VkDescriptorImageInfo		sImageInfo;
	VkWriteDescriptorSet		sWrite;

	memset(&sAllocate, 0, sizeof(sAllocate));
	sAllocate.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	sAllocate.descriptorPool = hPool;
	sAllocate.descriptorSetCount = 1;
	sAllocate.pSetLayouts = &hLayout;
	if (mcVulkan.vkAllocateDescriptorSets(mhDevice, &sAllocate, phSet) < 0)
	{
		*phSet = VK_NULL_HANDLE;
		return false;
	}

	sImageInfo.sampler = hSampler;
	sImageInfo.imageView = hView;
	sImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	memset(&sWrite, 0, sizeof(sWrite));
	sWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	sWrite.dstSet = *phSet;
	sWrite.dstBinding = 0;
	sWrite.descriptorCount = 1;
	sWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
	sWrite.pImageInfo = &sImageInfo;
	mcVulkan.vkUpdateDescriptorSets(mhDevice, 1, &sWrite, 0, NULL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Records an image's change of layout into hCommands.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::Barrier(VkCommandBuffer hCommands, VkImage hImage, VkImageAspectFlags uiAspect, VkImageLayout eFrom, VkImageLayout eTo, VkAccessFlags uiFromAccess, VkAccessFlags uiToAccess, VkPipelineStageFlags uiFromStage, VkPipelineStageFlags uiToStage, uint32 uiLevels)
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
	mcVulkan.vkCmdPipelineBarrier(hCommands, uiFromStage, uiToStage, 0, 0, NULL, 0, NULL, 1, &sBarrier);
}


//////////////////////////////////////////////////////////////////////////
//
// A timeline semaphore at 0, which a submitter signals each submit with
// the next value.  Destroy it with DestroyTimeline, once what was
// submitted is done.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::CreateTimeline(VkSemaphore* phTimeline)
{
	VkSemaphoreTypeCreateInfo	sType;
	VkSemaphoreCreateInfo		sCreate;
	SVulkanTimeline*			psTimeline;

	memset(&sType, 0, sizeof(sType));
	sType.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
	sType.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
	sType.initialValue = 0;
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	sCreate.pNext = &sType;
	*phTimeline = VK_NULL_HANDLE;
	if (mcVulkan.vkCreateSemaphore(mhDevice, &sCreate, NULL, phTimeline) < 0)
	{
		*phTimeline = VK_NULL_HANDLE;
		return false;
	}
	psTimeline = masTimelines.Add();
	psTimeline->hTimeline = *phTimeline;
	psTimeline->uiSubmitted = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once everything signalling it is done (its submitter waited).  Its
// marks are all done from here, so what waited for them goes.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::DestroyTimeline(VkSemaphore hTimeline)
{
	size	i;

	for (i = 0; i < masTimelines.NumElements(); i++)
	{
		if (masTimelines.Get(i)->hTimeline == hTimeline)
		{
			masTimelines.RemoveAt(i);
			mcVulkan.vkDestroySemaphore(mhDevice, hTimeline, NULL);
			break;
		}
	}
	Collect();
}


//////////////////////////////////////////////////////////////////////////
//
// A submit signalling psMark has been sent to the queue (CVulkanSubmitter).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::Submitted(SVulkanMark* psMark)
{
	SVulkanTimeline*	psTimeline;

	psTimeline = FindTimeline(psMark->hTimeline);
	if (psTimeline && (psMark->uiValue > psTimeline->uiSubmitted))
	{
		psTimeline->uiSubmitted = psMark->uiValue;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The submit of psMark has been sent, so it will be done (or it's done
// already): false while it's still being recorded.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::IsSubmitted(SVulkanMark* psMark)
{
	SVulkanTimeline*	psTimeline;

	if (psMark->uiValue == 0)
	{
		return true;
	}
	psTimeline = FindTimeline(psMark->hTimeline);
	return (psTimeline == NULL) || (psMark->uiValue <= psTimeline->uiSubmitted);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if it's been destroyed (or was never made).
//
//////////////////////////////////////////////////////////////////////////
SVulkanTimeline* CVulkanDevice::FindTimeline(VkSemaphore hTimeline)
{
	size	i;

	for (i = 0; i < masTimelines.NumElements(); i++)
	{
		if (masTimelines.Get(i)->hTimeline == hTimeline)
		{
			return masTimelines.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Without waiting.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::IsDone(SVulkanMark* psMark)
{
	uint64_t	uiValue;  //Vulkan's type: uint64 isn't the same type on Linux.

	if ((psMark->uiValue == 0) || (FindTimeline(psMark->hTimeline) == NULL))
	{
		return true;
	}
	if (mcVulkan.vkGetSemaphoreCounterValue(mhDevice, psMark->hTimeline, &uiValue) < 0)
	{
		//The device is lost: nothing will be drawn.
		return true;
	}
	return uiValue >= psMark->uiValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Until the mark is done.  False if the device is lost, or the mark's
// submit hasn't been sent, which nothing waiting here would end.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanDevice::Wait(SVulkanMark* psMark)
{
	VkSemaphoreWaitInfo		sWait;
	uint64_t				uiValue;

	if ((psMark->uiValue == 0) || (FindTimeline(psMark->hTimeline) == NULL))
	{
		return true;
	}
	if (!IsSubmitted(psMark))
	{
		gcLogger.Error2(__METHOD__, " Waiting for what's still being recorded.", NULL);
		return false;
	}
	uiValue = psMark->uiValue;
	memset(&sWait, 0, sizeof(sWait));
	sWait.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
	sWait.semaphoreCount = 1;
	sWait.pSemaphores = &psMark->hTimeline;
	sWait.pValues = &uiValue;
	return mcVulkan.vkWaitSemaphores(mhDevice, &sWait, UINT64_MAX) >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Destroyed now if the mark is done, else once Collect finds it is.  The
// buffer given is cleared either way.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::DestroyBufferAfter(SVulkanBuffer* psBuffer, SVulkanMark* psMark)
{
	SVulkanLater*	psLater;

	if (psBuffer->hBuffer == VK_NULL_HANDLE)
	{
		ClearVulkanBuffer(psBuffer);
		return;
	}
	if (IsDone(psMark))
	{
		DestroyBuffer(psBuffer);
		return;
	}
	psLater = AddLater(psMark);
	if (psLater == NULL)
	{
		ClearVulkanBuffer(psBuffer);
		return;
	}
	psLater->sBuffer = *psBuffer;
	ClearVulkanBuffer(psBuffer);
}


//////////////////////////////////////////////////////////////////////////
//
// As DestroyBufferAfter.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::DestroyImageAfter(SVulkanImage* psImage, SVulkanMark* psMark)
{
	SVulkanLater*	psLater;

	if ((psImage->hImage == VK_NULL_HANDLE) && (psImage->hView == VK_NULL_HANDLE) && (psImage->hMemory == VK_NULL_HANDLE))
	{
		return;
	}
	if (IsDone(psMark))
	{
		DestroyImage(psImage);
		return;
	}
	psLater = AddLater(psMark);
	if (psLater == NULL)
	{
		ClearVulkanImage(psImage);
		return;
	}
	psLater->sImage = *psImage;
	ClearVulkanImage(psImage);
}


//////////////////////////////////////////////////////////////////////////
//
// As DestroyBufferAfter: the pool and the sets in it.  Its sets waiting
// to be given back (FreeSetAfter) go with it, so psMark must be no earlier
// than theirs.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::DestroyPoolAfter(VkDescriptorPool hPool, SVulkanMark* psMark)
{
	SVulkanLater*	psLater;
	size			i;

	if (hPool == VK_NULL_HANDLE)
	{
		return;
	}
	for (i = masLater.NumElements(); i > 0; i--)
	{
		if (masLater.Get(i - 1)->hSetPool == hPool)
		{
			masLater.RemoveAt(i - 1);
		}
	}
	if (IsDone(psMark))
	{
		mcVulkan.vkDestroyDescriptorPool(mhDevice, hPool, NULL);
		return;
	}
	psLater = AddLater(psMark);
	if (psLater == NULL)
	{
		return;
	}
	psLater->hPool = hPool;
}


//////////////////////////////////////////////////////////////////////////
//
// As DestroyBufferAfter: hSet given back to hPool, which was made able to
// free its sets.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::FreeSetAfter(VkDescriptorPool hPool, VkDescriptorSet hSet, SVulkanMark* psMark)
{
	SVulkanLater*	psLater;

	if ((hPool == VK_NULL_HANDLE) || (hSet == VK_NULL_HANDLE))
	{
		return;
	}
	if (IsDone(psMark))
	{
		mcVulkan.vkFreeDescriptorSets(mhDevice, hPool, 1, &hSet);
		return;
	}
	psLater = AddLater(psMark);
	if (psLater == NULL)
	{
		return;
	}
	psLater->hSetPool = hPool;
	psLater->hSet = hSet;
}


//////////////////////////////////////////////////////////////////////////
//
// A cleared entry waiting for psMark, or NULL, logged, if masLater can't
// grow: then what was to wait is left undestroyed, as the GPU may still be
// using it.
//
//////////////////////////////////////////////////////////////////////////
SVulkanLater* CVulkanDevice::AddLater(SVulkanMark* psMark)
{
	SVulkanLater*	psLater;

	psLater = masLater.Add();
	if (psLater == NULL)
	{
		gcLogger.Error2(__METHOD__, " Could not keep what's to be destroyed after its mark: it is left undestroyed.", NULL);
		return NULL;
	}
	memset(psLater, 0, sizeof(SVulkanLater));
	psLater->sMark = *psMark;
	return psLater;
}


//////////////////////////////////////////////////////////////////////////
//
// Destroys what was waiting for a mark that's done.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::Collect(void)
{
	size	i;

	for (i = masLater.NumElements(); i > 0; i--)
	{
		if (IsDone(&masLater.Get(i - 1)->sMark))
		{
			DestroyLater(masLater.Get(i - 1));
			masLater.RemoveAt(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanDevice::DestroyLater(SVulkanLater* psLater)
{
	DestroyBuffer(&psLater->sBuffer);
	DestroyImage(&psLater->sImage);
	if (psLater->hPool)
	{
		mcVulkan.vkDestroyDescriptorPool(mhDevice, psLater->hPool, NULL);
	}
	if (psLater->hSet)
	{
		mcVulkan.vkFreeDescriptorSets(mhDevice, psLater->hSetPool, 1, &psLater->hSet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's waiting for a mark, to be destroyed.
//
//////////////////////////////////////////////////////////////////////////
size CVulkanDevice::NumLater(void)
{
	return masLater.NumElements();
}


bool CVulkanDevice::IsReady(void) const { return mbReady; }
const char* CVulkanDevice::GetDeviceName(void) const { return mszDeviceName.Text(); }
const CVulkanFunctions* CVulkanDevice::GetFunctions(void) const { return &mcVulkan; }
VkPhysicalDevice CVulkanDevice::GetPhysicalDevice(void) const { return mhPhysicalDevice; }
VkDevice CVulkanDevice::GetDevice(void) const { return mhDevice; }
VkQueue CVulkanDevice::GetQueue(void) const { return mhQueue; }
uint32 CVulkanDevice::GetQueueFamily(void) const { return muiQueueFamily; }
uint32 CVulkanDevice::GetStorageAlignment(void) const { return muiStorageAlignment; }
bool CVulkanDevice::HasBC7(void) const { return mbBC7; }
bool CVulkanDevice::HasSwapchain(void) const { return mbSwapchain; }

