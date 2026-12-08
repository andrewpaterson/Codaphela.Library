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
#ifndef __VULKAN_CANVAS_PAINTER_H__
#define __VULKAN_CANVAS_PAINTER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashMapPrimitiveTemplate.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "StandardLib/ArrayWeakObject.h"  //After Pointer.h, which it needs.
#include "SupportLib/ColourFormat.h"
#include "SupportLib/Image.h"
#include "SupportLib/Int32Rect.h"
#include "VulkanLib/VulkanDevice.h"
#include "VulkanLib/VulkanStaging.h"
#include "VulkanLib/VulkanSubmitter.h"


#define VULKAN_CANVAS_FORMAT			VK_FORMAT_B8G8R8A8_UNORM  //Every canvas and texture: blue, green, red then opacity bytes.


//How a quad's pixels are put on the canvas.
enum EVulkanCanvasBlend
{
	VCB_Replace,				//The quad's colour and opacity, whatever was there.
	VCB_StraightOver,			//A colour not multiplied by its opacity, over the canvas: as CImageBlitter blends a cel.
	VCB_PremultipliedOver,		//A colour multiplied by its opacity, over the canvas: as BlendPremultipliedImage.
	NUM_VULKAN_CANVAS_BLENDS
};


//An image on the device a canvas draws into or a quad samples, the layout it was last left in, and the descriptor set
//that samples it (made the first time it's sampled).
struct SVulkanCanvasImage
{
	SVulkanImage			sImage;
	VkImageLayout			eLayout;
	int32					iWidth;
	int32					iHeight;
	VkDescriptorPool		hPool;
	VkDescriptorSet			hSet;
};


//A CImage's pixels on the device, as at its change stamp.  A spare's image is the one it last held, which may be freed.
struct SVulkanCanvasTexture
{
	SVulkanCanvasImage		sImage;
	CEmbeddedObject*		pcImage;  //Its key in the slots map: not used but to compare.
	uint64					uiChangeStamp;
	uint64					uiLastSubmit;  //The submit it was last drawn before, or a spare's that it was put by before.
};


//What a quad's shaders are given (push constants).  A textured quad's pixel x, y samples the texel
//aiSource + ((2 * (x - aiOrigin) + 1) * aiFull) / (2 * aiSized), as CSizingImageBlitterSize does, so aiFull and aiSized are
//1, 1 when it isn't sized; a texel outside aiValid isn't drawn.  Laid out as the shaders' block (std430).
struct SVulkanCanvasQuad
{
	int32		aiRect[4];		//The canvas pixels drawn: left, top, right and bottom, right and bottom exclusive.
	int32		aiTarget[2];	//The canvas's width and height.
	int32		aiOrigin[2];
	int32		aiFull[2];
	int32		aiSized[2];
	int32		aiSource[2];
	int32		aiPad[2];
	int32		aiValid[4];		//Left, top, right and bottom, right and bottom exclusive.
	float32		afColour[4];	//A solid quad's red, green, blue and opacity.
};


typedef CArrayTemplate<SVulkanCanvasTexture>				CArrayVulkanCanvasTexture;
typedef CHashMapPrimitiveTemplate<CEmbeddedObject*, size>	CMapVulkanTextureSlots;


//Design page: Docs/libraries/windowlib/backends.md
//Everything a factory's Vulkan canvases share on their device: the pipelines that draw a canvas's quads, the command buffer
//they're recorded into, in the order the canvases are drawn, the textures of the images drawn on them, and the memory pixels
//are uploaded through.  A canvas is drawn into between BeginRendering and EndRendering on it, which the painter does as
//the canvas drawn on changes; an image is moved between the layouts its uses need with a barrier, outside rendering.
//Submit sends what's recorded to the device without waiting for it (CVulkanSubmitter: a few command buffers in turn, Vulkan.txt
//Q15); EndFrame does too.  A texture holds its image weakly (WeakReferencesPlan.txt): once the image is freed the texture is
//put by as a spare, which a new image of the same size takes, so a drawer making a new image each paint costs an upload, not
//a new image on the device; spares and the textures of images not drawn for a while are destroyed.  A window's EndFrame
//copies its canvas into the swapchain's image as well.  Only ReadBack waits, for the pixels.  What a submit still being drawn
//may use, an image or the memory pixels were uploaded through (CVulkanStaging), is kept until its mark is done.
class CVulkanCanvasPainter : public CObject
{
CONSTRUCTABLE(CVulkanCanvasPainter);
DESTRUCTABLE(CVulkanCanvasPainter);
protected:
	Ptr<CVulkanDevice>			mpDevice;
	CVulkanFunctions			mcVulkan;
	VkDevice					mhDevice;
	CVulkanSubmitter			mcSubmitter;
	VkCommandBuffer				mhCommands;  //The submitter's being recorded, while mbRecording.
	VkDescriptorSetLayout		mhTextureLayout;
	VkPipelineLayout			mhPipelineLayout;
	VkSampler					mhSampler;
	VkPipeline					ahTexturedPipelines[NUM_VULKAN_CANVAS_BLENDS];
	VkPipeline					mhSolidPipeline;
	bool						mbReady;

