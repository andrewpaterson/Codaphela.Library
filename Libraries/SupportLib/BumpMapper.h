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
#ifndef __BUMP_MAPPER_H__
#define __BUMP_MAPPER_H__
#include "Image.h"
#include "ImageModifier.h"


class CImageHeightToNormals : public CImageModifier
{
CONSTRUCTABLE(CImageHeightToNormals);
DESTRUCTABLE(CImageHeightToNormals);
public:
	EChannel meHeightChannel;

	void			Init(EChannel eHeightChannel);
	Ptr<CImage>		Modify(ELifetime eLifetime, Ptr<CImage> pImage) override;
	void			Class(void) override;
};


class CImageHeightToBumpUVs : public CImageModifier
{
CONSTRUCTABLE(CImageHeightToBumpUVs);
DESTRUCTABLE(CImageHeightToBumpUVs);
public:
	EChannel meHeightChannel;

	void			Init(EChannel eHeightChannel);
	Ptr<CImage>		Modify(ELifetime eLifetime, Ptr<CImage> pImage) override;
	void			Class(void) override;
};


//For testing
Ptr<CImage> ConvertHeightMapTo(ELifetime eLifetime, bool bNormalMap, bool bUVMapMap, Ptr<CImage> pImageSource, EChannel eHeightChannel);


#endif // __BUMP_MAPPER_H__

