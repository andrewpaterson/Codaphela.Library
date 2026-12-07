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
#ifndef __VULKAN_WIN_GDI_WINDOW_FACTORY_H__
#define __VULKAN_WIN_GDI_WINDOW_FACTORY_H__
#include "WinGdiLib/WinGDIWindowFactory.h"
#include "WinGdiLib/WinGDIWindow.h"
#include "VulkanLib/VulkanDeviceSource.h"
#include "VulkanCanvasPainter.h"
#include "VulkanSwapchain.h"


//Design page: Docs/libraries/windowlib/backends.md
//Windows' windows (WinGdiLib's: their messages, input and clipboard) on Vulkan canvases, each window presenting its canvas
//through a swapchain on its client area instead of through GDI.  IsReady is false without a Vulkan device that can present,
//and a program then makes a CWinGDIWindowFactory instead.
class CVulkanWinGDIWindowFactory : public CWinGDIWindowFactory, public CVulkanDeviceSource
{
CONSTRUCTABLE(CVulkanWinGDIWindowFactory);
DESTRUCTABLE(CVulkanWinGDIWindowFactory);
protected:
	Ptr<CVulkanCanvasPainter>	mpPainter;

public:
	void						Init(CMallocator* pcMallocator, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass);
	void						Init(CMallocator* pcMallocator, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass, Ptr<CVulkanDevice> pDevice);
	void						Class(void) override;

	bool						IsReady(void);
	CVulkanCanvasPainter*		GetPainter(void);
	Ptr<CVulkanDevice>			GetVulkanDevice(void) override;

	CNativeWindow*				CreateNativeWindow(CWindow* pcWindow) override;
	CNativeCanvas*				CreateNativeCanvas(CCanvas* pcCanvas) override;
};


//A Windows window whose canvas is a Vulkan canvas, shown through a swapchain made on its window at its first present.  If the
//swapchain fails (a device that can't present to this window, say over a remote desktop) the canvas is read back and shown
//through GDI from then on (Vulkan.txt Q19).
class CVulkanWinGDIWindow : public CWinGDIWindow
{
CONSTRUCTABLE(CVulkanWinGDIWindow);
protected:
	CVulkanSwapchain	mcSwapchain;
	bool				mbThroughGDI;

public:
	void	Init(CWindow* pcWindow, CVulkanWinGDIWindowFactory* pcWindowFactory, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass);
	void	Kill(void) override;

	void	Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight) override;
	void	DestroyNativeWindow(void) override;

protected:
	bool	CreateSurface(void);
	void	PresentThroughGDI(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight);
	static void CALLBACK	PresentAgain(HWND hWnd, UINT uiMessage, UINT_PTR uiTimer, DWORD uiTime);
};


//A program's windows: on Vulkan (CVulkanWinGDIWindowFactory) if bVulkan and there's a device that can present, otherwise GDI's.
Ptr<CWinGDIWindowFactory>	CreateVulkanOrGDIWindowFactory(bool bVulkan, CMallocator* pcMallocator, HINSTANCE hInstance, HINSTANCE hPrevInstance, int nCmdShow, const char* szWindowClass);


#endif // __VULKAN_WIN_GDI_WINDOW_FACTORY_H__

