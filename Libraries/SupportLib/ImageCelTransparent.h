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
#ifndef __IMAGE_CEL_TRANSPARENT_H__
#define __IMAGE_CEL_TRANSPARENT_H__
#include "ImageColour.h"
#include "ImageCel.h"


class CImageCelTransparent : public CImageCel
{
CONSTRUCTABLE(CImageCelTransparent);
protected:
	SImageColour	msTransparentColour;  //Treat this colour as transparent.

public:
	void	Init(Ptr<CImage> pSourceImage, SImageColour* psTransparent);
	void	Init(Ptr<CImage> pSourceImage, SImageColour* psTransparent, CInt32Rect* pcRect);
	void	Init(Ptr<CImage> pSourceImage, SImageColour* psTransparent, int iLeft, int iTop, int iRight, int iBottom);
	void	Class(void) override;

	void	CropTransparentBorders(void) override;

	void	GetAllChannels(CArrayChannel* pasChannels) override;
	bool	MustFixDrawOpacity(void) override;
	void	FixDrawOpacity(CImageAccessor* pcDestOpacity, int32 iDestTop, int32 iDestLeft) override;
};


#endif // __IMAGE_CEL_TRANSPARENT_H__



