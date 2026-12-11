#ifndef __BASE_IMAGE_BLITTER_CONTEXT_H__
#define __BASE_IMAGE_BLITTER_CONTEXT_H__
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
#include "ImageCel.h"
#include "ImageBlitterDestination.h"


class CImageBlitterContext
{
public:
	size	miSourcePixelStride;
	size	miDestPixelStride;
	size	miSourceWidth;
	size	miDestWidth;
	lsize	miSourceRowStride;
	lsize	miDestRowStride;

	size	muiSourceColourOffset;
	size	muiDestColourOffset;
	size	muiDestAlphaOffset;
	size	muiSourceAlphaOffset;
	size	muiColourWidth;


public:
	void	Init(void);
	void	Init(Ptr<CImage> pSource, Ptr<CImage> pDest);
	void	Init(Ptr<CImage> pSource, Ptr<CImage> pDest, CColourFormatHelper* pcSourceFormatHelper, CColourFormatHelper* pcDestFormatHelper);
	void	Init(Ptr<CImage> pSource, CColourFormatHelper* pcSourceFormatHelper, CImageBlitterDestination* pcDestination);
	void	SetDestination(CImageBlitterDestination* pcDestination);

protected:
	void	InitSourceFormat(CColourFormatHelper* pcSourceFormatHelper);
};


#endif // __BASE_IMAGE_BLITTER_CONTEXT_H__

