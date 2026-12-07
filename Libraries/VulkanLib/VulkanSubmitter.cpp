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
#include "VulkanSubmitter.h"


//////////////////////////////////////////////////////////////////////////
//
// False, with nothing to submit to, if there's no device ready or the
// pool or the timeline can't be made.  Kill it either way.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSubmitter::Init(CVulkanDevice* pcDevice)
{
	VkCommandPoolCreateInfo		sPool;

	mpcDevice = pcDevice;
	mpcVulkan = NULL;
	mhDevice = VK_NULL_HANDLE;
	mhPool = VK_NULL_HANDLE;
	mhTimeline = VK_NULL_HANDLE;
	memset(mahCommands, 0, sizeof(mahCommands));
	memset(mauiValues, 0, sizeof(mauiValues));
	muiCommands = 0;
	miRecording = -1;
	muiSubmitted = 0;
	if ((pcDevice == NULL) || !pcDevice->IsReady())
	{
		return false;
	}
	mpcVulkan = pcDevice->GetFunctions();
	mhDevice = pcDevice->GetDevice();

	memset(&sPool, 0, sizeof(sPool));
	sPool.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	sPool.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
	sPool.queueFamilyIndex = pcDevice->GetQueueFamily();
	if (mpcVulkan->vkCreateCommandPool(mhDevice, &sPool, NULL, &mhPool) < 0)
	{
		mhPool = VK_NULL_HANDLE;
		return false;
	}
	return pcDevice->CreateTimeline(&mhTimeline);
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for what was submitted; what's recorded and not submitted is
// dropped.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSubmitter::Kill(void)
{
	if (mhDevice == VK_NULL_HANDLE)
	{
		return;
	}
	Wait();
	if (mhTimeline)
	{
		mpcDevice->DestroyTimeline(mhTimeline);
		mhTimeline = VK_NULL_HANDLE;
	}
	if (mhPool)
	{
		mpcVulkan->vkDestroyCommandPool(mhDevice, mhPool, NULL);
		mhPool = VK_NULL_HANDLE;
	}
	muiCommands = 0;
	miRecording = -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The command buffer being recorded, begun on one whose last submit is
// done, or a new one; with all VULKAN_MAX_COMMAND_BUFFERS still being
// drawn, once the oldest is.  VK_NULL_HANDLE if none can be made.
//
//////////////////////////////////////////////////////////////////////////
VkCommandBuffer CVulkanSubmitter::Begin(void)
{
	VkCommandBufferAllocateInfo	sAllocate;
	VkCommandBufferBeginInfo	sBegin;
	SVulkanMark					sMark;
	uint32						i;
	int32						iOldest;

	if (miRecording >= 0)
	{
		return mahCommands[miRecording];
	}
	if (mhPool == VK_NULL_HANDLE)
	{
		return VK_NULL_HANDLE;
	}

	iOldest = -1;
	sMark.hTimeline = mhTimeline;
	for (i = 0; i < muiCommands; i++)
	{
		sMark.uiValue = mauiValues[i];
		if (mpcDevice->IsDone(&sMark))
		{
			miRecording = (int32)i;
			break;
		}
		if ((iOldest < 0) || (mauiValues[i] < mauiValues[iOldest]))
		{
			iOldest = (int32)i;
		}
	}
	if ((miRecording < 0) && (muiCommands < VULKAN_MAX_COMMAND_BUFFERS))
	{
		memset(&sAllocate, 0, sizeof(sAllocate));
		sAllocate.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		sAllocate.commandPool = mhPool;
		sAllocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		sAllocate.commandBufferCount = 1;
		if (mpcVulkan->vkAllocateCommandBuffers(mhDevice, &sAllocate, &mahCommands[muiCommands]) >= 0)
		{
			mauiValues[muiCommands] = 0;
			miRecording = (int32)muiCommands;
			muiCommands++;
		}
	}
	if (miRecording < 0)
	{
		if (iOldest < 0)
		{
			return VK_NULL_HANDLE;
		}
		sMark.uiValue = mauiValues[iOldest];
		mpcDevice->Wait(&sMark);
		miRecording = iOldest;
	}

	mpcVulkan->vkResetCommandBuffer(mahCommands[miRecording], 0);
	memset(&sBegin, 0, sizeof(sBegin));
	sBegin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	sBegin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
	mpcVulkan->vkBeginCommandBuffer(mahCommands[miRecording], &sBegin);
	return mahCommands[miRecording];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSubmitter::Submit(void)
{
	return Submit(VK_NULL_HANDLE, 0, VK_NULL_HANDLE);
}


//////////////////////////////////////////////////////////////////////////
//
// Sends what's recorded (begun if nothing is, when there's a semaphore to
// wait on or signal), once hWait is signalled if it isn't NULL, the stages
// uiWaitStage waiting for it; hSignal, if not NULL, is signalled when it's
// drawn, as is the timeline with the next value.  Doesn't wait.  False if
// the device wouldn't take it, which leaves nothing recorded.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSubmitter::Submit(VkSemaphore hWait, VkPipelineStageFlags uiWaitStage, VkSemaphore hSignal)
{
	VkTimelineSemaphoreSubmitInfo	sTimeline;
	VkSubmitInfo					sSubmit;
	VkSemaphore						ahSignal[2];
	uint64_t						auiSignal[2];  //Vulkan's type: uint64 isn't the same type on Linux.
	uint64_t						uiWaitValue;
	uint64							uiValue;
	VkCommandBuffer					hCommands;
	SVulkanMark						sMark;
	bool							bResult;

	if (miRecording < 0)
	{
		if ((hWait == VK_NULL_HANDLE) && (hSignal == VK_NULL_HANDLE))
		{
			return true;
		}
		if (Begin() == VK_NULL_HANDLE)
		{
			return false;
		}
	}
	hCommands = mahCommands[miRecording];
	mpcVulkan->vkEndCommandBuffer(hCommands);

	uiValue = muiSubmitted + 1;
	ahSignal[0] = mhTimeline;
	auiSignal[0] = uiValue;
	ahSignal[1] = hSignal;
	auiSignal[1] = 0;
	uiWaitValue = 0;
	memset(&sTimeline, 0, sizeof(sTimeline));
	sTimeline.sType = VK_STRUCTURE_TYPE_TIMELINE_SEMAPHORE_SUBMIT_INFO;
	sTimeline.signalSemaphoreValueCount = (hSignal != VK_NULL_HANDLE) ? 2 : 1;
	sTimeline.pSignalSemaphoreValues = auiSignal;

	memset(&sSubmit, 0, sizeof(sSubmit));
	sSubmit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	sSubmit.pNext = &sTimeline;
	sSubmit.commandBufferCount = 1;
	sSubmit.pCommandBuffers = &hCommands;
	sSubmit.signalSemaphoreCount = sTimeline.signalSemaphoreValueCount;
	sSubmit.pSignalSemaphores = ahSignal;
	if (hWait != VK_NULL_HANDLE)
	{
		sTimeline.waitSemaphoreValueCount = 1;
		sTimeline.pWaitSemaphoreValues = &uiWaitValue;
		sSubmit.waitSemaphoreCount = 1;
		sSubmit.pWaitSemaphores = &hWait;
		sSubmit.pWaitDstStageMask = &uiWaitStage;
	}
	bResult = mpcVulkan->vkQueueSubmit(mpcDevice->GetQueue(), 1, &sSubmit, VK_NULL_HANDLE) >= 0;
	if (bResult)
	{
		muiSubmitted = uiValue;
		mauiValues[miRecording] = uiValue;
		sMark = GetLastMark();
		mpcDevice->Submitted(&sMark);
	}
	else
	{
		mauiValues[miRecording] = 0;
	}
	miRecording = -1;
	mpcDevice->Collect();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The mark of what's being recorded, or of what's recorded next if
// nothing is: the next submit's.
//
//////////////////////////////////////////////////////////////////////////
SVulkanMark CVulkanSubmitter::GetRecordingMark(void) const
{
	SVulkanMark	sMark;

	sMark.hTimeline = mhTimeline;
	sMark.uiValue = muiSubmitted + 1;
	return sMark;
}


//////////////////////////////////////////////////////////////////////////
//
// The last submit's mark: done if nothing was submitted.
//
//////////////////////////////////////////////////////////////////////////
SVulkanMark CVulkanSubmitter::GetLastMark(void) const
{
	SVulkanMark	sMark;

	sMark.hTimeline = mhTimeline;
	sMark.uiValue = muiSubmitted;
	return sMark;
}


//////////////////////////////////////////////////////////////////////////
//
// Until everything submitted is drawn.  False if the device is lost.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSubmitter::Wait(void)
{
	SVulkanMark	sMark;
	bool		bResult;

	sMark = GetLastMark();
	bResult = mpcDevice->Wait(&sMark);
	mpcDevice->Collect();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSubmitter::IsRecording(void) const
{
	return miRecording >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The command buffer being recorded: VK_NULL_HANDLE if none is.
//
//////////////////////////////////////////////////////////////////////////
VkCommandBuffer CVulkanSubmitter::GetCommands(void) const
{
	return (miRecording >= 0) ? mahCommands[miRecording] : VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CVulkanSubmitter::NumSubmits(void) const
{
	return muiSubmitted;
}
