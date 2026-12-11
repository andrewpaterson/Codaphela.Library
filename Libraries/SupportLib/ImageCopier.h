#ifndef __IMAGE_COPIER_H__
#define __IMAGE_COPIER_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "StandardLib/Pointer.h"
#include "ImageAccessor.h"
#include "ImageBlitterContext.h"
#include "ImageRowBlitterContiguous.h"
#include "ImageRowBlitterByteMapped.h"
#include "Int32Rect.h"
#include "ImageCopyDimension.h"


class CImageCel;
//Copies a rectangle of one image into another: the channels of the source's that the dest has, in the dest's types.
//Where those channels are whole bytes of the same types in both (in any order, among other channels, their bytes
//reversed or not) a row is copied at a time by a row blitter (mpcRowBlitter); else, and for an image into itself,
//each pixel is got and set through the two accessors.
class CImageCopier : public CUnknown
{
CONSTRUCTABLE(CImageCopier);
public:
	static void	Copy(Ptr<CImage> pSource, Ptr<CImage> pDest, int iDestX, int iDestY, CInt32Rect* psSourceRect = NULL);
	static void	Copy(Ptr<CImage> pSource, Ptr<CImage> pDest, int iDestX, int iDestY, int iSourceX1, int iSourceY1, int iSourceX2, int iSourceY2);
	static void	Copy(Ptr<CImageCel> pSource, Ptr<CImage> pDest, int iDestX, int iDestY);
	static void	Copy(Ptr<CImage> pSource, Ptr<CImage> pDest);

protected:
	CImage*				mpcSource;  //Kept alive by the caller while it copies.
	CImage*				mpcDest;
	CImageAccessor*		mpcSourceAccessor;
	CImageAccessor*		mpcDestAccessor;
	bool				mbKillAccessors;

	CBaseImageRowBlitter*		mpcRowBlitter;  //mcContiguous, mcByteMapped, or NULL: a pixel at a time.
	CImageRowBlitterContiguous	mcContiguous;
	CImageRowBlitterByteMapped	mcByteMapped;
	CImageBlitterContext		mcContext;

public:
	bool	Init(Ptr<CImage> pSource, Ptr<CImage> pDest);
	void	Init(CImageAccessor* pcSourceAccessor, CImageAccessor* pcDestAccessor);
	void	Kill(void) override;

	void	Copy(int iDestX, int iDestY, Ptr<CImageCel> pSourceCel);
	void	Copy(int iDestX, int iDestY, CInt32Rect* psSourceRect = NULL);
	void	Copy(int iDestX, int iDestY, int iSourceX1, int iSourceY1, int iSourceX2, int iSourceY2);
	void	Copy(SImageCopy* psCopy);

	bool	CopiesRows(void) const;
	bool	CopiesWholePixels(void) const;

protected:
	void	FindRowBlitter(void);
	bool	MapBytes(void);
	bool	CopyRows(SImageCopy* psCopy);
};


#endif // __IMAGE_COPIER_H__

