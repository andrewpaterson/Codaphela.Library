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
#ifndef __VULKAN_REF_WINDOW_FACTORY_H__
#define __VULKAN_REF_WINDOW_FACTORY_H__
#include "WinRefLib/WinRefWindowFactory.h"
#include "WinRefLib/WinRefWindow.h"
#include "VulkanLib/VulkanDeviceSource.h"
#include "VulkanCanvasPainter.h"


//Design page: Docs/libraries/windowlib/backends.md
//The reference windows (CWinRefWindowFactory: nothing is shown, the screen is in memory) over Vulkan canvases, so what the
//device draws can be tested beside what CWinRefCanvas draws.  A window's present ends the painter's frame, and reads the
//canvas back only if the screen watches or the frame is saved.  IsReady is false without a Vulkan device.
class CVulkanRefWindowFactory : public CWinRefWindowFactory, public CVulkanDeviceSource
{
CONSTRUCTABLE(CVulkanRefWindowFactory);
DESTRUCTABLE(CVulkanRefWindowFactory);
protected:
	Ptr<CVulkanCanvasPainter>	mpPainter;

public:
	void						Init(CMallocator* pcMallocator, int32 iWidth, int32 iHeight, char* szImagePath);
	void						Init(CMallocator* pcMallocator, int32 iWidth, int32 iHeight, char* szImagePath, Ptr<CVulkanDevice> pDevice);
	void						Class(void) override;

	bool						IsReady(void);
	CVulkanCanvasPainter*		GetPainter(void);
	Ptr<CVulkanDevice>			GetVulkanDevice(void) override;

	CNativeWindow*				CreateNativeWindow(CWindow* pcWindow) override;
	CNativeCanvas*				CreateNativeCanvas(CCanvas* pcCanvas) override;
};


//A reference window whose canvas is a Vulkan canvas.
class CVulkanRefWindow : public CWinRefWindow
{
CONSTRUCTABLE(CVulkanRefWindow);
public:
	void			Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight) override;

protected:
	Ptr<CImage>		GetPresentImage(CNativeCanvas* pcNativeCanvas) override;
};


#endif // __VULKAN_REF_WINDOW_FACTORY_H__

