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
#ifndef __VULKAN_X11_WINDOW_FACTORY_H__
#define __VULKAN_X11_WINDOW_FACTORY_H__
#include "X11Lib/X11WindowFactory.h"
#include "X11Lib/X11Window.h"
#include "VulkanLib/VulkanDeviceSource.h"
#include "VulkanCanvasPainter.h"
#include "VulkanSwapchain.h"


//Design page: Docs/libraries/windowlib/backends.md
//X11's windows (X11Lib's: their events, input and selection) on Vulkan canvases, each window presenting its canvas through a
//swapchain on it (VK_KHR_xlib_surface) instead of putting its pixels to the X server.  IsReady is false without the display
//or a Vulkan device that can present, and a program then makes a CX11WindowFactory instead.
class CVulkanX11WindowFactory : public CX11WindowFactory, public CVulkanDeviceSource
{
CONSTRUCTABLE(CVulkanX11WindowFactory);
DESTRUCTABLE(CVulkanX11WindowFactory);
protected:
	Ptr<CVulkanCanvasPainter>	mpPainter;

public:
	void						Init(CMallocator* pcMallocator, const char* szDisplayName);
	void						Init(CMallocator* pcMallocator, const char* szDisplayName, Ptr<CVulkanDevice> pDevice);
	void						Class(void) override;

	bool						IsReady(void);
	CVulkanCanvasPainter*		GetPainter(void);
	Ptr<CVulkanDevice>			GetVulkanDevice(void) override;

	CNativeWindow*				CreateNativeWindow(CWindow* pcWindow) override;
	CNativeCanvas*				CreateNativeCanvas(CCanvas* pcCanvas) override;
};


//An X11 window whose canvas is a Vulkan canvas, shown through a swapchain made on its window at its first present.  The
//whole canvas is presented each time, so an area signalled is the whole canvas.  If the swapchain fails the canvas is read
//back and put in the window as X11Lib's are from then on (Vulkan.txt Q19).
class CVulkanX11Window : public CX11Window
{
CONSTRUCTABLE(CVulkanX11Window);
protected:
	CVulkanSwapchain	mcSwapchain;
	bool				mbThroughX11;

public:
	void	Init(CWindow* pcWindow, CVulkanX11WindowFactory* pcWindowFactory);
	void	Kill(void);

	using	CNativeWindow::Present;
	void	Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight) override;
	void	SignalPresentArea(CInt32Rect* pcArea) override;
	void	DestroyNativeWindow(void) override;

protected:
	bool	CreateSurface(void);
	void	PresentThroughX11(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight);
};


//A program's windows: on Vulkan (CVulkanX11WindowFactory) if bVulkan and there's a device that can present, otherwise X11Lib's.
Ptr<CX11WindowFactory>	CreateVulkanOrX11WindowFactory(bool bVulkan, CMallocator* pcMallocator, const char* szDisplayName);


#endif // __VULKAN_X11_WINDOW_FACTORY_H__
