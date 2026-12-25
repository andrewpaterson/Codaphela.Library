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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/InputTimes.h"
#include "VulkanCanvas.h"
#include "VulkanX11WindowFactory.h"
//After the library's headers: Xlib.h defines Bool, which StandardLib names a class.
#include <X11/Xlib.h>
#include <vulkan/vulkan_xlib.h>


//////////////////////////////////////////////////////////////////////////
//
// On a device of its own.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11WindowFactory::Init(CMallocator* pcMallocator, const char* szDisplayName)
{
	Init(pcMallocator, szDisplayName, OTMalloc<CVulkanDevice>());
}


//////////////////////////////////////////////////////////////////////////
//
// On pDevice, which a scene's renderer may share.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11WindowFactory::Init(CMallocator* pcMallocator, const char* szDisplayName, Ptr<CVulkanDevice> pDevice)
{
	PreInit();
	CX11WindowFactory::Init(pcMallocator, szDisplayName);
	mpPainter = OTMalloc<CVulkanCanvasPainter>(pDevice);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11WindowFactory::Class(void)
{
	CX11WindowFactory::Class();
	M_Pointer(mpPainter);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it has the display and a device that can draw and present.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanX11WindowFactory::IsReady(void)
{
	return IsOpen() && mpPainter->IsReady() && mpPainter->GetDevice()->HasSwapchain();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CVulkanCanvasPainter* CVulkanX11WindowFactory::GetPainter(void)
{
	return &mpPainter;
}


//////////////////////////////////////////////////////////////////////////
//
// The device its canvases are on, for the 3D views on its windows to draw
// on (CVulkanDeviceSource); NULL if it isn't ready.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CVulkanX11WindowFactory::GetVulkanDevice(void)
{
	if (!mpPainter->IsReady())
	{
		return NULL;
	}
	return mpPainter->GetDevice();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CNativeWindow* CVulkanX11WindowFactory::CreateNativeWindow(CWindow* pcWindow)
{
	CVulkanX11Window*	pcNativeWindow;

	pcNativeWindow = NativeMalloc<CVulkanX11Window>();
	pcNativeWindow->Init(pcWindow, this);
	return pcNativeWindow;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if the canvas can't be drawn on the device.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each window system's factory makes its canvas with its own painter.
CNativeCanvas* CVulkanX11WindowFactory::CreateNativeCanvas(CCanvas* pcCanvas)
{
	CVulkanCanvas*	pcNativeCanvas;

	pcNativeCanvas = NativeMalloc<CVulkanCanvas>();
	pcNativeCanvas->Init(pcCanvas, this, &mpPainter);
	if (!pcNativeCanvas->CreateNativeCanvas())
	{
		DestroyNativeCanvas(pcNativeCanvas);
		return NULL;
	}
	return pcNativeCanvas;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11Window::Init(CWindow* pcWindow, CVulkanX11WindowFactory* pcWindowFactory)
{
	CX11Window::Init(pcWindow, pcWindowFactory);
	mcSwapchain.Init(pcWindowFactory->GetPainter());
	mbThroughX11 = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The swapchain and surface go before the window they're on.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11Window::Kill(void)
{
	mcSwapchain.Kill();
	CX11Window::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Taken off the screen, as a dialog that closes: it can be made again,
// and is given another surface then.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11Window::DestroyNativeWindow(void)
{
	mcSwapchain.DestroySurface();
	CX11Window::DestroyNativeWindow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanX11Window::CreateSurface(void)
{
	PFN_vkCreateXlibSurfaceKHR		vkCreateXlibSurfaceKHR;
	VkXlibSurfaceCreateInfoKHR		sCreate;
	VkSurfaceKHR					hSurface;
	CX11WindowFactory*				pcFactory;

	vkCreateXlibSurfaceKHR = (PFN_vkCreateXlibSurfaceKHR)mcSwapchain.GetInstanceFunction("vkCreateXlibSurfaceKHR");
	if (vkCreateXlibSurfaceKHR == NULL)
	{
		return false;
	}
	pcFactory = (CX11WindowFactory*)mpcWindowFactory;
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR;
	sCreate.dpy = pcFactory->GetDisplay();
	sCreate.window = (Window)mulWindow;
	if (vkCreateXlibSurfaceKHR(mcSwapchain.GetInstance(), &sCreate, NULL, &hSurface) < 0)
	{
		return false;
	}
	mcSwapchain.SetSurface(hSurface);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What's been drawn on the canvases, then the window's canvas copied into
// the swapchain's next image and presented: still pending if that was put
// off.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11Window::Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight)
{
	EVulkanPresent	ePresent;

	mbPresentPending = false;
	mbPresentArea = false;
	if (mulWindow == 0)
	{
		return;
	}
	if (mbThroughX11)
	{
		PresentThroughX11(pcNativeCanvas, iWidth, iHeight);
		return;
	}
	if (!mcSwapchain.HasSurface())
	{
		CreateSurface();
	}
	ePresent = mcSwapchain.Present(((CVulkanCanvas*)pcNativeCanvas)->GetVulkanImage(), iWidth, iHeight);
	if (ePresent == VP_Presented)
	{
		InputTimesRecord("present", "vulkan", 1);
	}
	else if (ePresent == VP_PutOff)
	{
		//No image was free: the factory's wait tries it again soon (X11_PRESENT_RETRY_MILLISECONDS).
		InputTimesRecord("putoff", "vulkan", 1);
		mbPresentPending = true;
	}
	else if (ePresent == VP_Failed)
	{
		gcLogger.Warning2(__METHOD__, " The window can't present through Vulkan: its canvas is read back and put in the window through X11.", NULL);
		mbThroughX11 = true;
		mcSwapchain.DestroySurface();
		PresentThroughX11(pcNativeCanvas, iWidth, iHeight);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas read back from the device (waiting for it) and put in the
// window as an X11Lib window's is.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11Window::PresentThroughX11(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight)
{
	Ptr<CImage>	pImage;
	SInt32Vec2	sSize;

	pImage = ((CVulkanCanvas*)pcNativeCanvas)->ReadPixels(NULL);
	if (pImage.IsNull())
	{
		return;
	}
	sSize.Init((int32)pImage->GetWidth(), (int32)pImage->GetHeight());
	if (pImage->GetByteSize() != (lsize)sSize.x * (lsize)sSize.y * 4)
	{
		gcLogger.Error2(__METHOD__, " The window's canvas isn't four bytes a pixel, as X11 shows it.", NULL);
		return;
	}
	PutPixels((uint8*)pImage->GetData(), sSize, 0, 0, iWidth, iHeight);
}


//////////////////////////////////////////////////////////////////////////
//
// The swapchain's images take turns, so each present is of the whole
// canvas (Vulkan.txt Q14).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanX11Window::SignalPresentArea(CInt32Rect* pcArea)
{
	SignalPresent();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CX11WindowFactory> CreateVulkanOrX11WindowFactory(bool bVulkan, CMallocator* pcMallocator, const char* szDisplayName)
{
	Ptr<CVulkanX11WindowFactory>	pVulkanFactory;

	if (bVulkan)
	{
		pVulkanFactory = OTMalloc<CVulkanX11WindowFactory>(pcMallocator, szDisplayName);
		if (pVulkanFactory->IsReady())
		{
			return pVulkanFactory;
		}
		gcLogger.Warning2(__METHOD__, " There's no Vulkan device that can present to a window: drawing with X11Lib's windows.", NULL);
	}
	return OTMalloc<CX11WindowFactory>(pcMallocator, szDisplayName);
}

