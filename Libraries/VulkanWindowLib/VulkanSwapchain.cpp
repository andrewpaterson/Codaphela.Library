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
#include <string.h>
#include "BaseLib/Logger.h"
#include "VulkanSwapchain.h"


#define VULKAN_FIND_SWAPCHAIN_INSTANCE(name)	name = (PFN_##name)mcVulkan.GetInstanceFunction(mhInstance, #name);  bResult = bResult && (name != NULL);
#define VULKAN_FIND_SWAPCHAIN_DEVICE(name)		name = (PFN_##name)mcVulkan.vkGetDeviceProcAddr(mhDevice, #name);  bResult = bResult && (name != NULL);


//////////////////////////////////////////////////////////////////////////
//
// Presents through pcPainter's device, once a surface is set.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSwapchain::Init(CVulkanCanvasPainter* pcPainter)
{
	Ptr<CVulkanDevice>	pDevice;

	mpcPainter = pcPainter;
	mcVulkan.Init();
	mhInstance = VK_NULL_HANDLE;
	mhPhysicalDevice = VK_NULL_HANDLE;
	mhDevice = VK_NULL_HANDLE;
	mhQueue = VK_NULL_HANDLE;
	muiQueueFamily = 0;
	mhSurface = VK_NULL_HANDLE;
	mhSwapchain = VK_NULL_HANDLE;
	meFormat = VK_FORMAT_UNDEFINED;
	miWidth = 0;
	miHeight = 0;
	muiImages = 0;
	memset(mahImages, 0, sizeof(mahImages));
	memset(mahRendered, 0, sizeof(mahRendered));
	memset(masAcquired, 0, sizeof(masAcquired));
	mbOutOfDate = false;
	mbFailed = false;
	mbFunctions = false;

	if (mpcPainter->IsReady())
	{
		pDevice = mpcPainter->GetDevice();
		mhPhysicalDevice = pDevice->GetPhysicalDevice();
		mhDevice = pDevice->GetDevice();
		mhQueue = pDevice->GetQueue();
		muiQueueFamily = pDevice->GetQueueFamily();
		mbFunctions = pDevice->HasSwapchain() && gcVulkanInstance.Get(&mcVulkan, &mhInstance) && LoadFunctions();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSwapchain::Kill(void)
{
	DestroySurface();
	mcVulkan.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSwapchain::LoadFunctions(void)
{
	bool	bResult;

	bResult = true;
	VULKAN_FIND_SWAPCHAIN_INSTANCE(vkDestroySurfaceKHR)
	VULKAN_FIND_SWAPCHAIN_INSTANCE(vkGetPhysicalDeviceSurfaceSupportKHR)
	VULKAN_FIND_SWAPCHAIN_INSTANCE(vkGetPhysicalDeviceSurfaceCapabilitiesKHR)
	VULKAN_FIND_SWAPCHAIN_INSTANCE(vkGetPhysicalDeviceSurfaceFormatsKHR)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkCreateSwapchainKHR)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkDestroySwapchainKHR)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkGetSwapchainImagesKHR)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkAcquireNextImageKHR)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkQueuePresentKHR)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkCreateSemaphore)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkDestroySemaphore)
	VULKAN_FIND_SWAPCHAIN_DEVICE(vkQueueWaitIdle)
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance the platform's window makes its surface on, NULL if it
// can't present.
//
//////////////////////////////////////////////////////////////////////////
VkInstance CVulkanSwapchain::GetInstance(void) const
{
	return mbFunctions ? mhInstance : VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// The platform's surface function, as vkCreateWin32SurfaceKHR.
//
//////////////////////////////////////////////////////////////////////////
PFN_vkVoidFunction CVulkanSwapchain::GetInstanceFunction(const char* szName)
{
	return mbFunctions ? mcVulkan.GetInstanceFunction(mhInstance, szName) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The swapchain takes hSurface and destroys it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSwapchain::SetSurface(VkSurfaceKHR hSurface)
{
	VkBool32	bSupported;

	if (!mbFunctions)
	{
		return;
	}
	DestroySurface();
	mhSurface = hSurface;
	bSupported = VK_FALSE;
	if (mhSurface != VK_NULL_HANDLE)
	{
		if ((vkGetPhysicalDeviceSurfaceSupportKHR(mhPhysicalDevice, muiQueueFamily, mhSurface, &bSupported) < 0) || !bSupported)
		{
			Fail("The device's queue can't present to the window.");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSwapchain::HasSurface(void) const
{
	return mhSurface != VK_NULL_HANDLE;
}


//////////////////////////////////////////////////////////////////////////
//
// Before the window it's on is destroyed.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSwapchain::DestroySurface(void)
{
	Destroy();
	if (mhSurface != VK_NULL_HANDLE)
	{
		vkDestroySurfaceKHR(mhInstance, mhSurface, NULL);
		mhSurface = VK_NULL_HANDLE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Said once: after it the window shows nothing.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSwapchain::Fail(const char* szWhat)
{
	if (!mbFailed)
	{
		gcLogger.Error2(__METHOD__, " ", szWhat, NULL);
	}
	mbFailed = true;
}


//////////////////////////////////////////////////////////////////////////
//
// 8 bit BGRA, as the canvases are, so the canvas can be copied: UNORM if
// the surface has it, else sRGB (the bytes are the same, the screen
// shows them as it would UNORM's).
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSwapchain::ChooseFormat(VkSurfaceFormatKHR* psFormat)
{
	VkSurfaceFormatKHR	asFormats[64];
	uint32				uiFormats;
	uint32				i;
	bool				bFound;

	uiFormats = 64;
	if (vkGetPhysicalDeviceSurfaceFormatsKHR(mhPhysicalDevice, mhSurface, &uiFormats, asFormats) < 0)
	{
		return false;
	}
	bFound = false;
	for (i = 0; i < uiFormats; i++)
	{
		if (asFormats[i].format == VULKAN_CANVAS_FORMAT)
		{
			*psFormat = asFormats[i];
			return true;
		}
		if (asFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB)
		{
			*psFormat = asFormats[i];
			bFound = true;
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The swapchain for a window iWidth by iHeight (the surface's size if it
// says), replacing the last.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanSwapchain::Create(int32 iWidth, int32 iHeight)
{
	VkSurfaceCapabilitiesKHR	sCapabilities;
	VkSurfaceFormatKHR			sFormat;
	VkSwapchainCreateInfoKHR	sCreate;
	VkSemaphoreCreateInfo		sSemaphore;
	VkCompositeAlphaFlagBitsKHR	eAlpha;
	uint32						uiImages;
	uint32						i;

	Destroy();
	if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(mhPhysicalDevice, mhSurface, &sCapabilities) < 0)
	{
		Fail("The window's surface couldn't be asked what it can show.");
		return false;
	}
	if (sCapabilities.currentExtent.width != 0xFFFFFFFF)
	{
		iWidth = (int32)sCapabilities.currentExtent.width;
		iHeight = (int32)sCapabilities.currentExtent.height;
	}
	miWidth = iWidth;
	miHeight = iHeight;
	if ((iWidth <= 0) || (iHeight <= 0))
	{
		//Minimised: nothing to present to.
		return true;
	}
	if (!(sCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT))
	{
		Fail("The window's surface can't be copied into.");
		return false;
	}
	if (!ChooseFormat(&sFormat))
	{
		Fail("The window's surface has no 8 bit BGRA format.");
		return false;
	}
	meFormat = sFormat.format;

	eAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
	if (!(sCapabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR))
	{
		eAlpha = (VkCompositeAlphaFlagBitsKHR)(sCapabilities.supportedCompositeAlpha & (~sCapabilities.supportedCompositeAlpha + 1));
	}
	uiImages = sCapabilities.minImageCount + 1;
	if ((sCapabilities.maxImageCount != 0) && (uiImages > sCapabilities.maxImageCount))
	{
		uiImages = sCapabilities.maxImageCount;
	}
	if (uiImages > VULKAN_MAX_SWAPCHAIN_IMAGES)
	{
		uiImages = VULKAN_MAX_SWAPCHAIN_IMAGES;
	}

	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
	sCreate.surface = mhSurface;
	sCreate.minImageCount = uiImages;
	sCreate.imageFormat = sFormat.format;
	sCreate.imageColorSpace = sFormat.colorSpace;
	sCreate.imageExtent.width = (uint32)iWidth;
	sCreate.imageExtent.height = (uint32)iHeight;
	sCreate.imageArrayLayers = 1;
	sCreate.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	sCreate.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
	sCreate.preTransform = sCapabilities.currentTransform;
	sCreate.compositeAlpha = eAlpha;
	sCreate.presentMode = VK_PRESENT_MODE_FIFO_KHR;
	sCreate.clipped = VK_TRUE;
	if (vkCreateSwapchainKHR(mhDevice, &sCreate, NULL, &mhSwapchain) < 0)
	{
		mhSwapchain = VK_NULL_HANDLE;
		Fail("The window's swapchain couldn't be made.");
		return false;
	}

	muiImages = VULKAN_MAX_SWAPCHAIN_IMAGES;
	if (vkGetSwapchainImagesKHR(mhDevice, mhSwapchain, &muiImages, mahImages) < 0)
	{
		muiImages = 0;
		Destroy();
		Fail("The window's swapchain has no images.");
		return false;
	}

	memset(&sSemaphore, 0, sizeof(sSemaphore));
	sSemaphore.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
	for (i = 0; i < muiImages; i++)
	{
		vkCreateSemaphore(mhDevice, &sSemaphore, NULL, &mahRendered[i]);
		vkCreateSemaphore(mhDevice, &sSemaphore, NULL, &masAcquired[i].hSemaphore);
		ClearVulkanMark(&masAcquired[i].sMark);
	}
	mbOutOfDate = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Once the queue has finished with it, presents included.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanSwapchain::Destroy(void)
{
	uint32	i;

	if ((mhSwapchain == VK_NULL_HANDLE) && (mahRendered[0] == VK_NULL_HANDLE))
	{
		return;
	}
	vkQueueWaitIdle(mhQueue);
	for (i = 0; i < VULKAN_MAX_SWAPCHAIN_IMAGES; i++)
	{
		if (mahRendered[i] != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(mhDevice, mahRendered[i], NULL);
			mahRendered[i] = VK_NULL_HANDLE;
		}
		if (masAcquired[i].hSemaphore != VK_NULL_HANDLE)
		{
			vkDestroySemaphore(mhDevice, masAcquired[i].hSemaphore, NULL);
			masAcquired[i].hSemaphore = VK_NULL_HANDLE;
		}
		ClearVulkanMark(&masAcquired[i].sMark);
	}
	if (mhSwapchain != VK_NULL_HANDLE)
	{
		vkDestroySwapchainKHR(mhDevice, mhSwapchain, NULL);
		mhSwapchain = VK_NULL_HANDLE;
	}
	muiImages = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// psCanvas, iWidth by iHeight, the window's canvas, on the screen: what's
// been drawn on the canvases is drawn first.  Put off, with what's drawn
// submitted, if no image is free now.
//
//////////////////////////////////////////////////////////////////////////
EVulkanPresent CVulkanSwapchain::Present(SVulkanCanvasImage* psCanvas, int32 iWidth, int32 iHeight)
{
	VkPresentInfoKHR	sPresent;
	VkResult			eResult;
	uint32				uiImage;
	size				uiTries;
	SVulkanAcquired*	psAcquired;

	if (mbFunctions && (mhSurface == VK_NULL_HANDLE))
	{
		Fail("The window has no surface to present to.");
	}
	if (mbFailed || !mbFunctions)
	{
		mpcPainter->EndFrame();
		return VP_Failed;
	}

	for (uiTries = 0; uiTries < 2; uiTries++)
	{
		if ((mhSwapchain == VK_NULL_HANDLE) || mbOutOfDate || (iWidth != miWidth) || (iHeight != miHeight))
		{
			if (!Create(iWidth, iHeight))
			{
				mpcPainter->EndFrame();
				return VP_Failed;
			}
		}
		if (mhSwapchain == VK_NULL_HANDLE)
		{
			//No area to show.
			mpcPainter->EndFrame();
			return VP_Presented;
		}

		psAcquired = FindAcquired();
		if (psAcquired == NULL)
		{
			//Every image acquired is still being copied into.
			mpcPainter->EndFrame();
			return VP_PutOff;
		}
		eResult = vkAcquireNextImageKHR(mhDevice, mhSwapchain, 0, psAcquired->hSemaphore, VK_NULL_HANDLE, &uiImage);
		if (eResult == VK_ERROR_OUT_OF_DATE_KHR)
		{
			mbOutOfDate = true;
			continue;
		}
		if ((eResult == VK_NOT_READY) || (eResult == VK_TIMEOUT))
		{
			mpcPainter->EndFrame();
			return VP_PutOff;
		}
		if (eResult < 0)
		{
			mpcPainter->EndFrame();
			Fail("The window's swapchain gave no image to draw.");
			return VP_Failed;
		}

		psAcquired->sMark = mpcPainter->GetRecordingMark();
		if (!mpcPainter->EndFrame(psCanvas, mahImages[uiImage], miWidth, miHeight, psAcquired->hSemaphore, mahRendered[uiImage]))
		{
			return VP_Failed;
		}

		memset(&sPresent, 0, sizeof(sPresent));
		sPresent.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
		sPresent.waitSemaphoreCount = 1;
		sPresent.pWaitSemaphores = &mahRendered[uiImage];
		sPresent.swapchainCount = 1;
		sPresent.pSwapchains = &mhSwapchain;
		sPresent.pImageIndices = &uiImage;
		eResult = vkQueuePresentKHR(mhQueue, &sPresent);
		if ((eResult == VK_ERROR_OUT_OF_DATE_KHR) || (eResult == VK_SUBOPTIMAL_KHR))
		{
			mbOutOfDate = true;
			return VP_Presented;
		}
		if (eResult < 0)
		{
			Fail("The window's swapchain couldn't present.");
			return VP_Failed;
		}
		return VP_Presented;
	}
	mpcPainter->EndFrame();
	return VP_Failed;
}


//////////////////////////////////////////////////////////////////////////
//
// A semaphore to acquire an image with: one whose last image's copy is
// done.  NULL if none is.
//
//////////////////////////////////////////////////////////////////////////
SVulkanAcquired* CVulkanSwapchain::FindAcquired(void)
{
	Ptr<CVulkanDevice>	pDevice;
	uint32				i;

	pDevice = mpcPainter->GetDevice();
	for (i = 0; i < muiImages; i++)
	{
		if (pDevice->IsDone(&masAcquired[i].sMark))
		{
			return &masAcquired[i];
		}
	}
	return NULL;
}

