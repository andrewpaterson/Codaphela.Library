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
#include "SupportLib/ColourARGB32.h"
#include "WindowLib/Canvas.h"
#include "VulkanCanvas.h"
#include "StandardLib/Objects.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory, CVulkanCanvasPainter* pcPainter)
{
	CNativeCanvas::Init(pcCanvas, pcWindowFactory);
	mpcPainter = pcPainter;
	memset(&msImage, 0, sizeof(msImage));
	mcLent.Init(0, 0, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Its image goes once what's recorded has been drawn.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::Kill(void)
{
	mpcPainter->DestroyCanvasImage(&msImage);
	SetImage(NULL);
	CNativeCanvas::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image the canvas's size, cleared.  A canvas with no area has none,
// as there's nothing to draw.  False for a canvas whose channels aren't
// 8 bits.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::CreateNativeCanvas(void)
{
	SInt32Vec2	sSize;

	sSize = mpcCanvas->GetNativeSize();
	if (mpcCanvas->GetColourBits() != CRGB_24bit)
	{
		gcLogger.Error2(__METHOD__, " A Vulkan canvas's colour channels must be 8 bits.", NULL);
		SetSize(-1, -1);
		return false;
	}
	if (!mpcPainter->IsReady())
	{
		SetSize(-1, -1);
		return false;
	}
	if ((sSize.x > 0) && (sSize.y > 0))
	{
		if (!mpcPainter->CreateCanvasImage(&msImage, sSize.x, sSize.y))
		{
			SetSize(-1, -1);
			return false;
		}
	}
	SetSize(sSize.x, sSize.y);
	Clear();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An image of the canvas's size and format, the canvas's to hold, of
// which only pcArea is uploaded at EndPixels.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CVulkanCanvas::BeginPixels(CInt32Rect* pcArea)
{
	Ptr<CImage>			pImage;
	CColourFormatHelper	cFormat;

	if (mbPixelsLent)
	{
		gcLogger.Error2(__METHOD__, " The canvas's pixels are already lent (BeginPixels without EndPixels).", NULL);
		return NULL;
	}
	if (msImage.sImage.hImage == VK_NULL_HANDLE)
	{
		return NULL;
	}

	mpcCanvas->GetColourFormat(&cFormat);
	pImage = GetImage();
	if (pImage.IsNull() || ((int32)pImage->GetWidth() != msImage.iWidth) || ((int32)pImage->GetHeight() != msImage.iHeight) ||
		(pImage->GetColourFormat() != cFormat.meFormat) || (pImage->GetColourOrder() != cFormat.meOrder) || (pImage->GetAlphaBits() != cFormat.meAlphaBits))
	{
		pImage = OTMalloc<CImage>(msImage.iWidth, msImage.iHeight, cFormat.meFormat, cFormat.meOrder, cFormat.meColourBits, cFormat.meAlphaBits);
		SetImage(pImage);
	}
	mcLent.Init(0, 0, msImage.iWidth, msImage.iHeight);
	mcLent.ClipTo(pcArea);
	mbPixelsLent = true;
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::EndPixels(void)
{
	if (!mbPixelsLent)
	{
		gcLogger.Error2(__METHOD__, " The canvas's pixels weren't lent (EndPixels without BeginPixels).", NULL);
		return;
	}
	mbPixelsLent = false;
	if ((mcLent.GetWidth() > 0) && (mcLent.GetHeight() > 0))
	{
		mpcPainter->Upload(&msImage, GetImage(), &mcLent, mcLent.GetLeft(), mcLent.GetTop());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for everything recorded to be drawn, then reads the pixels back.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> CVulkanCanvas::ReadPixels(CInt32Rect* pcArea)
{
	CInt32Rect			cRead;
	CColourFormatHelper	cFormat;

	if (mbPixelsLent)
	{
		gcLogger.Error2(__METHOD__, " Can't read the canvas's pixels while they are lent.", NULL);
		return NULL;
	}
	if (msImage.sImage.hImage == VK_NULL_HANDLE)
	{
		return NULL;
	}
	cRead.Init(0, 0, msImage.iWidth, msImage.iHeight);
	if (pcArea)
	{
		cRead.ClipTo(pcArea);
	}
	if ((cRead.GetWidth() <= 0) || (cRead.GetHeight() <= 0))
	{
		return NULL;
	}
	mpcCanvas->GetColourFormat(&cFormat);
	return mpcPainter->ReadBack(&msImage, &cRead, &cFormat);
}


//////////////////////////////////////////////////////////////////////////
//
// As much of the source as fits, from the top left.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::CopyCanvas(CNativeCanvas* pcSourceCanvas)
{
	CVulkanCanvas*		pcSource;
	SVulkanCanvasQuad	sQuad;
	CInt32Rect			cRect;

	pcSource = (CVulkanCanvas*)pcSourceCanvas;
	if ((pcSource == NULL) || (pcSource->msImage.sImage.hImage == VK_NULL_HANDLE))
	{
		return;
	}
	cRect.Init(0, 0, pcSource->msImage.iWidth, pcSource->msImage.iHeight);
	InitQuad(&sQuad, &cRect);
	sQuad.aiValid[2] = pcSource->msImage.iWidth;
	sQuad.aiValid[3] = pcSource->msImage.iHeight;
	mpcPainter->DrawTextured(&msImage, &pcSource->msImage, VCB_Replace, &sQuad);
}


//////////////////////////////////////////////////////////////////////////
//
// Every channel zero: black, and transparent if the canvas is.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::Clear(void)
{
	CInt32Rect	cAll;

	cAll.Init(0, 0, msImage.iWidth, msImage.iHeight);
	mpcPainter->DrawSolid(&msImage, &cAll, 0.0f, 0.0f, 0.0f, 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::Clear(CInt32Rect* pcRect)
{
	mpcPainter->DrawSolid(&msImage, pcRect, 0.0f, 0.0f, 0.0f, 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// iLeft to iRight and iTop to iBottom, both included, set to the colour:
// multiplied by its opacity on a transparent canvas, as CWinRefCanvas
// sets it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::DrawRect(int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, ARGB32 sColour)
{
	CInt32Rect	cRect;
	uint32		uiRed;
	uint32		uiGreen;
	uint32		uiBlue;
	uint32		uiAlpha;

	if ((iLeft > iRight) || (iTop > iBottom))
	{
		return;
	}
	Get32BitColour(&uiRed, &uiGreen, &uiBlue, &uiAlpha, sColour);
	if (mpcCanvas->IsTransparent())
	{
		uiRed = (uiRed * uiAlpha + 127) / 255;
		uiGreen = (uiGreen * uiAlpha + 127) / 255;
		uiBlue = (uiBlue * uiAlpha + 127) / 255;
	}
	else
	{
		uiAlpha = 255;
	}
	cRect.Init(iLeft, iTop, iRight + 1, iBottom + 1);
	mpcPainter->DrawSolid(&msImage, &cRect, uiRed / 255.0f, uiGreen / 255.0f, uiBlue / 255.0f, uiAlpha / 255.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// The rectangle includes its right and bottom edges, as CImageDraw draws
// it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::DrawBox(CInt32Rect* pcRect, bool bFilled, ARGB32 sColour)
{
	int32	iLeft;
	int32	iTop;
	int32	iRight;
	int32	iBottom;

	iLeft = pcRect->msTopLeft.x;
	iTop = pcRect->msTopLeft.y;
	iRight = pcRect->msBottomRight.x;
	iBottom = pcRect->msBottomRight.y;
	if (bFilled)
	{
		DrawRect(iLeft, iTop, iRight, iBottom, sColour);
	}
	else
	{
		DrawRect(iLeft, iTop, iRight, iTop, sColour);
		DrawRect(iLeft, iBottom, iRight, iBottom, sColour);
		DrawRect(iLeft, iTop, iLeft, iBottom, sColour);
		DrawRect(iRight, iTop, iRight, iBottom, sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::DrawPixel(int iX, int iY, ARGB32 sColour)
{
	DrawRect(iX, iY, iX, iY, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// A quad drawing pcRect from texels one for one, from texel 0, 0 at the
// rectangle's top left; its valid texels are for the caller to say.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::InitQuad(SVulkanCanvasQuad* psQuad, CInt32Rect* pcRect)
{
	memset(psQuad, 0, sizeof(SVulkanCanvasQuad));
	psQuad->aiRect[0] = pcRect->GetLeft();
	psQuad->aiRect[1] = pcRect->GetTop();
	psQuad->aiRect[2] = pcRect->GetRight();
	psQuad->aiRect[3] = pcRect->GetBottom();
	psQuad->aiOrigin[0] = pcRect->GetLeft();
	psQuad->aiOrigin[1] = pcRect->GetTop();
	psQuad->aiFull[0] = 1;
	psQuad->aiFull[1] = 1;
	psQuad->aiSized[0] = 1;
	psQuad->aiSized[1] = 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Cuts pcRect to pcClip (if not NULL) and the canvas.  False if nothing
// is left.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::ClipToCanvas(CInt32Rect* pcRect, CInt32Rect* pcClip)
{
	CInt32Rect	cCanvas;

	cCanvas.Init(0, 0, msImage.iWidth, msImage.iHeight);
	pcRect->ClipTo(&cCanvas);
	if (pcClip)
	{
		pcRect->ClipTo(pcClip);
	}
	return (pcRect->GetWidth() > 0) && (pcRect->GetHeight() > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A transparent canvas is blended over this, premultiplied; an opaque one
// copied, only if it's in the same format, as CWinRefCanvas draws them.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip)
{
	CVulkanCanvas*		pcVulkanSource;
	SVulkanCanvasQuad	sQuad;
	CInt32Rect			cRect;
	CColourFormatHelper	cFormat;
	CColourFormatHelper	cSourceFormat;
	EVulkanCanvasBlend	eBlend;

	pcVulkanSource = (CVulkanCanvas*)pcSource;
	if ((pcVulkanSource == NULL) || (pcVulkanSource->msImage.sImage.hImage == VK_NULL_HANDLE) || (msImage.sImage.hImage == VK_NULL_HANDLE))
	{
		return;
	}

	if (pcVulkanSource->mpcCanvas->IsTransparent())
	{
		eBlend = VCB_PremultipliedOver;
	}
	else
	{
		mpcCanvas->GetColourFormat(&cFormat);
		pcVulkanSource->mpcCanvas->GetColourFormat(&cSourceFormat);
		if ((cFormat.meFormat != cSourceFormat.meFormat) || (cFormat.meOrder != cSourceFormat.meOrder) ||
			(cFormat.meColourBits != cSourceFormat.meColourBits) || (cFormat.meAlphaBits != cSourceFormat.meAlphaBits))
		{
			gcLogger.Error2(__METHOD__, " Cannot draw canvas, the source and destination image formats do not match.", NULL);
			return;
		}
		eBlend = VCB_Replace;
	}

	cRect.Init(iX, iY, iX + pcVulkanSource->msImage.iWidth, iY + pcVulkanSource->msImage.iHeight);
	if (!ClipToCanvas(&cRect, pcClip))
	{
		return;
	}
	InitQuad(&sQuad, &cRect);
	sQuad.aiOrigin[0] = iX;
	sQuad.aiOrigin[1] = iY;
	sQuad.aiValid[2] = pcVulkanSource->msImage.iWidth;
	sQuad.aiValid[3] = pcVulkanSource->msImage.iHeight;
	mpcPainter->DrawTextured(&msImage, &pcVulkanSource->msImage, eBlend, &sQuad);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a cel of the image can be drawn on this canvas: as
// CImageBlitter::PopulateColourFormat allows, its colours in the canvas's
// order and bits.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::CanBlit(Ptr<CImage> pSource)
{
	if ((pSource->GetColourOrder() == CCO_Unknown) || (pSource->GetColourFormat() == CFT_Unknown) ||
		(pSource->GetColourBits() == CRGB_Unknown) || (pSource->GetAlphaBits() == ARGB_Unknown))
	{
		return false;
	}
	if ((pSource->GetColourOrder() != mpcCanvas->GetColourOrder()) || (pSource->GetColourBits() != mpcCanvas->GetColourBits()))
	{
		return false;
	}
	return IsVulkanConvertible(pSource);
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the quad from the cel's rectangle of its image, and none of the image
// outside it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::DrawCelQuad(SVulkanCanvasQuad* psQuad, Ptr<CImage> pImage, CSubImage* pcSubImage)
{
	SVulkanCanvasImage*	psTexture;

	psQuad->aiValid[0] = pcSubImage->mcImageRect.GetLeft();
	psQuad->aiValid[1] = pcSubImage->mcImageRect.GetTop();
	psQuad->aiValid[2] = pcSubImage->mcImageRect.GetRight();
	psQuad->aiValid[3] = pcSubImage->mcImageRect.GetBottom();

	psTexture = mpcPainter->GetTexture(pImage);
	if (psTexture)
	{
		mpcPainter->DrawTextured(&msImage, psTexture, VCB_StraightOver, psQuad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cel's image with its top left (borders and alignment included) at
// iX, iY, blended straight over the canvas, as CImageBlitter::Blit.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::DrawCel(int iX, int iY, Ptr<CImageCel> pSource, CInt32Rect* pcClip)
{
	Ptr<CImage>			pImage;
	CSubImage*			pcSubImage;
	SVulkanCanvasQuad	sQuad;
	CInt32Rect			cRect;
	int32				iLeft;
	int32				iTop;

	if (pSource.IsNull() || (msImage.sImage.hImage == VK_NULL_HANDLE))
	{
		return true;
	}
	pImage = pSource->GetSourceImage();
	if (!CanBlit(pImage))
	{
		return false;
	}

	pcSubImage = pSource->GetSubImage();
	iLeft = iX + pcSubImage->msOffsetTopLeft.x + pcSubImage->msAlignment.x;
	iTop = iY + pcSubImage->msOffsetTopLeft.y + pcSubImage->msAlignment.y;
	cRect.Init(iLeft, iTop, iLeft + pcSubImage->GetImageWidth(), iTop + pcSubImage->GetImageHeight());
	if (!ClipToCanvas(&cRect, pcClip))
	{
		return true;
	}
	InitQuad(&sQuad, &cRect);
	sQuad.aiOrigin[0] = iLeft;
	sQuad.aiOrigin[1] = iTop;
	sQuad.aiSource[0] = pcSubImage->mcImageRect.GetLeft();
	sQuad.aiSource[1] = pcSubImage->mcImageRect.GetTop();
	DrawCelQuad(&sQuad, pImage, pcSubImage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The whole cel, borders included, iWidth by iHeight, each pixel from the
// cel's pixel under its centre, as CImageBlitter::Blit sizes it.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pSource, CInt32Rect* pcClip)
{
	Ptr<CImage>			pImage;
	CSubImage*			pcSubImage;
	SVulkanCanvasQuad	sQuad;
	CInt32Rect			cRect;
	int32				iFullWidth;
	int32				iFullHeight;
	int32				iLeft;
	int32				iTop;

	if (pSource.IsNull() || (msImage.sImage.hImage == VK_NULL_HANDLE))
	{
		return true;
	}
	pcSubImage = pSource->GetSubImage();
	iFullWidth = pcSubImage->GetFullWidth();
	iFullHeight = pcSubImage->GetFullHeight();
	if ((iWidth == iFullWidth) && (iHeight == iFullHeight))
	{
		return DrawCel(iX, iY, pSource, pcClip);
	}
	pImage = pSource->GetSourceImage();
	if (!CanBlit(pImage))
	{
		return false;
	}
	if ((iWidth <= 0) || (iHeight <= 0) || (iFullWidth <= 0) || (iFullHeight <= 0))
	{
		return true;
	}

	//The alignment is sized with the cel, as the blitter sizes it.
	iLeft = iX + (int32)(((int64)pcSubImage->msAlignment.x * iWidth) / iFullWidth);
	iTop = iY + (int32)(((int64)pcSubImage->msAlignment.y * iHeight) / iFullHeight);
	cRect.Init(iLeft, iTop, iLeft + iWidth, iTop + iHeight);
	if (!ClipToCanvas(&cRect, pcClip))
	{
		return true;
	}
	InitQuad(&sQuad, &cRect);
	sQuad.aiOrigin[0] = iLeft;
	sQuad.aiOrigin[1] = iTop;
	sQuad.aiFull[0] = iFullWidth;
	sQuad.aiFull[1] = iFullHeight;
	sQuad.aiSized[0] = iWidth;
	sQuad.aiSized[1] = iHeight;
	sQuad.aiSource[0] = pcSubImage->mcImageRect.GetLeft() - pcSubImage->msOffsetTopLeft.x;
	sQuad.aiSource[1] = pcSubImage->mcImageRect.GetTop() - pcSubImage->msOffsetTopLeft.y;
	DrawCelQuad(&sQuad, pImage, pcSubImage);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The maps are blitted onto the painter's overlay, cleared where they're
// drawn, as onto a transparent canvas (so it holds their colours
// multiplied by their opacity), then that is drawn over the canvas.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::DrawMaps(Ptr<CMaps> pMaps, CInt32Rect* pcClip)
{
	CInt32Rect			cArea;
	Ptr<CImage>			pOverlay;
	EColourFormat		eFormat;
	SVulkanCanvasQuad	sQuad;
	uint8*				puiData;
	size				uiStride;
	int32				y;
	bool				bResult;

	if (pMaps.IsNull() || (msImage.sImage.hImage == VK_NULL_HANDLE))
	{
		return true;
	}
	cArea.Init(0, 0, msImage.iWidth, msImage.iHeight);
	if (!ClipToCanvas(&cArea, pcClip))
	{
		return true;
	}

	eFormat = ((mpcCanvas->GetColourFormat() == CFT_XRGB) || (mpcCanvas->GetColourFormat() == CFT_ARGB)) ? CFT_ARGB : CFT_RGBA;
	pOverlay = mpcPainter->GetOverlay(msImage.iWidth, msImage.iHeight, eFormat, mpcCanvas->GetColourOrder());
	if (pOverlay.IsNull())
	{
		return false;
	}
	puiData = (uint8*)pOverlay->GetData();
	uiStride = pOverlay->GetPixelByteStride();
	for (y = cArea.GetTop(); y < cArea.GetBottom(); y++)
	{
		memset(&puiData[((size)y * pOverlay->GetWidth() + (size)cArea.GetLeft()) * uiStride], 0, (size)cArea.GetWidth() * uiStride);
	}

	pMaps->SetCacheAndViewport(pOverlay->GetBlitterCache(), pOverlay);
	if (!pMaps->HasCelBlitters())
	{
		if (!pMaps->CreateCelBlitters())
		{
			return false;
		}
	}
	bResult = pMaps->Blit(false, &cArea);

	mpcPainter->Upload(mpcPainter->GetOverlayImage(), pOverlay, &cArea, cArea.GetLeft(), cArea.GetTop());
	InitQuad(&sQuad, &cArea);
	sQuad.aiOrigin[0] = 0;
	sQuad.aiOrigin[1] = 0;
	sQuad.aiValid[2] = (int32)pOverlay->GetWidth();
	sQuad.aiValid[3] = (int32)pOverlay->GetHeight();
	mpcPainter->DrawTextured(&msImage, mpcPainter->GetOverlayImage(), VCB_PremultipliedOver, &sQuad);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Copied, converted to the canvas's format, as CImageCopier copies it.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::DrawImage(int iX, int iY, Ptr<CImage> pSource)
{
	SVulkanCanvasQuad	sQuad;
	CInt32Rect			cRect;
	SVulkanCanvasImage*	psTexture;

	if (pSource.IsNull() || (msImage.sImage.hImage == VK_NULL_HANDLE))
	{
		return;
	}
	cRect.Init(iX, iY, iX + (int32)pSource->GetWidth(), iY + (int32)pSource->GetHeight());
	if (!ClipToCanvas(&cRect, NULL))
	{
		return;
	}
	InitQuad(&sQuad, &cRect);
	sQuad.aiOrigin[0] = iX;
	sQuad.aiOrigin[1] = iY;
	sQuad.aiValid[2] = (int32)pSource->GetWidth();
	sQuad.aiValid[3] = (int32)pSource->GetHeight();
	psTexture = mpcPainter->GetTexture(pSource);
	if (psTexture)
	{
		mpcPainter->DrawTextured(&msImage, psTexture, VCB_Replace, &sQuad);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SVulkanCanvasImage* CVulkanCanvas::GetVulkanImage(void)
{
	return &msImage;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CVulkanCanvas::GetTargetDevice(void)
{
	return mpcPainter->GetDevice();
}


//////////////////////////////////////////////////////////////////////////
//
// What's drawn into the image is recorded into the painter's command
// buffer after what it drew before, and goes in its next submit (Vulkan.txt
// Q18); the painter records nothing more until EndTarget says where the
// image was left.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanCanvas::BeginTarget(SVulkanTarget* psTarget)
{
	if (msImage.sImage.hImage == VK_NULL_HANDLE)
	{
		return false;
	}
	psTarget->hCommands = mpcPainter->BeginTargetCommands();
	if (psTarget->hCommands == VK_NULL_HANDLE)
	{
		return false;
	}
	psTarget->sMark = mpcPainter->GetRecordingMark();
	psTarget->hImage = msImage.sImage.hImage;
	psTarget->eLayout = msImage.eLayout;
	psTarget->iWidth = msImage.iWidth;
	psTarget->iHeight = msImage.iHeight;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanCanvas::EndTarget(VkImageLayout eLayout)
{
	msImage.eLayout = eLayout;
	mpcPainter->EndTargetCommands();
}

