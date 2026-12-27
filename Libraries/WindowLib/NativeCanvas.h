/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela WindowLib

Codaphela WindowLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela WindowLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela WindowLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __NATIVE_CANVAS_H__
#define __NATIVE_CANVAS_H__
#include "BaseLib/Chars.h"
#include "NativeComponent.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/ImageCel.h"
#include "SupportLib/Maps.h"
#include "SupportLib/Int32Rect.h"


class CCanvas;
//A canvas's pixels and the drawing calls on them.  Nothing outside a native canvas touches its pixels: a drawer that makes
//its own pixels lends the canvas's for an area with BeginPixels, writes every pixel of it, and gives them back with
//EndPixels, drawing nothing else in between; what is in the area at BeginPixels is undefined.  ReadPixels copies pixels out,
//for snapshots, a redraw's check and tests.  Cels, images and maps are drawn by the native canvas, blended where they have
//opacity.  The software native canvases hold their pixels in an image (SetImage), which the defaults here use: lending it is
//lending the image itself, and cels and maps are blitted onto it through its blitter cache.  Those whose pixels are 32 bits
//(B, G, R, X) give them with GetPixelData and draw on them with DrawPixelBox and DrawPixelCanvas.
class CNativeCanvas : public CNativeComponent
{
CONSTRUCTABLE(CNativeCanvas);
friend class CCanvas;
friend class CNativeWindowFactory;
protected:
	CCanvas*		mpcCanvas;
	SInt32Vec2		msSize;
	bool			mbPixelsLent;  //Between BeginPixels and EndPixels.

public:
			void		Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory);
			void		Kill(void);

protected:
	virtual bool		CreateNativeCanvas(void) =0;

	virtual Ptr<CImage>	BeginPixels(CInt32Rect* pcArea);
	virtual void		EndPixels(void);
	virtual Ptr<CImage>	ReadPixels(CInt32Rect* pcArea);

	virtual void		CopyCanvas(CNativeCanvas* pcSourceCanvas) =0;
	virtual void		Clear(void);
	virtual void		Clear(CInt32Rect* pcRect);

	virtual void		DrawBox(CInt32Rect* pcRect, bool bFilled, ARGB32 sColour) =0;
	virtual void		DrawPixel(int iX, int iY, ARGB32 sColour) =0;
	virtual void		DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip) =0;  //pcClip may be NULL.
	virtual bool		DrawCel(int iX, int iY, Ptr<CImageCel> pSource, CInt32Rect* pcClip);  //pcClip may be NULL.
	virtual bool		DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pSource, CInt32Rect* pcClip);
	virtual bool		DrawMaps(Ptr<CMaps> pMaps, CInt32Rect* pcClip);
	virtual void		DrawImage(int iX, int iY, Ptr<CImage> pSource) =0;

			SInt32Vec2	GetSize(void) const;
			void		SetSize(int x, int y);

			void		SetImage(Ptr<CImage> pImage);
			Ptr<CImage>	GetImage(void) const;

	virtual uint8*		GetPixelData(void) const;
			uint32		MakePixel(ARGB32 sColour);
			void		FillPixels(CInt32Rect* pcArea, uint32 uiPixel);
			void		DrawPixelBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour);
			void		DrawPixelCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip);  //pcClip may be NULL.
};


#endif // __NATIVE_CANVAS_H__

