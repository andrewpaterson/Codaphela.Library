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
#ifndef __VULKAN_DEVICE_H__
#define __VULKAN_DEVICE_H__
#include <string.h>
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "VulkanFunctions.h"


//A buffer the CPU writes and the GPU reads, kept mapped while it lives.
struct SVulkanBuffer
{
	VkBuffer		hBuffer;
	VkDeviceMemory	hMemory;
	void*			pvMapped;
	VkDeviceSize	uiSize;
};


//An image only the GPU uses, and its view.
struct SVulkanImage
{
	VkImage			hImage;
	VkDeviceMemory	hMemory;
	VkImageView		hView;
};


inline void ClearVulkanBuffer(SVulkanBuffer* psBuffer)	{ memset(psBuffer, 0, sizeof(SVulkanBuffer)); }
inline void ClearVulkanImage(SVulkanImage* psImage)		{ memset(psImage, 0, sizeof(SVulkanImage)); }


//One Vulkan device, on the process's instance (gcVulkanInstance), and its queue: what a scene's renderer and a window's
//canvases share, so a scene can be drawn into a canvas.  Init chooses a device that has version 1.3 (a discrete GPU before any
//other) and is ready (IsReady) if it could make it: a program can go on without one.  It has VK_KHR_swapchain when the instance
//has surfaces and the device can present (HasSwapchain).  Everything on the device is made through it and destroyed before it:
//whatever holds it is freed first.
class CVulkanDevice : public CObject
{
CONSTRUCTABLE(CVulkanDevice);
DESTRUCTABLE(CVulkanDevice);
protected:
	CVulkanFunctions					mcVulkan;
	VkInstance							mhInstance;
	VkPhysicalDevice					mhPhysicalDevice;
	VkPhysicalDeviceMemoryProperties	msMemory;
	VkDevice							mhDevice;
	VkQueue								mhQueue;
	uint32								muiQueueFamily;
	uint32								muiStorageAlignment;	//minStorageBufferOffsetAlignment.
	bool								mbBC7;					//BC7 images can be sampled, smoothly.
	bool								mbSwapchain;
	CChars								mszDeviceName;
	bool								mbReady;

public:
	void							Init(void);
	void							Class(void) override;
	void							Free(void) override;

	bool							IsReady(void) const;
	const char*						GetDeviceName(void) const;
	const CVulkanFunctions*			GetFunctions(void) const;
	VkInstance						GetInstance(void) const;
	VkPhysicalDevice				GetPhysicalDevice(void) const;
	const VkPhysicalDeviceMemoryProperties*	GetMemory(void) const;
	VkDevice						GetDevice(void) const;
	VkQueue							GetQueue(void) const;
	uint32							GetQueueFamily(void) const;
	uint32							GetStorageAlignment(void) const;
	bool							HasBC7(void) const;
	bool							HasSwapchain(void) const;

	bool							AllocateMemory(VkDeviceMemory* phMemory, VkMemoryRequirements* psRequirements, VkMemoryPropertyFlags uiProperties);
	bool							CreateBuffer(SVulkanBuffer* psBuffer, VkDeviceSize uiSize, VkBufferUsageFlags uiUsage);
	void							DestroyBuffer(SVulkanBuffer* psBuffer);
	bool							CreateImage(SVulkanImage* psImage, int32 iWidth, int32 iHeight, VkFormat eFormat, VkImageUsageFlags uiUsage, VkImageAspectFlags uiAspect, uint32 uiLevels = 1);
	void							DestroyImage(SVulkanImage* psImage);
	VkShaderModule					CreateShader(const uint32* puiCode, size uiSize);
	void							Barrier(VkCommandBuffer hCommands, VkImage hImage, VkImageAspectFlags uiAspect, VkImageLayout eFrom, VkImageLayout eTo, VkAccessFlags uiFromAccess, VkAccessFlags uiToAccess, VkPipelineStageFlags uiFromStage, VkPipelineStageFlags uiToStage, uint32 uiLevels = 1);

protected:
	bool							ChooseDevice(void);
	bool							CreateDevice(void);
};


#endif // __VULKAN_DEVICE_H__

