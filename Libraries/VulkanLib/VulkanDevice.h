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
#include "BaseLib/ArrayTemplate.h"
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


//A point in one submitter's submits (CVulkanSubmitter): its timeline semaphore, and the value its submit signals it with.  It's
//done once the semaphore has reached the value; a mark of nothing submitted (a value of 0), or on a timeline that's been
//destroyed (whose submitter waited for all it had submitted), is done already.
struct SVulkanMark
{
	VkSemaphore		hTimeline;
	uint64			uiValue;
};


//What's destroyed once its mark is done (CVulkanDevice's DestroyBufferAfter, DestroyImageAfter, DestroyPoolAfter and
//FreeSetAfter): one of a buffer, an image, a descriptor pool, or a descriptor set given back to hSetPool.
struct SVulkanLater
{
	SVulkanMark			sMark;
	SVulkanBuffer		sBuffer;
	SVulkanImage		sImage;
	VkDescriptorPool	hPool;
	VkDescriptorPool	hSetPool;
	VkDescriptorSet		hSet;
};


//A timeline semaphore (CVulkanDevice::CreateTimeline), and the value of the last submit that signals it.
struct SVulkanTimeline
{
	VkSemaphore		hTimeline;
	uint64			uiSubmitted;
};


typedef CArrayTemplate<SVulkanLater>	CArrayVulkanLater;
typedef CArrayTemplate<SVulkanTimeline>	CArrayVulkanTimelines;


inline void ClearVulkanBuffer(SVulkanBuffer* psBuffer)	{ memset(psBuffer, 0, sizeof(SVulkanBuffer)); }
inline void ClearVulkanImage(SVulkanImage* psImage)		{ memset(psImage, 0, sizeof(SVulkanImage)); }
inline void ClearVulkanMark(SVulkanMark* psMark)		{ memset(psMark, 0, sizeof(SVulkanMark)); }
inline bool IsSameVulkanMark(SVulkanMark* psMark1, SVulkanMark* psMark2)	{ return (psMark1->hTimeline == psMark2->hTimeline) && (psMark1->uiValue == psMark2->uiValue); }


//One Vulkan device, on the process's instance (gcVulkanInstance), and its queue: what a scene's renderer and a window's
//canvases share, so a scene can be drawn into a canvas.  Init chooses a device that has version 1.3 (a discrete GPU before any
//other) and is ready (IsReady) if it could make it: a program can go on without one.  It has VK_KHR_swapchain when the instance
//has surfaces and the device can present (HasSwapchain).  Everything on the device is made through it and destroyed before it:
//whatever holds it is freed first.
//
//Nothing waits for the device unless it must (Vulkan.txt Q15): each submitter (CVulkanSubmitter) has a timeline semaphore
//(CreateTimeline), and what a submit still being drawn may use is destroyed after its mark (DestroyBufferAfter,
//DestroyImageAfter, DestroyPoolAfter, FreeSetAfter), when Collect, which every submit calls, finds the mark done.  IsDone asks
//without waiting, Wait waits; a mark not yet submitted (what's being recorded, which may be a window's still painting) is
//never waited for, as nothing would end the wait (IsSubmitted).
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
	CArrayVulkanTimelines				masTimelines;  //Made by CreateTimeline and not yet destroyed.
	CArrayVulkanLater					masLater;  //Destroyed once their marks are done.

public:
	void							Init(void);
	void							Class(void) override;
	void							Free(void) override;

	bool							IsReady(void) const;
	const char*						GetDeviceName(void) const;
	const CVulkanFunctions*			GetFunctions(void) const;
	VkPhysicalDevice				GetPhysicalDevice(void) const;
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
	bool							CreateTextureLayout(VkDescriptorSetLayout* phLayout);
	bool							CreateTextureSet(VkDescriptorSet* phSet, VkDescriptorPool hPool, VkDescriptorSetLayout hLayout, VkSampler hSampler, VkImageView hView);
	void							Barrier(VkCommandBuffer hCommands, VkImage hImage, VkImageAspectFlags uiAspect, VkImageLayout eFrom, VkImageLayout eTo, VkAccessFlags uiFromAccess, VkAccessFlags uiToAccess, VkPipelineStageFlags uiFromStage, VkPipelineStageFlags uiToStage, uint32 uiLevels = 1);

	bool							CreateTimeline(VkSemaphore* phTimeline);
	void							DestroyTimeline(VkSemaphore hTimeline);
	void							Submitted(SVulkanMark* psMark);
	bool							IsSubmitted(SVulkanMark* psMark);
	bool							IsDone(SVulkanMark* psMark);
	bool							Wait(SVulkanMark* psMark);
	void							DestroyBufferAfter(SVulkanBuffer* psBuffer, SVulkanMark* psMark);
	void							DestroyImageAfter(SVulkanImage* psImage, SVulkanMark* psMark);
	void							DestroyPoolAfter(VkDescriptorPool hPool, SVulkanMark* psMark);
	void							FreeSetAfter(VkDescriptorPool hPool, VkDescriptorSet hSet, SVulkanMark* psMark);
	void							Collect(void);
	size							NumLater(void);

protected:
	bool							ChooseDevice(void);
	bool							CreateDevice(void);
	SVulkanTimeline*				FindTimeline(VkSemaphore hTimeline);
	void							DestroyLater(SVulkanLater* psLater);
	SVulkanLater*					AddLater(SVulkanMark* psMark);
};


#endif // __VULKAN_DEVICE_H__

