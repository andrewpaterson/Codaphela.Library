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
#ifndef __VULKAN_TARGET_H__
#define __VULKAN_TARGET_H__
#include "StandardLib/Pointer.h"
#include "VulkanDevice.h"


//Where something drawn on the device goes: an image, the layout it's in and its size; and the command buffer to record the
//drawing into, with the mark (SVulkanMark) of the submit that will send it.
struct SVulkanTarget
{
	VkImage			hImage;
	VkImageLayout	eLayout;
	int32			iWidth;
	int32			iHeight;
	VkCommandBuffer	hCommands;
	SVulkanMark		sMark;
};


//Design page: Docs/libraries/windowlib/backends.md
//An image on a device that something else drawing on the device can draw into, as a 3D scene draws into a Vulkan native canvas
//(VulkanWindowLib's CVulkanCanvas).  BeginTarget gives the image as it is then and the command buffer what's drawn on it so far
//is recorded in (outside any rendering), so the drawing goes in the same submit (Vulkan.txt Q18), which the target sends later
//without waiting; whatever draws into it records there, moves the image out of the layout it was in, and says with EndTarget
//the layout it left it in.  Nothing else is recorded between the two.  False from BeginTarget, and no EndTarget, if there's no
//image to draw into.
class CVulkanTarget
{
public:
	virtual Ptr<CVulkanDevice>	GetTargetDevice(void) = 0;
	virtual bool				BeginTarget(SVulkanTarget* psTarget) = 0;
	virtual void				EndTarget(VkImageLayout eLayout) = 0;
};


#endif // __VULKAN_TARGET_H__
