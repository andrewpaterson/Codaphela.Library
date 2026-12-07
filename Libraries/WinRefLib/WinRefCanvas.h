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
#ifndef __WIN_REF_CANVAS_H__
#define __WIN_REF_CANVAS_H__
#include "StandardLib/Pointer.h"
#include "SupportLib/Image.h"
#include "SupportLib/ImageDraw.h"
#include "WindowLib/NativeCanvas.h"


//A canvas drawn in an image of the canvas's format.  It lends that image (BeginPixels) with the area to be written first
//poisoned, a check of two colours a pixel apart, so a drawer that reads what was beneath or leaves pixels unwritten shows;
//anything drawn on it, read from it or lent from it while it's lent is counted by its factory
//(CWinRefWindowFactory::NumPixelsMisuses) and not done.
class CWinRefCanvas : public CNativeCanvas
{
CONSTRUCTABLE(CWinRefCanvas);
protected:
	CImage*			mpcImage;  //The canvas holds the image (SetImage); this is just quick to get at.
	CImageDraw		mcDraw;
	ARGB32			msLastColour;

public:
	void			Init(CCanvas* pcCanvas, CNativeWindowFactory* pcWindowFactory);
	void			Kill(void) override;

	bool			CreateNativeCanvas(void) override;

	Ptr<CImage>		BeginPixels(CInt32Rect* pcArea) override;
	Ptr<CImage>		ReadPixels(CInt32Rect* pcArea) override;

	void			CopyCanvas(CNativeCanvas* pcSourceCanvas) override;
	Ptr<CImage>		GetNativeImage(void) const;
	void			Clear(void) override;
	void			Clear(CInt32Rect* pcRect) override;

	void			DrawBox(CInt32Rect* pcRectangle, bool bFilled, ARGB32 sColour) override;
	void			DrawPixel(int32 iX, int32 iY, ARGB32 sColour) override;
	void			DrawCanvas(int iX, int iY, CNativeCanvas* pcSource, CInt32Rect* pcClip) override;
	bool			DrawCel(int iX, int iY, Ptr<CImageCel> pSource, CInt32Rect* pcClip) override;
	bool			DrawCel(int iX, int iY, int iWidth, int iHeight, Ptr<CImageCel> pSource, CInt32Rect* pcClip) override;
	bool			DrawMaps(Ptr<CMaps> pMaps, CInt32Rect* pcClip) override;
	void			DrawImage(int iX, int iY, Ptr<CImage> pSourceImage);

protected:
	void			SetColour(ARGB32 sColour);
	bool			IsLent(void);
	void			CheckDrawnCel(Ptr<CImageCel> pCel);
	void			Poison(CInt32Rect* pcArea);
};


#endif // __WIN_REF_CANVAS_H__

