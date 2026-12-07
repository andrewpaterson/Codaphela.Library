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
#ifndef __VULKAN_SUBMITTER_H__
#define __VULKAN_SUBMITTER_H__
#include "VulkanDevice.h"


#define VULKAN_MAX_COMMAND_BUFFERS	3  //Submits a submitter has being drawn before the next waits for the oldest (frames in flight).


//Design page: Docs/libraries/windowlib/backends.md
//What records work for a device's queue and submits it without waiting for it (Vulkan.txt Q15): a command pool, a few command
//buffers taken in turn, and a timeline semaphore each submit signals with the next value, so its mark (SVulkanMark) says when
//it's been drawn.  Begin gives the command buffer to record into, one whose last submit is done; with VULKAN_MAX_COMMAND_BUFFERS
//all still being drawn it waits for the oldest, the only wait.  Submit sends what's recorded, after a binary semaphore if
//given and signalling another if given (a swapchain's), then has the device destroy what was waiting for a mark that's done.
//GetRecordingMark is the mark what's being recorded, or will be next, has once it's submitted.  Not a CObject: what holds it
//holds the device, and Kill waits for what was submitted.
class CVulkanSubmitter
{
protected:
	CVulkanDevice*				mpcDevice;
	const CVulkanFunctions*		mpcVulkan;
	VkDevice					mhDevice;
	VkCommandPool				mhPool;
	VkSemaphore					mhTimeline;
	VkCommandBuffer				mahCommands[VULKAN_MAX_COMMAND_BUFFERS];
	uint64						mauiValues[VULKAN_MAX_COMMAND_BUFFERS];  //What each one's last submit signals, 0 for none.
	uint32						muiCommands;  //Made.
	int32						miRecording;  //Into which, -1 for none.
	uint64						muiSubmitted;  //The value the last submit signals.

public:
	bool				Init(CVulkanDevice* pcDevice);
	void				Kill(void);

	VkCommandBuffer		Begin(void);
	bool				IsRecording(void) const;
	VkCommandBuffer		GetCommands(void) const;
	bool				Submit(void);
	bool				Submit(VkSemaphore hWait, VkPipelineStageFlags uiWaitStage, VkSemaphore hSignal);
	SVulkanMark			GetRecordingMark(void) const;
	SVulkanMark			GetLastMark(void) const;
	bool				Wait(void);
	uint64				NumSubmits(void) const;
};


#endif // __VULKAN_SUBMITTER_H__
