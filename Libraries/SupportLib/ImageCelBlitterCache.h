#ifndef __IMAGE_CEL_BLITTER_CACHE_H__
#define __IMAGE_CEL_BLITTER_CACHE_H__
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
#include "StandardLib/Array.h"
#include "ImageCel.h"
#include "ImageBlitter.h"
#include "ImageRowBlitterFactory.h"


//The blitters that draw onto one destination image, one for each cel.  A blitter holds its cel weakly,
//so neither it nor the cache keeps the cel alive: once the cel is freed its blitter's cel is NULL, and the blitter is taken out
//the next time the cache is used (never while something is being freed).
//
//With a destination (SetDestination) its blitters draw there, through the destination's own row blitters, and its image
//is only the viewport the maps that use it are drawn through: one cache's blitters serve every set of pixels the
//destination is pointed at.
class CImageCelBlitterCache : public CObject
{
CONSTRUCTABLE(CImageCelBlitterCache);
DESTRUCTABLE(CImageCelBlitterCache);
protected:
	CArray<CImageBlitter>		maBlitters;
	Ptr<CImage>					mpDestImage;
	CImageBlitterDestination*	mpcDestination;		//Where its blitters draw instead of mpDestImage's pixels, if it isn't NULL.

public:
	void				Init(Ptr<CImage> pDestImage);
	void				Class(void) override;
	void				Free(void) override;

	bool				Save(CObjectWriter* pcFile) override;
	bool				Load(CObjectReader* pcFile) override;

	Ptr<CImageBlitter>	CreateImageBlitter(Ptr<CImageCel> pCel);
	Ptr<CImageBlitter>	CreateSizingImageBlitter(Ptr<CImageCel> pCel);
	Ptr<CImage>			GetDestImage(void) const;
	void				SetDestination(CImageBlitterDestination* pcDestination);

	Ptr<CImageBlitter>	GetImageBlitter(Ptr<CImageCel> pCel);
	CImageBlitter*		FindImageBlitter(CImageCel* pcCel);
	bool				HasImageBlitter(Ptr<CImageCel> pCel);
	size				NumImageBlitters(void);

	bool				Matches(Ptr<CImage> pImage);

protected:
	size				FindCel(CImageCel* pcCel);
	void				RemoveForgottenBlitters(void);
	Ptr<CImageBlitter>	CreateImageBlitter(Ptr<CImageCel> pCel, bool bAllowSizing);
};


#endif // __IMAGE_CEL_BLITTER_CACHE_H__

