#ifndef __IMAGE_BLITTER_DESTINATION_H__
#define __IMAGE_BLITTER_DESTINATION_H__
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
#include "BaseLib/PrimitiveTypes.h"
#include "ColourFormat.h"


class CBaseImageRowBlitter;


//Where a cel blitter draws when that isn't an image of colours: a canvas of palette entries, say.  Its owner gives the
//row blitters that make a cel's pixels its own (one for a run of pixels neither clear nor opaque, one for a run of
//opaque ones), the colour order they read the cel's colours in, and before each blit where its pixels are: its owner
//may point it at other pixels, of another width or pixel size, between blits.  A blit's clip and the destination's
//size bound what is drawn, as an image's size does.  The blitters made for it are a cache's (CImageCelBlitterCache::
//SetDestination), so they are made once for every set of pixels the destination is pointed at.  Only cels of a byte
//of each colour and a byte of opacity are drawn, at their own size.
class CImageBlitterDestination
{
public:
	void*					mpvData;			//The pixels: the top left one,
	size					muiWidth;			//how many there are across (each row is muiWidth * muiPixelStride bytes),
	size					muiHeight;			//down,
	size					muiPixelStride;		//and the bytes of each.
	CBaseImageRowBlitter*	mpcTranslucent;
	CBaseImageRowBlitter*	mpcOpaque;
	EColourOrder			meColourOrder;		//The order the row blitters read a cel's three colours in.

	void	Init(CBaseImageRowBlitter* pcTranslucent, CBaseImageRowBlitter* pcOpaque, EColourOrder eColourOrder);
	void	SetPixels(void* pvData, size uiWidth, size uiHeight, size uiPixelStride);
};


//////////////////////////////////////////////////////////////////////////
//
// A destination with no pixels yet (SetPixels).
//
//////////////////////////////////////////////////////////////////////////
inline void CImageBlitterDestination::Init(CBaseImageRowBlitter* pcTranslucent, CBaseImageRowBlitter* pcOpaque, EColourOrder eColourOrder)
{
	mpvData = NULL;
	muiWidth = 0;
	muiHeight = 0;
	muiPixelStride = 0;
	mpcTranslucent = pcTranslucent;
	mpcOpaque = pcOpaque;
	meColourOrder = eColourOrder;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
inline void CImageBlitterDestination::SetPixels(void* pvData, size uiWidth, size uiHeight, size uiPixelStride)
{
	mpvData = pvData;
	muiWidth = uiWidth;
	muiHeight = uiHeight;
	muiPixelStride = uiPixelStride;
}


#endif // __IMAGE_BLITTER_DESTINATION_H__
