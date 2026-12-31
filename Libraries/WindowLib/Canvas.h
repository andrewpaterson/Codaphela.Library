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
#ifndef __CANVAS_H__
#define __CANVAS_H__
#include "StandardLib/Unknown.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Int32Rect.h"
#include "SupportLib/Image.h"
#include "SupportLib/ImageCel.h"
#include "SupportLib/Maps.h"
#include "Component.h"
#include "CanvasDraw.h"
#include "DamageArea.h"


class CNativeCanvas;
class CNativeWindowFactory;
class CContainer;
//Design page: Docs/libraries/windowlib/drawing.md
class CCanvas : public CComponent
{
CONSTRUCTABLE(CCanvas);
DESTRUCTABLE(CCanvas);
friend class CNativeCanvas;
protected:
	CNativeCanvas*		mpcNativeCanvas;
	Ptr<CNativeWindowFactory>	mpFactory;  //Made mpcNativeCanvas.  Nes: freed after the canvas, which can outlive its window.
	Ptr<CImage>			mpNativeImage;  //The native canvas's pixels as an image, when it has one (CNativeCanvas::SetImage).  Held here, not by the native canvas, so the image is in the object graph.
	CColourFormatHelper	mcFormat;  //As made; GetColourFormat and GetAlphaBits give the format with opacity while it is transparent.
	Ptr<CCanvasDraw>	mpCanvasDraw;
	Ptr<CContainer>		mpContainer;
	bool				mbTransparent;  //What is behind the canvas shows through wherever it hasn't been drawn opaquely.
	SInt32Vec2			msNativeOrigin;  //Where the native canvas's top left is in the canvas.  The native canvas only holds the part that shows, see UpdateNativeArea.
	SInt32Vec2			msNativeSize;  //The size the native canvas should be.
	bool				mbContentDirty;  //The canvas draws itself again at the next paint; until then its native canvas holds what it last drew.
	CDamageArea			mcPartDamage;  //The parts of it to draw again (InvalidateArea) when it isn't all drawn again, in its space.
	bool				mbClearBeforeDraw;  //The native canvas holds what was drawn for another part of the canvas, see PrepareArea.
	bool				mbPaintClipped;  //While mcPaintClip of it is drawn: the window's canvas in a partial paint, any canvas drawing part of itself.
	bool				mbDrawnInWindow;  //Its draw writes every pixel it shows, so it is drawn straight onto the window's canvas when it can be (IsDrawnInWindow).
	bool				mbDrawnEveryPaint;  //Its draw reads what changes without telling it, so it draws all of itself at every paint.
	CInt32Rect			mcPaintClip;  //In the canvas's space, right and bottom exclusive.

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CCanvasDraw> pDraw, CColourFormatHelper* pcFormat);
	void				Init(Ptr<CWindow> pWindow, Ptr<CCanvasDraw> pDraw);
	void				Class(void) override;
	void				Free(void) override;

	EColourFormat		GetColourFormat(void) const;
	EColourOrder		GetColourOrder(void) const;
	ERGBColourBits		GetColourBits(void) const;
	ERGBAlphaBits		GetAlphaBits(void) const;
	void				GetColourFormat(CColourFormatHelper* pcDest);
	bool				IsValid(void) const;

	bool				SetTransparent(bool bTransparent);
	bool				IsTransparent(void) const;

	CNativeCanvas*		GetNativeCanvas(void) const;
	Ptr<CCanvasDraw>	GetCanvasDraw(void) const;
	void				SetCanvasDraw(Ptr<CCanvasDraw> pDraw);
	bool				HasNativeChanged(void) const;
	bool				HasArea(void) const;
	bool				IsSolidInWindow(CCanvas* pcWindowCanvas, ARGB32* psColour);
	void				SetDrawnInWindow(bool bDrawnInWindow);
	bool				IsDrawnInWindow(CCanvas* pcWindowCanvas);
	void				UpdateNativeArea(void);
	void				UpdateNativeArea(bool bClipped, CInt32Rect* pcClip);
	bool				IsContentDirty(void) const;
	void				SetDrawnEveryPaint(bool bDrawnEveryPaint);
	bool				IsDrawnEveryPaint(void) const;
	SInt32Vec2			GetNativeOrigin(void) const;
	SInt32Vec2			GetNativeSize(void) const;
	bool				PrepareNativeCanvas(SInt32Vec2 sSize);

	bool				SetContainer(Ptr<CContainer> pContainer);
	Ptr<CContainer>		GetContainer(void) const;
	bool				ClearContainer(void);

	bool				Draw(void) override;
	void				InvalidateArea(CInt32Rect* pcRect);

	void				CopyCanvas(Ptr<CCanvas> pSourceCanvas);

	void				DrawCanvas(int iX, int iY, Ptr<CCanvas> pSourceCanvas, CInt32Rect* pcClip = NULL);  //Into the native canvas's own space.
	void				DrawBox(CInt32Rect* pcRect, bool bFilled, ARGB32 sColour);  //These three are in the canvas's space and cut to its native canvas.
	void				DrawPixel(int iX, int iY, ARGB32 sColour);
	void				DrawImage(int iX, int iY, Ptr<CImage> pImage);  //Not cut to the paint clip.
	bool				DrawCel(int iX, int iY, Ptr<CImageCel> pCel);  //These three are in the canvas's space and cut to its paint clip.
	bool				DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pCel);
	bool				DrawMaps(Ptr<CMaps> pMaps);
	Ptr<CImage>			BeginPixels(CInt32Rect* pcArea);
	void				EndPixels(void);
	Ptr<CImage>			ReadPixels(CInt32Rect* pcArea = NULL);
	void				SetPaintClip(CInt32Rect* pcClip);
	void				ClearPaintClip(void);
	bool				GetPaintClip(CInt32Rect* pcDest);

	SInt32Vec2			GetDesiredSize(void) override;

	void				CreateNativeCanvas(void);
	void				DestroyNativeCanvas(void);

protected:
	void				InitCanvas(Ptr<CWindow> pWindow, Ptr<CCanvasDraw> pDraw);
	void				PrepareArea(bool bDrawn, bool bClipped, CInt32Rect* pcClip, CInt32Rect* pcArea) override;
	bool				IsSameFormat(CCanvas* pcWindowCanvas) const;
	bool				IsBackgroundCovered(void);
	void				DrawInWindow(CCanvas* pcWindowCanvas);
	void				DrawAll(void);
	void				DrawParts(void);
	void				DamagePart(CInt32Rect* pcRect);
	void				MarkContentChanged(void) override;
	EColourFormat		GetTransparentColourFormat(void) const;
	void				DrawFilledBoxClipped(int iLeft, int iTop, int iRight, int iBottom, ARGB32 sColour);
	void				GetDrawableBounds(CInt32Rect* pcDest);
};


#endif // __CANVAS_H__

