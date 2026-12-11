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
#include "StandardLib/ChannelsCopier.h"
#include "ImageAccessorCreator.h"
#include "Image.h"
#include "ImageCel.h"
#include "ImageCopier.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCopier::Init(Ptr<CImage> pSource, Ptr<CImage> pDest)
{
	CImageAccessorCreator	cCreator;

	ValidatePtr(pSource);
	ValidatePtr(pDest);

	//Now we have an accessor that takes what's in the source and converts it to the destinations format.
	//Although it may have gaps if the destination has channels the source does not.
	cCreator.InitToRead(&pSource);
	cCreator.AddAccess(&pDest);
	mpcSourceAccessor = cCreator.CreateAndKill();

	if (mpcSourceAccessor)
	{
		//This looks a bit retarded but it creates an accessor capable of reading the source accesses output.
		cCreator.Init(&pDest);
		cCreator.AddAccess(mpcSourceAccessor);
		mpcDestAccessor = cCreator.CreateAndKill();
	}
	else
	{
		mpcDestAccessor = NULL;
	}

	mpcSource = &pSource;
	mpcDest = &pDest;
	mbKillAccessors = true;
	FindRowBlitter();

	return (mpcSourceAccessor != NULL) && (mpcDestAccessor != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Init(CImageAccessor* pcSourceAccessor, CImageAccessor* pcDestAccessor)
{
	mpcSourceAccessor = pcSourceAccessor;
	mpcDestAccessor = pcDestAccessor;
	mpcSource = pcSourceAccessor->GetImage();
	mpcDest = pcDestAccessor->GetImage();
	mbKillAccessors = false;
	FindRowBlitter();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Kill(void)
{
	mcByteMapped.Kill();
	mpcRowBlitter = NULL;

	if (mbKillAccessors)
	{
		if (mpcSourceAccessor)
		{
			mpcSourceAccessor->Kill();
		}
		if (mpcDestAccessor)
		{
			mpcDestAccessor->Kill();
		}
	}
	mpcSourceAccessor = NULL;
	mpcDestAccessor = NULL;

	mpcSource = NULL;
	mpcDest = NULL;

	CUnknown::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The row blitter the two accessors allow: none unless every channel
// copied is whole bytes of one type in both images.
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::FindRowBlitter(void)
{
	mpcRowBlitter = NULL;
	mcByteMapped.Init();
	mcContext.Init();
	if (MapBytes())
	{
		if (mcByteMapped.IsWholePixel(mcContext.miSourcePixelStride, mcContext.miDestPixelStride))
		{
			mpcRowBlitter = &mcContiguous;
		}
		else
		{
			mpcRowBlitter = &mcByteMapped;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// mcByteMapped's map, from the two accessors' channels a pair at a time
// (what the source's gets is what the dest's sets, in order): false
// if a pair isn't whole bytes of one type, gotten and set as that type.  A
// channel whose bytes are reversed in one image only is mapped backwards.
//
//////////////////////////////////////////////////////////////////////////
bool CImageCopier::MapBytes(void)
{
	CChannelsAccessor*		pcSourceChannels;
	CChannelsAccessor*		pcDestChannels;
	CArrayChannelAccessor*	pacSource;
	CArrayChannelAccessor*	pacDest;
	CChannelAccessor*		pcSource;
	CChannelAccessor*		pcDest;
	size					uiNumAccessors;
	size					uiSize;
	size					i;
	size					uiByte;

	if ((mpcSourceAccessor == NULL) || (mpcDestAccessor == NULL) || (mpcSource == NULL) || (mpcDest == NULL))
	{
		return false;
	}

	pcSourceChannels = mpcSourceAccessor->GetAccessor();
	pcDestChannels = mpcDestAccessor->GetAccessor();
	mcContext.miSourcePixelStride = pcSourceChannels->GetChannels()->GetByteStride();
	mcContext.miDestPixelStride = pcDestChannels->GetChannels()->GetByteStride();
	if ((mcContext.miSourcePixelStride == CHANNEL_NON_ALIGNED_BYTES) || (mcContext.miDestPixelStride == CHANNEL_NON_ALIGNED_BYTES))
	{
		return false;
	}

	pacSource = pcSourceChannels->GetAccessors();
	pacDest = pcDestChannels->GetAccessors();
	uiNumAccessors = pacSource->NumElements();
	if ((uiNumAccessors == 0) || (uiNumAccessors != pacDest->NumElements()))
	{
		return false;
	}

	for (i = 0; i < uiNumAccessors; i++)
	{
		pcSource = pacSource->Get(i);
		pcDest = pacDest->Get(i);
		uiSize = pcSource->miChannelByteSize;
		if ((uiSize == CHANNEL_NON_ALIGNED_BYTES) || (pcSource->miChannelByteOffset == CHANNEL_NON_ALIGNED_BYTES) || (pcDest->miChannelByteOffset == CHANNEL_NON_ALIGNED_BYTES))
		{
			return false;
		}
		if ((pcDest->miChannelByteSize != uiSize) || (pcSource->miAccessByteSize != uiSize) || (pcDest->miAccessByteSize != uiSize))
		{
			return false;
		}
		if ((pcSource->meAccessType != pcSource->meChannelType) || (pcDest->meAccessType != pcDest->meChannelType) || (pcSource->meChannelType != pcDest->meChannelType))
		{
			return false;
		}

		for (uiByte = 0; uiByte < uiSize; uiByte++)
		{
			if (pcSource->mbChannelReverse != pcDest->mbChannelReverse)
			{
				mcByteMapped.Add(pcSource->miChannelByteOffset + uiSize - 1 - uiByte, pcDest->miChannelByteOffset + uiByte);
			}
			else
			{
				mcByteMapped.Add(pcSource->miChannelByteOffset + uiByte, pcDest->miChannelByteOffset + uiByte);
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCopier::CopiesRows(void) const
{
	return mpcRowBlitter != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CImageCopier::CopiesWholePixels(void) const
{
	return mpcRowBlitter == &mcContiguous;
}


//////////////////////////////////////////////////////////////////////////
//
// The copy by mpcRowBlitter, a row a call.  The images' data is read at
// each copy: a caller may have moved it (the PNG reader's one row import
// image).  False, with nothing copied, if the two images' data overlap:
// an image into itself goes a pixel at a time from the first, and what
// that does to pixels it has still to read is kept.
//
//////////////////////////////////////////////////////////////////////////
bool CImageCopier::CopyRows(SImageCopy* psCopy)
{
	CChannels*	pcSourceChannels;
	CChannels*	pcDestChannels;
	uint8*		puiSource;
	uint8*		puiDest;
	uint32		isy;

	pcSourceChannels = mpcSourceAccessor->GetAccessor()->GetChannels();
	pcDestChannels = mpcDestAccessor->GetAccessor()->GetChannels();
	puiSource = (uint8*)pcSourceChannels->GetData();
	puiDest = (uint8*)pcDestChannels->GetData();
	if ((puiSource < puiDest + pcDestChannels->GetByteSize()) && (puiDest < puiSource + pcSourceChannels->GetByteSize()))
	{
		return false;
	}

	mcContext.miSourceWidth = mpcSourceAccessor->GetWidth();
	mcContext.miDestWidth = mpcDestAccessor->GetWidth();
	mcContext.miSourceRowStride = (lsize)mcContext.miSourceWidth * mcContext.miSourcePixelStride;
	mcContext.miDestRowStride = (lsize)mcContext.miDestWidth * mcContext.miDestPixelStride;
	for (isy = psCopy->uiSourceY1; isy < psCopy->uiSourceY2; isy++)
	{
		mpcRowBlitter->Copy(&mcContext, puiSource, puiDest, psCopy->uiDestX, psCopy->uiDestY + isy - psCopy->uiSourceY1, psCopy->uiSourceX1, psCopy->uiSourceX2, isy);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(int iDestX, int iDestY, Ptr<CImageCel> pSourceCel)
{
	SImageCopy	sCopy;

	pSourceCel->CopyParam(&sCopy, iDestX, iDestY, mpcDest->GetImageWidth(), mpcDest->GetImageHeight());
	Copy(&sCopy);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(int iDestX, int iDestY, CInt32Rect* psSourceRect)
{
	SImageCopy	sCopy;

	if (psSourceRect)
	{
		sCopy.Init(iDestX, iDestY, psSourceRect->msTopLeft.x, psSourceRect->msTopLeft.y, psSourceRect->msBottomRight.x, psSourceRect->msBottomRight.y, mpcDest->GetWidth(), mpcDest->GetHeight());
	}
	else
	{
		sCopy.Init(iDestX, iDestY, 0, 0, mpcSource->GetImageWidth(), mpcSource->GetImageHeight(), mpcDest->GetImageWidth(), mpcDest->GetImageHeight());
	}

	Copy(&sCopy);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(int iDestX, int iDestY, int iSourceX1, int iSourceY1, int iSourceX2, int iSourceY2)
{
	SImageCopy	sCopy;

	sCopy.Init(iDestX, iDestY, iSourceX1, iSourceY1, iSourceX2, iSourceY2, mpcDest->GetImageWidth(), mpcDest->GetImageHeight());
	Copy(&sCopy);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(SImageCopy* psCopy)
{
	uint32	isx;
	uint32	isy;
	uint32	idx;
	uint32	idy;
	void*	pvData;

	if (mpcDestAccessor->IsEmpty() || (!psCopy->bValid))
	{
		//There was no overlap between the channels in the images.
		return;
	}

	if (mpcRowBlitter && CopyRows(psCopy))
	{
		return;
	}

	mpcSourceAccessor->SyncDataCache();
	mpcDestAccessor->SyncDataCache();

	for (isy = psCopy->uiSourceY1; isy < psCopy->uiSourceY2; isy++)
	{
		idy = psCopy->uiDestY + isy - psCopy->uiSourceY1;
		for (isx = psCopy->uiSourceX1; isx < psCopy->uiSourceX2; isx++)
		{
			idx = psCopy->uiDestX + isx - psCopy->uiSourceX1;

			pvData = mpcSourceAccessor->Get(isx, isy);
			mpcDestAccessor->Set(idx, idy, pvData);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(Ptr<CImage> pSource, Ptr<CImage> pDest, int iDestX, int iDestY, CInt32Rect* psSourceRect)
{
	CImageCopier	cCopier;

	cCopier.Init(pSource, pDest);
	cCopier.Copy(iDestX, iDestY, psSourceRect);
	cCopier.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(Ptr<CImage> pSource, Ptr<CImage> pDest, int iDestX, int iDestY, int iSourceX1, int iSourceY1, int iSourceX2, int iSourceY2)
{
	CImageCopier	cCopier;

	cCopier.Init(pSource, pDest);
	cCopier.Copy(iDestX, iDestY, iSourceX1, iSourceY1, iSourceX2, iSourceY2);
	cCopier.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(Ptr<CImageCel> pSource, Ptr<CImage> pDest, int iDestX, int iDestY)
{
	CImageCopier cCopier;

	cCopier.Init(pSource->GetSourceImage(), pDest);
	cCopier.Copy(iDestX, iDestY, pSource);
	cCopier.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CImageCopier::Copy(Ptr<CImage> pSource, Ptr<CImage> pDest)
{
	CImageCopier cCopier;

	cCopier.Init(pSource, pDest);
	cCopier.Copy(0, 0, 0, 0, pSource->GetWidth(), pSource->GetHeight());
	cCopier.Kill();
}


