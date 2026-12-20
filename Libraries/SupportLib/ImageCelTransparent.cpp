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
#include "ImageAccessorCreator.h"
#include "ImageCelTransparent.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::Class(void)
{
	CImageCel::Class();
	U_Data(SImageColour, msTransparentColour);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::Init(Ptr<CImage> pSourceImage, SImageColour* psTransparent)
{
	Init(pSourceImage, psTransparent, 0, 0, pSourceImage->GetWidth(), pSourceImage->GetHeight());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::Init(Ptr<CImage> pSourceImage, SImageColour* psTransparent, CInt32Rect* pcRect)
{
	Init(pSourceImage, psTransparent, pcRect->msTopLeft.x, pcRect->msTopLeft.y, pcRect->msBottomRight.x, pcRect->msBottomRight.y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::Init(Ptr<CImage> pSourceImage, SImageColour* psTransparent, int iLeft, int iTop, int iRight, int iBottom)
{
	CImageAccessor*	pcAccessor;
	int				iDataSize;

	CImageCel::Init(pSourceImage, iLeft, iTop, iRight, iBottom);

	//Only copy as many bytes as a pixel has.  Callers pass colours smaller than SImageColour.
	pcAccessor = CImageAccessorCreator::Create(&pSourceImage);
	iDataSize = (int)pcAccessor->GetBufferSize();
	pcAccessor->Kill();

	msTransparentColour.Zero();
	memcpy(&msTransparentColour, psTransparent, iDataSize);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::CropTransparentBorders(void)
{
	CPixelOpacityTransparentColour cOpacity;

	cOpacity.Init(&mpSourceImage, &msTransparentColour);
	CImageCel::CropTransparentBorders(&cOpacity);
	cOpacity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::GetAllChannels(CArrayChannel* pasChannels)
{
	int			iOpacity;
	SChannel	sTransparent;

	iOpacity = IMAGE_OPACITY;
	mpSourceImage->GetAllChannels(pasChannels);
	if (!mpSourceImage->HasChannel(iOpacity))
	{
		//Just use the first type.
		sTransparent.eType = pasChannels->Get(0)->eType;
		sTransparent.iChannel = iOpacity;
		pasChannels->InsertAt(&sTransparent, 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCelTransparent::MustFixDrawOpacity(void)
{
	//If we have a transparent colour then always fix the opacity.
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCelTransparent::FixDrawOpacity(CImageAccessor* pcDestOpacity, int32 iDestTop, int32 iDestLeft)
{
	CPixelOpacityTransparentColour cOpacity;

	cOpacity.Init(&mpSourceImage, &msTransparentColour);
	CImageCel::FixDrawOpacity(&cOpacity, pcDestOpacity, iDestLeft, iDestTop);
	cOpacity.Kill();
}
