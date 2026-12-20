#ifndef __IMAGE_RESAMPLER_H__
#define __IMAGE_RESAMPLER_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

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
#include "Image.h"
#include "ImageModifier.h"


enum EPow2Style
{
	RS_Unknown,
	RS_Up,
	RS_Down,
	RS_Auto
};


enum EImageResample
{
	IR_NearestNeighbour,
	IR_Bilinear,
	IR_Bicubic,
	IR_Smart,  //http://www.hiend3d.com/smartflt.html
	IR_Box,  //The average of the area each pixel covers (ImageResampleBox.h): for shrinking.
};


class CImage;
class CImageResampler : public CImageModifier
{
CONSTRUCTABLE(CImageResampler);
DESTRUCTABLE(CImageResampler);
private:
	void			GetPowerOf2Size(EPow2Style eStyle, int32 iSourceWidth, int32 iSourceHeight, int32* piDestWidth, int32* piDestHeight);
	Ptr<CImage>		ResampleTo(ELifetime eLifetime, Ptr<CImage> pSource);

public:
	EImageResample	meResample;
	int32			miWidth;
	int32			miHeight;
	EPow2Style		meStyle;

	void			Init(EImageResample eResample, EPow2Style eStyle);
	void			Init(EImageResample eResample, int iWidth, int iHeight);
	void			Class(void) override;
	Ptr<CImage>		Modify(ELifetime eLifetime, Ptr<CImage> pImage) override;
};


#endif // __IMAGE_RESAMPLER_H__

