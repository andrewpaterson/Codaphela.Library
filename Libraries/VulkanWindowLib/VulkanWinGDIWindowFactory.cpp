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
#include "VulkanCanvas.h"
#include "VulkanWinGDIWindowFactory.h"
#include <vulkan/vulkan_win32.h>


#define VULKAN_PRESENT_TIMER	0x564B  //The timer a present put off is tried again by.


//////////////////////////////////////////////////////////////////////////
//
// On a device of its own.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanWinGDIWindowFactory::Init(CMallocator* pcMallocator, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass)
{
	Init(pcMallocator, hInstance, hPrevInstance, nCmdShow, szWindowClass, OMalloc<CVulkanDevice>());
}


//////////////////////////////////////////////////////////////////////////
//
// On pDevice, which a scene's renderer may share.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanWinGDIWindowFactory::Init(CMallocator* pcMallocator, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass, Ptr<CVulkanDevice> pDevice)
{
	PreInit();

	CWinGDIWindowFactory::Init(pcMallocator, hInstance, hPrevInstance, nCmdShow, szWindowClass);
	mpPainter = OMalloc<CVulkanCanvasPainter>(pDevice);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanWinGDIWindowFactory::Class(void)
{
	CWinGDIWindowFactory::Class();
	M_Pointer(mpPainter);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it has a device that can draw and present.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanWinGDIWindowFactory::IsReady(void)
{
	return mpPainter->IsReady() && mpPainter->GetDevice()->HasSwapchain();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CVulkanCanvasPainter* CVulkanWinGDIWindowFactory::GetPainter(void)
{
	return &mpPainter;
}


//////////////////////////////////////////////////////////////////////////
//
// The device its canvases are on, for the 3D views on its windows to draw
// on (CVulkanDeviceSource); NULL if it isn't ready.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CVulkanWinGDIWindowFactory::GetVulkanDevice(void)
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
CNativeWindow* CVulkanWinGDIWindowFactory::CreateNativeWindow(CWindow* pcWindow)
{
	CVulkanWinGDIWindow*	pcNativeWindow;

	pcNativeWindow = NativeMalloc<CVulkanWinGDIWindow>();
	pcNativeWindow->Init(pcWindow, this, mhInstance, mhPrevInstance, miCmdShow, mszWindowClass.Text());
	return pcNativeWindow;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if the canvas can't be drawn on the device.
//
//////////////////////////////////////////////////////////////////////////
CNativeCanvas* CVulkanWinGDIWindowFactory::CreateNativeCanvas(CCanvas* pcCanvas)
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
void CVulkanWinGDIWindow::Init(CWindow* pcWindow, CVulkanWinGDIWindowFactory* pcWindowFactory, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass)
{
	CWinGDIWindow::Init(pcWindow, pcWindowFactory, hInstance, hPrevInstance, nCmdShow, szWindowClass);
	mcSwapchain.Init(pcWindowFactory->GetPainter());
}


//////////////////////////////////////////////////////////////////////////
//
// The swapchain and surface go before the window they're on.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanWinGDIWindow::Kill(void)
{
	mcSwapchain.Kill();
	CWinGDIWindow::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Taken off the screen, as a dialog that closes: it can be made again,
// and is given another surface then.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanWinGDIWindow::DestroyNativeWindow(void)
{
	mcSwapchain.DestroySurface();
	CWinGDIWindow::DestroyNativeWindow();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanWinGDIWindow::CreateSurface(void)
{
	PFN_vkCreateWin32SurfaceKHR		vkCreateWin32SurfaceKHR;
	VkWin32SurfaceCreateInfoKHR		sCreate;
	VkSurfaceKHR					hSurface;

	vkCreateWin32SurfaceKHR = (PFN_vkCreateWin32SurfaceKHR)mcSwapchain.GetInstanceFunction("vkCreateWin32SurfaceKHR");
	if (vkCreateWin32SurfaceKHR == NULL)
	{
		return false;
	}
	memset(&sCreate, 0, sizeof(sCreate));
	sCreate.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
	sCreate.hinstance = mhInstance;
	sCreate.hwnd = mhWnd;
	if (vkCreateWin32SurfaceKHR(mcSwapchain.GetInstance(), &sCreate, NULL, &hSurface) < 0)
	{
		return false;
	}
	mcSwapchain.SetSurface(hSurface);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// WM_PAINT's: what's been drawn on the canvases, then the window's canvas
// copied into the swapchain's next image and presented.  The paint is
// validated, as nothing is drawn with GDI.  If no image is free the
// present is put off and PresentAgain's timer paints again.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanWinGDIWindow::Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight)
{
	if (mhWnd == NULL)
	{
		return;
	}
	ValidateRect(mhWnd, NULL);
	if (!mcSwapchain.HasSurface())
	{
		CreateSurface();
	}
	if (mcSwapchain.Present(((CVulkanCanvas*)pcNativeCanvas)->GetVulkanImage(), iWidth, iHeight) == VP_PutOff)
	{
		SetTimer(mhWnd, VULKAN_PRESENT_TIMER, VULKAN_PRESENT_RETRY_MILLISECONDS, PresentAgain);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A present put off as no image was free: the window is invalidated, so
// WM_PAINT presents it again.  Windows' timers are coarser than asked for
// (about 15ms), about a frame.
//
//////////////////////////////////////////////////////////////////////////
void CALLBACK CVulkanWinGDIWindow::PresentAgain(HWND hWnd, UINT uiMessage, UINT_PTR uiTimer, DWORD uiTime)
{
	KillTimer(hWnd, uiTimer);
	InvalidateRect(hWnd, NULL, FALSE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CWinGDIWindowFactory> CreateVulkanOrGDIWindowFactory(bool bVulkan, CMallocator* pcMallocator, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass)
{
	Ptr<CVulkanWinGDIWindowFactory>	pVulkanFactory;

	if (bVulkan)
	{
		pVulkanFactory = OMalloc<CVulkanWinGDIWindowFactory>(pcMallocator, hInstance, hPrevInstance, nCmdShow, szWindowClass);
		if (pVulkanFactory->IsReady())
		{
			return pVulkanFactory;
		}
		gcLogger.Warning2(__METHOD__, " There's no Vulkan device that can present to a window: drawing with GDI windows.", NULL);
	}
	return OMalloc<CWinGDIWindowFactory>(pcMallocator, hInstance, hPrevInstance, nCmdShow, szWindowClass);
}

