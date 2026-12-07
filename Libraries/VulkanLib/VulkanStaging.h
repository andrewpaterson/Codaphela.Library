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
#ifndef __VULKAN_STAGING_H__
#define __VULKAN_STAGING_H__
#include "BaseLib/ArrayTemplate.h"
#include "VulkanDevice.h"


#define VULKAN_STAGING_CHUNK_BYTES	(16 * 1024 * 1024)
#define VULKAN_STAGING_ALIGNMENT	16  //Of each piece staged: enough for any copy from it.


//A buffer the CPU writes and copies on the device read, until the submit that reads it is done.
struct SVulkanStagingChunk
{
	SVulkanBuffer	sBuffer;
	VkDeviceSize	uiUsed;
	SVulkanMark		sMark;  //Of the submit that reads it.
};


typedef CArrayTemplate<SVulkanStagingChunk>	CArrayVulkanStagingChunks;


//Design page: Docs/libraries/windowlib/backends.md
//Memory the CPU writes what a submit copies onto the device from (uploads), kept until that submit is done so the CPU never
//writes what the device may still be reading, and never waits for it either (Vulkan.txt Q15).  It's chunks of the size Init
//gives, or of a piece bigger than that: Stage finds room in a chunk the same submit already reads, else takes a chunk whose
//submit is done, else makes another.  A chunk bigger than the usual goes once its submit is done (Collect), and Kill has the
//device destroy each once its submit is done.  Not a CObject: what holds it holds the device.
class CVulkanStaging
{
protected:
	CVulkanDevice*				mpcDevice;
	CArrayVulkanStagingChunks	masChunks;
	VkDeviceSize				muiChunkBytes;

public:
	void	Init(CVulkanDevice* pcDevice, VkDeviceSize uiChunkBytes = VULKAN_STAGING_CHUNK_BYTES);
	void	Kill(void);

	void*	Stage(VkDeviceSize uiBytes, SVulkanMark* psMark, VkBuffer* phBuffer, VkDeviceSize* puiOffset);
	void	Collect(void);
	size	NumChunks(void);
};


#endif // __VULKAN_STAGING_H__
