#ifndef __IMAGE_CEL_H__
#define __IMAGE_CEL_H__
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
#include "BaseLib/HashMapTemplate.h"
#include "Image.h"
#include "SubImage.h"
#include "ImageCopyDimension.h"
#include "PixelOpacity.h"


//Note:  CImageCel can have transparency, translucency etc... if there is an opacity channel.
//	     CImageCelTransparent and CImageCelMask allow additional trasparency through masking.




class CImageCel : public CObject
{
CONSTRUCTABLE(CImageCel);
DESTRUCTABLE(CImageCel);
protected:
	CSubImage						mcSubImage;			//Both the full dimension of the cel and also where it's pixels are in the source image.
	Ptr<CImage>						mpSourceImage;

public:
			void			Init(Ptr<CImage> pSourceImage, bool bCropTransparentBorders = false);
			void			Init(Ptr<CImage> pSourceImage, CInt32Rect* pcRect);
			void			Init(Ptr<CImage> pSourceImage, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom);
			void			Init(Ptr<CImage> pSourceImage, int32 iLeft, int32 iTop, int32 iRight, int32 iBottom, int32 iLeftOffset, int32 iTopOffset, int32 iRightOffset, int32 iBottomOffset, int32 iAlignment = SUB_IMAGE_ALIGNMENT_LEFT | SUB_IMAGE_ALIGNMENT_TOP);
			void			Class(void) override;
			void			Free(void) override;

			bool			Save(CObjectWriter* pcFile) override;
			bool			Load(CObjectReader* pcFile) override;

			void			Copy(CImageCel* pcSource);
			void			Print(CChars* psz) override;
			void			Dump(void) override;

	//Remove these from CImageCel, create a new class CDividerCel and put them there.
	virtual	void			CropTransparentBorders(void);
			void			CropTransparentBorders(CPixelOpacityBase* pcPixelOpacity);
			bool			IsColumnTransparent(CPixelOpacityBase* pcOpacity, int32 x, int32 iY1, int32 iY2); //X/Y in Source space
			bool			IsRowTransparent(CPixelOpacityBase* pcOpacity, int32 y, int32 iX1, int32 iX2);  //X/Y in Source space

	virtual	void			GetAllChannels(CArrayChannel* pasChannels);
	virtual	bool			MustFixDrawOpacity(void);
	virtual	void			FixDrawOpacity(CImageAccessor* pcDestOpacity, int32 iDestTop, int32 iDestLeft);
			void			FixDrawOpacity(CPixelOpacityBase* pcPixelOpacity, CImageAccessor* pcDestOpacity, int32 iDestTop, int32 iDestLeft);
			CSubImage*		GetSubImage(void);
			void			SetSubImage(CSubImage* pcSubImage);
			Ptr<CImage>		GetSourceImage(void) const;

			void			GetImageDestBounds(int32 x, int32 y, CInt32Rect* pcReturn);
			void			GetImageSourceBounds(CInt32Rect* pcReturn);
			int32			GetSourceLeft(void) const;
			int32			GetSourceTop(void) const;

			void			CopyParam(SImageCopy* psCopy, int32 iDestX, int32 iDestY, int32 iDestWith, int32 iDestHeight);

protected:
			void			GetAllChannelsWithOpacity(CArrayChannel* pasChannels);
};


typedef CArray<CImageCel> CArrayImageCel;


//A lookup from a cel to its index in a map's cels, by the cel's OIndex (a loaded cel can be a hollow).
typedef CHashMapTemplate<OIndex, size>	CMapImageCelIndex;

size	AddImageCel(CArrayImageCel* paCels, CMapImageCelIndex* pcIndices, CImageCel* pcCel, bool* pbAdded);
void	IndexImageCels(CArrayImageCel* paCels, CMapImageCelIndex* pcIndices);


#endif // __IMAGE_CEL_H__

