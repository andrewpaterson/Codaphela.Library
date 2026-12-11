#ifndef __IMAGE_ROW_BLITTER_BYTE_MAPPED_H__
#define __IMAGE_ROW_BLITTER_BYTE_MAPPED_H__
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
#include "BaseLib/ArrayTemplate.h"
#include "BaseImageRowBlitter.h"
#include "ImageBlitterContext.h"


//A byte of the dest's pixel and the byte of the source's pixel it is.
struct SImageMappedByte
{
	size	uiSource;
	size	uiDest;
};


typedef CArrayTemplate<SImageMappedByte>	CArrayImageMappedByte;


//Copies a row a pixel at a time where the source's and the dest's layouts are the same channels, of the same types, on
//byte boundaries, though in another order, with other channels between them or their bytes reversed: each mapped byte
//of the dest's pixel is a byte of the source's, and the dest's other bytes are left as they were.  CImageCopier makes
//the map.
class CImageRowBlitterByteMapped : public CBaseImageRowBlitter
{
protected:
	CArrayImageMappedByte	masBytes;

public:
	void	Init(void);
	void	Kill(void);

	void	Add(size uiSource, size uiDest);
	void	Clear(void);
	size	NumBytes(void);
	bool	IsWholePixel(size uiSourcePixelStride, size uiDestPixelStride);

	void	Copy(CImageBlitterContext* pcContext, void* pvSource, void* pvDest, size iDestX, size iDestY, size iSourceXLeft, size iSourceXRight, size iSourceY) override;
};


#endif // __IMAGE_ROW_BLITTER_BYTE_MAPPED_H__

