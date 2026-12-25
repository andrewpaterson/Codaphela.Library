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
#ifndef __VULKAN_CANVAS_H__
#define __VULKAN_CANVAS_H__
#include "WindowLib/NativeCanvas.h"
#include "VulkanLib/VulkanTarget.h"
#include "VulkanCanvasPainter.h"


//Design page: Docs/libraries/windowlib/backends.md
//A native canvas whose pixels are an image on a Vulkan device, drawn by recording its calls into the painter's commands as
//quads.  It draws what CWinRefCanvas draws, within one in each channel: boxes and pixels replace (multiplied by their opacity
//on a transparent canvas), cels blend straight over, a transparent canvas is drawn premultiplied over and an opaque one copied,
//an image is copied.  Images and cels are drawn from textures of their images, uploaded again when an image's change stamp
//moves.  Maps are blitted on the CPU onto the painter's overlay, as onto a transparent canvas, then drawn premultiplied over.
//BeginPixels lends an image in the canvas's format (the canvas holds it: SetImage), and EndPixels uploads the area lent.
//Only canvases with 8 bit colour channels can be made.
//
//It's a target (CVulkanTarget) a scene drawn on the same device is copied into, with no CPU: SceneViewLib's CSceneCanvasDraw
//finds it as its canvas's native canvas.
class CVulkanCanvas : public CNativeCanvas, public CVulkanTarget
{
CONSTRUCTABLE(CVulkanCanvas);
protected:
	CVulkanCanvasPainter*	mpcPainter;  //The factory's.
	SVulkanCanvasImage		msImage;
	CInt32Rect				mcLent;

public:
	void					Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory, CVulkanCanvasPainter* pcPainter);
	void					Kill(void) override;

	bool					CreateNativeCanvas(void) override;

	Ptr<CImage>				BeginPixels(CInt32Rect* pcArea) override;
	void					EndPixels(void) override;
	Ptr<CImage>				ReadPixels(CInt32Rect* pcArea) override;

	void					CopyCanvas(CNativeCanvas* pcSourceCanvas) override;
	void					Clear(void) override;
	void					Clear(CInt32Rect* pcRect) override;

	void					DrawBox(CInt32Rect* pcRect, bool bFilled, ARGB32 sColour) override;
	void					DrawPixel(int iX, int iY, ARGB32 sColour) override;
	void					DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip) override;
	bool					DrawCel(int iX, int iY, Ptr<CImageCel> pSource, CInt32Rect* pcClip) override;
	bool					DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pSource, CInt32Rect* pcClip) override;
	bool					DrawMaps(Ptr<CMaps> pMaps, CInt32Rect* pcClip) override;
	void					DrawImage(int iX, int iY, Ptr<CImage> pSource) override;

	SVulkanCanvasImage*		GetVulkanImage(void);

	Ptr<CVulkanDevice>		GetTargetDevice(void) override;
	bool					BeginTarget(SVulkanTarget* psTarget) override;
	void					EndTarget(VkImageLayout eLayout) override;

protected:
	void					DrawRect(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, ARGB32 sColour);
	bool					CanBlit(Ptr<CImage> pSource);
	bool					ClipToCanvas(CInt32Rect* pcRect, CInt32Rect* pcClip);
	void					DrawCelQuad(SVulkanCanvasQuad* psQuad, Ptr<CImage> pImage, CSubImage* pcSubImage);
	void					InitQuad(SVulkanCanvasQuad* psQuad, CInt32Rect* pcRect);
};


#endif // __VULKAN_CANVAS_H__