	bool						mbRecording;
	SVulkanCanvasImage*			mpsTarget;  //Being drawn into, between BeginRendering and EndRendering; NULL if none.
	VkPipeline					mhBoundPipeline;

	CVulkanStaging				mcStaging;
	SVulkanBuffer				msReadBack;
	CArrayWeakObject			maTextureImages;  //The CImage of the texture at the same index in masTextures, NULL once freed.
	CArrayVulkanCanvasTexture	masTextures;
	CMapVulkanTextureSlots		mcTextureSlots;  //A CImage's index in masTextures; it may be a freed image's.
	CArrayVulkanCanvasTexture	masSpareTextures;  //Oldest first.
	uint64						muiTexturesMade;
	Ptr<CImage>					mpOverlay;   //What maps are blitted onto before they're drawn on a canvas (CVulkanCanvas::DrawMaps).
	SVulkanCanvasImage			msOverlay;   //The overlay on the device.

public:
	void					Init(Ptr<CVulkanDevice> pDevice);
	void					Class(void) override;
	void					Free(void) override;

	bool					IsReady(void) const;
	Ptr<CVulkanDevice>		GetDevice(void);

	bool					CreateCanvasImage(SVulkanCanvasImage* psImage, int32 iWidth, int32 iHeight);
	void					DestroyCanvasImage(SVulkanCanvasImage* psImage);

	void					DrawSolid(SVulkanCanvasImage* psTarget, CInt32Rect* pcRect, float32 fRed, float32 fGreen, float32 fBlue, float32 fOpacity);
	void					DrawTextured(SVulkanCanvasImage* psTarget, SVulkanCanvasImage* psSource, EVulkanCanvasBlend eBlend, SVulkanCanvasQuad* psQuad);
	SVulkanCanvasImage*		GetTexture(Ptr<CImage> pImage);
	bool					Upload(SVulkanCanvasImage* psDest, Ptr<CImage> pSource, CInt32Rect* pcRect, int32 iDestX, int32 iDestY);
	Ptr<CImage>				ReadBack(SVulkanCanvasImage* psSource, CInt32Rect* pcRect, CColourFormatHelper* pcFormat);
	Ptr<CImage>				GetOverlay(int32 iWidth, int32 iHeight, EColourFormat eFormat, EColourOrder eOrder);
	SVulkanCanvasImage*		GetOverlayImage(void);

	void					EndRendering(void);
	bool					Submit(void);
	bool					Submit(VkSemaphore hWait, VkSemaphore hSignal);
	bool					EndFrame(void);
	bool					EndFrame(SVulkanCanvasImage* psCanvas, VkImage hImage, int32 iWidth, int32 iHeight, VkSemaphore hAcquired, VkSemaphore hRendered);
	SVulkanMark				GetRecordingMark(void) const;
	VkCommandBuffer			BeginTargetCommands(void);
	void					EndTargetCommands(void);
	SVulkanMark				GetLastMark(void) const;
	bool					WaitForDevice(void);
	uint64					NumSubmits(void) const;
	size					NumTextures(void);
	size					NumSpareTextures(void);
	uint64					NumTexturesMade(void) const;
	void					Barrier(SVulkanCanvasImage* psImage, VkImageLayout eLayout);
	void					TransferBarrier(SVulkanCanvasImage* psImage, VkImageLayout eLayout);

protected:
	bool					CreatePipelines(void);
	VkPipeline				CreatePipeline(VkShaderModule hVertex, VkShaderModule hFragment, EVulkanCanvasBlend eBlend);
	bool					CreateDescriptorSet(SVulkanCanvasImage* psImage);
	void					BeginRecording(void);
	void					BeginRendering(SVulkanCanvasImage* psTarget);
	void					BindPipeline(VkPipeline hPipeline);
	void*					StageBytes(VkDeviceSize uiBytes, VkBuffer* phBuffer, VkDeviceSize* puiOffset);
	void					EvictTextures(void);
	void					DestroyTexture(SVulkanCanvasTexture* psTexture);
	bool					TakeTexture(SVulkanCanvasTexture* psTexture, int32 iWidth, int32 iHeight);
	void					PutBySpare(SVulkanCanvasTexture* psTexture);
	void					RemoveTexture(size uiSlot);
	void					RetireFreedTextures(void);
};


void	ConvertToVulkanPixels(Ptr<CImage> pSource, CInt32Rect* pcRect, uint8* puiDest, size uiDestRowBytes);
void	ConvertFromVulkanPixels(uint8* puiSource, size uiSourceRowBytes, Ptr<CImage> pDest);
bool	IsVulkanConvertible(Ptr<CImage> pImage);


#endif // __VULKAN_CANVAS_PAINTER_H__

