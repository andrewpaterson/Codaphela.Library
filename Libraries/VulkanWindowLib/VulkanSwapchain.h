/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VulkanWindowLib

Codaphela VulkanWindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VulkanWindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VulkanWindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __VULKAN_SWAPCHAIN_H__
#define __VULKAN_SWAPCHAIN_H__
#include "VulkanCanvasPainter.h"


#define VULKAN_MAX_SWAPCHAIN_IMAGES		8


//Design page: Docs/libraries/windowlib/backends.md
//A window's swapchain on a surface the platform's window made (SetSurface, which it then owns).  Present copies the window's
//canvas into the next of its images and presents it, waiting for the screen (FIFO, Q11).  It's made at the first present and
//made again when the window's size isn't its own or the surface says it's out of date; a window with no area presents nothing.
//The surface's images must be 8 bit BGRA, as the canvases are, since the canvas is copied, not drawn.  Not a CObject: the
//native window holds it, and the painter (held by the factory, which outlives its windows) is not held.
class CVulkanSwapchain
{
protected:
	CVulkanCanvasPainter*		mpcPainter;
	CVulkanFunctions			mcVulkan;  //The instance's, and the surface's and swapchain's below.
	VkInstance					mhInstance;
	VkPhysicalDevice			mhPhysicalDevice;
	VkDevice					mhDevice;
	VkQueue						mhQueue;
	uint32						muiQueueFamily;
	VkSurfaceKHR				mhSurface;
	VkSwapchainKHR				mhSwapchain;
	VkFormat					meFormat;
	int32						miWidth;
	int32						miHeight;
	uint32						muiImages;
	VkImage						mahImages[VULKAN_MAX_SWAPCHAIN_IMAGES];
	VkSemaphore					mahRendered[VULKAN_MAX_SWAPCHAIN_IMAGES];  //An image's: signalled when it's ready to present.
	VkSemaphore					mhAcquired;
	bool						mbOutOfDate;
	bool						mbFailed;  //It can't present on this surface; said once.
	bool						mbFunctions;  //Found.

	PFN_vkDestroySurfaceKHR							vkDestroySurfaceKHR;
	PFN_vkGetPhysicalDeviceSurfaceSupportKHR		vkGetPhysicalDeviceSurfaceSupportKHR;
	PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR	vkGetPhysicalDeviceSurfaceCapabilitiesKHR;
	PFN_vkGetPhysicalDeviceSurfaceFormatsKHR		vkGetPhysicalDeviceSurfaceFormatsKHR;
	PFN_vkCreateSwapchainKHR						vkCreateSwapchainKHR;
	PFN_vkDestroySwapchainKHR						vkDestroySwapchainKHR;
	PFN_vkGetSwapchainImagesKHR						vkGetSwapchainImagesKHR;
	PFN_vkAcquireNextImageKHR						vkAcquireNextImageKHR;
	PFN_vkQueuePresentKHR							vkQueuePresentKHR;
	PFN_vkCreateSemaphore							vkCreateSemaphore;
	PFN_vkDestroySemaphore							vkDestroySemaphore;
	PFN_vkQueueWaitIdle								vkQueueWaitIdle;

public:
	void	Init(CVulkanCanvasPainter* pcPainter);
	void	Kill(void);

	void	SetSurface(VkSurfaceKHR hSurface);
	bool	HasSurface(void) const;
	void	DestroySurface(void);
	bool	Present(SVulkanCanvasImage* psCanvas, int32 iWidth, int32 iHeight);

	VkInstance	GetInstance(void) const;
	PFN_vkVoidFunction	GetInstanceFunction(const char* szName);

protected:
	bool	LoadFunctions(void);
	bool	Create(int32 iWidth, int32 iHeight);
	void	Destroy(void);
	bool	ChooseFormat(VkSurfaceFormatKHR* psFormat);
	void	Fail(const char* szWhat);
};


#endif // __VULKAN_SWAPCHAIN_H__

