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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "VulkanCanvas.h"
#include "VulkanRefWindowFactory.h"


//////////////////////////////////////////////////////////////////////////
//
// On a device of its own.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRefWindowFactory::Init(CMallocator* pcMallocator, int32 iWidth, int32 iHeight, char* szImagePath)
{
	Init(pcMallocator, iWidth, iHeight, szImagePath, OTMalloc<CVulkanDevice>());
}


//////////////////////////////////////////////////////////////////////////
//
// On pDevice, which a scene's renderer may share.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRefWindowFactory::Init(CMallocator* pcMallocator, int32 iWidth, int32 iHeight, char* szImagePath, Ptr<CVulkanDevice> pDevice)
{
	PreInit();

	CWinRefWindowFactory::Init(pcMallocator, iWidth, iHeight, szImagePath);
	mpPainter = OTMalloc<CVulkanCanvasPainter>(pDevice);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRefWindowFactory::Class(void)
{
	CWinRefWindowFactory::Class();
	M_Pointer(mpPainter);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it has a device to draw on.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanRefWindowFactory::IsReady(void)
{
	return mpPainter->IsReady();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CVulkanCanvasPainter* CVulkanRefWindowFactory::GetPainter(void)
{
	return &mpPainter;
}


//////////////////////////////////////////////////////////////////////////
//
// The device its canvases are on, for the 3D views on its windows to draw
// on (CVulkanDeviceSource); NULL if it isn't ready.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CVulkanRefWindowFactory::GetVulkanDevice(void)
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
CNativeWindow* CVulkanRefWindowFactory::CreateNativeWindow(CWindow* pcWindow)
{
	CVulkanRefWindow*	pcNativeWindow;

	pcNativeWindow = NativeMalloc<CVulkanRefWindow>();
	pcNativeWindow->Init(pcWindow, this, &mcWindowBounds, mszImagePath.Text());
	return pcNativeWindow;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if the canvas can't be drawn on the device.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each window system's factory makes its canvas with its own painter.
CNativeCanvas* CVulkanRefWindowFactory::CreateNativeCanvas(CCanvas* pcCanvas)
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
// The frame is ended (drawn) whether or not its pixels are wanted.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanRefWindow::Present(CNativeCanvas* pcNativeCanvas, int32 iWidth, int32 iHeight)
{
	CWinRefWindow::Present(pcNativeCanvas, iWidth, iHeight);
	((CVulkanRefWindowFactory*)GetFactory())->GetPainter()->EndFrame();
}


//////////////////////////////////////////////////////////////////////////
//
// Read back from the device.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CVulkanRefWindow::GetPresentImage(CNativeCanvas* pcNativeCanvas)
{
	return ((CVulkanCanvas*)pcNativeCanvas)->ReadPixels(NULL);
}

