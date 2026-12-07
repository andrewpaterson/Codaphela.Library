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
#ifndef __VULKAN_DEVICE_SOURCE_H__
#define __VULKAN_DEVICE_SOURCE_H__
#include "StandardLib/Pointer.h"
#include "VulkanDevice.h"


//Design page: Docs/libraries/windowlib/backends.md
//What has a Vulkan device that others drawing for it should share: VulkanWindowLib's window factories, whose canvases are
//on their device, give it to the 3D views on their windows (SceneViewLib's CSceneView), so a scene is drawn on the device its
//canvas is on from the start, made once.  NULL from GetVulkanDevice if it has no device ready.
class CVulkanDeviceSource
{
public:
	virtual Ptr<CVulkanDevice>	GetVulkanDevice(void) = 0;
};


#endif // __VULKAN_DEVICE_SOURCE_H__
